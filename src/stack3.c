#include <stdio.h>
#include <string.h>

/*
 * stack3.c — stack corruption driven by an external input file.
 *
 * Modified from stack2.c so that vulnerable() reads attacker-controlled
 * bytes from "badfile" via fread(), automating the manual gdb corruption
 * done in part 5.2.2. The crafted file is produced by genbadfile.c.
 *
 * Note: vulnerable() here has an extra local (FILE *fd) compared to
 * stack2.c, which shifts the stack frame layout — so offsets measured
 * against stack2 do NOT carry over and must be re-measured against this
 * binary. See docs/WRITEUP.md ("Known limitations").
 *
 * Build (teaching environment only):
 *   gcc -g -o stack3 -z execstack -fno-stack-protector stack3.c
 */

int vulnerable(char *str) {
    FILE *fd;
    char  fx3[38];   // personalized buffer size: (100 + lastThreeDigits) mod 200 = 38
    int   n = 3;

    fd = fopen("badfile", "r");
    fread(fx3, sizeof(char), 128, fd);   // deliberately reads more than 38 bytes to overflow fx3

    /*
     * fclose(fd) is intentionally omitted: once fread() overflows fx3, the
     * fd handle may itself be corrupted, making fclose() unsafe. This matches
     * the reference stack3.c used in class.
     */

    strcpy(fx3, str);   // preserved from stack2.c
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
