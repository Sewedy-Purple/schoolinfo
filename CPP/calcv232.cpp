#include <iostream>
#include <string>
#include <cctype> // for tolower()

using namespace std;

void errorExit(const string& message) {
    cout << "\033[91m" << message << "\033[0m" << endl;
    exit(1);
}

double total;


int main() {
    double num1;
    double num2;
    char choice;

    while (true) {
        cout << "1. Calculate" << endl;
        cout << "2. Exit" << endl;
        cout << "Enter your choice (1 or 2): ";
        cin >> choice;
        cin.ignore(1000, '\n');
        system("cls");

        if (choice == '2' || tolower(choice) == 'e') {
            system("cls");
            errorExit("YOU ARE ABANDONING US, I KNOW IT, I KNEW IT, YOU'RE A TRAITOR TO OUR CUTE LITTLE PROGRAM");
            break;
        }
        else if (choice != '1') {
            cout << "Invalid choice. Please enter 1 or 2. Or else you will face the consquences (Nothing)" << endl;
            continue;
        }

        cout << "Welcome to smart pants calcuator \n";
        cout << "You can do additions \n Substraction \n Multiplication \n Division with NO fractions\n";
        

        cout << "Enter number one : ";
        cin >> num1;

        cout << "Enter number two : ";
        cin >> num2;

        cout << "Enter operator (+, -, *, /) : ";
        char op;
        cin >> op;

        switch (op) {
        case '+':
            total = num1 + num2;
            cout << "Total is " << total << endl;
            break;

        case '-':
            total = num1 - num2;
            cout << "Total is " << total << endl;
            break;

        case '*':
            total = num1 * num2;
            cout << "Total is " << total << endl;
            break;

        case '/':
            if (num2 == 0) {
                system("cls");
                cout << "Get out. Invalid number 2 for the division operation, sir." << endl;
                continue;
            }
            else {
                total = num1 / num2;
                cout << "Total is " << total << endl;
            }
            break;

        default:
            system("cls");
            errorExit("Nuh uh, Invalid Operator");
            break;
        }
    }

    return 0;
}