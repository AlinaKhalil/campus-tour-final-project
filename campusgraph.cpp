#include <iostream>
#include <iomanip>
#include <fstream>
#include "campusgraph.h"
#include "utils.h"
using namespace std;

CampusGraph::CampusGraph()
{
    locCount = 0;

    for (int i = 0; i < MAX_LOC; i++)
    {
        for (int j = 0; j < MAX_LOC; j++)
            dist[i][j] = 0;
    }
}

bool CampusGraph::loadFromFiles(const string& locFile, const string& pathFile)
{
    ifstream locIn(locFile.c_str());
    ifstream pathIn(pathFile.c_str());

    if (!locIn || !pathIn)
        return false;

    string line;

    while (getline(locIn, line))
    {
        line = Utils::trim(line);

        if (line == "" || line[0] == '#')
            continue;

        string parts[6];
        int n = Utils::split(line, '|', parts, 6);
        int id = Utils::toInt(parts[0], -1);

        if (n != 5 || id < 0 || id >= MAX_LOC)
            continue;

        locations[id].id = id;
        locations[id].code = parts[1];
        locations[id].name = parts[2];
        locations[id].type = parts[3];
        locations[id].description = parts[4];

        if (id + 1 > locCount)
            locCount = id + 1;

        int* byCode = new int(id);
        if (!lookup.insert(Utils::toLower(parts[1]), byCode))
            delete byCode;

        int* byName = new int(id);
        if (!lookup.insert(Utils::toLower(parts[2]), byName))
            delete byName;
    }

    while (getline(pathIn, line))
    {
        line = Utils::trim(line);

        if (line == "" || line[0] == '#')
            continue;

        string parts[4];
        int n = Utils::split(line, '|', parts, 4);
        int u = Utils::toInt(parts[0], -1);
        int v = Utils::toInt(parts[1], -1);
        int metres = Utils::toInt(parts[2], 0);

        if (n != 3 || u < 0 || v < 0 || u >= locCount || v >= locCount)
            continue;

        dist[u][v] = metres;
        dist[v][u] = metres;
    }

    return true;
}

int CampusGraph::getLocationId(const string& codeOrName) const
{
    int* p = lookup.search(Utils::toLower(Utils::trim(codeOrName)));

    if (p == nullptr)
        return -1;

    return *p;
}

string CampusGraph::getLocationName(int id) const
{
    if (id < 0 || id >= locCount)
        return "Unknown";

    return locations[id].name;
}

void CampusGraph::displayAllLocations() const
{
    cout << endl;
    cout << left << setw(5) << "ID" << setw(9) << "Code" << setw(22) << "Name" << "Type" << endl;

    for (int i = 0; i < locCount; i++)
    {
        cout << left << setw(5) << locations[i].id << setw(9) << locations[i].code
             << setw(22) << locations[i].name << locations[i].type << endl;
    }

    cout << endl;
}

// BFS: the queue holds places waiting to be visited. We take the front place u,
// and put every unvisited neighbour of u at the back, remembering in parent[v] that we came
// from u. Because BFS visits places in rings (1 stop away, then 2 stops, ...),
// the first time we reach dest is with the fewest stops. Then we walk back from
// dest using parent[] to rebuild the path, and reverse it.
bool CampusGraph::bfsShortestPath(int src, int dest, int path[], int& pathLen) const
{
    if (src < 0 || src >= locCount || dest < 0 || dest >= locCount)
        return false;

    bool visited[MAX_LOC];
    int parent[MAX_LOC];

    for (int i = 0; i < MAX_LOC; i++)
    {
        visited[i] = false;
        parent[i] = -1;
    }

    Queue<int> q;
    q.enqueue(src);
    visited[src] = true;

    while (!q.isEmpty())
    {
        int u;
        q.dequeue(u);

        if (u == dest)
            break;

        for (int v = 0; v < locCount; v++)
        {
            if (dist[u][v] > 0 && !visited[v])
            {
                visited[v] = true;
                parent[v] = u;
                q.enqueue(v);
            }
        }
    }

    if (!visited[dest])
        return false;

    int backwards[MAX_LOC];
    int count = 0;

    for (int p = dest; p != -1; p = parent[p])
    {
        backwards[count] = p;
        count++;
    }

    pathLen = count;

    for (int i = 0; i < count; i++)
        path[i] = backwards[count - 1 - i];

    return true;
}

int CampusGraph::pathDistance(const int path[], int len) const
{
    int total = 0;

    for (int i = 0; i + 1 < len; i++)
        total = total + dist[path[i]][path[i + 1]];

    return total;
}

void CampusGraph::printPath(const int path[], int len) const
{
    for (int i = 0; i < len; i++)
    {
        cout << getLocationName(path[i]);

        if (i + 1 < len)
            cout << " -> ";
    }

    int metres = pathDistance(path, len);
    cout << endl;
    cout << (len - 1) << " stop(s), " << metres << " m, about " << (metres + 79) / 80 << " min walk" << endl;
}

void CampusGraph::dfsVisit(int u, bool visited[], int order[], int& count) const
{
    visited[u] = true;
    order[count] = u;
    count++;

    for (int v = 0; v < locCount; v++)
    {
        if (dist[u][v] > 0 && !visited[v])
            dfsVisit(v, visited, order, count);
    }
}

// DFS tour: go as deep as possible from the start place before coming back,
// so the order is like walking the whole campus without visiting a place twice.
void CampusGraph::campusTour(int start, int order[], int& count) const
{
    bool visited[MAX_LOC];

    for (int i = 0; i < MAX_LOC; i++)
        visited[i] = false;

    count = 0;

    if (start >= 0 && start < locCount)
        dfsVisit(start, visited, order, count);
}
