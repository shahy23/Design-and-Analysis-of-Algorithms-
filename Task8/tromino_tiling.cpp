#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>
using namespace std;

struct Tromino {
    int row[3], col[3];
    char color;
};

static vector<Tromino> tiles;

static void addTile(const int r[3], const int c[3], char color)
{
    Tromino t;
    for (int i = 0; i < 3; i++) { t.row[i] = r[i]; t.col[i] = c[i]; }
    t.color = color;
    tiles.push_back(t);
}

static void solve(int top, int left, int size, int holeR, int holeC)
{
    int r[3], c[3], k = 0;

    if (size == 2) {
        for (int i = top; i < top + 2; i++)
            for (int j = left; j < left + 2; j++)
                if (i != holeR || j != holeC) { r[k] = i; c[k] = j; k++; }
        addTile(r, c, ((top / 2 + left / 2) % 2 == 0) ? 'A' : 'B');
        return;
    }

    int half = size / 2, midR = top + half, midC = left + half;
    int qTop[4]  = { top,      top,  midR,     midR };
    int qLeft[4] = { left,     midC, left,     midC };
    int cR[4]    = { midR - 1, midR - 1, midR, midR };
    int cC[4]    = { midC - 1, midC, midC - 1, midC };
    int hR[4], hC[4];

    for (int q = 0; q < 4; q++) {
        bool inside = holeR >= qTop[q] && holeR < qTop[q] + half &&
                      holeC >= qLeft[q] && holeC < qLeft[q] + half;
        if (inside) { hR[q] = holeR; hC[q] = holeC; }
        else { r[k] = cR[q]; c[k] = cC[q]; k++; hR[q] = cR[q]; hC[q] = cC[q]; }
    }
    addTile(r, c, 'C');

    for (int q = 0; q < 4; q++)
        solve(qTop[q], qLeft[q], half, hR[q], hC[q]);
}

vector<Tromino> tileTromino(int n, int missingRow, int missingCol)
{
    int size = 1 << n;
    tiles.clear();
    tiles.reserve((size * size - 1) / 3);
    solve(0, 0, size, missingRow, missingCol);
    return tiles;
}

static bool verify(int n, int missingRow, int missingCol, vector<int> &owner)
{
    int size = 1 << n;
    owner.assign(size * size, -1);

    for (int t = 0; t < (int)tiles.size(); t++) {
        const Tromino &tr = tiles[t];
        int rows = 1 + (tr.row[1] != tr.row[0]) + (tr.row[2] != tr.row[0] && tr.row[2] != tr.row[1]);
        int cols = 1 + (tr.col[1] != tr.col[0]) + (tr.col[2] != tr.col[0] && tr.col[2] != tr.col[1]);
        if (rows != 2 || cols != 2) { printf("Check: tile %d is not an L-tromino\n", t + 1); return false; }
        for (int i = 0; i < 3; i++) {
            int idx = tr.row[i] * size + tr.col[i];
            if (owner[idx] != -1) { printf("Check: a cell is covered twice\n"); return false; }
            owner[idx] = t;
        }
    }
    for (int r = 0; r < size; r++)
        for (int c = 0; c < size; c++) {
            int o = owner[r * size + c];
            bool isMissing = (r == missingRow && c == missingCol);
            if (isMissing != (o == -1)) { printf("Check: cell (%d, %d) is wrong\n", r, c); return false; }
            if (o == -1) continue;
            int nb[2] = { c + 1 < size ? owner[r * size + c + 1] : -1,
                          r + 1 < size ? owner[(r + 1) * size + c] : -1 };
            for (int b : nb)
                if (b != -1 && b != o && tiles[b].color == tiles[o].color) {
                    printf("Check: tiles %d and %d share an edge and a color\n", o + 1, b + 1);
                    return false;
                }
        }
    printf("Check: valid tiling and coloring\n");
    return true;
}

int main(int argc, char **argv)
{
    int n, missingRow, missingCol;
    bool readOk;

    if (argc >= 2) {
        ifstream in(argv[1]);
        if (!in) { printf("Cannot open %s\n", argv[1]); return 1; }
        readOk = static_cast<bool>(in >> n >> missingRow >> missingCol);
    } else {
        printf("Enter n, missingRow, missingCol: ");
        fflush(stdout);
        readOk = static_cast<bool>(cin >> n >> missingRow >> missingCol);
    }
    if (!readOk) { printf("Invalid input: expected n, row, col\n"); return 1; }

    if (n < 1 || n > 12) { printf("Invalid input: n must be between 1 and 12\n"); return 1; }
    int size = 1 << n;
    if (missingRow < 0 || missingRow >= size || missingCol < 0 || missingCol >= size) {
        printf("Invalid input: missing square is outside the board\n");
        return 1;
    }

    tileTromino(n, missingRow, missingCol);

    printf("Input: n = %d, missing square = (%d, %d)\n", n, missingRow, missingCol);
    printf("Board size: %d x %d, trominoes placed: %d\n", size, size, (int)tiles.size());
    for (int t = 0; t < (int)tiles.size(); t++)
        printf("  Tromino %3d: color %c  cells (%d, %d) (%d, %d) (%d, %d)\n", t + 1, tiles[t].color,
               tiles[t].row[0], tiles[t].col[0], tiles[t].row[1], tiles[t].col[1],
               tiles[t].row[2], tiles[t].col[2]);

    vector<int> owner;
    bool ok = verify(n, missingRow, missingCol, owner);

    printf("Board (A/B/C = color, X = missing):\n");
    for (int r = 0; r < size; r++)
        for (int c = 0; c < size; c++) {
            int o = owner[r * size + c];
            printf("%c%c", o == -1 ? 'X' : tiles[o].color, c + 1 < size ? ' ' : '\n');
        }

    return ok ? 0 : 1;
}
