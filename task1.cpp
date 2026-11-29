#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <utility>
using namespace std;

// Returns (possible, flips). flips = 0-based indices in removal order.
pair<bool, vector<int>> removeCoins(int n, const vector<char>& coins) {
    vector<int> c(n);
    int heads = 0;
    for (int i = 0; i < n; i++) {
        c[i] = (coins[i] == 'H');
        heads += c[i];
    }
    if (heads % 2 == 0) return {false, {}};      // exact criterion

    // e[i] = 1 means coin i is removed BEFORE coin i+1 (prefix XOR of heads)
    vector<int> e(max(0, n - 1));
    int p = 0;
    for (int i = 0; i + 1 < n; i++) {
        p ^= c[i];
        e[i] = p;
    }

    // Greedy: repeatedly take a coin whose required earlier neighbors are done
    vector<int> indeg(n, 0);
    for (int i = 0; i < n; i++) {
        if (i > 0 && e[i - 1] == 1) indeg[i]++;      // left neighbor must go first
        if (i + 1 < n && e[i] == 0) indeg[i]++;      // right neighbor must go first
    }
    queue<int> q;
    for (int i = 0; i < n; i++) if (indeg[i] == 0) q.push(i);

    vector<int> order;
    while (!q.empty()) {
        int i = q.front(); q.pop();
        order.push_back(i);
        if (i > 0 && e[i - 1] == 0 && --indeg[i - 1] == 0) q.push(i - 1);
        if (i + 1 < n && e[i] == 1 && --indeg[i + 1] == 0) q.push(i + 1);
    }
    return {true, order};
}

// Simulates the game to verify a removal sequence
bool verify(int n, vector<char> coins, const vector<int>& order) {
    vector<bool> removed(n, false);
    for (int i : order) {
        if (removed[i] || coins[i] != 'H') return false;
        removed[i] = true;
        for (int j : {i - 1, i + 1})
            if (j >= 0 && j < n && !removed[j])
                coins[j] = (coins[j] == 'H') ? 'T' : 'H';
    }
    return (int)order.size() == n;
}

int main() {
    vector<string> tests = {"THHTHH", "H", "HHH", "TT", "HTHTH", "HH", "THTHHTH"};
    for (const string& s : tests) {
        int n = s.size();
        vector<char> coins(s.begin(), s.end());
        auto [ok, flips] = removeCoins(n, coins);
        cout << s << " -> " << (ok ? "possible" : "impossible");
        if (ok) {
            cout << " | order:";
            for (int i : flips) cout << ' ' << i;
            cout << " | verified: " << (verify(n, coins, flips) ? "yes" : "NO");
        }
        cout << '\n';
    }
}