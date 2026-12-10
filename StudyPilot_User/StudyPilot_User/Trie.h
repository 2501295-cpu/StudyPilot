#ifndef TRIE_H
#define TRIE_H
#include <string>
#include <vector>
using namespace std;

// trie data structure
class Trie {
private:
    static const int ALPHABET = 37;      // a-z (26) + 0-9 (10) + space (1)

    // trie node
    struct TrieNode {
        TrieNode* children[ALPHABET];
        vector<int> taskIds;             // tasks whose title ends here
        bool isEnd;
        TrieNode() : isEnd(false) {
            for (int i = 0; i < ALPHABET; i++) children[i] = nullptr;
        }
    };

    TrieNode* root;

    static int charIndex(char c);        // maps a char -> 0..36, -1 if unsupported
    void collectAll(TrieNode* node, vector<int>& out);
    void destroy(TrieNode* node);        // recursive cleanup
    bool removeHelper(TrieNode* node, const vector<int>& path, size_t depth, int taskId);

public:
    Trie();
    ~Trie();
    void insert(const string& word, int taskId);  // insert word-taskId pair
    vector<int> searchPrefix(const string& prefix);  // find tasks by prefix
    bool searchExact(const string& word);  // check exact word presence
    void clear();  // clear trie
    void remove(const string& word, int taskId);  // remove word-taskId pair
};
#endif