#include <syscall.h>
#include <stdio.h>


int main(void)
{
  int handle = open ("sample.txt");
  if (handle < 2)
    printf("open() returned %d", handle);

  return 0;
}
