// EECE 2560 Mini Project — binary search tree keyed by IATA code.
// Insert and search are iterative: a sorted insert of 6,072 keys is a chain
// of length n - 1 and would overflow the call stack if it were recursive.
// MyungJin Suh

#ifndef AIRPORTBST_H
#define AIRPORTBST_H

#include "Airport.h"

#include <string>
#include <vector>

class AirportBST {
public:
    struct SearchResult {
        bool found;
        Airport airport;
        std::vector<std::string> path;   // codes compared; "(NULL)" if missing
        int comparisons;
    };

    struct RemoveResult {
        bool removed;
        std::string caseText;            // "case D1: leaf", "case D2: ...", "case D3: ..."
    };

    struct RangeResult {
        std::vector<Airport> airports;   // codes from `from` to `to`, inclusive, in order
        int visited;                     // nodes the range walk looked at
    };

    struct Shape {
        int size;
        int height;                      // edges on the longest path; -1 if empty
        double averageDepth;             // depth of the root is 0
    };

    AirportBST();
    ~AirportBST();

    AirportBST(const AirportBST&) = delete;
    AirportBST& operator=(const AirportBST&) = delete;

    void clear();
    int size() const;

    // Rule I4: a key that is already present is not inserted again.
    bool insert(const Airport& airport);

    SearchResult find(const std::string& code) const;
    RemoveResult remove(const std::string& code);

    Shape shape() const;
    bool validate() const;

    void inorder(std::vector<Airport>& out) const;
    void preorderCodes(std::vector<std::string>& out) const;

    // Depths 0..maxDepth inclusive. maxDepth < 0 means every level.
    std::vector<std::vector<std::string>> levelOrder(int maxDepth) const;

    RangeResult range(const std::string& from, const std::string& to) const;

    // Middle-element rebuild of the keys currently in the tree.
    void rebalance();

    std::string minimum() const;
    std::string maximum() const;

private:
    struct Node {
        Airport airport;
        Node* left;
        Node* right;

        explicit Node(const Airport& a)
            : airport(a), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int count;

    Node* buildBalanced(const std::vector<Airport>& sorted, int lo, int hi);
};

#endif
