#include <stdio.h>

int main(void) {
    int a[9][9];
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 9; j++)
            if (scanf("%d", &a[i][j]) != 1) {
                return 0;
            }

    int badRows[9], badCols[9], badBlocks[9];
    int rCnt = 0, cCnt = 0, bCnt = 0;

    for (int i = 0; i < 9; i++) {
        int seen[10] = {0}, ok = 1;
        for (int j = 0; j < 9; j++) {
            int v = a[i][j];
            if (v < 1 || v > 9 || seen[v]) { 
                ok = 0; 
                break; 
            }
            seen[v] = 1;
        }
        if (!ok) badRows[rCnt++] = i + 1;
    }

    for (int j = 0; j < 9; j++) {
        int seen[10] = {0}, ok = 1;
        for (int i = 0; i < 9; i++) {
            int v = a[i][j];
            if (v < 1 || v > 9 || seen[v]) {
                ok = 0; 
                break; 
            }
            seen[v] = 1;
        }
        if (!ok) badCols[cCnt++] = j + 1;
    }

    for (int br = 0; br < 3; br++) {
        for (int bc = 0; bc < 3; bc++) {
            int seen[10] = {0}, ok = 1;
            for (int i = 0; i < 3; i++)
                for (int j = 0; j < 3; j++) {
                    int v = a[3*br + i][3*bc + j];
                    if (v < 1 || v > 9 || seen[v]) { ok = 0; i = j = 3; break; }
                    seen[v] = 1;
                }
            if (!ok) badBlocks[bCnt++] = br * 3 + bc + 1;
        }
    }

    if (rCnt == 0 && cCnt == 0 && bCnt == 0) {
        printf("OK\n");
        return 0;
    }

    if (rCnt) {
        printf("Invalid rows:");
        for (int k = 0; k < rCnt; k++) printf(" %d", badRows[k]);
        printf("\n");
    }
    if (cCnt) {
        printf("Invalid columns:");
        for (int k = 0; k < cCnt; k++) printf(" %d", badCols[k]);
        printf("\n");
    }
    if (bCnt) {
        printf("Invalid blocks:");
        for (int k = 0; k < bCnt; k++) printf(" %d", badBlocks[k]);
        printf("\n");
    }
    return 0;
}
