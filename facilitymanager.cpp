#include <iostream>
#include <fstream>
#include "facilitymanager.h"
#include "utils.h"
using namespace std;

void FacilityManager::indexTags(Facility* f)
{
    for (int i = 0; i < f->getTagCount(); i++)
    {
        string tag = f->getTag(i);
        TagIndex* t = byTag.search(tag);

        if (t == nullptr)
        {
            t = new TagIndex;
            byTag.insert(tag, t);
        }

        if (t->count < MAX_PER_TAG)
        {
            t->ids[t->count] = f->getId();
            t->count++;
        }
    }
}

void FacilityManager::unindexTags(Facility* f)
{
    for (int i = 0; i < f->getTagCount(); i++)
    {
        TagIndex* t = byTag.search(f->getTag(i));

        if (t == nullptr)
            continue;

        for (int j = 0; j < t->count; j++)
        {
            if (t->ids[j] == f->getId())
            {
                for (int k = j; k + 1 < t->count; k++)
                    t->ids[k] = t->ids[k + 1];

                t->count--;
                break;
            }
        }
    }
}

int FacilityManager::loadFacilities(const string& file, const CampusGraph& g)
{
    ifstream in(file.c_str());

    if (!in)
        return -1;

    string line;
    int loaded = 0;

    while (getline(in, line))
    {
        line = Utils::trim(line);

        if (line == "" || line[0] == '#')
            continue;

        Facility* f = Facility::fromFileLine(line);

        if (f == nullptr)
            continue;

        if (f->getLocationId() >= g.getLocationCount() || !addFacility(f))
        {
            delete f;
            continue;
        }

        loaded++;
    }

    return loaded;
}

bool FacilityManager::saveFacilities(const string& file) const
{
    ofstream out(file.c_str());

    if (!out)
        return false;

    Facility* all[MAX_FAC];
    int n = byId.getAllValues(all, MAX_FAC);

    for (int i = 0; i < n; i++)
        out << all[i]->toFileLine() << endl;

    return true;
}

bool FacilityManager::addFacility(Facility* f)
{
    if (!byId.insert(f->getId(), f))
        return false;

    indexTags(f);
    return true;
}

bool FacilityManager::removeFacility(const string& id)
{
    Facility* f = byId.search(id);

    if (f == nullptr)
        return false;

    unindexTags(f);
    byId.remove(id);
    return true;
}

Facility* FacilityManager::findById(const string& id) const
{
    return byId.search(id);
}

int FacilityManager::searchByName(const string& keyword, Facility* out[], int max) const
{
    Facility* all[MAX_FAC];
    int total = byId.getAllValues(all, MAX_FAC);
    string word = Utils::toLower(keyword);
    int n = 0;

    for (int i = 0; i < total && n < max; i++)
    {
        if (Utils::toLower(all[i]->getName()).find(word) != string::npos)
        {
            out[n] = all[i];
            n++;
        }
    }

    return n;
}

int FacilityManager::getByTag(const string& tag, Facility* out[], int max) const
{
    TagIndex* t = byTag.search(tag);

    if (t == nullptr)
        return 0;

    int n = 0;

    for (int i = 0; i < t->count && n < max; i++)
    {
        Facility* f = byId.search(t->ids[i]);

        if (f != nullptr)
        {
            out[n] = f;
            n++;
        }
    }

    return n;
}

int FacilityManager::getBookable(Facility* out[], int max) const
{
    Facility* all[MAX_FAC];
    int total = byId.getAllValues(all, MAX_FAC);
    int n = 0;

    for (int i = 0; i < total && n < max; i++)
    {
        if (all[i]->isBookable())
        {
            out[n] = all[i];
            n++;
        }
    }

    return n;
}

bool FacilityManager::updateOccupancy(const string& id, int value)
{
    Facility* f = byId.search(id);

    if (f == nullptr)
        return false;

    f->setOccupancy(value);
    return true;
}

void FacilityManager::displayList(Facility* arr[], int n, int nowMin, const CampusGraph& g) const
{
    for (int i = 0; i < n; i++)
    {
        cout << (i + 1) << ". ";
        arr[i]->display(nowMin, g);
    }
}
