#pragma once
#include <string>
#include "hashtable.h"
#include "queue.h"
using namespace std;

const int MAX_LOC = 50;

struct Location
{
    int id;
    string code;
    string name;
    string type;
    string description;
};

class CampusGraph
{
private:
    Location locations[MAX_LOC];
    int dist[MAX_LOC][MAX_LOC];
    int locCount;
    HashTable<int> lookup;

    void dfsVisit(int u, bool visited[], int order[], int& count) const;

public:
    CampusGraph();

    bool loadFromFiles(const string& locFile, const string& pathFile);

    int getLocationId(const string& codeOrName) const;

    string getLocationName(int id) const;

    int getLocationCount() const { return locCount; }

    void displayAllLocations() const;

    bool bfsShortestPath(int src, int dest, int path[], int& pathLen) const;

    int pathDistance(const int path[], int len) const;

    void printPath(const int path[], int len) const;

    void campusTour(int start, int order[], int& count) const;
};
