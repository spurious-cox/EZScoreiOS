// EZBridge.c -- connects the engine's stdin/stdout to pipes the app owns
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include "EZBridge.h"

extern int ez_main(int argc, char *argv[]);   // engine main(), renamed by -DEZ_IOS

int ez_run(const char *workdir, const char *home, int inFd, int outFd)
  {
  char *argv[] = { "ezscoring", NULL };
  setenv("HOME", home, 1);
  if (chdir(workdir))
    return (-1);
  dup2(inFd, 0);
  dup2(outFd, 1);
  /* stderr is the system's, not the engine's (the engine writes everything to  */
  /* stdout): keep it out of the terminal pane in a log file in the app's tmp   */
  { const char *td = getenv("TMPDIR");
    char  path[1024];
    int   fd;
    (void)snprintf(path, sizeof path, "%s/ezscoring-stderr.log", (td && *td) ? td : "/tmp");
    fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0)
      {
      dup2(fd, 2);
      close(fd);
      }
  }
  clearerr(stdin);
  return (ez_main(1, argv));
  }
