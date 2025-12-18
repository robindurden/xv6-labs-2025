#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"

int exec_enabled = 0;

char **exec_argv = 0;

static int
matchhere(char *, char *);

static int
matchstar(int, char *, char *);

static int
match(char *re, char *text)
{
  if (re[0] == '^')
    return matchhere(re + 1, text);
  do { // must look at empty string
    if (matchhere(re, text))
      return 1;
  } while (*text++ != '\0');
  return 0;
}

// matchhere: search for re at beginning of text
static int
matchhere(char *re, char *text)
{
  if (re[0] == '\0')
    return 1;
  if (re[1] == '*')
    return matchstar(re[0], re + 2, text);
  if (re[0] == '$' && re[1] == '\0')
    return *text == '\0';
  if (*text != '\0' && (re[0] == '.' || re[0] == *text))
    return matchhere(re + 1, text + 1);
  return 0;
}

// matchstar: search for c*re at beginning of text
static int
matchstar(int c, char *re, char *text)
{
  do { // a * matches zero or more instances
    if (matchhere(re, text))
      return 1;
  } while (*text != '\0' && (*text++ == c || c == '.'));
  return 0;
}

char *
basename(char *path)
{
  char *p;
  for (p = path + strlen(path); p >= path && *p != '/'; p--)
    ;
  return p + 1;
}

void
run_exec(char *file, char **cmd_argv)
{
  char *eargv[MAXARG];
  int i = 0;
  while (cmd_argv[i]) { // from argv[4]
    eargv[i] = cmd_argv[i];
    i++;
  }
  eargv[i] = file;
  i++;
  eargv[i] = 0;
  // for (int j = 0; eargv[j]; j++) {
  //   printf("exec arg[%d]: %s\n", j, eargv[j]);
  // }
  // printf("file: %s\n", file);
  int pid = fork();
  if (pid < 0) {
    fprintf(2, "find: fork failed\n");
    return;
  }
  if (pid == 0) {
    // child
    if (exec(eargv[0], eargv) < 0) {
      fprintf(2, "find: exec %s failed\n", file);
      exit(1);
    }
  } else {
    // parent
    wait(0);
  }
}

void
find(char *path, char *name)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;
  if ((fd = open(path, O_RDONLY)) < 0) {
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }
  if (fstat(fd, &st) < 0) {
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }
  switch (st.type) {
  case T_DEVICE:
  case T_FILE:
    if (match(name, basename(path))) {
      if (exec_enabled) {
        run_exec(path, exec_argv);
      } else {
        printf("%s\n", path);
      }
    }
    break;
  case T_DIR:
    if (strlen(path) + 1 + DIRSIZ + 1 > sizeof buf) {
      printf("find: path too long\n");
      break;
    }
    strcpy(buf, path);
    p = &buf[0];
    p += strlen(buf);
    p[0] = '/'; //*p='/'
    p++;
    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
      if (de.inum == 0)
        continue;
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = '\0'; // memory safe
      if (strcmp(p, ".") == 0 || strcmp(p, "..") == 0)
        continue;
      if (stat(buf, &st) < 0) {
        printf("ls: cannot stat %s\n", buf);
        continue;
      }
      if (st.type == T_DIR) {
        find(buf, name);
      } else if (st.type == T_FILE) {
        if (match(name, basename(buf))) {
          if (exec_enabled) {
            run_exec(buf, exec_argv);
          } else {
            printf("%s\n", buf);
          }
        }
      }
    }
    close(fd);
  }
}

int
main(int argc, char *argv[])
{
  if (argc < 3) {
    exit(0);
  }
  if (argc > 3 && strcmp(argv[3], "-exec") == 0) {
    exec_enabled = 1;
    exec_argv = &argv[4];
  }
  find(argv[1], argv[2]);
  exit(0);
}