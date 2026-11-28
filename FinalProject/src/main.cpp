// Academic Advising and Course Planning Tool
// Two planners: clause-count topological packing, and backtracking.
// Records live in vectors. The BST, queue, insertion sort, and both searches
// are written here.

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct Member {
    int index = -1;
    bool concurrent = false;
};

struct Course {
    string code;
    string title;
    int credits = 0;
    bool fall = false;
    bool spring = false;
    bool required = false;
    int exact = -1; // if set, offered only in this semester (experiment chains)
    vector<vector<Member>> clauses;
};

struct Plan {
    vector<int> termOf;
    int span = 0;
    int preference = 0;
    bool ok = false;
    long long nodes = 0;
    string why;
};

struct Node {
    string key;
    int index = -1;
    Node* left = nullptr;
    Node* right = nullptr;
};

static void freeTree(Node* n) {
    if (!n) return;
    freeTree(n->left);
    freeTree(n->right);
    delete n;
}

static Node* insertNode(Node* n, const string& key, int index, bool& dup) {
    if (!n) {
        Node* created = new Node();
        created->key = key;
        created->index = index;
        return created;
    }
    if (key == n->key) {
        dup = true;
        return n;
    }
    if (key < n->key) n->left = insertNode(n->left, key, index, dup);
    else n->right = insertNode(n->right, key, index, dup);
    return n;
}

static const Node* searchNode(const Node* n, const string& key) {
    if (!n) return nullptr;
    if (key == n->key) return n;
    if (key < n->key) return searchNode(n->left, key);
    return searchNode(n->right, key);
}

static vector<string> split(const string& s, char delim) {
    vector<string> out;
    string cur;
    for (char ch : s) {
        if (ch == delim) {
            out.push_back(cur);
            cur.clear();
        } else if (ch != '\r') {
            cur.push_back(ch);
        }
    }
    out.push_back(cur);
    return out;
}

static string trim(string s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
    size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
    return s.substr(i);
}

struct Catalog {
    vector<Course> courses;
    Node* root = nullptr;
    string error;

    Catalog() = default;
    Catalog(const Catalog&) = delete;
    Catalog& operator=(const Catalog&) = delete;
    Catalog(Catalog&& other) noexcept
        : courses(std::move(other.courses)), root(other.root), error(std::move(other.error)) {
        other.root = nullptr;
    }
    Catalog& operator=(Catalog&& other) noexcept {
        if (this != &other) {
            freeTree(root);
            courses = std::move(other.courses);
            root = other.root;
            error = std::move(other.error);
            other.root = nullptr;
        }
        return *this;
    }
    ~Catalog() { freeTree(root); }

    int indexOf(const string& code) const {
        const Node* n = searchNode(root, code);
        return n ? n->index : -1;
    }

    bool load(const string& path) {
        ifstream in(path);
        if (!in) {
            error = "Cannot open catalog: " + path;
            return false;
        }
        string line;
        if (!getline(in, line)) {
            error = "Catalog is empty: " + path;
            return false;
        }
        int row = 1;
        while (getline(in, line)) {
            ++row;
            if (trim(line).empty()) continue;
            auto fields = split(line, ',');
            if (fields.size() != 6) {
                error = "Row " + to_string(row) + " needs 6 fields";
                return false;
            }
            Course c;
            c.code = trim(fields[0]);
            c.title = trim(fields[1]);
            try {
                c.credits = stoi(trim(fields[2]));
            } catch (...) {
                error = "Row " + to_string(row) + " has a bad credit value";
                return false;
            }
            if (c.credits < 0) {
                error = "Row " + to_string(row) + " has negative credits";
                return false;
            }
            string offered = trim(fields[3]);
            if (offered == "F") c.fall = true;
            else if (offered == "S") c.spring = true;
            else if (offered == "FS") {
                c.fall = true;
                c.spring = true;
            } else {
                error = "Row " + to_string(row) + " has a bad term code";
                return false;
            }
            string req = trim(fields[4]);
            if (req != "0" && req != "1") {
                error = "Row " + to_string(row) + " has a bad required flag";
                return false;
            }
            c.required = req == "1";
            if (c.code.empty()) {
                error = "Row " + to_string(row) + " has an empty code";
                return false;
            }
            bool dup = false;
            root = insertNode(root, c.code, (int)courses.size(), dup);
            if (dup) {
                error = "Duplicate code " + c.code + " on row " + to_string(row);
                return false;
            }
            courses.push_back(std::move(c));
            // clauses parsed after every code exists
            courses.back().title = courses.back().title; // keep
            // stash raw clauses in title? no, store raw in a side vector
        }
        // second pass: file was consumed. Re-read for clauses.
        return parseClauses(path);
    }

    bool parseClauses(const string& path) {
        ifstream in(path);
        string line;
        getline(in, line);
        int row = 1;
        size_t i = 0;
        while (getline(in, line)) {
            ++row;
            if (trim(line).empty()) continue;
            auto fields = split(line, ',');
            string raw = trim(fields[5]);
            if (raw.empty()) {
                ++i;
                continue;
            }
            for (const string& clauseText : split(raw, ';')) {
                vector<Member> clause;
                for (const string& tokRaw : split(clauseText, '+')) {
                    string tok = trim(tokRaw);
                    if (tok.empty()) {
                        error = "Row " + to_string(row) + " has an empty clause member";
                        return false;
                    }
                    bool concurrent = false;
                    if (tok.back() == '@') {
                        concurrent = true;
                        tok.pop_back();
                    }
                    int idx = indexOf(tok);
                    if (idx < 0) {
                        error = "Row " + to_string(row) + " names unknown course " + tok;
                        return false;
                    }
                    clause.push_back(Member{idx, concurrent});
                }
                courses[i].clauses.push_back(clause);
            }
            ++i;
        }
        return true;
    }
};

struct Student {
    string id;
    vector<bool> completed;
    int cap = 0;
    vector<int> prefer;
    string error;

    bool load(const string& path, const Catalog& cat) {
        ifstream in(path);
        if (!in) {
            error = "Cannot open student file: " + path;
            return false;
        }
        string line;
        if (!getline(in, line)) {
            error = "Student file is empty: " + path;
            return false;
        }
        if (!getline(in, line)) {
            error = "Student file has no record: " + path;
            return false;
        }
        auto fields = split(line, ',');
        if (fields.size() != 4) {
            error = "Student row needs 4 fields";
            return false;
        }
        id = trim(fields[0]);
        completed.assign(cat.courses.size(), false);
        for (const string& codeRaw : split(fields[1], ';')) {
            string code = trim(codeRaw);
            if (code.empty()) continue;
            int idx = cat.indexOf(code);
            if (idx < 0) {
                error = "Unknown completed course " + code;
                return false;
            }
            completed[idx] = true;
        }
        try {
            cap = stoi(trim(fields[2]));
        } catch (...) {
            error = "Bad credit cap";
            return false;
        }
        if (cap < 0) {
            error = "Negative credit cap";
            return false;
        }
        for (const string& codeRaw : split(fields[3], ';')) {
            string code = trim(codeRaw);
            if (code.empty()) continue;
            int idx = cat.indexOf(code);
            if (idx < 0) {
                error = "Unknown preferred course " + code;
                return false;
            }
            prefer.push_back(idx);
        }
        return true;
    }
};

static bool offeredIn(const Course& c, int semester) {
    if (c.exact > 0) return semester == c.exact;
    if (semester % 2 == 1) return c.fall;
    return c.spring;
}

static bool clauseOk(const vector<Member>& clause, int semester,
                     const vector<int>& termOf, const vector<bool>& done) {
    for (const Member& m : clause) {
        if (done[m.index]) continue;
        int t = termOf[m.index];
        if (t < 0) return false;
        if (m.concurrent) {
            if (t > semester) return false;
        } else if (t >= semester) {
            return false;
        }
    }
    return true;
}

static bool unlocked(const Course& c, int semester, const vector<int>& termOf,
                     const vector<bool>& done) {
    if (c.clauses.empty()) return true;
    for (const auto& clause : c.clauses) {
        if (clauseOk(clause, semester, termOf, done)) return true;
    }
    return false;
}

static int preferenceOf(const vector<int>& termOf, const vector<int>& prefer) {
    int sum = 0;
    for (int p : prefer) {
        if (termOf[p] > 0) sum += termOf[p];
    }
    return sum;
}

static int spanOf(const vector<int>& termOf) {
    int span = 0;
    for (int t : termOf) span = max(span, t);
    return span;
}

// Courses that must be scheduled: required and preferred, then one closing
// clause for anything still locked. The first clause is the one closed.
static vector<int> mustTake(const Catalog& cat, const Student& st, string& why) {
    const int n = (int)cat.courses.size();
    vector<char> in(n, 0);
    vector<int> must;
    auto add = [&](int i) {
        if (st.completed[i] || in[i]) return;
        in[i] = 1;
        must.push_back(i);
    };
    for (int i = 0; i < n; ++i) {
        if (cat.courses[i].required) add(i);
    }
    for (int p : st.prefer) add(p);
    bool changed = true;
    while (changed) {
        changed = false;
        vector<int> snapshot = must;
        for (int c : snapshot) {
            const Course& course = cat.courses[c];
            if (course.clauses.empty()) continue;
            bool any = false;
            for (const auto& clause : course.clauses) {
                bool covered = true;
                for (const Member& m : clause) {
                    if (!st.completed[m.index] && !in[m.index]) covered = false;
                }
                if (covered) any = true;
            }
            if (any) continue;
            for (const Member& m : course.clauses.front()) {
                if (!st.completed[m.index] && !in[m.index]) {
                    add(m.index);
                    changed = true;
                }
            }
        }
    }
    if (must.empty()) why.clear();
    return must;
}

// Clause-count order. Concurrent members count, so a corequisite is ordered
// before the course that needs it. Placement still allows the same semester.
static bool topologicalOrder(const Catalog& cat, const Student& st,
                             const vector<int>& must, vector<int>& order, string& why) {
    const int n = (int)cat.courses.size();
    vector<char> needed(n, 0);
    for (int i : must) needed[i] = 1;
    vector<vector<int>> left(n);
    struct Watch { int owner; int clause; };
    vector<vector<Watch>> watch(n);
    for (int i : must) {
        for (int ci = 0; ci < (int)cat.courses[i].clauses.size(); ++ci) {
            int count = 0;
            for (const Member& m : cat.courses[i].clauses[ci]) {
                if (!st.completed[m.index]) {
                    ++count;
                    watch[m.index].push_back(Watch{i, ci});
                }
            }
            left[i].push_back(count);
        }
    }
    vector<int> ready;
    auto consider = [&](int i) {
        if (!needed[i]) return;
        bool go = cat.courses[i].clauses.empty();
        for (int count : left[i]) {
            if (count == 0) go = true;
        }
        if (!go) return;
        for (int r : ready) {
            if (r == i) return;
        }
        // insertion by course code
        auto pos = ready.begin();
        while (pos != ready.end() && cat.courses[*pos].code < cat.courses[i].code) ++pos;
        ready.insert(pos, i);
    };
    for (int i : must) consider(i);
    vector<char> taken(n, 0);
    while (!ready.empty()) {
        int c = ready.front();
        ready.erase(ready.begin());
        if (taken[c]) continue;
        taken[c] = 1;
        order.push_back(c);
        for (const Watch& w : watch[c]) {
            if (left[w.owner][w.clause] > 0) --left[w.owner][w.clause];
            consider(w.owner);
        }
    }
    if ((int)order.size() != (int)must.size()) {
        why = "cycle or missing prerequisite";
        return false;
    }
    return true;
}

static Plan greedyPlan(const Catalog& cat, const Student& st, int semesters) {
    Plan plan;
    plan.termOf.assign(cat.courses.size(), -1);
    vector<int> must = mustTake(cat, st, plan.why);
    if (must.empty()) {
        plan.ok = true;
        plan.span = 0;
        return plan;
    }
    vector<int> order;
    if (!topologicalOrder(cat, st, must, order, plan.why)) {
        plan.ok = false;
        return plan;
    }
    vector<int> load(semesters + 1, 0);
    for (int c : order) {
        bool placed = false;
        const Course& course = cat.courses[c];
        for (int s = 1; s <= semesters; ++s) {
            ++plan.nodes;
            if (!offeredIn(course, s)) continue;
            if (load[s] + course.credits > st.cap) continue;
            if (!unlocked(course, s, plan.termOf, st.completed)) continue;
            plan.termOf[c] = s;
            load[s] += course.credits;
            placed = true;
            break;
        }
        if (!placed) {
            plan.ok = false;
            plan.why = "no semester fits " + course.code;
            plan.termOf.assign(cat.courses.size(), -1);
            return plan;
        }
    }
    plan.ok = true;
    plan.span = spanOf(plan.termOf);
    plan.preference = preferenceOf(plan.termOf, st.prefer);
    return plan;
}

static void searchRec(const Catalog& cat, const Student& st, const vector<int>& order,
                      int i, vector<int>& termOf, vector<int>& load, Plan& best, int semesters,
                      chrono::steady_clock::time_point deadline, bool& timedOut) {
    if (timedOut) return;
    if ((best.nodes & 4095) == 0 && chrono::steady_clock::now() > deadline) {
        timedOut = true;
        return;
    }
    ++best.nodes;
    if (i == (int)order.size()) {
        int span = spanOf(termOf);
        int pref = preferenceOf(termOf, st.prefer);
        if (!best.ok || span < best.span || (span == best.span && pref < best.preference)) {
            best.ok = true;
            best.span = span;
            best.preference = pref;
            best.termOf = termOf;
        }
        return;
    }
    int c = order[i];
    const Course& course = cat.courses[c];
    for (int s = 1; s <= semesters; ++s) {
        if (best.ok && s > best.span) return;
        if (!offeredIn(course, s)) continue;
        if (load[s] + course.credits > st.cap) continue;
        if (!unlocked(course, s, termOf, st.completed)) continue;
        termOf[c] = s;
        load[s] += course.credits;
        searchRec(cat, st, order, i + 1, termOf, load, best, semesters, deadline, timedOut);
        load[s] -= course.credits;
        termOf[c] = -1;
        if (timedOut) return;
    }
}

static Plan backtrackPlan(const Catalog& cat, const Student& st, int semesters, int capMs) {
    Plan best;
    best.termOf.assign(cat.courses.size(), -1);
    best.span = semesters + 1;
    vector<int> must = mustTake(cat, st, best.why);
    if (must.empty()) {
        best.ok = true;
        best.span = 0;
        best.nodes = 1;
        return best;
    }
    vector<int> order;
    string why;
    if (!topologicalOrder(cat, st, must, order, why)) {
        best.ok = false;
        best.why = why;
        best.span = 0;
        return best;
    }
    vector<int> termOf(cat.courses.size(), -1);
    vector<int> load(semesters + 1, 0);
    bool timedOut = false;
    auto deadline = chrono::steady_clock::now() + chrono::milliseconds(capMs);
    searchRec(cat, st, order, 0, termOf, load, best, semesters, deadline, timedOut);
    if (timedOut && !best.ok) {
        best.why = "time cap";
        best.span = 0;
        return best;
    }
    if (!best.ok) {
        best.why = "no plan";
        best.span = 0;
        return best;
    }
    if (timedOut) best.why = "time cap; best plan so far";
    return best;
}

struct Check {
    bool ok = false;
    string why;
};

static Check verifyPlan(const Catalog& cat, const Student& st, const Plan& plan) {
    Check out;
    if (!plan.ok) {
        out.why = "planner failed: " + plan.why;
        return out;
    }
    vector<int> must = mustTake(cat, st, out.why);
    vector<int> load(plan.termOf.size() + 2, 0);
    for (int i : must) {
        int t = plan.termOf[i];
        if (t < 0) {
            out.why = cat.courses[i].code + " was not placed";
            return out;
        }
        if (!offeredIn(cat.courses[i], t)) {
            out.why = cat.courses[i].code + " is not offered in semester " + to_string(t);
            return out;
        }
        if (!unlocked(cat.courses[i], t, plan.termOf, st.completed)) {
            out.why = cat.courses[i].code + " breaks a prerequisite";
            return out;
        }
        load[t] += cat.courses[i].credits;
        if (load[t] > st.cap) {
            out.why = "credit cap exceeded in semester " + to_string(t);
            return out;
        }
    }
    int span = spanOf(plan.termOf);
    if (span != plan.span) {
        out.why = "recorded span does not match the placements";
        return out;
    }
    out.ok = true;
    return out;
}

static void printPlan(const Catalog& cat, const Plan& plan, const string& name) {
    cout << name;
    if (!plan.ok) {
        cout << " failed: " << plan.why << "\n";
        return;
    }
    cout << " span " << plan.span << ", preference " << plan.preference
         << ", nodes " << plan.nodes << "\n";
    vector<pair<int, int>> rows;
    for (int i = 0; i < (int)cat.courses.size(); ++i) {
        if (plan.termOf[i] > 0) rows.push_back({plan.termOf[i], i});
    }
    for (size_t a = 1; a < rows.size(); ++a) {
        auto key = rows[a];
        size_t b = a;
        while (b > 0 && (rows[b - 1].first > key.first ||
                         (rows[b - 1].first == key.first &&
                          cat.courses[rows[b - 1].second].code > cat.courses[key.second].code))) {
            rows[b] = rows[b - 1];
            --b;
        }
        rows[b] = key;
    }
    for (auto [s, i] : rows) {
        string term = (s % 2 == 1) ? "Fall" : "Spring";
        int year = (s + 1) / 2;
        cout << "  " << term << " " << year << "  " << cat.courses[i].code
             << "  " << cat.courses[i].credits << "cr  " << cat.courses[i].title << "\n";
    }
}

static bool savePlan(const string& path, const Catalog& cat, const Plan& plan) {
    ofstream out(path);
    if (!out) return false;
    out << "semester,code,title,credits\n";
    vector<pair<int, int>> rows;
    for (int i = 0; i < (int)cat.courses.size(); ++i) {
        if (plan.termOf[i] > 0) rows.push_back({plan.termOf[i], i});
    }
    for (size_t a = 1; a < rows.size(); ++a) {
        auto key = rows[a];
        size_t b = a;
        while (b > 0 && rows[b - 1] > key) {
            rows[b] = rows[b - 1];
            --b;
        }
        rows[b] = key;
    }
    for (auto [s, i] : rows) {
        out << s << "," << cat.courses[i].code << "," << cat.courses[i].title
            << "," << cat.courses[i].credits << "\n";
    }
    return true;
}

static int failCount = 0;

static void expect(bool cond, const string& name, const string& detail) {
    cout << (cond ? "PASS  " : "FAIL  ") << name;
    if (!detail.empty()) cout << "  " << detail;
    cout << "\n";
    if (!cond) ++failCount;
}

static void testLookup() {
    Catalog cat;
    bool ok = cat.load("data/catalog.csv");
    expect(ok, "T1 load catalog", ok ? "" : cat.error);
    int idx = cat.indexOf("EECE2560");
    expect(idx >= 0, "T1 code present", "");
    if (idx < 0) return;
    const Course& c = cat.courses[idx];
    expect(c.credits == 4, "T1 credits", "got " + to_string(c.credits));
    expect(c.clauses.size() == 2, "T1 two clauses", "got " + to_string(c.clauses.size()));
    if (c.clauses.size() == 2) {
        expect(cat.courses[c.clauses[0][0].index].code == "EECE2160", "T1 first clause EECE2160", "");
        expect(!c.clauses[0][0].concurrent, "T1 EECE2160 is strict", "");
        expect(cat.courses[c.clauses[1][0].index].code == "CS1500", "T1 second clause CS1500", "");
    }
}

static void testUnlock() {
    Catalog cat;
    cat.load("data/catalog.csv");
    Student st;
    expect(st.load("data/student_cap8.csv", cat), "T2 load student", st.error);
    int a = cat.indexOf("EECE2560");
    int b = cat.indexOf("EECE2322");
    int done = cat.indexOf("EECE2160");
    vector<int> term(cat.courses.size(), -1);
    expect(st.completed[done], "T2 EECE2160 completed", "");
    expect(unlocked(cat.courses[a], 1, term, st.completed), "T2 EECE2560 unlocked", "");
    expect(unlocked(cat.courses[b], 1, term, st.completed), "T2 EECE2322 unlocked", "");
}

static string placeStr(const Catalog& cat, const Plan& plan) {
    string s;
    vector<pair<int, string>> rows;
    for (int i = 0; i < (int)cat.courses.size(); ++i) {
        if (plan.termOf[i] > 0) rows.push_back({plan.termOf[i], cat.courses[i].code});
    }
    for (size_t a = 1; a < rows.size(); ++a) {
        auto key = rows[a];
        size_t b = a;
        while (b > 0 && rows[b - 1] > key) {
            rows[b] = rows[b - 1];
            --b;
        }
        rows[b] = key;
    }
    for (auto [sem, code] : rows) {
        if (!s.empty()) s += " ";
        s += code + "@" + to_string(sem);
    }
    return s;
}

static void testPqr() {
    Catalog cat;
    expect(cat.load("data/pqr.csv"), "T3 load pqr", cat.error);
    Student st;
    expect(st.load("data/student_pqr.csv", cat), "T3 load student", st.error);
    Plan g = greedyPlan(cat, st, 8);
    Plan b = backtrackPlan(cat, st, 8, 2000);
    Check cg = verifyPlan(cat, st, g);
    Check cb = verifyPlan(cat, st, b);
    expect(cg.ok, "T3 greedy verifies", cg.why);
    expect(cb.ok, "T3 backtracking verifies", cb.why);
    int r = cat.indexOf("R");
    int q = cat.indexOf("Q");
    bool orderOk = g.ok && b.ok && g.termOf[r] > g.termOf[q] && b.termOf[r] > b.termOf[q];
    expect(orderOk, "T3 R after Q", "greedy " + placeStr(cat, g) + " back " + placeStr(cat, b));
    expect(g.ok && g.span == 4, "T4 greedy span 4", "span " + to_string(g.span) + " " + placeStr(cat, g));
    expect(b.ok && b.span == 3, "T4 backtracking span 3", "span " + to_string(b.span) + " " + placeStr(cat, b));
    expect(g.ok && placeStr(cat, g) == "P@1 Q@3 R@4", "T4 greedy order", placeStr(cat, g));
    expect(b.ok && placeStr(cat, b) == "Q@1 R@2 P@3", "T4 backtracking order", placeStr(cat, b));
}

static void testDoneAndCap() {
    Catalog cat;
    cat.load("data/catalog.csv");
    Student done;
    expect(done.load("data/student_done.csv", cat), "T5 load", done.error);
    Plan g = greedyPlan(cat, done, 16);
    Plan b = backtrackPlan(cat, done, 16, 2000);
    expect(g.ok && g.span == 0, "T5 greedy empty", "span " + to_string(g.span));
    expect(b.ok && b.span == 0, "T5 backtracking empty", "span " + to_string(b.span));
    Student zero;
    expect(zero.load("data/student_cap0.csv", cat), "T6 load", zero.error);
    Plan gz = greedyPlan(cat, zero, 16);
    Plan bz = backtrackPlan(cat, zero, 16, 2000);
    expect(!gz.ok, "T6 greedy fails on cap 0", gz.why);
    expect(!bz.ok, "T6 backtracking fails on cap 0", bz.why);
}

static void testBadFiles() {
    Catalog dup;
    // built in the test directory by the script, or written here
    ofstream out("output/dup.csv");
    out << "code,title,credits,offered,required,clauses\n";
    out << "EECE2560,One,4,FS,1,\n";
    out << "EECE2560,Two,4,FS,1,\n";
    out.close();
    expect(!dup.load("output/dup.csv"), "T7 duplicate rejected", dup.error);

    ofstream bad("output/unknown.csv");
    bad << "code,title,credits,offered,required,clauses\n";
    bad << "EECE2560,Algorithms,4,FS,1,EECE9999\n";
    bad.close();
    Catalog unk;
    expect(!unk.load("output/unknown.csv"), "T8 unknown clause rejected", unk.error);
    expect(unk.error.find("EECE9999") != string::npos, "T8 names EECE9999", unk.error);

    Catalog cyc;
    expect(cyc.load("data/cycle.csv"), "T9 load cycle", cyc.error);
    Student st;
    expect(st.load("data/student_cycle.csv", cyc), "T9 load student", st.error);
    Plan g = greedyPlan(cyc, st, 8);
    Plan b = backtrackPlan(cyc, st, 8, 2000);
    expect(!g.ok, "T9 greedy refuses cycle", g.why);
    expect(!b.ok, "T9 backtracking refuses cycle", b.why);
}

static void testDegree() {
    Catalog cat;
    expect(cat.load("data/catalog.csv"), "degree load", cat.error);
    Student st;
    expect(st.load("data/student_cap16.csv", cat), "degree student", st.error);
    Plan g = greedyPlan(cat, st, 16);
    Plan b = backtrackPlan(cat, st, 16, 2000);
    Check cg = verifyPlan(cat, st, g);
    Check cb = verifyPlan(cat, st, b);
    expect(cg.ok, "degree greedy verifies", cg.why + " " + placeStr(cat, g));
    expect(cb.ok, "degree backtracking verifies", cb.why + " " + placeStr(cat, b));
    expect(g.ok && b.ok && b.span <= g.span, "degree backtracking span is not worse",
           "greedy " + to_string(g.span) + " back " + to_string(b.span));
}

static void runTests() {
    failCount = 0;
    testLookup();
    testUnlock();
    testPqr();
    testDoneAndCap();
    testBadFiles();
    testDegree();
    cout << (failCount == 0 ? "ALL TESTS PASSED\n" : "FAILURES " + to_string(failCount) + "\n");
}

struct Trial {
    string family;
    int v = 0;
    string algo;
    double avgUs = 0;
    long long nodes = 0;
    int span = 0;
    bool capped = false;
};

static Catalog makeFamily(const string& family, int v) {
    Catalog cat;
    for (int i = 0; i < v; ++i) {
        Course c;
        c.code = "C" + to_string(i);
        c.title = c.code;
        c.credits = 1;
        c.required = true;
        if (family == "chain") {
            // one legal semester, so the first placement is the only one
            c.exact = i + 1;
            c.fall = true;
            c.spring = true;
        } else {
            c.fall = true;
            c.spring = true;
        }
        bool dup = false;
        cat.root = insertNode(cat.root, c.code, i, dup);
        cat.courses.push_back(c);
    }
    if (family == "chain") {
        for (int i = 1; i < v; ++i) {
            cat.courses[i].clauses.push_back({Member{i - 1, false}});
        }
    }
    return cat;
}

static Student familyStudent(const Catalog& cat, const string& family) {
    Student st;
    st.id = "EXP";
    st.completed.assign(cat.courses.size(), false);
    st.cap = (family == "cap1") ? 1 : 100000;
    return st;
}

static void runExperiments() {
    ofstream out("experiments/results.csv");
    out << "family,v,algorithm,avg_us,nodes,span,capped,runs\n";
    cout << "family  V  algorithm      avg_us   nodes     span  capped\n";
    const int runs = 7;
    struct Job { string family; int v; int semesters; int capMs; };
    vector<Job> jobs = {
        {"cap1", 6, 6, 2000},
        {"cap1", 8, 8, 2000},
        {"cap1", 9, 9, 2000},
        {"loose", 8, 4, 2000},
        {"loose", 10, 4, 2000},
        {"loose", 12, 4, 2000},
        {"chain", 20, 20, 2000},
        {"chain", 40, 40, 2000},
        {"chain", 80, 80, 2000},
    };
    for (const Job& job : jobs) {
        Catalog cat = makeFamily(job.family, job.v);
        Student st = familyStudent(cat, job.family);
        for (const char* algoName : {"greedy", "backtrack"}) {
            string algo = algoName;
            auto once = [&]() {
                if (algo == "greedy") return greedyPlan(cat, st, job.semesters);
                return backtrackPlan(cat, st, job.semesters, job.capMs);
            };
            Plan last = once();
            bool capped = last.why.find("time cap") != string::npos;
            int reps = 1;
            if (!capped) {
                auto probe0 = chrono::steady_clock::now();
                last = once();
                auto probe1 = chrono::steady_clock::now();
                double probe = chrono::duration<double, micro>(probe1 - probe0).count();
                if (probe < 200) reps = 4000;
            }
            double sum = 0;
            for (int r = 0; r < runs; ++r) {
                auto t0 = chrono::steady_clock::now();
                for (int k = 0; k < reps; ++k) last = once();
                auto t1 = chrono::steady_clock::now();
                sum += chrono::duration<double, micro>(t1 - t0).count() / reps;
                if (last.why.find("time cap") != string::npos) capped = true;
            }
            double avg = sum / runs;
            out << job.family << "," << job.v << "," << algo << "," << avg << ","
                << last.nodes << "," << last.span << "," << (capped ? 1 : 0) << "," << runs << "\n";
            cout << job.family << "  " << job.v << "  " << algo;
            cout << "  " << avg << "  " << last.nodes << "  " << last.span
                 << "  " << (capped ? "yes" : "no") << "\n";
        }
    }
}

static void showClauses(const Catalog& cat, const string& code) {
    int idx = cat.indexOf(code);
    if (idx < 0) {
        cout << "No course " << code << "\n";
        return;
    }
    const Course& c = cat.courses[idx];
    cout << c.code << "  " << c.credits << "cr  " << c.title << "\n";
    if (c.clauses.empty()) {
        cout << "  no prerequisites\n";
        return;
    }
    for (size_t i = 0; i < c.clauses.size(); ++i) {
        cout << "  clause " << (i + 1) << ":";
        for (const Member& m : c.clauses[i]) {
            cout << " " << cat.courses[m.index].code;
            if (m.concurrent) cout << " (concurrent)";
        }
        cout << "\n";
    }
}

static void menu() {
    Catalog cat;
    Student st;
    bool haveCat = false;
    bool haveSt = false;
    Plan greedy;
    Plan back;
    bool haveG = false;
    bool haveB = false;
    cout << "Academic Advising and Course Planning Tool\n";
    cout << "  1  Load catalog\n  2  Load a student record\n";
    cout << "  3  Show the prerequisite clauses for one course\n";
    cout << "  4  Plan with topological packing\n  5  Plan with backtracking\n";
    cout << "  6  Compare the two plans\n  7  Save the selected plan\n";
    cout << "  8  Run the timing series\n  9  Quit\n";
    while (true) {
        cout << "Enter a choice (1-9): " << flush;
        string line;
        if (!getline(cin, line)) break;
        line = trim(line);
        if (line.size() != 1 || line[0] < '1' || line[0] > '9') {
            cout << "Enter a number from 1 to 9\n";
            continue;
        }
        char choice = line[0];
        if (choice == '9') break;
        if (choice == '1') {
            cout << "Catalog path: " << flush;
            string path;
            if (!getline(cin, path)) break;
            Catalog next;
            if (!next.load(trim(path))) {
                cout << next.error << "\n";
                continue;
            }
            cat = std::move(next);
            haveCat = true;
            haveSt = false;
            haveG = haveB = false;
            cout << "Loaded " << cat.courses.size() << " courses\n";
        } else if (choice == '2') {
            if (!haveCat) {
                cout << "Load a catalog first\n";
                continue;
            }
            cout << "Student path: " << flush;
            string path;
            if (!getline(cin, path)) break;
            Student next;
            if (!next.load(trim(path), cat)) {
                cout << next.error << "\n";
                continue;
            }
            st = std::move(next);
            haveSt = true;
            haveG = haveB = false;
            cout << "Loaded student " << st.id << ", cap " << st.cap << "\n";
        } else if (choice == '3') {
            if (!haveCat) {
                cout << "Load a catalog first\n";
                continue;
            }
            cout << "Course code: " << flush;
            string code;
            if (!getline(cin, code)) break;
            showClauses(cat, trim(code));
        } else if (choice == '4' || choice == '5' || choice == '6') {
            if (!haveSt) {
                cout << "Load a student first\n";
                continue;
            }
            if (choice == '4' || choice == '6') {
                auto t0 = chrono::steady_clock::now();
                greedy = greedyPlan(cat, st, 16);
                auto t1 = chrono::steady_clock::now();
                haveG = true;
                printPlan(cat, greedy, "Greedy");
                Check ck = verifyPlan(cat, st, greedy);
                cout << "  verify: " << (ck.ok ? "pass" : ck.why) << "\n";
                cout << "  time_us " << chrono::duration<double, micro>(t1 - t0).count() << "\n";
            }
            if (choice == '5' || choice == '6') {
                auto t0 = chrono::steady_clock::now();
                back = backtrackPlan(cat, st, 16, 2000);
                auto t1 = chrono::steady_clock::now();
                haveB = true;
                printPlan(cat, back, "Backtracking");
                Check ck = verifyPlan(cat, st, back);
                cout << "  verify: " << (ck.ok ? "pass" : ck.why) << "\n";
                cout << "  time_us " << chrono::duration<double, micro>(t1 - t0).count() << "\n";
            }
        } else if (choice == '7') {
            if (!haveG && !haveB) {
                cout << "Plan first\n";
                continue;
            }
            cout << "Save greedy or backtracking (g/b): " << flush;
            string which;
            if (!getline(cin, which)) break;
            cout << "Output path: " << flush;
            string path;
            if (!getline(cin, path)) break;
            const Plan& chosen = (trim(which) == "b" && haveB) ? back : greedy;
            if (!chosen.ok) {
                cout << "That plan failed; nothing written\n";
                continue;
            }
            if (!savePlan(trim(path), cat, chosen)) cout << "Cannot write " << path << "\n";
            else cout << "Saved " << path << "\n";
        } else if (choice == '8') {
            runExperiments();
        }
    }
}

int main(int argc, char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (argc >= 2 && string(argv[1]) == "--test") {
        runTests();
        return failCount == 0 ? 0 : 1;
    }
    if (argc >= 2 && string(argv[1]) == "--experiment") {
        runExperiments();
        return 0;
    }
    menu();
    return 0;
}
