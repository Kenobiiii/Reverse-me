#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ok()
{
    printf("Good job.\n");
    exit(0);
}

void no()
{
    printf("nope.\n");
    exit(1);
}

int main()
{
    char input[100];
    char result[9];
    char ASCII[4];
    int i;
    int j;

    printf("Please enter key: ");
    if (scanf("%99s", input) != 1)
        no();

    if (input[0] != '4' || input[1] != '2')
        no();
    
    memset(result, 0, sizeof(result));
    result[0] = '*';

    i = 2;
    j = 1;
    while(strlen(result) < 8 && i < (int)strlen(input))
    {
        ASCII[0] = input[i];
        ASCII[1] = input[i + 1];
        ASCII[2] = input[i + 2];
        ASCII[3] = '\0';
        result[j] = (char)atoi(ASCII);
        i += 3;
        j += 1;
    }
    result[j] = '\0';

    if (strcmp(result, "********") == 0)
        ok();
    no();
    return(0);
}

//pwd = 42042042042042042042042042