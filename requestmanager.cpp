#include <iostream>
#include <fstream>
#include "requestmanager.h"
#include "utils.h"
using namespace std;

int RequestManager::loadRequests(const string& file)
{
    ifstream in(file.c_str());

    if (!in)
        return -1;

    string line;
    int loaded = 0;

    while (getline(in, line) && allCount < MAX_REQ)
    {
        line = Utils::trim(line);

        if (line == "" || line[0] == '#')
            continue;

        Request* r = Request::fromFileLine(line);

        if (r == nullptr)
            continue;

        if (!byId.insert(to_string(r->getId()), r))
        {
            delete r;
            continue;
        }

        all[allCount] = r;
        allCount++;
        loaded++;

        if (r->getId() >= nextId)
            nextId = r->getId() + 1;

        if (r->getStatus() == "PENDING" && r->isUrgent())
            urgentQueue.enqueue(r);
        else if (r->isOpen())
            normalQueue.enqueue(r);
    }

    return loaded;
}

bool RequestManager::saveRequests(const string& file) const
{
    ofstream out(file.c_str());

    if (!out)
        return false;

    for (int i = 0; i < allCount; i++)
        out << all[i]->toFileLine() << endl;

    return true;
}

int RequestManager::submitRequest(const string& roll, const string& category,
                                  int locationId, const string& desc,
                                  bool urgent, long long now)
{
    if (!Request::isValidCategory(category) || allCount >= MAX_REQ)
        return -1;

    Request* r = new Request(nextId, roll, category, urgent, locationId, "PENDING", now, 0, desc, "-");

    byId.insert(to_string(nextId), r);
    all[allCount] = r;
    allCount++;

    if (urgent)
        urgentQueue.enqueue(r);
    else
        normalQueue.enqueue(r);

    int id = nextId;
    nextId++;
    saveRequests("requests.txt");
    return id;
}

// Two queues: urgent requests are always served before normal ones.
// A request's place in line = its place in the urgent queue, or
// (all urgent requests) + its place in the normal queue.
int RequestManager::queuePosition(int id) const
{
    Request* r = byId.search(to_string(id));

    if (r == nullptr)
        return 0;

    int place = urgentQueue.indexOf(r);

    if (place != -1)
        return place + 1;

    place = normalQueue.indexOf(r);

    if (place != -1)
        return urgentQueue.size() + place + 1;

    return 0;
}

Request* RequestManager::peekNext() const
{
    Request* r = nullptr;

    if (urgentQueue.peek(r))
        return r;

    if (normalQueue.peek(r))
        return r;

    return nullptr;
}

// Take the next request (urgent queue first, then normal queue) and set its new status.
// IN_PROGRESS means the work is not finished, so it goes to the back of the normal
// queue and gets another turn later. RESOLVED / REJECTED leave the queue for good.
Request* RequestManager::processNext(const string& newStatus, const string& remark, long long now)
{
    if (newStatus != "IN_PROGRESS" && newStatus != "RESOLVED" && newStatus != "REJECTED")
        return nullptr;

    Request* r = nullptr;

    if (!urgentQueue.dequeue(r))
    {
        if (!normalQueue.dequeue(r))
            return nullptr;
    }

    r->updateStatus(newStatus, remark, now);

    if (newStatus == "IN_PROGRESS")
        normalQueue.enqueue(r);

    saveRequests("requests.txt");
    return r;
}

Request* RequestManager::trackRequest(int id) const
{
    return byId.search(to_string(id));
}

int RequestManager::myRequests(const string& roll, Request* out[], int max) const
{
    int n = 0;

    for (int i = 0; i < allCount && n < max; i++)
    {
        if (all[i]->getRoll() == roll)
        {
            out[n] = all[i];
            n++;
        }
    }

    return n;
}

void RequestManager::displayQueue(const CampusGraph& g) const
{
    if (pendingCount() == 0)
    {
        cout << "No pending requests." << endl;
        return;
    }

    int position = 1;
    Request* r = nullptr;

    for (int i = 0; i < urgentQueue.size(); i++)
    {
        urgentQueue.getAt(i, r);
        cout << position << ". ";
        r->display(g);
        position++;
    }

    for (int i = 0; i < normalQueue.size(); i++)
    {
        normalQueue.getAt(i, r);
        cout << position << ". ";
        r->display(g);
        position++;
    }
}
