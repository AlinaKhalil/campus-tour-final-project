#pragma once
#include <string>
#include "campusgraph.h"
using namespace std;

class Request
{
private:
    int id;
    string roll;
    string category;
    bool urgent;
    int locationId;
    string status;
    long long createdAt;
    long long resolvedAt;
    string description;
    string remark;

public:
    Request(int id, string roll, string category, bool urgent, int locationId,
            string status, long long createdAt, long long resolvedAt,
            string description, string remark);

    static Request* fromFileLine(const string& line);

    string toFileLine() const;

    void updateStatus(const string& newStatus, const string& remark, long long now);

    bool isOpen() const;

    void display(const CampusGraph& g) const;

    static bool isValidCategory(const string& c);

    int getId() const { return id; }
    string getRoll() const { return roll; }
    bool isUrgent() const { return urgent; }
    string getStatus() const { return status; }
};
