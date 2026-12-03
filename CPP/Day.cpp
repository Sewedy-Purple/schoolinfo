// Day.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
using namespace std;

int main()
{
	// enter day
	int day;
	cout << "Enter day (1-3): ";
	cin >> day;

	switch (day) {
		case 1:
		    cout << "Monday" << endl;
		case 2:
			cout << "Tuesday" << endl;
		case 3:
			cout << "Wednesday" << endl;
		default:
			cout << "Invalid day" << endl;
	}
}