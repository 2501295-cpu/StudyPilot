#include "HashTable.h"

// hash function
size_t StudentHashTable::hashKey(const string& key) {
	size_t h = 5381;
	for (unsigned char c : key) h = ((h << 5) + h) + c;
	return h;
}

// constructor
StudentHashTable::StudentHashTable(int cap) : capacity(cap > 0 ? cap : 16), count(0) {
	buckets = new Node*[capacity]();
}

// destructor
StudentHashTable::~StudentHashTable() {
	clear();
	delete[] buckets;
}

// clear function
void StudentHashTable::clear() {
	for (int i = 0; i < capacity; ++i) {
		Node* curr = buckets[i];
		while (curr) {
			Node* next = curr->next;
			delete curr;
			curr = next;
		}
		buckets[i] = nullptr;
	}
	count = 0;
}

// rehash function
void StudentHashTable::rehash(int newCapacity) {
	Node** fresh = new Node*[newCapacity]();
	for (int i = 0; i < capacity; ++i) {
		Node* curr = buckets[i];
		while (curr) {
			Node* next = curr->next;
			size_t index = hashKey(curr->key) % newCapacity;
			curr->next = fresh[index];
			fresh[index] = curr;
			curr = next;
		}
	}
	delete[] buckets;
	buckets = fresh;
	capacity = newCapacity;
}

// insert function
bool StudentHashTable::insert(const string& key, Student* value) {
	if (find(key) != nullptr) return false;
	if ((count + 1) * 4 > capacity * 3) rehash(capacity * 2);
	size_t index = hashKey(key) % capacity;
	buckets[index] = new Node(key, value, buckets[index]);
	++count;
	return true;
}

// find function
Student* StudentHashTable::find(const string& key) const {
	size_t index = hashKey(key) % capacity;
	for (Node* curr = buckets[index]; curr; curr = curr->next)
		if (curr->key == key) return curr->value;
	return nullptr;
}

// remove function
bool StudentHashTable::remove(const string& key) {
	size_t index = hashKey(key) % capacity;
	Node* curr = buckets[index];
	Node* previous = nullptr;
	while (curr) {
		if (curr->key == key) {
			if (previous) previous->next = curr->next;
			else buckets[index] = curr->next;
			delete curr;
			--count;
			return true;
		}
		previous = curr;
		curr = curr->next;
	}
	return false;
}

// size function
int StudentHashTable::size() const { return count; }
