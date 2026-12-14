#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

static int status;

static void
run(char *argv[], int argc)
{
  argv[argc] = 0;
  int pid = fork();
  if (pid < 0) {
    fprintf(2, "xargs: fork failed\n");
    status = 1;
    return;
  }
  if (pid == 0) {
    exec(argv[0], argv);
    fprintf(2, "xargs: exec %s failed\n", argv[0]);
    exit(1);
  }
  int st;
  wait(&st);
  if (st != 0)
    status = 1;
}

static void
usage(void)
{
  fprintf(2, "usage: xargs [-n N] cmd [args...]\n");
  exit(1);
}

int
main(int argc, char *argv[])
{
  int n = 0, first = 1;
  char *args[MAXARG + 1];

  if (argc > 1 && strcmp(argv[1], "-n") == 0) {
    if (argc < 4)
      usage();
    for (char *s = argv[2]; *s; s++)
      if (*s < '0' || *s > '9')
        usage();
    if (argv[2][0] == 0)
      usage();
    n = atoi(argv[2]);
    if (n < 1)
      usage();
    first = 3;
  }
  if (first >= argc)
    usage();

  int base = 0;
  for (int i = first; i < argc; i++) {
    if (base >= MAXARG - 1) {
      fprintf(2, "xargs: too many arguments\n");
      exit(1);
    }
    args[base++] = argv[i];
  }

  int cnt = base;         // current arg count (cmd + extras)
  int extra = 0;          // words added in the current run
  int wl = 0;
  char c;
  // Words are stored in a pool so pointers stay valid until the run.
  static char pool[MAXARG][128];
  int pn = 0;

  for (;;) {
    int r = read(0, &c, 1);
    int sep = (r <= 0) || c == ' ' || c == '\t' || c == '\n';
    if (!sep) {
      if (wl < 127 && pn < MAXARG)
        pool[pn][wl++] = c;
      continue;
    }
    if (wl > 0) {
      pool[pn][wl] = 0;
      if (cnt >= MAXARG) {
        fprintf(2, "xargs: too many arguments\n");
        exit(1);
      }
      args[cnt++] = pool[pn++];
      extra++;
      wl = 0;
      if (n > 0 && extra == n) {
        run(args, cnt);
        cnt = base;
        extra = 0;
        pn = 0;
      }
    }
    if (r <= 0 || (c == '\n' && n == 0)) {
      if (extra > 0) {
        run(args, cnt);
        cnt = base;
        extra = 0;
        pn = 0;
      }
      if (r <= 0)
        break;
    }
  }
  exit(status);
}
