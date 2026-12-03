#include <iostream>
#include <cmath>
using namespace std;

int main() {
	double num1, num2;
	char op;
	cout << "===Welcome to the CALCUATOR===" << endl;
	while (true) {
		cout << "Enter first number: " << endl;
		cin >> num1;
		cout << "Enter second number: " << endl;
		cin >> num2;
		cout << "Enter operator (+, -, *, /) {Critical : ONLY, nothing else works}: " << endl;
		cin >> op;

		switch (op) {
		case '+':
			cout << "Result: " << num1 + num2 << endl;
			break;
		case '-':
			cout << "Result: " << num1 - num2 << endl;
			break;
		case '*':
			cout << "Result: " << num1 * num2 << endl;
			break;
		case '/':
			if (num2 != 0) {
				cout << "Result: " << fmod(num1, num2) << endl;
			}
			else {
				cout << "Error: Division by zero!" << endl;
			}
			break;
		default:
			cout << "Error: Invalid operator! DIDN'T I TELL YOU??? GET OUTTTTTTTTTTTTT" << endl;
			return 1;
			break;
		}
	}
	return 0;
}