#include <iostream>
#include "user.h"
#include "utils.h"
using namespace std;

// djb2(plain) == passwordHash
bool User::checkPassword(const string& plain) const
{
	return Utils::djb2(plain) == passwordHash;
}

// passwordHash = djb2(plain)
void User::setPassword(const string& plain)
{
	passwordHash = Utils::djb2(plain);
}

// "Ali Raza (23F-3041) | BSCS | Batch 2023 | Hostelite"
void Student::display() const
{
	cout << name << " (" << id << ") | " << program << " | Batch " << batchYear << " | ";

	if (hostelite)
	{
		cout << "Hostelite" << endl;
	}
	else
	{
		cout << "Day Scholar" << endl;
	}
}

// "id|name|hash|STUDENT|program|batch|Y/N"
string Student::toFileLine() const
{
	string yn = "N";

	if (hostelite)
	{
		yn = "Y";
	}

	return id + "|" + name + "|" + to_string(passwordHash) + "|STUDENT|" +
		program + "|" + to_string(batchYear) + "|" + yn;
}

// "Usman Tariq (ADM-IT01) | IT Office"
void Admin::display() const
{
	cout << name << " (" << id << ") | " << office << endl;
}

// "id|name|hash|ADMIN|office"
string Admin::toFileLine() const
{
	return id + "|" + name + "|" + to_string(passwordHash) + "|ADMIN|" + office;
}
