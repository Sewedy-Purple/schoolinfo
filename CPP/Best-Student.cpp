#include <iostream>
#include <string>
#include <windows.h>

using namespace std;

int main() {
    string name, bestStudent, worstStudent;
    double mark;
    double bestMark = -1;
    double lowestMark = 999999;

    cout << "Enter Admin name: ";
    getline(cin, name);
    Sleep(3000);

    if (name != "Admin") {
        cout << "Access Denied. Only Admin can enter marks." << endl;
        return 0;
    }

    for (int i = 0; i < 3; i++) {
        string student;
        cout << "Enter Student " << i + 1 << " name: ";
        getline(cin >> ws, student);

        cout << "Enter Mark " << i + 1 << ": ";
        cin >> mark;
        Sleep(300);

        // high and low value broooo
        if (mark > bestMark) {
            bestMark = mark;
            bestStudent = student;
        }
        if (mark < lowestMark) {
            lowestMark = mark;
            worstStudent = student;
        }
    }

    Sleep(3000);
    cout << "\nBest Student: " << bestStudent << " (" << bestMark << ")" << endl;
    cout << "Worst Student: " << worstStudent << " (" << lowestMark << ")" << endl;
    cout << "Seriously, " << worstStudent << "? That score is an absolute joke. Do better!" << endl;

    return 0;
}