#ifndef HASHTABLE_H
#define HASHTABLE_H
#include <string>
#include "Student.h"
using namespace std;

// hash table
class StudentHashTable {
	struct Node {
		string key;
		Student* value;
		Node* next;
		Node(const string& k, Student* v, Node* n) : key(k), value(v), next(n) {}
	};
	Node** buckets;
	int capacity;
	int count;
	static size_t hashKey(const string& key);
	void rehash(int newCapacity);
public:
	StudentHashTable(int cap = 16);
	~StudentHashTable();
	StudentHashTable(const StudentHashTable&) = delete;
	StudentHashTable& operator=(const StudentHashTable&) = delete;
	bool insert(const string& key, Student* value);
	Student* find(const string& key) const;
	bool remove(const string& key);
	void clear();
	int size() const;
};
#endif
