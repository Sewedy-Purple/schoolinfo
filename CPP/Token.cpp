#define _CRT_RAND_S
#include <iostream>
#include <string>
#include <cstdlib>
#include <windows.h>

using namespace std;

int main() {
    string pool = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!@#$%^&*()_+-=<>?:'{}[]";
    string token = "";
    int size = 45;

    for (unsigned int i = 0, n = 0; i < size; i++) {
        rand_s(&n);
        token += pool[n % pool.size()];
    }

    cout << "Nexus-API-" << token << endl << endl;
    Sleep(3500);
}