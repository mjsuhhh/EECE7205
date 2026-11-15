// Longest palindromic subsequence. L[i][j] is the length of the LPS of s[i..j].
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

struct Result {
    int length;
    vector<vector<int>> L;
    string subseq;
    int equalEnds;   // times the two ends matched on a substring of length >= 2
};

string recover(const vector<vector<int>>& L, const string& s, int i, int j) {
    if (i > j) return "";
    if (i == j) return string(1, s[i]);
    if (s[i] == s[j])
        return s[i] + recover(L, s, i + 1, j - 1) + s[j];
    // On a tie, drop the left end. Either choice has the same length.
    if (L[i + 1][j] >= L[i][j - 1]) return recover(L, s, i + 1, j);
    return recover(L, s, i, j - 1);
}

Result lps(const string& s) {
    int n = s.size();
    Result out;
    out.L.assign(n, vector<int>(n, 0));   // i > j stays 0: the empty string
    out.equalEnds = 0;
    if (n == 0) {
        out.length = 0;
        return out;
    }
    for (int i = 0; i < n; i++)
        out.L[i][i] = 1;                  // one character is a palindrome
    for (int len = 2; len <= n; len++) {
        for (int i = 0; i <= n - len; i++) {
            int j = i + len - 1;
            if (s[i] == s[j]) {
                out.equalEnds++;
                // len == 2 reads L[i+1][i], which is 0, so a matching pair has length 2
                out.L[i][j] = out.L[i + 1][j - 1] + 2;
            } else {
                out.L[i][j] = max(out.L[i + 1][j], out.L[i][j - 1]);
            }
        }
    }
    out.length = out.L[0][n - 1];
    out.subseq = recover(out.L, s, 0, n - 1);
    return out;
}

bool isPalindrome(const string& t) {
    int i = 0, j = (int)t.size() - 1;
    while (i < j) {
        if (t[i] != t[j]) return false;
        i++;
        j--;
    }
    return true;
}

// t is a subsequence of s
bool isSubsequence(const string& s, const string& t) {
    int k = 0;
    for (char c : s) {
        if (k < (int)t.size() && c == t[k]) k++;
    }
    return k == (int)t.size();
}

void printCase(const string& s) {
    Result r = lps(s);
    int n = s.size();
    cout << "s = " << s << endl;
    cout << "L[i][j] (blank when i > j):" << endl;
    cout << "    ";
    for (int j = 0; j < n; j++) cout << s[j] << (j + 1 == n ? "" : " ");
    cout << endl;
    for (int i = 0; i < n; i++) {
        cout << s[i] << "  ";
        for (int j = 0; j < n; j++) {
            if (i > j) cout << ".";
            else cout << r.L[i][j];
            if (j + 1 != n) cout << " ";
        }
        cout << endl;
    }
    cout << "LPS length: " << r.length << endl;
    cout << "one subsequence: " << r.subseq << endl;
    cout << "equal-end cells (len >= 2): " << r.equalEnds << endl;
    if ((int)r.subseq.size() != r.length || !isPalindrome(r.subseq) || !isSubsequence(s, r.subseq)) {
        cerr << "recovered subsequence is not an LPS of " << s << endl;
        exit(1);
    }
}

int main() {
    printCase("BBABCBCAB");
    cout << endl;
    printCase("AGBDBA");
    cout << endl;
    printCase("A");
    printCase("AB");
    printCase("AA");

    if (lps("BBABCBCAB").length != 7) return 1;
    if (lps("AGBDBA").length != 5) return 1;
    if (lps("A").length != 1 || lps("A").subseq != "A") return 1;
    if (lps("AB").length != 1) return 1;
    if (lps("AA").length != 2 || lps("AA").subseq != "AA") return 1;
    // LCS of s and its reverse has the same length.
    string s = "BBABCBCAB";
    string rev(s.rbegin(), s.rend());
    int n = s.size();
    vector<vector<int>> dp(n + 1, vector<int>(n + 1, 0));
    for (int i = 1; i <= n; i++)
        for (int j = 1; j <= n; j++)
            dp[i][j] = (s[i - 1] == rev[j - 1]) ? dp[i - 1][j - 1] + 1
                                                 : max(dp[i - 1][j], dp[i][j - 1]);
    if (dp[n][n] != lps(s).length) {
        cerr << "LPS length disagrees with LCS of the reverse" << endl;
        return 1;
    }
    cout << "LCS with reverse: " << dp[n][n] << endl;
    return 0;
}
