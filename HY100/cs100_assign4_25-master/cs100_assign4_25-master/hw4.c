#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static int in_bounds(int x, int y, int N, int M) {
    return (x > 0 && x < N - 1 && y > 0 && y < M - 1);
}

static void carve(int N, int M, char lab[N][M], int x, int y) {
    int dx[4] = { -1,  1,  0,  0 };
    int dy[4] = {  0,  0, -1,  1 };

    /* random directions for our labyrinth*/
    for (int i = 3; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = dx[i]; dx[i] = dx[j]; dx[j] = tmp;
        tmp = dy[i];     dy[i] = dy[j]; dy[j] = tmp;
    }

    for (int k = 0; k < 4; k++) {
        int nx1 = x + dx[k];
        int ny1 = y + dy[k];
        int nx2 = x + 2 * dx[k];
        int ny2 = y + 2 * dy[k];

        /* nx1 must ALSO be inside bounds */
        if (in_bounds(nx1, ny1, N, M) &&
            in_bounds(nx2, ny2, N, M) &&
            lab[nx1][ny1] == 'X' &&
            lab[nx2][ny2] == 'X') {

            lab[nx1][ny1] = ' ';
            lab[nx2][ny2] = ' ';
            carve(N, M, lab, nx2, ny2);
        }
    }
}

int main(void) {
    int N, M;
    if (scanf("%d %d", &N, &M) != 2) return 1;
    if (N < 3 || M < 3) return 1;

    srand((unsigned)time(NULL));

    char (*labyrinth)[M] = malloc((size_t)N * sizeof *labyrinth);
    if (!labyrinth) return 1;

    for (int i = 0; i < N; i++)
        for (int j = 0; j < M; j++)
            labyrinth[i][j] = 'X';

    /* entrance */
    labyrinth[0][1] = ' ';
    labyrinth[1][1] = ' ';
    int Nc = (N % 2 == 0) ? N - 1 : N;
    int Mc = (M % 2 == 0) ? M - 1 : M;

    carve(Nc, Mc, labyrinth, 1, 1);

    for (int j = 0; j < M; j++) {
        labyrinth[0][j] = 'X';
        labyrinth[N - 1][j] = 'X';
    }
    for (int i = 0; i < N; i++) {
        labyrinth[i][0] = 'X';
        labyrinth[i][M - 1] = 'X';
    }
    labyrinth[0][1] = ' ';
    labyrinth[1][1] = ' ';

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < M; j++) putchar(labyrinth[i][j]);
        putchar('\n');
    }

    free(labyrinth);
    return 0;
}
