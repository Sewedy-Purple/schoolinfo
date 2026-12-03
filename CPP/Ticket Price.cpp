#include <iostream>
using namespace std;

int main() {
	int age = 0;
	while (age != 0 || age < 0) {
		cout << "Enter your age, Sir :   ";
		cin >> age;
		if (age >= 65) {
			cout << "Not allowed for too old people. Sorry, It's a childrens' and Teenagers' place only, sir" << endl;
			return 1;
		}

		if (age < 3) {
			cout << "Free to enter, Sir" << endl;
		}
		else if (age > 3 && age < 13) {
			cout << "5 Bucks" << endl;
		}
		else if (age >= 13) {
			cout << "Sir... Pay 10 bucks." << endl;
			cout << "Cash or Card?" << endl;
		}
		else if (age == 3) {
			cout << "Almost free but 3 dollars anyway, Could've came sooner" << endl;
		}
	}
}