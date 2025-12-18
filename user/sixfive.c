#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static int
is_digit(char c)
{
  return c >= '0' && c <= '9';
}

static int
is_sep(char c)
{
  // 不用 strchr，手写最稳
  switch (c) {
  case ' ':
  case '-':
  case '\r':
  case '\t':
  case '\n':
  case '.':
  case '/':
  case ',':
    return 1;
  default:
    return 0;
  }
}

static void
process_fd(int fd)
{
  char buf[512];
  int n;

  int in_num = 0;
  int ok_start = 1;
  int cur = 0;

  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    for (int i = 0; i < n; i++) {
      char c = buf[i];

      if (is_digit(c)) {
        if (!in_num) {
          if (ok_start) {
            in_num = 1;
            cur = 0;
          } else {
            continue;
          }
        }
        cur = cur * 10 + (c - '0');
        ok_start = 0;
      } else {
        if (in_num) {
          if (cur % 6 == 0 || cur % 5 == 0) {
            printf("%d\n", cur);
          }
          in_num = 0;
          cur = 0;
        }

        if (is_sep(c))
          ok_start = 1;
        else
          ok_start = 0;
      }
    }
  }
  if (n == 0 && in_num) {
    if (cur % 6 == 0 || cur % 5 == 0) {
      printf("%d\n", cur);
    }
  }
  if (n < 0) {
    fprintf(2, "sixfive: read error\n");
    exit(1);
  }
}

int
main(int argc, char *argv[])
{
  if (argc <= 1) {
    process_fd(0);
    exit(0);
  }

  for (int i = 1; i < argc; i++) {
    int fd = open(argv[i], O_RDONLY);
    if (fd < 0) {
      fprintf(2, "sixfive: cannot open %s\n", argv[i]);
      exit(1);
    }
    process_fd(fd);
    close(fd);
  }
  exit(0);
}