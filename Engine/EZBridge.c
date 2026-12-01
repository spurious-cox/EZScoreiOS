// EZBridge.c -- connects the engine's stdin/stdout to pipes the app owns
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include "EZBridge.h"

extern int ez_main(int argc, char *argv[]);   // engine main(), renamed by -DEZ_IOS

int ez_run(const char *workdir, const char *home, int inFd, int outFd)
  {
  char *argv[] = { "ezscore2", NULL };
  setenv("HOME", home, 1);
  if (chdir(workdir))
    return (-1);
  dup2(inFd, 0);
  dup2(outFd, 1);
  dup2(outFd, 2);
  clearerr(stdin);
  return (ez_main(1, argv));
  }
