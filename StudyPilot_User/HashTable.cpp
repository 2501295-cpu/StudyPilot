// hashtable implementation indexes student records for quick lookup.
#include "HashTable.h"


// hashkey function maps a student key to a hash table position.
size_t StudentHashTable::hashKey(const string& key) {
	size_t h = 5381;
	for (unsigned char c : key) h = ((h << 5) + h) + c;
	return h;
}


// studenthashtable function sets up or releases the hash table used to find students.
StudentHashTable::StudentHashTable(int cap) : capacity(cap > 0 ? cap : 16), count(0) {
	buckets = new Node*[capacity]();
}


// studenthashtable function sets up or releases the hash table used to find students.
StudentHashTable::~StudentHashTable() {
	clear();
	delete[] buckets;
}


// clear function removes all items from the related data structure.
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


// rehash function resizes the table and places its items into new buckets.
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


// insert function adds the supplied item to the related data structure.
bool StudentHashTable::insert(const string& key, Student* value) {
	if (find(key) != nullptr) return false;
	if ((count + 1) * 4 > capacity * 3) rehash(capacity * 2);
	size_t index = hashKey(key) % capacity;
	buckets[index] = new Node(key, value, buckets[index]);
	++count;
	return true;
}


// find function returns the matching student entry from the hash table.
Student* StudentHashTable::find(const string& key) const {
	size_t index = hashKey(key) % capacity;
	for (Node* curr = buckets[index]; curr; curr = curr->next)
		if (curr->key == key) return curr->value;
	return nullptr;
}


// remove function removes the matching item from the related data structure.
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


int StudentHashTable::size() const { return count; }