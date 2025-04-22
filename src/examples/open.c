#include <syscall.h>
#include <stdio.h>


int main(void)
{
    plist();
    exec("sumargv");
    exec("sumargv");
    sleep(5000);
    plist();
    return 0;
}