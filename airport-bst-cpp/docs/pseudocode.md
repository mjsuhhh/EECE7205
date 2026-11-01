# Pseudocode — Airport Code Lookup Service

MyungJin Suh · EECE 2560

The tree is a binary search tree keyed by IATA code. Every key in the left subtree of a node is strictly smaller than the node, and every key in the right subtree is strictly larger. Insert and search are written with `while` loops. A sorted insertion of the 6,072 codes is a single right spine of length n − 1, and a recursive insert or search on that spine can overflow the call stack.

Height is the number of edges on the longest root-to-leaf path. The empty tree has height −1. The depth of the root is 0.

---

## Algorithm 1 — Load the file and build the tree

Input: path of `airports.dat`  
Output: array `airports[0..n−1]` of records whose IATA code is present, and a BST built by inserting that array in file order

```
 1: n ← 0; skipped ← 0; duplicates ← 0
 2: for each line of the file do
 3:     fields ← SPLIT-CSV(line)                 ▷ quotes may hide commas
 4:     if fields[IATA] = \N then
 5:         skipped ← skipped + 1
 6:         continue
 7:     end if
 8:     airports[n] ← record from fields         ▷ name, city, country, IATA,
 9:     n ← n + 1                                 ▷ ICAO, latitude, longitude
10: end for
11: tree ← empty BST
12: for i ← 0 to n − 1 do
13:     if INSERT(tree, airports[i]) = DUPLICATE then
14:         duplicates ← duplicates + 1          ▷ rule I4, key was not inserted
15:     end if
16: end for
17: report n, skipped, duplicates, HEIGHT(tree), AVERAGE-DEPTH(tree)
```

`SPLIT-CSV` walks the line one character at a time. A comma outside quotes ends a field. A `"` starts or ends a quoted field. A doubled quote `""` inside a quoted field is one literal quote. This is what keeps `Harstad/Narvik Airport, Evenes` and `Magdeburg "City" Airport` in one field.

---

## Algorithm 2 — Insert (iterative, rule I4)

Input: BST `tree`, airport record `a`  
Output: `INSERTED`, or `DUPLICATE` if `a.iata` is already a key

```
 1: if tree.root = NULL then
 2:     tree.root ← new node(a)
 3:     return INSERTED
 4: end if
 5: current ← tree.root
 6: while true do
 7:     if a.iata = current.iata then
 8:         return DUPLICATE                     ▷ rule I4: do not insert a second copy
 9:     else if a.iata < current.iata then
10:         if current.left = NULL then
11:             current.left ← new node(a)
12:             return INSERTED
13:         end if
14:         current ← current.left
15:     else
16:         if current.right = NULL then
17:             current.right ← new node(a)
18:             return INSERTED
19:         end if
20:         current ← current.right
21:     end if
22: end while
```

A new node is always attached as a leaf. The search that finds the attachment point takes O(h) comparisons.

---

## Algorithm 3 — Search (iterative)

Input: BST `tree`, code `key`  
Output: the airport if it is present, the path of every code compared, and the comparison count

```
 1: path ← empty; comparisons ← 0
 2: current ← tree.root
 3: while current ≠ NULL do
 4:     comparisons ← comparisons + 1
 5:     append current.iata to path
 6:     if key = current.iata then
 7:         return FOUND, current.airport, path, comparisons
 8:     else if key < current.iata then
 9:         current ← current.left
10:     else
11:         current ← current.right
12:     end if
13: end while
14: append "(NULL)" to path
15: return NOT-FOUND, path, comparisons
```

The minimum is the node reached by following `left` until `left` is NULL. The maximum is the same walk along `right`. Both are O(h).

---

## Algorithm 4 — Delete

Input: BST `tree`, code `key`  
Output: the tree with that airport removed, and which deletion case applied

The search remembers the parent so the child can be spliced in.

```
 1: parent ← NULL; current ← tree.root
 2: while current ≠ NULL and current.iata ≠ key do
 3:     parent ← current
 4:     if key < current.iata then current ← current.left
 5:     else current ← current.right
 6: end while
 7: if current = NULL then return NOT-FOUND
```

**D1 — leaf.** `current` has no children. The parent's link to `current` becomes NULL. If `current` is the root, the tree becomes empty.

**D2 — one child.** `current` has only a left child, or only a right child. That child takes `current`'s place: the parent link that pointed at `current` now points at the child. If `current` is the root, the child becomes the root.

**D3 — two children.** Replace the record stored in `current` with the inorder successor, then delete the successor node. The successor is the leftmost node of the right subtree, so it has no left child and removing it is a D1 or a D2.

```
 8: if current has fewer than two children then
 9:     child ← the only child, or NULL if current is a leaf
10:     TRANSPLANT(parent, current, child)       ▷ D1 or D2
11:     delete current
12: else                                          ▷ D3
13:     succParent ← current
14:     succ ← current.right
15:     while succ.left ≠ NULL do                ▷ leftmost of the right subtree
16:         succParent ← succ
17:         succ ← succ.left
18:     end while
19:     current.airport ← succ.airport           ▷ successor key takes this slot
20:     if succParent = current then
21:         succParent.right ← succ.right
22:     else
23:         succParent.left ← succ.right
24:     end if
25:     delete succ
26: end if
```

`TRANSPLANT` points `parent.left` or `parent.right` at `child`, or sets `tree.root ← child` when `parent` is NULL. Every case follows one root-to-node path and is O(h).

---

## Algorithm 5 — Validate by the (lo, hi) method

Input: BST `tree`  
Output: true if and only if every node key lies strictly inside the open range inherited from its ancestors

```
 1: if tree.root = NULL then return true
 2: push (tree.root, no lower bound, no upper bound) on a stack
 3: while the stack is not empty do
 4:     (node, lo, hi) ← pop
 5:     if lo is set and node.iata ≤ lo then return false
 6:     if hi is set and node.iata ≥ hi then return false
 7:     if node.right ≠ NULL then
 8:         push (node.right, lo = node.iata, hi = hi)
 9:     end if
10:     if node.left ≠ NULL then
11:         push (node.left, lo = lo, hi = node.iata)
12:     end if
13: end while
14: return true
```

The walk uses an explicit stack for the same reason insert does: the sorted tree is a chain of 6,071 edges. A node in the left subtree must be `< node.iata`, and a node in the right subtree must be `> node.iata`. Those two bounds are exactly the BST property.

---

## Algorithm 6 — Traversals

**Inorder** (left, node, right) lists the codes in sorted order. The iterative form walks left as far as it can, visits, then steps right:

```
 1: stack ← empty; current ← tree.root
 2: while current ≠ NULL or stack is not empty do
 3:     while current ≠ NULL do
 4:         push current; current ← current.left
 5:     end while
 6:     current ← pop
 7:     visit current
 8:     current ← current.right
 9: end while
```

After the visit loop, check that each code is strictly greater than the one before it. That is the "inorder is sorted" test.

**Preorder** (node, left, right) is the insertion order that rebuilds this same shape. Push the right child before the left child so the left child is processed next.

**Level order** is a queue of `(node, depth)` pairs, root first at depth 0. The top three levels are depths 0, 1, and 2.

**Save and load.** `save` writes one IATA code per line in preorder. `load` of that file clears the tree and inserts the codes in the order they appear. Inserting a preorder sequence recreates the same parent and child links, so the height and the level order match.

---

## Algorithm 7 — Range query

Input: BST `tree`, inclusive bounds `from` and `to`  
Output: every airport whose code is between `from` and `to`, in order, and the number of nodes looked at

A subtree is skipped when every key in it is outside the range. Keys in the left subtree are smaller than this node, so they are all `< from` once this key is `≤ from`. Keys in the right subtree are larger, so they are all `> to` once this key is `≥ to`.

```
 1: visited ← 0; answer ← empty
 2: RANGE-WALK(tree.root, from, to)
 3: return answer, visited

RANGE-WALK(node, from, to)
 1: if node = NULL then return
 2: visited ← visited + 1
 3: if node.iata > from then RANGE-WALK(node.left, from, to)
 4: if from ≤ node.iata ≤ to then append node to answer
 5: if node.iata < to then RANGE-WALK(node.right, from, to)
```

The program runs this walk on an explicit stack so the shape of the recursion is the same and a chain cannot overflow the call stack. `range BOS BWI` returns 113 airports and visits 127 nodes.

---

## Algorithm 8 — Balanced build (middle-element rule)

Input: the airports currently in the tree  
Output: a new BST on the same keys whose height is ⌊log₂ n⌋

```
 1: sorted ← INORDER(tree)                      ▷ already sorted by IATA code
 2: clear tree
 3: tree.root ← BUILD(sorted, 0, n − 1)

BUILD(sorted, lo, hi)
 1: if lo > hi then return NULL
 2: mid ← lo + ⌊(hi − lo) / 2⌋
 3: node ← new node(sorted[mid])               ▷ middle key becomes the root
 4: node.left ← BUILD(sorted, lo, mid − 1)
 5: node.right ← BUILD(sorted, mid + 1, hi)
 6: return node
```

The root is the median, and each subtree is built the same way, so every path has length ⌊log₂ n⌋. For n = 6,072 that height is 12. The recursion is only log₂ n calls deep, which is safe. Building the same keys by inserting them in sorted order instead is Algorithm 2 repeated on an ascending sequence, and that produces a chain of height n − 1 = 6,071.

---

## Algorithm 9 — Height and average depth

Input: BST `tree`  
Output: height, and the average depth of a node

```
 1: if tree.root = NULL then return height −1, average 0
 2: push (tree.root, depth 0) on a stack
 3: n ← 0; depthSum ← 0; height ← 0
 4: while the stack is not empty do
 5:     (node, depth) ← pop
 6:     n ← n + 1; depthSum ← depthSum + depth
 7:     if depth > height then height ← depth
 8:     push each existing child with depth + 1
 9: end while
10: return height, depthSum / n
```

Search, insert, and delete each walk one root-to-node path, so each of them is O(h). The shape experiment builds the same 6,072 keys four ways and times 10,000 searches to show that the constant hidden by O(h) really does grow with the height.
