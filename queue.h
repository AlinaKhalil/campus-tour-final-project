#pragma once

template <typename T>
class Queue
{
private:
    struct Node
    {
        T data;
        Node* next;
    };

    Node* frontPtr;
    Node* rearPtr;
    int count;

public:
    Queue()
    {
        frontPtr = nullptr;
        rearPtr = nullptr;
        count = 0;
    }

    ~Queue()
    {
        clear();
    }

    void enqueue(const T& item)
    {
        Node* t = new Node;
        t->data = item;
        t->next = nullptr;

        if (rearPtr == nullptr)
        {
            frontPtr = t;
            rearPtr = t;
        }
        else
        {
            rearPtr->next = t;
            rearPtr = t;
        }

        count++;
    }

    bool dequeue(T& out)
    {
        if (frontPtr == nullptr)
            return false;

        Node* t = frontPtr;
        out = t->data;
        frontPtr = frontPtr->next;

        if (frontPtr == nullptr)
            rearPtr = nullptr;

        delete t;
        count--;
        return true;
    }

    bool peek(T& out) const
    {
        if (frontPtr == nullptr)
            return false;

        out = frontPtr->data;
        return true;
    }

    bool isEmpty() const
    {
        return count == 0;
    }

    int size() const
    {
        return count;
    }

    bool getAt(int index, T& out) const
    {
        if (index < 0 || index >= count)
            return false;

        Node* p = frontPtr;
        for (int i = 0; i < index; i++)
            p = p->next;

        out = p->data;
        return true;
    }

    int indexOf(const T& item) const
    {
        Node* p = frontPtr;
        int index = 0;

        while (p != nullptr)
        {
            if (p->data == item)
                return index;
            p = p->next;
            index++;
        }

        return -1;
    }

    bool removeValue(const T& item)
    {
        Node* p = frontPtr;
        Node* q = nullptr;

        while (p != nullptr && !(p->data == item))
        {
            q = p;
            p = p->next;
        }

        if (p == nullptr)
            return false;

        if (q == nullptr)
            frontPtr = p->next;
        else
            q->next = p->next;

        if (p == rearPtr)
            rearPtr = q;

        delete p;
        count--;
        return true;
    }

    void clear()
    {
        while (frontPtr != nullptr)
        {
            Node* t = frontPtr;
            frontPtr = frontPtr->next;
            delete t;
        }

        rearPtr = nullptr;
        count = 0;
    }
};
