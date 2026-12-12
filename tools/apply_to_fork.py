#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Put this firmware into your fork of sloop-fm1, fm1-fomni or vital.   Python 3 and git, no packages.

  python3 tools/apply_to_fork.py PATH/TO/YOUR/FORK [BRANCH]

It makes a NEW branch (BRANCH, default sloop-wave-omni) in that clone, replaces the branch's files with this tree and commits.
Your other branches are not touched, and nothing is pushed: it prints the push command.
"""
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
BRANCH = sys.argv[2] if len(sys.argv) == 3 else "sloop-wave-omni"
SKIP = {".git", "build", "__pycache__", ".DS_Store"}


def git(repo, *args, check=True):
    r = subprocess.run(["git", "-C", str(repo), *args], capture_output=True, text=True)
    if check and r.returncode:
        raise SystemExit(f"git {' '.join(args)} failed:\n{r.stderr.strip()}")
    return r


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    repo = Path(sys.argv[1]).resolve()
    if not (repo / ".git").exists():
        raise SystemExit(f"{repo} is not a git clone")
    if repo == HERE or HERE in repo.parents or repo in HERE.parents:
        raise SystemExit("the fork and this folder must be separate (neither inside the other)")
    if git(repo, "status", "--porcelain").stdout.strip():
        raise SystemExit(f"{repo} has uncommitted changes: commit or stash them first")
    if git(repo, "rev-parse", "--verify", "-q", BRANCH, check=False).returncode == 0:
        raise SystemExit(f"{repo} already has a branch {BRANCH}: delete or rename it first")
    git(repo, "checkout", "-q", "-b", BRANCH)
    git(repo, "rm", "-r", "-q", "--ignore-unmatch", ".")
    for item in HERE.iterdir():
        if item.name in SKIP:
            continue
        if item.is_dir():
            shutil.copytree(item, repo / item.name, ignore=shutil.ignore_patterns(*SKIP), dirs_exist_ok=True)
        else:
            shutil.copy2(item, repo / item.name)
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", "FM-1 firmware: SLOOP + WAVE wavetable engine + OMNI keyboard mode")
    print(f"done: branch {BRANCH} in {repo}\nnow:  git -C \"{repo}\" push -u origin {BRANCH}")


if __name__ == "__main__":
    main()
