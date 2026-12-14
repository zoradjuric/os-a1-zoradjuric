#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"

// match pattern p (with '*' wildcards) against the whole string s.
static int
match(char *p, char *s)
{
  if (*p == 0)
    return *s == 0;
  if (*p == '*') {
    for (;; s++) {
      if (match(p + 1, s))
        return 1;
      if (*s == 0)
        return 0;
    }
  }
  if (*s == 0 || *p != *s)
    return 0;
  return match(p + 1, s + 1);
}

// type filter: 0 = any, 'f' = files/devices, 'd' = directories
static void
find(char *path, char *pat, int type)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if ((fd = open(path, 0)) < 0)
    return;
  if (fstat(fd, &st) < 0 || st.type != T_DIR) {
    close(fd);
    return;
  }
  if (strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)) {
    fprintf(2, "find: path too long\n");
    close(fd);
    return;
  }
  strcpy(buf, path);
  p = buf + strlen(buf);
  if (p == buf || p[-1] != '/')
    *p++ = '/';
  while (read(fd, &de, sizeof(de)) == sizeof(de)) {
    if (de.inum == 0)
      continue;
    if (strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
      continue;
    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0;
    if (stat(buf, &st) < 0)
      continue;
    int isdir = st.type == T_DIR;
    if (match(pat, de.name) &&
        (type == 0 || (type == 'd' && isdir) || (type == 'f' && !isdir)))
      printf("%s\n", buf);
    if (isdir)
      find(buf, pat, type);
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  int type = 0, fd;
  struct stat st;

  if (argc != 3 && argc != 5) {
    fprintf(2, "usage: find <dir> <pattern> [-type f|d]\n");
    exit(1);
  }
  if (argc == 5) {
    if (strcmp(argv[3], "-type") != 0 ||
        (strcmp(argv[4], "f") != 0 && strcmp(argv[4], "d") != 0)) {
      fprintf(2, "usage: find <dir> <pattern> [-type f|d]\n");
      exit(1);
    }
    type = argv[4][0];
  }
  if ((fd = open(argv[1], 0)) < 0) {
    fprintf(2, "find: cannot open %s\n", argv[1]);
    exit(1);
  }
  if (fstat(fd, &st) < 0) {
    fprintf(2, "find: cannot open %s\n", argv[1]);
    exit(1);
  }
  close(fd);
  find(argv[1], argv[2], type);
  exit(0);
}
