/*
 * Task 8 - Colored Tromino Tiling  (technique: Divide and Conquer)
 *
 * Tile a 2^n x 2^n board with one missing square using right (L-shaped)
 * trominoes, colored with 3 colors so that no two trominoes sharing an edge
 * have the same color. Rows and columns are zero-based.
 *
 * Divide and conquer:
 *   - Split the board into four 2^(k-1) x 2^(k-1) quadrants.
 *   - The quadrant holding the missing (or already covered) cell is left as is.
 *     Place one "central" tromino on the three center cells of the other three
 *     quadrants. Now each quadrant has exactly one blocked cell, so each is the
 *     same problem of half the size.
 *   - Base case: a 2 x 2 block with one blocked cell -> one "leaf" tromino.
 *
 * Coloring (decided while dividing, no backtracking):
 *   - Leaf tromino in 2x2 block (br, bc): color A if (br + bc) is even, else B.
 *     Leaves in side-adjacent blocks differ; diagonal blocks only touch at a corner.
 *   - Every central tromino: color C. Two central trominoes never share an edge
 *     (same-level centers are >= 4 apart, different-level centers differ by >= 2
 *     in both row and column), and C differs from A and B.
 *
 * Build:  gcc -O2 -std=c99 tromino_tiling.c -o tromino_tiling
 * Run  :  ./tromino_tiling test_cases/test_4x4_corner.txt
 *         ./tromino_tiling            (then type: n row col)
 */

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int row[3], col[3];   /* the three cells */
    char color;           /* 'A', 'B' or 'C' */
} Tromino;

static Tromino *tiles;
static int tileCount;

static void addTile(const int r[3], const int c[3], char color)
{
    Tromino *t = &tiles[tileCount++];
    for (int i = 0; i < 3; i++) { t->row[i] = r[i]; t->col[i] = c[i]; }
    t->color = color;
}

static void solve(int top, int left, int size, int holeR, int holeC)
{
    int r[3], c[3], k = 0;

    if (size == 2) {                                   /* base case: leaf tromino */
        for (int i = top; i < top + 2; i++)
            for (int j = left; j < left + 2; j++)
                if (i != holeR || j != holeC) { r[k] = i; c[k] = j; k++; }
        addTile(r, c, ((top / 2 + left / 2) % 2 == 0) ? 'A' : 'B');
        return;
    }

    int half = size / 2, midR = top + half, midC = left + half;
    /* quadrants TL, TR, BL, BR: top-left corner and the cell next to the center */
    int qTop[4]  = { top,      top,  midR,     midR };
    int qLeft[4] = { left,     midC, left,     midC };
    int cR[4]    = { midR - 1, midR - 1, midR, midR };
    int cC[4]    = { midC - 1, midC, midC - 1, midC };
    int hR[4], hC[4];

    for (int q = 0; q < 4; q++) {                      /* divide */
        int inside = holeR >= qTop[q] && holeR < qTop[q] + half &&
                     holeC >= qLeft[q] && holeC < qLeft[q] + half;
        if (inside) { hR[q] = holeR; hC[q] = holeC; }
        else { r[k] = cR[q]; c[k] = cC[q]; k++; hR[q] = cR[q]; hC[q] = cC[q]; }
    }
    addTile(r, c, 'C');                                /* central tromino */

    for (int q = 0; q < 4; q++)                        /* conquer */
        solve(qTop[q], qLeft[q], half, hR[q], hC[q]);
}

/* Returns the number of trominoes placed; the tiles are in the global array. */
int tileTromino(int n, int missingRow, int missingCol)
{
    int size = 1 << n;
    tileCount = 0;
    tiles = malloc(sizeof(Tromino) * (size_t)((size * size - 1) / 3));
    if (!tiles) return -1;
    solve(0, 0, size, missingRow, missingCol);
    return tileCount;
}

/* Checks coverage, L-shape and proper coloring. Fills owner[] (tile index or -1). */
static int verify(int n, int missingRow, int missingCol, int *owner)
{
    int size = 1 << n;
    for (int i = 0; i < size * size; i++) owner[i] = -1;

    for (int t = 0; t < tileCount; t++) {
        int r0 = tiles[t].row[0], c0 = tiles[t].col[0], rows = 1, cols = 1;
        for (int i = 1; i < 3; i++) {
            if (tiles[t].row[i] != r0 && (i == 1 || tiles[t].row[i] != tiles[t].row[1])) rows++;
            if (tiles[t].col[i] != c0 && (i == 1 || tiles[t].col[i] != tiles[t].col[1])) cols++;
        }
        if (rows != 2 || cols != 2) { printf("Check: tile %d is not an L-tromino\n", t + 1); return 0; }
        for (int i = 0; i < 3; i++) {
            int idx = tiles[t].row[i] * size + tiles[t].col[i];
            if (owner[idx] != -1) { printf("Check: a cell is covered twice\n"); return 0; }
            owner[idx] = t;
        }
    }
    for (int r = 0; r < size; r++)
        for (int c = 0; c < size; c++) {
            int o = owner[r * size + c];
            int isMissing = (r == missingRow && c == missingCol);
            if (isMissing != (o == -1)) { printf("Check: cell (%d, %d) is wrong\n", r, c); return 0; }
            if (o == -1) continue;
            if (c + 1 < size) {
                int b = owner[r * size + c + 1];
                if (b != -1 && b != o && tiles[b].color == tiles[o].color) {
                    printf("Check: tiles %d and %d share an edge and a color\n", o + 1, b + 1); return 0;
                }
            }
            if (r + 1 < size) {
                int b = owner[(r + 1) * size + c];
                if (b != -1 && b != o && tiles[b].color == tiles[o].color) {
                    printf("Check: tiles %d and %d share an edge and a color\n", o + 1, b + 1); return 0;
                }
            }
        }
    printf("Check: valid tiling and coloring\n");
    return 1;
}

int main(int argc, char **argv)
{
    int n, missingRow, missingCol;
    FILE *in = stdin;

    if (argc >= 2) {
        in = fopen(argv[1], "r");
        if (!in) { printf("Cannot open %s\n", argv[1]); return 1; }
    } else {
        printf("Enter n, missingRow, missingCol: ");
    }
    if (fscanf(in, "%d %d %d", &n, &missingRow, &missingCol) != 3) {
        printf("Invalid input: expected n, row, col\n");
        return 1;
    }
    if (in != stdin) fclose(in);

    if (n < 1 || n > 12) { printf("Invalid input: n must be between 1 and 12\n"); return 1; }
    int size = 1 << n;
    if (missingRow < 0 || missingRow >= size || missingCol < 0 || missingCol >= size) {
        printf("Invalid input: missing square is outside the board\n");
        return 1;
    }

    int count = tileTromino(n, missingRow, missingCol);
    if (count < 0) { printf("Out of memory\n"); return 1; }

    printf("Input: n = %d, missing square = (%d, %d)\n", n, missingRow, missingCol);
    printf("Board size: %d x %d, trominoes placed: %d\n", size, size, count);
    for (int t = 0; t < count; t++)
        printf("  Tromino %3d: color %c  cells (%d, %d) (%d, %d) (%d, %d)\n", t + 1, tiles[t].color,
               tiles[t].row[0], tiles[t].col[0], tiles[t].row[1], tiles[t].col[1],
               tiles[t].row[2], tiles[t].col[2]);

    int *owner = malloc(sizeof(int) * (size_t)size * size);
    if (!owner) { printf("Out of memory\n"); return 1; }
    int ok = verify(n, missingRow, missingCol, owner);

    printf("Board (A/B/C = color, X = missing):\n");
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            int o = owner[r * size + c];
            printf("%c%c", o == -1 ? 'X' : tiles[o].color, c + 1 < size ? ' ' : '\n');
        }
    }

    free(owner);
    free(tiles);
    return ok ? 0 : 1;
}
