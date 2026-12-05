// Web page bridge: a tiny server that lets CampusAI.html talk to the real C++ classes.
// Windows: link with ws2_32  (g++ ... -lws2_32).  Visual Studio links it automatically.
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <cstdlib>
#ifdef _WIN32
	#define WIN32_LEAN_AND_MEAN
	#include <winsock2.h>
	#ifdef _MSC_VER
		#pragma comment(lib, "ws2_32.lib")
	#endif
	typedef SOCKET sock_t;
	#define BAD_SOCK INVALID_SOCKET
#else
	#include <sys/socket.h>
	#include <netinet/in.h>
	#include <arpa/inet.h>
	#include <unistd.h>
	#include <csignal>
	typedef int sock_t;
	#define BAD_SOCK (-1)
	#define closesocket close
#endif
#include "campusapp.h"
#include "utils.h"
using namespace std;

// ---------- small helpers ----------

// "%41" -> 'A', '+' -> ' '
static string urlDecode(const string& s)
{
	string r = "";

	for (int i = 0; i < (int)s.length(); i++)
	{
		if (s[i] == '%' && i + 2 < (int)s.length())
		{
			string hex = s.substr(i + 1, 2);
			r = r + (char)strtol(hex.c_str(), nullptr, 16);
			i = i + 2;
		}
		else if (s[i] == '+')
		{
			r = r + ' ';
		}
		else
		{
			r = r + s[i];
		}
	}

	return r;
}

// value of key in "a=1&b=2" (empty if missing)
static string param(const string& query, const string& key)
{
	string parts[40];
	int n = Utils::split(query, '&', parts, 40);

	for (int i = 0; i < n; i++)
	{
		int eq = (int)parts[i].find('=');

		if (eq != (int)string::npos && parts[i].substr(0, eq) == key)
		{
			return urlDecode(parts[i].substr(eq + 1));
		}
	}

	return "";
}

// text typed by the user: no '|' (file separator) and no line breaks
static string clean(const string& s)
{
	string r = "";

	for (int i = 0; i < (int)s.length(); i++)
	{
		if (s[i] != '|' && s[i] != '\n' && s[i] != '\r')
		{
			r = r + s[i];
		}
	}

	return Utils::trim(r);
}

// text -> "quoted json string"
static string js(const string& s)
{
	string r = "\"";

	for (int i = 0; i < (int)s.length(); i++)
	{
		char c = s[i];

		if (c == '"')
		{
			r = r + "\\\"";
		}
		else if (c == '\\')
		{
			r = r + "\\\\";
		}
		else if (c == '\n')
		{
			r = r + "\\n";
		}
		else if (c == '\r' || c == '\t')
		{
			r = r + " ";
		}
		else
		{
			r = r + c;
		}
	}

	return r + "\"";
}

// Some functions print with cout. These two catch that text.
static ostringstream captured;
static streambuf* oldBuffer = nullptr;

static void startCapture()
{
	captured.str("");
	captured.clear();
	oldBuffer = cout.rdbuf(captured.rdbuf());
}

static string stopCapture()
{
	cout.rdbuf(oldBuffer);
	return captured.str();
}

// "[1001] Title - date" lines -> event ids
static int idsFromText(const string& text, int ids[], int maxIds)
{
	string lines[2000];
	int n = Utils::split(text, '\n', lines, 2000);
	int count = 0;

	for (int i = 0; i < n && count < maxIds; i++)
	{
		if (lines[i].length() > 1 && lines[i][0] == '[')
		{
			ids[count] = Utils::toInt(lines[i].substr(1, lines[i].find(']') - 1), -1);
			count++;
		}
	}

	return count;
}

static string intList(const int a[], int n)
{
	string r = "[";

	for (int i = 0; i < n; i++)
	{
		if (i > 0)
		{
			r = r + ",";
		}
		r = r + to_string(a[i]);
	}

	return r + "]";
}

static string boolText(bool b)
{
	return b ? "true" : "false";
}

static string facilityJson(const Facility* f)
{
	return "{\"line\":" + js(f->toFileLine()) + ",\"open\":" + boolText(f->isOpenAt(Utils::nowMinutesOfDay())) +
		",\"pct\":" + to_string(f->occupancyPercent()) + "}";
}

// ---------- every web request ends up here ----------

string CampusApp::handleApi(const string& path, const string& query)
{
	int locCount = graph.getLocationCount();

	// ----- places and routes -----
	if (path == "locations")
	{
		string r = "{\"locations\":[";

		for (int i = 0; i < locCount; i++)
		{
			if (i > 0)
			{
				r = r + ",";
			}
			r = r + js(graph.getLocationName(i));
		}

		return r + "]}";
	}

	if (path == "route")
	{
		int from = Utils::toInt(param(query, "from"), -1);
		int to = Utils::toInt(param(query, "to"), -1);
		int stops[MAX_LOC];
		int len = 0;

		if (from < 0 || from >= locCount || to < 0 || to >= locCount || !graph.bfsShortestPath(from, to, stops, len))
		{
			return "{\"ok\":false}";
		}

		return "{\"ok\":true,\"path\":" + intList(stops, len) + ",\"metres\":" + to_string(graph.pathDistance(stops, len)) + "}";
	}

	if (path == "tour")
	{
		int start = Utils::toInt(param(query, "start"), -1);
		int order[MAX_LOC];
		int count = 0;

		if (start < 0 || start >= locCount)
		{
			return "{\"ok\":false}";
		}

		graph.campusTour(start, order, count);
		return "{\"ok\":true,\"order\":" + intList(order, count) + "}";
	}

	// ----- login and register -----
	if (path == "login")
	{
		User* u = users.login(Utils::toUpper(clean(param(query, "id"))), Utils::trim(param(query, "pw")));

		if (u == nullptr)
		{
			return "{\"ok\":false}";
		}

		startCapture();
		u->display();
		string profile = Utils::trim(stopCapture());

		return "{\"ok\":true,\"id\":" + js(u->getId()) + ",\"name\":" + js(u->getName()) + ",\"role\":" + js(u->getRole()) +
			",\"profile\":" + js(profile) + "}";
	}

	if (path == "register")
	{
		string name = clean(param(query, "name"));

		if (name.empty())
		{
			return "{\"code\":-4}";
		}

		int code = users.registerStudent(Utils::toUpper(clean(param(query, "roll"))), name, clean(param(query, "program")),
			Utils::toInt(param(query, "batch"), 0), param(query, "host") == "1", Utils::trim(param(query, "pw")));

		return "{\"code\":" + to_string(code) + "}";
	}

	// ----- facilities -----
	if (path == "facilities")
	{
		string mode = param(query, "mode");
		string q = clean(param(query, "q"));
		Facility* found[MAX_FAC];
		int n = 0;

		if (mode == "id")
		{
			Facility* f = facilities.findById(Utils::toUpper(q));

			if (f != nullptr)
			{
				found[n] = f;
				n++;
			}
		}
		else if (mode == "tag")
		{
			n = facilities.getByTag(Utils::toUpper(q), found, MAX_FAC);
		}
		else if (mode == "name")
		{
			n = facilities.searchByName(q, found, MAX_FAC);
		}
		else if (mode == "bookable")
		{
			n = facilities.getBookable(found, MAX_FAC);
		}
		else
		{
			n = facilities.searchByName("", found, MAX_FAC);   // every name contains ""
		}

		string r = "{\"items\":[";

		for (int i = 0; i < n; i++)
		{
			if (i > 0)
			{
				r = r + ",";
			}
			r = r + facilityJson(found[i]);
		}

		return r + "]}";
	}

	if (path == "recommend")
	{
		int loc = Utils::toInt(param(query, "loc"), -1);
		string need = clean(param(query, "need"));
		Recommendation recs[3];

		if (loc < 0 || loc >= locCount || need.empty())
		{
			return "{\"items\":[]}";
		}

		int n = recommender.recommend(loc, need, recs, 3);
		string r = "{\"items\":[";

		for (int i = 0; i < n; i++)
		{
			int stops[MAX_LOC];
			int len = 0;
			graph.bfsShortestPath(loc, recs[i].facility->getLocationId(), stops, len);

			if (i > 0)
			{
				r = r + ",";
			}
			r = r + "{\"fac\":" + js(recs[i].facility->getId()) + ",\"text\":" + js(recommender.explain(recs[i])) +
				",\"score\":" + to_string(recs[i].score) + ",\"matches\":" + to_string(recs[i].tagMatches) +
				",\"path\":" + intList(stops, len) + ",\"metres\":" + to_string(recs[i].metres) + "}";
		}

		return r + "]}";
	}

	if (path == "choose")
	{
		recommender.logQuery("recommend_log.txt", clean(param(query, "roll")), clean(param(query, "need")), clean(param(query, "fac")));
		return "{\"ok\":true}";
	}

	// ----- booking -----
	if (path == "slots")
	{
		string fac = clean(param(query, "fac"));

		if (facilities.findById(fac) == nullptr)
		{
			return "{\"ok\":false}";
		}

		startCapture();
		bookings.showSlots(fac, Utils::toInt(param(query, "date"), 0));
		return "{\"ok\":true,\"text\":" + js(stopCapture()) + "}";
	}

	if (path == "book" || path == "cancelbook")
	{
		string fac = clean(param(query, "fac"));
		int date = Utils::toInt(param(query, "date"), 0);
		int slot = Utils::toInt(param(query, "slot"), 0);
		string roll = clean(param(query, "roll"));
		int code;

		if (path == "book")
		{
			code = bookings.bookSlot(fac, date, slot, roll);
		}
		else
		{
			code = bookings.cancelBooking(fac, date, slot, roll);
		}

		bookings.saveBookings("bookings.txt");
		return "{\"code\":" + to_string(code) + "}";
	}

	if (path == "mybookings")
	{
		string lines[30];
		int n = bookings.myBookings(clean(param(query, "roll")), lines, 30);
		string r = "{\"lines\":[";

		for (int i = 0; i < n; i++)
		{
			if (i > 0)
			{
				r = r + ",";
			}
			r = r + js(lines[i]);
		}

		return r + "]}";
	}

	// ----- events -----
	if (path == "events")
	{
		string mode = param(query, "mode");
		string roll = clean(param(query, "roll"));
		long long nowDT = Utils::nowDateTime();
		int ids[MAX_EVENTS];
		int n = 0;

		if (mode == "mine")
		{
			Event* mine[MAX_EVENTS];
			n = events.myEvents(roll, mine, MAX_EVENTS);

			for (int i = 0; i < n; i++)
			{
				ids[i] = mine[i]->getId();
			}
		}
		else
		{
			startCapture();

			if (mode == "week")
			{
				events.showThisWeek(nowDT, graph);
			}
			else if (mode == "date")
			{
				events.showOnDate(Utils::toInt(param(query, "date"), 0), graph);
			}
			else if (mode == "all")
			{
				events.showUpcoming(0, MAX_EVENTS, graph);
			}
			else
			{
				events.showUpcoming(nowDT, 10, graph);
			}

			n = idsFromText(stopCapture(), ids, MAX_EVENTS);
		}

		string r = "{\"items\":[";

		for (int i = 0; i < n; i++)
		{
			Event* e = events.getById(ids[i]);

			if (e == nullptr)
			{
				continue;
			}

			if (r.length() > 10)
			{
				r = r + ",";
			}
			r = r + "{\"line\":" + js(e->toFileLine()) + ",\"registered\":" + boolText(events.isRegistered(ids[i], roll)) + "}";
		}

		return r + "]}";
	}

	if (path == "eventreg")
	{
		int code = events.registerStudent(Utils::toInt(param(query, "id"), -1), clean(param(query, "roll")), "event_registrations.txt");
		return "{\"code\":" + to_string(code) + "}";
	}

	// ----- requests -----
	if (path == "submitreq")
	{
		int id = requests.submitRequest(clean(param(query, "roll")), clean(param(query, "cat")), Utils::toInt(param(query, "loc"), 0),
			clean(param(query, "desc")), param(query, "urgent") == "1", Utils::nowDateTime());

		if (id == -1)
		{
			return "{\"id\":-1}";
		}

		return "{\"id\":" + to_string(id) + ",\"pos\":" + to_string(requests.queuePosition(id)) + "}";
	}

	if (path == "track")
	{
		int id = Utils::toInt(param(query, "id"), -1);
		Request* req = requests.trackRequest(id);

		if (req == nullptr)
		{
			return "{\"ok\":false}";
		}

		startCapture();
		req->display(graph);
		return "{\"ok\":true,\"text\":" + js(Utils::trim(stopCapture())) + ",\"status\":" + js(req->getStatus()) +
			",\"pos\":" + to_string(requests.queuePosition(id)) + "}";
	}

	if (path == "myreq")
	{
		Request* mine[MAX_REQ];
		int n = requests.myRequests(clean(param(query, "roll")), mine, MAX_REQ);
		string r = "{\"items\":[";

		for (int i = 0; i < n; i++)
		{
			startCapture();
			mine[i]->display(graph);

			if (i > 0)
			{
				r = r + ",";
			}
			r = r + "{\"id\":" + to_string(mine[i]->getId()) + ",\"status\":" + js(mine[i]->getStatus()) + ",\"text\":" +
				js(Utils::trim(stopCapture())) + ",\"pos\":" + to_string(requests.queuePosition(mine[i]->getId())) + "}";
		}

		return r + "]}";
	}

	// ----- admin only (the page sends by=<admin id>) -----
	User* admin = users.findUser(Utils::toUpper(clean(param(query, "by"))));

	if (admin == nullptr || admin->getRole() != "ADMIN")
	{
		return "{\"ok\":false,\"error\":\"admin only\"}";
	}

	if (path == "addevent")
	{
		int date = Utils::toInt(param(query, "date"), 0);
		int minutes = Utils::timeToMinutes(param(query, "time"));

		if (date < 20000101 || Utils::addDays(date, 0) != date || minutes < 0)
		{
			return "{\"id\":-1}";
		}

		long long dateTime = (long long)date * 10000 + (minutes / 60) * 100 + minutes % 60;
		int id = events.addEvent(clean(param(query, "title")), clean(param(query, "org")), Utils::toUpper(clean(param(query, "cat"))),
			dateTime, Utils::toInt(param(query, "loc"), -1), Utils::toInt(param(query, "cap"), 0), graph);

		return "{\"id\":" + to_string(id) + "}";
	}

	if (path == "cancelevent")
	{
		return "{\"ok\":" + boolText(events.cancelEvent(Utils::toInt(param(query, "id"), -1))) + "}";
	}

	if (path == "reqqueue")
	{
		startCapture();
		requests.displayQueue(graph);
		return "{\"ok\":true,\"text\":" + js(stopCapture()) + ",\"pending\":" + to_string(requests.pendingCount()) + "}";
	}

	if (path == "process")
	{
		string status = param(query, "status");

		if (status != "IN_PROGRESS" && status != "RESOLVED" && status != "REJECTED")
		{
			return "{\"ok\":false}";
		}

		string remark = clean(param(query, "remark"));

		if (remark.empty())
		{
			remark = "-";
		}

		Request* req = requests.processNext(status, remark, Utils::nowDateTime());

		if (req == nullptr)
		{
			return "{\"ok\":false}";
		}

		return "{\"ok\":true,\"id\":" + to_string(req->getId()) + ",\"status\":" + js(req->getStatus()) + "}";
	}

	if (path == "addfac")
	{
		int open = Utils::timeToMinutes(param(query, "open"));
		int close = Utils::timeToMinutes(param(query, "close"));
		int cap = Utils::toInt(param(query, "cap"), 0);
		string id = Utils::toUpper(clean(param(query, "id")));

		if (id.empty() || clean(param(query, "name")).empty() || open < 0 || close <= open || cap <= 0 ||
			Utils::toInt(param(query, "loc"), -1) < 0 || Utils::toInt(param(query, "loc"), -1) >= locCount)
		{
			return "{\"ok\":false}";
		}

		Facility* f = new Facility(id, clean(param(query, "name")), Utils::toUpper(clean(param(query, "cat"))), Utils::toInt(param(query, "loc"), 0),
			cap, 0, open, close, param(query, "book") == "1", clean(param(query, "contact")));

		string tags[MAX_TAGS];
		int tagCount = Utils::split(Utils::toUpper(clean(param(query, "tags"))), ',', tags, MAX_TAGS);

		for (int i = 0; i < tagCount; i++)
		{
			if (!Utils::trim(tags[i]).empty())
			{
				f->addTag(Utils::trim(tags[i]));
			}
		}

		if (!facilities.addFacility(f))
		{
			delete f;
			return "{\"ok\":false}";
		}

		facilities.saveFacilities("facilities.txt");
		return "{\"ok\":true}";
	}

	if (path == "setocc")
	{
		bool ok = facilities.updateOccupancy(clean(param(query, "id")), Utils::toInt(param(query, "v"), 0));
		facilities.saveFacilities("facilities.txt");
		return "{\"ok\":" + boolText(ok) + "}";
	}

	if (path == "rmfac")
	{
		bool ok = facilities.removeFacility(clean(param(query, "id")));
		facilities.saveFacilities("facilities.txt");
		return "{\"ok\":" + boolText(ok) + "}";
	}

	return "{\"ok\":false,\"error\":\"unknown request\"}";
}

// ---------- the tiny web server ----------

static void sendAll(sock_t client, const string& data)
{
	int sent = 0;

	while (sent < (int)data.length())
	{
		int n = (int)send(client, data.c_str() + sent, (int)data.length() - sent, 0);

		if (n <= 0)
		{
			return;
		}
		sent = sent + n;
	}
}

static void reply(sock_t client, const string& status, const string& type, const string& body)
{
	string head = "HTTP/1.1 " + status + "\r\nContent-Type: " + type + "\r\nContent-Length: " + to_string(body.length()) +
		"\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";

	sendAll(client, head + body);
}

void CampusApp::runWeb()
{
	if (!loadAll())
	{
		cout << "A required file is missing. Closing." << endl;
		return;
	}

#ifdef _WIN32
	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);
#else
	signal(SIGPIPE, SIG_IGN);
#endif

	sock_t server = socket(AF_INET, SOCK_STREAM, 0);

	int yes = 1;
	setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

	sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(8080);
	addr.sin_addr.s_addr = inet_addr("127.0.0.1");     // this computer only

	for (int i = 0; i < 8; i++)
	{
		addr.sin_zero[i] = 0;
	}

	if (server == BAD_SOCK || bind(server, (sockaddr*)&addr, sizeof(addr)) != 0 || listen(server, 10) != 0)
	{
		cout << "Could not start the web server (is port 8080 already in use?)." << endl;
		return;
	}

	cout << endl << "CampusAI is running at  http://localhost:8080" << endl;
	cout << "Keep this window open. Press Ctrl+C to stop." << endl;

#ifdef _WIN32
	system("start http://localhost:8080");
#endif

	while (true)
	{
		sock_t client = accept(server, nullptr, nullptr);

		if (client == BAD_SOCK)
		{
			continue;
		}

		// a browser that connects and says nothing must not freeze us
#ifdef _WIN32
		DWORD wait = 2000;
		setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof(wait));
#else
		timeval wait;
		wait.tv_sec = 2;
		wait.tv_usec = 0;
		setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof(wait));
#endif

		string request = "";
		char buffer[2048];

		while (request.find("\r\n\r\n") == string::npos && request.length() < 16000)
		{
			int n = (int)recv(client, buffer, sizeof(buffer), 0);

			if (n <= 0)
			{
				break;
			}
			request = request + string(buffer, n);
		}

		// first line: GET /api/login?id=1&pw=2 HTTP/1.1
		string firstLine = request.substr(0, request.find("\r\n"));
		string parts[3];
		int count = Utils::split(firstLine, ' ', parts, 3);

		if (count < 2 || parts[0] != "GET")
		{
			reply(client, "400 Bad Request", "text/plain", "Bad request");
		}
		else
		{
			string target = parts[1];
			int q = (int)target.find('?');
			string path = target.substr(0, q);
			string query = "";

			if (q != (int)string::npos)
			{
				query = target.substr(q + 1);
			}

			if (path == "/" || path == "/index.html")
			{
				ifstream page("CampusAI.html", ios::binary);

				if (!page)
				{
					reply(client, "404 Not Found", "text/plain", "CampusAI.html must be in the same folder as the program.");
				}
				else
				{
					ostringstream all;
					all << page.rdbuf();
					reply(client, "200 OK", "text/html; charset=utf-8", all.str());
				}
			}
			else if (path.substr(0, 5) == "/api/")
			{
				reply(client, "200 OK", "application/json; charset=utf-8", handleApi(path.substr(5), query));
			}
			else
			{
				reply(client, "404 Not Found", "text/plain", "Not found");
			}
		}

		closesocket(client);
	}
}
