#include <iostream>
#include "campusapp.h"
#include "utils.h"
using namespace std;

// Loads every txt file in order: graph, facilities, keywords,
// users, events, registrations, requests, bookings.
// Returns false if a required file is missing
bool CampusApp::loadAll()
{
	if (!graph.loadFromFiles("locations.txt", "paths.txt"))
	{
		cout << "Cannot open locations.txt or paths.txt" << endl;
		return false;
	}

	if (facilities.loadFacilities("facilities.txt", graph) == -1)
	{
		cout << "Cannot open facilities.txt" << endl;
		return false;
	}

	recommender.loadKeywords("need_keywords.txt");
	recommender.loadPopularity("recommend_log.txt");

	if (users.loadUsers("users.txt") == -1)
	{
		cout << "Cannot open users.txt" << endl;
		return false;
	}

	if (events.loadEvents("events.txt") == -1)
	{
		cout << "Cannot open events.txt" << endl;
		return false;
	}

	events.loadRegistrations("event_registrations.txt");
	requests.loadRequests("requests.txt");
	bookings.loadBookings("bookings.txt");

	return true;
}

// Calls every save function once more before exit
void CampusApp::saveAll()
{
	facilities.saveFacilities("facilities.txt");
	users.saveUsers("users.txt");
	events.saveEvents("events.txt");
	requests.saveRequests("requests.txt");
	bookings.saveBookings("bookings.txt");
}

// 1 Login (3 tries) / 2 Register / 3 Guest / 0 Exit.
// Returns the logged-in User*, or nullptr
User* CampusApp::loginScreen()
{
	Utils::printHeader("CampusAI - FAST-NUCES CFD");
	cout << "1. Login" << endl;
	cout << "2. Register (new student)" << endl;
	cout << "3. Guest (campus navigation only)" << endl;
	cout << "0. Exit" << endl;

	int choice = Utils::readInt("Enter choice: ", 0, 3);

	if (choice == 1)
	{
		for (int tries = 1; tries <= 3; tries++)
		{
			string id = Utils::toUpper(Utils::readLine("ID / Roll no: "));
			string password = Utils::readLine("Password: ");

			User* u = users.login(id, password);

			if (u != nullptr)
			{
				cout << "Welcome, " << u->getName() << "!" << endl;
				return u;
			}

			cout << "Wrong ID or password (" << tries << "/3)" << endl;
		}

		cout << "Too many wrong tries." << endl;
	}
	else if (choice == 2)
	{
		registerScreen();
	}
	else if (choice == 3)
	{
		navigationMenu();
	}
	else
	{
		running = false;
	}

	return nullptr;
}

// Reads the form -> users.registerStudent -> prints result message
void CampusApp::registerScreen()
{
	Utils::printHeader("Register");

	string roll = Utils::toUpper(Utils::readLine("Roll no (e.g. 23F-3041): "));
	string name = Utils::readLine("Full name: ");

	cout << "1. BSCS  2. BSSE  3. BSAI  4. BSEE  5. BBA" << endl;
	int p = Utils::readInt("Program: ", 1, 5);

	string program = "BBA";
	if (p == 1)
	{
		program = "BSCS";
	}
	else if (p == 2)
	{
		program = "BSSE";
	}
	else if (p == 3)
	{
		program = "BSAI";
	}
	else if (p == 4)
	{
		program = "BSEE";
	}

	int batch = Utils::readInt("Batch year (e.g. 2023): ", 2000, 2099);
	bool hostelite = Utils::readYesNo("Hostelite? (y/n): ");
	string password = Utils::readLine("Password (min 6 characters): ");

	int result = users.registerStudent(roll, name, program, batch, hostelite, password);

	if (result == 0)
	{
		cout << "Registered successfully. You can now login." << endl;
	}
	else if (result == -1)
	{
		cout << "Invalid roll no, or batch does not match the roll no." << endl;
	}
	else if (result == -2)
	{
		cout << "This roll no is already registered." << endl;
	}
	else
	{
		cout << "Password is too weak (minimum 6 characters)." << endl;
	}
}

// Student main menu loop (options 1-7, 0 = logout)
void CampusApp::studentMenu(Student* s)
{
	int choice;

	do
	{
		Utils::printHeader("Student Menu");
		s->display();
		cout << "1. Navigation and campus tour" << endl;
		cout << "2. Search facilities" << endl;
		cout << "3. Recommend a place" << endl;
		cout << "4. Book a facility" << endl;
		cout << "5. Events" << endl;
		cout << "6. Requests" << endl;
		cout << "7. My dashboard" << endl;
		cout << "0. Logout" << endl;

		choice = Utils::readInt("Enter choice: ", 0, 7);

		if (choice == 1)
		{
			navigationMenu();
		}
		else if (choice == 2)
		{
			facilityMenu();
		}
		else if (choice == 3)
		{
			recommendMenu(s);
		}
		else if (choice == 4)
		{
			bookingMenu(s);
		}
		else if (choice == 5)
		{
			eventMenu(s);
		}
		else if (choice == 6)
		{
			requestMenu(s);
		}
		else if (choice == 7)
		{
			dashboard(s);
		}

	} while (choice != 0);
}

// Admin main menu loop (facilities, events, requests, 0 = logout)
void CampusApp::adminMenu(Admin* a)
{
	int choice;

	do
	{
		Utils::printHeader("Admin Menu");
		a->display();
		cout << "1. Facilities" << endl;
		cout << "2. Events" << endl;
		cout << "3. Requests" << endl;
		cout << "0. Logout" << endl;

		choice = Utils::readInt("Enter choice: ", 0, 3);

		if (choice == 1)
		{
			adminFacilityMenu();
		}
		else if (choice == 2)
		{
			adminEventMenu();
		}
		else if (choice == 3)
		{
			adminRequestMenu();
		}

	} while (choice != 0);
}

// Upcoming / this week / by date / register / my events
void CampusApp::eventMenu(Student* s)
{
	int choice;

	do
	{
		Utils::printHeader("Events");
		cout << "1. Upcoming events" << endl;
		cout << "2. Events this week" << endl;
		cout << "3. Events on a date" << endl;
		cout << "4. Register for an event" << endl;
		cout << "5. My events" << endl;
		cout << "0. Back" << endl;

		choice = Utils::readInt("Enter choice: ", 0, 5);

		if (choice == 1)
		{
			events.showUpcoming(Utils::nowDateTime(), 10, graph);
			Utils::pause();
		}
		else if (choice == 2)
		{
			events.showThisWeek(Utils::nowDateTime(), graph);
			Utils::pause();
		}
		else if (choice == 3)
		{
			int date = Utils::readInt("Date (YYYYMMDD): ", 20000101, 20991231);
			events.showOnDate(date, graph);
			Utils::pause();
		}
		else if (choice == 4)
		{
			events.showUpcoming(Utils::nowDateTime(), 10, graph);

			int id = Utils::readInt("Event ID to register (0 = cancel): ", 0, 999999);

			if (id != 0)
			{
				int result = events.registerStudent(id, s->getId(), "event_registrations.txt");

				if (result == 0)
				{
					cout << "Registered successfully." << endl;
				}
				else if (result == -1)
				{
					cout << "No such event." << endl;
				}
				else if (result == -2)
				{
					cout << "This event is already over." << endl;
				}
				else if (result == -3)
				{
					cout << "Sorry, this event is full." << endl;
				}
				else
				{
					cout << "You are already registered for this event." << endl;
				}
			}
		}
		else if (choice == 5)
		{
			Event* mine[MAX_EVENTS];
			int n = events.myEvents(s->getId(), mine, MAX_EVENTS);

			if (n == 0)
			{
				cout << "You have not registered for any event." << endl;
			}

			for (int i = 0; i < n; i++)
			{
				mine[i]->display(graph);
				cout << endl;
			}
			Utils::pause();
		}

	} while (choice != 0);
}

// Add event / cancel event / show all
void CampusApp::adminEventMenu()
{
	int choice;

	do
	{
		Utils::printHeader("Admin - Events");
		cout << "1. Add event" << endl;
		cout << "2. Cancel event" << endl;
		cout << "3. Show all events" << endl;
		cout << "0. Back" << endl;

		choice = Utils::readInt("Enter choice: ", 0, 3);

		if (choice == 1)
		{
			string title = Utils::readLine("Title: ");
			string organizer = Utils::readLine("Organizer: ");
			string category = Utils::toUpper(Utils::readLine("Category (e.g. SPORTS, CAREER): "));

			int date = Utils::readInt("Date (YYYYMMDD): ", 20000101, 20991231);

			// a real calendar date comes back unchanged from addDays
			while (Utils::addDays(date, 0) != date)
			{
				cout << "That date does not exist." << endl;
				date = Utils::readInt("Date (YYYYMMDD): ", 20000101, 20991231);
			}

			int minutes = Utils::timeToMinutes(Utils::readLine("Time (HH:MM): "));

			while (minutes == -1)
			{
				cout << "Time must look like 14:30" << endl;
				minutes = Utils::timeToMinutes(Utils::readLine("Time (HH:MM): "));
			}

			long long dateTime = (long long)date * 10000 + (minutes / 60) * 100 + minutes % 60;

			int locationId = askLocation("Event location: ");
			int capacity = Utils::readInt("Capacity: ", 1, 100000);

			int id = events.addEvent(title, organizer, category, dateTime, locationId, capacity, graph);

			if (id == -1)
			{
				cout << "Event not added (the date must be in the future)." << endl;
			}
			else
			{
				cout << "Event added with ID " << id << endl;
			}
		}
		else if (choice == 2)
		{
			int id = Utils::readInt("Event ID to cancel (0 = back): ", 0, 999999);

			if (id != 0)
			{
				if (events.cancelEvent(id))
				{
					cout << "Event cancelled." << endl;
				}
				else
				{
					cout << "No such event." << endl;
				}
			}
		}
		else if (choice == 3)
		{
			// every event in date order
			events.showUpcoming(0, MAX_EVENTS, graph);
			Utils::pause();
		}

	} while (choice != 0);
}

// One screen: my bookings + my events + my requests
void CampusApp::dashboard(Student* s)
{
	Utils::printHeader("My Dashboard");
	s->display();

	cout << endl << "--- My bookings ---" << endl;
	string lines[20];
	int n = bookings.myBookings(s->getId(), lines, 20);

	if (n == 0)
	{
		cout << "No bookings." << endl;
	}

	for (int i = 0; i < n; i++)
	{
		cout << lines[i] << endl;
	}

	cout << endl << "--- My events ---" << endl;
	Event* mine[MAX_EVENTS];
	n = events.myEvents(s->getId(), mine, MAX_EVENTS);

	if (n == 0)
	{
		cout << "No registered events." << endl;
	}

	for (int i = 0; i < n; i++)
	{
		mine[i]->display(graph);
	}

	cout << endl << "--- My requests ---" << endl;
	Request* reqs[50];
	n = requests.myRequests(s->getId(), reqs, 50);

	if (n == 0)
	{
		cout << "No requests." << endl;
	}

	for (int i = 0; i < n; i++)
	{
		reqs[i]->display(graph);
	}

	Utils::pause();
}

// loadAll, then loop: loginScreen -> studentMenu / adminMenu
// by user->getRole(), until Exit. Then saveAll
void CampusApp::run()
{
	if (!loadAll())
	{
		cout << "A required file is missing. Closing." << endl;
		return;
	}

	while (running)
	{
		User* u = loginScreen();

		if (u != nullptr)
		{
			if (u->getRole() == "STUDENT")
			{
				studentMenu(dynamic_cast<Student*>(u));
			}
			else
			{
				adminMenu(dynamic_cast<Admin*>(u));
			}
		}
	}

	saveAll();
	cout << "Goodbye!" << endl;
}
