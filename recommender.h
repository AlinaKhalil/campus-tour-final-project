#pragma once
#include <string>
#include "campusgraph.h"
#include "facilitymanager.h"
#include "hashtable.h"
using namespace std;

struct Recommendation
{
    Facility* facility;
    int score;
    int hops;
    int metres;
    int tagMatches;
};

struct TagList
{
    string tags[5];
    int count = 0;
};

class Recommender
{
private:
    CampusGraph& graph;
    FacilityManager& facilities;
    HashTable<TagList> keywordToTags;
    HashTable<int> popularity;

    void sortByScore(Recommendation a[], int n);

public:
    Recommender(CampusGraph& g, FacilityManager& f) : graph(g), facilities(f) {}

    int loadKeywords(const string& file);

    int loadPopularity(const string& file);

    int parseNeed(const string& text, string tags[], int maxTags) const;

    int scoreFacility(const Facility* f, int hops, int tagMatches) const;

    int recommend(int userLoc, const string& need, Recommendation out[], int k);

    string explain(const Recommendation& r) const;

    void logQuery(const string& file, const string& roll,
                  const string& need, const string& facId);
};
