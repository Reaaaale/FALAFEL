#!/usr/bin/env python3
"""Independent process lifetimes exercise actual POSIX save/restore."""
from pathlib import Path
import subprocess,sys,tempfile,zlib
probe=sys.argv[1]
with tempfile.TemporaryDirectory(prefix='falafel-sudoku6-') as tmp:
    path=Path(tmp)/'ui.state'
    def run(mode,target=path):subprocess.run([probe,mode,str(target)],check=True,timeout=10)
    run('write');assert len(path.read_bytes())==512;run('read')
    path.unlink();run('close');run('read')
    path.unlink();run('win');run('readwin');run('readwin')
    path.write_bytes(b'bad-state');run('empty');assert path.read_bytes()==b'bad-state'
    path.write_bytes(bytes(512)+b'extra');run('empty')
    old=bytearray(64);old[:4]=b'FUI1';old[4]=75;old[60:]=zlib.crc32(old[:60]).to_bytes(4,'big')
    path.write_bytes(old);run('legacy');data=path.read_bytes();assert len(data)==512 and data[196:260]==old
    run('write');run('read')
    run('fail',Path(tmp)/'missing'/'ui.state')
print('PASS: cross-process game/record restore, victory once, exit flush, corruption, FUI1 migration and write errors')
