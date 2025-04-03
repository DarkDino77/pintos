#include <stdio.h>
#include <syscall.h>

int main(int argc, char *argv[])
{
  int fd = open("hello.txt");
  int w = write(fd, "hejsan", 7);

  close(fd);

  char buf[64];
  fd = open("hello.txt");
  int r = read(fd, buf, 64);

  printf("%s\n", buf);

  return 0;
}
