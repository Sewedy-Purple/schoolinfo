#include <iostream>
#include <windows.h>
using namespace std;

//int main() {
//    for (int i = 10; i >= 1; i--) {
//        Sleep(55);
//        for (int ii = 1; ii <= i; ii++) {
//            Sleep(25);
//            cout << "MAMA ";
//        }
//        cout << endl;
//    }
//    return 0;
//}




int main() {
	double marks{};
	int checks{};
	double total{};
	int errors{};
	cout << "Enter the number of subjects for the student: " << endl;
	cin >> checks;
	for (int i = 1; i <= checks; i++) {
		cout << "Enter Mark " << i << "x" << ": " << endl;
		cin >> marks;
		if (marks > 100 || marks < 0) {
			errors = errors++;
		}
		else {
			total = total + marks;
		}
	}
	cout << "All marks : " << total << endl;
	cout << "Average marks : " << total / checks << endl;
	cout << "Invalid marks : " << errors << endl;
	cout << "Valid marks : " << checks - errors << endl;
}
