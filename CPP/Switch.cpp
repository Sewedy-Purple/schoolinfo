// Switch.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
using namespace std;
int main()
{
	char grade;
	cout << "Enter your grade, A, B, C, D, F :: ";
	cin >> grade;
	switch (grade)
	{
	case 'A':
		cout << "Excellent!" << endl;
		break;
	case 'B':
		cout << "Well done" << endl;
		break;
	case 'C':
		cout << "You passed" << endl;
		break;
	case 'D':
		cout << "Not bad but bad." << endl;
		break;
	case 'F':
		cout << "EtLA3 BARAAAAAAAAAAAAA" << endl;
		break;
	default:
		cout << "Invalid grade" << endl;
		break;
	}

}
