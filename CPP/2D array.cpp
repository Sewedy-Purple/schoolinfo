#include <iostream>
using namespace std;

int main() {
	const int max = 2; // max for all rows and columns in the 2D array
	const int rows = max; // uses max for rows
	const int cols = max; // uses max for columns
	int arr[rows][cols] = {}; // initialize the 2D array with 
	// let user input the values for the 2D array

	cout << "System : " << endl;
	system("color 0A"); // change the color of the console to green
	system("cls"); // clear the console for better UX
	system("(Get-CimInstance Win32_ComputerSystem).Model");

	for (int i = 0; i < rows; i++) { // loop through the rows
		for (int j = 0; j < cols; j++) { // loop through the columns
			cout << "Enter value for arr[" << i << "][" << j << "]: "; // print what the user will enter
			cin >> arr[i][j]; // enter the value for the 2D array in that exact position
		}
		cout << endl; // endline for better UX
	}
	for (int i = 0; i < rows; i++) { // loop through the rows AGAIN to print the values of the 2D array
		for (int j = 0; j < cols; j++) { // loop through the columns AGAIN to print the values of the 2D array
			cout << "-_o  -> " << arr[i][j] << "    "; // print them in well designed ASCII art heheheheheheh
		}
		cout << endl; // endline for better UX... again -_-
	}
	return 0; // prevent the program from crashing
}