#!/usr/bin/env python3
"""Rebuild this offline task. Python >=3.9 and a C11 GCC-compatible compiler."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc', default=os.environ.get('CC', 'gcc'))
    parser.add_argument('--static', action='store_true', help='Linux: optionally link libc statically')
    args = parser.parse_args()
    deploy = Path(__file__).resolve().parent
    root = deploy.parent
    subprocess.run([sys.executable, str(deploy/'author.py')], check=True)
    name = (deploy/'binary_name.txt').read_text().strip()
    windows = os.name == 'nt'
    output = root/'give'/(name + ('.exe' if windows else ''))
    cmd = [args.cc, '-std=c11', '-O2', '-s', '-fno-ident', '-Wall', '-Wextra',
           '-Werror', '-Wno-unused-function', str(deploy/'src/main.c'), '-o', str(output)]
    if windows:
        cmd += ['-Wl,--no-insert-timestamp']
    else:
        cmd += ['-Wl,--build-id=none']
        if args.static:
            cmd += ['-static']
    subprocess.run(cmd, check=True)
    print('Built:', output)

if __name__ == '__main__':
    main()
