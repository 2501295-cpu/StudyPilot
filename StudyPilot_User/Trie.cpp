// trie implementation indexes task titles for prefix searches.
#include "Trie.h"
#include <cctype>







// charindex function maps a character to its position in the trie node array.
int Trie::charIndex(char c) {
    c = (char)tolower((unsigned char)c);
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= '0' && c <= '9') return 26 + (c - '0');
    if (c == ' ')             return 36;
    return -1;
}

// trie function sets up or releases the nodes used for prefix searches.
Trie::Trie() {
    root = new TrieNode();
}

// trie function sets up or releases the nodes used for prefix searches.
Trie::~Trie() {
    destroy(root);
    root = nullptr;
}





// destroy function releases the memory used by the trie nodes.
void Trie::destroy(TrieNode* node) {
    if (node == nullptr) return;
    for (int i = 0; i < ALPHABET; i++)
        destroy(node->children[i]);
    delete node;
}


// clear function removes all items from the related data structure.
void Trie::clear() {
    destroy(root);
    root = new TrieNode();
}






// insert function adds the supplied item to the related data structure.
void Trie::insert(const string& word, int taskId) {
    TrieNode* curr = root;
    bool usedAny = false;

    for (size_t i = 0; i < word.size(); i++) {
        int idx = charIndex(word[i]);
        if (idx == -1) continue;
        usedAny = true;

        if (curr->children[idx] == nullptr)
            curr->children[idx] = new TrieNode();

        curr = curr->children[idx];
    }



    if (!usedAny) return;

    curr->isEnd = true;


    for (size_t i = 0; i < curr->taskIds.size(); i++)
        if (curr->taskIds[i] == taskId) return;



    curr->taskIds.push_back(taskId);
}





// searchprefix function finds task titles that begin with the supplied text.
vector<int> Trie::searchPrefix(const string& prefix) {
    vector<int> results;
    TrieNode* curr = root;

    for (size_t i = 0; i < prefix.size(); i++) {
        int idx = charIndex(prefix[i]);
        if (idx == -1) continue;

        if (curr->children[idx] == nullptr)
            return results;

        curr = curr->children[idx];
    }


    collectAll(curr, results);
    return results;
}






// searchexact function checks whether the trie contains the exact supplied title.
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








// collectall function copies every item from the structure into a result list.
void Trie::collectAll(TrieNode* node, vector<int>& out) {
    if (node == nullptr) return;

    for (size_t i = 0; i < node->taskIds.size(); i++)
        out.push_back(node->taskIds[i]);

    for (int i = 0; i < ALPHABET; i++)
        if (node->children[i] != nullptr)
            collectAll(node->children[i], out);
}





// removehelper function removes the selected item from the related data.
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

// remove function removes the matching item from the related data structure.
void Trie::remove(const string& word, int taskId) {
    vector<int> path;
    for (char c : word) {
        int idx = charIndex(c);
        if (idx != -1) path.push_back(idx);
    }
    if (!path.empty()) removeHelper(root, path, 0, taskId);
}