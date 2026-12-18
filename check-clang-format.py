import os
from pathlib import Path
import re
import shutil
import subprocess
import sys


def check(base):
    changes = subprocess.check_output(
        ["git", "diff", "--name-only", "--diff-filter=ACMRT", "-z", f"{base}...HEAD", "--"]
    )
    extensions = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl", ".ipp", ".tpp"}
    files = []
    for name in changes.split(b"\0"):
        path = Path(os.fsdecode(name))
        if path.suffix.lower() in extensions and path.is_file() and not path.is_symlink():
            files.append(str(path))

    if not files:
        print("No changed C/C++ files to check.")
        return 0

    for command in ("clang-format-20", "clang-format"):
        formatter = shutil.which(command)
        if formatter:
            version = subprocess.check_output([formatter, "--version"], text=True).strip()
            if re.search(r"\bversion 20\.1\.8\b", version):
                break
    else:
        print("clang-format 20.1.8 is required on the Jenkins agent.", file=sys.stderr)
        return 1

    print(f"Checking {len(files)} file(s) with {version}", flush=True)
    failed = False
    for path in files:
        result = subprocess.run([formatter, "--style=file:.clang-format", "--dry-run", "--Werror", "--", path])
        if result.returncode:
            failed = True
    return int(failed)


if __name__ == "__main__":
    sys.exit(check(sys.argv[1]))
