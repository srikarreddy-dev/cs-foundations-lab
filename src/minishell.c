#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_STAGES 16
#define MAX_ARGS 64

typedef struct {
    char *argv[MAX_ARGS];
    int argc;
    char *input_path;
    char *output_path;
    int append_output;
} Command;

static void free_commands(Command commands[], int count) {
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < commands[i].argc; ++j) free(commands[i].argv[j]);
        free(commands[i].input_path);
        free(commands[i].output_path);
    }
}

static char *copy_token(const char *start, size_t length) {
    char *copy = malloc(length + 1);
    if (copy == NULL) return NULL;
    memcpy(copy, start, length);
    copy[length] = '\0';
    return copy;
}

/* Tokenizer supports single/double quotes and shell operators |, <, >, >>. */
static int tokenize(const char *line, char *tokens[], int max_tokens) {
    int count = 0;
    size_t i = 0;
    while (line[i] != '\0') {
        while (isspace((unsigned char)line[i])) ++i;
        if (line[i] == '\0') break;
        if (count >= max_tokens) return -1;
        if (line[i] == '|' || line[i] == '<' || line[i] == '>') {
            size_t length = 1;
            if (line[i] == '>' && line[i + 1] == '>') length = 2;
            tokens[count++] = copy_token(line + i, length);
            i += length;
            continue;
        }
        char quote = 0;
        size_t start = i;
        char buffer[4096];
        size_t used = 0;
        while (line[i] != '\0') {
            char ch = line[i];
            if (quote == 0 && (isspace((unsigned char)ch) || ch == '|' || ch == '<' || ch == '>')) break;
            if ((ch == '\'' || ch == '"') && (quote == 0 || quote == ch)) {
                quote = quote == 0 ? ch : 0;
                ++i;
                continue;
            }
            if (used + 1 >= sizeof(buffer)) return -1;
            buffer[used++] = ch;
            ++i;
        }
        (void)start;
        if (quote != 0) return -1;
        buffer[used] = '\0';
        tokens[count] = copy_token(buffer, used);
        if (tokens[count] == NULL) return -1;
        ++count;
    }
    return count;
}

static int parse_commands(char *tokens[], int token_count, Command commands[], int *command_count) {
    int stage = 0;
    memset(commands, 0, sizeof(Command) * MAX_STAGES);
    for (int i = 0; i < token_count; ++i) {
        Command *command = &commands[stage];
        if (strcmp(tokens[i], "|") == 0) {
            if (command->argc == 0 || stage + 1 >= MAX_STAGES) return -1;
            ++stage;
        } else if (strcmp(tokens[i], "<") == 0 || strcmp(tokens[i], ">") == 0 || strcmp(tokens[i], ">>") == 0) {
            int is_input = strcmp(tokens[i], "<") == 0;
            int append = strcmp(tokens[i], ">>") == 0;
            if (++i >= token_count) return -1;
            char **destination = is_input ? &command->input_path : &command->output_path;
            if (*destination != NULL) return -1;
            *destination = strdup(tokens[i]);
            if (*destination == NULL) return -1;
            if (!is_input) command->append_output = append;
        } else {
            if (command->argc + 1 >= MAX_ARGS) return -1;
            command->argv[command->argc] = strdup(tokens[i]);
            if (command->argv[command->argc] == NULL) return -1;
            command->argc++;
        }
    }
    if (commands[stage].argc == 0) return -1;
    *command_count = stage + 1;
    return 0;
}

static int run_pipeline(Command commands[], int count) {
    int previous_read = -1;
    pid_t children[MAX_STAGES];
    for (int i = 0; i < count; ++i) {
        int pipe_fds[2] = {-1, -1};
        if (i < count - 1 && pipe(pipe_fds) < 0) {
            perror("pipe");
            return -1;
        }
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            return -1;
        }
        if (pid == 0) {
            if (previous_read != -1) {
                dup2(previous_read, STDIN_FILENO);
                close(previous_read);
            }
            if (i < count - 1) {
                close(pipe_fds[0]);
                dup2(pipe_fds[1], STDOUT_FILENO);
                close(pipe_fds[1]);
            }
            if (commands[i].input_path != NULL) {
                int fd = open(commands[i].input_path, O_RDONLY);
                if (fd < 0) { perror(commands[i].input_path); _exit(126); }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (commands[i].output_path != NULL) {
                int flags = O_WRONLY | O_CREAT | (commands[i].append_output ? O_APPEND : O_TRUNC);
                int fd = open(commands[i].output_path, flags, 0644);
                if (fd < 0) { perror(commands[i].output_path); _exit(126); }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            execvp(commands[i].argv[0], commands[i].argv);
            perror(commands[i].argv[0]);
            _exit(errno == ENOENT ? 127 : 126);
        }
        children[i] = pid;
        if (previous_read != -1) close(previous_read);
        if (i < count - 1) {
            close(pipe_fds[1]);
            previous_read = pipe_fds[0];
        }
    }
    if (previous_read != -1) close(previous_read);
    int last_status = 0;
    for (int i = 0; i < count; ++i) {
        int status = 0;
        if (waitpid(children[i], &status, 0) < 0) perror("waitpid");
        if (i == count - 1) last_status = status;
    }
    return WIFEXITED(last_status) ? WEXITSTATUS(last_status) : 128;
}

int main(void) {
    char *line = NULL;
    size_t capacity = 0;
    for (;;) {
        fputs("cshell> ", stdout);
        fflush(stdout);
        ssize_t length = getline(&line, &capacity, stdin);
        if (length < 0) break;
        char *tokens[ MAX_STAGES * MAX_ARGS ];
        int token_count = tokenize(line, tokens, MAX_STAGES * MAX_ARGS);
        if (token_count == 0) continue;
        if (token_count < 0) { fputs("parse error\n", stderr); continue; }
        if (strcmp(tokens[0], "exit") == 0) {
            for (int i = 0; i < token_count; ++i) free(tokens[i]);
            break;
        }
        if (strcmp(tokens[0], "cd") == 0 && token_count <= 2) {
            const char *target = token_count == 2 ? tokens[1] : getenv("HOME");
            if (target == NULL || chdir(target) < 0) perror("cd");
            for (int i = 0; i < token_count; ++i) free(tokens[i]);
            continue;
        }
        Command commands[MAX_STAGES];
        int command_count = 0;
        if (parse_commands(tokens, token_count, commands, &command_count) < 0) {
            fputs("parse error\n", stderr);
        } else {
            run_pipeline(commands, command_count);
            free_commands(commands, command_count);
        }
        for (int i = 0; i < token_count; ++i) free(tokens[i]);
    }
    free(line);
    return 0;
}
