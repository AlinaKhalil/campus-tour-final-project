#pragma once
#include <string>
using namespace std;

class User                              // abstract base class
{
protected:
	string id;                   // "23F-3041" or "ADM-IT01"
	string name;
	unsigned int passwordHash;   // djb2 of the password, never plain text

public:
	User(string id, string name, unsigned int hash)
		: id(id), name(name), passwordHash(hash) {}

	// Virtual so deleting a User* also runs Student/Admin destructor
	virtual ~User() {}

	// djb2(plain) == passwordHash
	bool checkPassword(const string& plain) const;

	// passwordHash = djb2(plain)
	void setPassword(const string& plain);

	string getId() const { return id; }
	string getName() const { return name; }

	// Pure virtual -> every child must write its own version
	virtual string getRole() const = 0;        // "STUDENT" / "ADMIN"
	virtual void display() const = 0;         // prints profile line
	virtual string toFileLine() const = 0;    // line for users.txt
};

class Student : public User
{
private:
	string program;           // BSCS, BSSE, BSAI, BSEE, BBA
	int batchYear;            // 2023
	bool hostelite;

public:
	Student(string id, string name, unsigned int hash,
		string program, int batchYear, bool hostelite)
		: User(id, name, hash), program(program),
		batchYear(batchYear), hostelite(hostelite) {}

	string getRole() const override { return "STUDENT"; }

	// "Ali Raza (23F-3041) | BSCS | Batch 2023 | Hostelite"
	void display() const override;

	// "id|name|hash|STUDENT|program|batch|Y/N"
	string toFileLine() const override;

	bool isHostelite() const { return hostelite; }

	string getProgram() const { return program; }
};

class Admin : public User
{
private:
	string office;            // "IT Office", "Hostel Office" ...

public:
	Admin(string id, string name, unsigned int hash, string office)
		: User(id, name, hash), office(office) {}

	string getRole() const override { return "ADMIN"; }

	// "Usman Tariq (ADM-IT01) | IT Office"
	void display() const override;

	// "id|name|hash|ADMIN|office"
	string toFileLine() const override;

	string getOffice() const { return office; }
};
