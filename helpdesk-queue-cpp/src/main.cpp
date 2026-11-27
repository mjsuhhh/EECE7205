// EECE 7205 Mini Project — Help Desk Ticket System
// MyungJin Suh
//
// Build:  g++ -std=c++17 -O2 src/*.cpp -o helpdesk
//         g++ -std=c++17 -O2 -Wall -Wextra -pedantic src/*.cpp -o helpdesk

#include "HelpDesk.h"
#include "Simulate.h"
#include "Text.h"
#include "TicketFile.h"
#include "TicketQueue.h"
#include "ActionStack.h"

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

static const char* DAY_PATH = "data/day.csv";

static vector<string> commandWords(const string& line) {
    vector<string> words;
    string current;
    bool inQuotes = false;
    int n = static_cast<int>(line.size());
    for (int i = 0; i < n; i++) {
        char ch = line[i];
        if (inQuotes) {
            if (ch == '"') inQuotes = false;
            else current.push_back(ch);
        } else if (ch == '"') {
            inQuotes = true;
        } else if (isspace(static_cast<unsigned char>(ch))) {
            if (!current.empty()) {
                words.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty()) words.push_back(current);
    return words;
}

static string joinWords(const vector<string>& words, int from, int toInclusive) {
    string text;
    for (int i = from; i <= toInclusive; i++) {
        if (!text.empty()) text += " ";
        text += words[i];
    }
    return text;
}

static string helpText() {
    return
        "Commands:\n"
        "  add NAME... CATEGORY MINUTES   enqueue a new ticket (next id)\n"
        "  serve                          dequeue the front ticket and record it served\n"
        "  print                          waiting line, front to rear, and the total minutes\n"
        "  search id ID                   position and estimated wait\n"
        "  search name TEXT               same, for every name that contains TEXT\n"
        "  cancel ID                      delete that ticket; the others keep their order\n"
        "  undo                           reverse the last add, serve, or cancel\n"
        "  load FILE                      replace the queue from a CSV file\n"
        "  save FILE                      write the waiting queue\n"
        "  simulate [FILE]                average and longest wait for 1 and 2 agents\n"
        "  served                         tickets already served\n"
        "  status                         queue size, next id, undo depth\n"
        "  help\n"
        "  quit\n"
        "Estimated wait is the sum of the minutes in front of the ticket.\n";
}

static string simulatePath(const string& path) {
    TicketTable table = readTicketTable(path);
    if (!table.ok) return table.error + "\n";
    return simulationReport(path, table);
}

// Returns false when the session should stop.
static bool handleLine(HelpDesk& desk, const string& line, string& output) {
    string trimmed = trim(line);
    if (trimmed.empty()) {
        output.clear();
        return true;
    }
    vector<string> words = commandWords(trimmed);
    if (words.empty()) {
        output.clear();
        return true;
    }
    string cmd = lowerCopy(words[0]);
    int n = static_cast<int>(words.size());

    if (cmd == "quit" || cmd == "exit") return false;

    if (cmd == "help") {
        if (n != 1) output = "Usage: help\n";
        else output = helpText();
        return true;
    }
    if (cmd == "print") {
        if (n != 1) output = "Usage: print\n";
        else output = desk.print();
        return true;
    }
    if (cmd == "status") {
        if (n != 1) output = "Usage: status\n";
        else output = desk.status();
        return true;
    }
    if (cmd == "served") {
        if (n != 1) output = "Usage: served\n";
        else output = desk.servedList();
        return true;
    }
    if (cmd == "undo") {
        if (n != 1) output = "Usage: undo\n";
        else desk.undo(output);
        return true;
    }
    if (cmd == "serve") {
        if (n != 1) output = "Usage: serve\n";
        else desk.serve(output);
        return true;
    }
    if (cmd == "add") {
        string name;
        string category;
        int minutes = 0;
        if (n < 4) {
            output = "Usage: add NAME... CATEGORY MINUTES\n";
            return true;
        }
        if (!parseInt(words[n - 1], minutes) || minutes <= 0) {
            output = "Minutes must be a positive number.\n";
            return true;
        }
        category = words[n - 2];
        name = joinWords(words, 1, n - 3);
        desk.add(name, category, minutes, output);
        return true;
    }
    if (cmd == "cancel") {
        int id = 0;
        if (n != 2 || !parseInt(words[1], id) || id <= 0) {
            output = "Usage: cancel ID\n";
            return true;
        }
        desk.cancel(id, output);
        return true;
    }
    if (cmd == "search") {
        if (n < 3) {
            output = "Usage: search id ID   or   search name TEXT\n";
            return true;
        }
        string which = lowerCopy(words[1]);
        if (which == "id") {
            int id = 0;
            if (n != 3 || !parseInt(words[2], id) || id <= 0) {
                output = "Usage: search id ID\n";
                return true;
            }
            output = desk.searchId(id);
            return true;
        }
        if (which == "name") {
            output = desk.searchName(joinWords(words, 2, n - 1));
            return true;
        }
        output = "Usage: search id ID   or   search name TEXT\n";
        return true;
    }
    if (cmd == "load") {
        if (n != 2) output = "Usage: load FILE\n";
        else desk.load(words[1], output);
        return true;
    }
    if (cmd == "save") {
        if (n != 2) output = "Usage: save FILE\n";
        else desk.save(words[1], output);
        return true;
    }
    if (cmd == "simulate") {
        if (n > 2) output = "Usage: simulate [FILE]\n";
        else output = simulatePath(n == 2 ? words[1] : DAY_PATH);
        return true;
    }

    output = "Unknown command: " + words[0] + " (try help)\n";
    return true;
}

static void repl(HelpDesk& desk) {
    cout << "Help desk ticket queue. Type help for commands.\n";
    string line;
    cout << "> " << flush;
    while (getline(cin, line)) {
        string output;
        if (!handleLine(desk, line, output)) break;
        if (!output.empty()) cout << output;
        cout << "> " << flush;
    }
}

// ---------------------------------------------------------------------------
// Milestone checks.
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

static bool sameTickets(const vector<Ticket>& a, const vector<Ticket>& b) {
    if (a.size() != b.size()) return false;
    int n = static_cast<int>(a.size());
    for (int i = 0; i < n; i++) {
        if (a[i].id != b[i].id || a[i].name != b[i].name ||
            a[i].category != b[i].category || a[i].minutes != b[i].minutes) {
            return false;
        }
    }
    return true;
}

static bool contains(const string& text, const string& part) {
    return text.find(part) != string::npos;
}

static void expectOk(bool ok, const string& message, const string& what) {
    if (!ok) cout << what << " -> " << message;
    expect(ok, what);
}

static void expectSame(const vector<Ticket>& got, const vector<Ticket>& want, const string& what) {
    if (!sameTickets(got, want)) {
        cout << "FAIL detail " << what << "\n  got:";
        for (int i = 0; i < static_cast<int>(got.size()); i++) {
            cout << " [#" << got[i].id << " " << got[i].name << "]";
        }
        cout << "\n  want:";
        for (int i = 0; i < static_cast<int>(want.size()); i++) {
            cout << " [#" << want[i].id << " " << want[i].name << "]";
        }
        cout << "\n";
    }
    expect(sameTickets(got, want), what);
}

static bool writeRaw(const string& path, const string& body) {
    ofstream out(path.c_str(), ios::binary);
    if (!out) return false;
    out << body;
    return static_cast<bool>(out);
}

static long long sumBefore(const vector<Ticket>& tickets, int index) {
    long long sum = 0;
    int n = index < static_cast<int>(tickets.size()) ? index : static_cast<int>(tickets.size());
    if (index < 0) return 0;
    for (int i = 0; i < n; i++) sum += tickets[i].minutes;
    return sum;
}

static void expectQueue(const TicketQueue& queue, const vector<Ticket>& oracle, const string& step) {
    expect(queue.size() == static_cast<int>(oracle.size()), step + " size");
    expectSame(queue.items(), oracle, step + " order");
    expect(queue.empty() == oracle.empty(), step + " empty flag");
    expect(queue.full() == (static_cast<int>(oracle.size()) == queue.capacity()), step + " full flag");
    long long total = 0;
    int n = static_cast<int>(oracle.size());
    for (int i = 0; i < n; i++) {
        total += oracle[i].minutes;
        expect(queue.minutesBefore(i) == sumBefore(oracle, i), step + " wait at " + to_string(i));
        expect(queue.indexOfId(oracle[i].id) == i, step + " index of id " + to_string(oracle[i].id));
    }
    expect(queue.totalMinutes() == total, step + " total");
}

static Ticket makeTicket(int id, const string& name, int minutes) {
    return Ticket(id, name, "password", minutes);
}

static void testQueue() {
    cout << "=== M1 TicketQueue: empty, one, full, wrap ===\n";

    TicketQueue empty(3);
    Ticket discarded;
    expect(empty.empty() && !empty.full() && empty.size() == 0, "new queue is empty");
    expect(!empty.dequeue(discarded), "dequeue on empty fails");
    expect(!empty.removeAt(0, discarded), "remove on empty fails");
    expect(empty.totalMinutes() == 0 && empty.minutesBefore(0) == 0, "empty minutes are 0");
    expect(empty.indexOfId(1) == -1, "empty search misses");
    expect(!empty.at(0, discarded), "at on empty fails");

    TicketQueue one(3);
    Ticket only = makeTicket(7, "Ada", 5);
    expect(one.enqueue(only), "enqueue the only ticket");
    expect(one.size() == 1 && !one.empty() && !one.full(), "one ticket is neither empty nor full");
    Ticket got;
    expect(one.at(0, got) && got.id == 7 && got.name == "Ada" && got.minutes == 5, "the one ticket is at the front");
    expect(one.minutesBefore(0) == 0 && one.totalMinutes() == 5, "one ticket waits 0");
    expect(one.indexOfId(7) == 0, "find the one ticket");
    expect(one.dequeue(got) && got.id == 7, "dequeue the one ticket");
    expect(one.empty() && one.totalMinutes() == 0, "queue is empty after the one dequeue");

    TicketQueue full(1);
    expect(full.enqueue(makeTicket(1, "Ada", 4)), "capacity 1 accepts one");
    expect(full.full() && !full.enqueue(makeTicket(2, "Bea", 4)), "capacity 1 rejects the second");
    expect(full.dequeue(got) && got.id == 1 && full.empty(), "capacity 1 dequeues back to empty");
    expect(full.insertAt(0, makeTicket(3, "Cy", 9)) && full.full(), "insert into an empty capacity-1 queue");
    expect(full.removeAt(0, got) && got.name == "Cy" && full.empty(), "remove the only cell");

    TicketQueue queue(4);
    vector<Ticket> oracle;
    Ticket a = makeTicket(1, "A", 5);
    Ticket b = makeTicket(2, "B", 7);
    Ticket c = makeTicket(3, "C", 4);
    Ticket d = makeTicket(4, "D", 6);
    Ticket e = makeTicket(5, "E", 3);
    Ticket f = makeTicket(6, "F", 8);
    Ticket g = makeTicket(7, "G", 2);
    Ticket h = makeTicket(8, "H", 9);

    expect(queue.enqueue(a), "enqueue A");
    oracle.push_back(a);
    expect(queue.enqueue(b), "enqueue B");
    oracle.push_back(b);
    expect(queue.enqueue(c), "enqueue C");
    oracle.push_back(c);
    expect(queue.enqueue(d), "enqueue D");
    oracle.push_back(d);
    expectQueue(queue, oracle, "filled");
    expect(!queue.enqueue(e), "fifth enqueue fails when full");
    expectQueue(queue, oracle, "still full");

    expect(queue.dequeue(got) && got.id == 1, "dequeue A");
    oracle.erase(oracle.begin());
    expect(queue.dequeue(got) && got.id == 2, "dequeue B");
    oracle.erase(oracle.begin());
    expect(queue.enqueue(e), "enqueue E wraps");
    oracle.push_back(e);
    expect(queue.enqueue(f), "enqueue F wraps");
    oracle.push_back(f);
    expectQueue(queue, oracle, "after wrap");

    expect(queue.removeAt(1, got) && got.id == 4, "remove middle D after wrap");
    oracle.erase(oracle.begin() + 1);
    expectQueue(queue, oracle, "middle removed");

    expect(queue.insertAt(0, g), "insert G at front");
    oracle.insert(oracle.begin(), g);
    expectQueue(queue, oracle, "front insert");
    expect(queue.full() && !queue.insertAt(1, h), "insert fails when full");

    expect(queue.removeAt(queue.size() - 1, got) && got.id == 6, "remove rear F");
    oracle.pop_back();
    expect(queue.insertAt(2, h), "insert H in the middle");
    oracle.insert(oracle.begin() + 2, h);
    expectQueue(queue, oracle, "middle insert");

    expect(queue.removeAt(0, got) && got.id == 7, "remove front G");
    oracle.erase(oracle.begin());
    expect(queue.removeAt(queue.size() - 1, got) && got.name == "E", "remove new rear");
    oracle.pop_back();
    expectQueue(queue, oracle, "ends as C H");
    expect(oracle.size() == 2 && oracle[0].name == "C" && oracle[1].name == "H", "oracle itself is C then H");
}

static void testStack() {
    cout << "=== M1 ActionStack: empty, one, full ===\n";
    ActionStack stack(2);
    Action out;
    expect(stack.empty() && !stack.full() && stack.size() == 0, "new stack is empty");
    expect(!stack.pop(out) && !stack.peek(out), "pop and peek fail when empty");

    Action first;
    first.kind = ActionKind::Add;
    first.ticket = makeTicket(1, "Ada", 4);
    first.position = 0;
    first.nextIdBefore = 1;
    expect(stack.push(first), "push the one action");
    expect(stack.size() == 1 && !stack.empty() && !stack.full(), "one action is neither empty nor full");
    expect(stack.peek(out) && out.ticket.id == 1 && out.kind == ActionKind::Add, "peek the one action");
    expect(stack.size() == 1, "peek does not pop");
    expect(stack.pop(out) && out.ticket.name == "Ada" && stack.empty(), "pop the one action");

    Action second = first;
    second.ticket = makeTicket(2, "Bea", 6);
    second.kind = ActionKind::Serve;
    Action third = first;
    third.ticket = makeTicket(3, "Cy", 8);
    third.kind = ActionKind::Cancel;
    expect(stack.push(first) && stack.push(second), "fill a capacity-2 stack");
    expect(stack.full() && !stack.push(third), "third push fails");
    expect(stack.pop(out) && out.ticket.id == 2 && out.kind == ActionKind::Serve, "LIFO pops Bea first");
    expect(stack.push(third), "push after a pop");
    expect(stack.pop(out) && out.kind == ActionKind::Cancel, "top is the cancel");
    expect(stack.pop(out) && out.ticket.id == 1 && stack.empty(), "bottom action remains");
    stack.push(first);
    stack.clear();
    expect(stack.empty() && !stack.pop(out), "clear drops the stack");
}

static void testCommands() {
    cout << "=== M2 add, serve, print, search, cancel ===\n";
    HelpDesk desk(8, 8);
    string message;

    expectOk(desk.add("Ava", "password", 4, message), message, "add Ava");
    expectOk(desk.add("Ben", "printer", 10, message), message, "add Ben");
    expectOk(desk.add("Cara", "wifi", 6, message), message, "add Cara");
    expectOk(desk.add("Dan", "account", 8, message), message, "add Dan");
    expect(desk.nextId() == 5, "next id is 5");

    vector<Ticket> line = desk.waiting();
    expect(line.size() == 4 && line[0].id == 1 && line[3].id == 4, "ids grow from the front");
    string listing = desk.print();
    expect(contains(listing, "4 tickets waiting, 28 min of work."), "print header");
    expect(listing.find("Ava") < listing.find("Ben") && listing.find("Ben") < listing.find("Cara") &&
               listing.find("Cara") < listing.find("Dan"),
           "print walks front to rear");
    expect(contains(listing, "Total waiting: 28 min."), "print total");

    expect(desk.searchId(1) == "#1 Ava (password, 4 min) is 1st in line, estimated wait 0 min.\n",
           "search front");
    expect(desk.searchId(2) == "#2 Ben (printer, 10 min) is 2nd in line, estimated wait 4 min.\n",
           "search second");
    expect(desk.searchId(3) == "#3 Cara (wifi, 6 min) is 3rd in line, estimated wait 14 min.\n",
           "search middle by id");
    expect(contains(desk.searchName("CARA"), "3rd in line, estimated wait 14 min."), "search name ignores case");
    expect(contains(desk.searchName("a"), "3 tickets match"), "search name finds every match");
    expect(desk.searchId(9) == "No ticket with id 9.\n", "missing id");
    expect(contains(desk.searchName("Zed"), "No waiting ticket matches"), "missing name");

    expectOk(desk.cancel(1, message), message, "cancel front");
    expect(contains(message, "who was 1st in line"), "cancel names the front position");
    expectSame(desk.waiting(), vector<Ticket>{line[1], line[2], line[3]}, "front cancel keeps the rest");
    expectOk(desk.undo(message), message, "undo front cancel");

    line = desk.waiting();
    expectOk(desk.cancel(3, message), message, "cancel middle");
    expect(contains(message, "who was 3rd in line"), "middle position");
    expectSame(desk.waiting(), vector<Ticket>{line[0], line[1], line[3]}, "middle cancel keeps order");
    expectOk(desk.undo(message), message, "undo middle cancel");

    line = desk.waiting();
    expectOk(desk.cancel(4, message), message, "cancel rear");
    expect(contains(message, "who was 4th in line"), "rear position");
    expectSame(desk.waiting(), vector<Ticket>{line[0], line[1], line[2]}, "rear cancel keeps order");
    expectOk(desk.undo(message), message, "undo rear cancel");
    expectSame(desk.waiting(), line, "three cancel/undo pairs restore the line");

    expectOk(desk.serve(message), message, "serve Ava");
    expect(contains(message, "Served #1 Ava"), "serve names the front ticket");
    expect(desk.served().size() == 1 && desk.served()[0].id == 1, "served log records Ava");
    expect(desk.waiting()[0].name == "Ben", "Ben is the new front");
    expect(contains(desk.searchId(1), "has already been served"), "search finds a served id");
    expect(!desk.cancel(1, message) && contains(message, "has already been served"),
           "cancel of a served id fails");
    expect(desk.waiting().size() == 3, "failed cancel does not change the line");

    HelpDesk emptyDesk(4, 4);
    expect(!emptyDesk.serve(message) && contains(message, "queue is empty"), "serve on empty fails");
    expect(contains(emptyDesk.print(), "Total waiting: 0 min."), "print empty");

    HelpDesk packed(2, 8);
    expectOk(packed.add("Ava", "password", 4, message), message, "pack first");
    expectOk(packed.add("Ben", "printer", 4, message), message, "pack second");
    expect(!packed.add("Cara", "wifi", 4, message) && contains(message, "queue is full"), "third add hits the queue");
    expect(packed.waiting().size() == 2 && packed.nextId() == 3, "rejected add does not take an id");
}

static void testUndoAndFiles() {
    cout << "=== M3 undo and files ===\n";
    HelpDesk desk(16, 16);
    string message;
    expectOk(desk.add("Maya Chen", "password", 6, message), message, "seed Maya");
    expectOk(desk.add("Luis Ortega", "printer", 18, message), message, "seed Luis");
    expectOk(desk.add("Priya Shah", "wifi", 10, message), message, "seed Priya");
    expectOk(desk.add("Elena Vasquez", "software", 25, message), message, "seed Elena");

    vector<Ticket> before = desk.waiting();
    int nextBefore = desk.nextId();
    int servedBefore = static_cast<int>(desk.served().size());
    int undoBefore = desk.undoCount();

    expectOk(desk.serve(message), message, "serve before the three undos");
    expectOk(desk.cancel(3, message), message, "cancel Priya");
    expect(desk.waiting().size() == 2 && desk.waiting()[0].name == "Luis Ortega" &&
               desk.waiting()[1].name == "Elena Vasquez",
           "after serve and cancel the line is Luis, Elena");
    expectOk(desk.add("Jonah Blake", "account", 8, message), message, "add Jonah");
    expect(desk.waiting().size() == 3 && desk.waiting()[2].id == 5, "Jonah is id 5 at the rear");

    expectOk(desk.undo(message), message, "undo 1");
    expect(contains(message, "Undo add: removed #5"), "first undo removes Jonah");
    expectOk(desk.undo(message), message, "undo 2");
    expect(contains(message, "back at position 2"), "second undo puts Priya back");
    expectOk(desk.undo(message), message, "undo 3");
    expect(contains(message, "back at the front"), "third undo puts Maya at the front");

    expectSame(desk.waiting(), before, "three undos restore the queue exactly");
    expect(desk.nextId() == nextBefore, "three undos restore the next id");
    expect(static_cast<int>(desk.served().size()) == servedBefore, "three undos restore the served log");
    expect(desk.undoCount() == undoBefore, "the four adds are still on the stack");

    expectOk(desk.cancel(2, message), message, "cancel Luis for a later add");
    expectOk(desk.add("Jonah Blake", "account", 8, message), message, "add after that cancel");
    expectOk(desk.undo(message), message, "undo the add first");
    expect(desk.waiting().size() == 3 && desk.waiting()[1].name == "Priya Shah", "Luis is still gone");
    expectOk(desk.undo(message), message, "undo the cancel");
    expect(contains(message, "back at position 2"), "Luis returns to position 2");
    expectSame(desk.waiting(), before, "cancel-then-add undoes back to the same line");

    HelpDesk only(4, 4);
    expectOk(only.add("Ava", "password", 4, message), message, "single add");
    expectOk(only.cancel(1, message), message, "cancel the only ticket");
    expect(only.waiting().empty(), "line is empty");
    expectOk(only.undo(message), message, "undo cancel of the only ticket");
    expect(only.waiting().size() == 1 && only.waiting()[0].name == "Ava", "the only ticket is back");
    expectOk(only.serve(message), message, "serve the only ticket");
    expectOk(only.undo(message), message, "undo that serve");
    expect(only.waiting().size() == 1 && only.served().empty(), "serve of one ticket is reversed");
    // Stack still holds the original add. Undo removes Ava and gives the id back.
    expectOk(only.undo(message), message, "undo the original add");
    expect(only.waiting().empty() && only.nextId() == 1, "undo add gives the id back");
    expect(!only.undo(message) && contains(message, "Nothing to undo"), "empty stack");

    HelpDesk blocked(8, 1);
    expectOk(blocked.add("Ava", "password", 4, message), message, "stack accepts the first add");
    expect(!blocked.add("Ben", "printer", 4, message) && contains(message, "undo stack is full"),
           "second add is refused when the stack is full");
    expect(blocked.waiting().size() == 1 && blocked.nextId() == 2, "refused add does not enqueue");

    const char* quotePath = "/tmp/helpdesk-c864-quotes.csv";
    HelpDesk round(16, 16);
    expectOk(round.add("O'Brien, Sean", "account", 8, message), message, "add a comma name");
    expectOk(round.add("Sam \"Chip\" Ortiz", "wifi", 11, message), message, "add a quoted name");
    expectOk(round.add("Priya Shah", "printer", 15, message), message, "add Priya");
    expectOk(round.add("Nora Bennett", "password", 6, message), message, "add Nora");
    expectOk(round.cancel(3, message), message, "cancel Priya so the file has a gap");
    expect(round.nextId() == 5, "next id stays 5 after cancel");
    expectOk(round.save(quotePath, message), message, "save the gapped queue");

    ifstream raw(quotePath);
    string body;
    string rawLine;
    while (getline(raw, rawLine)) body += rawLine + "\n";
    expect(contains(body, "\"O'Brien, Sean\""), "comma name is quoted");
    expect(contains(body, "\"Sam \"\"Chip\"\" Ortiz\""), "embedded quotes are doubled");
    expect(!contains(body, "Priya"), "cancelled ticket is not in the file");

    HelpDesk dirty(16, 16);
    expectOk(dirty.add("Temp", "password", 3, message), message, "dirty the destination desk");
    expectOk(dirty.load(quotePath, message), message, "load the saved queue");
    expect(contains(message, "Replaced the current desk"), "load says it replaced the desk");
    expect(dirty.undoCount() == 0 && dirty.served().empty(), "load clears undo and the served log");
    expect(!dirty.undo(message) && contains(message, "Nothing to undo"), "loaded actions are not undone");
    expect(dirty.waiting().size() == 3, "three waiting tickets reloaded");
    expect(dirty.waiting()[0].name == "O'Brien, Sean" && dirty.waiting()[0].id == 1, "Sean keeps id 1");
    expect(dirty.waiting()[1].name == "Sam \"Chip\" Ortiz" && dirty.waiting()[1].minutes == 11,
           "Chip keeps his minutes");
    expect(dirty.waiting()[2].id == 4 && dirty.waiting()[2].name == "Nora Bennett", "Nora keeps id 4");
    expect(dirty.nextId() == 5, "next id is one past the largest saved id");

    HelpDesk blank(8, 8);
    const char* emptyPath = "/tmp/helpdesk-c864-empty.csv";
    expectOk(blank.save(emptyPath, message), message, "save an empty queue");
    expectOk(blank.add("Ava", "password", 4, message), message, "then add someone");
    expectOk(blank.load(emptyPath, message), message, "load the empty file");
    expect(blank.waiting().empty() && blank.nextId() == 1, "empty file reloads an empty desk");

    vector<Ticket> kept = dirty.waiting();
    int keptNext = dirty.nextId();
    const char* badPath = "/tmp/helpdesk-c864-bad.csv";
    expect(writeRaw(badPath, "id,name,category,minutes\n1,Ava,password,0\n"), "write bad minutes");
    expect(!dirty.load(badPath, message) && contains(message, "minutes must be a positive number"),
           "bad minutes are rejected");
    expectSame(dirty.waiting(), kept, "failed load keeps the queue");
    expect(dirty.nextId() == keptNext, "failed load keeps the next id");

    expect(writeRaw("/tmp/helpdesk-c864-dup.csv",
                    "id,name,category,minutes\n2,Ava,password,3\n2,Ben,printer,4\n"),
           "write duplicate ids");
    expect(!dirty.load("/tmp/helpdesk-c864-dup.csv", message) && contains(message, "duplicate id 2"),
           "duplicate id is rejected");
    expectSame(dirty.waiting(), kept, "duplicate load keeps the queue");

    expect(!dirty.load("/tmp/helpdesk-c864-missing.csv", message) && contains(message, "Cannot open"),
           "missing file is rejected");

    expect(writeRaw("/tmp/helpdesk-c864-alias.csv",
                    "minutes, student, category\n6, Maya Chen, password\n"),
           "write an aliased header");
    HelpDesk alias(8, 8);
    expectOk(alias.load("/tmp/helpdesk-c864-alias.csv", message), message, "load student/minutes columns");
    expect(alias.waiting().size() == 1 && alias.waiting()[0].name == "Maya Chen" &&
               alias.waiting()[0].minutes == 6 && alias.waiting()[0].id == 1,
           "aliases assign id 1");

    string bom;
    bom.push_back(static_cast<char>(0xEF));
    bom.push_back(static_cast<char>(0xBB));
    bom.push_back(static_cast<char>(0xBF));
    bom += "name,category,minutes\r\nNoah Patel,password,7\r\n\r\n";
    expect(writeRaw("/tmp/helpdesk-c864-crlf.csv", bom), "write BOM and CRLF");
    HelpDesk crlf(8, 8);
    expectOk(crlf.load("/tmp/helpdesk-c864-crlf.csv", message), message, "load BOM and CRLF");
    expect(crlf.waiting().size() == 1 && crlf.waiting()[0].name == "Noah Patel", "CRLF row survives");

    expect(writeRaw("/tmp/helpdesk-c864-quote.csv",
                    "name,category,minutes\n\"Sam \"\"Chip\"\" Ortiz\",wifi,11\n"),
           "write a doubled quote");
    HelpDesk quotes(8, 8);
    expectOk(quotes.load("/tmp/helpdesk-c864-quote.csv", message), message, "load doubled quotes");
    expect(quotes.waiting().size() == 1 && quotes.waiting()[0].name == "Sam \"Chip\" Ortiz",
           "doubled quotes become one quote");

    expect(writeRaw("/tmp/helpdesk-c864-badquote.csv", "name,category,minutes\n\"Sam,wifi,11\n"),
           "write a broken quote");
    expect(!quotes.load("/tmp/helpdesk-c864-badquote.csv", message) && contains(message, "unterminated quote"),
           "broken quote is rejected");
    expect(quotes.waiting().size() == 1, "broken quote does not clobber the desk");

    string session;
    HelpDesk commands(8, 8);
    expect(handleLine(commands, "add Maya Chen password 6", session) && contains(session, "Added #1 Maya Chen"),
           "command add");
    expect(handleLine(commands, "print", session) && contains(session, "Total waiting: 6 min."), "command print");
    expect(handleLine(commands, "search name maya", session) && contains(session, "1st in line"), "command search");
    expect(handleLine(commands, "serve", session) && contains(session, "Served #1"), "command serve");
    expect(handleLine(commands, "undo", session) && contains(session, "back at the front"), "command undo");
    expect(handleLine(commands, "cancel 1", session) && contains(session, "Cancelled #1"), "command cancel");
    expect(handleLine(commands, "status", session) && contains(session, "Waiting: 0"), "command status");
    expect(!handleLine(commands, "quit", session), "quit ends the session");
}

static void testDay(const TicketTable& day) {
    cout << "=== M3 load the day file ===\n";
    expect(day.ok, day.ok ? "opened the day file" : day.error);
    if (!day.ok) return;
    expect(day.tickets.size() == 27, "27 tickets in the day");
    expect(day.hasArrival, "day file has arrivals");
    expect(day.tickets[0].name == "Maya Chen" && day.tickets[0].minutes == 6 && day.arrivals[0] == 0,
           "day starts with Maya at minute 0");
    expect(day.tickets[3].name == "O'Brien, Sean" && day.arrivals[3] == 2, "quoted name keeps the comma");
    expect(day.tickets[26].name == "Nora Bennett" && day.arrivals[26] == 450, "day ends with Nora");

    long long work = 0;
    int n = static_cast<int>(day.tickets.size());
    for (int i = 0; i < n; i++) work += day.tickets[i].minutes;
    expect(work == 367, "the day is 367 minutes of work");

    HelpDesk desk(64, 64);
    string message;
    expectOk(desk.add("Temp", "password", 3, message), message, "something to replace");
    expectOk(desk.load(DAY_PATH, message), message, "load data/day.csv");
    expect(desk.waiting().size() == 27 && desk.nextId() == 28, "load assigns ids 1..27");
    expect(desk.undoCount() == 0, "load clears the add that was replaced");
    expect(desk.waiting()[0].name == "Maya Chen" && desk.waiting()[26].name == "Nora Bennett",
           "file order is the waiting order");
    expect(contains(desk.print(), "Total waiting: 367 min."), "loaded line totals 367");
    expect(contains(desk.searchName("O'Brien"), "4th in line, estimated wait 34 min."),
           "live wait ignores arrival and sums the minutes in front");

    long long chrisWait = sumBefore(day.tickets, 5);
    long long graceWait = sumBefore(day.tickets, 12);
    string found = desk.searchName("Kim");
    expect(contains(found, "2 tickets match"), "two Kims");
    expect(contains(found, "Chris Kim") && contains(found, "6th in line, estimated wait " + to_string(chrisWait) + " min."),
           "Chris Kim's place in the loaded line");
    expect(contains(found, "Grace Kim") && contains(found, "13th in line, estimated wait " + to_string(graceWait) + " min."),
           "Grace Kim's place in the loaded line");

    const char* savedDay = "/tmp/helpdesk-c864-day-queue.csv";
    expectOk(desk.save(savedDay, message), message, "save the loaded day");
    HelpDesk again(64, 64);
    expectOk(again.load(savedDay, message), message, "reload the saved day");
    expectSame(again.waiting(), desk.waiting(), "save/load keeps every field and the order");
    expect(again.nextId() == 28, "reloaded next id");
}

static void testSimulation(const TicketTable& day) {
    cout << "=== M4 one day, 1 agent and 2 agents ===\n";
    string error;

    TicketTable lateFirst;
    lateFirst.ok = true;
    lateFirst.hasArrival = true;
    lateFirst.tickets.push_back(Ticket(1, "Late", "software", 10));
    lateFirst.tickets.push_back(Ticket(2, "Early", "password", 9));
    lateFirst.arrivals.push_back(5);
    lateFirst.arrivals.push_back(0);
    SimResult sorted;
    expect(simulateAgents(lateFirst, 1, sorted, error), error.empty() ? "sort arrivals" : error);
    expect(sorted.waits.size() == 2 && sorted.waits[0] == 4 && sorted.waits[1] == 0,
           "an earlier arrival in a later row is served first");

    SimResult none;
    expect(!simulateAgents(lateFirst, 0, none, error) && contains(error, "at least one"),
           "zero agents is rejected");

    TicketTable hand;
    hand.ok = true;
    hand.hasArrival = true;
    hand.tickets.push_back(Ticket(1, "A", "password", 10));
    hand.tickets.push_back(Ticket(2, "B", "printer", 5));
    hand.tickets.push_back(Ticket(3, "C", "wifi", 4));
    hand.arrivals.push_back(0);
    hand.arrivals.push_back(0);
    hand.arrivals.push_back(6);
    SimResult one;
    SimResult two;
    expect(simulateAgents(hand, 1, one, error), "hand simulation, 1 agent");
    expect(one.waits.size() == 3 && one.waits[0] == 0 && one.waits[1] == 10 && one.waits[2] == 9,
           "1 agent waits 0, 10, 9");
    expect(oneDecimal(one.averageWait()) == "6.3" && one.longestWait == 10 && one.finish == 19,
           "1 agent average 6.3, longest 10, finish 19");
    expect(simulateAgents(hand, 2, two, error), "hand simulation, 2 agents");
    expect(two.waits[0] == 0 && two.waits[1] == 0 && two.waits[2] == 0 && two.noWait == 3 &&
               oneDecimal(two.averageWait()) == "0.0",
           "2 agents all wait 0 on the spaced example");

    TicketTable burst;
    burst.ok = true;
    burst.hasArrival = true;
    burst.tickets.push_back(Ticket(1, "A", "hardware", 10));
    burst.tickets.push_back(Ticket(2, "B", "hardware", 10));
    burst.tickets.push_back(Ticket(3, "C", "password", 4));
    burst.arrivals.push_back(0);
    burst.arrivals.push_back(0);
    burst.arrivals.push_back(1);
    SimResult burstTwo;
    expect(simulateAgents(burst, 2, burstTwo, error), "two agents, third ticket waits");
    expect(burstTwo.waits[0] == 0 && burstTwo.waits[1] == 0 && burstTwo.waits[2] == 9 &&
               burstTwo.longestWait == 9 && oneDecimal(burstTwo.averageWait()) == "3.0",
           "third ticket waits 9, average 3.0");

    if (!day.ok || day.tickets.size() < 4) return;
    TicketTable opening;
    opening.ok = true;
    opening.hasArrival = true;
    for (int i = 0; i < 4; i++) {
        opening.tickets.push_back(day.tickets[i]);
        opening.arrivals.push_back(day.arrivals[i]);
    }
    SimResult openOne;
    SimResult openTwo;
    expect(simulateAgents(opening, 1, openOne, error), "opening rush, 1 agent");
    expect(openOne.waits[0] == 0 && openOne.waits[1] == 6 && openOne.waits[2] == 24 && openOne.waits[3] == 32,
           "Maya 0, Luis 6, Priya 24, Sean 32");
    expect(openOne.finish == 42, "one agent finishes the opening four at minute 42");
    expect(simulateAgents(opening, 2, openTwo, error), "opening rush, 2 agents");
    expect(openTwo.waits[0] == 0 && openTwo.waits[1] == 0 && openTwo.waits[2] == 6 && openTwo.waits[3] == 14,
           "two agents: Maya 0, Luis 0, Priya 6, Sean 14");
    expect(openTwo.finish == 24, "two agents finish the opening four at minute 24");

    SimResult dayOne;
    SimResult dayTwo;
    expect(simulateAgents(day, 1, dayOne, error), "full day, 1 agent");
    expect(simulateAgents(day, 2, dayTwo, error), "full day, 2 agents");
    expect(dayOne.waits.size() == 27 && dayTwo.waits.size() == 27, "a wait for every ticket");
    expect(dayOne.averageWait() > dayTwo.averageWait(), "two agents cut the average wait");
    expect(dayOne.longestWait >= dayTwo.longestWait, "two agents do not make the longest wait worse");
    expect(dayTwo.noWait >= dayOne.noWait, "two agents leave at least as many people with no wait");
    expect(dayOne.finish >= dayTwo.finish, "two agents finish no later");
    expect(oneDecimal(dayOne.averageWait()) == "34.8" && dayOne.longestWait == 81 &&
               dayOne.noWait == 8 && dayOne.finish == 456 &&
               day.tickets[dayOne.longestIndex].name == "Noah Patel",
           "1 agent: average 34.8, longest 81 (Noah Patel), finish 456");
    expect(oneDecimal(dayTwo.averageWait()) == "3.2" && dayTwo.longestWait == 15 &&
               dayTwo.noWait == 18 && dayTwo.finish == 456 &&
               day.tickets[dayTwo.longestIndex].name == "Ben Carter",
           "2 agents: average 3.2, longest 15 (Ben Carter), finish 456");

    cout << "\n" << simulationReport(DAY_PATH, day) << "\n";
}

static int runTests() {
    gChecks = 0;
    gFailures = 0;
    testQueue();
    testStack();
    testCommands();
    testUndoAndFiles();
    TicketTable day = readTicketTable(DAY_PATH);
    testDay(day);
    testSimulation(day);
    if (gFailures == 0) cout << "All checks passed (" << gChecks << ").\n";
    else cout << gFailures << " failed out of " << gChecks << " checks.\n";
    return gFailures == 0 ? 0 : 1;
}

int main(int argc, char** argv) {
    vector<string> args;
    for (int i = 1; i < argc; i++) args.push_back(argv[i]);

    if (!args.empty() && args[0] == "--test") return runTests();
    if (!args.empty() && (args[0] == "--help" || args[0] == "-h")) {
        cout << helpText();
        return 0;
    }
    if (!args.empty() && args[0] == "--simulate") {
        string path = args.size() >= 2 ? args[1] : DAY_PATH;
        TicketTable table = readTicketTable(path);
        if (!table.ok) {
            cout << table.error << "\n";
            return 1;
        }
        cout << simulationReport(path, table);
        return 0;
    }

    HelpDesk desk;
    if (!args.empty()) {
        string message;
        if (!desk.load(args[0], message)) {
            cout << message;
            return 1;
        }
        cout << message;
    }
    repl(desk);
    return 0;
}
