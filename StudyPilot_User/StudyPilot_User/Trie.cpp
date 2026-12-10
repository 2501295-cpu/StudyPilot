#include "Trie.h"
#include <cctype>

// trie structure
// ---------------------------------------------------------------
// Maps a character to a slot in the children array.
// Case-insensitive: 'Q' and 'q' both map to index 16.
// Returns -1 for anything we don't index (punctuation, tabs, etc.)
// ---------------------------------------------------------------
int Trie::charIndex(char c) {
    c = (char)tolower((unsigned char)c);
    if (c >= 'a' && c <= 'z') return c - 'a';          // 0..25
    if (c >= '0' && c <= '9') return 26 + (c - '0');   // 26..35
    if (c == ' ')             return 36;
    return -1;
}

Trie::Trie() {
    root = new TrieNode();      // empty root, no character of its own
}

Trie::~Trie() {
    destroy(root);
    root = nullptr;
}

// ---------------------------------------------------------------
// Post-order deletion: children FIRST, then the parent.
// Deleting the parent first would leak the whole subtree.
// ---------------------------------------------------------------
void Trie::destroy(TrieNode* node) {
    if (node == nullptr) return;
    for (int i = 0; i < ALPHABET; i++)
        destroy(node->children[i]);
    delete node;
}

// clear function
void Trie::clear() {
    destroy(root);
    root = new TrieNode();
}

// insert function
// ---------------------------------------------------------------
// INSERT - O(L), L = length of the word.
// Walk down one level per character, creating nodes as needed.
// ---------------------------------------------------------------
void Trie::insert(const string& word, int taskId) {
    TrieNode* curr = root;
    bool usedAny = false;

    for (size_t i = 0; i < word.size(); i++) {
        int idx = charIndex(word[i]);
        if (idx == -1) continue;                 // skip unsupported characters
        usedAny = true;

        if (curr->children[idx] == nullptr)
            curr->children[idx] = new TrieNode();

        curr = curr->children[idx];
    }

    // Guard: a title made only of punctuation ("!!!") must not be
    // attached to the root, or it would match EVERY search.
    if (!usedAny) return;

    curr->isEnd = true;

    // Same task inserted twice (e.g. rebuild) must not appear twice.
    for (size_t i = 0; i < curr->taskIds.size(); i++)
        if (curr->taskIds[i] == taskId) return;

    // A vector, because two different tasks can share a title
    // ("Quiz 1" for CS101 and "Quiz 1" for CS102).
    curr->taskIds.push_back(taskId);
}

// ---------------------------------------------------------------
// PREFIX SEARCH - O(L + k), k = number of matches.
// This is the operation a linked list cannot do efficiently.
// ---------------------------------------------------------------
vector<int> Trie::searchPrefix(const string& prefix) {
    vector<int> results;
    TrieNode* curr = root;

    for (size_t i = 0; i < prefix.size(); i++) {
        int idx = charIndex(prefix[i]);
        if (idx == -1) continue;

        if (curr->children[idx] == nullptr)
            return results;                      // dead end -> no matches

        curr = curr->children[idx];
    }

    // Empty prefix -> curr is still root -> returns everything.
    collectAll(curr, results);
    return results;
}

// exact search
// ---------------------------------------------------------------
// EXACT SEARCH - O(L). "quiz" is a valid prefix but not a stored
// word, so this returns false while searchPrefix("quiz") returns hits.
// ---------------------------------------------------------------
bool Trie::searchExact(const string& word) {
    TrieNode* curr = root;
    bool usedAny = false;

    for (size_t i = 0; i < word.size(); i++) {
        int idx = charIndex(word[i]);
        if (idx == -1) continue;
        usedAny = true;

        if (curr->children[idx] == nullptr) return false;
        curr = curr->children[idx];
    }
    return usedAny && curr->isEnd;
}

// helper function for dfs traversal
// ---------------------------------------------------------------
// DFS over the subtree, gathering every task ID below this node.
// Children are visited in a fixed order (a-z, then 0-9, then space),
// so results come back grouped by title in a deterministic,
// alphabetical-for-normal-titles order - for free.
// ---------------------------------------------------------------
void Trie::collectAll(TrieNode* node, vector<int>& out) {
    if (node == nullptr) return;

    for (size_t i = 0; i < node->taskIds.size(); i++)
        out.push_back(node->taskIds[i]);

    for (int i = 0; i < ALPHABET; i++)
        if (node->children[i] != nullptr)
            collectAll(node->children[i], out);
}

// remove function
// ---------------------------------------------------------------
// remove a task title and prune unused nodes
// ---------------------------------------------------------------
bool Trie::removeHelper(TrieNode* node, const vector<int>& path, size_t depth, int taskId) {
    if (node == nullptr) return false;
    if (depth == path.size()) {
        for (size_t i = 0; i < node->taskIds.size(); ++i) {
            if (node->taskIds[i] == taskId) {
                node->taskIds.erase(node->taskIds.begin() + i);
                break;
            }
        }
        node->isEnd = !node->taskIds.empty();
    } else {
        TrieNode* child = node->children[path[depth]];
        if (child == nullptr) return false;
        if (removeHelper(child, path, depth + 1, taskId)) {
            delete child;
            node->children[path[depth]] = nullptr;
        }
    }
    if (node == root) return false;
    if (node->isEnd || !node->taskIds.empty()) return false;
    for (int i = 0; i < ALPHABET; ++i)
        if (node->children[i] != nullptr) return false;
    return true;
}

void Trie::remove(const string& word, int taskId) {
    vector<int> path;
    for (char c : word) {
        int idx = charIndex(c);
        if (idx != -1) path.push_back(idx);
    }
    if (!path.empty()) removeHelper(root, path, 0, taskId);
}
