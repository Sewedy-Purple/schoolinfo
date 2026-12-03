#define _CRT_RAND_S
#include <iostream>
#include <windows.h> // foor Sleep()
#include <cstdlib>
// Random generator for the token at end of each session.
using namespace std;

int main() {
    const int numI = 5;
    double Nums[numI];
    double total = 0;
    string hello = "Hello World!\n";
    for (int i = 0; i < hello.length(); i++) {
        cout << hello[i];
        Sleep(50);
    }

    for (int i = 0; i < numI; i++) {
        cout << "Enter a number " << i + 1 << ": ";
        Sleep(100);
        cin >> Nums[i];
        total = total + Nums[i];
    }

    cout << "\nCalculating";
    Sleep(45); cout << ".";
    Sleep(65); cout << ".";
    Sleep(95); cout << "." << endl;

    Sleep(150);
    cout << "The total is: ";
    Sleep(40);
    cout << total << endl;

    Sleep(100);
    cout << "The average is: ";
    Sleep(40);
    cout << total / numI << endl;

    Sleep(100);
    unsigned int token;

    rand_s(&token);

    cout << "The token for this session is: " << token << endl;
    return 0;
}