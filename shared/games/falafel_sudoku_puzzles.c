/* Offline verified hard seeds: 2-row x 3-column boxes. */
#include "falafel_sudoku.h"
#include <string.h>

static const uint8_t catalog[16][2][36] = {
    { /* 11 clues; singles stall with 21 empty cells. */
      {3,0,0,0,5,0,5,0,0,0,0,0,0,0,5,0,6,0,4,6,0,0,0,1,0,0,0,0,1,0,0,0,4,6,0,0},
      {3,4,1,2,5,6,5,2,6,1,4,3,2,1,5,3,6,4,4,6,3,5,2,1,6,3,2,4,1,5,1,5,4,6,3,2},
    },
    { /* 9 clues; singles stall with 17 empty cells. */
      {3,0,0,2,0,0,0,4,0,0,0,0,0,5,0,0,0,0,4,0,0,0,0,0,0,0,1,0,4,0,0,0,0,0,3,6},
      {3,6,5,2,1,4,1,4,2,6,5,3,2,5,3,4,6,1,4,1,6,3,2,5,6,3,1,5,4,2,5,2,4,1,3,6},
    },
    { /* 11 clues; singles stall with 17 empty cells. */
      {3,0,0,0,5,0,0,0,0,0,0,0,0,1,4,3,0,0,0,0,0,0,4,2,5,2,0,0,0,6,0,0,6,0,0,0},
      {3,6,1,2,5,4,4,5,2,6,3,1,2,1,4,3,6,5,6,3,5,1,4,2,5,2,3,4,1,6,1,4,6,5,2,3},
    },
    { /* 9 clues; singles stall with 15 empty cells. */
      {0,0,0,1,0,6,0,0,0,3,0,0,2,0,0,0,6,0,0,1,0,0,0,0,3,0,0,0,2,0,0,0,5,0,0,0},
      {5,3,2,1,4,6,1,4,6,3,5,2,2,5,3,4,6,1,6,1,4,2,3,5,3,6,1,5,2,4,4,2,5,6,1,3},
    },
    { /* 11 clues; singles stall with 18 empty cells. */
      {0,0,0,0,0,4,0,0,1,0,0,0,0,3,0,0,0,0,0,0,5,0,2,0,0,0,2,0,4,1,0,1,0,5,3,0},
      {5,2,3,1,6,4,4,6,1,2,5,3,2,3,6,4,1,5,1,4,5,3,2,6,3,5,2,6,4,1,6,1,4,5,3,2},
    },
    { /* 10 clues; singles stall with 19 empty cells. */
      {5,1,0,0,2,0,0,0,3,0,0,0,0,5,0,0,3,1,0,0,0,0,0,0,0,0,0,0,0,6,4,0,0,5,0,0},
      {5,1,4,6,2,3,2,6,3,1,5,4,6,5,2,4,3,1,3,4,1,2,6,5,1,2,5,3,4,6,4,3,6,5,1,2},
    },
    { /* 9 clues; singles stall with 13 empty cells. */
      {0,2,0,0,0,6,1,0,0,4,0,0,0,0,0,0,1,0,4,0,0,0,5,0,0,0,3,0,0,0,2,0,0,0,0,0},
      {5,2,4,1,3,6,1,3,6,4,2,5,3,5,2,6,1,4,4,6,1,2,5,3,6,1,3,5,4,2,2,4,5,3,6,1},
    },
    { /* 11 clues; singles stall with 16 empty cells. */
      {0,0,6,0,4,0,1,4,0,2,0,0,0,6,0,0,0,4,0,0,2,0,0,0,0,0,0,1,5,0,0,0,0,0,0,2},
      {5,2,6,3,4,1,1,4,3,2,6,5,3,6,1,5,2,4,4,5,2,6,1,3,2,3,4,1,5,6,6,1,5,4,3,2},
    },
    { /* 10 clues; singles stall with 24 empty cells. */
      {0,0,0,0,6,0,0,5,0,1,0,3,0,6,0,0,3,0,0,0,2,0,0,0,4,0,0,0,0,0,0,0,5,0,0,1},
      {1,2,3,4,6,5,6,5,4,1,2,3,5,6,1,2,3,4,3,4,2,5,1,6,4,1,6,3,5,2,2,3,5,6,4,1},
    },
    { /* 10 clues; singles stall with 17 empty cells. */
      {0,6,0,0,5,2,0,0,2,0,0,0,0,0,6,0,0,3,0,3,0,1,0,0,0,0,0,0,0,0,0,4,0,3,0,0},
      {3,6,1,4,5,2,4,5,2,6,3,1,5,1,6,2,4,3,2,3,4,1,6,5,6,2,3,5,1,4,1,4,5,3,2,6},
    },
    { /* 9 clues; singles stall with 13 empty cells. */
      {0,0,2,0,0,0,0,0,5,4,0,0,0,0,0,0,0,0,0,0,0,1,3,0,0,1,0,2,0,0,4,0,0,0,6,0},
      {1,4,2,3,5,6,6,3,5,4,1,2,3,5,1,6,2,4,2,6,4,1,3,5,5,1,6,2,4,3,4,2,3,5,6,1},
    },
    { /* 10 clues; singles stall with 23 empty cells. */
      {4,0,0,2,0,0,0,5,0,0,0,1,0,0,6,0,0,0,0,0,0,0,0,4,0,2,0,4,0,3,0,0,0,1,0,0},
      {4,1,3,2,5,6,6,5,2,3,4,1,1,4,6,5,3,2,2,3,5,6,1,4,5,2,1,4,6,3,3,6,4,1,2,5},
    },
    { /* 10 clues; singles stall with 11 empty cells. */
      {1,0,0,5,0,0,0,2,0,6,0,0,0,6,0,2,0,0,0,0,0,0,0,6,0,0,4,0,1,0,0,0,2,0,0,0},
      {1,3,6,5,2,4,4,2,5,6,3,1,5,6,1,2,4,3,2,4,3,1,5,6,6,5,4,3,1,2,3,1,2,4,6,5},
    },
    { /* 10 clues; singles stall with 23 empty cells. */
      {0,0,0,0,3,0,0,0,0,5,0,4,0,0,5,0,0,0,3,2,0,0,0,0,0,0,4,0,0,1,0,6,0,2,0,0},
      {4,5,2,1,3,6,6,1,3,5,2,4,1,4,5,3,6,2,3,2,6,4,1,5,2,3,4,6,5,1,5,6,1,2,4,3},
    },
    { /* 12 clues; singles stall with 20 empty cells. */
      {2,0,0,0,0,0,0,4,0,0,0,0,0,0,0,0,0,0,4,6,0,0,2,1,5,2,0,0,1,6,6,0,0,0,0,2},
      {2,5,6,1,4,3,3,4,1,2,6,5,1,3,2,6,5,4,4,6,5,3,2,1,5,2,3,4,1,6,6,1,4,5,3,2},
    },
    { /* 11 clues; singles stall with 13 empty cells. */
      {0,0,3,1,2,0,0,5,0,0,0,4,0,0,0,0,0,0,3,0,0,6,5,0,5,0,1,0,3,0,0,0,0,0,0,0},
      {4,6,3,1,2,5,1,5,2,3,6,4,6,2,5,4,1,3,3,1,4,6,5,2,5,4,1,2,3,6,2,3,6,5,4,1},
    },
};
static uint32_t step(uint32_t *state)
{
    *state^=*state<<13; *state^=*state>>17; *state^=*state<<5; return *state;
}
static void shuffle(uint8_t *values,unsigned count,uint32_t *state)
{
    for(unsigned i=count-1;i;i--) {
        unsigned j=step(state)%(i+1);uint8_t v=values[i];values[i]=values[j];values[j]=v;
    }
}
bool falafel_sudoku_puzzle(uint32_t id,uint8_t clues[36],uint8_t solution[36])
{
    if(!clues || !solution) return false;
    uint32_t random=id^0x9e3779b9u;if(!random)random=1;
    uint8_t digits[]={1,2,3,4,5,6},bands[]={0,1,2},stacks[]={0,1};
    shuffle(digits,6,&random);shuffle(bands,3,&random);shuffle(stacks,2,&random);
    uint8_t rows[6],cols[6];
    for(unsigned b=0;b<3;++b) {
        uint8_t pair[]={0,1};shuffle(pair,2,&random);
        for(unsigned r=0;r<2;++r) rows[b*2+r]=(uint8_t)(bands[b]*2+pair[r]);
    }
    for(unsigned s=0;s<2;++s) {
        uint8_t triple[]={0,1,2};shuffle(triple,3,&random);
        for(unsigned c=0;c<3;++c) cols[s*3+c]=(uint8_t)(stacks[s]*3+triple[c]);
    }
    for(unsigned r=0;r<6;++r)for(unsigned c=0;c<6;++c) {
        unsigned source=rows[r]*6+cols[c],target=r*6+c;
        uint8_t clue=catalog[id%16][0][source];
        clues[target]=clue?digits[clue-1]:0;
        solution[target]=digits[catalog[id%16][1][source]-1];
    }
    return true;
}
static unsigned box(unsigned cell) { return cell/12*2+cell%6/3; }
bool falafel_sudoku_conflict(const uint8_t cells[36],unsigned cell)
{
    if(!cells || cell>=36 || cells[cell]>6)return true;
    if(!cells[cell])return false;
    for(unsigned i=0;i<36;++i)
        if(i!=cell && cells[i]==cells[cell] && (i/6==cell/6 || i%6==cell%6 || box(i)==box(cell)))return true;
    return false;
}
static uint8_t candidates(const uint8_t cells[36],unsigned cell)
{
    uint8_t used=0;
    for(unsigned i=0;i<36;++i)
        if(cells[i] && (i/6==cell/6 || i%6==cell%6 || box(i)==box(cell)))used|=(uint8_t)(1u<<(cells[i]-1));
    return (uint8_t)(63u & ~used);
}
static unsigned solve(uint8_t cells[36])
{
    unsigned target=36,best=7;uint8_t mask=0;
    for(unsigned i=0;i<36;++i)if(!cells[i]) {
        uint8_t possible=candidates(cells,i);unsigned count=0;
        for(unsigned bit=0;bit<6;++bit)count+=(possible>>bit)&1u;
        if(!count)return 0;
        if(count<best) {target=i;mask=possible;best=count;if(count==1)break;}
    }
    if(target==36)return 1;
    unsigned count=0;
    for(uint8_t v=1;v<=6 && count<2;++v)if(mask & (1u<<(v-1))) {
        cells[target]=v;count+=solve(cells);
    }
    cells[target]=0;return count>1?2:count;
}
unsigned falafel_sudoku_solutions(const uint8_t cells[36])
{
    if(!cells)return 0;
    for(unsigned i=0;i<36;++i)if(falafel_sudoku_conflict(cells,i))return 0;
    uint8_t copy[36];memcpy(copy,cells,36);return solve(copy);
}
unsigned falafel_sudoku_singles_remaining(const uint8_t original[36])
{
    uint8_t cells[36];memcpy(cells,original,36);
    for(;;) {
        uint8_t masks[36]={0};unsigned empty=0;
        for(unsigned i=0;i<36;++i)if(!cells[i]) {masks[i]=candidates(cells,i);++empty;}
        if(!empty)return 0;
        bool changed=false;
        for(unsigned i=0;i<36;++i)if(masks[i] && !(masks[i] & (masks[i]-1))) {
            for(uint8_t v=1;v<=6;++v)if(masks[i] == (1u<<(v-1)))cells[i]=v;
            changed=true;
        }
        if(changed)continue;
        for(unsigned kind=0;kind<3;++kind)for(unsigned unit=0;unit<6;++unit)for(uint8_t v=1;v<=6;++v) {
            unsigned sole=36,count=0;
            for(unsigned i=0;i<36;++i) {
                unsigned index=kind==0?i/6:kind==1?i%6:box(i);
                if(index==unit && (masks[i] & (1u<<(v-1)))) {sole=i;++count;}
            }
            if(count==1) {cells[sole]=v;changed=true;}
        }
        if(!changed)return empty;
    }
}
