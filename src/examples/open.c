#include <syscall.h>
#include <stdio.h>


int main(void)
{
    create("test.txt", 32);
    int fd = open("test.txt");

    return 0;
}