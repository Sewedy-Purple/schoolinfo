#include <iostream>
using namespace std;

int main() {
	double C;
	double K;
	double F;
	while (true) {
		cout << "Enter your Celsius Temp: " << endl;
		cin >> C;

		if (C < 0) {
			cout << "Invalid Temp";
			return 1;
		}

		// I have put it in a While loop to allow for multiple stress tests and easier validation.

		K = C + 273.15;
		F = C * 9.0 / 5.0 + 32;
		cout << "Kelvin is : " << K << endl;
		cout << "Fahrenheit is : " << F << endl;
	}
	return 0;
}