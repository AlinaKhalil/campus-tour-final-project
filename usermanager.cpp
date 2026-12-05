#include <fstream>
#include "usermanager.h"
#include "utils.h"

// Factory: field 4 == "STUDENT" -> new Student,
// "ADMIN" -> new Admin, else nullptr
User* UserManager::parseUserLine(const string& line)
{
	string parts[10];
	int n = Utils::split(line, '|', parts, 10);

	if (n < 5)
	{
		return nullptr;
	}

	string id = parts[0];
	string name = parts[1];
	unsigned int hash = (unsigned int)Utils::toLL(parts[2]);

	if (parts[3] == "STUDENT" && n == 7)
	{
		return new Student(id, name, hash, parts[4], Utils::toInt(parts[5]), parts[6] == "Y");
	}
	else if (parts[3] == "ADMIN" && n == 5)
	{
		return new Admin(id, name, hash, parts[4]);
	}

	return nullptr;
}

// Reads users.txt into the hash table. Returns count, -1 if missing
int UserManager::loadUsers(const string& file)
{
	ifstream in(file.c_str());

	if (!in)
	{
		return -1;
	}

	string line;
	int count = 0;

	while (getline(in, line))
	{
		line = Utils::trim(line);

		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		User* u = parseUserLine(line);

		if (u == nullptr)
		{
			continue;
		}

		if (users.insert(u->getId(), u))
		{
			count++;
		}
		else
		{
			delete u;
		}
	}

	return count;
}

// Writes u->toFileLine() for every user (virtual call)
bool UserManager::saveUsers(const string& file) const
{
	ofstream out(file.c_str());

	if (!out)
	{
		return false;
	}

	User* all[MAX_USERS];
	int n = users.getAllValues(all, MAX_USERS);

	for (int i = 0; i < n; i++)
	{
		out << all[i]->toFileLine() << endl;
	}

	return true;
}

// users.search(id) + checkPassword. Returns User* or nullptr. O(1)
User* UserManager::login(const string& id, const string& password) const
{
	User* u = users.search(id);

	if (u != nullptr && u->checkPassword(password))
	{
		return u;
	}

	return nullptr;
}

// 0 ok, -1 invalid roll, -2 already exists, -3 weak password
int UserManager::registerStudent(const string& roll, const string& name,
	const string& program, int batch,
	bool hostelite, const string& password)
{
	// roll format and batch ("23F-3041" -> 2023)
	if (!Utils::isValidRollNo(roll) || batch != 2000 + Utils::toInt(roll.substr(0, 2)))
	{
		return -1;
	}

	if (users.contains(roll))
	{
		return -2;
	}

	if (password.length() < 6)
	{
		return -3;
	}

	Student* s = new Student(roll, name, Utils::djb2(password), program, batch, hostelite);
	users.insert(roll, s);
	saveUsers("users.txt");

	return 0;
}

// users.search(id)
User* UserManager::findUser(const string& id) const
{
	return users.search(id);
}
