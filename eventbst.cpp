#include "eventbst.h"

// Recursive insert: go left if e comesBefore node, else right.
EventBST::BSTNode* EventBST::rInsert(BSTNode* p, Event* e)
{
	// Empty position found
	if (p == nullptr)
	{
		BSTNode* t = new BSTNode;
		t->data = e;
		t->left = nullptr;
		t->right = nullptr;
		return t;
	}

	if (e->comesBefore(p->data))
	{
		p->left = rInsert(p->left, e);
	}
	else
	{
		p->right = rInsert(p->right, e);
	}

	return p;
}

// Middle of arr[lo..hi] becomes the node, left half -> left subtree,
// right half -> right subtree. Gives a balanced tree
EventBST::BSTNode* EventBST::buildRec(Event* arr[], int lo, int hi)
{
	if (lo > hi)
	{
		return nullptr;
	}

	int mid = (lo + hi) / 2;

	BSTNode* p = new BSTNode;

	p->data = arr[mid];

	p->left = buildRec(arr, lo, mid - 1);

	p->right = buildRec(arr, mid + 1, hi);

	return p;
}

// Inorder but skips left subtree if node < from and right if node > to.
// Adds events with from <= dateTime <= to to out[]
void EventBST::rangeRec(BSTNode* p, long long from, long long to,
	Event* out[], int& n, int max) const
{
	if (p == nullptr || n >= max)
	{
		return;
	}

	if (p->data->getDateTime() < from)
	{
		rangeRec(p->right, from, to, out, n, max);
	}
	else if (p->data->getDateTime() > to)
	{
		rangeRec(p->left, from, to, out, n, max);
	}
	else
	{
		rangeRec(p->left, from, to, out, n, max);

		if (n < max)
		{
			out[n++] = p->data;
		}

		rangeRec(p->right, from, to, out, n, max);
	}
}

// Recursive delete. 0/1 child: replace node with its child.
// 2 children: copy InSucc's data here, then delete InSucc
EventBST::BSTNode* EventBST::Delete(BSTNode* p, Event* e)
{
	BSTNode* q;

	if (p == nullptr)
	{
		return nullptr;
	}

	// First locate the event
	if (e->comesBefore(p->data))
	{
		p->left = Delete(p->left, e);
	}
	else if (p->data->comesBefore(e))
	{
		p->right = Delete(p->right, e);
	}
	else
	{
		// Event found

		// Leaf node
		if (p->left == nullptr && p->right == nullptr)
		{
			delete p;
			return nullptr;
		}

		// One child
		if (p->left == nullptr)
		{
			q = p->right;
			delete p;
			return q;
		}
		else if (p->right == nullptr)
		{
			q = p->left;
			delete p;
			return q;
		}
		// Two children: use inorder successor
		else
		{
			q = InSucc(p->right);

			p->data = q->data;

			p->right = Delete(p->right, q->data);
		}
	}

	return p;
}

// Leftmost node of the right subtree (inorder successor)
EventBST::BSTNode* EventBST::InSucc(BSTNode* p) const
{
	while (p != nullptr && p->left != nullptr)
	{
		p = p->left;
	}

	return p;
}

// Left, visit (out[n++] = data), right -> events sorted by date
void EventBST::Inorder(BSTNode* p, Event* out[], int& n, int max) const
{
	if (p == nullptr || n >= max)
	{
		return;
	}

	Inorder(p->left, out, n, max);

	if (n < max)
	{
		out[n++] = p->data;
	}

	Inorder(p->right, out, n, max);
}

// 0 for nullptr, else 1 + max(Height(left), Height(right))
int EventBST::Height(BSTNode* p) const
{
	int x;
	int y;

	if (p == nullptr)
	{
		return 0;
	}

	x = Height(p->left);
	y = Height(p->right);

	return (x > y) ? x + 1 : y + 1;
}

// Post-order delete of all nodes (not the events)
void EventBST::destroy(BSTNode* p)
{
	if (p == nullptr)
	{
		return;
	}

	destroy(p->left);
	destroy(p->right);

	delete p;
}

EventBST::EventBST()
{
	root = nullptr;
	count = 0;
}

EventBST::~EventBST()
{
	destroy(root);
}

// Wrapper so root is updated correctly
void EventBST::insert(Event* e)
{
	root = rInsert(root, e);
	count++;
}

// Builds a balanced tree from events already sorted by date
// (used on load instead of inserting one by one)
void EventBST::buildBalanced(Event* sorted[], int n)
{
	destroy(root);
	root = buildRec(sorted, 0, n - 1);
	count = n;
}

// Wrapper so root is updated correctly
void EventBST::remove(Event* e)
{
	root = Delete(root, e);
	count--;
}

// Events between from and to, in date order. Returns how many
int EventBST::rangeQuery(long long from, long long to, Event* out[], int max) const
{
	int n = 0;
	rangeRec(root, from, to, out, n, max);
	return n;
}

// Next k events after now: rangeQuery(now + 1, max, out, k)
int EventBST::upcoming(long long now, Event* out[], int k) const
{
	return rangeQuery(now + 1, 999999999999LL, out, k);
}

// All events on one day: rangeQuery(date*10000, date*10000 + 2359)
int EventBST::onDate(int yyyymmdd, Event* out[], int max) const
{
	long long start = (long long)yyyymmdd * 10000;

	return rangeQuery(start, start + 2359, out, max);
}

// Whole tree in date order (for saving / admin list). Returns count
int EventBST::inorderToArray(Event* out[], int max) const
{
	int n = 0;
	Inorder(root, out, n, max);
	return n;
}

int EventBST::height() const
{
	return Height(root);
}

int EventBST::size() const
{
	return count;
}
