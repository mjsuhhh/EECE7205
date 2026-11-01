#include "AirportBST.h"

AirportBST::AirportBST() : root(nullptr), count(0) {}

AirportBST::~AirportBST() {
    clear();
}

void AirportBST::clear() {
    // Explicit stack: the sorted tree is a chain of 6,071 edges.
    std::vector<Node*> stack;
    if (root != nullptr) stack.push_back(root);
    while (!stack.empty()) {
        Node* node = stack.back();
        stack.pop_back();
        if (node->left != nullptr) stack.push_back(node->left);
        if (node->right != nullptr) stack.push_back(node->right);
        delete node;
    }
    root = nullptr;
    count = 0;
}

int AirportBST::size() const {
    return count;
}

bool AirportBST::insert(const Airport& airport) {
    if (root == nullptr) {
        root = new Node(airport);
        count++;
        return true;
    }

    Node* cur = root;
    while (true) {
        if (airport.iata == cur->airport.iata) return false;   // rule I4
        if (airport.iata < cur->airport.iata) {
            if (cur->left == nullptr) {
                cur->left = new Node(airport);
                count++;
                return true;
            }
            cur = cur->left;
        } else {
            if (cur->right == nullptr) {
                cur->right = new Node(airport);
                count++;
                return true;
            }
            cur = cur->right;
        }
    }
}

AirportBST::SearchResult AirportBST::find(const std::string& code) const {
    SearchResult result;
    result.found = false;
    result.comparisons = 0;

    Node* cur = root;
    while (cur != nullptr) {
        result.comparisons++;
        result.path.push_back(cur->airport.iata);
        if (code == cur->airport.iata) {
            result.found = true;
            result.airport = cur->airport;
            return result;
        }
        if (code < cur->airport.iata) cur = cur->left;
        else cur = cur->right;
    }
    result.path.push_back("(NULL)");
    return result;
}

AirportBST::RemoveResult AirportBST::remove(const std::string& code) {
    RemoveResult result;
    result.removed = false;

    Node* parent = nullptr;
    Node* cur = root;
    while (cur != nullptr && cur->airport.iata != code) {
        parent = cur;
        if (code < cur->airport.iata) cur = cur->left;
        else cur = cur->right;
    }
    if (cur == nullptr) return result;

    bool isLeaf = (cur->left == nullptr && cur->right == nullptr);
    bool onlyLeft = (cur->left != nullptr && cur->right == nullptr);
    bool onlyRight = (cur->left == nullptr && cur->right != nullptr);

    if (isLeaf || onlyLeft || onlyRight) {
        Node* child = nullptr;
        if (isLeaf) {
            result.caseText = "case D1: leaf";
        } else if (onlyLeft) {
            child = cur->left;
            result.caseText = "case D2: only a left child, " + child->airport.iata;
        } else {
            child = cur->right;
            result.caseText = "case D2: only a right child, " + child->airport.iata;
        }

        if (parent == nullptr) root = child;
        else if (parent->left == cur) parent->left = child;
        else parent->right = child;

        delete cur;
        count--;
        result.removed = true;
        return result;
    }

    // D3: two children. Copy the inorder successor up, then unlink the
    // successor. The successor has no left child, so it is a leaf or a
    // one-right-child node.
    Node* succParent = cur;
    Node* succ = cur->right;
    while (succ->left != nullptr) {
        succParent = succ;
        succ = succ->left;
    }
    result.caseText = "case D3: two children, successor " + succ->airport.iata;

    cur->airport = succ->airport;
    Node* succChild = succ->right;
    if (succParent == cur) succParent->right = succChild;
    else succParent->left = succChild;

    delete succ;
    count--;
    result.removed = true;
    return result;
}

AirportBST::Shape AirportBST::shape() const {
    Shape stats;
    stats.size = 0;
    stats.height = -1;
    stats.averageDepth = 0.0;
    if (root == nullptr) return stats;

    struct Item {
        Node* node;
        int depth;
    };
    std::vector<Item> stack;
    stack.push_back(Item{root, 0});

    long long depthSum = 0;
    int n = 0;
    int height = 0;
    while (!stack.empty()) {
        Item item = stack.back();
        stack.pop_back();
        n++;
        depthSum += item.depth;
        if (item.depth > height) height = item.depth;
        if (item.node->left != nullptr)
            stack.push_back(Item{item.node->left, item.depth + 1});
        if (item.node->right != nullptr)
            stack.push_back(Item{item.node->right, item.depth + 1});
    }

    stats.size = n;
    stats.height = height;
    stats.averageDepth = static_cast<double>(depthSum) / static_cast<double>(n);
    return stats;
}

bool AirportBST::validate() const {
    // Range (lo, hi) method: every key must lie strictly inside (lo, hi).
    // An empty bound means that side is unlimited.
    struct Frame {
        Node* node;
        bool hasLo;
        bool hasHi;
        std::string lo;
        std::string hi;
    };

    if (root == nullptr) return true;

    std::vector<Frame> stack;
    stack.push_back(Frame{root, false, false, "", ""});
    while (!stack.empty()) {
        Frame frame = stack.back();
        stack.pop_back();
        const std::string& key = frame.node->airport.iata;
        if (frame.hasLo && key <= frame.lo) return false;
        if (frame.hasHi && key >= frame.hi) return false;

        if (frame.node->right != nullptr) {
            stack.push_back(Frame{frame.node->right, true, frame.hasHi,
                                   key, frame.hi});
        }
        if (frame.node->left != nullptr) {
            stack.push_back(Frame{frame.node->left, frame.hasLo, true,
                                   frame.lo, key});
        }
    }
    return true;
}

void AirportBST::inorder(std::vector<Airport>& out) const {
    std::vector<Node*> stack;
    Node* cur = root;
    while (cur != nullptr || !stack.empty()) {
        while (cur != nullptr) {
            stack.push_back(cur);
            cur = cur->left;
        }
        cur = stack.back();
        stack.pop_back();
        out.push_back(cur->airport);
        cur = cur->right;
    }
}

void AirportBST::preorderCodes(std::vector<std::string>& out) const {
    if (root == nullptr) return;
    std::vector<Node*> stack;
    stack.push_back(root);
    while (!stack.empty()) {
        Node* node = stack.back();
        stack.pop_back();
        out.push_back(node->airport.iata);
        // Push right first so the left child is processed next.
        if (node->right != nullptr) stack.push_back(node->right);
        if (node->left != nullptr) stack.push_back(node->left);
    }
}

std::vector<std::vector<std::string>> AirportBST::levelOrder(int maxDepth) const {
    std::vector<std::vector<std::string>> levels;
    if (root == nullptr) return levels;

    struct Item {
        Node* node;
        int depth;
    };
    std::vector<Item> queue;
    int head = 0;
    queue.push_back(Item{root, 0});

    while (head < static_cast<int>(queue.size())) {
        Item item = queue[head];
        head++;
        if (static_cast<int>(levels.size()) <= item.depth)
            levels.resize(item.depth + 1);
        levels[item.depth].push_back(item.node->airport.iata);

        bool goDeeper = (maxDepth < 0 || item.depth < maxDepth);
        if (goDeeper && item.node->left != nullptr)
            queue.push_back(Item{item.node->left, item.depth + 1});
        if (goDeeper && item.node->right != nullptr)
            queue.push_back(Item{item.node->right, item.depth + 1});
    }
    return levels;
}

AirportBST::RangeResult AirportBST::range(const std::string& from,
                                           const std::string& to) const {
    RangeResult result;
    result.visited = 0;
    if (root == nullptr || from > to) return result;

    // Simulates the recursive range walk with an explicit stack so a chain
    // cannot overflow the call stack. A node is counted once, when the walk
    // first looks at it. The left subtree is skipped when this key is already
    // <= from (everything to the left is smaller). The right subtree is
    // skipped when this key is already >= to.
    struct Frame {
        Node* node;
        int stage;
    };
    std::vector<Frame> stack;
    stack.push_back(Frame{root, 0});

    while (!stack.empty()) {
        Frame frame = stack.back();
        stack.pop_back();
        Node* node = frame.node;
        if (frame.stage == 0) {
            result.visited++;
            stack.push_back(Frame{node, 1});
            if (node->airport.iata > from && node->left != nullptr)
                stack.push_back(Frame{node->left, 0});
        } else {
            const std::string& key = node->airport.iata;
            if (key >= from && key <= to) result.airports.push_back(node->airport);
            if (key < to && node->right != nullptr)
                stack.push_back(Frame{node->right, 0});
        }
    }
    return result;
}

AirportBST::Node* AirportBST::buildBalanced(const std::vector<Airport>& sorted,
                                             int lo, int hi) {
    if (lo > hi) return nullptr;
    int mid = lo + (hi - lo) / 2;
    Node* node = new Node(sorted[mid]);
    node->left = buildBalanced(sorted, lo, mid - 1);
    node->right = buildBalanced(sorted, mid + 1, hi);
    return node;
}

void AirportBST::rebalance() {
    std::vector<Airport> sorted;
    inorder(sorted);
    int n = static_cast<int>(sorted.size());
    clear();
    root = buildBalanced(sorted, 0, n - 1);
    count = n;
}

std::string AirportBST::minimum() const {
    if (root == nullptr) return "";
    Node* cur = root;
    while (cur->left != nullptr) cur = cur->left;
    return cur->airport.iata;
}

std::string AirportBST::maximum() const {
    if (root == nullptr) return "";
    Node* cur = root;
    while (cur->right != nullptr) cur = cur->right;
    return cur->airport.iata;
}
