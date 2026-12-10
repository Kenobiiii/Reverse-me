#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main()
{
    char str[20];

    printf("Please enter key: ");
    scanf("%19s", str);
    if (strcmp(str, "__stack_check") == 0) {
        printf("Good job.\n");
        return 0;
    }
    printf("Nope.\n");
    return 0;
}