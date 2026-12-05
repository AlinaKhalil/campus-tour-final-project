#pragma once
#include <string>
#include "facilitymanager.h"
#include "hashtable.h"
#include "queue.h"
using namespace std;

struct SlotInfo
{
    string owner;
    Queue<string> waitlist;
};

class BookingManager
{
private:
    HashTable<SlotInfo> slots;
    FacilityManager& facilities;

    static string makeKey(const string& facId, int date, int slot);

public:
    BookingManager(FacilityManager& f) : facilities(f) {}

    static string slotTime(int slot);

    int loadBookings(const string& file);

    bool saveBookings(const string& file) const;

    int bookSlot(const string& facId, int date, int slot, const string& roll);

    int cancelBooking(const string& facId, int date, int slot, const string& roll);

    void showSlots(const string& facId, int date) const;

    int myBookings(const string& roll, string lines[], int max) const;
};
