#include <iostream>
#include <windows.h>
using namespace std;

int main() {
	double marks[10];
	int count = 0;
	// read marks from user inputs
	for (int i = 0; i < 10; i++) {
		cout << "Enter marks for student " << i + 1 << ": ";
		cin >> marks[i];
	}
	for (int i = 0; i < 10; i++) {
		if (marks[i] >= 50.0) {
			count++;
		}
	}
	cout << "Number of students who passed: " << count << endl;
	cout << "Number of students who failed: " << 10 - count << endl;
	// average marks
	for (int i = 0; i < 10; i++) {
		Sleep(230);
		cout << "Marks for student " << i + 1 << ": " << marks[i] << endl;
	}
	return 0;
}