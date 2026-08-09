#include<stdio.h>
int main() {
    int age;
    double gpa;
    printf("Enter age:\n");
    scanf("%d", &age);
    printf("Enter gpa:\n");
    scanf("%lf", &gpa);
    printf("Age: %d, GPA: %f\n", age, gpa);
    return 0;
}