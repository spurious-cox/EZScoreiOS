/*****************************************************************************
/*  printer.c -- EZScoring engine: printers: system print queues, PDF delivery and OPEn_PRINTER
/*
/*  2.4-r59: split out of srtprnt.c with no change to the code; see CHANGELOG.md.
/*****************************************************************************/

#include <stdlib.h>
#include <stdio.h> 
#include <string.h>         
#include <ctype.h>
#include <sys/stat.h>
#include <stdarg.h>


#include "ezscoring.h"
#include "editcmd.h"
#include "sendhelp.h"
#include "keyword.h"
#include "ezstat.h"
#include "srtprnt.h"
#include "meetdb.h"
#include "cformat.h"
#include "avery.h"
#ifndef EZ_IOS
#include <spawn.h>
#include <sys/wait.h>
#endif
#include <fcntl.h>
#include <unistd.h>

static       int  printer_is_pipe = 0;  /* 2.4-r5: set when printer is a */
                                        /* pipe to the lpr spooler       */

/*****************************************************************************
/*            O P E N _ P R I N T E R 
/*****************************************************************************/
/*****************************************************************************
/*            S Y S T E M   P R I N T   Q U E U E S
/*
/*  2.0: PRINTERNAME accepts the name of a print queue the system knows
/*  (lpstat -e), spelled loosely: 'ET-3850' finds EPSON_ET_3850_Series.
/*  Output for a queue goes to it with lpr -P.  With several matches the
/*  system default is used if it is among them, otherwise the first.
/*****************************************************************************/
static void squash(const char *in, char *out, size_t size)
  {
  size_t  n = 0;
  for (; *in; in++)
    if (isalnum((unsigned char) *in) && n + 1 < size)
      out[n++] = tolower((unsigned char) *in);
  out[n] = '\0';
  } /* squash */

static int safe_queue_name(const char *q)
  {
  for (; *q; q++)
    if (!isalnum((unsigned char) *q) && *q != '_' && *q != '-' && *q != '.')
      return (0);
  return (1);
  } /* safe_queue_name */

#ifndef EZ_IOS
/* Programs are started with an argument list (posix_spawnp), never through a shell, */
/* so a queue or file name can not be read as shell syntax.                         */
extern char **environ;

/* starts argv with stdout going to out_fd (or /dev/null when -1) and stdin and      */
/* stderr on /dev/null; returns the pid, or -1                                       */
static pid_t spawn_quiet(char *const argv[], int out_fd)
  {
  posix_spawn_file_actions_t  fa;
  pid_t                       pid = -1;
  (void)posix_spawn_file_actions_init(&fa);
  (void)posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
  if (out_fd >= 0)
    (void)posix_spawn_file_actions_adddup2(&fa, out_fd, 1);
  else
    (void)posix_spawn_file_actions_addopen(&fa, 1, "/dev/null", O_WRONLY, 0);
  (void)posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0);
  if (posix_spawnp(&pid, argv[0], &fa, NULL, argv, environ))
    pid = -1;
  (void)posix_spawn_file_actions_destroy(&fa);
  return (pid);
  } /* spawn_quiet */

/* runs argv and waits; returns the exit status, or -1 when it could not start */
static int run_quiet(char *const argv[])
  {
  int    status;
  pid_t  pid = spawn_quiet(argv, -1);
  if (pid < 0 || waitpid(pid, &status, 0) < 0)
    return (-1);
  return (WIFEXITED(status) ? WEXITSTATUS(status) : -1);
  } /* run_quiet */

/* runs argv and returns a stream of its output; close it with read_done() */
static FILE *read_start(char *const argv[], pid_t *pid)
  {
  int  fds[2];
  FILE *f;
  if (pipe(fds))
    return ((FILE *) NULL);
  *pid = spawn_quiet(argv, fds[1]);
  (void)close(fds[1]);
  if (*pid < 0 || !(f = fdopen(fds[0], "r")))
    {
    (void)close(fds[0]);
    return ((FILE *) NULL);
    }
  return (f);
  } /* read_start */

static void read_done(FILE *f, pid_t pid)
  {
  int  status;
  (void)fclose(f);
  (void)waitpid(pid, &status, 0);
  } /* read_done */

static char *const report_opts[] = { "-o", "media=Letter", "-o", "portrait", "-o", "cpi=17",
  "-o", "lpi=9", "-o", "page-left=24", "-o", "page-right=24", "-o", "page-top=30",
  "-o", "page-bottom=30", NULL };
static char *const label_opts[] = { "-o", "media=Letter", "-o", "print-scaling=none", NULL };

/* lpr [-P queue] options file; queue "" = the default printer */
static void lpr_file(const char *queue, char *const opts[], const char *file)
  {
  char  *argv[24];
  int    n = 0, i;
  char   pq[100];
  argv[n++] = "lpr";
  if (queue[0])
    {
    (void)snprintf(pq, sizeof pq, "%s", queue);
    argv[n++] = "-P";
    argv[n++] = pq;
    }
  for (i = 0; opts[i] && n < 20; i++)
    argv[n++] = opts[i];
  argv[n++] = (char *) file;
  argv[n] = NULL;
  (void)run_quiet(argv);
  } /* lpr_file */
#endif

/* fills queues[] (up to max) from lpstat -e; returns the count */
static int cups_queues(char queues[][96], int max)
  {
#ifdef EZ_IOS
  (void)queues; (void)max;
  return (0);                  /* the system print sheet picks the printer */
#else
  char  *const argv[] = { "lpstat", "-e", NULL };
  pid_t  pid;
  FILE  *f = read_start(argv, &pid);
  char   line[256];
  int    n = 0;
  if (!f)
    return (0);
  while (n < max && fgets(line, sizeof line, f))
    {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] && strlen(line) < 96 && safe_queue_name(line))
      (void)ez_strcpy(queues[n++], line);
    }
  read_done(f, pid);
  return (n);
#endif
  } /* cups_queues */

static void cups_default(char *def)
  {
  FILE  *f = NULL;
  pid_t  pid = -1;
  char   line[256], *c;
  def[0] = '\0';
#ifndef EZ_IOS
  { char *const argv[] = { "lpstat", "-d", NULL };
    f = read_start(argv, &pid); }
#endif
  if (f)
    {
    if (fgets(line, sizeof line, f) && (c = strrchr(line, ':')))
      {
      c++;
      while (*c == ' ')
        c++;
      c[strcspn(c, "\r\n")] = '\0';
      if (strlen(c) < 96 && safe_queue_name(c))
        (void)ez_strcpy_n(def, 96, c);
      }
#ifndef EZ_IOS
    read_done(f, pid);
#endif
    }
  } /* cups_default */

/* name -> the system queue it means; returns 1 and the queue, else 0 */
int cups_resolve(char *name, char *queue, int say)
  {
  static char  q[32][96];
  char         def[96], want[96], have[96];
  int          n = cups_queues(q, 32), j, hits[32], nh = 0, pick;

  if (!n || !name[0])
    return (0);
  squash(name, want, sizeof want);
  if (!want[0])
    return (0);
  for (j = 0; j < n; j++)
    if (!strcmp(name, q[j]))
      {
      (void)ez_strcpy_n(queue, 96, q[j]);
      return (1);
      }
  for (j = 0; j < n; j++)
    {
    squash(q[j], have, sizeof have);
    if (!strcmp(want, have))
      hits[nh++] = j;
    }
  if (!nh)
    for (j = 0; j < n; j++)
      {
      squash(q[j], have, sizeof have);
      if (strstr(have, want))
        hits[nh++] = j;
      }
  if (!nh)
    return (0);
  pick = hits[0];
  if (nh > 1)
    {
    cups_default(def);
    for (j = 0; j < nh; j++)
      if (!strcmp(q[hits[j]], def))
        pick = hits[j];
    if (say)
      {
      (void)printf("'%s' matches %d print queues:", name, nh);
      for (j = 0; j < nh; j++)
        (void)printf(" %s", q[hits[j]]);
      (void)printf("\n  using %s.  PRINTERNAME <queue> picks another.\n", q[pick]);
      }
    }
  (void)ez_strcpy_n(queue, 96, q[pick]);
  return (1);
  } /* cups_resolve */

/* 2.0: the printer name is remembered between sessions in ~/.EZScoring/.printername */
static char *printer_pref_path(void)
  {
  static char  path[TLEN];
  char        *home = getenv("HOME");
  (void)ez_sprintf(path, "%s/" EZ_DATA_DIR "/.printername", (ISchar(home)) ? home : ".");
  return (path);
  } /* printer_pref_path */

void save_printer_name(void)
  {
  char   dir[TLEN], *home = getenv("HOME");
  FILE  *f;
  (void)ez_sprintf(dir, "%s/" EZ_DATA_DIR, (ISchar(home)) ? home : ".");
  (void)mkdir(dir, 0755);
  f = fopen(printer_pref_path(), "w");
  if (f)
    {
    (void)fprintf(f, "%s\n", ez.printer_name);
    (void)fclose(f);
    }
  } /* save_printer_name */

void load_printer_name(void)
  {
  FILE  *f = fopen(printer_pref_path(), "r");
  char   line[TLEN];
  if (f)
    {
    if (fgets(line, sizeof line, f))
      {
      line[strcspn(line, "\r\n")] = '\0';
      if (line[0] && strlen(line) < TLEN)
        (void)ez_strcpy(ez.printer_name, line);
      }
    (void)fclose(f);
    }
  } /* load_printer_name */

void cups_list(void)
  {
  static char  q[32][96];
  char         def[96];
  int          n = cups_queues(q, 32), j;
  cups_default(def);
  if (!n)
    {
    (void)printf("No system print queues found.\n");
    return;
    }
  (void)printf("Print queues on this Mac (PRINTERNAME <queue> selects one):\n");
  for (j = 0; j < n; j++)
    (void)printf("  %s%s\n", q[j], strcmp(q[j], def) ? "" : "   (system default)");
  } /* cups_list */

/* 2.0: a print job is collected in a temporary file and handed to lpr when */
/* the job is closed, so a job with no output sends nothing (lpr refuses an  */
/* empty request) and says so                                                */
static char  print_tmp[512] = "";
static char  print_queue[96] = "";          /* "" = the default printer */

static FILE *open_print_job(const char *queue)
  {
  int          fd;
  FILE        *f;
  const char  *td = getenv("TMPDIR");
  (void)snprintf(print_tmp, sizeof print_tmp, "%s/ezscoring_print_XXXXXX", (td && *td) ? td : "/tmp");
  fd = mkstemp(print_tmp);
  if (fd < 0 || !(f = fdopen(fd, "w")))
    return ((FILE *) NULL);
  (void)snprintf(print_queue, sizeof print_queue, "%s", queue);
  return (f);
  } /* open_print_job */

/* returns 1 when a job was sent, 0 when there was nothing to print */
static int finish_print_job(FILE *f)
  {
  struct stat  st;
  int          sent = 0;

  (void)fclose(f);
  if (!stat(print_tmp, &st) && st.st_size > 0)
    {
#ifdef EZ_IOS
    /* the app prints the file with the system print sheet and deletes it */
    (void)printf("\001PRINT %s\n", print_tmp);
    (void)fflush(stdout);
    sent = 1;
    print_tmp[0] = '\0';
    return (sent);
#else
    lpr_file(print_queue, report_opts, print_tmp);
    sent = 1;
#endif
    }
  (void)remove(print_tmp);
  print_tmp[0] = '\0';
  return (sent);
  } /* finish_print_job */

/* 2.0: true while output goes to a print job (printer) rather than a file */
int printer_is_job(void)
  {
  return (ISfile(ez.printer) && printer_is_pipe);
  } /* printer_is_job */


/*****************************************************************************
/*            D E L I V E R _ P D F
/*
/*  Sends a finished PDF (label sheets) where print output goes: to the
/*  system printer named by PRINTERNAME, to the iPad print sheet, or, when
/*  PRINTERNAME is a file name, to that file with .pdf added.  1 on success.
/*****************************************************************************/
int deliver_pdf(const char *buf, long n)
  {
  char    queue_name[96], path[TLEN + 8];
  FILE   *f;
  int     fd, to_printer;
  const char *td = getenv("TMPDIR");

#ifdef EZ_IOS
  to_printer = 1;
#else
  to_printer = (!strcmp(ez.printer_name, "printer") || !strcmp(ez.printer_name, "lpr") ||
                (cups_resolve(ez.printer_name, queue_name, 0) && !strcmp(queue_name, ez.printer_name)));
#endif
  if (to_printer)
    {
    (void)snprintf(path, sizeof path, "%s/ezscoring_label_XXXXXX", (td && *td) ? td : "/tmp");
    fd = mkstemp(path);
    if (fd < 0 || !(f = fdopen(fd, "w")))
      {
      (void)eprintf("Could not create the print file.\n");
      return (0);
      }
    (void)fwrite(buf, 1, (size_t) n, f);
    (void)fclose(f);
#ifdef EZ_IOS
    (void)printf("\001PRINT %s\n", path);
    (void)fflush(stdout);
    (void)printf("Label sheets sent to the print sheet.\n");
#else
    if (!strcmp(ez.printer_name, "printer") || !strcmp(ez.printer_name, "lpr"))
      lpr_file("", label_opts, path);
    else
      lpr_file(queue_name, label_opts, path);
    (void)remove(path);
    (void)printf("Label sheets sent to the printer %s.\n", ez.printer_name);
#endif
    return (1);
    }
  if (!strcmp(ez.printer_name, DEFAULT_PRINTER_NAME))
    (void)ez_strcpy(path, "labels.pdf");
  else
    {
    (void)snprintf(path, sizeof path, "%s", ez.printer_name);
    if (strlen(path) < 4 || strcmp(path + strlen(path) - 4, ".pdf"))
      (void)ez_strcat(path, ".pdf");
    }
  if (!check_overwrite(path))
    return (0);
  if (!(f = fopen(path, "w")))
    {
    (void)eprintf("File failed to open. '%s'\n", path);
    return (0);
    }
  (void)fwrite(buf, 1, (size_t) n, f);
  (void)fclose(f);
  (void)printf("Label sheets saved as %s.\n", path);
  return (1);
  } /* deliver_pdf */


int open_printer(char *new_printer)
  {
  char  queue_name[96];
#ifdef DEBUG
  if (ez.debug) 
    (void) printf("after:  new_printer= '%s'\n", new_printer);
#endif
  /*  Check to see if existing print file is opened, if so close it */
  if (ISfile(ez.printer))
    {
    /* 2.4-r5: never send printer control characters down the lpr pipe */
    if ((!printer_is_pipe) && (!strcmp(ez.p_fname, ez.printer_name)))
      (void)fprintf(ez.printer, "%c", ez.std_print);
    if (printer_is_pipe)
      {
      if (finish_print_job(ez.printer))
        (void)printf("%s closed. (job sent to the system printer)\n", ez.p_fname);
      else
        (void)printf("%s closed. Nothing was printed: no report was produced while it was open.\n", ez.p_fname);
      }
    else
      {
      (void)fclose(ez.printer);
      (void)printf("%s closed.\n", ez.p_fname);
      }
    printer_is_pipe = 0;
    ez.printer = (FILE *) NULL;
    }
    
  if (new_printer == (char *) NULL)
    {
    ez.printer = (FILE *) NULL;
    ez.p_fname[0] = '\0'; 
    }
  else
    {
    (void)ez_strcpy(ez.p_fname, new_printer);
    if ((!strcmp(ez.p_fname, "printer")) || (!strcmp(ez.p_fname, "lpr")))
      { /* 2.4-r20: 'printer' (formerly 'lpr') pipes to the system     */
        /* print spooler formatted for US Letter portrait pages; the   */
        /* text filter paginates and condenses to fit 8.5 x 11         */
      (void)ez_strcpy(ez.p_fname, "printer");
      if ((ez.printer = open_print_job("")) != NULL)
        {
        printer_is_pipe = 1;
        (void)printf("%s opened. (pages print when it is closed)\n", ez.p_fname);
        }
      else
        ez.printer = (FILE *) NULL;
      }
    else if (cups_resolve(ez.p_fname, queue_name, 0) && !strcmp(queue_name, ez.p_fname))
      { /* 2.0: a named system print queue */
      if ((ez.printer = open_print_job(queue_name)) != NULL)
        {
        printer_is_pipe = 1;
        (void)printf("%s opened. (pages print when it is closed)\n", ez.p_fname);
        }
      else
        ez.printer = (FILE *) NULL;
      }
    else if (!strcmp(ez.p_fname, DEFAULT_PRINTER_NAME))
      {
      if ((ez.printer = fopen(ez.p_fname, "w")) != NULL)
        {
        (void)fprintf(ez.printer, "%c", ez.cnd_print);
        (void)printf("%s opened.\n", ez.p_fname);
        }
      else
        ez.printer = (FILE *) NULL;
      }
    else
      { 
      if (!ez.open_append && !check_overwrite(ez.p_fname))
        return(0);
      if ((ez.printer = fopen(ez.p_fname, ez.open_append ? "a" : "w")) != NULL)
        (void)printf("%s %s.\n", ez.p_fname, ez.open_append ? "opened for appending" : "opened");
      else
        ez.printer = (FILE *) NULL;
      }
    if (!ISfile(ez.printer))
      {
      ez.dprint = 0;
      (void)eprintf("File failed to open. '%s'\n", ez.p_fname) ;
      ez.p_fname[0] = '\0'; 
      }
    }
#ifdef DEBUG
  if (ez.debug) 
    (void)printf("(debug) file='%s' #=%d\n", ez.p_fname, (int) ez.printer);
#endif
  return (ISfile(ez.printer) ? 1 : 0);
  } /* open_printer */ 
  
