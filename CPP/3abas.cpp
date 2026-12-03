#include <iostream>
#include <iomanip>
using namespace std;

int main() {
    int N;
    cin >> N;

    int arr[100];
    int sum = 0;
    int max_val = -1000;
    int min_val = 1000;

    for (int i = 0; i < N; i++) {
        cin >> arr[i];
        sum += arr[i];
        if (arr[i] > max_val) max_val = arr[i];
        if (arr[i] < min_val) min_val = arr[i];
    }

    double average = (double)sum / N;

    cout << sum << " " << max_val << " " << min_val << " ";
    cout << fixed << setprecision(2) << average << endl;

    return 0;
}