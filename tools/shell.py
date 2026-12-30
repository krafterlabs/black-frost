import os
import subprocess
import sys
from pathlib import Path

import project


def fail(message):
    sys.exit(f"bfrost: {message}")


def run(*command, cwd=None, **options):
    return subprocess.run([str(part) for part in command], cwd=cwd or project.ROOT, check=True, **options)


def environment():
    values = dict(os.environ)
    homebrew = Path("/opt/homebrew/bin/python3")
    values.setdefault("EMSDK_PYTHON", str(homebrew) if homebrew.exists() else "python3")
    return values
