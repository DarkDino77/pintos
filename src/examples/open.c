#include <stdio.h>
#include <syscall.h>

int main(int argc, char *argv[])
{
  int fd = open("hello.txt");
  int w = write(fd, "hejsan", 7);

  return 0;
}
