#include <fstream>
#include "eventmanager.h"
#include "utils.h"

// Reads events into an array, puts each in byId, sorts the array
// by date (insertion sort), then bst.buildBalanced(). Returns count
int EventManager::loadEvents(const string& file)
{
	ifstream in(file.c_str());

	if (!in)
	{
		return -1;
	}

	Event* arr[MAX_EVENTS];
	int n = 0;
	string line;

	while (getline(in, line) && n < MAX_EVENTS)
	{
		line = Utils::trim(line);

		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		Event* e = Event::fromFileLine(line);

		if (e == nullptr)
		{
			continue;
		}

		if (byId.insert(to_string(e->getId()), e))
		{
			arr[n] = e;
			n++;

			if (e->getId() >= nextId)
			{
				nextId = e->getId() + 1;
			}
		}
		else
		{
			delete e;
		}
	}

	// insertion sort by date
	for (int i = 1; i < n; i++)
	{
		Event* key = arr[i];
		int j = i - 1;

		while (j >= 0 && key->comesBefore(arr[j]))
		{
			arr[j + 1] = arr[j];
			j--;
		}

		arr[j + 1] = key;
	}

	bst.buildBalanced(arr, n);

	return n;
}

// Each "eventId|roll|time" line -> registrations key
int EventManager::loadRegistrations(const string& file)
{
	ifstream in(file.c_str());

	if (!in)
	{
		return -1;
	}

	string line;
	int count = 0;

	while (getline(in, line))
	{
		line = Utils::trim(line);

		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		string parts[5];
		int n = Utils::split(line, '|', parts, 5);

		// ignore broken lines and registrations of events that no longer exist
		if (n != 3 || getById(Utils::toInt(parts[0], -1)) == nullptr)
		{
			continue;
		}

		string* value = new string(line);

		if (registrations.insert(parts[0] + "#" + parts[1], value))
		{
			count++;
		}
		else
		{
			delete value;
		}
	}

	return count;
}

// bst.inorderToArray -> writes events in date order
bool EventManager::saveEvents(const string& file) const
{
	ofstream out(file.c_str());

	if (!out)
	{
		return false;
	}

	Event* all[MAX_EVENTS];
	int n = bst.inorderToArray(all, MAX_EVENTS);

	for (int i = 0; i < n; i++)
	{
		out << all[i]->toFileLine() << endl;
	}

	return true;
}

// Admin. Checks future date, valid location, capacity > 0,
// then byId.insert + bst.insert + save. Returns new id or -1
int EventManager::addEvent(const string& title, const string& organizer,
	const string& category, long long dateTime,
	int locationId, int capacity, const CampusGraph& g)
{
	if (dateTime <= Utils::nowDateTime())
	{
		return -1;
	}

	if (locationId < 0 || locationId >= g.getLocationCount())
	{
		return -1;
	}

	if (capacity <= 0 || bst.size() >= MAX_EVENTS)
	{
		return -1;
	}

	Event* e = new Event(nextId, title, organizer, category, dateTime, locationId, capacity, 0);

	byId.insert(to_string(nextId), e);
	bst.insert(e);
	nextId++;

	saveEvents("events.txt");

	return e->getId();
}

// bst.remove, then byId.remove (deletes it), then save
bool EventManager::cancelEvent(int id)
{
	Event* e = byId.search(to_string(id));

	if (e == nullptr)
	{
		return false;
	}

	bst.remove(e);
	byId.remove(to_string(id));
	saveEvents("events.txt");

	// forget this event's registrations, so a new event can never reuse them
	string prefix = to_string(id) + "#";
	string* keys = new string[MAX_REG];
	int n = registrations.getAllKeys(keys, MAX_REG);

	for (int i = 0; i < n; i++)
	{
		if (keys[i].substr(0, prefix.length()) == prefix)
		{
			registrations.remove(keys[i]);
		}
	}
	delete[] keys;

	ofstream out("event_registrations.txt");
	string** lines = new string*[MAX_REG];
	n = registrations.getAllValues(lines, MAX_REG);

	for (int i = 0; i < n; i++)
	{
		out << *lines[i] << endl;
	}
	delete[] lines;

	return true;
}

// 0 ok, -1 no such event, -2 already over, -3 full,
// -4 already registered. On success: add key, registered++, save
int EventManager::registerStudent(int eventId, const string& roll, const string& file)
{
	Event* e = getById(eventId);

	if (e == nullptr)
	{
		return -1;
	}

	long long now = Utils::nowDateTime();

	if (!e->isUpcoming(now))
	{
		return -2;
	}

	if (e->isFull())
	{
		return -3;
	}

	if (isRegistered(eventId, roll))
	{
		return -4;
	}

	string line = to_string(eventId) + "|" + roll + "|" + to_string(now);

	registrations.insert(to_string(eventId) + "#" + roll, new string(line));
	e->incrementRegistered();

	ofstream out(file.c_str(), ios::app);
	out << line << endl;
	out.close();

	saveEvents("events.txt");

	return 0;
}

// registrations.contains("eventId#roll"). O(1)
bool EventManager::isRegistered(int eventId, const string& roll) const
{
	return registrations.contains(to_string(eventId) + "#" + roll);
}

Event* EventManager::getById(int id) const
{
	return byId.search(to_string(id));
}

// bst.upcoming -> display each
void EventManager::showUpcoming(long long now, int k, const CampusGraph& g) const
{
	Event* arr[MAX_EVENTS];

	if (k > MAX_EVENTS)
	{
		k = MAX_EVENTS;
	}

	int n = bst.upcoming(now, arr, k);

	if (n == 0)
	{
		cout << "No upcoming events." << endl;
	}

	for (int i = 0; i < n; i++)
	{
		arr[i]->display(g);
		cout << endl;
	}
}

// bst.rangeQuery(now, now + 7 days) -> display each
void EventManager::showThisWeek(long long now, const CampusGraph& g) const
{
	Event* arr[MAX_EVENTS];

	long long weekEnd = (long long)Utils::addDays((int)(now / 10000), 7) * 10000 + now % 10000;

	int n = bst.rangeQuery(now, weekEnd, arr, MAX_EVENTS);

	if (n == 0)
	{
		cout << "No events in the next 7 days." << endl;
	}

	for (int i = 0; i < n; i++)
	{
		arr[i]->display(g);
		cout << endl;
	}
}

// bst.onDate -> display each
void EventManager::showOnDate(int date, const CampusGraph& g) const
{
	Event* arr[MAX_EVENTS];

	int n = bst.onDate(date, arr, MAX_EVENTS);

	if (n == 0)
	{
		cout << "No events on that date." << endl;
	}

	for (int i = 0; i < n; i++)
	{
		arr[i]->display(g);
		cout << endl;
	}
}

// Events this student registered for, in date order. Returns count
int EventManager::myEvents(const string& roll, Event* out[], int max) const
{
	Event* all[MAX_EVENTS];
	int total = bst.inorderToArray(all, MAX_EVENTS);
	int n = 0;

	for (int i = 0; i < total; i++)
	{
		if (n < max && isRegistered(all[i]->getId(), roll))
		{
			out[n] = all[i];
			n++;
		}
	}

	return n;
}
