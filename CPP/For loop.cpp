#include <iostream>
#include <string>
using namespace std;

int main() {
	int num;
	cout << "Enter number : " << endl;
	cin >> num;
	for (int i = 1; i <= 10; i++) {
		cout << num << "x" << i << "=" << num * i << endl;
	}
	return 0;
}