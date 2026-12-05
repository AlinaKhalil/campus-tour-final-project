#pragma once
#include <string>
#include "event.h"
#include "eventbst.h"
#include "hashtable.h"
#include "campusgraph.h"
using namespace std;

const int MAX_EVENTS = 500;
const int MAX_REG = 2000;

class EventManager
{
private:
	EventBST bst;
	HashTable<Event> byId;
	// events sorted by date
	// "1001" -> Event* (owns the events)
	HashTable<string> registrations;  // "1001#23F-3041" -> "1001|23F-3041|time"
	int nextId;
public:
	EventManager() { nextId = 1001; }

	// Reads events into an array, puts each in byId, sorts the array
	// by date (insertion sort), then bst.buildBalanced(). Returns count
	int loadEvents(const string& file);

	// Each "eventId|roll|time" line -> registrations key
	int loadRegistrations(const string& file);

	// bst.inorderToArray -> writes events in date order
	bool saveEvents(const string& file) const;

	// Admin. Checks future date, valid location, capacity > 0,
	// then byId.insert + bst.insert + save. Returns new id or -1
	int addEvent(const string& title, const string& organizer,
		const string& category, long long dateTime,
		int locationId, int capacity, const CampusGraph& g);

	// bst.remove, then byId.remove (deletes it), then save
	bool cancelEvent(int id);

	// 0 ok, -1 no such event, -2 already over, -3 full,
	// -4 already registered. On success: add key, registered++, save
	int registerStudent(int eventId, const string& roll, const string& file);

	// registrations.contains("eventId#roll"). O(1)
	bool isRegistered(int eventId, const string& roll) const;

	Event* getById(int id) const;

	// bst.upcoming -> display each
	void showUpcoming(long long now, int k, const CampusGraph& g) const;

	// bst.rangeQuery(now, now + 7 days) -> display each
	void showThisWeek(long long now, const CampusGraph& g) const;

	// bst.onDate -> display each
	void showOnDate(int date, const CampusGraph& g) const;

	// Events this student registered for, in date order. Returns count
	int myEvents(const string& roll, Event* out[], int max) const;
};
