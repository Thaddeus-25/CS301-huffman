// huffman.cpp  (Member A)
#include "huffman.h"

#include <queue>
#include <vector>

namespace {

// One node of the Huffman tree. Instead of pointers, children are stored
// as indices into a vector (the "pool"). This is fast and means we never
// have to new/delete anything.
struct Node {
    unsigned long long freq;
    int left;    // index of left child, or -1 if this is a leaf
    int right;   // index of right child, or -1 if this is a leaf
    int symbol;  // symbol number if leaf, -1 otherwise
};

// priority_queue is a MAX-heap by default. We want the SMALLEST frequency
// on top, so "a comes after b" when a's frequency is bigger.
struct ByFreq {
    const std::vector<Node>* pool;
    bool operator()(int a, int b) const {
        return (*pool)[a].freq > (*pool)[b].freq;
    }
};

// Walk the tree. Going left adds '0' to the path, going right adds '1'.
// When we reach a leaf, the path we walked IS that character's code.
void assignCodes(const std::vector<Node>& pool, int idx, std::string& path,
                 std::vector<std::string>& codes) {
    const Node& n = pool[idx];
    if (n.left == -1) {  // leaf
        codes[n.symbol] = path;
        return;
    }
    path.push_back('0');
    assignCodes(pool, n.left, path, codes);
    path.back() = '1';
    assignCodes(pool, n.right, path, codes);
    path.pop_back();
}

}  // namespace

std::vector<std::string> buildCodes(const std::string& text) {
    // Step 1: count how often each byte appears.
    std::vector<unsigned long long> counts(256, 0);
    for (unsigned char c : text) counts[c]++;
    return buildCodesFromCounts(counts);
}

std::vector<std::string> buildCodesFromCounts(const std::vector<unsigned long long>& counts) {
    std::vector<std::string> codes(counts.size());

    // Step 2: make one leaf node per symbol that appears, and put it in the heap.
    // A tree with n leaves has n - 1 internal nodes, so 2n nodes is always enough.
    std::vector<Node> pool;
    pool.reserve(2 * counts.size());
    std::priority_queue<int, std::vector<int>, ByFreq> pq{ByFreq{&pool}};

    for (size_t c = 0; c < counts.size(); c++) {
        if (counts[c] > 0) {
            pool.push_back({counts[c], -1, -1, static_cast<int>(c)});
            pq.push(static_cast<int>(pool.size()) - 1);
        }
    }

    // Edge case: empty file -> nothing to encode.
    if (pq.empty()) return codes;

    // Edge case: only one unique character -> give it the code "0".
    if (pq.size() == 1) {
        codes[pool[pq.top()].symbol] = "0";
        return codes;
    }

    // Step 3: repeatedly merge the two rarest nodes into one parent.
    while (pq.size() > 1) {
        int a = pq.top();
        pq.pop();
        int b = pq.top();
        pq.pop();
        pool.push_back({pool[a].freq + pool[b].freq, a, b, -1});
        pq.push(static_cast<int>(pool.size()) - 1);
    }

    // Step 4: the last node left is the root. Walk the tree to get the codes.
    std::string path;
    assignCodes(pool, pq.top(), path, codes);
    return codes;
}
