#include <stdio.h>
#include <string.h>

/*
 * buffer.c — strncmp bypass demonstration
 *
 * SIZE is personalized per the assignment: 10 + (last digit of student ID).
 * For this submission that evaluated to 18.
 *
 * The point of this program is NOT the comparison itself, but the fact that
 * strncmp(buf1, buf2, SIZE) only compares the first SIZE bytes. Two inputs
 * that share a SIZE-length prefix (or that both terminate early via a NUL
 * byte) will report "Comparison Successful" even though the full inputs
 * differ — a pattern behind real input-validation bugs.
 */
#define SIZE 18

int main(int argc, char *argv[]) {

    char buf3[SIZE] = "";
    char buf2[2]    = "";
    char buf1[SIZE] = "";
    char buf0[SIZE] = "";

    strcpy(buf0, buf3);

    printf("Enter buf1: ");
    scanf("%s", buf1);
    printf("Enter buf2: ");
    scanf("%s", buf2);

    if (strncmp(buf1, buf2, SIZE) == 0) {
        printf("Comparison Successful\n");
    } else {
        printf("Comparison Failed\n");
    }
}
