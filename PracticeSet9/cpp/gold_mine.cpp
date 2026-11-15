// Gold mine: most gold collected moving only right, right-up, or right-down.
#include <iostream>
#include <utility>
#include <vector>
#include <algorithm>
using namespace std;

struct Result {
    int answer;
    vector<vector<int>> gold;
    vector<pair<int, int>> path;
};

// gold[i][j] = most gold collectible starting from cell (i, j).
// Ties keep the earlier option: right, then right-up, then right-down.
Result goldMine(const vector<vector<int>>& mine) {
    int m = mine.size(), n = mine[0].size();
    vector<vector<int>> gold(m, vector<int>(n, 0));
    for (int i = 0; i < m; i++)
        gold[i][n - 1] = mine[i][n - 1];                 // last column: nowhere to go
    for (int j = n - 2; j >= 0; j--) {
        for (int i = 0; i < m; i++) {
            int best = gold[i][j + 1];                   // right
            if (i > 0) best = max(best, gold[i - 1][j + 1]);          // right-up
            if (i + 1 < m) best = max(best, gold[i + 1][j + 1]);      // right-down
            gold[i][j] = mine[i][j] + best;
        }
    }
    int start = 0;
    for (int i = 1; i < m; i++)
        if (gold[i][0] > gold[start][0]) start = i;

    Result out;
    out.answer = gold[start][0];
    out.gold = gold;
    int i = start;
    for (int j = 0; j < n; j++) {
        out.path.push_back({i, j});
        if (j == n - 1) break;
        int next = i;
        int best = gold[i][j + 1];
        if (i > 0 && gold[i - 1][j + 1] > best) {
            best = gold[i - 1][j + 1];
            next = i - 1;
        }
        if (i + 1 < m && gold[i + 1][j + 1] > best) {
            best = gold[i + 1][j + 1];
            next = i + 1;
        }
        i = next;
    }
    return out;
}

void printMine(const string& title, const vector<vector<int>>& mine) {
    Result r = goldMine(mine);
    cout << title << endl;
    cout << "gold table:" << endl;
    for (int i = 0; i < (int)r.gold.size(); i++) {
        for (int j = 0; j < (int)r.gold[i].size(); j++)
            cout << r.gold[i][j] << (j + 1 == (int)r.gold[i].size() ? "" : " ");
        cout << endl;
    }
    cout << "most gold: " << r.answer << endl;
    cout << "path:";
    int sum = 0;
    for (auto [i, j] : r.path) {
        cout << " (" << i << "," << j << ")=" << mine[i][j];
        sum += mine[i][j];
    }
    cout << endl;
    cout << "path sum: " << sum << endl;
    if (sum != r.answer) {
        cerr << "path does not match the table" << endl;
        exit(1);
    }
}

int main() {
    vector<vector<int>> example = {{1, 3, 3},
                                    {2, 1, 4},
                                    {0, 6, 4}};
    vector<vector<int>> second = {{1, 3, 1, 5},
                                   {2, 2, 4, 1},
                                   {5, 0, 2, 3},
                                   {0, 6, 1, 2}};
    printMine("example mine", example);
    cout << endl;
    printMine("second mine", second);

    if (goldMine(example).answer != 12 || goldMine(second).answer != 16) {
        cerr << "expected 12 and 16" << endl;
        return 1;
    }
    // One column: the miner takes the richest cell and stops.
    if (goldMine({{4}, {1}, {7}}).answer != 7) return 1;
    // One row: the only move is right, so the answer is the row sum.
    if (goldMine({{1, 2, 3}}).answer != 6) return 1;
    return 0;
}
