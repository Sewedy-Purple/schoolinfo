// School attendance.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <string>
using namespace std;


int main() {
	string student{};
	int attendance{};
	int required = 6;
	cout << "Enter your name: " << endl;
	getline(cin >> student);
	cout << "Hello, " << student << endl;
	cout << "Week attendance system, Enter the exact attendace by writing how many days you've came to school" << endl;
	cout << "Enter your attendance : " << endl;
	cin >> attendance;

	if (attendance > 6 || attendance < 0) {
		cout << "Invalid number";
		return 1;
	}
	else {
		cout << student << ", you came " << attendance << "out of " << required << endl;
		cout << "===//Summary\\===" << endl;
		cout << "You eidn't come this many days : " << required - attendance << endl;
	}

}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
