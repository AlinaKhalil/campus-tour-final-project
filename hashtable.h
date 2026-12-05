#pragma once
#include <string>
#include "utils.h"
using namespace std;

const int TABLE_SIZE = 101;         // prime number of buckets

template <typename T>
class HashTable
{
private:
	struct HashNode
	{
		string key;
		T* value;
		HashNode* next;    // chaining for collisions
	};
	HashNode* buckets[TABLE_SIZE];
	int count;
	bool ownsValues;       // if true, the table deletes values itself

	// Converts a key into a bucket index 0..100 using djb2
	int hashFunction(const string& key) const
	{
		return Utils::djb2(key) % TABLE_SIZE;
	}

public:
	// Sets all buckets to nullptr
	HashTable(bool owns = true)
	{
		for (int i = 0; i < TABLE_SIZE; i++)
		{
			buckets[i] = nullptr;
		}
		count = 0;
		ownsValues = owns;
	}

	// Calls clear()
	~HashTable()
	{
		clear();
	}

	// Adds (key, value) at the head of its bucket's chain.
	// Returns false if the key already exists. O(1) average
	bool insert(const string& key, T* value)
	{
		if (contains(key))
		{
			return false;
		}

		int index = hashFunction(key);

		HashNode* t = new HashNode;
		t->key = key;
		t->value = value;
		t->next = buckets[index];
		buckets[index] = t;

		count++;
		return true;
	}

	// Walks one chain. Returns the value pointer, or nullptr
	T* search(const string& key) const
	{
		HashNode* p = buckets[hashFunction(key)];

		while (p != nullptr)
		{
			if (p->key == key)
			{
				return p->value;
			}
			p = p->next;
		}

		return nullptr;
	}

	bool contains(const string& key) const
	{
		return search(key) != nullptr;
	}

	// Unlinks the node (deletes the value if ownsValues). Returns true if found
	bool remove(const string& key)
	{
		int index = hashFunction(key);

		HashNode* p = buckets[index];
		HashNode* q = nullptr;

		while (p != nullptr)
		{
			if (p->key == key)
			{
				if (q == nullptr)
				{
					buckets[index] = p->next;
				}
				else
				{
					q->next = p->next;
				}

				if (ownsValues)
				{
					delete p->value;
				}
				delete p;

				count--;
				return true;
			}
			q = p;
			p = p->next;
		}

		return false;
	}

	// Copies every value pointer into out[]. Returns how many
	int getAllValues(T* out[], int maxSize) const
	{
		int n = 0;

		for (int i = 0; i < TABLE_SIZE; i++)
		{
			HashNode* p = buckets[i];

			while (p != nullptr && n < maxSize)
			{
				out[n] = p->value;
				n++;
				p = p->next;
			}
		}

		return n;
	}

	// Copies every key into out[]. Returns how many
	int getAllKeys(string out[], int maxSize) const
	{
		int n = 0;

		for (int i = 0; i < TABLE_SIZE; i++)
		{
			HashNode* p = buckets[i];

			while (p != nullptr && n < maxSize)
			{
				out[n] = p->key;
				n++;
				p = p->next;
			}
		}

		return n;
	}

	int size() const
	{
		return count;
	}

	// count / TABLE_SIZE (shown in reports for the viva)
	double loadFactor() const
	{
		return (double)count / TABLE_SIZE;
	}

	// Deletes every node (and its value if owned)
	void clear()
	{
		for (int i = 0; i < TABLE_SIZE; i++)
		{
			HashNode* p = buckets[i];

			while (p != nullptr)
			{
				HashNode* temp = p;
				p = p->next;

				if (ownsValues)
				{
					delete temp->value;
				}
				delete temp;
			}

			buckets[i] = nullptr;
		}

		count = 0;
	}
};
