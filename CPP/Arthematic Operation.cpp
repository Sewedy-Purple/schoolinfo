#include <string>
#include <iostream>
#include <cmath>
#include <windows.h>

using namespace std;
int main()
{
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

	SetConsoleTextAttribute(hConsole, 12); // Light Red
	double a, b;
	double op;
	cout << "Enter two numbers and the Operator used: \n ";
	cout << "You can use 1 for +, 2 for -, 3 for *, 4 for /, 5 for modulos (allows fractions), 6 for powers, 7 for square root, anything more than 7 is error \n" << endl;
	cin >> a >> b >> op;
	if (a == 0) {
		cout << "Error: Division by zero is not allowed." << endl;
		return 1;
	}
	if (op == 1) {
		cout << "Addition: " << a + b << endl;
	}
	else if (op == 2) {
		cout << "Subtraction: " << a - b << endl;
	}
	else if (op == 3) {
		cout << "Multiplication: " << a * b << endl;
	}
	else if (op == 4) {
		cout << "Division: " << a / b << endl;
	}
	else if (op == 5) {
		cout << "Modulus: " << fmod(a, b) << endl;
	}
	else if (op == 6) {
		cout << "Exponentiation: " << pow(a, b) << endl;
	}
	else if (op == 7) {
		cout << "Square root of A: " << sqrt(a) << endl;
		cout << "Square root of B: " << sqrt(b) << endl;
	}
	else {
		cout << "Invalid operation." << endl;
	}
	return 0;
}
