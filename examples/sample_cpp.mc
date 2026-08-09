#include <iostream>
using namespace std;
#define PI 3.1416

int square(int x) {
    return x * x;
}

int main() {
    int age;
    float gpa;

    cout << "Enter your age:" << endl;
    cin >> age;

    printf("You entered: %d", age);

    gpa = 3.99;
    cout << "Your GPA is " << gpa << endl;

    if (age >= 18) {
        cout << "Adult" << endl;
    } 
    else {
        cout << "Minor" << endl;
    }

    cout << "PI approx is " << PI << endl;

    return 0;
}