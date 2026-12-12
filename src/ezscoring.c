/*****************************************************************************
/*
/*                             E Z S C O R E
/*
/*       COPYRIGHT (c) 1993 Tim McCoy,  All rights reserved.
/*
/*   EZScoring (Gymnastics scoring for Personal Computers) Version 2.4
/*    Program concept, original and continued AMIGA/PC Code by
/*     Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111
/*
/*   RECONSTRUCTION (Version 2.4-r61, December 2026).  The change history of every
/*   revision (r9 onward) is in CHANGELOG.md; a "2.4-rNN" tag in a comment below
/*   marks the revision that introduced the code beside it.
/*
/*   The original ezscoring.c was lost with the Trinity volume.  This file
/*   was reconstructed from the surviving modules (editcmd.c, keyword.c,
/*   sendhelp.c, ezstat.c, srtprnt.c), the master header ezscoring.h (which
/*   preserved every function signature), and ezscoring.ext (which preserved
/*   the exact type of every global variable).  Behavior was inferred from
/*   the call sites in the surviving code; where the original behavior was
/*   not recoverable it is documented at the function involved.
/*
/*   2.4-r59: the shared variables are fields of one struct, ez (meet_state
/*   in ezscoring.h), and this file keeps only start-up, the command loop
/*   and the dispatcher.  The rest moved by responsibility: parse.c (tokens,
/*   name search, aliases), scoring.c (divisions, teams, competitors, scores,
/*   places), reports.c (STATistics, ZEROscores, ABOut), meetfile.c (meet
/*   files) and templates.c (templates and examples).
/*
/*****************************************************************************/

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>            /* mkdir for the ~/.EZScoring data dir  */
#include <sys/file.h>            /* flock for the instance check       */
#include <fcntl.h>
#include <dirent.h>              /* scandir for the LISt command       */
#include <time.h>                /* file dates for the LISt command    */
#ifndef EZ_IOS
#include <editline/readline.h>   /* line editing and history (libedit) */
#endif
#if defined(__APPLE__) && !defined(EZ_IOS)
#include <mach-o/dyld.h>         /* _NSGetExecutablePath, for the help */
#endif                           /* file fallback when run as an app   */

#include "ezscoring.h"
#include "countries.h"
#include "meetdb.h"
#include "cformat.h"
#include "editcmd.h"
#include "sendhelp.h"
#include "keyword.h"
#include "ezstat.h"
#include "srtprnt.h"
#include "meetfile.h"
#include "templates.h"
#include "reports.h"

static void load_help_mode(void);      /* 2.4-r42 */

/* 2.4-r38: messages name a file by its leaf (newmeet.ez2), never its path; */
/* 2.4-r59: ez_leaf, shared by the engine files (leaf is an iOS SDK name) */
const char *ez_leaf(const char *p)
  {
  const char  *s = strrchr(p, (int) '/');
  return ((s) ? s + 1 : p);
  } /* ez_leaf */

/*****************************************************************************
/*
/*            T H E   M E E T   S T A T E
/*
/*  2.4-r59: the one meet_state (ezscoring.h) and its starting values; a
/*  field not named here starts at zero, NULL or "".
/*
/*****************************************************************************/
meet_state ez =
  {
  .highscore         = 10.0,
  .breakit           = 1,
  .method            = AMETHOD,
  .team_scores_count = 3,
  .update_limit      = 20,
  .outputformat      = ORIG,
  .cols              = 80,
  .page              = 10,
  .screensize        = 999,
  .nrows             = 24,
  .extra_lines       = 1,
  .cnd_print         = 15,
  .std_print         = 18,
  .label_width       = 40,
  .label_columns     = 1,
  .label_indent      = 3,
  .autohelp          = 1,
  };


/*****************************************************************************
/*            C H E C K _ O V E R W R I T E
/*
/*  Returns 1 when it is safe to write filename (no existing file, or
/*  the user approved overwriting it).
/*****************************************************************************/
int check_overwrite(char *filename)
  {
  FILE  *f;

  f = fopen(filename, "r");
  if (!ISfile(f))
    return (1);
  (void)fclose(f);
  (void)printf("File '%s' already exists.  Overwrite it?\n", ez_leaf(filename));
  return (continue_y_n());
  } /* check_overwrite */

/*****************************************************************************
/*            C O N T I N U E _ Y _ N
/*
/*  Prompt for confirmation.  Anything except a leading n/N/q/Q (or end
/*  of input) continues, so a bare return also continues, which is what
/*  the screen paging in tprintf expects.
/*****************************************************************************/
int continue_y_n(void)
  {
  static char  resp[ILEN];
  char        *t;

  (void)printf("Continue? (y/n) : ");
  (void)fflush(stdout);
  if (!ISchar(fgets(resp, ILEN, stdin)))
    return (0);
  for (t = resp; *t && isspace((unsigned char) *t); t++)
    {
    }
  return (!((*t == 'n') || (*t == 'N') || (*t == 'q') || (*t == 'Q')));
  } /* continue_y_n */

/*****************************************************************************
/*            C L O S E _ D O W N
/*
/*  The purge operation: release every competitor, team and division
/*  and reset the meet to an empty state.  Program settings, events,
/*  aliases and the help text survive a purge.
/*****************************************************************************/

int close_down(void)
  {
  comp_ptr  c, nextc;
  team_ptr  t, nextt;
  div_ptr   d, nextd;

  c = ez.first_comp;
  while (IScomp(c))
    {
    nextc = c->next_comp;
    free(c->customno);
    free(c->name);
    free(c->scores);
    free(c->epos);
    free(c);
    c = nextc;
    }
  ez.first_comp = ez.ucomp = CNIL;

  t = ez.first_team;
  while (ISteam(t))
    {
    nextt = t->td_next;
    free(t->td_name);
    free(t->td_info);
    free(t);
    t = nextt;
    }
  ez.first_team = ez.uteam = ez.tname = TNIL;

  d = ez.first_div;
  while (ISdiv(d))
    {
    nextd = d->td_next;
    free(d->td_name);
    free(d->td_info);
    free(d);
    d = nextd;
    }
  ez.first_div = ez.udiv = ez.dname = DNIL;

  if (ez.sort_ptr)
    free(ez.sort_ptr);
  ez.sort_ptr = (comp_ptr *) NULL;
  ez.sort_ptr_len = 0;

  ez.divcount = ez.teamcount = 0;
  ez.full_name_len = ez.last_name_len = ez.team_len = ez.div_len = 0;
  ez.first_base = 0;
  ez.needs_to_update = 0;
  ez.update_count = 0;
  ez.current_template[0] = '\0';
  (void)printf("All meet data purged.\n");
  return (1);
  } /* close_down */

/*****************************************************************************
/*            I N I T I A L I Z E
/*****************************************************************************/
static int initialize(int argc, char *argv[])
  {
  int  j;

  /* string settings are malloc'd because the keyword handlers free()  */
  /* them when the user changes them                                   */
  ez.update_file = (char *) malloc(strlen("ezscoring.dat") + 1);
  (void)ez_strcpy_fit(ez.update_file, "ezscoring.dat");
  ez.help_filename = (char *) malloc(strlen("ezscoring.hlp") + 1);
  (void)ez_strcpy_fit(ez.help_filename, "ezscoring.hlp");
  ez.host_location = (char *) malloc(1);
  ez.host_location[0] = '\0';
  ez.meet_title = (char *) malloc(1);
  ez.meet_title[0] = '\0';

  (void)ez_strcpy(ez.printer_name, DEFAULT_PRINTER_NAME);
  load_printer_name();                  /* 2.0: the printer chosen last time */
  load_help_mode();                     /* 2.4-r42: short or long help */
  ez.p_fname[0]  = '\0';
  ez.password[0] = '\0';
  ez.buffer[0]   = '\0';
  ez.lineptr = ez.linestart = ez.buffer;

  (void)ez_strcpy(ez.e_names[0], "AA");
  ez.e_names_len[0] = strlen(ez.e_names[0]);
  for (j = 0; j <= MAXEVENTS; j++)   /* 2.4-r61: one slot past MAXEVENTS, like e_names */
    ez.low[j] = 0.0;

  ez.cmdln_info[0] = '\0';
  for (j = 0; j < argc; j++)
    {
    if ((strlen(ez.cmdln_info) + strlen(argv[j]) + 2) < TLEN)
      {
      (void)ez_strcat(ez.cmdln_info, argv[j]);
      (void)ez_strcat(ez.cmdln_info, " ");
      }
    }

#if defined(__APPLE__) && !defined(EZ_IOS)
  /* 2.4-r11: when there is no ezscoring.hlp in the working directory    */
  /* fall back to the copy that lives beside the executable, so the    */
  /* /Applications bundle finds its help no matter where it is run     */
  {
  FILE      *hf = fopen(ez.help_filename, "r");
  char       exe[TLEN * 4];
  uint32_t   exesize = (uint32_t) sizeof(exe);
  char      *slash;
  if (hf)
    (void)fclose(hf);
  else if (_NSGetExecutablePath(exe, &exesize) == 0)
    {
    slash = strrchr(exe, (int) '/');
    if (ISchar(slash))
      {
      *slash = '\0';
      (void)ez_strcat(exe, "/ezscoring.hlp");
      hf = fopen(exe, "r");
      if (ISfile(hf))
        {
        (void)fclose(hf);
        free(ez.help_filename);
        ez.help_filename = (char *) malloc(strlen(exe) + 1);
        if (ISchar(ez.help_filename))
          (void)ez_strcpy_fit(ez.help_filename, exe);
        }
      }
    }
  }
#endif
  return (1);
  } /* initialize */

/* 2.4-r42: HELPMode [short|long]: short help prints only the first         */
/* sentence of a topic; the choice is remembered in .EZScoring/.helpmode.        */
static char *help_mode_path(void)
  {
  static char  path[TLEN];
  char        *home = getenv("HOME");
  (void)ez_sprintf(path, "%s/" EZ_DATA_DIR "/.helpmode", (ISchar(home)) ? home : ".");
  return (path);
  } /* help_mode_path */

static void load_help_mode(void)
  {
  FILE  *f = fopen(help_mode_path(), "r");
  char   w[16];
  if (f)
    {
    if (fgets(w, sizeof w, f))
      ez.help_short = (!strncmp(w, "short", 5));
    (void)fclose(f);
    }
  } /* load_help_mode */

static int help_mode_cmd(char *line, int j)
  {
  static char  mtok[ILEN];
  FILE        *f;
  if (gettoken(line, mtok, &j, 0))
    {
    (void)lowercase(mtok);
    if (!strncmp(mtok, "short", MAX(strlen(mtok), 1)))
      ez.help_short = 1;
    else if (!strncmp(mtok, "long", MAX(strlen(mtok), 1)))
      ez.help_short = 0;
    else
      {
      (void)eprintf("HELPMode short or long expected, not '%s'.\n", mtok);
      return (0);
      }
    }
  else
    ez.help_short = !ez.help_short;              /* no word: toggle */
  f = fopen(help_mode_path(), "w");
  if (f)
    {
    (void)fprintf(f, "%s\n", (ez.help_short) ? "short" : "long");
    (void)fclose(f);
    }
  (void)printf("Help is now %s.%s\n", (ez.help_short) ? "short (first sentence of each topic)" : "long (full text)",
               (ez.help_short) ? "  HELPMode long shows everything." : "");
  return (1);
  } /* help_mode_cmd */

/*****************************************************************************
/*            I N S T A N C E   L O C K   ( 2 . 4 - r 2 8 )
/*
/*  Two copies of EZScoring working in the same directory would both
/*  auto save to the same data file and silently overwrite each other.
/*  A kernel lock on .ezscoring.lock detects this; the lock is released
/*  automatically when the process ends, however it ends.
/*****************************************************************************/
static int lock_fd = -1;

static void acquire_instance_lock(void)
  {
#ifdef EZ_IOS
  return;                      /* one app instance: no lock file needed */
#else
  char  pbuf[32];

  lock_fd = open(".ezscoring.lock", O_CREAT | O_RDWR, 0644);
  if (lock_fd < 0)
    return;                    /* unwritable directory: skip the check */
  if (flock(lock_fd, LOCK_EX | LOCK_NB))
    {
    (void)printf("Another EZScoring is already running in this directory;\n");
    (void)printf("both would save to the same data file.  Run anyway?\n");
    if (!continue_y_n())
      {
      (void)printf("%s done.\n", PGM);
      exit(0);
      }
    return;                    /* continuing without the lock */
    }
  (void)ez_sprintf(pbuf, "%d\n", (int) getpid());
  (void)ftruncate(lock_fd, 0);
  (void)write(lock_fd, pbuf, strlen(pbuf));
#endif
  } /* acquire_instance_lock */

/*****************************************************************************
/*            Q U I T _ S E Q U E N C E
/*****************************************************************************/
static int quit_sequence(void)
  {
  if (ez.needs_to_update)
    {
    (void)ez_wprintf("Scores have been altered do you want to update first?\n");
    if (continue_y_n())
      {
      if (!save_to_working_file())
        {
        (void)tprintf("Could NOT update output file.  Quit cancelled.\n");
        return (0);
        }
      }
    }
  (void)printf("%s done.\n", PGM);
  return (1);
  } /* quit_sequence */

/*****************************************************************************
/*            S U G G E S T _ C O M M A N D
/*
/*  A first word that is neither a command nor a competitor name may be a
/*  mistyped command.  The command names come from the topics in the help
/*  file; a word within one or two typing slips of a name (a letter added,
/*  dropped, changed or two swapped, comparing against the full name or its
/*  leading part, since commands may be abbreviated) is offered back as
/*  'Did you mean ...?'.  The best guess, with the rest of the line kept,
/*  is handed to the front end to place in the command line for
/*  resubmitting: a window front end reads the line '\001EDIT <text>', the
/*  terminal puts it in the line editor.  Nothing is ever run.
/*****************************************************************************/
static char  pending_edit[TLEN] = "";

#ifndef EZ_IOS
static int ez_prefill(const char *text, int count)
  {
  (void)text; (void)count;
  if (pending_edit[0])
    (void)rl_insert_text(pending_edit);
  pending_edit[0] = '\0';
  rl_startup_hook = NULL;
  return (0);
  } /* ez_prefill */
#endif

static int slip_distance(const char *a, int na, const char *b, int nb)
  {
  int  d[66][66], i, j, c, m;

  if (na > 64 || nb > 64)
    return (99);
  for (i = 0; i <= na; i++)
    d[i][0] = i;
  for (j = 0; j <= nb; j++)
    d[0][j] = j;
  for (i = 1; i <= na; i++)
    for (j = 1; j <= nb; j++)
      {
      c = (a[i - 1] == b[j - 1]) ? 0 : 1;
      m = d[i - 1][j] + 1;
      if (d[i][j - 1] + 1 < m)
        m = d[i][j - 1] + 1;
      if (d[i - 1][j - 1] + c < m)
        m = d[i - 1][j - 1] + c;
      if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] &&
          d[i - 2][j - 2] + 1 < m)
        m = d[i - 2][j - 2] + 1;           /* two letters swapped */
      d[i][j] = m;
      }
  return (d[na][nb]);
  } /* slip_distance */

static void suggest_command(char *line, char *word, int rest_offset)
  {
  static char  names[160][24], shown[160][24];
  static int   nnames = -1;
  char         lw[64], buf[256];
  int          j, k, nw = (int) strlen(word), limit, best = 99, dist[160];
  int          nhit = 0, hit[3] = { -1, -1, -1 };
  FILE        *f;

  if (nw < 3 || nw > 20)
    return;
  for (j = 0; j < nw; j++)
    if (!isalpha((unsigned char) word[j]))
      return;
    else
      lw[j] = (char) tolower((unsigned char) word[j]);
  lw[nw] = '\0';
  if (nnames < 0)
    { /* the topics of the help file are the command names */
    nnames = 0;
    f = fopen(ez.help_filename, "r");
    if (ISfile(f))
      {
      while (fgets(buf, sizeof buf, f) && nnames < 160)
        {
        char  *q;
        int    n;
        if (buf[0] != '\'' || !isalpha((unsigned char) buf[1]))
          continue;
        q = strchr(buf + 1, '\'');
        if (!q)
          continue;
        n = (int) (q - buf - 1);
        if (n < 3 || n > 23)
          continue;
        (void)strncpy(shown[nnames], buf + 1, (size_t) n);
        shown[nnames][n] = '\0';
        for (k = 0; k < n; k++)
          names[nnames][k] = (char) tolower((unsigned char) shown[nnames][k]);
        names[nnames][n] = '\0';
        nnames++;
        }
      (void)fclose(f);
      }
    }
  limit = (nw >= 6) ? 2 : 1;
  for (j = 0; j < nnames; j++)
    {
    int  nn = (int) strlen(names[j]), n, dd, best_here = 99;
    if (names[j][0] != lw[0])               /* the first letter is rarely the slip */
      {
      dist[j] = 99;
      continue;
      }
    for (n = nw - 1; n <= nw + 1; n++)     /* the whole name or its leading part */
      {
      if (n < 1)
        continue;
      if (n > nn)
        n = nn;
      dd = slip_distance(lw, nw, names[j], n);
      if (dd < best_here)
        best_here = dd;
      if (n == nn)
        break;
      }
    dist[j] = best_here;
    if (best_here < best)
      best = best_here;
    }
  if (best > limit || best == 0)
    return;
  { /* the names at the best distance, nearest in length first */
  int  order[160], no = 0, t;
  for (j = 0; j < nnames; j++)
    if (dist[j] == best)
      {
      for (t = no; t > 0 && abs((int) strlen(names[order[t - 1]]) - nw) > abs((int) strlen(names[j]) - nw); t--)
        order[t] = order[t - 1];
      order[t] = j;
      no++;
      }
  for (t = 0; t < no && nhit < 3; t++)
    hit[nhit++] = order[t];
  }
  (void)printf("Did you mean ");
  for (k = 0; k < nhit; k++)
    (void)printf("%s%s", (k) ? ((k == nhit - 1) ? " or " : ", ") : "", shown[hit[k]]);
  (void)printf("?\n");
  (void)ez_sprintf(buf, "%s%s%s", names[hit[0]], (line[rest_offset]) ? " " : "", line + rest_offset);
  if (!isatty(fileno(stdout)))
    (void)printf("\001EDIT %s\n", buf);
  else
    (void)strncpy(pending_edit, buf, TLEN - 1);
  } /* suggest_command */

/*****************************************************************************
/*            D I S P A T C H
/*
/*  Process one interactive line that was not a long form keyword:
/*    <file        read commands from a file        >[file]  save data
/*    /string      find a competitor by name        ?        help
/*    #            comment                          c d e t x  editcmd
/*    <comp#> <score>|[ judge ...] ...              score entry
/*****************************************************************************/
static int dispatch(char *line)
  {
  int    j;
  char  *b;

  for (b = line; *b && isspace((unsigned char) *b); b++)
    {
    }
  if (!*b)
    return (1);
  { /* 2.4-r30: trailing blanks never matter ('233 ' is the search '233') */
  size_t  n = strlen(b);
  while (n && isspace((unsigned char) b[n - 1]))
    b[--n] = '\0';
  }
  switch (*b)
    {
  case '<' :
    j = 0;
    if (gettoken(b + 1, ez.utoken, &j, 0))
      (void)read_meet_file(ez.utoken);     /* same path rules as REAd */
    else if (last_meet_name(ez.utoken, sizeof ez.utoken))
      { /* 2.4-r37: '<' alone offers the last meet read or saved; Return reads it */
      static char  sbuf[TLEN * 2 + 4];
      char        *nm = ez.utoken, *dot;
      { /* 2.4-r40: a meet inside the meet folder shows by name; match the folder by */
        /* its name (the path may be spelled /private/var... or /var...)             */
        char  *m = strstr(nm, "/Meets/");
        if (!m)
          m = strstr(nm, "/.EZScoring/");
        if (m)
          nm = strchr(m + 1, '/') + 1;
      }
      dot = strrchr(nm, (int) '.');
      if (ISchar(dot) && !strcmp(dot, ".ez2") && nm == ez.utoken + (nm - ez.utoken) && !strchr(nm, '/'))
        *dot = '\0';
      (void)printf("Did you mean \"< %s\"?\n", nm);
      (void)ez_sprintf(sbuf, "< %s", nm);
      if (!isatty(fileno(stdout)))
        (void)printf("\001EDIT %s\n", sbuf);
      else
        (void)strncpy(pending_edit, sbuf, TLEN - 1);
      }
    else
      (void)eprintf("File name required (no last meet is remembered yet).\n");
    break;
  case '>' :
    j = 0;
    if (gettoken(b + 1, ez.utoken, &j, 0))
      (void)save_meet_file(ez.utoken);     /* same path rules as SAVe */
    else
      (void)save_to_working_file();
    break;
  case '/' :
    (void)search_for(b + 1);
    break;
  default  :
    if (isdigit((unsigned char) *b))
      { /* score entry for a competitor */
      j = 0;
      (void)gettoken(b, ez.utoken, &j, 0);
      { /* 2.0: a lone number (no scores after it) is a search, as '/ <number>' */
      char  *rest = b + j;
      while (*rest && isspace((unsigned char) *rest))
        rest++;
      if (!*rest)
        {
        (void)search_for(b);
        break;
        }
      }
      SETucomp(atoi(ez.utoken));
      if (IScomp(ez.ucomp))
        (void)set_score(ez.ucomp, b + j);
      else
        (void)eprintf("Competitor %s is not found.\n", ez.utoken);
      }
    else
      {
      j = 0;
      (void)gettoken(b, ez.utoken, &j, 0);
      (void)lowercase(ez.utoken);
      if (!strncmp(ez.utoken, "statistics", MAX(strlen(ez.utoken), 4)))
        (void)statistics_cmd(b, j);
      else if (!strncmp(ez.utoken, "list", MAX(strlen(ez.utoken), 3)))
        (void)list_meet_files();
      else if (!strncmp(ez.utoken, "delfile", MAX(strlen(ez.utoken), 3)))
        {
        if (gettoken(b, ez.utoken, &j, 0))
          (void)del_meet_file(ez.utoken);
        else
          (void)eprintf("File name required.\n");
        }
      else if (!strncmp(ez.utoken, "about", MAX(strlen(ez.utoken), 2)))
        (void)about_cmd(b, j);
      else if (!strncmp(ez.utoken, "helpmode", MAX(strlen(ez.utoken), 5)))
        (void)help_mode_cmd(b, j);          /* 2.4-r42 */
      else if (!strncmp(ez.utoken, "zeroscores", MAX(strlen(ez.utoken), 4)))
        (void)zero_scores_cmd(b, j);        /* 2.4-r41 */
      else if (!strncmp(ez.utoken, "events", MAX(strlen(ez.utoken), 2)))
        { /* 2.4-r8: EVent(s) is accepted as the word form of 'e';     */
          /* editcmd alone would read the 'vent' as event number 0     */
        static char ebuf[TLEN];
        (void)ez_sprintf(ebuf, "e %s", b + j);
        (void)editcmd(ebuf);
        }
      else if (!strncmp(ez.utoken, "comp", MAX(strlen(ez.utoken), 4)) ||
               !strncmp(ez.utoken, "scratch", MAX(strlen(ez.utoken), 3)))
        { /* 2.4: COMP is the word form of 'c' and SCRatch of 'x' */
        static char wbuf[TLEN];
        (void)ez_sprintf(wbuf, "%c %s", (ez.utoken[0] == 'c') ? 'c' : 'x', b + j);
        (void)editcmd(wbuf);
        }
      else if ((strlen(ez.utoken) > 1) && (ez.utoken[0] != '#') && (ez.utoken[0] != '?') &&
               !(strlen(ez.utoken) >= 4 && !strncmp("fields", ez.utoken, strlen(ez.utoken))))
        {
        if (!search_for(b))     /* 2.0: not a command: search for it, as '/ <text>' */
          suggest_command(b, ez.utoken, j);
        }
      else
        (void)editcmd(b); /* handles ? # c d e t x and reports the rest */
      }
    break;
    }
  return (1);
  } /* dispatch */

/*****************************************************************************
/*            R U N _ T Y P E D _ L I N E
/*
/*  2.0: a typed line may hold several commands separated by ';'.  The
/*  line is split at each ';' that is outside quotes (a quote opens only at
/*  the start of a word, as in gettoken), and every piece runs exactly as if
/*  it had been typed on its own line.  Returns 1 when the program should end.
/*****************************************************************************/
static int run_typed_line(char *line);

/* 1 when s holds a ';' outside quotes (the same rule run_typed_line splits by) */
static int has_separator(const char *s)
  {
  char  q = '\0';
  int   at_word = 1;

  for (; *s; s++)
    {
    if (q)
      {
      if (*s == q)
        q = '\0';
      }
    else if (at_word && (*s == '"' || *s == '\''))
      q = *s;
    else if (*s == ';')
      return (1);
    at_word = (!q && (*s == ' ' || *s == '\t'));
    }
  return (0);
  } /* has_separator */

static int alias_depth = 0;     /* an alias that expands into itself stops here */
static int alias_abort = 0;     /* set when the depth limit stops a runaway alias */

static int run_one_command(char *cmd)
  {
  char  *expanded;
  int    k;

  if (!alias_depth)
    alias_abort = 0;
  else if (alias_abort)
    return (0);
  ez.lineptr = ez.linestart = ez.buffer;
  ez.paged_count = 0;
  if (!cmd[0])
    return (0);
  expanded = alias_expand(cmd);
  if (expanded != cmd)
    {
    (void)ez_strcpy_n(cmd, TLEN, expanded);
    if (has_separator(cmd))
      { /* an alias holding several commands runs them in turn, as typed */
      if (alias_depth >= 8)
        {
        (void)eprintf("Aliases nested too deeply.\n");
        alias_abort = 1;
        return (0);
        }
      alias_depth++;
      k = run_typed_line(cmd);
      alias_depth--;
      return (k);
      }
    }
  if (meet_file_cmd(cmd))           /* SAVe and REAd come first */
    return (0);
  k = process_keyword(cmd);
  if (k > 100)
    { /* the quit keyword */
    if (quit_sequence())
      return (1);
    }
  else if (!k)
    (void)dispatch(cmd);
  return (0);
  } /* run_one_command */

static int run_typed_line(char *line)
  {
  char         all[TLEN];     /* not static: an alias may run a line inside a line */
  char        *seg, *c;
  char         q = '\0';
  int          at_word = 1;

  (void)strncpy(all, line, TLEN - 1);
  all[TLEN - 1] = '\0';
  seg = all;
  for (c = all; ; c++)
    {
    if (q && *c)              /* 2.4-r43: an unclosed quote ends at the end of the line */
      {
      if (*c == q)
        q = '\0';
      }
    else if (at_word && (*c == '"' || *c == '\''))
      q = *c;
    else if (*c == ';' || *c == '\0')
      {
      int  last = (*c == '\0');
      *c = '\0';
      while (*seg == ' ' || *seg == '\t')
        seg++;
      if (*seg)
        {
        (void)ez_strcpy_n(line, TLEN, seg);    /* the engine's own routines read the global line buffer */
        if (run_one_command(line))
          return (1);
        }
      if (last)
        break;
      seg = c + 1;
      at_word = 1;
      continue;
      }
    at_word = (*c == ' ' || *c == '\t');
    }
  return (0);
  } /* run_typed_line */

/*****************************************************************************
/*            M A I N
/*****************************************************************************/
#ifdef EZ_IOS
#define main ez_main            /* the app runs the engine on a thread */
#endif

int main(int argc, char *argv[])
  {
  int    j;

  /* 2.4-r12: when stdout is a pipe (the GUI app), line buffer it so  */
  /* output and prompts reach the window as they are produced         */
  if (!isatty(fileno(stdout)))
    (void)setvbuf(stdout, (char *) NULL, _IOLBF, 0);

  (void)initialize(argc, argv);
  /* 2.0: 'ezscoring -import old.ez [name]' converts a text meet to a SQLite  */
  /* meet in ~/.EZScoring (default name: the file's base name) and exits     */
  if (argc >= 3 && !strcmp(argv[1], "-import"))
    {
    char  base[TLEN], *sl, *dt;
    (void)ez_sprintf(ez.buffer, "\"%s\"", argv[2]);
    if (!process_file(ez.buffer))
      return (1);
    (void)ez_strcpy(base, (argc > 3) ? argv[3] : ((sl = strrchr(argv[2], '/')) ? sl + 1 : argv[2]));
    if (argc <= 3 && (dt = strrchr(base, '.')))
      *dt = '\0';
    return (save_meet_file(base) ? 0 : 1);
    }
  acquire_instance_lock();
  credits();
  (void)printf("Enter '?' for the single character commands, 'help' for all topics.\n\n");

  /* any file named on the command line is read as meet data */
  for (j = 1; j < argc; j++)
    {
    (void)ez_sprintf(ez.buffer, "%s", argv[j]);
    (void)process_file(ez.buffer);
    }

  for (;;)
    {
#ifndef EZ_IOS
    if (isatty(fileno(stdin)))
      { /* interactive: libedit supplies backspace, arrows and history */
      char  *eline;
      if (pending_edit[0])
        rl_startup_hook = ez_prefill;
      eline = readline(PGM "> ");
      if (!ISchar(eline))
        { /* end of input behaves like quit */
        (void)quit_sequence();
        break;
        }
      (void)strncpy(ez.buffer, eline, TLEN - 1);
      ez.buffer[TLEN - 1] = '\0';
      if (ez.buffer[0])
        add_history(ez.buffer);
      free(eline);
      }
    else
#endif
      { /* piped or redirected input reads plainly; no prompt is       */
        /* printed (2.4-r17) - the GUI window has its own input field  */
      if (!ISchar(fget_data(stdin, ez.buffer)))
        {
        (void)quit_sequence();
        break;
        }
      }
    if (run_typed_line(ez.buffer))
      break;
    }
  return (0);
  } /* main */
