#include <iostream>
#include <vector>
#include <array>
#include <utility>
#include <functional>
#include <iomanip>
#include <cstdlib>
using namespace std;

using Cell = pair<int, int>;
using Domino = array<int, 4>;

struct TileResult {
    bool validInput;
    bool possible;
    vector<Domino> dominoes;
};

// Finds a valid tiling using brute-force backtracking
static bool solve(int n,
                  vector<vector<bool>>& occupied,
                  vector<Domino>& dominoes) {

    // Find the first uncovered square
    Cell first = {-1, -1};

    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            if (!occupied[r][c]) {
                first = {r, c};
                break;
            }
        }

        if (first.first != -1)
            break;
    }

    // All squares are covered
    if (first.first == -1)
        return true;

    int r = first.first;
    int c = first.second;

    // Try placing a domino to the right or below
    int dr[] = {0, 1};
    int dc[] = {1, 0};

    for (int i = 0; i < 2; i++) {

        int nr = r + dr[i];
        int nc = c + dc[i];

        if (nr < n && nc < n && !occupied[nr][nc]) {

            // Place the domino
            occupied[r][c] = true;
            occupied[nr][nc] = true;

            dominoes.push_back({r, c, nr, nc});

            if (solve(n, occupied, dominoes))
                return true;

            // Undo the placement and try another option
            dominoes.pop_back();

            occupied[r][c] = false;
            occupied[nr][nc] = false;
        }
    }

    return false;
}

// Checks the input and finds a valid domino tiling
TileResult tileDominoes(int n, Cell missing1, Cell missing2) {

    TileResult result = {false, false, {}};

    // Validate the board size
    if (n < 2 || n > 8)
        return result;

    // Check whether a cell is inside the board
    auto valid = [n](Cell p) {
        return p.first >= 0 && p.first < n &&
               p.second >= 0 && p.second < n;
    };

    if (!valid(missing1) || !valid(missing2))
        return result;

    // The missing squares must be different
    if (missing1 == missing2)
        return result;

    result.validInput = true;

    // Count the remaining squares of each color
    int color1 = (missing1.first + missing1.second) % 2;
    int color2 = (missing2.first + missing2.second) % 2;

    int total0 = (n * n + 1) / 2;
    int total1 = (n * n) / 2;

    int left0 = total0 - (color1 == 0) - (color2 == 0);
    int left1 = total1 - (color1 == 1) - (color2 == 1);

    // A domino covers one square of each color
    if (left0 != left1)
        return result;

    // Mark the missing squares as occupied
    vector<vector<bool>> occupied(
        n, vector<bool>(n, false)
    );

    occupied[missing1.first][missing1.second] = true;
    occupied[missing2.first][missing2.second] = true;

    // Start the backtracking search
    if (solve(n, occupied, result.dominoes))
        result.possible = true;

    return result;
}

// Displays the board using a unique number for each domino
static void printBoard(int n, Cell missing1,
                       Cell missing2,
                       const vector<Domino>& dominoes) {

    vector<vector<int>> board(
        n, vector<int>(n, 0)
    );

    // Mark the missing squares
    board[missing1.first][missing1.second] = -1;
    board[missing2.first][missing2.second] = -1;

    // Assign a number to each domino
    for (int i = 0; i < (int)dominoes.size(); i++) {

        const Domino& d = dominoes[i];

        board[d[0]][d[1]] = i + 1;
        board[d[2]][d[3]] = i + 1;
    }

    cout << "\nDomino Tiling Board:\n";

    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {

            if (board[r][c] == -1)
                cout << setw(4) << "X";
            else
                cout << setw(4) << board[r][c];
        }

        cout << "\n";
    }
}

int main() {

    int n;
    Cell missing1, missing2;

    cout << "Enter board size: ";
    if (!(cin >> n)) {
        cout << "Invalid input!\n";
        return 0;
    }

    cout << "Enter first missing square (row col): ";
    if (!(cin >> missing1.first >> missing1.second)) {
        cout << "Invalid input!\n";
        return 0;
    }

    cout << "Enter second missing square (row col): ";
    if (!(cin >> missing2.first >> missing2.second)) {
        cout << "Invalid input!\n";
        return 0;
    }

    TileResult result = tileDominoes(n, missing1, missing2);

    if (result.possible) {

        cout << "\nTiling is possible!\n";

        cout << "Number of dominoes: "
             << result.dominoes.size() << "\n";

        printBoard(n, missing1, missing2, result.dominoes);


    }
    else if (result.validInput) {
        cout << "\nTiling is not possible!\n";
    }
    else {
        cout << "\nInvalid input!\n";
    }

    return 0;
}
