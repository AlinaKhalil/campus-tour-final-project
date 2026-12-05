#define _CRT_SECURE_NO_WARNINGS
#include "utils.h"
#include <ctime>
#include <cstdlib>
#include <cctype>

// h = 5381; for each char: h = h*33 + c (32-bit unsigned)
unsigned int Utils::djb2(const string& s)
{
	unsigned int h = 5381;

	for (int i = 0; i < (int)s.length(); i++)
	{
		h = h * 33 + (unsigned char)s[i];
	}

	return h;
}

// Cuts line at every delim into parts[]. Returns number of parts
int Utils::split(const string& line, char delim, string parts[], int maxParts)
{
	int n = 0;
	string current = "";

	for (int i = 0; i < (int)line.length(); i++)
	{
		if (line[i] == delim)
		{
			if (n < maxParts)
			{
				parts[n] = current;
				n++;
			}
			current = "";
		}
		else
		{
			current = current + line[i];
		}
	}

	// last part (after the final delimiter)
	if (n < maxParts)
	{
		parts[n] = current;
		n++;
	}

	return n;
}

// Removes spaces/tabs/\r from both ends
string Utils::trim(const string& s)
{
	int start = 0;
	int end = (int)s.length() - 1;

	while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
	{
		start++;
	}

	while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n'))
	{
		end--;
	}

	return s.substr(start, end - start + 1);
}

string Utils::toLower(const string& s)
{
	string r = s;

	for (int i = 0; i < (int)r.length(); i++)
	{
		r[i] = tolower((unsigned char)r[i]);
	}

	return r;
}

string Utils::toUpper(const string& s)
{
	string r = s;

	for (int i = 0; i < (int)r.length(); i++)
	{
		r[i] = toupper((unsigned char)r[i]);
	}

	return r;
}

// Text -> number; returns def instead of crashing on bad text
long long Utils::toLL(const string& s, long long def)
{
	string t = trim(s);

	if (t.empty())
	{
		return def;
	}

	int i = 0;
	bool negative = false;

	if (t[0] == '-' || t[0] == '+')
	{
		negative = (t[0] == '-');
		i = 1;
	}

	if (i >= (int)t.length())
	{
		return def;
	}

	long long value = 0;

	for (; i < (int)t.length(); i++)
	{
		if (t[i] < '0' || t[i] > '9' || value > 100000000000000000LL)
		{
			return def;
		}
		value = value * 10 + (t[i] - '0');
	}

	if (negative)
	{
		value = -value;
	}

	return value;
}

int Utils::toInt(const string& s, int def)
{
	long long v = toLL(s, def);

	if (v > 2147483647LL || v < -2147483647LL)
	{
		return def;
	}

	return (int)v;
}

// Current time as YYYYMMDDHHMM, e.g. 202611211445
long long Utils::nowDateTime()
{
	time_t now = time(0);
	tm* t = localtime(&now);

	long long dt = (t->tm_year + 1900);
	dt = dt * 100 + (t->tm_mon + 1);
	dt = dt * 100 + t->tm_mday;
	dt = dt * 100 + t->tm_hour;
	dt = dt * 100 + t->tm_min;

	return dt;
}

// Current date YYYYMMDD
int Utils::todayDate()
{
	return (int)(nowDateTime() / 10000);
}

// Current time as minutes since midnight (14:30 -> 870)
int Utils::nowMinutesOfDay()
{
	int hhmm = (int)(nowDateTime() % 10000);
	return (hhmm / 100) * 60 + hhmm % 100;
}

// Date + days, handles month/year change (uses mktime)
int Utils::addDays(int yyyymmdd, int days)
{
	tm t = tm();
	t.tm_year = yyyymmdd / 10000 - 1900;
	t.tm_mon = (yyyymmdd / 100) % 100 - 1;
	t.tm_mday = yyyymmdd % 100 + days;
	t.tm_hour = 12;

	mktime(&t);

	return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
}

// "08:30" -> 510
int Utils::timeToMinutes(const string& hhmm)
{
	string t = trim(hhmm);
	int colon = (int)t.find(':');

	if (colon == (int)string::npos)
	{
		return -1;
	}

	int h = toInt(t.substr(0, colon), -1);
	int m = toInt(t.substr(colon + 1), -1);

	if (h < 0 || h > 23 || m < 0 || m > 59)
	{
		return -1;
	}

	return h * 60 + m;
}

// 510 -> "08:30"
string Utils::minutesToTime(int minutes)
{
	int h = minutes / 60;
	int m = minutes % 60;

	string result = "";

	if (h < 10)
	{
		result = result + "0";
	}
	result = result + to_string(h) + ":";

	if (m < 10)
	{
		result = result + "0";
	}
	result = result + to_string(m);

	return result;
}

// 202611251400 -> "25 Nov 2026, 14:00"
string Utils::formatDateTime(long long dt)
{
	string months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

	int minutes = (int)((dt / 100) % 100) * 60 + (int)(dt % 100);
	int day = (int)((dt / 10000) % 100);
	int month = (int)((dt / 1000000) % 100);
	int year = (int)(dt / 100000000);

	string result = "";

	if (day < 10)
	{
		result = result + "0";
	}

	if (month < 1 || month > 12)
	{
		month = 1;
	}

	result = result + to_string(day) + " " + months[month - 1] + " " + to_string(year) + ", " + minutesToTime(minutes);

	return result;
}

// True only for format like "23F-3041"
bool Utils::isValidRollNo(const string& roll)
{
	if (roll.length() != 8)
	{
		return false;
	}

	if (!isdigit((unsigned char)roll[0]) || !isdigit((unsigned char)roll[1]))
	{
		return false;
	}

	if (!isalpha((unsigned char)roll[2]) || roll[3] != '-')
	{
		return false;
	}

	for (int i = 4; i < 8; i++)
	{
		if (!isdigit((unsigned char)roll[i]))
		{
			return false;
		}
	}

	return true;
}

// Reads a full line, removes '|', trims, repeats if empty
string Utils::readLine(const string& prompt)
{
	string line;

	while (true)
	{
		cout << prompt;

		if (!getline(cin, line))
		{
			// input closed (Ctrl+Z / Ctrl+D) - stop instead of looping forever
			cout << endl;
			exit(0);
		}

		string clean = "";

		for (int i = 0; i < (int)line.length(); i++)
		{
			if (line[i] != '|')
			{
				clean = clean + line[i];
			}
		}

		clean = trim(clean);

		if (!clean.empty())
		{
			return clean;
		}
	}
}

// Keeps asking until the user types an int between lo and hi
int Utils::readInt(const string& prompt, int lo, int hi)
{
	while (true)
	{
		string line = readLine(prompt);
		int value = toInt(line, lo - 1);

		if (value >= lo && value <= hi)
		{
			return value;
		}

		cout << "Please enter a number between " << lo << " and " << hi << "." << endl;
	}
}

// Accepts y/Y/n/N only
bool Utils::readYesNo(const string& prompt)
{
	while (true)
	{
		string line = readLine(prompt);

		if (line == "y" || line == "Y")
		{
			return true;
		}
		if (line == "n" || line == "N")
		{
			return false;
		}

		cout << "Please type y or n." << endl;
	}
}

void Utils::printHeader(const string& title)
{
	cout << endl;
	cout << "========================================" << endl;
	cout << "  " << title << endl;
	cout << "========================================" << endl;
}

// "Press Enter to continue..."
void Utils::pause()
{
	string line;
	cout << "Press Enter to continue...";
	getline(cin, line);
}
