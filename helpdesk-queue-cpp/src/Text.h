// EECE 7205 Mini Project — small string helpers shared by the desk.
// MyungJin Suh

#ifndef TEXT_H
#define TEXT_H

#include <cctype>
#include <string>

inline std::string trim(const std::string& text) {
    int lo = 0;
    int hi = static_cast<int>(text.size());
    while (lo < hi && std::isspace(static_cast<unsigned char>(text[lo]))) lo++;
    while (hi > lo && std::isspace(static_cast<unsigned char>(text[hi - 1]))) hi--;
    return text.substr(lo, hi - lo);
}

inline std::string lowerCopy(const std::string& text) {
    std::string out = text;
    int n = static_cast<int>(out.size());
    for (int i = 0; i < n; i++) {
        out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
}

// Digits only, no sign. Rejects overflow past INT_MAX.
inline bool parseInt(const std::string& text, int& out) {
    if (text.empty()) return false;
    long value = 0;
    int n = static_cast<int>(text.size());
    for (int i = 0; i < n; i++) {
        unsigned char ch = static_cast<unsigned char>(text[i]);
        if (!std::isdigit(ch)) return false;
        value = value * 10 + (ch - '0');
        if (value > 2147483647L) return false;
    }
    out = static_cast<int>(value);
    return true;
}

inline std::string padRight(const std::string& text, int width) {
    if (static_cast<int>(text.size()) >= width) return text + "  ";
    return text + std::string(width - static_cast<int>(text.size()), ' ');
}

inline std::string padLeft(const std::string& text, int width) {
    if (static_cast<int>(text.size()) >= width) return text;
    return std::string(width - static_cast<int>(text.size()), ' ') + text;
}

#endif
