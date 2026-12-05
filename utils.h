#pragma once
#include <iostream>
#include <string>
using namespace std;

class Utils
{
public:
	// ---------- Hashing ----------
	// h = 5381; for each char: h = h*33 + c (32-bit unsigned)
	// Used by HashTable and for storing passwords
	static unsigned int djb2(const string& s);

	// ---------- Text ----------
	// Cuts line at every delim into parts[]. Returns number of parts
	// "0|GATE|Main Gate" -> {"0", "GATE", "Main Gate"}
	static int split(const string& line, char delim, string parts[], int maxParts);

	// Removes spaces/tabs/\r from both ends
	static string trim(const string& s);

	static string toLower(const string& s);
	static string toUpper(const string& s);

	// Text -> number; returns def instead of crashing on bad text
	static int toInt(const string& s, int def = 0);
	static long long toLL(const string& s, long long def = 0);

	// ---------- Date / time ----------
	// Current time as YYYYMMDDHHMM, e.g. 202611211445
	static long long nowDateTime();

	// Current date YYYYMMDD
	static int todayDate();

	// Current time as minutes since midnight (14:30 -> 870)
	static int nowMinutesOfDay();

	// Date + days, handles month/year change (uses mktime)
	static int addDays(int yyyymmdd, int days);

	// "08:30" -> 510   and   510 -> "08:30"   (bad text -> -1)
	static int timeToMinutes(const string& hhmm);
	static string minutesToTime(int minutes);

	// 202611251400 -> "25 Nov 2026, 14:00"
	static string formatDateTime(long long dt);

	// ---------- Validation ----------
	// True only for format like "23F-3041"
	static bool isValidRollNo(const string& roll);

	// ---------- Safe input ----------
	// Keeps asking until the user types an int between lo and hi
	static int readInt(const string& prompt, int lo, int hi);

	// Reads a full line, removes '|', trims, repeats if empty
	static string readLine(const string& prompt);

	// Accepts y/Y/n/N only
	static bool readYesNo(const string& prompt);

	// ---------- Screen ----------
	static void printHeader(const string& title);
	static void pause();     // "Press Enter to continue..."
};
