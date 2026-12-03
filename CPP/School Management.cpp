#include <iostream>
using namespace std;

int main()
{
 //   int Marks;
 //   cout << "Enter your marks: ";
 //   cin >> Marks;

 //   string result = (Marks >= 90) ? "A" :
 //                   (Marks >= 80) ? "B" :
 //                   (Marks >= 70) ? "C" :
	//	            (Marks >= 60) ? "D" : "F";

	//cout << "Your grade is: " << result << endl;

    double temp;
    cout << "Enter current temp: ";
    cin >> temp;
	string result2 = (temp >= 90) ? "Very hot" :
                     (temp >= 80) ? "Hot" :
                     (temp >= 70) ? "Warm" :
		             (temp >= 60) ? "Cool" : "Cold";
	cout << "Temperature Level: " << result2 << endl;

    return 0;
}