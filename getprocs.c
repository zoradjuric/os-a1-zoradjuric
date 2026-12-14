#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/uproc.h"
#include "user/user.h"

// getprocs [max]: print raw getprocs() results (default max = NPROC).
int
main(int argc, char *argv[])
{
  static struct uproc procs[NPROC];
  int max = NPROC;

  if (argc > 2) {
    fprintf(2, "usage: getprocs [max]\n");
    exit(1);
  }
  if (argc == 2) {
    max = atoi(argv[1]);
    if (max > NPROC)
      max = NPROC;
  }
  int n = getprocs(procs, max);
  if (n < 0) {
    fprintf(2, "getprocs: failed\n");
    exit(1);
  }
  printf("returned %d\n", n);
  for (int i = 0; i < n; i++)
    printf("pid=%d ppid=%d state=%d sz=%lu name=%s\n", procs[i].pid,
           procs[i].ppid, procs[i].state, procs[i].sz, procs[i].name);
  exit(0);
}
