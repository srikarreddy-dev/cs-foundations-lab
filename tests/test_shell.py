"""Noninteractive shell integration and actual controlling-terminal job control."""
import os
import pathlib
import pty
import select
import signal
import subprocess
import tempfile
import time

SHELL = pathlib.Path("build/cshell").resolve()


def scripted():
    with tempfile.TemporaryDirectory() as directory:
        script = """printf 'one\\ntwo\\n' | wc -l
printf '%s\\n' '|'
echo hello > greeting
echo again >> greeting
cat < greeting
printf '%s\\n' ''
sleep 0.1 &
jobs
wait
echo after-wait
echo bad >
echo 'unterminated
echo recovered
exit
"""
        result = subprocess.run([SHELL], input=script, text=True, capture_output=True,
                                cwd=directory, timeout=10, check=True)
        assert result.stdout.splitlines()[0].strip() == "2", result.stdout
        assert "\n|\n" in result.stdout and "hello\nagain\n" in result.stdout, result.stdout
        assert "running" in result.stdout and "after-wait" in result.stdout, result.stdout
        assert "recovered" in result.stdout and result.stderr.count("parse error") == 2, result
        assert pathlib.Path(directory, "greeting").read_text() == "hello\nagain\n"


def terminal():
    pid, fd = pty.fork()
    if pid == 0:
        os.execv(SHELL, [str(SHELL)])
    buffer = b""

    def expect(fragment, timeout=8):
        nonlocal buffer
        deadline = time.monotonic() + timeout
        while fragment not in buffer:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise AssertionError((fragment, buffer))
            readable, _, _ = select.select([fd], [], [], remaining)
            if not readable:
                raise AssertionError((fragment, buffer))
            buffer += os.read(fd, 4096)
        pos = buffer.index(fragment) + len(fragment)
        matched, buffer = buffer[:pos], buffer[pos:]
        return matched

    try:
        expect(b"cshell> ")
        os.write(fd, b"sleep 30\n")
        time.sleep(0.3)
        os.write(fd, b"\x1a")  # terminal Ctrl-Z
        stopped = expect(b"cshell> ")
        assert b"stopped" in stopped, stopped
        os.write(fd, b"jobs\n")
        assert b"stopped" in expect(b"cshell> ")
        os.write(fd, b"bg %1\n")
        expect(b"cshell> ")
        os.write(fd, b"fg %1\n")
        time.sleep(0.3)
        os.write(fd, b"\x03")  # terminal Ctrl-C goes to the foreground process group
        expect(b"cshell> ")
        os.write(fd, b"echo survived\n")
        assert b"survived\r\n" in expect(b"cshell> ")
        os.write(fd, b"exit\n")
        _, status = os.waitpid(pid, 0)
        assert os.waitstatus_to_exitcode(status) == 0
        pid = None
    finally:
        os.close(fd)
        if pid is not None:
            try:
                os.kill(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            os.waitpid(pid, 0)


if __name__ == "__main__":
    scripted()
    terminal()
    print("PASS: scripted pipeline/redirection and PTY stop/resume/interrupt")
