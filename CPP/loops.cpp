#include <iostream>
#include <Windows.h>
using namespace std;

int main()
{
	int counter = 1;
	double price = 0;
	double totalprice = 0;
	int max = 5;

	cout << "Tell me how many items you want to buy: " << endl;
	cin >> max;
	if (max <= 0)
	{
		cout << "You cant buy less than 1 item" << endl;
		Sleep(300);
		return 1;
	}

	if (max > 100)
	{
		cout << "At this point buy the store, man..." << endl;
		Sleep(900);
		return 1;
	}

	else {
		Sleep(300);
		while (counter <= max)
		{
			cout << "Enter the price of item " << counter << ": " << endl;
			cin >> price;
			totalprice = totalprice + price;
			counter++;
		}
		cout << "Total = " << totalprice << endl;
		Sleep(150);
		if (totalprice > 1000) {
			cout << "Mama gonna kill you for spending so much money" << endl;
		}
	}
	return 0;
}