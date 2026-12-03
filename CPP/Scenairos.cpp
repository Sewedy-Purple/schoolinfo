#include <iostream>
#include <windows.h>
using namespace std;

int main() {


    for (int i = 0; i < 100; i++) { system(("color " + std::string(1, "123456789ABCDEF"[rand() % 15]) + std::string(1, "0123456789ABCDEF"[rand() % 16])).c_str()); Sleep(1); }    int x, y;
    cout << "Enter the number of students: ";
    cin >> x;
    cout << "Enter the number of subjects: ";
    cin >> y;

    double marks[100][100] = {};
    double total[100] = {};
    double average[100] = {};

    for (int i = 0; i < x; i++) {
        cout << "Enter marks for Student " << i + 1 << ":\n";

        for (int j = 0; j < y; j++) {
            cout << "Subject " << j + 1 << ": ";
            cin >> marks[i][j];
            total[i] += marks[i][j];
        }

        average[i] = total[i] / y;
        cout << endl;
    }

    cout << "--- RESULTS REPORT ---" << endl;
    for (int i = 0; i < x; i++) {
        cout << "Student " << i + 1 << " -> Marks: ";
        for (int j = 0; j < y; j++) {
            cout << marks[i][j] << " ";
        }
        cout << "| Total: " << total[i] << " | Average: " << average[i] << endl;
    }

    return 0;
}
