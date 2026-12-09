#include <stdio.h> 
#include <string.h> 

#define VERSION "1.0"

static void print_usage(void)
{
        printf("usage: tinynode [--version | --help]\n");
}

int main(int argc, char **argv)
{
        if (argc > 1 && strcmp(argv[1], "--version") == 0)
        {
                printf("tinynode %s\n", VERSION);
                return 0;
        }

        if (argc > 1)
        {
                print_usage();
                return 1;
        }
        printf("tinynode %s\n", VERSION);
        printf("beeeeeeeeeep\n");
        return 0;
}