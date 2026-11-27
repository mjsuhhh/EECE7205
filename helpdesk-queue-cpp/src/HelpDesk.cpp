#include "HelpDesk.h"

#include "Text.h"
#include "TicketFile.h"

#include <climits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

HelpDesk::HelpDesk(int queueCapacity, int stackCapacity)
    : queue_(queueCapacity), actions_(stackCapacity), nextId_(1) {}

static string ordinal(int n) {
    int tail = n % 100;
    if (tail >= 11 && tail <= 13) return to_string(n) + "th";
    switch (n % 10) {
        case 1: return to_string(n) + "st";
        case 2: return to_string(n) + "nd";
        case 3: return to_string(n) + "rd";
        default: return to_string(n) + "th";
    }
}

static bool nameMatches(const string& name, const string& query) {
    return lowerCopy(name).find(lowerCopy(query)) != string::npos;
}

static string waitingPhrase(const Ticket& ticket, int index, long long wait) {
    ostringstream out;
    out << "#" << ticket.id << " " << ticket.label()
        << " is " << ordinal(index + 1) << " in line, estimated wait "
        << wait << " min.\n";
    return out.str();
}

bool HelpDesk::pushAction(const Action& action, string& message, const string& refused) {
    if (actions_.push(action)) return true;
    message = refused;
    return false;
}

bool HelpDesk::add(const string& name, const string& category, int minutes, string& message) {
    string who = trim(name);
    string kind = trim(category);
    if (who.empty() || kind.empty()) {
        message = "Name and category are required.\n";
        return false;
    }
    if (minutes <= 0) {
        message = "Minutes must be a positive number.\n";
        return false;
    }
    if (nextId_ < 1) {
        message = "No ticket ids left.\n";
        return false;
    }
    if (queue_.full()) {
        message = "The queue is full (" + to_string(queue_.capacity()) +
            "). Ticket was not added.\n";
        return false;
    }
    if (actions_.full()) {
        message = "The undo stack is full (" + to_string(actions_.capacity()) +
            "). Ticket was not added.\n";
        return false;
    }

    int before = nextId_;
    Ticket ticket(before, who, kind, minutes);
    if (nextId_ < INT_MAX) nextId_++;
    else nextId_ = 0;

    if (!queue_.enqueue(ticket)) {
        nextId_ = before;
        message = "The queue is full (" + to_string(queue_.capacity()) +
            "). Ticket was not added.\n";
        return false;
    }

    Action action;
    action.kind = ActionKind::Add;
    action.ticket = ticket;
    action.position = queue_.size() - 1;
    action.nextIdBefore = before;
    if (!pushAction(action, message,
            "The undo stack is full (" + to_string(actions_.capacity()) +
            "). Ticket was not added.\n")) {
        Ticket discarded;
        queue_.removeAt(queue_.size() - 1, discarded);
        nextId_ = before;
        return false;
    }

    message = "Added #" + to_string(ticket.id) + " " + ticket.label() + ". " +
        to_string(queue_.size()) + " waiting.\n";
    return true;
}

bool HelpDesk::serve(string& message) {
    if (queue_.empty()) {
        message = "The queue is empty. Nobody to serve.\n";
        return false;
    }
    if (actions_.full()) {
        message = "The undo stack is full (" + to_string(actions_.capacity()) +
            "). Nobody was served.\n";
        return false;
    }

    Ticket ticket;
    if (!queue_.dequeue(ticket)) {
        message = "The queue is empty. Nobody to serve.\n";
        return false;
    }
    served_.push_back(ticket);

    Action action;
    action.kind = ActionKind::Serve;
    action.ticket = ticket;
    action.position = 0;
    action.nextIdBefore = nextId_;
    if (!pushAction(action, message,
            "The undo stack is full (" + to_string(actions_.capacity()) +
            "). Nobody was served.\n")) {
        queue_.insertAt(0, ticket);
        served_.pop_back();
        return false;
    }

    message = "Served #" + to_string(ticket.id) + " " + ticket.label() + ". " +
        to_string(queue_.size()) + " still waiting.\n";
    return true;
}

bool HelpDesk::cancel(int id, string& message) {
    int index = queue_.indexOfId(id);
    if (index < 0) {
        int n = static_cast<int>(served_.size());
        for (int i = 0; i < n; i++) {
            if (served_[i].id == id) {
                message = "#" + to_string(id) + " " + served_[i].label() +
                    " has already been served.\n";
                return false;
            }
        }
        message = "No waiting ticket with id " + to_string(id) + ".\n";
        return false;
    }
    if (actions_.full()) {
        message = "The undo stack is full (" + to_string(actions_.capacity()) +
            "). Ticket was not cancelled.\n";
        return false;
    }

    Ticket ticket;
    if (!queue_.removeAt(index, ticket)) {
        message = "No waiting ticket with id " + to_string(id) + ".\n";
        return false;
    }

    Action action;
    action.kind = ActionKind::Cancel;
    action.ticket = ticket;
    action.position = index;
    action.nextIdBefore = nextId_;
    if (!pushAction(action, message,
            "The undo stack is full (" + to_string(actions_.capacity()) +
            "). Ticket was not cancelled.\n")) {
        queue_.insertAt(index, ticket);
        return false;
    }

    message = "Cancelled #" + to_string(ticket.id) + " " + ticket.label() +
        ", who was " + ordinal(index + 1) + " in line. " +
        to_string(queue_.size()) + " still waiting.\n";
    return true;
}

bool HelpDesk::undo(string& message) {
    if (actions_.empty()) {
        message = "Nothing to undo.\n";
        return false;
    }

    Action action;
    actions_.peek(action);

    if (action.kind == ActionKind::Add) {
        Ticket rear;
        if (!queue_.at(queue_.size() - 1, rear) || rear.id != action.ticket.id) {
            message = "Undo add failed: #" + to_string(action.ticket.id) +
                " is not at the rear.\n";
            return false;
        }
        Ticket removed;
        queue_.removeAt(queue_.size() - 1, removed);
        actions_.pop(action);
        nextId_ = action.nextIdBefore;
        message = "Undo add: removed #" + to_string(removed.id) + " " + removed.label() +
            ". " + to_string(queue_.size()) + " waiting.\n";
        return true;
    }

    if (action.kind == ActionKind::Serve) {
        if (queue_.full()) {
            message = "Undo serve failed: the queue is full.\n";
            return false;
        }
        if (served_.empty() || served_.back().id != action.ticket.id) {
            message = "Undo serve failed: #" + to_string(action.ticket.id) +
                " is not the last ticket served.\n";
            return false;
        }
        if (!queue_.insertAt(0, action.ticket)) {
            message = "Undo serve failed: the queue is full.\n";
            return false;
        }
        served_.pop_back();
        actions_.pop(action);
        nextId_ = action.nextIdBefore;
        message = "Undo serve: #" + to_string(action.ticket.id) + " " + action.ticket.label() +
            " is back at the front of the line. " + to_string(queue_.size()) + " waiting.\n";
        return true;
    }

    if (queue_.full()) {
        message = "Undo cancel failed: the queue is full.\n";
        return false;
    }
    if (action.position < 0 || action.position > queue_.size() ||
        queue_.indexOfId(action.ticket.id) >= 0) {
        message = "Undo cancel failed: #" + to_string(action.ticket.id) +
            " cannot return to position " + to_string(action.position + 1) + ".\n";
        return false;
    }
    if (!queue_.insertAt(action.position, action.ticket)) {
        message = "Undo cancel failed: the queue is full.\n";
        return false;
    }
    actions_.pop(action);
    nextId_ = action.nextIdBefore;
    message = "Undo cancel: #" + to_string(action.ticket.id) + " " + action.ticket.label() +
        " is back at position " + to_string(action.position + 1) + ". " +
        to_string(queue_.size()) + " waiting.\n";
    return true;
}

string HelpDesk::print() const {
    vector<Ticket> line = queue_.items();
    ostringstream out;
    if (line.empty()) {
        out << "No tickets are waiting.\nTotal waiting: 0 min.\n";
        return out.str();
    }

    int nameWidth = 4;
    int catWidth = 8;
    long long total = 0;
    int n = static_cast<int>(line.size());
    for (int i = 0; i < n; i++) {
        if (static_cast<int>(line[i].name.size()) > nameWidth) {
            nameWidth = static_cast<int>(line[i].name.size());
        }
        if (static_cast<int>(line[i].category.size()) > catWidth) {
            catWidth = static_cast<int>(line[i].category.size());
        }
        total += line[i].minutes;
    }

    out << n << (n == 1 ? " ticket waiting, " : " tickets waiting, ")
        << total << " min of work.\n";
    out << padRight("pos", 5) << padRight("id", 6)
        << padRight("name", nameWidth + 2) << padRight("category", catWidth + 2)
        << padLeft("minutes", 8) << "  " << padLeft("est.wait", 8) << "\n";

    long long ahead = 0;
    for (int i = 0; i < n; i++) {
        out << padRight(to_string(i + 1), 5)
            << padRight("#" + to_string(line[i].id), 6)
            << padRight(line[i].name, nameWidth + 2)
            << padRight(line[i].category, catWidth + 2)
            << padLeft(to_string(line[i].minutes), 8)
            << "  " << padLeft(to_string(ahead), 8) << "\n";
        ahead += line[i].minutes;
    }
    out << "Total waiting: " << total << " min.\n";
    return out.str();
}

string HelpDesk::searchId(int id) const {
    int index = queue_.indexOfId(id);
    if (index >= 0) {
        Ticket ticket;
        queue_.at(index, ticket);
        return waitingPhrase(ticket, index, queue_.minutesBefore(index));
    }
    int n = static_cast<int>(served_.size());
    for (int i = 0; i < n; i++) {
        if (served_[i].id == id) {
            return "#" + to_string(served_[i].id) + " " + served_[i].label() +
                " has already been served.\n";
        }
    }
    return "No ticket with id " + to_string(id) + ".\n";
}

string HelpDesk::searchName(const string& query) const {
    string needle = trim(query);
    if (needle.empty()) return "Name to search for is required.\n";

    vector<Ticket> line = queue_.items();
    vector<int> hits;
    int n = static_cast<int>(line.size());
    for (int i = 0; i < n; i++) {
        if (nameMatches(line[i].name, needle)) hits.push_back(i);
    }
    if (hits.empty()) return "No waiting ticket matches \"" + needle + "\".\n";

    ostringstream out;
    if (hits.size() > 1) {
        out << hits.size() << " tickets match \"" << needle << "\":\n";
    }
    int h = static_cast<int>(hits.size());
    for (int k = 0; k < h; k++) {
        int index = hits[k];
        out << waitingPhrase(line[index], index, queue_.minutesBefore(index));
    }
    return out.str();
}

string HelpDesk::servedList() const {
    if (served_.empty()) return "No tickets have been served.\n";
    ostringstream out;
    int n = static_cast<int>(served_.size());
    out << n << (n == 1 ? " ticket served:\n" : " tickets served:\n");
    for (int i = 0; i < n; i++) {
        out << "  #" << served_[i].id << " " << served_[i].label() << "\n";
    }
    return out.str();
}

string HelpDesk::status() const {
    ostringstream out;
    out << "Waiting: " << queue_.size()
        << "   Served: " << served_.size()
        << "   Next id: " << nextId_
        << "   Undo: " << actions_.size() << "\n";
    return out.str();
}

bool HelpDesk::load(const string& path, string& message) {
    TicketTable table = readTicketTable(path);
    if (!table.ok) {
        message = table.error + "\n";
        return false;
    }
    int n = static_cast<int>(table.tickets.size());
    if (n > queue_.capacity()) {
        message = path + " has " + to_string(n) + " tickets, but the queue holds " +
            to_string(queue_.capacity()) + ".\n";
        return false;
    }

    int maxId = 0;
    for (int i = 0; i < n; i++) {
        if (table.tickets[i].id > maxId) maxId = table.tickets[i].id;
    }
    if (maxId == INT_MAX) {
        message = path + " uses id " + to_string(INT_MAX) + ", so no further id can be assigned.\n";
        return false;
    }

    TicketQueue fresh(queue_.capacity());
    for (int i = 0; i < n; i++) {
        if (!fresh.enqueue(table.tickets[i])) {
            message = path + " has " + to_string(n) + " tickets, but the queue holds " +
                to_string(queue_.capacity()) + ".\n";
            return false;
        }
    }

    bool replacing = !queue_.empty() || !served_.empty() || !actions_.empty();
    queue_ = fresh;
    actions_.clear();
    served_.clear();
    nextId_ = maxId + 1;

    message = "Loaded " + to_string(n) + (n == 1 ? " ticket from " : " tickets from ") +
        path + ". Next id is " + to_string(nextId_) + ".\n";
    if (replacing) message += "Replaced the current desk. Undo history was cleared.\n";
    return true;
}

bool HelpDesk::save(const string& path, string& message) {
    string error;
    vector<Ticket> line = queue_.items();
    if (!writeQueue(path, line, error)) {
        message = error + "\n";
        return false;
    }
    int n = static_cast<int>(line.size());
    message = "Saved " + to_string(n) + (n == 1 ? " waiting ticket to " : " waiting tickets to ") +
        path + ".\n";
    return true;
}

vector<Ticket> HelpDesk::waiting() const { return queue_.items(); }

vector<Ticket> HelpDesk::served() const { return served_; }

int HelpDesk::nextId() const { return nextId_; }

int HelpDesk::undoCount() const { return actions_.size(); }
