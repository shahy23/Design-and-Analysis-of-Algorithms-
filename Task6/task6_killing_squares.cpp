// Task 6 - Killing Squares  (technique: Dynamic Programming)
//
// Toothpick coordinates (row, col) are given on a (2n+1) x (2n+1) character grid:
//   horizontal toothpick H(r,c)  ->  (2r,   2c+1)      r in [0,n], c in [0,n-1]
//   vertical   toothpick V(r,c)  ->  (2r+1, 2c  )      r in [0,n-1], c in [0,n]
// (grid points sit at (even, even), unit-square centres at (odd, odd)).
//
// DP over the board size:
//   State      : F[m] = set of minimum-size removal sets (boards) for the m x m board.
//   Base case  : F[1] = { remove any one toothpick }.
//   Recurrence : an (m+1)x(m+1) board = an m x m board in one of its 4 corners
//                + an L-shaped STRIP of new toothpicks.
//                best(m+1) = min over (board in F[m], corner) of  best(m) + strip(board, corner)
//                strip(...) = fewest strip toothpicks that break every square that is still
//                intact (a small exact hitting-set problem solved by branch and bound).
//   Assumption : an optimal (m+1)-board has an optimal m-board in some corner.
//                (checked against an exact CP-SAT solver for n <= 8)
//
// Build:  g++ -O2 -std=c++17 task6_killing_squares.cpp -o task6
// Run  :  ./task6 5        (or run with no argument and type n)

#include <bits/stdc++.h>
using namespace std;

typedef vector<char> Bits;
struct Board { int n; Bits rem; };               // rem[id] = 1 if toothpick id is removed

static inline int Hid(int n, int r, int c) { return r * n + c; }
static inline int Vid(int n, int r, int c) { return (n + 1) * n + r * (n + 1) + c; }
static inline int numEdges(int n) { return 2 * n * (n + 1); }

// ---------- symmetry (used only to drop duplicate boards from the DP table) ----------
static void endpoints(int n, int id, int &y1, int &x1, int &y2, int &x2) {
    if (id < (n + 1) * n) { int r = id / n, c = id % n; y1 = r; x1 = c; y2 = r; x2 = c + 1; }
    else { int i = id - (n + 1) * n; int r = i / (n + 1), c = i % (n + 1); y1 = r; x1 = c; y2 = r + 1; x2 = c; }
}
static Bits transformBoard(const Board &b, int t) {
    int n = b.n; Bits out(numEdges(n), 0);
    for (int id = 0; id < numEdges(n); id++) if (b.rem[id]) {
        int p[4]; endpoints(n, id, p[0], p[1], p[2], p[3]);
        for (int q = 0; q < 2; q++) {
            int y = p[2 * q], x = p[2 * q + 1];
            if (t & 1) x = n - x;
            if (t & 2) y = n - y;
            if (t & 4) swap(x, y);
            p[2 * q] = y; p[2 * q + 1] = x;
        }
        if (make_pair(p[0], p[1]) > make_pair(p[2], p[3])) { swap(p[0], p[2]); swap(p[1], p[3]); }
        out[p[0] == p[2] ? Hid(n, p[0], p[1]) : Vid(n, p[0], p[1])] = 1;
    }
    return out;
}
static Bits canonical(const Board &b) {
    Bits best = transformBoard(b, 0);
    for (int t = 1; t < 8; t++) best = min(best, transformBoard(b, t));
    return best;
}

// ---------- exact minimum hitting set on the strip ----------
struct HitSolver {
    int F = 0;
    vector<vector<int>> sets;          // each intact square -> strip toothpicks on its boundary
    vector<vector<int>> edgeSets;      // strip toothpick -> squares it belongs to
    vector<int> cnt;                   // how many chosen toothpicks hit each square
    vector<char> banned;
    vector<int> chosen;
    vector<vector<int>> sols;
    size_t cap = 0; bool firstOnly = false, done = false;

    int lowerBound(int budget) {       // greedy disjoint uncovered squares
        vector<int> idx;
        for (int s = 0; s < (int)sets.size(); s++) if (!cnt[s]) idx.push_back(s);
        sort(idx.begin(), idx.end(), [&](int a, int b) { return sets[a].size() < sets[b].size(); });
        vector<char> used(F, 0); int lb = 0;
        for (int s : idx) {
            bool ok = true;
            for (int e : sets[s]) if (!banned[e] && used[e]) { ok = false; break; }
            if (!ok) continue;
            lb++; if (lb > budget) return lb;
            for (int e : sets[s]) used[e] = 1;
        }
        return lb;
    }
    void dfs(int budget) {
        if (done) return;
        int pick = -1, bestOpt = INT_MAX;
        for (int s = 0; s < (int)sets.size(); s++) if (!cnt[s]) {
            int o = 0; for (int e : sets[s]) if (!banned[e]) o++;
            if (o == 0) return;                       // dead end
            if (o < bestOpt) { bestOpt = o; pick = s; }
        }
        if (pick < 0) {                               // everything is broken
            vector<int> sol = chosen; sort(sol.begin(), sol.end()); sols.push_back(sol);
            if (firstOnly || sols.size() >= cap) done = true;
            return;
        }
        if (budget == 0 || lowerBound(budget) > budget) return;
        vector<int> opts; for (int e : sets[pick]) if (!banned[e]) opts.push_back(e);
        vector<int> mine;
        for (int e : opts) {
            chosen.push_back(e); for (int s : edgeSets[e]) cnt[s]++;
            dfs(budget - 1);
            for (int s : edgeSets[e]) cnt[s]--; chosen.pop_back();
            banned[e] = 1; mine.push_back(e);         // later branches never pick e again (no duplicates)
            if (done) break;
        }
        for (int e : mine) banned[e] = 0;
    }
    // returns all solutions of size <= budget (up to cap)
    void run(int budget, size_t cap_, bool first) {
        cnt.assign(sets.size(), 0); banned.assign(F, 0); chosen.clear(); sols.clear();
        cap = cap_; firstOnly = first; done = false;
        edgeSets.assign(F, {});
        for (int s = 0; s < (int)sets.size(); s++) for (int e : sets[s]) edgeSets[e].push_back(s);
        dfs(budget);
    }
};

// Place the old (n-1)-board at corner (dr,dc) inside the n-board and build the strip problem.
struct Extension {
    Board nb; vector<int> freeIds;          // freeIds[k] = toothpick id of strip edge k
    HitSolver hs;
};
static void buildExtension(const Board &old, int dr, int dc, Extension &ex) {
    int m = old.n, n = m + 1;
    ex.nb.n = n; ex.nb.rem.assign(numEdges(n), 0);
    vector<char> isOld(numEdges(n), 0);
    for (int id = 0; id < numEdges(m); id++) {
        int nid;
        if (id < (m + 1) * m) { int r = id / m, c = id % m; nid = Hid(n, r + dr, c + dc); }
        else { int i = id - (m + 1) * m; int r = i / (m + 1), c = i % (m + 1); nid = Vid(n, r + dr, c + dc); }
        isOld[nid] = 1; ex.nb.rem[nid] = old.rem[id];
    }
    vector<int> comp(numEdges(n), -1); ex.freeIds.clear();
    for (int id = 0; id < numEdges(n); id++) if (!isOld[id]) { comp[id] = ex.freeIds.size(); ex.freeIds.push_back(id); }
    ex.hs.F = ex.freeIds.size(); ex.hs.sets.clear();
    for (int k = 1; k <= n; k++)
        for (int r = 0; r + k <= n; r++)
            for (int c = 0; c + k <= n; c++) {
                bool intact = true; vector<int> fr;
                auto chk = [&](int id) { if (ex.nb.rem[id]) intact = false; else if (comp[id] >= 0) fr.push_back(comp[id]); };
                for (int i = 0; i < k && intact; i++) {
                    chk(Hid(n, r, c + i)); chk(Hid(n, r + k, c + i));
                    chk(Vid(n, r + i, c)); chk(Vid(n, r + i, c + k));
                }
                if (intact) ex.hs.sets.push_back(fr);   // always non-empty: old board is already valid
            }
}

// ---------- the DP ----------
static vector<Board> solveDP(int N, size_t frontierCap = 300) {
    Board b1; b1.n = 1; b1.rem.assign(numEdges(1), 0); b1.rem[Hid(1, 0, 0)] = 1;   // base case
    vector<Board> F = {b1};
    for (int n = 2; n <= N; n++) {
        vector<Extension> exs; exs.reserve(F.size() * 4);
        vector<int> need;
        int bestStrip = INT_MAX;
        for (auto &old : F) for (int corner = 0; corner < 4; corner++) {
            exs.emplace_back(); buildExtension(old, corner >> 1, corner & 1, exs.back());
            int b = 0;
            for (;; b++) { exs.back().hs.run(b, 1, true); if (!exs.back().hs.sols.empty()) break; }
            need.push_back(b); bestStrip = min(bestStrip, b);
        }
        vector<Board> G; set<Bits> seen;
        for (size_t i = 0; i < exs.size() && G.size() < frontierCap; i++) if (need[i] == bestStrip) {
            exs[i].hs.run(bestStrip, frontierCap, false);
            for (auto &sol : exs[i].hs.sols) {
                Board nb = exs[i].nb;
                for (int k : sol) nb.rem[exs[i].freeIds[k]] = 1;
                if (seen.insert(canonical(nb)).second) G.push_back(nb);
                if (G.size() >= frontierCap) break;
            }
        }
        F = G;
    }
    return F;
}

// ---------- public function required by the project ----------
vector<pair<int,int>> breakAllSquares(int n) {
    vector<Board> F = solveDP(n);
    const Board &b = F[0];
    vector<pair<int,int>> out;
    for (int id = 0; id < numEdges(n); id++) if (b.rem[id]) {
        if (id < (n + 1) * n) { int r = id / n, c = id % n; out.push_back({2 * r, 2 * c + 1}); }
        else { int i = id - (n + 1) * n; int r = i / (n + 1), c = i % (n + 1); out.push_back({2 * r + 1, 2 * c}); }
    }
    sort(out.begin(), out.end());
    return out;
}

// ---------- independent checker + drawing (not part of the algorithm) ----------
static bool verify(int n, const vector<pair<int,int>> &removed) {
    set<pair<int,int>> R(removed.begin(), removed.end());
    for (int k = 1; k <= n; k++) for (int r = 0; r + k <= n; r++) for (int c = 0; c + k <= n; c++) {
        bool broken = false;
        for (int i = 0; i < k && !broken; i++)
            broken = R.count({2 * r, 2 * (c + i) + 1}) || R.count({2 * (r + k), 2 * (c + i) + 1}) ||
                     R.count({2 * (r + i) + 1, 2 * c}) || R.count({2 * (r + i) + 1, 2 * (c + k)});
        if (!broken) return false;
    }
    return true;
}
static void draw(int n, const vector<pair<int,int>> &removed) {
    set<pair<int,int>> R(removed.begin(), removed.end());
    for (int i = 0; i <= 2 * n; i++) {
        for (int j = 0; j <= 2 * n; j++) {
            if (i % 2 == 0 && j % 2 == 0) cout << '+';
            else if (i % 2 == 0) cout << (R.count({i, j}) ? ' ' : '-');
            else if (j % 2 == 0) cout << (R.count({i, j}) ? ' ' : '|');
            else cout << ' ';
        }
        cout << '\n';
    }
}

int main(int argc, char **argv) {
    int n; if (argc > 1) n = atoi(argv[1]); else { cout << "n = "; cin >> n; }
    auto t0 = chrono::steady_clock::now();
    auto removed = breakAllSquares(n);
    double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
    cout << "n = " << n << "\nToothpicks removed: " << removed.size() << "\n(row, col): ";
    for (auto &p : removed) cout << "(" << p.first << "," << p.second << ") ";
    cout << "\nAll squares broken: " << (verify(n, removed) ? "YES" : "NO") << "\nTime: " << ms << " ms\n\n";
    draw(n, removed);
}
