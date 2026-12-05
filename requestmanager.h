#pragma once
#include <string>
#include "request.h"
#include "queue.h"
#include "hashtable.h"
#include "campusgraph.h"
using namespace std;

const int MAX_REQ = 1000;

class RequestManager
{
private:
    Queue<Request*> urgentQueue;
    Queue<Request*> normalQueue;
    HashTable<Request> byId;
    Request* all[MAX_REQ];
    int allCount;
    int nextId;

public:
    RequestManager()
    {
        allCount = 0;
        nextId = 1001;
    }

    int loadRequests(const string& file);

    bool saveRequests(const string& file) const;

    int submitRequest(const string& roll, const string& category,
                      int locationId, const string& desc,
                      bool urgent, long long now);

    int queuePosition(int id) const;

    Request* peekNext() const;

    Request* processNext(const string& newStatus, const string& remark, long long now);

    Request* trackRequest(int id) const;

    int myRequests(const string& roll, Request* out[], int max) const;

    int pendingCount() const { return urgentQueue.size() + normalQueue.size(); }

    void displayQueue(const CampusGraph& g) const;
};
