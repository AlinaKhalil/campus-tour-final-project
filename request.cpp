#include <iostream>
#include "request.h"
#include "utils.h"
using namespace std;

Request::Request(int id, string roll, string category, bool urgent, int locationId,
                 string status, long long createdAt, long long resolvedAt,
                 string description, string remark)
{
    this->id = id;
    this->roll = roll;
    this->category = category;
    this->urgent = urgent;
    this->locationId = locationId;
    this->status = status;
    this->createdAt = createdAt;
    this->resolvedAt = resolvedAt;
    this->description = description;
    this->remark = remark;
}

Request* Request::fromFileLine(const string& line)
{
    string parts[12];
    int n = Utils::split(line, '|', parts, 12);

    if (n != 10)
        return nullptr;

    int id = Utils::toInt(parts[0], -1);
    int locationId = Utils::toInt(parts[4], -1);
    string status = parts[5];

    if (id < 0 || locationId < 0 || !isValidCategory(parts[2]))
        return nullptr;

    if (status != "PENDING" && status != "IN_PROGRESS" && status != "RESOLVED" && status != "REJECTED")
        return nullptr;

    return new Request(id, parts[1], parts[2], parts[3] == "URGENT", locationId, status,
                       Utils::toLL(parts[6]), Utils::toLL(parts[7]), parts[8], parts[9]);
}

string Request::toFileLine() const
{
    string priority = "NORMAL";
    if (urgent)
        priority = "URGENT";

    return to_string(id) + "|" + roll + "|" + category + "|" + priority + "|" +
           to_string(locationId) + "|" + status + "|" + to_string(createdAt) + "|" +
           to_string(resolvedAt) + "|" + description + "|" + remark;
}

void Request::updateStatus(const string& newStatus, const string& remark, long long now)
{
    status = newStatus;
    this->remark = remark;

    if (newStatus == "RESOLVED" || newStatus == "REJECTED")
        resolvedAt = now;
}

bool Request::isOpen() const
{
    return status == "PENDING" || status == "IN_PROGRESS";
}

void Request::display(const CampusGraph& g) const
{
    string priority = "NORMAL";
    if (urgent)
        priority = "URGENT";

    cout << "#" << id << " " << category << " (" << priority << ") @ "
         << g.getLocationName(locationId) << " - " << status << endl;
}

bool Request::isValidCategory(const string& c)
{
    string allowed[7] = { "HOSTEL_MAINTENANCE", "LAB_PC_FAULT", "WIFI", "CLASSROOM_AC",
                          "TRANSPORT", "CAFETERIA", "OTHER" };

    for (int i = 0; i < 7; i++)
    {
        if (c == allowed[i])
            return true;
    }

    return false;
}
