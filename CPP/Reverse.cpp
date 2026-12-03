#include <iostream>
using namespace std;

int main() {
    const int SIZE = 4;
    int nums[SIZE];
	int total = 0;

    // 1. Read numbers into the array
    for (int i = 0; i < SIZE; i++) {
        cin >> nums[i];
		total = total + nums[i];
    }

    // 2. Print the array in reverse
    for (int i = SIZE - 1; i >= 0; i--) {
        cout << nums[i] << " ";
    }
    cout << "Sum : " << total << endl;

    return 0;
}
