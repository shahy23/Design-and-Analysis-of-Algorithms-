// Task 5 - King Arthur's Round Table

#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
using namespace std;


vector<int> seatKnights(int n, const vector<vector<bool>>& friends) {
    if (n <= 2) return {};

    vector<unsigned> adj(n, 0);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (friends[i][j]) adj[i] |= 1u << j;

    int full = (1 << n) - 1;
    vector<unsigned> dp(1 << n, 0);
    dp[1] = 1;                                    

    for (int mask = 1; mask <= full; ++mask) {
        if (!(mask & 1) || dp[mask] == 0) continue;
        for (int v = 0; v < n; ++v) {
            if (!(dp[mask] >> v & 1)) continue;
            unsigned next = adj[v] & ~(unsigned)mask;  // unvisited friends of v
            for (int u = 0; u < n; ++u)
                if (next >> u & 1) dp[mask | (1 << u)] |= 1u << u;
        }
    }

    // The last knight must also be a friend of knight 0 to close the circle.
    int last = -1;
    for (int v = 1; v < n; ++v)
        if ((dp[full] >> v & 1) && friends[v][0]) { last = v; break; }
    if (last == -1) return {};

    // Rebuild the seating by walking back through the DP table.
    vector<int> seating;
    int mask = full, v = last;
    while (v != 0) {
        seating.push_back(v);
        int prevMask = mask ^ (1 << v);
        int prev = -1;
        for (int p = 0; p < n; ++p)
            if ((dp[prevMask] >> p & 1) && friends[p][v]) { prev = p; break; }
        mask = prevMask;
        v = prev;
    }
    seating.push_back(0);
    reverse(seating.begin(), seating.end());
    return seating;
}

int main(int argc, char* argv[]) {
    ifstream file;
    istream* in = &cin;
    if (argc > 1) {
        file.open(argv[1]);
        if (!file) { cout << "Cannot open file: " << argv[1] << "\n"; return 1; }
        in = &file;
    } else {
        cout << "Enter n, then the n x n friendship matrix (1 = friends, 0 = enemies):\n";
    }

    int n;
    if (!(*in >> n)) { cout << "Invalid input.\n"; return 1; }
    if (n <= 2 || n > 20) { cout << "n must be between 3 and 20 for the DP solution.\n"; return 1; }

    vector<vector<bool>> friends(n, vector<bool>(n, false));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) { int x; *in >> x; friends[i][j] = (x == 1 && i != j); }

    cout << "========== King Arthur's Round Table ==========\n";
    cout << "Number of knights: " << n << "\n\n";
    cout << "Friends of each knight:\n";
    for (int i = 0; i < n; ++i) {
        int cnt = 0;
        cout << "  Knight " << i + 1 << ": ";
        for (int j = 0; j < n; ++j) if (friends[i][j]) { cout << j + 1 << " "; ++cnt; }
        cout << " (" << cnt << " friends)\n";
    }

    vector<int> seating = seatKnights(n, friends);
    cout << "\n";
    if (seating.empty()) {
        cout << "Result: NO valid seating exists.\n";
        return 0;
    }

    cout << "Seating around the table:\n  ";
    for (int i = 0; i < n; ++i) cout << seating[i] + 1 << " -> ";
    cout << seating[0] + 1 << "  (back to the first knight)\n\n";

    cout << "Check of every neighbouring pair:\n";
    bool ok = true;
    for (int i = 0; i < n; ++i) {
        int a = seating[i], b = seating[(i + 1) % n];
        cout << "  " << a + 1 << " - " << b + 1 << " : "
             << (friends[a][b] ? "friends" : "ENEMIES") << "\n";
        ok = ok && friends[a][b];
    }
    cout << "\nResult: " << (ok ? "VALID seating" : "INVALID seating") << "\n";
    return 0;
}
