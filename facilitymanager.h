#pragma once
#include <string>
#include "facility.h"
#include "campusgraph.h"
#include "hashtable.h"
using namespace std;

const int MAX_FAC = 200;
const int MAX_PER_TAG = 50;

struct TagIndex
{
    string ids[MAX_PER_TAG];
    int count = 0;
};

class FacilityManager
{
private:
    HashTable<Facility> byId;
    HashTable<TagIndex> byTag;

    void indexTags(Facility* f);

    void unindexTags(Facility* f);

public:
    int loadFacilities(const string& file, const CampusGraph& g);

    bool saveFacilities(const string& file) const;

    bool addFacility(Facility* f);

    bool removeFacility(const string& id);

    Facility* findById(const string& id) const;

    int searchByName(const string& keyword, Facility* out[], int max) const;

    int getByTag(const string& tag, Facility* out[], int max) const;

    int getBookable(Facility* out[], int max) const;

    bool updateOccupancy(const string& id, int value);

    void displayList(Facility* arr[], int n, int nowMin, const CampusGraph& g) const;
};
