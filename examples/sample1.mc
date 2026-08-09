int main() {
    int age;
    printf("Enter your age:");
    scanf(age);
    if (age >= 18) {
        printf("You are an adult.");
    } else {
        printf("You are a minor.");
    }
    return 0;
}