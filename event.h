#pragma once
#include <string>
#include <iostream>
#include "campusgraph.h"
using namespace std;

class Event
{
private:
	int id;
	string title;
	string organizer;
	string category;
	// 1001
	// "ACM Student Chapter"
	// COMPETITION, CAREER, SPORTS ...
	long long dateTime;   // 202611251400  (this is the BST key)
	int locationId;
	int capacity;
	int registered;
public:
	Event(int id, string title, string organizer, string category,
		long long dateTime, int locationId, int capacity, int registered);

	// One events.txt line -> new Event, nullptr if broken
	static Event* fromFileLine(const string& line);

	// All fields joined with '|'
	string toFileLine() const;

	bool isFull() const;

	bool isUpcoming(long long now) const;

	// registered++ if not full. Returns false if full
	bool incrementRegistered();

	// BST order: earlier dateTime first; same time -> smaller id first
	bool comesBefore(const Event* other) const;

	// "[1001] Speed Programming Contest - 25 Nov 2026, 14:00
	//  @ Academic Block 1 (2/120)"
	void display(const CampusGraph& g) const;

	int getId() const;

	long long getDateTime() const;
};
