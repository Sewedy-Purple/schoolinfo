#include <iostream>
#include <Windows.h>
using namespace std;

int main() {
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleTextAttribute(hConsole, 5);
	int a = 5;
	int b = 10;
	// Shawerma Assigement Operators
	a += b;
	cout << "a += b: " << a << endl;
	a -= b;
	cout << "a -= b: " << a << endl;
	a *= b;
	cout << "a *= b: " << a << endl;
	a /= b;
	cout << "a /= b: " << a << endl;
	a %= b;
	return 0;
}