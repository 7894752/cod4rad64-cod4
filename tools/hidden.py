"""Windowless subprocess wrapper (HARD RULE: CREATE_NO_WINDOW = 0x08000000)."""
import subprocess

HIDDEN = 0x08000000


def run(cmd, *, cwd=None, env=None, timeout=None, capture_output=True, text=False):
    return subprocess.run(
        [str(x) for x in cmd],
        cwd=str(cwd) if cwd is not None else None,
        env=env,
        timeout=timeout,
        capture_output=capture_output,
        text=text,
        creationflags=HIDDEN,
    )
