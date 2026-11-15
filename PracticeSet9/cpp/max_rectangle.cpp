// Maximum-sum rectangle. Fix the left and right columns, then Kadane on the row sums.
#include <algorithm>
#include <iostream>
#include <vector>
#include <climits>
using namespace std;

struct Rect {
    int sum;
    int top, bottom, left, right;
};

struct Kadane {
    int sum;
    int top, bottom;
};

// Best contiguous sum of a[0..m-1], and the row range that produces it.
// A new block starts when extending the previous one is worse than a[i] alone.
Kadane kadane(const vector<int>& a) {
    int cur = a[0];
    Kadane best{a[0], 0, 0};
    int tempTop = 0;
    for (int i = 1; i < (int)a.size(); i++) {
        if (cur + a[i] < a[i]) {
            cur = a[i];
            tempTop = i;
        } else {
            cur = cur + a[i];
        }
        if (cur > best.sum) {
            best.sum = cur;
            best.top = tempTop;
            best.bottom = i;
        }
    }
    return best;
}

Rect maxRectangle(const vector<vector<int>>& A) {
    int m = A.size(), n = A[0].size();
    Rect best{INT_MIN, 0, 0, 0, 0};
    for (int l = 0; l < n; l++) {
        vector<int> temp(m, 0);                  // row sums of columns l..r
        for (int r = l; r < n; r++) {
            for (int i = 0; i < m; i++)
                temp[i] += A[i][r];              // add column r; do not re-add l..r-1
            Kadane k = kadane(temp);
            if (k.sum > best.sum)
                best = {k.sum, k.top, k.bottom, l, r};
        }
    }
    return best;
}

int brute(const vector<vector<int>>& A) {
    int m = A.size(), n = A[0].size(), best = INT_MIN;
    for (int top = 0; top < m; top++)
        for (int bottom = top; bottom < m; bottom++)
            for (int left = 0; left < n; left++)
                for (int right = left; right < n; right++) {
                    int sum = 0;
                    for (int i = top; i <= bottom; i++)
                        for (int j = left; j <= right; j++)
                            sum += A[i][j];
                    best = max(best, sum);
                }
    return best;
}

void traceColumns(const vector<vector<int>>& A, int l, int r) {
    int m = A.size();
    vector<int> temp(m, 0);
    cout << "row sums for columns " << l << ".." << r << ":";
    for (int i = 0; i < m; i++) {
        for (int j = l; j <= r; j++) temp[i] += A[i][j];
        cout << " " << temp[i];
    }
    cout << endl;
    int cur = temp[0], best = temp[0];
    cout << "row " << 0 << "  sum " << temp[0] << "  cur " << cur << "  best " << best << endl;
    int tempTop = 0, top = 0, bottom = 0;
    for (int i = 1; i < m; i++) {
        if (cur + temp[i] < temp[i]) {
            cur = temp[i];
            tempTop = i;
        } else {
            cur = cur + temp[i];
        }
        if (cur > best) {
            best = cur;
            top = tempTop;
            bottom = i;
        }
        cout << "row " << i << "  sum " << temp[i] << "  cur " << cur << "  best " << best << endl;
    }
    cout << "best rows " << top << ".." << bottom << "  sum " << best << endl;
}

int main() {
    vector<vector<int>> A = {{1, 2, -1, -4, -20},
                              {-8, -3, 4, 2, 1},
                              {3, 8, 10, 1, 3},
                              {-4, -1, 1, 7, -6}};
    cout << "Kadane trace for l = 1, r = 3" << endl;
    traceColumns(A, 1, 3);
    cout << endl;

    Rect ans = maxRectangle(A);
    cout << "maximum sum: " << ans.sum << endl;
    cout << "rectangle corners: top-left (" << ans.top << "," << ans.left
         << "), bottom-right (" << ans.bottom << "," << ans.right << ")" << endl;
    cout << "rows " << ans.top << ".." << ans.bottom
         << ", columns " << ans.left << ".." << ans.right << endl;

    int check = 0;
    for (int i = ans.top; i <= ans.bottom; i++)
        for (int j = ans.left; j <= ans.right; j++)
            check += A[i][j];
    cout << "sum of those cells: " << check << endl;
    int every = brute(A);
    cout << "every rectangle, summed from scratch: " << every << endl;
    if (ans.sum != 29 || check != 29 || every != 29) return 1;

    // All negative: the answer is the largest single cell, not 0.
    vector<vector<int>> neg = {{-5, -2}, {-8, -3}};
    Rect nans = maxRectangle(neg);
    if (nans.sum != -2 || brute(neg) != -2) return 1;
    cout << "all-negative 2x2: " << nans.sum
         << " at (" << nans.top << "," << nans.left << ")" << endl;

    // One cell.
    if (maxRectangle({{4}}).sum != 4) return 1;
    return 0;
}
