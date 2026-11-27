#include "TicketFile.h"

#include "Text.h"

#include <fstream>
#include <string>
#include <vector>

using namespace std;

TicketTable::TicketTable() : ok(false), hasId(false), hasArrival(false) {}

static bool parseFields(const string& line, vector<string>& fields, string& error) {
    fields.clear();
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
            if (!current.empty()) {
                error = "unexpected quote";
                return false;
            }
            inQuotes = true;
        } else if (ch == ',') {
            fields.push_back(trim(current));
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    if (inQuotes) {
        error = "unterminated quote";
        return false;
    }
    fields.push_back(trim(current));
    return true;
}

static string csvField(const string& text) {
    bool quote = false;
    int n = static_cast<int>(text.size());
    for (int i = 0; i < n; i++) {
        char ch = text[i];
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') quote = true;
    }
    if (!quote) return text;
    string out = "\"";
    for (int i = 0; i < n; i++) {
        if (text[i] == '"') out += "\"\"";
        else out.push_back(text[i]);
    }
    out.push_back('"');
    return out;
}

static void stripBom(string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line = line.substr(3);
    }
}

struct Columns {
    int id;
    int name;
    int category;
    int minutes;
    int arrival;
    Columns() : id(-1), name(-1), category(-1), minutes(-1), arrival(-1) {}
};

static bool bindColumn(const string& field, int index, Columns& columns, string& error) {
    string key = lowerCopy(trim(field));
    int* dest = 0;
    if (key == "id" || key == "ticket" || key == "ticket_id") dest = &columns.id;
    else if (key == "name" || key == "student" || key == "student_name") dest = &columns.name;
    else if (key == "category") dest = &columns.category;
    else if (key == "minutes" || key == "mins") dest = &columns.minutes;
    else if (key == "arrival" || key == "arrived") dest = &columns.arrival;
    else {
        error = "unknown column \"" + trim(field) + "\"";
        return false;
    }
    if (*dest != -1) {
        error = "duplicate column \"" + trim(field) + "\"";
        return false;
    }
    *dest = index;
    return true;
}

static bool seenId(const vector<Ticket>& tickets, int id) {
    int n = static_cast<int>(tickets.size());
    for (int i = 0; i < n; i++) {
        if (tickets[i].id == id) return true;
    }
    return false;
}

TicketTable readTicketTable(const string& path) {
    TicketTable table;
    ifstream in(path);
    if (!in) {
        table.error = "Cannot open " + path + ".";
        return table;
    }

    struct RawLine {
        int number;
        string text;
    };
    vector<RawLine> rows;
    string raw;
    int lineNumber = 0;
    while (getline(in, raw)) {
        lineNumber++;
        if (!raw.empty() && raw.back() == '\r') raw.pop_back();
        if (lineNumber == 1) stripBom(raw);
        if (trim(raw).empty()) continue;
        RawLine row;
        row.number = lineNumber;
        row.text = raw;
        rows.push_back(row);
    }
    if (rows.empty()) {
        table.error = path + " is empty.";
        return table;
    }

    vector<string> headerFields;
    string parseError;
    if (!parseFields(rows[0].text, headerFields, parseError)) {
        table.error = path + ":" + to_string(rows[0].number) + ": " + parseError + ".";
        return table;
    }

    Columns columns;
    int width = static_cast<int>(headerFields.size());
    for (int i = 0; i < width; i++) {
        if (!bindColumn(headerFields[i], i, columns, parseError)) {
            table.error = path + ":" + to_string(rows[0].number) + ": " + parseError + ".";
            return table;
        }
    }
    if (columns.name < 0 || columns.category < 0 || columns.minutes < 0) {
        table.error = path + ":" + to_string(rows[0].number) +
            ": header needs name, category, and minutes columns.";
        return table;
    }
    table.hasId = columns.id >= 0;
    table.hasArrival = columns.arrival >= 0;

    int nextId = 1;
    for (int r = 1; r < static_cast<int>(rows.size()); r++) {
        vector<string> fields;
        if (!parseFields(rows[r].text, fields, parseError)) {
            table.error = path + ":" + to_string(rows[r].number) + ": " + parseError + ".";
            return table;
        }
        if (static_cast<int>(fields.size()) != width) {
            table.error = path + ":" + to_string(rows[r].number) + ": expected " +
                to_string(width) + " fields, found " + to_string(fields.size()) + ".";
            return table;
        }

        int id = nextId;
        if (table.hasId) {
            if (!parseInt(fields[columns.id], id) || id <= 0) {
                table.error = path + ":" + to_string(rows[r].number) +
                    ": id must be a positive number.";
                return table;
            }
            if (seenId(table.tickets, id)) {
                table.error = path + ":" + to_string(rows[r].number) +
                    ": duplicate id " + to_string(id) + ".";
                return table;
            }
        } else if (nextId == 2147483647) {
            table.error = path + ":" + to_string(rows[r].number) + ": no ticket ids left.";
            return table;
        }

        string name = fields[columns.name];
        string category = fields[columns.category];
        if (name.empty() || category.empty()) {
            table.error = path + ":" + to_string(rows[r].number) +
                ": name and category are required.";
            return table;
        }

        int minutes = 0;
        if (!parseInt(fields[columns.minutes], minutes) || minutes <= 0) {
            table.error = path + ":" + to_string(rows[r].number) +
                ": minutes must be a positive number.";
            return table;
        }

        int arrival = 0;
        if (table.hasArrival) {
            if (!parseInt(fields[columns.arrival], arrival)) {
                table.error = path + ":" + to_string(rows[r].number) +
                    ": arrival must be a minute number, 0 or more.";
                return table;
            }
        }

        table.tickets.push_back(Ticket(id, name, category, minutes));
        table.arrivals.push_back(arrival);
        if (!table.hasId) nextId++;
    }

    table.ok = true;
    return table;
}

bool writeQueue(const string& path, const vector<Ticket>& waiting, string& error) {
    ofstream out(path);
    if (!out) {
        error = "Cannot write " + path + ".";
        return false;
    }
    out << "id,name,category,minutes\n";
    int n = static_cast<int>(waiting.size());
    for (int i = 0; i < n; i++) {
        const Ticket& ticket = waiting[i];
        out << ticket.id << ","
            << csvField(ticket.name) << ","
            << csvField(ticket.category) << ","
            << ticket.minutes << "\n";
    }
    if (!out) {
        error = "Cannot write " + path + ".";
        return false;
    }
    return true;
}
