#ifndef TRIE_H
#define TRIE_H
#include <string>
#include <vector>
using namespace std;


class Trie {
private:
    static const int ALPHABET = 37;


    struct TrieNode {
        TrieNode* children[ALPHABET];
        vector<int> taskIds;
        bool isEnd;
        TrieNode() : isEnd(false) {
            for (int i = 0; i < ALPHABET; i++) children[i] = nullptr;
        }
    };

    TrieNode* root;

    static int charIndex(char c);
    void collectAll(TrieNode* node, vector<int>& out);
    void destroy(TrieNode* node);
    bool removeHelper(TrieNode* node, const vector<int>& path, size_t depth, int taskId);

public:
    Trie();
    ~Trie();
    void insert(const string& word, int taskId);
    vector<int> searchPrefix(const string& prefix);
    bool searchExact(const string& word);
    void clear();
    void remove(const string& word, int taskId);
};
#endif