#include <iostream>
#include "campusapp.h"
#include "utils.h"
using namespace std;

int main()
{
	CampusApp app;   // constructor builds all managers

	cout << "1. Console version" << endl;
	cout << "2. Web page version (opens in your browser)" << endl;

	if (Utils::readInt("Enter choice: ", 1, 2) == 1)
	{
		app.run();       // everything happens here
	}
	else
	{
		app.runWeb();    // same data, same classes, shown in the browser
	}

	return 0;        // destructors free all memory
}
