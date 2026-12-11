#!/usr/bin/env python3
"""Independent exact-cover style audit of the checked-in 6x6 seed catalog."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
source=(root/'shared/games/falafel_sudoku_puzzles.c').read_text()
rows=[list(map(int,m.split(','))) for m in re.findall(r'^\s*\{([0-9,]+)\},?\s*$',source,re.M)]
assert len(rows)==32 and all(len(r)==36 for r in rows)
units=[[r*6+c for c in range(6)] for r in range(6)]+[[r*6+c for r in range(6)] for c in range(6)]
units += [[r*6+c for r in range(br,br+2) for c in range(bc,bc+3)] for br in (0,2,4) for bc in (0,3)]
peers=[set().union(*(set(u) for u in units if i in u))-{i} for i in range(36)]
def solve(board):
    solutions=[]
    def visit():
        options=[(set(range(1,7))-{board[j] for j in peers[i]},i) for i in range(36) if not board[i]]
        if not options:solutions.append(board.copy());return
        values,i=min(options,key=lambda pair:len(pair[0]))
        for value in sorted(values):
            board[i]=value;visit()
            if len(solutions)>=2:break
        board[i]=0
    visit();return solutions

def singles(board):
    while True:
        options={i:set(range(1,7))-{board[j] for j in peers[i]} for i in range(36) if not board[i]}
        if not options:return 0
        moves={i:next(iter(v)) for i,v in options.items() if len(v)==1}
        for unit in units:
            for value in range(1,7):
                locations=[i for i in unit if i in options and value in options[i]]
                if len(locations)==1:moves[locations[0]]=value
        if not moves:return len(options)
        for i,v in moves.items():board[i]=v
for i in range(16):
    clues,answer=rows[i*2:i*2+2]
    assert all(set(answer[j] for j in u)==set(range(1,7)) for u in units)
    assert all(not n or n==answer[j] for j,n in enumerate(clues))
    solutions=solve(clues.copy());assert solutions==[answer],i
    remaining=singles(clues.copy());assert remaining>=8,(i,remaining)
    print(f'PASS seed {i:02}: {sum(bool(v) for v in clues)} clues, unique, singles stall with {remaining} empty cells')
