#pragma once
#include <string>
#include "user.h"
#include "hashtable.h"
using namespace std;

const int MAX_USERS = 500;

class UserManager
{
private:
	HashTable<User> users;   // roll / admin id -> User* (Student or Admin)

	// Factory: field 4 == "STUDENT" -> new Student,
	// "ADMIN" -> new Admin, else nullptr
	static User* parseUserLine(const string& line);

public:
	// Reads users.txt into the hash table. Returns count, -1 if missing
	int loadUsers(const string& file);

	// Writes u->toFileLine() for every user (virtual call)
	bool saveUsers(const string& file) const;

	// users.search(id) + checkPassword. Returns User* or nullptr. O(1)
	User* login(const string& id, const string& password) const;

	// Checks roll format, batch matches roll ("23F" -> 2023),
	// not already registered, password >= 6 chars, then inserts + saves.
	// 0 ok, -1 invalid roll, -2 already exists, -3 weak password
	int registerStudent(const string& roll, const string& name,
		const string& program, int batch,
		bool hostelite, const string& password);

	// users.search(id)
	User* findUser(const string& id) const;
};
