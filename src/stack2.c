#include <stdio.h>
#include <string.h>

/*
 * stack2.c — three-function call chain for stack inspection.
 *
 * Call chain:  main() -> joseph() -> ghormley() -> vulnerable()
 *   - foo() was renamed to joseph()   (first name, per assignment)
 *   - bar() was renamed to ghormley() (last name,  per assignment)
 *   - vulnerable() is the required third function; its return value is 3.
 *
 * Local buffer size fx[] is personalized per the assignment:
 *   (100 + last three digits of student ID) mod 200  ==  38
 *
 * Build with protections disabled (teaching environment only):
 *   gcc -g -o stack2 -z execstack -fno-stack-protector stack2.c
 */

int vulnerable(char *str) {
    char fx3[38];   // personalized buffer size (see header)
    int  n = 3;     // return value for the 3rd function, per assignment
    strcpy(fx3, str);
    puts("vulnerable");
    return n;
}

int ghormley(char *str) {
    char fx2[38];
    int  n = 2;
    vulnerable(str);
    strcpy(fx2, str);
    puts("ghormley");
    return n;
}

int joseph(char *str) {
    char fx1[38];
    int  n = 1;
    ghormley(str);
    strcpy(fx1, str);
    puts("joseph");
    return n;
}

int main() {
    char x[128] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    int  n;
    n = joseph(x);
    if (n == 1) {
        printf("Returned properly\n");
    } else {
        printf("Improper return\n");
    }
    return 0;
}
