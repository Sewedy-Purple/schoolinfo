#include <iostream>
using namespace std;

int main() {
	int day{};
	cout << "Enter day (1 to 7) : " << endl;
	cin >> day;
	switch (day) {
	case 1:
		cout << "Monday, Weekday" << endl;
		break;
	case 2:
		cout << "Thursday, Weekday" << endl;
		break;
	case 3:
		cout << "Wendsday, Weekday" << endl;
		break;
	case 4:
		cout << "Thursday, Weekday" << endl;
		break;
	case 5:
		cout << "Friday, Weekday" << endl;
		break;
	case 6:
		cout << "Saturday, Weekend" << endl;
		break;
	case 7:
		cout << "Sunday, Weekend" << endl;
		break;
	default:
		cout << "Invalid";
		return 1;
	}
	return 0;
}