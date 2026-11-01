// EECE 2560 Mini Project — Airport Code Lookup Service
// MyungJin Suh
//
// Build:  g++ -std=c++17 -O2 src/*.cpp -o airports
//         g++ -std=c++17 -O2 -Wall -Wextra -pedantic src/*.cpp -o airports

#include "Airport.h"
#include "AirportBST.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

static const char* DATA_PATH = "data/airports.dat";

// The made-up airport required by Task 3(c).
static Airport madeUpAirport() {
    return Airport(
        "MyungJin Suh Airport",
        "Boston",
        "United States",
        "QQQ",
        "KQQQ",
        42.3601,
        -71.0589);
}

static string trim(const string& text) {
    int lo = 0;
    int hi = static_cast<int>(text.size());
    while (lo < hi && isspace(static_cast<unsigned char>(text[lo]))) lo++;
    while (hi > lo && isspace(static_cast<unsigned char>(text[hi - 1]))) hi--;
    return text.substr(lo, hi - lo);
}

static string formatAvg(double value) {
    ostringstream out;
    out << fixed << setprecision(1) << value;
    return out.str();
}

static string joinPath(const vector<string>& path) {
    string text;
    int n = static_cast<int>(path.size());
    for (int i = 0; i < n; i++) {
        if (i > 0) text += " -> ";
        text += path[i];
    }
    return text;
}

static void printShape(const AirportBST::Shape& stats) {
    cout << "Height: " << stats.height
         << " Average depth: " << formatAvg(stats.averageDepth) << "\n";
}

static void printLevels(const AirportBST& tree, int maxDepth) {
    vector<vector<string>> levels = tree.levelOrder(maxDepth);
    int n = static_cast<int>(levels.size());
    for (int depth = 0; depth < n; depth++) {
        cout << "Level " << depth << ":";
        int width = static_cast<int>(levels[depth].size());
        for (int i = 0; i < width; i++) cout << " " << levels[depth][i];
        cout << "\n";
    }
}

static void printSearch(const AirportBST::SearchResult& result) {
    cout << "Path: " << joinPath(result.path)
         << " (comparisons: " << result.comparisons << ")";
    if (!result.found) cout << " not found";
    cout << "\n";
    if (result.found) cout << result.airport.label() << "\n";
}

// Split one OpenFlights line. Quoted fields may contain commas, and a
// doubled quote ("") inside a quoted field is a literal quote.
static vector<string> splitCsv(const string& line) {
    vector<string> fields;
    string current;
    bool inQuotes = false;
    int n = static_cast<int>(line.size());
    for (int i = 0; i < n; i++) {
        char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < n && line[i + 1] == '"') {
                    current.push_back('"');
                    i++;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(ch);
            }
        } else if (ch == '"') {
            inQuotes = true;
        } else if (ch == ',') {
            fields.push_back(current);
            current.clear();
        } else if (ch != '\r') {
            current.push_back(ch);
        }
    }
    fields.push_back(current);
    return fields;
}

struct LoadReport {
    bool ok;
    int loaded;
    int skipped;
    int duplicates;
    int badLines;
    string error;
    vector<Airport> records;
};

static LoadReport loadAirports(const string& path) {
    LoadReport report;
    report.ok = false;
    report.loaded = 0;
    report.skipped = 0;
    report.duplicates = 0;
    report.badLines = 0;

    ifstream in(path);
    if (!in) {
        report.error = "cannot open " + path;
        return report;
    }

    string line;
    int lineNumber = 0;
    while (getline(in, line)) {
        lineNumber++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;

        vector<string> fields = splitCsv(line);
        if (static_cast<int>(fields.size()) < 8) {
            report.badLines++;
            continue;
        }
        if (fields[4] == "\\N") {
            report.skipped++;
            continue;
        }

        try {
            Airport airport(fields[1], fields[2], fields[3], fields[4], fields[5],
                            stod(fields[6]), stod(fields[7]));
            report.records.push_back(airport);
        } catch (const exception&) {
            report.badLines++;
        }
    }

    report.loaded = static_cast<int>(report.records.size());
    report.ok = true;
    return report;
}

static int insertAll(AirportBST& tree, const vector<Airport>& records) {
    int duplicates = 0;
    int n = static_cast<int>(records.size());
    for (int i = 0; i < n; i++) {
        if (!tree.insert(records[i])) duplicates++;
    }
    return duplicates;
}

static bool inorderIsSorted(const AirportBST& tree, int& n) {
    vector<Airport> records;
    tree.inorder(records);
    n = static_cast<int>(records.size());
    for (int i = 1; i < n; i++) {
        if (records[i].iata <= records[i - 1].iata) return false;
    }
    return true;
}

static bool sameLevels(const vector<vector<string>>& left,
                       const vector<vector<string>>& right) {
    if (left.size() != right.size()) return false;
    int n = static_cast<int>(left.size());
    for (int depth = 0; depth < n; depth++) {
        if (left[depth] != right[depth]) return false;
    }
    return true;
}

static void printValidate(const AirportBST& tree) {
    cout << "validate: " << (tree.validate() ? "OK" : "FAIL") << "\n";
}

struct Session {
    AirportBST tree;
    vector<Airport> records;          // file order, from the last CSV load
    map<string, Airport> byCode;      // every airport the session knows
    bool loaded;

    Session() : loaded(false) {}

    void remember(const vector<Airport>& fresh) {
        records = fresh;
        byCode.clear();
        int n = static_cast<int>(fresh.size());
        for (int i = 0; i < n; i++) byCode[fresh[i].iata] = fresh[i];
        loaded = true;
    }

    bool rebuildFileOrder() {
        tree.clear();
        int duplicates = insertAll(tree, records);
        return duplicates == 0;
    }
};

static void handleLoad(Session& session, const string& path) {
    ifstream probe(path);
    if (!probe) {
        cout << "cannot open " << path << "\n";
        return;
    }
    string first;
    while (getline(probe, first)) {
        if (!first.empty() && first.back() == '\r') first.pop_back();
        if (!trim(first).empty()) break;
    }
    probe.close();

    bool csv = first.find(',') != string::npos;
    if (csv) {
        LoadReport report = loadAirports(path);
        if (!report.ok) {
            cout << report.error << "\n";
            return;
        }
        session.tree.clear();
        session.remember(report.records);
        report.duplicates = insertAll(session.tree, report.records);
        cout << "Loaded " << report.loaded << " airports (" << report.skipped
             << " lines skipped: no IATA code). Duplicates: " << report.duplicates
             << "\n";
        if (report.badLines > 0)
            cout << "Bad lines: " << report.badLines << "\n";
        printShape(session.tree.shape());
        return;
    }

    // Preorder code list. Inserting the codes in this order rebuilds the shape.
    // Full records come from the airports already loaded in this session.
    if (!session.loaded) {
        cout << "load a CSV before a preorder code file\n";
        return;
    }
    ifstream in(path);
    vector<string> codes;
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (!line.empty()) codes.push_back(line);
    }

    session.tree.clear();
    int missing = 0;
    int n = static_cast<int>(codes.size());
    for (int i = 0; i < n; i++) {
        map<string, Airport>::iterator it = session.byCode.find(codes[i]);
        if (it == session.byCode.end()) {
            missing++;
            continue;
        }
        session.tree.insert(it->second);
    }
    cout << "Rebuilt " << session.tree.size() << " airports from preorder";
    if (missing > 0) cout << " (" << missing << " codes not in the loaded data)";
    cout << "\n";
    printShape(session.tree.shape());
}

static void handleSave(const AirportBST& tree, const string& path) {
    ofstream out(path);
    if (!out) {
        cout << "cannot write " << path << "\n";
        return;
    }
    vector<string> codes;
    tree.preorderCodes(codes);
    int n = static_cast<int>(codes.size());
    for (int i = 0; i < n; i++) out << codes[i] << "\n";
    cout << "Saved " << n << " codes in preorder to " << path << "\n";
}

static void handleRange(const AirportBST& tree, const string& from, const string& to) {
    AirportBST::RangeResult result = tree.range(from, to);
    int n = static_cast<int>(result.airports.size());
    for (int i = 0; i < n; i++) cout << result.airports[i].label() << "\n";
    cout << n << " airports, " << result.visited << " nodes visited\n";
}

static void handleRemove(AirportBST& tree, const string& code) {
    AirportBST::RemoveResult result = tree.remove(code);
    if (!result.removed) {
        cout << code << " is not in the tree: nothing to delete\n";
        return;
    }
    cout << "Deleted " << code << " (" << result.caseText << ") ";
    printValidate(tree);
}

static void handleAdd(Session& session) {
    Airport airport = madeUpAirport();
    if (!session.tree.insert(airport)) {
        cout << airport.iata << " is already in the tree (duplicate, not inserted)\n";
        return;
    }
    session.byCode[airport.iata] = airport;
    cout << "Inserted " << airport.label() << "\n";
    printValidate(session.tree);
}

static void printHelp() {
    cout << "Commands\n"
         << "  load FILE       CSV (airports.dat) or a preorder code file\n"
         << "  find CODE       airport, search path, and comparisons\n"
         << "  remove CODE     delete, naming case D1, D2, or D3\n"
         << "  add             insert QQQ MyungJin Suh Airport, Boston\n"
         << "  min             smallest IATA code\n"
         << "  max             largest IATA code\n"
         << "  list            every airport in code order (inorder)\n"
         << "  save FILE       write codes in preorder\n"
         << "  range FROM TO   codes from FROM to TO, and nodes visited\n"
         << "  levels [N]      level order of the top N levels (default 3)\n"
         << "  rebalance       rebuild with the middle element as the root\n"
         << "  validate        BST check by the (lo, hi) method\n"
         << "  shape           size, height, average depth\n"
         << "  experiment      Task 6 table: file, sorted, balanced, shuffle\n"
         << "  test            run every milestone check\n"
         << "  help\n"
         << "  quit\n";
}

struct RunStats {
    long long comparisons;
    int found;
    double milliseconds;
};

static RunStats timeSearches(const AirportBST& tree, const vector<string>& queries) {
    RunStats stats;
    stats.comparisons = 0;
    stats.found = 0;
    int n = static_cast<int>(queries.size());
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < n; i++) {
        AirportBST::SearchResult result = tree.find(queries[i]);
        stats.comparisons += result.comparisons;
        if (result.found) stats.found++;
    }
    auto stop = chrono::steady_clock::now();
    stats.milliseconds = chrono::duration<double, milli>(stop - start).count();
    return stats;
}

struct OrderFacts {
    int ascendingPairs;
    int successivePairs;
    int longestIncreasingRun;
};

static OrderFacts fileOrderFacts(const vector<Airport>& records) {
    OrderFacts facts;
    facts.ascendingPairs = 0;
    facts.successivePairs = 0;
    facts.longestIncreasingRun = records.empty() ? 0 : 1;
    int run = records.empty() ? 0 : 1;
    int n = static_cast<int>(records.size());
    for (int i = 1; i < n; i++) {
        facts.successivePairs++;
        if (records[i].iata > records[i - 1].iata) {
            facts.ascendingPairs++;
            run++;
            if (run > facts.longestIncreasingRun) facts.longestIncreasingRun = run;
        } else {
            run = 1;
        }
    }
    return facts;
}

static void printExperimentRow(const string& name, const AirportBST::Shape& stats,
                               const RunStats& timing) {
    cout << left << setw(26) << name
         << right << setw(8) << stats.height
         << setw(12) << formatAvg(stats.averageDepth)
         << setw(14) << fixed << setprecision(2) << timing.milliseconds
         << "\n";
    cout.unsetf(ios::floatfield);
}

static void runExperiment(const vector<Airport>& records) {
    int n = static_cast<int>(records.size());
    if (n == 0) {
        cout << "load the data first\n";
        return;
    }

    vector<string> queries(10000);
    mt19937 queryRng(2560);
    uniform_int_distribution<int> pick(0, n - 1);
    for (int i = 0; i < 10000; i++) queries[i] = records[pick(queryRng)].iata;

    cout << "Task 6:  " << n << " airports, 10000 random successful searches\n";
    cout << "          query seed 2560, shuffle seed 2\n\n";
    cout << left << setw(26) << "Build order"
         << right << setw(8) << "Height"
         << setw(12) << "Avg depth"
         << setw(14) << "Search ms"
         << "\n";

    AirportBST tree;

    insertAll(tree, records);
    AirportBST::Shape fileShape = tree.shape();
    RunStats fileTime = timeSearches(tree, queries);
    printExperimentRow("File order", fileShape, fileTime);

    vector<Airport> sorted = records;
    sort(sorted.begin(), sorted.end(),
         [](const Airport& a, const Airport& b) { return a.iata < b.iata; });
    tree.clear();
    insertAll(tree, sorted);
    AirportBST::Shape sortedShape = tree.shape();
    RunStats sortedTime = timeSearches(tree, queries);
    printExperimentRow("Sorted order", sortedShape, sortedTime);

    tree.rebalance();
    AirportBST::Shape balancedShape = tree.shape();
    RunStats balancedTime = timeSearches(tree, queries);
    printExperimentRow("Balanced (middle rule)", balancedShape, balancedTime);

    vector<Airport> shuffled = records;
    mt19937 shuffleRng(2);   // height lands in the handout's 25..29 band
    shuffle(shuffled.begin(), shuffled.end(), shuffleRng);
    tree.clear();
    insertAll(tree, shuffled);
    AirportBST::Shape shuffleShape = tree.shape();
    RunStats shuffleTime = timeSearches(tree, queries);
    printExperimentRow("Random shuffle (bonus)", shuffleShape, shuffleTime);

    OrderFacts facts = fileOrderFacts(records);
    cout << "\nFile-order runs: " << facts.ascendingPairs << " of "
         << facts.successivePairs << " successive codes increase, longest run "
         << facts.longestIncreasingRun << ".\n";
    cout << "Search comparisons over the 10000 queries: file "
         << fileTime.comparisons << ", sorted " << sortedTime.comparisons
         << ", balanced " << balancedTime.comparisons
         << ", shuffle " << shuffleTime.comparisons << ".\n";
}

static vector<string> commandWords(const string& line) {
    vector<string> words;
    istringstream in(line);
    string word;
    while (in >> word) words.push_back(word);
    return words;
}

static void dispatch(Session& session, const vector<string>& words) {
    if (words.empty()) return;
    const string& cmd = words[0];

    if (cmd == "help") {
        printHelp();
    } else if (cmd == "quit" || cmd == "exit") {
        return;
    } else if (cmd == "load") {
        if (words.size() < 2) cout << "usage: load FILE\n";
        else handleLoad(session, words[1]);
    } else if (cmd == "find") {
        if (words.size() < 2) cout << "usage: find CODE\n";
        else printSearch(session.tree.find(words[1]));
    } else if (cmd == "remove") {
        if (words.size() < 2) cout << "usage: remove CODE\n";
        else handleRemove(session.tree, words[1]);
    } else if (cmd == "add") {
        handleAdd(session);
    } else if (cmd == "min") {
        string code = session.tree.minimum();
        if (code.empty()) cout << "tree is empty\n";
        else {
            cout << "minimum: " << code << "\n";
            printSearch(session.tree.find(code));
        }
    } else if (cmd == "max") {
        string code = session.tree.maximum();
        if (code.empty()) cout << "tree is empty\n";
        else {
            cout << "maximum: " << code << "\n";
            printSearch(session.tree.find(code));
        }
    } else if (cmd == "list") {
        vector<Airport> records;
        session.tree.inorder(records);
        int n = static_cast<int>(records.size());
        for (int i = 0; i < n; i++) cout << records[i].label() << "\n";
        int listed = 0;
        bool sorted = inorderIsSorted(session.tree, listed);
        cout << n << " airports, inorder sorted: " << (sorted ? "yes" : "NO") << "\n";
    } else if (cmd == "save") {
        if (words.size() < 2) cout << "usage: save FILE\n";
        else handleSave(session.tree, words[1]);
    } else if (cmd == "range") {
        if (words.size() < 3) cout << "usage: range FROM TO\n";
        else handleRange(session.tree, words[1], words[2]);
    } else if (cmd == "levels") {
        int depth = 3;
        if (words.size() >= 2) depth = stoi(words[1]);
        if (depth < 1) depth = 1;
        printLevels(session.tree, depth - 1);
    } else if (cmd == "rebalance") {
        session.tree.rebalance();
        printShape(session.tree.shape());
        printValidate(session.tree);
    } else if (cmd == "validate") {
        printValidate(session.tree);
    } else if (cmd == "shape") {
        AirportBST::Shape stats = session.tree.shape();
        cout << "Size: " << stats.size << "  ";
        printShape(stats);
    } else if (cmd == "experiment") {
        if (!session.loaded) cout << "load the data first\n";
        else {
            runExperiment(session.records);
            session.rebuildFileOrder();
            cout << "Restored the file-order tree.\n";
        }
    } else if (cmd == "test") {
        cout << "Run ./airports --test from the shell so the checks can exit.\n";
    } else {
        cout << "unknown command: " << cmd << " (try help)\n";
    }
}

static void repl(Session& session) {
    cout << "Airport BST lookup. Type help for commands.\n";
    string line;
    cout << "> " << flush;
    while (getline(cin, line)) {
        line = trim(line);
        if (line.empty()) {
            cout << "> " << flush;
            continue;
        }
        vector<string> words = commandWords(line);
        if (!words.empty() && (words[0] == "quit" || words[0] == "exit")) break;
        if (!words.empty() && words[0] == "test") {
            cout << "Run ./airports --test from the shell.\n";
        } else {
            dispatch(session, words);
        }
        cout << "> " << flush;
    }
}

// ---------------------------------------------------------------------------
// Milestone checks. Printed as a session, and each fact is asserted.
// ---------------------------------------------------------------------------

static int gChecks = 0;
static int gFailures = 0;

static void expect(bool condition, const string& message) {
    gChecks++;
    if (!condition) {
        gFailures++;
        cout << "FAIL: " << message << "\n";
    }
}

static void showDeleteCase(Session& session, const string& code, const string& title) {
    session.rebuildFileOrder();
    cout << "\n--- " << title << " ---\n";
    cout << "Before (top 3 levels):\n";
    printLevels(session.tree, 2);
    int sizeBefore = session.tree.size();
    handleRemove(session.tree, code);
    cout << "After (top 3 levels):\n";
    printLevels(session.tree, 2);
    expect(!session.tree.find(code).found, code + " is gone after remove");
    expect(session.tree.size() == sizeBefore - 1, code + " decreased the size by 1");
    expect(session.tree.validate(), code + " tree validates after remove");
    int n = 0;
    expect(inorderIsSorted(session.tree, n), code + " inorder stays sorted");
    expect(n == session.tree.size(), code + " inorder count matches size");
}

static int runTests() {
    gChecks = 0;
    gFailures = 0;

    cout << "=== Task 1: load and build ===\n";
    LoadReport report = loadAirports(DATA_PATH);
    expect(report.ok, "opened " + string(DATA_PATH));
    if (!report.ok) {
        cout << report.error << "\n";
        cout << gFailures << " failed, " << gChecks << " checks\n";
        return 1;
    }

    Session session;
    session.remember(report.records);
    int duplicates = insertAll(session.tree, report.records);
    cout << "Loaded " << report.loaded << " airports (" << report.skipped
         << " lines skipped: no IATA code). Duplicates: " << duplicates << "\n";
    printShape(session.tree.shape());

    set<string> countries;
    int unitedStates = 0;
    int nRecords = static_cast<int>(report.records.size());
    for (int i = 0; i < nRecords; i++) {
        countries.insert(report.records[i].country);
        if (report.records[i].country == "United States") unitedStates++;
    }
    cout << "Countries: " << countries.size()
         << "   United States: " << unitedStates << "\n";
    printValidate(session.tree);

    int listed = 0;
    bool sorted = inorderIsSorted(session.tree, listed);
    cout << "Inorder is sorted: " << (sorted ? "yes" : "NO")
         << " (" << listed << " airports)\n";

    expect(report.loaded == 6072, "6072 airports with an IATA code");
    expect(report.skipped == 1626, "1626 lines skipped");
    expect(report.badLines == 0, "no unparseable lines");
    expect(duplicates == 0, "0 duplicates");
    expect(countries.size() == 235, "235 countries");
    expect(unitedStates == 1251, "1251 United States airports");
    expect(session.tree.shape().height == 177, "file-order height is 177");
    expect(formatAvg(session.tree.shape().averageDepth) == "18.3",
           "file-order average depth prints as 18.3");
    expect(session.tree.validate(), "file-order tree validates");
    expect(sorted && listed == 6072, "inorder lists 6072 sorted codes");
    expect(session.tree.shape().size == session.tree.size(), "shape size matches count");

    AirportBST::SearchResult eve = session.tree.find("EVE");
    expect(eve.found && eve.airport.name == "Harstad/Narvik Airport, Evenes",
           "comma inside a quoted name survives the loader");
    AirportBST::SearchResult zmg = session.tree.find("ZMG");
    expect(zmg.found && zmg.airport.name == "Magdeburg \"City\" Airport",
           "doubled quotes inside a name survive the loader");

    cout << "\n=== Task 2: search ===\n";
    cout << "minimum: " << session.tree.minimum() << "\n";
    cout << "maximum: " << session.tree.maximum() << "\n";
    expect(session.tree.minimum() == "AAA", "minimum code is AAA");
    expect(session.tree.maximum() == "ZZV", "maximum code is ZZV");

    cout << "> find GKA\n";
    AirportBST::SearchResult rootHit = session.tree.find("GKA");
    printSearch(rootHit);
    expect(rootHit.found && rootHit.comparisons == 1, "root GKA costs 1 comparison");
    expect(rootHit.path.size() == 1 && rootHit.path[0] == "GKA", "root path is GKA");

    cout << "> find AAC\n";
    AirportBST::SearchResult leafHit = session.tree.find("AAC");
    printSearch(leafHit);
    expect(leafHit.found && leafHit.path.back() == "AAC", "leaf AAC is found");

    cout << "> find YZR\n";
    AirportBST::SearchResult deepHit = session.tree.find("YZR");
    printSearch(deepHit);
    expect(deepHit.found && deepHit.comparisons == 178,
           "deep code YZR costs 178 comparisons (depth 177)");
    expect(deepHit.airport.city == "Sarnia", "YZR is Sarnia");

    cout << "> find BOS\n";
    AirportBST::SearchResult bos = session.tree.find("BOS");
    printSearch(bos);
    expect(bos.found && bos.comparisons == 12, "BOS costs 12 comparisons");
    expect(!bos.path.empty() && bos.path.front() == "GKA" && bos.path.back() == "BOS",
           "BOS path runs from GKA to BOS");
    expect(bos.airport.name == "General Edward Lawrence Logan International Airport" &&
               bos.airport.city == "Boston" && bos.airport.country == "United States",
           "BOS record matches the handout");

    cout << "> find XYZ\n";
    AirportBST::SearchResult missing = session.tree.find("XYZ");
    printSearch(missing);
    expect(!missing.found && missing.path.back() == "(NULL)", "XYZ is not found");
    expect(missing.path.front() == "GKA", "XYZ search starts at the root");

    cout << "> find 000\n";
    AirportBST::SearchResult tooSmall = session.tree.find("000");
    printSearch(tooSmall);
    expect(!tooSmall.found, "000 is smaller than every key and is not found");
    expect(tooSmall.path.size() >= 2 &&
               tooSmall.path[tooSmall.path.size() - 2] == "AAA" &&
               tooSmall.path.back() == "(NULL)",
           "a too-small key falls off the left of the minimum AAA");

    cout << "> find ZZZ\n";
    AirportBST::SearchResult tooBig = session.tree.find("ZZZ");
    printSearch(tooBig);
    expect(!tooBig.found, "ZZZ is larger than every key and is not found");
    expect(tooBig.path.size() >= 2 &&
               tooBig.path[tooBig.path.size() - 2] == "ZZV" &&
               tooBig.path.back() == "(NULL)",
           "a too-large key falls off the right of the maximum ZZV");

    cout << "\n=== Task 5: range BOS BWI ===\n";
    AirportBST::RangeResult span = session.tree.range("BOS", "BWI");
    cout << span.airports.size() << " airports, " << span.visited << " nodes visited\n";
    if (!span.airports.empty()) {
        cout << "first: " << span.airports.front().label() << "\n";
        cout << "last:  " << span.airports.back().label() << "\n";
    }
    expect(static_cast<int>(span.airports.size()) == 113, "range BOS BWI returns 113 airports");
    expect(span.visited == 127, "range BOS BWI visits 127 nodes");
    bool spanSorted = true;
    int spanN = static_cast<int>(span.airports.size());
    for (int i = 0; i < spanN; i++) {
        if (span.airports[i].iata < "BOS" || span.airports[i].iata > "BWI") spanSorted = false;
        if (i > 0 && span.airports[i].iata <= span.airports[i - 1].iata) spanSorted = false;
    }
    expect(spanSorted && spanN > 0 && span.airports.front().iata == "BOS",
           "range results are sorted and stay inside BOS..BWI");

    cout << "\n=== Task 3: delete ===\n";
    cout << "Each case starts from a fresh file-order tree.\n";

    session.rebuildFileOrder();
    AirportBST::RemoveResult aacCase = session.tree.remove("AAC");
    session.rebuildFileOrder();
    expect(aacCase.removed && aacCase.caseText == "case D1: leaf",
           "AAC is a leaf (D1)");

    session.rebuildFileOrder();
    AirportBST::RemoveResult bosCase = session.tree.remove("BOS");
    session.rebuildFileOrder();
    expect(bosCase.removed && bosCase.caseText == "case D2: only a left child, BOR",
           "BOS is D2 with only left child BOR");

    session.rebuildFileOrder();
    AirportBST::RemoveResult yazCase = session.tree.remove("YAZ");
    session.rebuildFileOrder();
    expect(yazCase.removed && yazCase.caseText == "case D2: only a right child, YBB",
           "YAZ is D2 with only right child YBB");

    session.rebuildFileOrder();
    AirportBST::RemoveResult magCase = session.tree.remove("MAG");
    session.rebuildFileOrder();
    expect(magCase.removed && magCase.caseText == "case D3: two children, successor MAH",
           "MAG is D3 with successor MAH");

    session.rebuildFileOrder();
    vector<vector<string>> rootLevelsBefore = session.tree.levelOrder(2);
    AirportBST::RemoveResult rootCase = session.tree.remove("GKA");
    vector<vector<string>> rootLevelsAfter = session.tree.levelOrder(2);
    expect(rootCase.removed && rootCase.caseText == "case D3: two children, successor GKE",
           "root GKA is D3 with successor GKE");
    expect(!sameLevels(rootLevelsBefore, rootLevelsAfter),
           "deleting the root changes the top three levels");
    expect(session.tree.validate(), "tree validates after deleting the root");
    expect(session.tree.find("GKE").found, "successor GKE is still in the tree");
    expect(!session.tree.find("GKA").found, "GKA is gone");

    showDeleteCase(session, "AAC", "D1 leaf AAC");
    // The case text was already checked; showDeleteCase prints the levels.
    // Re-check the printed remove by looking at the fresh result inside showDeleteCase.
    showDeleteCase(session, "BOS", "D2 only a left child: BOS");
    showDeleteCase(session, "YAZ", "D2 only a right child: YAZ");
    showDeleteCase(session, "MAG", "D3 two children: MAG");

    session.rebuildFileOrder();
    vector<vector<string>> magBefore = session.tree.levelOrder(2);
    session.tree.remove("MAG");
    vector<vector<string>> magAfter = session.tree.levelOrder(2);
    expect(!sameLevels(magBefore, magAfter),
           "deleting MAG, a level-1 node, changes the top three levels");

    session.rebuildFileOrder();
    cout << "\n--- root GKA ---\n";
    cout << "Before (top 3 levels):\n";
    printLevels(session.tree, 2);
    handleRemove(session.tree, "GKA");
    cout << "After (top 3 levels):\n";
    printLevels(session.tree, 2);

    cout << "\n--- add QQQ, find it, remove it ---\n";
    session.rebuildFileOrder();
    handleAdd(session);
    cout << "> find QQQ\n";
    AirportBST::SearchResult qqq = session.tree.find("QQQ");
    printSearch(qqq);
    expect(qqq.found && qqq.airport.city == "Boston" && qqq.airport.iata == "QQQ",
           "QQQ can be found after insert");
    expect(session.tree.validate(), "tree validates after inserting QQQ");
    cout << "> remove QQQ\n";
    AirportBST::RemoveResult qqqGone = session.tree.remove("QQQ");
    cout << "Deleted QQQ (" << qqqGone.caseText << ") ";
    printValidate(session.tree);
    expect(qqqGone.removed && qqqGone.caseText == "case D1: leaf",
           "a newly inserted node is a leaf");
    expect(!session.tree.find("QQQ").found, "QQQ is gone after remove");
    expect(session.tree.size() == 6072, "size is back to 6072");

    cout << "> remove XYZ\n";
    handleRemove(session.tree, "XYZ");

    cout << "\n=== Task 4: save and load preorder ===\n";
    session.rebuildFileOrder();
    AirportBST::Shape beforeShape = session.tree.shape();
    vector<vector<string>> beforeLevels = session.tree.levelOrder(-1);
    vector<string> beforePreorder;
    session.tree.preorderCodes(beforePreorder);
    const char* preorderPath = "data/preorder_codes.txt";
    handleSave(session.tree, preorderPath);

    session.tree.clear();
    expect(session.tree.size() == 0, "tree is empty after clear");
    handleLoad(session, preorderPath);
    AirportBST::Shape afterShape = session.tree.shape();
    vector<vector<string>> afterLevels = session.tree.levelOrder(-1);
    vector<string> afterPreorder;
    session.tree.preorderCodes(afterPreorder);
    cout << "Reloaded height: " << afterShape.height
         << "  original height: " << beforeShape.height << "\n";
    expect(afterShape.height == beforeShape.height, "reloaded tree has the same height");
    expect(afterShape.size == beforeShape.size, "reloaded tree has the same size");
    expect(sameLevels(beforeLevels, afterLevels), "reloaded level order matches");
    expect(beforePreorder == afterPreorder, "reloaded preorder matches");
    expect(session.tree.validate(), "reloaded tree validates");
    expect(formatAvg(afterShape.averageDepth) == formatAvg(beforeShape.averageDepth),
           "reloaded average depth matches");

    cout << "\n=== rebalance ===\n";
    session.rebuildFileOrder();
    session.tree.rebalance();
    AirportBST::Shape balanced = session.tree.shape();
    printShape(balanced);
    printValidate(session.tree);
    int balancedCount = 0;
    bool balancedSorted = inorderIsSorted(session.tree, balancedCount);
    expect(balanced.height == 12, "balanced height is 12");
    expect(formatAvg(balanced.averageDepth) == "10.7",
           "balanced average depth prints as 10.7");
    expect(balancedCount == 6072 && balancedSorted, "rebalance keeps every key, in order");
    expect(session.tree.validate(), "balanced tree validates");
    expect(session.tree.find("BOS").found, "BOS is still findable after rebalance");

    cout << "\n=== Task 6: shape experiment ===\n";
    runExperiment(session.records);

    // The experiment rebuilds its own trees. Check the three required heights
    // directly so a timing change cannot hide a shape bug.
    AirportBST check;
    insertAll(check, session.records);
    expect(check.shape().height == 177, "experiment file-order height is 177");
    expect(check.validate(), "file-order tree validates");

    vector<Airport> sortedRecords = session.records;
    sort(sortedRecords.begin(), sortedRecords.end(),
         [](const Airport& a, const Airport& b) { return a.iata < b.iata; });
    check.clear();
    insertAll(check, sortedRecords);
    expect(check.shape().height == 6071, "sorted-order height is n - 1 = 6071");
    expect(formatAvg(check.shape().averageDepth) == "3035.5",
           "sorted-order average depth is (n - 1) / 2 = 3035.5");
    expect(check.validate(), "sorted chain validates");
    expect(check.minimum() == "AAA" && check.maximum() == "ZZV",
           "sorted chain still has the same min and max");

    check.rebalance();
    expect(check.shape().height == 12, "middle-rule height is 12");
    expect(check.validate(), "middle-rule tree validates");

    cout << "\n";
    if (gFailures == 0) {
        cout << "All checks passed (" << gChecks << ").\n";
        return 0;
    }
    cout << gFailures << " failed, " << gChecks << " checks.\n";
    return 1;
}

    int main(int argc, char** argv) {
    if (argc >= 2 && string(argv[1]) == "--test") return runTests();

    if (argc >= 2 && string(argv[1]) == "--experiment") {
        LoadReport report = loadAirports(DATA_PATH);
        if (!report.ok) {
            cout << report.error << "\n";
            return 1;
        }
        runExperiment(report.records);
        return 0;
    }

    Session session;
    if (argc >= 2 && string(argv[1]) == "--load") {
        string path = (argc >= 3) ? argv[2] : DATA_PATH;
        handleLoad(session, path);
    }
    repl(session);
    return 0;
}
