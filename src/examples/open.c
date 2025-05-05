#include <syscall.h>
#include <stdio.h>


int main(void)
{
    pid_t p = exec("sumargv");
    int i = wait(p);
    printf("%d\n", i);

    i = wait(p);

    printf("%d\n", i);
    return 0;
}
