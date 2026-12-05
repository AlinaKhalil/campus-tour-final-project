#include <iostream>
#include <fstream>
#include "bookingmanager.h"
#include "utils.h"
using namespace std;

string BookingManager::makeKey(const string& facId, int date, int slot)
{
    return facId + "#" + to_string(date) + "#" + to_string(slot);
}

string BookingManager::slotTime(int slot)
{
    string times[6] = { "08:30-10:00", "10:00-11:30", "11:30-13:00",
                        "14:00-15:30", "15:30-17:00", "17:00-18:30" };

    if (slot < 1 || slot > 6)
        return "";

    return times[slot - 1];
}

int BookingManager::loadBookings(const string& file)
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

        string parts[7];
        int n = Utils::split(line, '|', parts, 7);

        if (n != 5)
            continue;

        string key = makeKey(parts[0], Utils::toInt(parts[1]), Utils::toInt(parts[2]));
        SlotInfo* s = slots.search(key);

        if (s == nullptr)
        {
            s = new SlotInfo;
            slots.insert(key, s);
        }

        if (parts[4] == "BOOKED")
            s->owner = parts[3];
        else
            s->waitlist.enqueue(parts[3]);

        loaded++;
    }

    return loaded;
}

bool BookingManager::saveBookings(const string& file) const
{
    ofstream out(file.c_str());

    if (!out)
        return false;

    int total = slots.size();
    string* keys = new string[total + 1];
    slots.getAllKeys(keys, total);

    for (int i = 0; i < total; i++)
    {
        SlotInfo* s = slots.search(keys[i]);
        string parts[3];
        Utils::split(keys[i], '#', parts, 3);
        string start = parts[0] + "|" + parts[1] + "|" + parts[2] + "|";

        if (s->owner != "")
            out << start << s->owner << "|BOOKED" << endl;

        for (int j = 0; j < s->waitlist.size(); j++)
        {
            string roll;
            s->waitlist.getAt(j, roll);
            out << start << roll << "|WAITING" << endl;
        }
    }

    delete[] keys;
    return true;
}

// Each (facility, date, slot) has one owner and a waiting queue (first come, first served).
// Free slot -> the student becomes the owner (0).
// Taken slot -> the student joins the back of the queue and gets their place number (1, 2, ...).
int BookingManager::bookSlot(const string& facId, int date, int slot, const string& roll)
{
    Facility* f = facilities.findById(facId);

    if (f == nullptr || !f->isBookable() || slot < 1 || slot > 6)
        return -1;

    if (Utils::addDays(date, 0) != date || date < Utils::todayDate())
        return -1;

    string key = makeKey(facId, date, slot);
    SlotInfo* s = slots.search(key);

    if (s == nullptr)
    {
        s = new SlotInfo;
        slots.insert(key, s);
    }

    if (s->owner == roll || s->waitlist.indexOf(roll) != -1)
        return -2;

    if (s->owner == "")
    {
        s->owner = roll;
        return 0;
    }

    s->waitlist.enqueue(roll);
    return s->waitlist.size();
}

// If the owner cancels, the first student in the queue becomes the new owner (1),
// or the slot becomes free when nobody is waiting (0).
// If someone who is only waiting cancels, they are just taken out of the queue (0).
int BookingManager::cancelBooking(const string& facId, int date, int slot, const string& roll)
{
    string key = makeKey(facId, date, slot);
    SlotInfo* s = slots.search(key);

    if (s == nullptr)
        return -1;

    if (s->owner == roll)
    {
        string next;

        if (s->waitlist.dequeue(next))
        {
            s->owner = next;
            return 1;
        }

        slots.remove(key);
        return 0;
    }

    if (s->waitlist.removeValue(roll))
        return 0;

    return -1;
}

void BookingManager::showSlots(const string& facId, int date) const
{
    Facility* f = facilities.findById(facId);

    if (f == nullptr)
    {
        cout << "Unknown facility." << endl;
        return;
    }

    cout << f->getName() << " on " << date << endl;

    for (int slot = 1; slot <= 6; slot++)
    {
        SlotInfo* s = slots.search(makeKey(facId, date, slot));

        cout << slot << ". " << slotTime(slot) << "  ";

        if (s == nullptr || s->owner == "")
        {
            cout << "FREE" << endl;
        }
        else
        {
            cout << "BOOKED";

            if (s->waitlist.size() > 0)
                cout << " (+" << s->waitlist.size() << " waiting)";

            cout << endl;
        }
    }
}

int BookingManager::myBookings(const string& roll, string lines[], int max) const
{
    int total = slots.size();
    string* keys = new string[total + 1];
    slots.getAllKeys(keys, total);
    int n = 0;

    for (int i = 0; i < total && n < max; i++)
    {
        SlotInfo* s = slots.search(keys[i]);
        string parts[3];
        Utils::split(keys[i], '#', parts, 3);

        Facility* f = facilities.findById(parts[0]);
        string name = parts[0];
        if (f != nullptr)
            name = f->getName();

        string start = name + " | " + parts[1] + " | " + slotTime(Utils::toInt(parts[2])) + " | ";

        if (s->owner == roll)
        {
            lines[n] = start + "BOOKED";
            n++;
        }
        else if (s->waitlist.indexOf(roll) != -1)
        {
            lines[n] = start + "WAITING (place " + to_string(s->waitlist.indexOf(roll) + 1) + ")";
            n++;
        }
    }

    delete[] keys;
    return n;
}
