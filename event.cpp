#include "event.h"
#include "utils.h"

Event::Event(int id, string title, string organizer, string category,
	long long dateTime, int locationId, int capacity, int registered)
{
	this->id = id;
	this->title = title;
	this->organizer = organizer;
	this->category = category;
	this->dateTime = dateTime;
	this->locationId = locationId;
	this->capacity = capacity;
	this->registered = registered;
}

// One events.txt line -> new Event, nullptr if broken
Event* Event::fromFileLine(const string& line)
{
	string parts[10];
	int n = Utils::split(line, '|', parts, 10);

	if (n != 8)
	{
		return nullptr;
	}

	int id = Utils::toInt(parts[0], -1);
	long long dateTime = Utils::toLL(parts[4], -1);
	int locationId = Utils::toInt(parts[5], -1);
	int capacity = Utils::toInt(parts[6], -1);
	int registered = Utils::toInt(parts[7], -1);

	if (id < 0 || dateTime < 0 || locationId < 0 || capacity < 0 || registered < 0)
	{
		return nullptr;
	}

	return new Event(id, parts[1], parts[2], parts[3], dateTime, locationId, capacity, registered);
}

// All fields joined with '|'
string Event::toFileLine() const
{
	return to_string(this->id) + "|" + this->title + "|" +
		this->organizer + "|" + this->category + "|" +
		to_string(this->dateTime) + "|" +
		to_string(this->locationId) + "|" +
		to_string(this->capacity) + "|" +
		to_string(this->registered);
}

bool Event::isFull() const
{
	return registered >= capacity;
}

bool Event::isUpcoming(long long now) const
{
	return dateTime > now;
}

// registered++ if not full. Returns false if full
bool Event::incrementRegistered()
{
	if (this->registered < capacity)
	{
		registered++;
		return true;
	}
	else
	{
		return false;
	}
}

// BST order: earlier dateTime first; same time -> smaller id first
bool Event::comesBefore(const Event* other) const
{
	if (this->dateTime < other->dateTime)
	{
		return true;
	}
	else if (this->dateTime == other->dateTime)
	{
		return this->id < other->id;
	}
	else
	{
		return false;
	}
}

// "[1001] Speed Programming Contest - 25 Nov 2026, 14:00
//  @ Academic Block 1 (2/120)"
void Event::display(const CampusGraph& g) const
{
	cout << "[" << this->id << "] " << this->title << " - " << Utils::formatDateTime(this->dateTime) << endl;
	cout << "  @ " << g.getLocationName(this->locationId) << " (" << this->registered << "/" << this->capacity << ")" << endl;
}

int Event::getId() const
{
	return id;
}

long long Event::getDateTime() const
{
	return dateTime;
}
