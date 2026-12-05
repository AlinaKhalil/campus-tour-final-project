#include <iostream>
#include "campusapp.h"
#include "utils.h"
using namespace std;

int CampusApp::askLocation(const string& prompt)
{
    graph.displayAllLocations();

    while (true)
    {
        string text = Utils::readLine(prompt);
        int id = graph.getLocationId(text);

        if (id != -1)
            return id;

        cout << "Place not found. Type a code (like LIB) or a name (like Library)." << endl;
    }
}

void CampusApp::navigateTo(int src, int dest)
{
    int path[MAX_LOC];
    int pathLen = 0;

    if (graph.bfsShortestPath(src, dest, path, pathLen))
        graph.printPath(path, pathLen);
    else
        cout << "No route found" << endl;
}

void CampusApp::navigationMenu()
{
    int choice;

    do
    {
        Utils::printHeader("Navigation");
        cout << "1. Route from A to B" << endl;
        cout << "2. Campus tour" << endl;
        cout << "0. Back" << endl;

        choice = Utils::readInt("Enter choice: ", 0, 2);

        if (choice == 1)
        {
            int from = askLocation("From (code or name): ");
            int to = askLocation("To (code or name): ");
            navigateTo(from, to);
            Utils::pause();
        }
        else if (choice == 2)
        {
            int start = askLocation("Start the tour at (code or name): ");
            int order[MAX_LOC];
            int count = 0;

            graph.campusTour(start, order, count);

            for (int i = 0; i < count; i++)
                cout << (i + 1) << ". " << graph.getLocationName(order[i]) << endl;

            Utils::pause();
        }

    } while (choice != 0);
}

void CampusApp::facilityMenu()
{
    int choice;

    do
    {
        Utils::printHeader("Search Facilities");
        cout << "1. Search by name" << endl;
        cout << "2. Search by tag (like QUIET_STUDY, WIFI, FOOD)" << endl;
        cout << "3. Search by ID (like LIB-MAIN)" << endl;
        cout << "0. Back" << endl;

        choice = Utils::readInt("Enter choice: ", 0, 3);

        if (choice != 0)
        {
            Facility* found[MAX_FAC];
            int n = 0;

            if (choice == 1)
            {
                n = facilities.searchByName(Utils::readLine("Name contains: "), found, MAX_FAC);
            }
            else if (choice == 2)
            {
                n = facilities.getByTag(Utils::toUpper(Utils::readLine("Tag: ")), found, MAX_FAC);
            }
            else
            {
                Facility* f = facilities.findById(Utils::toUpper(Utils::readLine("Facility ID: ")));

                if (f != nullptr)
                {
                    found[0] = f;
                    n = 1;
                }
            }

            if (n == 0)
            {
                cout << "No facility found." << endl;
            }
            else
            {
                facilities.displayList(found, n, Utils::nowMinutesOfDay(), graph);

                if (Utils::readYesNo("Navigate to one of them? (y/n): "))
                {
                    int pick = Utils::readInt("Which number: ", 1, n);
                    int here = askLocation("Where are you now? ");
                    navigateTo(here, found[pick - 1]->getLocationId());
                }
            }

            Utils::pause();
        }

    } while (choice != 0);
}

void CampusApp::adminFacilityMenu()
{
    int choice;

    do
    {
        Utils::printHeader("Admin - Facilities");
        cout << "1. Add facility" << endl;
        cout << "2. Update occupancy" << endl;
        cout << "3. Remove facility" << endl;
        cout << "4. Show all facilities" << endl;
        cout << "0. Back" << endl;

        choice = Utils::readInt("Enter choice: ", 0, 4);

        if (choice == 1)
        {
            string id = Utils::toUpper(Utils::readLine("Facility ID (like LAB-NEW): "));
            string name = Utils::readLine("Name: ");
            string category = Utils::toUpper(Utils::readLine("Category (like LAB): "));
            int locationId = askLocation("Location (code or name): ");
            int capacity = Utils::readInt("Capacity: ", 1, 10000);

            int openMin = Utils::timeToMinutes(Utils::readLine("Opens at (HH:MM): "));
            while (openMin == -1)
            {
                cout << "Time must look like 08:30" << endl;
                openMin = Utils::timeToMinutes(Utils::readLine("Opens at (HH:MM): "));
            }

            int closeMin = Utils::timeToMinutes(Utils::readLine("Closes at (HH:MM): "));
            while (closeMin == -1 || closeMin <= openMin)
            {
                cout << "Time must look like 17:00 and be after the opening time" << endl;
                closeMin = Utils::timeToMinutes(Utils::readLine("Closes at (HH:MM): "));
            }

            bool bookable = Utils::readYesNo("Can students book it? (y/n): ");
            string contact = Utils::readLine("Contact: ");
            string tagText = Utils::toUpper(Utils::readLine("Tags separated by commas (or - for none): "));

            Facility* f = new Facility(id, name, category, locationId, capacity, 0, openMin, closeMin, bookable, contact);

            if (tagText != "-")
            {
                string tagParts[MAX_TAGS];
                int tagTotal = Utils::split(tagText, ',', tagParts, MAX_TAGS);

                for (int i = 0; i < tagTotal; i++)
                {
                    string tag = Utils::trim(tagParts[i]);

                    if (tag != "")
                        f->addTag(tag);
                }
            }

            if (facilities.addFacility(f))
            {
                facilities.saveFacilities("facilities.txt");
                cout << "Facility added." << endl;
            }
            else
            {
                delete f;
                cout << "A facility with this ID already exists." << endl;
            }
        }
        else if (choice == 2)
        {
            string id = Utils::toUpper(Utils::readLine("Facility ID: "));
            Facility* f = facilities.findById(id);

            if (f == nullptr)
            {
                cout << "Facility not found." << endl;
            }
            else
            {
                int value = Utils::readInt("People inside now: ", 0, 100000);
                facilities.updateOccupancy(id, value);
                facilities.saveFacilities("facilities.txt");
                cout << f->getName() << " is now " << f->occupancyPercent() << "% full." << endl;
            }
        }
        else if (choice == 3)
        {
            string id = Utils::toUpper(Utils::readLine("Facility ID to remove: "));

            if (facilities.findById(id) == nullptr)
            {
                cout << "Facility not found." << endl;
            }
            else if (Utils::readYesNo("Really remove it? (y/n): "))
            {
                facilities.removeFacility(id);
                facilities.saveFacilities("facilities.txt");
                cout << "Facility removed." << endl;
            }
        }
        else if (choice == 4)
        {
            Facility* all[MAX_FAC];
            int n = facilities.searchByName("", all, MAX_FAC);
            facilities.displayList(all, n, Utils::nowMinutesOfDay(), graph);
            Utils::pause();
        }

    } while (choice != 0);
}

void CampusApp::recommendMenu(Student* s)
{
    Utils::printHeader("Recommend a Place");

    int here = askLocation("Where are you now? ");
    string need = Utils::readLine("What do you need? (like: quiet place for my quiz) ");

    Recommendation recs[3];
    int n = recommender.recommend(here, need, recs, 3);

    if (n == 0)
    {
        cout << "No open place with space matches that. Try words like study, food, prayer, wifi, gym." << endl;
        Utils::pause();
        return;
    }

    for (int i = 0; i < n; i++)
        cout << (i + 1) << ". " << recommender.explain(recs[i]) << endl;

    if (Utils::readYesNo("Go to one of them? (y/n): "))
    {
        int pick = Utils::readInt("Which number: ", 1, n);
        Facility* chosen = recs[pick - 1].facility;

        recommender.logQuery("recommend_log.txt", s->getId(), need, chosen->getId());
        navigateTo(here, chosen->getLocationId());
    }

    Utils::pause();
}

void CampusApp::bookingMenu(Student* s)
{
    Facility* list[MAX_FAC];
    int n = facilities.getBookable(list, MAX_FAC);

    if (n == 0)
    {
        cout << "Nothing can be booked right now." << endl;
        return;
    }

    Utils::printHeader("Booking");
    facilities.displayList(list, n, Utils::nowMinutesOfDay(), graph);

    string facId = list[Utils::readInt("Which number: ", 1, n) - 1]->getId();
    int date = Utils::readInt("Date (YYYYMMDD): ", 20000101, 20991231);

    int choice;

    do
    {
        bookings.showSlots(facId, date);
        cout << "1. Book a slot" << endl;
        cout << "2. Cancel my booking" << endl;
        cout << "3. Show my bookings" << endl;
        cout << "0. Back" << endl;

        choice = Utils::readInt("Enter choice: ", 0, 3);

        if (choice == 1)
        {
            int slot = Utils::readInt("Slot number (1-6): ", 1, 6);
            int result = bookings.bookSlot(facId, date, slot, s->getId());

            if (result == 0)
                cout << "Booked! The slot is yours." << endl;
            else if (result > 0)
                cout << "That slot is taken. You are number " << result << " on the waitlist." << endl;
            else if (result == -2)
                cout << "You already booked or are waiting for this slot." << endl;
            else
                cout << "Invalid date or slot (the date cannot be in the past)." << endl;

            bookings.saveBookings("bookings.txt");
        }
        else if (choice == 2)
        {
            int slot = Utils::readInt("Slot number (1-6): ", 1, 6);
            int result = bookings.cancelBooking(facId, date, slot, s->getId());

            if (result == 1)
                cout << "Cancelled. The next student on the waitlist got the slot." << endl;
            else if (result == 0)
                cout << "Cancelled." << endl;
            else
                cout << "You have no booking for that slot." << endl;

            bookings.saveBookings("bookings.txt");
        }
        else if (choice == 3)
        {
            string lines[20];
            int count = bookings.myBookings(s->getId(), lines, 20);

            if (count == 0)
                cout << "You have no bookings." << endl;

            for (int i = 0; i < count; i++)
                cout << lines[i] << endl;
        }

    } while (choice != 0);
}

void CampusApp::requestMenu(Student* s)
{
    string categories[7] = { "HOSTEL_MAINTENANCE", "LAB_PC_FAULT", "WIFI", "CLASSROOM_AC",
                             "TRANSPORT", "CAFETERIA", "OTHER" };
    int choice;

    do
    {
        Utils::printHeader("Requests");
        cout << "1. Submit a request" << endl;
        cout << "2. Track a request" << endl;
        cout << "3. My requests" << endl;
        cout << "0. Back" << endl;

        choice = Utils::readInt("Enter choice: ", 0, 3);

        if (choice == 1)
        {
            for (int i = 0; i < 7; i++)
                cout << (i + 1) << ". " << categories[i] << endl;

            string category = categories[Utils::readInt("Category number: ", 1, 7) - 1];
            int locationId = askLocation("Where is the problem? (code or name): ");
            string description = Utils::readLine("Describe the problem: ");
            bool urgent = Utils::readYesNo("Is it urgent? (y/n): ");

            int id = requests.submitRequest(s->getId(), category, locationId, description, urgent, Utils::nowDateTime());

            if (id == -1)
                cout << "Could not submit the request." << endl;
            else
                cout << "Request #" << id << " submitted. Your place in the queue: " << requests.queuePosition(id) << endl;
        }
        else if (choice == 2)
        {
            int id = Utils::readInt("Request number: ", 1, 999999);
            Request* r = requests.trackRequest(id);

            if (r == nullptr)
            {
                cout << "No request with that number." << endl;
            }
            else
            {
                r->display(graph);

                if (requests.queuePosition(id) > 0)
                    cout << "Your place in the queue: " << requests.queuePosition(id) << endl;
            }
        }
        else if (choice == 3)
        {
            Request* mine[MAX_REQ];
            int n = requests.myRequests(s->getId(), mine, MAX_REQ);

            if (n == 0)
                cout << "You have not submitted any request." << endl;

            for (int i = 0; i < n; i++)
            {
                mine[i]->display(graph);

                if (requests.queuePosition(mine[i]->getId()) > 0)
                    cout << "   Place in the queue: " << requests.queuePosition(mine[i]->getId()) << endl;
            }
        }

    } while (choice != 0);
}

void CampusApp::adminRequestMenu()
{
    string statuses[3] = { "IN_PROGRESS", "RESOLVED", "REJECTED" };
    int choice;

    do
    {
        Utils::printHeader("Admin - Requests");
        cout << "1. View the queue" << endl;
        cout << "2. Process the next request" << endl;
        cout << "3. Pending count" << endl;
        cout << "0. Back" << endl;

        choice = Utils::readInt("Enter choice: ", 0, 3);

        if (choice == 1)
        {
            requests.displayQueue(graph);
        }
        else if (choice == 2)
        {
            Request* next = requests.peekNext();

            if (next == nullptr)
            {
                cout << "No pending requests." << endl;
            }
            else
            {
                next->display(graph);
                cout << "1. In progress" << endl;
                cout << "2. Resolved" << endl;
                cout << "3. Rejected" << endl;

                int status = Utils::readInt("New status: ", 1, 3);
                string remark = Utils::readLine("Remark for the student: ");

                Request* done = requests.processNext(statuses[status - 1], remark, Utils::nowDateTime());
                cout << "Request #" << done->getId() << " is now " << done->getStatus() << "." << endl;
            }
        }
        else if (choice == 3)
        {
            cout << "Pending requests: " << requests.pendingCount() << endl;
        }

    } while (choice != 0);
}
