// Task 7 - Poisoned Wine

#include <bits/stdc++.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <functional>
using namespace std;

const int BARRELS = 1000;
const int DEATH_DELAY = 30;
const int FEAST_DAY = 35;
const int MAX_TASTING_DAYS = FEAST_DAY - DEATH_DELAY;   // days 0..4 -> 5 days

struct Tasting {
    int tester;
    int day;
    vector<int> barrels;
};

struct WinePlan {
    bool possible = false;
    int tastingDays = 0;
    vector<Tasting> schedule;
    function<int(const vector<int>&)> decoder;   // deathDay[t] (-1 = alive) -> barrel
};

int levelsNeeded(int n, int base) {
    int levels = 0;
    long long cap = 1;
    while (cap < n) { cap *= base; ++levels; }
    return levels;
}

// Divide step: barrels [lo, hi) are handled by tester `depth`.
void divide(int lo, int hi, int depth, int base, vector<vector<vector<int>>>& plan) {
    if (hi - lo <= 1) return;                          // one barrel left: found
    int size = (hi - lo + base - 1) / base;
    for (int k = 0; k < base; ++k) {
        int a = lo + k * size, b = min(hi, a + size);
        if (a >= b) break;
        if (k > 0)
            for (int x = a; x < b; ++x) plan[depth][k - 1].push_back(x);
        divide(a, b, depth + 1, base, plan);           // conquer each part
    }
}

WinePlan designWineTests(int testers) {
    WinePlan res;
    // Use the fewest tasting days that work (1 day = classic binary plan).
    for (int days = 1; days <= MAX_TASTING_DAYS; ++days)
        if (levelsNeeded(BARRELS, days + 1) <= testers) { res.tastingDays = days; break; }
    if (res.tastingDays == 0) return res;              // impossible
    res.possible = true;

    int base = res.tastingDays + 1;
    vector<vector<vector<int>>> plan(testers, vector<vector<int>>(res.tastingDays));
    divide(0, BARRELS, 0, base, plan);
    for (int t = 0; t < testers; ++t)
        for (int d = 0; d < res.tastingDays; ++d)
            if (!plan[t][d].empty()) res.schedule.push_back({t, d, plan[t][d]});

    // Decoder follows the same splits as divide().
    res.decoder = [base](const vector<int>& deathDay) {
        int lo = 0, hi = BARRELS, depth = 0;
        while (hi - lo > 1) {
            int size = (hi - lo + base - 1) / base;
            int part = (deathDay[depth] < 0) ? 0 : deathDay[depth] - DEATH_DELAY + 1;
            lo = lo + part * size;
            hi = min(hi, lo + size);
            ++depth;
        }
        return lo;
    };
    return res;
}

int main(int argc, char* argv[]) {
    ifstream file;
    istream* in = &cin;
    if (argc > 1) {
        file.open(argv[1]);
        if (!file) { cout << "Cannot open file: " << argv[1] << "\n"; return 1; }
        in = &file;
    } else {
        cout << "Enter number of testers, then the poisoned barrel (1..1000):\n";
    }

    int testers, poisoned;
    if (!(*in >> testers >> poisoned) || testers < 1 || poisoned < 1 || poisoned > BARRELS) {
        cout << "Invalid input.\n";
        return 1;
    }

    cout << "========== Poisoned Wine ==========\n";
    cout << "Barrels: " << BARRELS << " | Testers: " << testers
         << " | Poison delay: " << DEATH_DELAY << " days | Feast on day " << FEAST_DAY << "\n\n";

    WinePlan p = designWineTests(testers);
    if (!p.possible) {
        long long best = 1;
        for (int i = 0; i < testers; ++i) best *= (MAX_TASTING_DAYS + 1);
        cout << "Possible: NO\n";
        cout << "Even using all " << MAX_TASTING_DAYS << " tasting days, " << testers
             << " testers can only tell apart " << best << " barrels (< 1000).\n";
        return 0;
    }

    int base = p.tastingDays + 1;
    long long capacity = 1;
    for (int i = 0; i < testers; ++i) capacity *= base;
    cout << "Possible: YES\n";
    cout << "Tasting days used: " << p.tastingDays << " (day 0"
         << (p.tastingDays > 1 ? " to day " + to_string(p.tastingDays - 1) : "") << ")\n";
    cout << "Outcomes per tester: " << base << " -> " << base << "^" << testers
         << " = " << capacity << " >= 1000\n\n";

    cout << "Testing schedule:\n";
    for (const auto& t : p.schedule) {
        cout << "  Tester " << t.tester + 1 << " | day " << t.day << " | "
             << t.barrels.size() << " barrels: ";
        for (size_t i = 0; i < t.barrels.size() && i < 6; ++i)
            cout << (i ? ", " : "") << t.barrels[i] + 1;
        cout << (t.barrels.size() > 6 ? ", ..." : "") << "\n";
    }

    // Simulate the poison in the given barrel.
    vector<int> deathDay(testers, -1);
    for (const auto& t : p.schedule)
        for (int b : t.barrels)
            if (b == poisoned - 1) deathDay[t.tester] = t.day + DEATH_DELAY;

    cout << "\nSimulation (poison in barrel " << poisoned << "):\n";
    for (int t = 0; t < testers; ++t) {
        cout << "  Tester " << t + 1 << ": ";
        if (deathDay[t] < 0) cout << "alive\n";
        else cout << "died on day " << deathDay[t] << "\n";
    }
    int found = p.decoder(deathDay) + 1;
    cout << "\nDecoder result: barrel " << found
         << (found == poisoned ? "  (CORRECT)" : "  (WRONG)") << "\n";

    // Check every possible poisoned barrel.
    int correct = 0;
    for (int x = 0; x < BARRELS; ++x) {
        vector<int> dd(testers, -1);
        for (const auto& t : p.schedule)
            for (int b : t.barrels) if (b == x) dd[t.tester] = t.day + DEATH_DELAY;
        correct += (p.decoder(dd) == x);
    }
    cout << "Plan checked on all barrels: " << correct << " / " << BARRELS << " correct\n";
    return 0;
}
