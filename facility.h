#pragma once
#include <string>
#include "campusgraph.h"
using namespace std;

const int MAX_TAGS = 10;

class Facility
{
private:
    string id;
    string name;
    string category;
    int locationId;
    int capacity;
    int occupancy;
    int openMin;
    int closeMin;
    bool bookable;
    string tags[MAX_TAGS];
    int tagCount;
    string contact;

public:
    Facility(string id, string name, string category, int locationId,
             int capacity, int occupancy, int openMin, int closeMin,
             bool bookable, string contact);

    static Facility* fromFileLine(const string& line);

    string toFileLine() const;

    bool isOpenAt(int minuteOfDay) const;

    bool isFull() const { return occupancy >= capacity; }

    int occupancyPercent() const;

    bool hasTag(const string& tag) const;

    bool addTag(const string& tag);

    void setOccupancy(int value);

    void display(int nowMinute, const CampusGraph& g) const;

    string getId() const { return id; }
    string getName() const { return name; }
    string getCategory() const { return category; }
    int getLocationId() const { return locationId; }
    int getCloseMin() const { return closeMin; }
    bool isBookable() const { return bookable; }
    int getTagCount() const { return tagCount; }
    string getTag(int i) const { return tags[i]; }
};
