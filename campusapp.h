#pragma once
#include <string>
#include "campusgraph.h"
#include "facilitymanager.h"
#include "recommender.h"
#include "bookingmanager.h"
#include "usermanager.h"
#include "eventmanager.h"
#include "requestmanager.h"
using namespace std;

class CampusApp
{
private:
	CampusGraph graph;
	FacilityManager facilities;
	Recommender recommender;
	BookingManager bookings;
	UserManager users;
	EventManager events;
	RequestManager requests;
	bool running;

	// ---------- (B) web page bridge (webserver.cpp) ----------

	// One web request: path "login", query "id=..&pw=.." -> JSON text.
	// Every answer comes from the same managers the console menus use
	string handleApi(const string& path, const string& query);

	// ---------- (B) start, login, menus, events ----------

	// Loads every txt file in order: graph, facilities, keywords,
	// users, events, registrations, requests, bookings.
	// Returns false if a required file is missing
	bool loadAll();

	// Calls every save function once more before exit
	void saveAll();

	// 1 Login (3 tries) / 2 Register / 3 Guest / 0 Exit.
	// Returns the logged-in User*, or nullptr
	User* loginScreen();

	// Reads the form -> users.registerStudent -> prints result message
	void registerScreen();

	// Student main menu loop (options 1-7, 0 = logout)
	void studentMenu(Student* s);

	// Admin main menu loop (facilities, events, requests, 0 = logout)
	void adminMenu(Admin* a);

	// Upcoming / this week / by date / register / my events
	void eventMenu(Student* s);

	// Add event / cancel event / show all
	void adminEventMenu();

	// One screen: my bookings + my events + my requests
	void dashboard(Student* s);

	// ---------- (A) map, facilities, recommend, booking, requests ----------

	// Search by id / name / tag, then option to navigate there
	void facilityMenu();

	// Admin: add facility / update occupancy / remove
	void adminFacilityMenu();

	// Shows all places, keeps asking until a valid code/name is typed.
	// Returns the location id
	int askLocation(const string& prompt);

	// bfsShortestPath -> printPath, or "No route found"
	void navigateTo(int src, int dest);

	// 1 Route A to B (BFS) / 2 Campus tour (DFS)
	void navigationMenu();

	// Where are you + what do you need -> top 3 with reasons
	// -> logQuery -> option to navigate there
	void recommendMenu(Student* s);

	// Pick facility + date -> showSlots -> book or cancel
	void bookingMenu(Student* s);

	// Submit request (shows id + queue position) / track / my requests
	void requestMenu(Student* s);

	// Admin: view queue / process next / pending count
	void adminRequestMenu();

public:
	CampusApp() : recommender(graph, facilities), bookings(facilities)
	{
		running = true;
	}

	// (B) loadAll, then loop: loginScreen -> studentMenu / adminMenu
	// by user->getRole(), until Exit. Then saveAll
	void run();

	// (B) loadAll, then serves the web page on http://localhost:8080
	void runWeb();
};
