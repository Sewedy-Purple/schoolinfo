#include <iostream>
using namespace std;

int main(){
    // MUST: account must be active, and you have enough money
    bool accountActive = false;
    double Balance, Amount;

    if (accountActive == true) {
        cout << "Enter your Balance : " << endl;
        cin >> Balance;
        cout << "Enter your amount to withdraw : " << endl;
        cin >> Amount;

        if (Amount <= Balance) {
            cout << "Withdrawal accepted, You have withdrawn: " << Amount << endl;
        }
        else {
            cout << "Not Enough Money" << endl;
        }
     
    }
    else {
        cout << "Reactive your Account and come back" << endl;
        string password = "Meowling";
        cout << "Reactive with Password: " << endl;
        cin >> password;
        if (password == "Meowling") {
            cout << "Enter your Balance : " << endl;
            cin >> Balance;
            cout << "Enter your amount to withdraw : " << endl;
            cin >> Amount;

            if (Amount <= Balance) {
                cout << "Withdrawal accepted, You have withdrawn: " << Amount << endl;
            }
            else {
                cout << "Not enough money";
            }
        }
        return 0;
    }
}
