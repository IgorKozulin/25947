#!/usr/bin/env python3
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent


def run(program, text):
    return subprocess.run([str(program)], input=text, capture_output=True,
                          text=True, timeout=5)


def main():
    with tempfile.TemporaryDirectory(prefix='shell-check-') as temporary:
        directory = Path(temporary)
        for number in (12, 14):
            source = ROOT / f'task_{number}'
            program = directory / f'shell_{number}'
            subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Werror',
                            str(source / 'shell.c'), str(source / 'parseline.c'),
                            str(source / 'promptline.c'), '-o', str(program)], check=True)
            result = run(program, '\necho hello; echo "two words"\necho ";"\nexit\n')
            assert result.returncode == 0 and result.stdout == 'hello\ntwo words\n;\n'
            result = run(program, 'no-such-shell-command\necho recovered\n')
            assert result.stdout == 'recovered\n' and result.stderr
            for invalid in ('echo "unterminated', 'echo hi |', '&', 'echo >', 'echo hi & extra'):
                result = run(program, invalid + '\necho recovered\n')
                assert result.stdout == 'recovered\n' and 'syntax' in result.stderr
            result = run(program, 'echo no > file\necho no | cat\necho yes\n')
            assert result.stdout == 'yes\n' and result.stderr
            result = run(program, 'x' * 5000 + '\necho recovered\n')
            assert result.stdout == 'recovered\n' and 'too long' in result.stderr
            if number == 12:
                result = run(program, 'echo no &\necho yes\n')
                assert result.stdout == 'yes\n' and 'task 14' in result.stderr
            else:
                with tempfile.TemporaryFile(mode='w+') as output:
                    process = subprocess.Popen([str(program)], stdin=subprocess.PIPE,
                                               stdout=output, stderr=output, text=True)
                    try:
                        process.stdin.write('sleep 2&\necho foreground\nexit\n')
                        process.stdin.close()
                        assert process.wait(timeout=1) == 0
                        output.seek(0)
                        text = output.read()
                        assert 'Background PID: ' in text and 'foreground\n' in text
                    finally:
                        if process.poll() is None:
                            process.kill()
                            process.wait()
                # A foreground command must finish before the next command runs.
                marker = directory / 'finished'
                result = run(program, f'sh -c "sleep 0.1; touch {marker}"\ncat {marker}\n')
                assert result.returncode == 0 and not result.stderr
            print(f'Task {number}: OK')


if __name__ == '__main__':
    main()
