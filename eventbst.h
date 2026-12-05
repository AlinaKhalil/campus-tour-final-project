#pragma once
#include "event.h"

class EventBST
{
private:
	struct BSTNode
	{
		Event* data;
		BSTNode* left;
		BSTNode* right;
	};
	BSTNode* root;
	int count;

	// Recursive insert: go left if e comesBefore node, else right.
	// Returns the (new) root of this subtree
	BSTNode* rInsert(BSTNode* p, Event* e);

	// Middle of arr[lo..hi] becomes the node, left half -> left subtree,
	// right half -> right subtree. Gives a balanced tree
	BSTNode* buildRec(Event* arr[], int lo, int hi);

	// Inorder but skips left subtree if node < from and right if node > to.
	// Adds events with from <= dateTime <= to to out[]
	void rangeRec(BSTNode* p, long long from, long long to,
		Event* out[], int& n, int max) const;

	// Recursive delete. 0/1 child: replace node with its child.
	// 2 children: copy InSucc's data here, then delete InSucc
	BSTNode* Delete(BSTNode* p, Event* e);

	// Leftmost node of the right subtree (inorder successor)
	BSTNode* InSucc(BSTNode* p) const;

	// Left, visit (out[n++] = data), right -> events sorted by date
	void Inorder(BSTNode* p, Event* out[], int& n, int max) const;

	// 0 for nullptr, else 1 + max(Height(left), Height(right))
	int Height(BSTNode* p) const;

	// Post-order delete of all nodes (not the events)
	void destroy(BSTNode* p);

public:
	EventBST();

	~EventBST();

	// Wrapper so root is updated correctly
	void insert(Event* e);

	// Builds a balanced tree from events already sorted by date
	// (used on load instead of inserting one by one)
	void buildBalanced(Event* sorted[], int n);

	// Wrapper so root is updated correctly
	void remove(Event* e);

	// Events between from and to, in date order. Returns how many
	int rangeQuery(long long from, long long to, Event* out[], int max) const;

	// Next k events after now: rangeQuery(now + 1, max, out, k)
	int upcoming(long long now, Event* out[], int k) const;

	// All events on one day: rangeQuery(date*10000, date*10000 + 2359)
	int onDate(int yyyymmdd, Event* out[], int max) const;

	// Whole tree in date order (for saving / admin list). Returns count
	int inorderToArray(Event* out[], int max) const;

	int height() const;

	int size() const;
};
