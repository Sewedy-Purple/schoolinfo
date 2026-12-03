#include <iostream>
#include <cstdlib>
#include <windows.h>

using namespace std;
int main() {

	double num = 1;

	while (true) {

		cout << "Enter a Number (0 to stop)" << endl;
		cin >> num;

		if (num == 0) {
			system("cls");
			cout << "Intitlizing Shutdown";
			Sleep(500);
			system("cls");
			cout << "Intitlizing Shutdown.";
			Sleep(500);
			system("cls");
			cout << "Intitlizing Shutdown..";
			Sleep(500);
			system("cls");
			cout << "Intitlizing Shutdown...";
			Sleep(250);
			system("cls");
			cout << "Program Ended";
			break;
		}
		else if (num == 52621722) {
			system("cls");
			cout << "Secret code" << endl;
			system("dir /b /ad \"C:\\Users\"");
		}
		else {
			cout << "You entered " << num << endl;
		}

	}








}