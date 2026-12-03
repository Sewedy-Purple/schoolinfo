#include <iostream>
using namespace std;

int main() {
	double s1{}, s2{}, s3{};
	cout << "Give sides from triangle, each side one by one : " << endl;
	cin >> s1; 
	cin >> s2;
	cin >> s3;

	if (s1 || s2 || s3 <= 0) {
		cout << "Invalid sides";
		return 1;
	}

	if (s1 + s2 < s3 || s2 + s3 < s1 || s1 + s3 > s2) {
		if (s1 == s2 == s3) {
			cout << "Equailateral";
		}
		else if (s1 == s2 != s3 || s2 == s3 != s1) {
			cout << "Isosceles";
		}
		else {
			cout << "Scalene";
		}

	}
	return 0;
}