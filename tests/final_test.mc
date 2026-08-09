#include<bits/stdc++.h>
using namespace std;

int add(int x, int y){
    return x+y;
}

int main() {

    int n, n1;
    cin >> n >> n1;
    if(n>n1)
    {
        cout << n << " is bigger." << endl;
    }
    else if(n<n1)
    {
        cout << n1 << " is bigger." << endl;
    }
    else
    {
        cout << "They are equal." << endl;
    }
    
    cout << add(n, n1) << endl;
    
    for(int i=0; i<n; i++)
    {
        cout << i << " ";
    }

    return 0;
}