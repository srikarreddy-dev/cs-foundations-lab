#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#define MAX_STAGES 16
#define MAX_ARGS 64
#define MAX_TOKENS 1024
#define MAX_JOBS 32
#define MAX_LINE 65536
typedef enum { WORD, PIPE, INPUT, OUTPUT, APPEND, BACKGROUND } TokenKind;
typedef struct { TokenKind kind; char *word; } Token;
typedef struct { char *argv[MAX_ARGS]; int argc; char *in, *out; int append; } Command;
typedef struct {
    int active, number, count;
    pid_t pgid, pid[MAX_STAGES];
    int state[MAX_STAGES]; /* 0 running, 1 stopped, 2 done */
    int status[MAX_STAGES];
} Job;
static Job jobs[MAX_JOBS];
static int interactive, next_job = 1;
static pid_t shell_group;
static struct termios shell_modes;

static void free_tokens(Token *tokens, int count) {
    for(int i=0;i<count;i++) free(tokens[i].word);
}
static TokenKind operator_kind(char c) {
    switch(c) { case '|':return PIPE;case '<':return INPUT;case '>':return OUTPUT;case '&':return BACKGROUND;default:return WORD; }
}
static int tokenize(const char *line, Token tokens[], int *count) {
    *count=0;size_t pos=0;
    while(line[pos]) {
        while(isspace((unsigned char)line[pos]))pos++;
        if(!line[pos])break;
        if(*count==MAX_TOKENS)return -1;
        TokenKind op=operator_kind(line[pos]);
        if(op!=WORD) {
            pos++;if(op==OUTPUT&&line[pos]=='>'){op=APPEND;pos++;}
            tokens[(*count)++]=(Token){op,NULL};continue;
        }
        char buffer[MAX_LINE+1];size_t used=0;char quote=0;
        while(line[pos]) {
            char c=line[pos];
            if(!quote&&(isspace((unsigned char)c)||operator_kind(c)!=WORD))break;
            pos++;
            if((c=='\''||c=='"')&&(!quote||quote==c)){quote=quote?0:c;continue;}
            if(c=='\\'&&quote!='\'') {
                if(!line[pos])return -1;
                c=line[pos++];
            }
            if(used==MAX_LINE)return -1;
            buffer[used++]=c;
        }
        if(quote)return -1;
        buffer[used]='\0';char *word=strdup(buffer);
        if(!word)return -1;
        tokens[(*count)++]=(Token){WORD,word};
    }
    return 0;
}
static int parse(Token tokens[],int count,Command commands[],int *stages,int *background) {
    memset(commands,0,sizeof(Command)*MAX_STAGES);
    int stage=0;*background=0;
    for(int i=0;i<count;i++) {
        Command *c=&commands[stage];Token t=tokens[i];
        if(t.kind==WORD){
            if(c->argc+1>=MAX_ARGS)return -1;
            c->argv[c->argc++]=t.word;
        }else if(t.kind==PIPE){
            if(!c->argc||stage+1>=MAX_STAGES)return -1;
            stage++;
        }else if(t.kind==BACKGROUND){
            if(i!=count-1)return -1;
            *background=1;
        }else{
            if(++i>=count||tokens[i].kind!=WORD)return -1;
            char **dest=t.kind==INPUT?&c->in:&c->out;
            if(*dest)return -1;
            *dest=tokens[i].word;
            if(t.kind!=INPUT)c->append=t.kind==APPEND;
        }
    }
    if(!commands[stage].argc)return -1;
    *stages=stage+1;return 0;
}
static void disposition(int sig,void (*handler)(int)) {
    struct sigaction action;
    memset(&action,0,sizeof action);action.sa_handler=handler;sigemptyset(&action.sa_mask);
    if(sigaction(sig,&action,NULL)<0){perror("sigaction");exit(1);}
}
static int done(const Job *j) {
    for(int i=0;i<j->count;i++)if(j->state[i]!=2)return 0;
    return 1;
}
static int stopped(const Job *j) {
    int any=0;
    for(int i=0;i<j->count;i++){if(j->state[i]==0)return 0;if(j->state[i]==1)any=1;}
    return any;
}
static void record(pid_t pid,int status) {
    for(int j=0;j<MAX_JOBS;j++)if(jobs[j].active)
        for(int i=0;i<jobs[j].count;i++)if(jobs[j].pid[i]==pid){
            jobs[j].status[i]=status;
            jobs[j].state[i]=WIFSTOPPED(status)?1:WIFCONTINUED(status)?0:2;
            return;
        }
}
static void reap(void) {
    int status;pid_t pid;
    while((pid=waitpid(-1,&status,WNOHANG|WUNTRACED|WCONTINUED))>0)record(pid,status);
}
static void wait_group(Job *j) {
    while(!done(j)&&!stopped(j)){
        int status;pid_t pid=waitpid(-j->pgid,&status,WUNTRACED|WCONTINUED);
        if(pid>0)record(pid,status);
        else if(pid<0&&errno==EINTR)continue;
        else {if(pid<0)perror("waitpid");break;}
    }
}
static void terminal_to(pid_t group) {
    if(interactive&&tcsetpgrp(STDIN_FILENO,group)<0)perror("tcsetpgrp");
}
static void resume(Job *j) {
    if(kill(-j->pgid,SIGCONT)<0){perror("SIGCONT");return;}
    for(int i=0;i<j->count;i++)if(j->state[i]==1)j->state[i]=0;
}
static void foreground(Job *j,int continuing) {
    terminal_to(j->pgid);
    if(continuing)resume(j);
    wait_group(j);
    terminal_to(shell_group);
    if(interactive&&tcsetattr(STDIN_FILENO,TCSADRAIN,&shell_modes)<0)perror("tcsetattr");
    if(done(j))j->active=0;
    else if(stopped(j))printf("[%d] stopped\n",j->number);
}
static void redirect_fd(int fd,int target) {
    if(fd<0){perror("open");_exit(126);}
    if(fd!=target){if(dup2(fd,target)<0){perror("dup2");_exit(126);}close(fd);}
}
static void child_signals(void) {
    disposition(SIGINT,SIG_DFL);disposition(SIGQUIT,SIG_DFL);disposition(SIGTSTP,SIG_DFL);
    disposition(SIGTTIN,SIG_DFL);disposition(SIGTTOU,SIG_DFL);disposition(SIGPIPE,SIG_DFL);
}
static int launch(Command commands[],int count,int background) {
    Job *j=NULL;
    for(int i=0;i<MAX_JOBS;i++)if(!jobs[i].active||done(&jobs[i])){j=&jobs[i];break;}
    if(!j){fputs("job table full\n",stderr);return -1;}
    if(next_job==2147483647)next_job=1;
    *j=(Job){.active=1,.number=next_job++};
    int gate[2],previous=-1;
    if(pipe(gate)<0){perror("pipe");j->active=0;return -1;}
    for(int i=0;i<count;i++){
        int ends[2]={-1,-1};
        if(i<count-1&&pipe(ends)<0){perror("pipe");goto failed;}
        pid_t pid=fork();
        if(pid<0){
            perror("fork");if(ends[0]>=0)close(ends[0]);if(ends[1]>=0)close(ends[1]);goto failed;
        }
        if(pid==0){
            close(gate[1]);
            if(setpgid(0,j->pgid)<0)_exit(126);
            child_signals();
            char byte;ssize_t received;
            do{received=read(gate[0],&byte,1);}while(received<0&&errno==EINTR);
            close(gate[0]);if(received<0)_exit(126);
            if(previous>=0)redirect_fd(previous,STDIN_FILENO);
            else if(background&&!commands[i].in)redirect_fd(open("/dev/null",O_RDONLY),STDIN_FILENO);
            if(ends[0]>=0)close(ends[0]);
            if(ends[1]>=0)redirect_fd(ends[1],STDOUT_FILENO);
            if(commands[i].in)redirect_fd(open(commands[i].in,O_RDONLY),STDIN_FILENO);
            if(commands[i].out)redirect_fd(open(commands[i].out,O_WRONLY|O_CREAT|
                (commands[i].append?O_APPEND:O_TRUNC),0600),STDOUT_FILENO);
            execvp(commands[i].argv[0],commands[i].argv);
            int error=errno;perror(commands[i].argv[0]);_exit(error==ENOENT?127:126);
        }
        if(!j->pgid)j->pgid=pid;
        j->pid[j->count++]=pid;
        if(setpgid(pid,j->pgid)<0&&errno!=EACCES){
            perror("setpgid");if(ends[0]>=0)close(ends[0]);if(ends[1]>=0)close(ends[1]);goto failed;
        }
        if(previous>=0)close(previous);
        if(ends[1]>=0)close(ends[1]);
        previous=ends[0];
    }
    if(previous>=0)close(previous);
    close(gate[0]);
    if(!background)terminal_to(j->pgid);
    close(gate[1]);
    if(background){printf("[%d] %ld\n",j->number,(long)j->pgid);return 0;}
    foreground(j,0);
    return 0;
failed:
    if(previous>=0)close(previous);
    close(gate[0]);
    if(j->pgid>0)kill(-j->pgid,SIGKILL);
    for(int i=0;i<j->count;i++)kill(j->pid[i],SIGKILL);
    close(gate[1]);
    for(int i=0;i<j->count;i++)while(waitpid(j->pid[i],NULL,0)<0&&errno==EINTR){}
    j->active=0;return -1;
}
static Job *find_job(const char *arg) {
    if(!arg||arg[0]!='%')return NULL;
    char *end;errno=0;long number=strtol(arg+1,&end,10);
    if(errno||end==arg+1||*end||number<1)return NULL;
    for(int i=0;i<MAX_JOBS;i++)if(jobs[i].active&&jobs[i].number==number&&!done(&jobs[i]))return &jobs[i];
    return NULL;
}
static int builtin(Command *c,int stages,int background,int *exit_shell) {
    char *name=c->argv[0];
    if(strcmp(name,"exit")&&strcmp(name,"cd")&&strcmp(name,"jobs")&&strcmp(name,"fg")&&strcmp(name,"bg")&&strcmp(name,"wait"))return 0;
    if(stages!=1||background||c->in||c->out){fputs("built-in requires a single foreground command without redirection\n",stderr);return 1;}
    if(!strcmp(name,"exit")&&c->argc==1){*exit_shell=1;return 1;}
    if(!strcmp(name,"cd")&&c->argc<=2){const char *path=c->argc==2?c->argv[1]:getenv("HOME");if(!path)fputs("HOME unset\n",stderr);else if(chdir(path)<0)perror("cd");return 1;}
    reap();
    if(!strcmp(name,"jobs")&&c->argc==1){
        for(int i=0;i<MAX_JOBS;i++)if(jobs[i].active){
            printf("[%d] %s\n",jobs[i].number,done(&jobs[i])?"done":stopped(&jobs[i])?"stopped":"running");
            if(done(&jobs[i]))jobs[i].active=0;
        }
        return 1;
    }
    if(!strcmp(name,"wait")&&c->argc==1){
        for(int i=0;i<MAX_JOBS;i++)if(jobs[i].active){wait_group(&jobs[i]);if(done(&jobs[i]))jobs[i].active=0;}
        return 1;
    }
    if((!strcmp(name,"fg")||!strcmp(name,"bg"))&&c->argc==2){
        Job *j=find_job(c->argv[1]);
        if(!j)fputs("unknown job (use %number)\n",stderr);
        else if(!strcmp(name,"fg"))foreground(j,1);else resume(j);
        return 1;
    }
    fputs("invalid built-in arguments\n",stderr);return 1;
}
static void cleanup(void) {
    reap();
    for(int i=0;i<MAX_JOBS;i++)if(jobs[i].active&&!done(&jobs[i])){
        kill(-jobs[i].pgid,SIGKILL);
        for(int k=0;k<jobs[i].count;k++)if(jobs[i].state[k]!=2)kill(jobs[i].pid[k],SIGKILL);
    }
    for(;;){pid_t pid=waitpid(-1,NULL,0);if(pid>0||(pid<0&&errno==EINTR))continue;break;}
}
int main(void) {
    shell_group=getpgrp();interactive=isatty(STDIN_FILENO);
    if(interactive&&(tcgetpgrp(STDIN_FILENO)!=shell_group||tcgetattr(STDIN_FILENO,&shell_modes)<0)){
        fputs("cshell requires a foreground terminal\n",stderr);return 1;
    }
    disposition(SIGINT,SIG_IGN);disposition(SIGQUIT,SIG_IGN);disposition(SIGTSTP,SIG_IGN);
    disposition(SIGTTIN,SIG_IGN);disposition(SIGTTOU,SIG_IGN);
    char line[MAX_LINE+2];int exit_shell=0;
    while(!exit_shell){
        reap();
        if(interactive){fputs("cshell> ",stdout);fflush(stdout);}
        if(!fgets(line,sizeof line,stdin))break;
        size_t length=strlen(line);
        if(length>MAX_LINE||(length&&line[length-1]!='\n'&&!feof(stdin))){
            int ch;while((ch=getchar())!='\n'&&ch!=EOF){}
            fputs("line too long\n",stderr);continue;
        }
        Token tokens[MAX_TOKENS];int n;
        if(tokenize(line,tokens,&n)<0){fputs("parse error\n",stderr);free_tokens(tokens,n);continue;}
        if(n){
            Command commands[MAX_STAGES];int stages,background;
            if(parse(tokens,n,commands,&stages,&background)<0)fputs("parse error\n",stderr);
            else if(!builtin(&commands[0],stages,background,&exit_shell))launch(commands,stages,background);
        }
        free_tokens(tokens,n);fflush(stdout);
    }
    cleanup();return 0;
}
