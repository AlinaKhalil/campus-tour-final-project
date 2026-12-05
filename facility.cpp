#include <iostream>
#include "facility.h"
#include "utils.h"
using namespace std;

Facility::Facility(string id, string name, string category, int locationId,
                   int capacity, int occupancy, int openMin, int closeMin,
                   bool bookable, string contact)
{
    this->id = id;
    this->name = name;
    this->category = category;
    this->locationId = locationId;
    this->capacity = capacity;
    this->occupancy = occupancy;
    this->openMin = openMin;
    this->closeMin = closeMin;
    this->bookable = bookable;
    this->contact = contact;
    tagCount = 0;
}

Facility* Facility::fromFileLine(const string& line)
{
    string parts[15];
    int n = Utils::split(line, '|', parts, 15);

    if (n != 11)
        return nullptr;

    int locationId = Utils::toInt(parts[3], -1);
    int capacity = Utils::toInt(parts[4], 0);
    int occupancy = Utils::toInt(parts[5], -1);
    int openMin = Utils::timeToMinutes(parts[6]);
    int closeMin = Utils::timeToMinutes(parts[7]);

    if (parts[0] == "" || locationId < 0 || capacity <= 0 || occupancy < 0 || openMin < 0 || closeMin < 0)
        return nullptr;

    Facility* f = new Facility(parts[0], parts[1], parts[2], locationId, capacity,
                               occupancy, openMin, closeMin, parts[8] == "1", parts[10]);
    f->setOccupancy(occupancy);

    string tagParts[20];
    int tagTotal = Utils::split(parts[9], ',', tagParts, 20);

    for (int i = 0; i < tagTotal; i++)
    {
        string tag = Utils::trim(tagParts[i]);

        if (tag != "")
            f->addTag(tag);
    }

    return f;
}

string Facility::toFileLine() const
{
    string tagText = "";

    for (int i = 0; i < tagCount; i++)
    {
        if (i > 0)
            tagText = tagText + ",";
        tagText = tagText + tags[i];
    }

    string bookText = "0";
    if (bookable)
        bookText = "1";

    return id + "|" + name + "|" + category + "|" + to_string(locationId) + "|" +
           to_string(capacity) + "|" + to_string(occupancy) + "|" +
           Utils::minutesToTime(openMin) + "|" + Utils::minutesToTime(closeMin) + "|" +
           bookText + "|" + tagText + "|" + contact;
}

bool Facility::isOpenAt(int minuteOfDay) const
{
    return openMin <= minuteOfDay && minuteOfDay < closeMin;
}

int Facility::occupancyPercent() const
{
    if (capacity == 0)
        return 0;

    return occupancy * 100 / capacity;
}

bool Facility::hasTag(const string& tag) const
{
    for (int i = 0; i < tagCount; i++)
    {
        if (tags[i] == tag)
            return true;
    }

    return false;
}

bool Facility::addTag(const string& tag)
{
    if (tagCount >= MAX_TAGS || hasTag(tag))
        return false;

    tags[tagCount] = tag;
    tagCount++;
    return true;
}

void Facility::setOccupancy(int value)
{
    if (value < 0)
        value = 0;

    if (value > capacity)
        value = capacity;

    occupancy = value;
}

void Facility::display(int nowMinute, const CampusGraph& g) const
{
    cout << name << " (" << id << ")" << endl;
    cout << "   Location: " << g.getLocationName(locationId) << endl;
    cout << "   Hours: " << Utils::minutesToTime(openMin) << " - " << Utils::minutesToTime(closeMin);

    if (isOpenAt(nowMinute))
        cout << "  (OPEN now)" << endl;
    else
        cout << "  (CLOSED now)" << endl;

    cout << "   Occupancy: " << occupancyPercent() << "% full (" << occupancy << "/" << capacity << ")" << endl;
    cout << "   Contact: " << contact << endl;
}
