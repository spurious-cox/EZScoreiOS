/*****************************************************************************
/*
/*                             S R T P R N T
/*
/*       COPYRIGHT (c) 1993 Tim McCoy,  All rights reserved.
/*
/*   EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.x
/*    Program concept, original and continued AMIGA/PC Code by
/*     Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
/*
/*****************************************************************************/

#include <stdlib.h>
#include <stdio.h> 
#include <string.h>         
#include <ctype.h>
#include <sys/stat.h>
#include <stdarg.h>



/*****************************************************************************
/*
/*            E X T E R N A L   F U N C T I O N S 
/*
/*****************************************************************************/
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
                   
/*****************************************************************************
/*
/*                     G L O B A L    D E C L A R A T I O N S
/*
/*****************************************************************************/
 
FILE        *data    = (FILE *) 0L;
FILE        *printer = (FILE *) 0L;
static       char labelline[256];
static       int  printer_is_pipe = 0;  /* 2.4-r5: set when printer is a */
                                        /* pipe to the lpr spooler       */

#include "ezscoring.ext"

/*****************************************************************************
/*
/*            L O C A L   F U N C T I O N S
/*
/*****************************************************************************/

/* 2.4-r21: report columns are sized by the event name (EZScoring scores */
/* any event based competition, so names set the natural width) with a */
/* floor of the widest possible data, plus a two space separator.      */
/* 2.4-r23: the data floor follows the highscore setting; the all      */
/* around column allows for the sum over every event.                  */

/* widest score column k can hold, e.g. "10.000" = 6 characters */
static int data_width(int k)
  {
  static char  t[40];
  double       maxv = highscore;
  if (k == eventcount)              /* the all around sums the events */
    maxv *= (double) ((eventcount) ? eventcount : 1);
  (void)ez_sprintf(t, "%.3lf", maxv);
  return ((int) strlen(t));
  }

/* width of the place field that may share the cell ("112thT") */
#define PLACE_WIDTH 6

static int colw(int k, int withplace)
  {
  int  dm = data_width(k) + ((withplace) ? (PLACE_WIDTH + 1) : 0);
  int  w  = e_names_len[k];
  if (w < dm)
    w = dm;
  return (w + 2);
  }

static int place_width(int k)
  {
  return (colw(k, 1) - data_width(k) - 1);
  }

/*****************************************************************************
/*            C R E D I T S 
/*****************************************************************************/
void credits(void)
  {
  /* 2.4-r16: shareware registration and mailing address removed; the */
  /* copyright year now includes the 2026 restored edition            */
  paged_count = 0;
  (void)tprintf("\n%s (Competition event scoring on macOS, iOS) Version %s\n", PGM, VERSION);
  (void)tprintf("   Tim McCoy, Mission Viejo, CA\n");
  (void)tprintf("   Copyright (c) 1993, 2026 Tim McCoy.  All rights reserved.\n");
  (void)tprintf("\n");
  } /* credits */

/* 2.4-r45: the CREDits command also tells how the program came about */
void background(void)
  {
  static const char  *story[] =
    {
    "   In 1990 my preteen daughter started gymnastics at a local gym.  As she",
    "   progressed in ability she started entering internal gym competitions. As",
    "   the gym progressed they started entering meets with other clubs. Back then",
    "   scoring was all done by hand or rudimentary spreadsheets. EZScore began in",
    "   1993 as a gymnastics scoring program. It was birthed on Amiga, and",
    "   transitioned to Apple Macintosh for portability, written and copyrighted",
    "   by me. It scored competitions from a command line: events, divisions and",
    "   teams were defined first, scores were typed against competitor numbers,",
    "   and reports (standings, awards, labels, rosters) came out as text. I sold",
    "   a few copies, and even went to other club locations to do scoring.",
    "   Eventually my daughter stopped gymnastics and EZScore languished.",
    "",
    "   In 2026 the program was brought back and renamed EZScoring because it was",
    "   changed to permit other points based competitions besides the original",
    "   gymnastics.  EZScoring now uses a modern SQLite database with the '.ez2'",
    "   extension but also accepts, imports and exports plain text files with the",
    "   '.ez' extension, and is used for program templates and examples. Every",
    "   meet is then converted '.ez2' for saves and reuse. It is both a native Mac",
    "   app and iPad app built on the same scoring engine.",
    NULL
    };
  int  q;
  for (q = 0; story[q]; q++)
    (void)tprintf("%s\n", story[q]);
  (void)tprintf("\n");
  } /* background */

/*****************************************************************************
/*            D E L E T E _ C O M P _ M E M B E R 
/*****************************************************************************/
int delete_comp_member(comp_ptr comp)
  {
  /* (void)printf(" delete_comp_member\n"); */
  if ((comp != first_comp) && (comp != first_comp->last_comp))
    { /* if not first or last member */
    comp->prev_comp->next_comp = comp->next_comp;
    comp->next_comp->prev_comp = comp->prev_comp;
    }
  else
    {
    if (comp == first_comp)
      { /* if first member */
      if (IScomp(comp->next_comp))
        {
        comp->next_comp->last_comp = first_comp->last_comp;
        first_comp = comp->next_comp;
        first_comp->prev_comp = CNIL;
        }
      else
        first_comp = CNIL;
      }
    if ((first_comp) && (comp == first_comp->last_comp))
      { /* if last member */
      if (IScomp(comp->prev_comp))
        {
        first_comp->last_comp = comp->prev_comp;
        comp->prev_comp->next_comp = CNIL;
        }
      }
    }

  free(comp->customno);
  free(comp->name);
  free(comp->scores);
  free(comp->epos);
  free(comp);
  return (1);
  } /* delete_comp_member */

/*****************************************************************************
/*            D E L E T E _ D I V _ M E M B E R 
/*****************************************************************************/
int delete_div_member(comp_ptr comp)
  {
  comp_ptr      temp;
  /* (void)printf(" delete_div_member\n"); */

  udiv = comp->div_info;
  if (ISdiv(udiv))
    {
    temp = udiv->first_member;
    while ((IScomp(temp)) && (temp != comp))
      temp = temp->next_div;
    if (comp == temp)
      {
      if ((comp != udiv->first_member) && (comp != udiv->last_member))
        { /* if not first or last member */
        comp->prev_div->next_div = comp->next_div;
        comp->next_div->prev_div = comp->prev_div;
        }
      else
        {
        if (comp == udiv->first_member)
          { /* if first member */
          if (IScomp(comp->next_div))
            {
            comp->next_div->prev_div = CNIL;
            udiv->first_member = comp->next_div;
            }
          else
            udiv->first_member = CNIL;
          }
        if (comp == udiv->last_member)
          { /* if last member */
          if (IScomp(comp->prev_div))
            {
            comp->prev_div->next_div = CNIL;
            udiv->last_member = comp->prev_div;
            }
          else
            udiv->last_member = CNIL;
          }
        }
      udiv->td_members--;
      return (1);
      }
    }
  return (0);
  } /* delete_div_member */

/*****************************************************************************
/*            D E L E T E _ T E A M _ M E M B E R 
/*****************************************************************************/
int delete_team_member(comp_ptr comp)
  {
  comp_ptr      temp;
  /* (void)printf(" delete_team_member\n"); */

  uteam = comp->team_info;
  if (ISteam(uteam))
    {
    temp = uteam->first_member;
    while ((IScomp(temp)) && (temp != comp))
      temp = temp->next_team;
    if (comp == temp)
      {
      if ((comp != uteam->first_member) && (comp != uteam->last_member))
        { /* if not first or last member */
        comp->prev_team->next_team = comp->next_team;
        comp->next_team->prev_team = comp->prev_team;
        }
      else
        {
        if (comp == uteam->first_member)
          { /* if first member */
          if (IScomp(comp->next_team))
            {
            comp->next_team->prev_team = CNIL;
            uteam->first_member = comp->next_team;
            }
          else
            uteam->first_member = CNIL;
          }
        if (comp == uteam->last_member)
          { /* if last member */
          if (IScomp(comp->prev_team))
            {
            comp->prev_team->next_team = CNIL;
            uteam->last_member = comp->prev_team;
            }
          else
            uteam->last_member = CNIL;
          }
        }
      uteam->td_members--;
      return (1);
      }
    }
  return (0);
  } /* delete_team_member */
                
/*****************************************************************************
/*            D I S P L A Y _ E V E N T S 
/*****************************************************************************/
int display_events(comp_ptr comp)
  {
  int     j, k;
  /* (void)printf(" display_events\n"); */
                
  if ((ISdiv(comp->div_info)) && (ISteam(comp->team_info)))
    {
    if (!tprintf("  %03d %10s '%s' [%d.%d] '%s' [%d] %s\n", 
                  comp->comp_number, 
                  comp->customno, 
                  comp->name, 
                  comp->div_info->td_number,
                  comp->div_info->td_subnumber, 
                  comp->div_info->td_name, 
                  comp->team_info->td_number, 
                  comp->team_info->td_name))
      return (0);
    for ( j = k = 0; j < (eventcount * 2); j += 2, k++)
      {
      if (!tprintf(" [%d] %-16s %6.3lf %s\n",k + 1, e_names[k], CSCORE(comp,k), CPOS(comp, k)))
        return (0);
      }
    if (!tprintf("     All Around       %6.3lf\n", CSCORE(comp,eventcount)))
      return (0);
    return (1);
    }
  else
    return(eprintf("  %03d %10s '%s' has invalid division or team information.\n",
                   comp->comp_number, 
                   comp->customno, 
                   comp->name)); 
  /* return (0); can't get here */
  } /* display_events */

int display_teams(char *info)
  {
  int xteam, xtsub;
  int j, all, stat, atok;
  /* (void)printf(" display_teams\n"); */
  j = all = stat = atok = 0;
  (void) compute_team_scores(0);
  if (gettoken(info, token, &j, 0))
    {
    (void)ez_strcpy(utoken, token);
    xteam = xtsub = 0;
    (void) capture_sub( token, &xteam, &xtsub);
    /* subteams are now ignored */
    xtsub = 0;
    while (gettoken(info, token, &j, 0))
      {
      /* printf("%s\n", token); */
      if ((!strncmp(token, "-all", MAX(strlen(token), 4))) || (!strncmp(token, "-statistics", MAX(strlen(token), 4))))
        {
        if (!strncmp(token, "-all", MAX(strlen(token), 4)))
          all++;
        if (!strncmp(token, "-statistics", MAX(strlen(token), 4)))
          stat++;
        }
      else
        atok = atoi(token);
      }
    team_by_division = 0;               /* the TEAM listing keeps the plain score order */
    team_div_aa = 0;
    if (xteam)
      if (all)
        for ( j = 1; j <= (eventcount + 1); j++)
          (void)sort_team(xteam, xtsub, j, 0, stat);
      else
        (void)sort_team(xteam, xtsub, atok, 0, stat);
    else
      return 0;
    }
  else
    {
    uteam = first_team;
    while (ISteam(uteam))
      {
      if (!tprintf("Team [%d] %-20s \t(count = %2d) %sVISIBLE]   \t{%7.3lf}\n", 
                   uteam->td_number, uteam->td_name, 
                   uteam->td_members, 
                   (uteam->td_mark) ? "  [" : "[IN",
                   uteam->td_score))
        break;
      uteam = uteam->td_next;                                                          
      }
    return 1;
    }
  return 1;
  }

int display_divs(char *info)
  {
  int xdiv, xdsub;
  int j, all, stat, atok;
  /* (void)printf(" display_divs\n"); */
  j = all = stat = atok = 0;
  if (gettoken(info, token, &j, 0))
    {
    (void)ez_strcpy(utoken, token);
    xdiv = xdsub = 0;
    (void) capture_sub( token, &xdiv, &xdsub);
    /* (void)printf("division=%d subdivision=%d\n", xdiv, xdsub); */
    while (gettoken(info, token, &j, 0))
      {
      /* printf("%s\n", token); */
      if ((!strncmp(token, "-all", MAX(strlen(token), 4))) || (!strncmp(token, "-statistics", MAX(strlen(token), 4))))
        {
        if (!strncmp(token, "-all", MAX(strlen(token), 4)))
          all++;
        if (!strncmp(token, "-statistics", MAX(strlen(token), 4)))
          stat++;
        }
      else
        atok = atoi(token);
      }
    SETudiv(xdiv, xdsub);
    if (ISdiv(udiv))
      if (all)
        for ( j = 1; j <= (eventcount + 1); j++)
        (void)sort_division(xdiv, xdsub, j, all, stat);
      else
        (void)sort_division(xdiv, xdsub, (atok) ? atok : eventcount + 1, all, stat);   /* no event: the all around */
    else
      return 0;
    }
  else
    { 
    udiv = first_div;
    paged_count = 0;
    while (ISdiv(udiv))
      {
      set_div_positions(udiv->td_number, udiv->td_subnumber);
      if (!tprintf("Division [%d.%d] %s %s \t(count = %2d) %sVISIBLE]\n", 
                   udiv->td_number, udiv->td_subnumber, udiv->td_name, 
                   sp1(div_len - strlen(udiv->td_name)),
                   udiv->td_members,
                   (udiv->td_mark) ? "  [" : "[IN"))
        break;
      udiv = udiv->td_next;                                                          
      }
    return 1;
    }
  return 1;
  }

/*****************************************************************************
/*            E P R I N T F
/*****************************************************************************/
int eprintf(char *fmt, ...)
  {
  va_list args;
  va_start(args, fmt);
  if (pause_on_error)
    {
    (void)fprintf(stdout, "%s\n", lineptr);
    (void)fprintf(stdout,"\aError: ");
    (void)vfprintf(stdout, fmt, args);
    if (!continue_y_n())
      return(0);
    paged_count = 0;
    }
  else
    {
    (void)fprintf(stdout, "\aError: ");
    (void)vfprintf(stdout, fmt, args);
    }
  va_end(args);
  return (1);
  } /* eprintf */

/*****************************************************************************
/*            F G E T _ D A T A 
/*****************************************************************************/
char *fget_data(FILE *file, char *data)
  {
  static char             *t;         

  data = (char *) fgets(data, TLEN, file);
  if (data)
    {
    for (t = data; ((*t != '\0') && *t && (*t !='\n')); t++) {}
    *t = '\0';
    }
  /* printf("data = %ld '%s'\n", data, data); */
  return (data);
  } /* fget_data */
          

/*****************************************************************************
/*            I N S E R T _ C O M P _ M E M B E R 
/*****************************************************************************/
int insert_comp_member(comp_ptr comp)
  {
  comp_ptr    temp;

  temp = first_comp;
  if (!IScomp(temp))
    {
    first_comp = comp;
    first_comp->last_comp = comp;
    first_comp->prev_comp = CNIL;
    first_comp->next_comp = CNIL;
    } 
  else 
    {
    first_comp->last_comp->next_comp = comp;
    comp->prev_comp = first_comp->last_comp;
    first_comp->last_comp = comp;
    }
  return (1);
  } /* insert_comp_member */
                    
/*****************************************************************************
/*            I N S E R T _ D I V _ M E M B E R 
/*****************************************************************************/
int insert_div_member(comp_ptr comp)
  {
  /* return:   0 = error, the competitor could not be placed    */
  /*        >= 1 = comp# of member that was entered             */
  /* The division's numbers are base+1 through base+limit.  A requested  */
  /* number inside that range is kept; otherwise (none, or outside) the  */
  /* lowest number not yet used in the division is given.  The           */
  /* competitor is linked in only after a number is settled, so a        */
  /* refusal leaves the division untouched.                              */
  int       base, limit, n, taken = 0;
  char     *used;
  comp_ptr  m;

  paged_count = 0;
  udiv = comp->div_info;
  if (!ISdiv(udiv))
    return (0);
  base  = udiv->td_range[TD_BASE];
  limit = udiv->td_range[TD_LIMIT];
  if ((comp->comp_number > base) && (comp->comp_number <= (base + limit)))
    for (m = udiv->first_member; IScomp(m); m = m->next_div)
      if (m != comp && m->comp_number == comp->comp_number)
        taken = 1;                          /* the requested number is already in use */
  if (udiv->td_members >= limit)
    n = 0;                                  /* the division is full */
  else if ((comp->comp_number > base) && (comp->comp_number <= (base + limit)) && !taken)
    n = comp->comp_number - base;           /* a good number as requested */
  else
    {
    used = (char *) calloc((size_t) limit + 1, (size_t) 1);
    if (!used)
      n = 0;
    else
      {
      for (m = udiv->first_member; IScomp(m); m = m->next_div)
        if ((m->comp_number > base) && (m->comp_number <= (base + limit)))
          used[m->comp_number - base] = 1;
      for (n = 1; (n <= limit) && used[n]; n++)
        {
        }
      if (n > limit)
        n = 0;                              /* every number is taken */
      free(used);
      }
    }
  if (!n)
    {
    eprintf("'%s' could not be added (Div %d.%d limited to %d competitors.)  Manual corrections are required.\n",
            comp->name, udiv->td_number, udiv->td_subnumber, limit);
    return (0);
    }
  if (taken)
    (void)printf("NOTE: number %03d is already used in division %d.%d; '%s' is given %03d.\n",
                 comp->comp_number, udiv->td_number, udiv->td_subnumber, comp->name, base + n);
  comp->comp_number = base + n;
  udiv->td_members++;
  if (!IScomp(udiv->first_member))
    { /* first one */
    udiv->first_member = comp;
    comp->prev_div = CNIL;
    comp->next_div = CNIL;
    udiv->last_member = comp;
    }
  else
    { /* add to end */
    comp->prev_div = udiv->last_member;
    comp->next_div = CNIL;
    udiv->last_member->next_div = comp;
    udiv->last_member = comp;
    }
  if (comp->comp_number > udiv->td_range[TD_HIGH])
    udiv->td_range[TD_HIGH] = comp->comp_number;
  return (comp->comp_number);
  } /* insert_div_member */

/*****************************************************************************
/*            I N S E R T _ T E A M _ M E M B E R 
/*****************************************************************************/
int insert_team_member(comp_ptr comp)
  {
  /* (void)printf(" insert_team_member\n"); */
  uteam = comp->team_info;
  if (ISteam(uteam))
    {
    uteam->td_members++;
    if (!IScomp(uteam->first_member))
      { /* first one */
      uteam->first_member = comp;
      uteam->first_member->prev_team = CNIL;
      uteam->first_member->next_team = CNIL;
      uteam->last_member = comp;
      }
    else
      { /* add to end */
      comp->prev_team = uteam->last_member;
      comp->next_team = CNIL;
      uteam->last_member->next_team = comp;
      uteam->last_member = comp;
      }
    return (1);
    }
  return (0);
  } /* insert_team_member */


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
    (void)fprintf(f, "%s\n", printer_name);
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
        (void)ez_strcpy(printer_name, line);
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
  return (ISfile(printer) && printer_is_pipe);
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
  to_printer = (!strcmp(printer_name, "printer") || !strcmp(printer_name, "lpr") ||
                (cups_resolve(printer_name, queue_name, 0) && !strcmp(queue_name, printer_name)));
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
    if (!strcmp(printer_name, "printer") || !strcmp(printer_name, "lpr"))
      lpr_file("", label_opts, path);
    else
      lpr_file(queue_name, label_opts, path);
    (void)remove(path);
    (void)printf("Label sheets sent to the printer %s.\n", printer_name);
#endif
    return (1);
    }
  if (!strcmp(printer_name, DEFAULT_PRINTER_NAME))
    (void)ez_strcpy(path, "labels.pdf");
  else
    {
    (void)snprintf(path, sizeof path, "%s", printer_name);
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

int open_append = 0;   /* 1 = FOPen -APPend: add to the file instead of replacing it */

int open_printer(char *new_printer)
  {
  char  queue_name[96];
#ifdef DEBUG
  if (debug) 
    (void) printf("after:  new_printer= '%s'\n", new_printer);
#endif
  /*  Check to see if existing print file is opened, if so close it */
  if (ISfile(printer))
    {
    /* 2.4-r5: never send printer control characters down the lpr pipe */
    if ((!printer_is_pipe) && (!strcmp(p_fname, printer_name)))
      (void)fprintf(printer, "%c", std_print);
    if (printer_is_pipe)
      {
      if (finish_print_job(printer))
        (void)printf("%s closed. (job sent to the system printer)\n", p_fname);
      else
        (void)printf("%s closed. Nothing was printed: no report was produced while it was open.\n", p_fname);
      }
    else
      {
      (void)fclose(printer);
      (void)printf("%s closed.\n", p_fname);
      }
    printer_is_pipe = 0;
    printer = (FILE *) NULL;
    }
    
  if (new_printer == (char *) NULL)
    {
    printer = (FILE *) NULL;
    p_fname[0] = '\0'; 
    }
  else
    {
    (void)ez_strcpy(p_fname, new_printer);
    if ((!strcmp(p_fname, "printer")) || (!strcmp(p_fname, "lpr")))
      { /* 2.4-r20: 'printer' (formerly 'lpr') pipes to the system     */
        /* print spooler formatted for US Letter portrait pages; the   */
        /* text filter paginates and condenses to fit 8.5 x 11         */
      (void)ez_strcpy(p_fname, "printer");
      if ((printer = open_print_job("")) != NULL)
        {
        printer_is_pipe = 1;
        (void)printf("%s opened. (pages print when it is closed)\n", p_fname);
        }
      else
        printer = (FILE *) NULL;
      }
    else if (cups_resolve(p_fname, queue_name, 0) && !strcmp(queue_name, p_fname))
      { /* 2.0: a named system print queue */
      if ((printer = open_print_job(queue_name)) != NULL)
        {
        printer_is_pipe = 1;
        (void)printf("%s opened. (pages print when it is closed)\n", p_fname);
        }
      else
        printer = (FILE *) NULL;
      }
    else if (!strcmp(p_fname, DEFAULT_PRINTER_NAME))
      {
      if ((printer = fopen(p_fname, "w")) != NULL)
        {
        (void)fprintf(printer, "%c", cnd_print);
        (void)printf("%s opened.\n", p_fname);
        }
      else
        printer = (FILE *) NULL;
      }
    else
      { 
      if (!open_append && !check_overwrite(p_fname))
        return(0);
      if ((printer = fopen(p_fname, open_append ? "a" : "w")) != NULL)
        (void)printf("%s %s.\n", p_fname, open_append ? "opened for appending" : "opened");
      else
        printer = (FILE *) NULL;
      }
    if (!ISfile(printer))
      {
      dprint = 0;
      (void)eprintf("File failed to open. '%s'\n", p_fname) ;
      p_fname[0] = '\0'; 
      }
    }
#ifdef DEBUG
  if (debug) 
    (void)printf("(debug) file='%s' #=%d\n", p_fname, (int) printer);
#endif
  return (ISfile(printer) ? 1 : 0);
  } /* open_printer */ 
  
/*****************************************************************************
/*            P R E S O R T _ D I V _ S C O R E S 
/*****************************************************************************/
int presort_div_scores(int div, int subdiv, int event)
  {
  int j;
  /* (void)printf(" presort_div_scores [event%d]\n", event); */
  SETudiv(div, subdiv);
  if (ISdiv(udiv))
    {
    sort_ptr_len = 0;
    if ((ISdiv(udiv)) && (udiv->td_members > 0))
      {
      if (sort_ptr)
        free(sort_ptr);
      sort_ptr = (comp_ptr *) malloc((size_t) (udiv->td_members*sizeof(comp_ptr)) ); /* init sort structure */   
      if (!sort_ptr)
        {
        (void)eprintf("Unable to allocate space for sorting div info.\n");
        return (0);
        }
      sort_ptr_len = udiv->td_members;
 
      for (j = 0, ucomp = udiv->first_member; IScomp(ucomp); ucomp = ucomp->next_div)
        {
        if (C_VISIBLE(ucomp))
          {
          sort_ptr[j] = ucomp;
          j++;
          }
        /*
        else
          (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
        */
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
        }
      sort_ptr_len = j;    
      SETuevent(event);
      if (sort_ptr_len)
        qsort(sort_ptr, sort_ptr_len, (int) sizeof(comp_ptr), compare_scores);
      }
    else return (0);
    return (sort_ptr_len);
    }
  else
    (void)eprintf("Requested division [%d.%d] is not defined.\n", div, subdiv) ;
  return (0);
  } /* presort_div_scores */

/*****************************************************************************
/*            P R E S O R T _ T E A M _ N U M B E R S
/*****************************************************************************/
int presort_team_numbers(team_ptr team)
  {
  int  j;
  /* (void)printf(" presort_team_members\n"); */
  if (sort_ptr)
    free(sort_ptr);
  sort_ptr = (comp_ptr *) malloc((size_t) (uteam->td_members * sizeof(comp_ptr)) ); /* init sort structure */   
  if (!sort_ptr)
    {
    (void)eprintf("Unable to allocate space for sorting team info.\n");
    return (0);
    }
  sort_ptr_len = 0;

  for (j = 0, ucomp = uteam->first_member; j < uteam->td_members; j++, ucomp = ucomp->next_team)
    if (C_VISIBLE(ucomp))               /* 2.0: hidden competitors, teams and divisions are skipped */
      sort_ptr[sort_ptr_len++] = ucomp;
      
  if (sort_ptr_len)
    {     
    qsort(sort_ptr, sort_ptr_len, (int) sizeof(comp_ptr), compare_numbers);
    return (1);
    }
  else
    return (0);
  } /* presort_team_numbers */

/*****************************************************************************
/*            P R E S O R T _ T E A M _ S C O R E S
/*****************************************************************************/
int presort_team_scores(int team, int subteam, int event)
  {
  int j;
  /* (void)printf(" presort_team_scores [event%d]\n", event); */
  SETuteam(team, subteam);
  if (ISteam(uteam))
    {
    sort_ptr_len = 0;
    if ((ISteam(uteam)) && (uteam->td_members > 0))
      {
      if (sort_ptr)
        free(sort_ptr);
      sort_ptr = (comp_ptr *) malloc((size_t) (uteam->td_members*sizeof(comp_ptr)) ); /* init sort structure */   
      if (!sort_ptr)
        {
        (void)eprintf("Unable to allocate space for sorting team info.\n");
        return (0);
        }
      sort_ptr_len = uteam->td_members;
      for (j = 0, ucomp = uteam->first_member; IScomp(ucomp); ucomp = ucomp->next_team)
        {
        if (C_VISIBLE(ucomp))
          {
          sort_ptr[j] = ucomp;
          j++;
          }
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
        /*
        else
          (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
        */
        } 
      sort_ptr_len = j;    
      SETuevent(event);
      if (sort_ptr_len)
        qsort(sort_ptr, sort_ptr_len, (int) sizeof(comp_ptr), compare_scores);
      }
    else return (0);
    return (sort_ptr_len);
    }
  else
    (void)eprintf("Requested team %d is not defined.\n", team) ;
  return (0);
  } /* presort_team_scores */

/*****************************************************************************
/*            P R I N T _ F I N A L   
/*****************************************************************************/
int print_final(char *print_file, int how_line)
  {
  int              j, k;
  int              max_len;
  int              divisions_printed = 0;
  int              scored;
  /* (void)printf(" print_final\n"); */
  if (!open_printer(final_print))
    return (14);

  (void)fprintf(printer, "\nScoring by %s Version %s \n", PGM, VERSION);
  (void)fprintf(printer, "meet: %s\nhost: %s\n", meet_title, host_location); 
  /* print required team data */

  max_len = (full_name_len > (team_len + 3)) ? full_name_len : team_len + 3;

  udiv = first_div;
  while (ISfile(printer) && ISdiv(udiv))
    {
    if (udiv->td_members)
      {
      (void)set_div_positions(udiv->td_number, udiv->td_subnumber);
      scored = 0;                       /* 2.0: a division prints once any competitor has any score */
      for (j = 0; j < sort_ptr_len && !scored; j++)
        for (k = 0; k <= eventcount; k++)
          if (SCSCORE(j, k) != 0.0)
            {
            scored = 1;
            break;
            }
      if ((sort_ptr_len) && (scored || how_line == ZEROLINE)) /* avoid undone division report */
        {
        switch (how_line)
          {
          case THREELINE:
          case FOURLINE:
            /* 2.4-r24: optional scoring removed; the compulsory and  */
            /* optional report lines are gone, so -3 and -4 produce   */
            /* the two line report                                    */
          case TWOLINE:
            /* header line */
            (void)fprintf(printer, "\n\n%s\n", udiv->td_name);
            for (k = 0; k < strlen(udiv->td_name); k++)
              (void)fprintf(printer, "-");
            (void)fprintf(printer, "\n%-8s %s%s",
                          "custom#",
                          "competitor",
                          sp1(max_len - strlen("competitor")));
            for (k = 0; k <= eventcount; k++)
              (void)fprintf(printer,"%*s", colw(k, 0), e_names[k]);
            (void)fprintf(printer, "\n");

            /* write 2 lines per competitor, with a blank before each  */
            for (j = 0; j < sort_ptr_len; j++)
              {
              (void)fprintf(printer, "\n");
              /* line 1  */
              (void)fprintf(printer, "%-8s %s%s",
                            sort_ptr[j]->customno,
                            SNAME(j),
                            sp1(max_len - strlen(SNAME(j))));
              for (k = 0; k <= eventcount; k++)
                (void)fprintf(printer,"%*.3lf", colw(k, 0), SCSCORE(j, k));
              (void)fprintf(printer, "\n");
              /* line 2 */
              (void)fprintf(printer, "     %03d of %s%s",
                            sort_ptr[j]->comp_number,
                            sort_ptr[j]->team_info->td_name,
                            sp1(max_len - (strlen(sort_ptr[j]->team_info->td_name)) - 3));
              for (k = 0; k <= eventcount; k++)
                (void)fprintf(printer,"%*s", colw(k, 0), SPOS(j, k));
              (void)fprintf(printer, "\n");
              }
            break;
          case ZEROLINE:
            udiv = udiv->td_next;                                                          
            while (ISdiv(udiv))
              {
              if (udiv->td_members)
                (void)set_div_positions(udiv->td_number, udiv->td_subnumber);
              udiv = udiv->td_next;                                                          
              }
            /* the preceeding loop sets all the div scores and permits exit of the loop normally */
            if (sort_comp())
              {
              (void)fprintf(printer, "\n%-8s %s%s%s%s%-4s  ",
                            "custom#", 
                            "team",
                            sp1(team_len-strlen("team") + 1),
                            "competitor",
                            sp2(full_name_len-strlen("competitor") + 1),
                            "#");
      
              for (j = 0; j <= eventcount; j++)
                (void)fprintf(printer,"%-*s%c", colw(j, 1), e_names[j], (j == eventcount) ? '\n' : ' ');
              for (j = 0; j < sort_ptr_len; j++)
                {
                (void)fprintf(printer, "%-8s %s%s%s%s %03d  ",
                              sort_ptr[j]->customno,
                              sort_ptr[j]->team_info->td_name,
                              sp1(team_len - (strlen(sort_ptr[j]->team_info->td_name)) + 1),
                              SNAME(j),
                              sp2(full_name_len - strlen(SNAME(j)) + 1),
                              sort_ptr[j]->comp_number);
                for (k = 0; k <= eventcount; k++)
                  (void)fprintf(printer,"%*.3lf %-*s%c",
                                data_width(k),
                                SCSCORE(j, k),
                                place_width(k),
                                SPOS(j, k),
                                (k == eventcount) ? '\n' : ' ');
                }
              }
            break;
          case ONELINE:
          default:
            (void)fprintf(printer, "\n%s\n", udiv->td_name);
            (void)fprintf(printer, "%-8s %s%s%s%s%-4s  ",
                          "custom#", 
                          "team",
                          sp1(team_len-strlen("team") + 1),
                          "competitor",
                          sp2(full_name_len-strlen("competitor") + 1),
                          "#");
    
            for (j = 0; j <= eventcount; j++)
              (void)fprintf(printer,"%-*s%c", colw(j, 1), e_names[j], (j == eventcount) ? '\n' : ' ');
            for (j = 0; j < sort_ptr_len; j++)
              {
              (void)fprintf(printer, "%-8s %s%s%s%s %03d  ",
                            sort_ptr[j]->customno,
                            sort_ptr[j]->team_info->td_name,
                            sp1(team_len - (strlen(sort_ptr[j]->team_info->td_name)) + 1),
                            SNAME(j),
                            sp2(full_name_len - strlen(SNAME(j)) + 1),
                            sort_ptr[j]->comp_number);
              for (k = 0; k <= eventcount; k++)
                (void)fprintf(printer,"%*.3lf %-*s%c",
                              data_width(k),
                              SCSCORE(j, k),
                              place_width(k),
                              SPOS(j, k),
                              (k == eventcount) ? '\n' : ' ');
              }
            break;
          }
        divisions_printed++;
        }
      }
    udiv = (udiv) ? udiv->td_next : DNIL;
    }
  (void)open_printer((char *) NULL);
  return (divisions_printed);
  } /* print_final */

/*****************************************************************************
/*            P R I N T _ A W A R D
/*****************************************************************************/
int print_award(int div, int subdiv, int places, int event, int header)
  {
  static int k, l, m, n;
  double  temp, last, next;
  /* (void)printf(" print_award\n"); */

  if (header)
    SETudn(div, subdiv);
  (void)set_div_positions(div, subdiv);
  if (event)
    {
    if (presort_div_scores(div, subdiv, event))
      {
      if (header)
        {
        if (!tprintf("\nAward division: [%d.%d] %s\n", div, subdiv, dname->td_name))
          return(0);
        }
      temp = next = (SRANK(0, event - 1));
      if (competed(sort_ptr[0], event - 1)) 
        {
        if (!tprintf("  %s\n", e_names[event - 1]))
          return(0);
        for (k = l = m = 0 ,last = 0.0, n = 1;
             ((((k < sort_ptr_len) && (m < places)) || ((temp == next) && (k < sort_ptr_len))) &&
              (!lowscore || competed(sort_ptr[k], event - 1))) ; k++)
          {
          temp = SRANK(k, event - 1);
          next = (k+1 < sort_ptr_len) ? SRANK(k+1, event - 1) : 0.0;
          if (breakit)
            {
            if (temp == last)
              n++;
            else
              {
              l += n;
              n = 1;
              }
            }
          else
            if (temp != last)
              l++; 
          if (!tprintf("    %d%-9s %7s (%6.3f) %s of %s\n",
                       l, /* place */
                       ((l % 10 == 1) && (l != 11)) ? "st Place" : ((l % 10 == 2) && (l != 12)) ? "nd Place" :
                       ((l % 10 == 3) && (l != 13)) ? "rd Place" : "th Place", /* place suffix */
                       ((last == temp) || (next == temp)) ? " (tie) " : " ", /* tie */
                       SCSCORE(k, event - 1), /* the recorded score (never the ranking value) */
                       sort_ptr[k]->name, /* gymnast */
                       sort_ptr[k]->team_info->td_name)) /* gym team */
            return(0);
          m++;             
          last = temp;
          }
        }
      else
        {
        (void)ez_wprintf("The top score is 0.0 [No awards printed].\n");
        return (0);
        }
      }
    else 
      {
      (void)ez_wprintf("No competitors in division [%d.%d] [No awards printed].\n",
                    div, subdiv);
      return (0);
      }
    }
  else 
    return (0);
  return (1);       
  } /* print_award */

/*****************************************************************************
/*            P R I N T _ A W A R D S
/*****************************************************************************/
int print_awards(int div, int subdiv, int places)
  {
  static int j;
  int    result = 0;
  /* (void)printf(" print_awards\n"); */
                      
  SETudn(div, subdiv);
  if (ISdiv(dname))
    {
    if (!tprintf("\nAward division: [%d.%d] %s\n", div, subdiv, dname->td_name))
      return(0);
  
    for (j = 0; j <= eventcount; j++)
      if (!print_award(div, subdiv, places, j + 1, 0))
        return 0;
    }
  else
    (void)eprintf("Requested division [%d.%d] is not defined.\n", div, subdiv) ;
  return (result);       
  } /* print_awards */

/*****************************************************************************
/*            P R I N T _ A L A B E L 
/*****************************************************************************/
int print_alabel(comp_ptr tcomp, int event)
  {
  static int loop_cnt, loop_cnt2;
  static char blnk[24];
  char   *al = labelline;  
  /* (void)printf(" print_alabel\n"); */

  (void)set_div_positions(tcomp->div_info->td_number, tcomp->div_info->td_subnumber);
  ez_sprintf(blnk, "%%%ds", label_indent);
  ez_sprintf_n(al, sizeof labelline, "%s%%s\n%s@ %%s\n%s%%s of %%s\n%s%%s Place %%s (%%6.3f)\n%s%%s\n",blnk,blnk,blnk,blnk,blnk);
  /* printf("'%s'\n", aline); */
  /* printf("'%s'\n", "   %s\\n   @ %s\\n   %s of %s\\n   %s Place %s (%6.3f)\\n   %s\\n"); */
  /* skip for the top margin at the start of each page */
  if (sheet_feed && ((labels_printed % page) == 0))
    for (loop_cnt = 0; loop_cnt < top_margin; loop_cnt++)
      (void)fprintf(printer, "\n");
  /* check to see if we need to skip any labels on page 1 */
  if (sheet_feed && !labels_printed)
    {
    for (loop_cnt = 0; loop_cnt < skip; loop_cnt++)
      {
      (void)fprintf(printer, "\n\n\n\n\n");
      for (loop_cnt2 = 0; loop_cnt2 < extra_lines; loop_cnt2++)
        (void)fprintf(printer, "\n");
      labels_printed++;
      }
    }
  
  /* print the label...
   *   meet title
   *   host location
   *   gymnast & gym 
   *   place (tie) event (score)
   *   division 
   */

  (void)fprintf(printer, al,
                " ", meet_title, /* the name of this meet */
                " ", host_location, /* host and location */
                " ", tcomp->name, /* gymnast */
                tcomp->team_info->td_name, /* gym team */ 
                " ", CPOS(tcomp, event - 1), /* (tie) */
                e_names[event - 1], /* event name */
                CSCORE(tcomp, event - 1), /* event score */ 
                " ", tcomp->div_info->td_name); /* division name */
/*  
/*   (void)fprintf(printer,"   %s\n   @ %s\n   %s of %s\n   %s Place %s (%6.3f)\n   %s\n",
/*                 meet_title, /* the name of this meet */
/*                 host_location, /* host and location */
/*                 tcomp->name, /* gymnast */
/*                 tcomp->team_info->td_name, /* gym team */ 
/*                 CPOS(tcomp, event - 1), /* (tie) */
/*                 e_names[event - 1], /* event name */
/*                 CSCORE(tcomp, event - 1), /* event score */ 
/*                 tcomp->div_info->td_name); /* division name */
/* */
  
  /* skip any extra inter-label lines */
  for (loop_cnt = 0; loop_cnt < extra_lines; loop_cnt++)
    (void)fprintf(printer, "\n"); 
  labels_printed++; 

  return (1);       
  } /* print_alabel */


/*****************************************************************************
/*            P R I N T _ L A B E L _ S H E E T
/*
/*  LABELSHEet is on: queue one label for each place awarded in the event;
/*  avery_flush draws and sends them when the command is done.
/*****************************************************************************/
static int print_label_sheet(int div, int subdiv, int places, int event)
  {
  int     k, l, m, n, total;
  double  temp, last, next;
  char    who[400], res[200];

  (void)printf("Printing labels for [%d] %s.\n", event, e_names[event - 1]);
  (void)set_div_positions(div, subdiv);
  if (!presort_div_scores(div, subdiv, event))
    {
    (void)ez_wprintf("No competitors in division [%d.%d] [No labels printed].\n", div, subdiv);
    return (0);
    }
  temp = next = (SRANK(0, event - 1));
  if (!competed(sort_ptr[0], event - 1))
    {
    (void)ez_wprintf("The top score is 0.0 [No labels printed].\n");
    return (0);
    }
  if (!avery_count() && skip > 0)
    avery_skip(skip);                          /* spots already used on the first sheet */
  for (k = l = m = 0, last = 0.0, n = 1;
       ((((k < sort_ptr_len) && (m < places)) || ((temp == next) && (k < sort_ptr_len))) &&
        (!lowscore || competed(sort_ptr[k], event - 1))); k++)
    {
    temp = SRANK(k, event - 1);
    next = (k + 1 < sort_ptr_len) ? SRANK(k + 1, event - 1) : 0.0;
    if (breakit)
      {
      if (temp == last)
        n++;
      else
        {
        l += n;
        n = 1;
        }
      }
    else
      if (temp != last)
        l++;
    m++;
    last = temp;
    }
  total = k;
  for (k = 0; k < total; k++)
    {
    (void)ez_sprintf(who, "%s of %s", sort_ptr[k]->name, sort_ptr[k]->team_info->td_name);
    (void)ez_sprintf(res, "%s: %s   %.3f", e_names[event - 1], SPOS(k, event - 1), SCSCORE(k, event - 1));
    avery_add(ISchar(meet_title) ? meet_title : "", ISchar(host_location) ? host_location : "",
              who, res, sort_ptr[k]->div_info->td_name);
    }
  return (total > 0);
  } /* print_label_sheet */

/*****************************************************************************
/*            P R I N T _ L A B E L _ C O L U M N 
/*****************************************************************************/
int print_label_column(int div, int subdiv, int places, int event)
  {
  if (avery_on)
    return (print_label_sheet(div, subdiv, places, event));
  static int k, l, m, n, loop_cnt, loop_cnt2;
  double  temp, last, next;
  static char buff[TLEN];
  static char blnk[257];
  /* (void)printf(" print_label_column\n"); */
  for (k = 0; k < (sizeof(blnk) - 1); k++) { blnk[k] = ' ';  blnk[k+1] = '\0'; }
  label_indent = ((label_indent <= 256) && (label_indent >= 0)) ? label_indent : 0;
  blnk[label_indent] = '\0';
  
  (void)printf("Printing labels for [%d] %s.\n", event, e_names[event - 1]);
  if (event)
    {
    (void)set_div_positions(div, subdiv);
    if (presort_div_scores(div, subdiv, event))
      {
      temp = next = (SRANK(0, event - 1));
      /* now use this loop to calculate how many to print */
      /* save columnar printing till we determine number  */
      /* labels we are to print */
      if (competed(sort_ptr[0], event - 1)) 
        {
        for (k = l = m = 0 ,last = 0.0, n = 1;
             ((((k < sort_ptr_len) && (m < places)) || ((temp == next) && (k < sort_ptr_len))) &&
              (!lowscore || competed(sort_ptr[k], event - 1))) ; k++)
          {
          temp = SRANK(k, event - 1);
          next = (k+1 < sort_ptr_len) ? SRANK(k+1, event - 1) : 0.0;
          if (breakit)
            {
            if (temp == last)
              n++;
            else
              {
              l += n;
              n = 1;
              }
            }
          else
            if (temp != last)
              l++; 
  
          /* skip for the top margin at the start of each page */
          if (sheet_feed && ((labels_printed % page) == 0))
            for (loop_cnt = 0; loop_cnt < top_margin; loop_cnt++)
              (void)fprintf(printer, "\n");
          /* check to see if we need to skip any labels on page 1 */
          if (sheet_feed && !labels_printed)
            {
            for (loop_cnt = 0; loop_cnt < skip; loop_cnt++)
              {
              (void)fprintf(printer, "\n\n\n\n\n");
              for (loop_cnt2 = 0; loop_cnt2 < extra_lines; loop_cnt2++)
                (void)fprintf(printer, "\n");
              labels_printed++;
              }
            }
  
          m++;             
          last = temp;
          }
        /* we are gonna print k-1 labels.  Now determine how we print them */
        if (k-1)
          {
          m = k - 1;
          for ( k = 0; k <= m; )
            {
            for (l = k, n = (k+label_columns-1); (l <= n) && (l <= m); l++ )
              { /* meet title */
              ez_sprintf(buff, "%s%s", blnk, meet_title);
              (void) fprintf(printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(label_width-strlen(buff)) : "\n" );
              }
            for (l = k, n = (k+label_columns-1); (l <= n) && (l <= m); l++ )
              { /* host location */
              ez_sprintf(buff, "%s%s",  blnk, host_location);
              (void) fprintf(printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(label_width-strlen(buff)) : "\n" );
              }
            for (l = k, n = (k+label_columns-1); (l <= n) && (l <= m); l++ )
              { /* comp name of team name */
              ez_sprintf(buff, "%s%s of %s", blnk, sort_ptr[l]->name, sort_ptr[l]->team_info->td_name);
              (void) fprintf(printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(label_width-strlen(buff)) : "\n" );
              }
             for (l = k, n = (k+label_columns-1); (l <= n) && (l <= m); l++ )
              { /* event, position, and score */
              ez_sprintf(buff, "%s%-s: %-s    %-6.3f", blnk, 
                   e_names[event - 1], SPOS(l, event - 1), SCSCORE(l, event - 1));
              (void) fprintf(printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(label_width-strlen(buff)) : "\n" );
              }
            for (l = k, n = (k+label_columns-1); (l <= n) && (l <= m); l++ )
              { /* division name */
              ez_sprintf(buff, "%s%s", blnk, sort_ptr[l]->div_info->td_name);
              (void) fprintf(printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(label_width-strlen(buff)) : "\n" );
              }
            for (loop_cnt = 0; loop_cnt < extra_lines; loop_cnt++)
              (void)fprintf(printer, "\n"); 
            labels_printed++;
            k += label_columns;
            }
          }
        }
      else
        {
        (void)ez_wprintf("The top score is 0.0 [No labels printed].\n");
        return (0);
        }
      }
    else 
      {
      (void)ez_wprintf("No competitors in division [%d.%d] [No labels printed].\n",
                    div, subdiv);
      return (0);
      }
    }
  else 
    return (0);
  return (1);       
  } /* print_label_column */

/*****************************************************************************
/*            P R I N T _ L A B E L S 
/*****************************************************************************/
int print_labels(int div, int subdiv, int places)
  {
  static int j;
  int    result = 0;
  /* (void)printf(" print_labels\n"); */
  SETudn(div, subdiv);
  if (ISdiv(dname))
    {
    (void)printf("Printing labels for division [%d.%d] to %d places.\n",div, subdiv, places);
    for (j = 0; j <= eventcount; j++)
      result += print_label_column(div, subdiv, places, j + 1);
    }
  else
    (void)eprintf("Requested division [%d.%d] is not defined.\n", div, subdiv) ;

  return (result);       
  } /* print_labels */

int print_label(int div, int subdiv, int places, int event)
{
    return print_label_column(div, subdiv, places, event);
}

/*****************************************************************************
/*            P R I N T _ R O S T E R 
/*****************************************************************************/
#define ROSTER_PAGE_COLS   130   /* Letter portrait at 17 cpi, less margins */
#define ROSTER_PAGE_ROWS   84    /* lines per page at 9 lpi, less margins   */

typedef struct { char **cell; int n; } rcol_t;

/* roster lines go to f, or (f == NULL) to the screen and any open print file */
static int roster_out(FILE *f, char *line)
  {
  if (f)
    return (fputs(line, f) != EOF);
  return (tprintf("%s", line));
  } /* roster_out */

/* columns needed for 'rows' lines per column (mirrors the dealing below) */
static int roster_ncols(int *ishead, int nall, int rows, int together)
  {
  int j, k, blk, used = 0, n = 1;
  for (j = 0; j < nall; j++)
    {
    int need = (ishead[j]) ? 2 : 1;
    if (used + need > rows)
      { n++; used = ishead[j] ? 0 : 1; }
    else if (together && ishead[j] && used > 0)
      {
      for (blk = 1, k = j + 1; k < nall && !ishead[k]; k++)
        blk++;
      if (blk <= rows && used + blk > rows)
        { n++; used = 0; }
      }
    used++;
    }
  return (n);
  } /* roster_ncols */

/* 2.0: ROSter [-COLumns n] [-TOGether] [file].  One column lists team after team. */
/* With more columns the lines fill each column from the top and then      */
/* continue in the next; a team that carries over repeats its heading      */
/* with (cont.).  On a page (a file or the printer) the columns are as     */
/* many as fit unless n is given; on the screen the default is one column. */
int print_roster(char *print_file, int columns, int together)
  {
  int      j, r, cw, cols, rows, page_mode, ncol = 0, total = 0;
  int      pg, pages, c;
  char     line[TLEN], head[TLEN];
  char   **all = (char **) NULL, **kind = (char **) NULL;
  int      nall = 0, *ishead = (int *) NULL;
  char   **tname = (char **) NULL;     /* each line's team name (not owned) */
  rcol_t  *col = (rcol_t *) NULL;
  FILE    *out = (FILE *) NULL;
  team_ptr tm;

  if (print_file)
    {
    if (!open_printer(print_file))
      return (1);
    out = printer;
    }
  page_mode = (print_file != NULL) || (printer != NULL);
  /* gather the lines: a heading for each team, then its competitors */
  cw = 24;
  for (tm = first_team; ISteam(tm); tm = tm->td_next)
    {
    uteam = tm;
    (void)presort_team_numbers(uteam);
    if (!sort_ptr_len)
      continue;                         /* a hidden team, or one with no visible competitors */
    (void)ez_sprintf(head, "%s %s", tm->td_name, (tm->td_info) ? tm->td_info : "");
    if ((int) strlen(head) + 3 > cw)
      cw = (int) strlen(head) + 3;
    all = (char **) realloc(all, (nall + 1) * sizeof(char *));
    ishead = (int *) realloc(ishead, (nall + 1) * sizeof(int));
    tname = (char **) realloc(tname, (nall + 1) * sizeof(char *));
    tname[nall] = tm->td_name;
    ishead[nall] = 1;
    all[nall] = strdup(head);
    nall++;
    for (j = 0; j < sort_ptr_len; j++)
      {
      (void)ez_sprintf(line, " %03d - %s", sort_ptr[j]->comp_number, sort_ptr[j]->name);
      if ((int) strlen(line) + 3 > cw)
        cw = (int) strlen(line) + 3;
      all = (char **) realloc(all, (nall + 1) * sizeof(char *));
      ishead = (int *) realloc(ishead, (nall + 1) * sizeof(int));
      tname = (char **) realloc(tname, (nall + 1) * sizeof(char *));
      tname[nall] = tm->td_name;
      ishead[nall] = 0;
      all[nall] = strdup(line);
      nall++;
      }
    }
  (void)kind;
  if (cw > 44)
    cw = 44;
  cols = (columns > 0) ? columns : (page_mode ? ROSTER_PAGE_COLS / cw : 1);
  if (cols < 1)
    cols = 1;
  if (cols == 1)
    { /* one column: team after team */
    paged_count = 0;
    for (j = 0; j < nall; j++)
      {
      if (ishead[j])
        if (!roster_out(out, "\n"))
          break;
      (void)ez_sprintf(line, "%s\n", ishead[j] ? all[j] : all[j] + 0);
      if (!roster_out(out, line))
        break;
      }
    }
  else
    {
    rows = (nall + 2 * (cols - 1) + cols - 1) / cols;   /* balanced, with room for repeated headings */
    if (rows < 3)
      rows = 3;
    if (together)
      { /* room for the longest team, then the fewest rows that fit the columns */
      int maxblk = 0, blk = 0, cap = page_mode ? ROSTER_PAGE_ROWS : nall + 2;
      for (j = 0; j < nall; j++)
        { blk = (ishead[j]) ? 1 : blk + 1; if (blk > maxblk) maxblk = blk; }
      if (rows < maxblk)
        rows = maxblk;
      while (rows < cap && roster_ncols(ishead, nall, rows, together) > cols)
        rows++;
      }
    if (page_mode && rows > ROSTER_PAGE_ROWS)
      rows = ROSTER_PAGE_ROWS;
    /* deal the lines into columns of at most 'rows' lines */
    col = (rcol_t *) calloc(1, sizeof(rcol_t));
    ncol = 1;
    col[0].cell = (char **) calloc(rows + 1, sizeof(char *));
    for (j = 0; j < nall; j++)
      {
      int need = (ishead[j]) ? 2 : 1;
      char *cur_head = NULL;
      int   newcol = (col[ncol - 1].n + need > rows);
      if (!newcol && together && ishead[j] && col[ncol - 1].n > 0)
        { /* keep a team that fits in one column whole */
        int blk = 1, kk;
        for (kk = j + 1; kk < nall && !ishead[kk]; kk++)
          blk++;
        if (blk <= rows && col[ncol - 1].n + blk > rows)
          newcol = 1;
        }
      if (newcol)
        { /* start a new column; a carried-over team repeats its heading */
        col = (rcol_t *) realloc(col, (ncol + 1) * sizeof(rcol_t));
        col[ncol].cell = (char **) calloc(rows + 1, sizeof(char *));
        col[ncol].n = 0;
        ncol++;
        if (!ishead[j])
          {
          (void)ez_sprintf(head, "%s (cont.)", tname[j]);
          cur_head = strdup(head);
          col[ncol - 1].cell[col[ncol - 1].n++] = cur_head;
          }
        }
      col[ncol - 1].cell[col[ncol - 1].n++] = all[j];
      }
    pages = (ncol + cols - 1) / cols;
    for (pg = 0; pg < pages; pg++)
      {
      if (pg > 0)
        {
        if (printer)
          (void)fputs("\f", printer);
        if (!out)
          (void)fputs("\n", stdout);
        }
      for (r = 0; r < rows; r++)
        {
        char  row[TLEN * 2];
        int   any = 0, len = 0;
        row[0] = '\0';
        for (c = pg * cols; c < (pg + 1) * cols && c < ncol; c++)
          {
          char *t = (r < col[c].n) ? col[c].cell[r] : "";
          if (r < col[c].n)
            any = 1;
          len += (int) ez_sprintf_n(row + len, sizeof row - len, "%-*.*s", cw, cw - 1, t);
          }
        if (!any)
          break;
        while (len > 0 && row[len - 1] == ' ')
          row[--len] = '\0';
        (void)ez_strcat(row, "\n");
        if (!out)
          paged_count = 0;
        if (!roster_out(out, row))
          { pg = pages; break; }
        }
      }
    for (c = 0; c < ncol; c++)
      free(col[c].cell);
    free(col);
    }
  (void)total;
  for (j = 0; j < nall; j++)
    free(all[j]);
  free(all);
  free(ishead);
  free(tname);
  if (print_file)
    (void)open_printer((char *) NULL);
  return (1);
  } /* print_roster */

/*****************************************************************************
/*            P R O C E S S _ F I L E 
/*****************************************************************************/
int process_file(char *fname)
  {
  static              int j;
  char               *notes[64];        /* 2.4-r48: #! lines, shown after the load */
  int                 nnotes = 0;
  int                 k;
  int                 loop_on_infile;
  int                 err_save;
  int                 warn_save;
  j = 0;
  /* (void)printf(" process_file\n"); */

  if (gettoken(fname, token, &j, 0))
    if (meetdb_is_db_name(token) && meetdb_is_sqlite(token))   /* 2.0: SQLite meet file */
      return (meetdb_load(token));
    else if ((data = fopen(token, "r")) != NULL)
      {
      err_save = num_errors;
      warn_save = num_warnings;
      pause_on_error = 1;
      cformat_suspend(1);               /* meet files hold canonical c lines */
      loop_on_infile = 1;
      comps_noted = 0;
      nnotes = 0;
      while (loop_on_infile && (fname = fget_data(data, buffer)) != NULL)
        {
        if (*fname)
          {
          { char *ex = alias_expand(fname);   /* returns fname itself when nothing expands */
            if (ex != fname)
              (void)ez_strcpy_n(fname, TLEN, ex); }
          /* printf("'%s'\n",fname); */
          if (*fname == '#')
            {                           /* 2.0: comment lines in a meet file are not echoed */
            if ((fname[1] == '!') && (nnotes < 64))
              {                         /* 2.4-r48: except #! lines, shown after the load */
              notes[nnotes] = (char *) malloc(strlen(fname) + 1);
              if (notes[nnotes])
                (void)ez_strcpy_fit(notes[nnotes++], fname + 2 + (fname[2] == ' '));
              }
            }
          else
            loop_on_infile = editcmd(fname);
          }
        }
      (void) fclose(data);
      cformat_suspend(0);
      comps_noted = 0;
      for (k = 0; k < nnotes; k++)      /* 2.4-r48: the file's #! notes */
        {
        (void)printf("# %s\n", notes[k]);
        free(notes[k]);
        }
      nnotes = 0;
      if (err_save != num_errors)
        (void)printf("*** %d ERRORS ENCOUNTERED DURING '<' COMMAND ***\n",
                     num_errors - err_save);
      if (warn_save != num_warnings)
        (void)printf("*** %d WARNINGS ENCOUNTERED DURING '<' COMMAND ***\n",
                     num_warnings - warn_save);
      pause_on_error = 0;
      return (1);
      }
    else
      {
      (void)eprintf("File failed to open. '%s'\n",token);
      return (0);
      }
  else 
    {
    (void)eprintf("Filename required. (not done)\n");
    if (autohelp)
      (void)send_help("<");
    return (0);
    }
  } /* process_file */

/*****************************************************************************
/*            S O R T _ C O M P
/*****************************************************************************/
int sort_comp()
  {
  int j, k;

  /* return   0 = user requested to stop output          */
  /*          1 = no division members found              */
  /*        > 1 = (division members -1) found and sorted */

  /* (void)printf(" sort_comp\n"); */
  sort_ptr_len = j = k = 0;
  ucomp = first_comp;
  while (IScomp(ucomp))
    {
    if (C_VISIBLE(ucomp))
      j++;
    ucomp = ucomp->next_comp;
    }
  if (sort_ptr)
    free(sort_ptr);
  sort_ptr=(comp_ptr *)malloc((size_t)(j * sizeof(comp_ptr)));
  if (sort_ptr)
    {
    ucomp = first_comp;
    while (IScomp(ucomp))
      {
      if (C_VISIBLE(ucomp))
        {
        sort_ptr[k] = ucomp;
        k++;
        }
      ucomp = ucomp->next_comp;
      }
    sort_ptr_len = j;    
    qsort(sort_ptr, sort_ptr_len, (int) sizeof(comp_ptr), compare_numbers);
    }
  else
    {
    (void)eprintf("Unable to allocate space for sorting competitor info.\n");
    return (0);
    }

  return (sort_ptr_len + 1);
  } /* sort_comp */
    
/*****************************************************************************
/*            S O R T _ D I V I S I O N 
/*****************************************************************************/
int sort_division(int div, int subdiv, int event, int all, int stat)
  {
  int j;

  /* return   0 = user requested to stop output          */
  /*          1 = no division members found              */
  /*        > 1 = (division members -1) found and sorted */

  /* (void)printf(" sort_division\n"); */
  sort_ptr_len = 0;
  SETudiv(div, subdiv);
  if ((ISdiv(udiv)) && (udiv->td_members > 0))
    {
    if (sort_ptr)
      free(sort_ptr);
    /* printf("malloc(%d)\n", (udiv->td_members * sizeof(comp_ptr))); */
    /* init sort structure */   
    sort_ptr=(comp_ptr *)malloc((size_t)(udiv->td_members * sizeof(comp_ptr)));
    if (!sort_ptr)
      {
      (void)eprintf("Unable to allocate space for sorting division info.\n");
      return (0);
      }
    sort_ptr_len = udiv->td_members;
    for (j = 0, ucomp = udiv->first_member; IScomp(ucomp); ucomp = ucomp->next_div)
      {
      if (C_VISIBLE(ucomp))
        {
        sort_ptr[j] = ucomp;
        j++;
        }
      /*
      else
        (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
      */
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
      }
    sort_ptr_len = j;    
    SETuevent(event);
    qsort(sort_ptr, sort_ptr_len, (int) sizeof(comp_ptr), compare_scores);
    if (!tprintf("\nDivision [%d.%d] %s \t(count = %2d) [SORTED BY %s]\n", 
                 udiv->td_number, 
                 udiv->td_subnumber, 
                 udiv->td_name, 
                 udiv->td_members, 
                 e_names[uevent - 1]))
      return(0);
    
    (void)set_position(div, subdiv, uevent);
    
    for (j = 0; j < sort_ptr_len; j++)
      {
      if (!tprintf("  %03d %s %s of %s %s [%6.3lf]  %s\n",
                   sort_ptr[j]->comp_number,
                   SNAME(j),
                   sp1(full_name_len - strlen(SNAME(j))),
                   sort_ptr[j]->team_info->td_name,
                   sp2(team_len - strlen(sort_ptr[j]->team_info->td_name)),
                   SCSCORE(j, uevent - 1),
                   SPOS(j, uevent - 1)))
        return(0);
      }
    if (stat)
      (void)stat_division(div, subdiv, event, 1);
    }
  else 
    return (1);
  return (sort_ptr_len + 1);
  } /* sort_division */

/*****************************************************************************
/*            S O R T _ T E A M 
/*****************************************************************************/
/* 2.0: the coach report lists a team by division, and by score within a  */
/* division; other team listings keep the plain score order               */
int team_by_division = 0;
int team_div_aa      = 0;      /* plain COACh: every event, by division then all around */

static int compare_div_scores(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;

  if (a->div_info->td_number != b->div_info->td_number)
    return ((a->div_info->td_number > b->div_info->td_number) ? 1 : -1);
  if (a->div_info->td_subnumber != b->div_info->td_subnumber)
    return ((a->div_info->td_subnumber > b->div_info->td_subnumber) ? 1 : -1);
  return (compare_scores(j, i));
  } /* compare_div_scores */

int sort_team(int team, int subteam, int event, int all, int stat)
  {
  int j, k;

  /* return   0 = user requested to stop output      */
  /*          1 = no team members found              */
  /*        > 1 = (team members -1) found and sorted */

  /* (void)printf(" sort_team\n"); */
  /* 2.0: places are a competitor's place within his or her division; they  */
  /* are worked out division by division, so do every division first (this  */
  /* reorders sort_ptr, which is built below), or only the last division    */
  /* computed would show places in a team listing                           */
  {
  div_ptr  pd;
  for (pd = first_div; ISdiv(pd); pd = pd->td_next)
    (void)set_div_positions(pd->td_number, pd->td_subnumber);
  }
  SETuteam(team, subteam);
  sort_ptr_len = 0;
  if ((ISteam(uteam)) && (uteam->td_members > 0))
    {
    if (sort_ptr)
      free(sort_ptr);
    /* printf("malloc(%d)\n",(uteam->td_members*sizeof(comp_ptr))); */
    sort_ptr = (comp_ptr *) malloc((size_t) (uteam->td_members*sizeof(comp_ptr)) ); /* init sort structure */   
    if (!sort_ptr)
      {
      (void)eprintf("Unable to allocate space for sorting team info.\n");
      return (0);
      }
    sort_ptr_len = uteam->td_members;
    for (j = 0, ucomp = uteam->first_member; IScomp(ucomp); ucomp = ucomp->next_team)
      {
      if (C_VISIBLE(ucomp))
        {
        sort_ptr[j] = ucomp;
        j++;
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
        }
      /*
      else
        (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
      */
      }
    sort_ptr_len = j;    
    SETuevent(event);
    /* the coach report for one event is listed by division; the all-events */
    /* table (no event named) is listed by all around, highest first        */
    qsort(sort_ptr, sort_ptr_len, (int) sizeof(comp_ptr),
          ((team_by_division && !all) || team_div_aa) ? compare_div_scores : compare_scores);

    if (!tprintf("\nTeam [%d] %s \t(count = %2d) [%s%s] \t{%-7.3lf}\n", 
                 uteam->td_number, 
                 uteam->td_name, 
                 uteam->td_members, 
                 ((team_by_division && !all) || team_div_aa) ? "BY DIVISION, THEN " : "SORTED BY ",
                 e_names[uevent - 1], 
                 uteam->td_score))
      return(0);
    if (uteam->td_info != (char *) NULL)
      if (!tprintf("%s\n", uteam->td_info))
        return(0);

    for (j = 0; j < sort_ptr_len; j++)
      {
      if (team_by_division && j > 0 &&
          (sort_ptr[j]->div_info != sort_ptr[j - 1]->div_info) && !all)
        if (!tprintf("\n"))              /* a blank line between divisions */
          return(0);
      if (!all)
        {
        if (!tprintf("  %03d %s %s in %s %s [%6.3lf] %s\n",
                     sort_ptr[j]->comp_number,
                     SNAME(j),
                     sp1(full_name_len - strlen(SNAME(j))),
                     sort_ptr[j]->div_info->td_name,
                     sp2(div_len - strlen(sort_ptr[j]->div_info->td_name)),
                     SCSCORE(j, uevent-1),
                     SPOS(j, uevent-1)))
          return(0);
        }
      else
        { /* all */
        { /* 2.0: say which divisions the places below refer to */
        div_ptr  ld;
        int      first_ld = 1;
        (void)tprintf("Places per comp divisions (div):");
        for (ld = first_div; ISdiv(ld); ld = ld->td_next)
          {
          int  q, present = 0;
          for (q = 0; q < sort_ptr_len; q++)
            if (sort_ptr[q]->div_info == ld)
              present = 1;
          if (present)
            {
            (void)tprintf("%s %d.%d %s", first_ld ? "" : ",", ld->td_number, ld->td_subnumber, ld->td_name);
            first_ld = 0;
            }
          }
        (void)tprintf("\n");
        }
        { /* 2.4-r34: compact columns sized by the data actually shown */
        int  dw[MAXEVENTS + 1], pw[MAXEVENTS + 1], cw[MAXEVENTS + 1];
        char  cell[64];
        for (k = 0; k <= eventcount; k++)
          {
          dw[k] = 5;
          pw[k] = 1;
          for (j = 0; j < sort_ptr_len; j++)
            {
            (void)ez_sprintf(cell, "%.3lf", SCSCORE(j, k));
            if ((int) strlen(cell) > dw[k])
              dw[k] = (int) strlen(cell);
            if ((int) strlen(SPOS(j, k)) > pw[k])
              pw[k] = (int) strlen(SPOS(j, k));
            }
          cw[k] = dw[k] + 1 + pw[k];
          if (cw[k] < (int) strlen(e_names[k]))
            cw[k] = (int) strlen(e_names[k]);
          }
        (void)ez_sprintf(outmsg, "%-7s %s%s%-4s%-4s",
                      "custom#",
                      "competitor",
                      sp2(full_name_len-strlen("competitor") + 1),
                      "#", "div");
        for (j = 0; j <= eventcount; j++)
          {
          (void)ez_sprintf(token, "%-*s%c", cw[j], e_names[j], (j == eventcount) ? '\0' : ' ');
          (void)ez_strcat(outmsg, token);
          }
        if (!tprintf("%s\n", outmsg))
          return(0);
        for (j = 0; j < sort_ptr_len; j++)
          {
          if (team_div_aa && j > 0 && sort_ptr[j]->div_info != sort_ptr[j - 1]->div_info)
            if (!tprintf("\n"))
              return(0);
          (void)ez_sprintf(outmsg, "%-7s %s%s%03d %d.%-2d ",
                        sort_ptr[j]->customno,
                        SNAME(j),
                        sp2(full_name_len - strlen(SNAME(j)) + 1), 
                        sort_ptr[j]->comp_number,
                        sort_ptr[j]->div_info->td_number, sort_ptr[j]->div_info->td_subnumber);
          for (k = 0; k <= eventcount; k++)
            {
            (void)ez_sprintf(token,"%*.3lf %-*s%c",
                          dw[k],
                          SCSCORE(j, k),
                          cw[k] - dw[k] - 1,
                          SPOS(j, k),
                          (k == eventcount) ? '\0' : ' ');
            (void)ez_strcat(outmsg, token);
            }
          if (!tprintf("%s\n", outmsg))
            return(0);
          }
        }
        } /* all */
      }
    if (stat && (!all))
      (void)stat_team(team, subteam, event, 1);
    }
  else
    { /* 2.0: say why nothing was listed instead of printing nothing */
    if (!ISteam(uteam))
      (void)eprintf("Team %d is not defined.\n", team);
    else
      (void)printf("Team [%d] %s has no competitors.\n", uteam->td_number, uteam->td_name);
    return (1);
    }
  return (sort_ptr_len + 1);
  } /* sort_team */

/*****************************************************************************
/*            R E P E A T
/*****************************************************************************/
/* generate spaces to fill in fixed width fields with */
char *repeat(int num, char it)
  {
  int j;

  s1[0] = '\0';
  if (num > 0)
    {
    for (j = 0; j < num ; j++)
      s1[j] = it;
    s1[num] = '\0';
    }
  return(s1);
  } /* repeat */
 
/*****************************************************************************
/*            S P 1 
/*****************************************************************************/
/* generate spaces to fill in fixed width fields with */
char *sp1(int num)
  {
  int j;

  s1[0] = '\0';
  if (num > 0)
    {
    for (j = 0; j < num ; j++)
      s1[j] = ' ';
    s1[num] = '\0';
    }
  return(s1);
  } /* sp1 */
 
/*****************************************************************************
/*            S P 2 
/*****************************************************************************/
char *sp2(int num) /* bug with AZTEC C prohibits two of this */
  {                /* function in the same fprintf call      */
  int j;

  s2[0] = '\0';
  if (num > 0)
    {
    for (j = 0; j < num ; j++)
      s2[j] = ' ';
    s2[num] = '\0';
    }
  return(s2);
  } /* sp2 */
    
/*****************************************************************************
/*            T P R I N T F
/*****************************************************************************/
int tprintf(char *fmt, ...)
  {
  va_list args;
  va_start(args, fmt);
  if (paged_count >= (screensize - 1))
    {
    paged_count = 0;
    if (!continue_y_n())
      return(0);
    }
  if (printer) /* print to auxiliary file if indicated */
    (void) vfprintf(printer, fmt, args);  
  (void) vfprintf(stdout, fmt, args); /* print to screen (aka: stdout, always) */
  va_end(args);
  paged_count++;
  return (1);
  } /* tprintf */

/*****************************************************************************
/*            U P D A T E _ O U T P U T
/*****************************************************************************/
/*****************************************************************************
/*            W R I T E _ T E M P L A T E _ T E X T
/*
/*  2.0: a template is the setup of a meet written as plain text (the old
/*  command-line format, no competitors) so it can be edited in any text
/*  editor.  It is saved with the .ez2 extension and read like any meet.
/*****************************************************************************/
static void write_setup_lines(FILE *f)
  {
  int         j;
  alias_ptr   al;
  div_ptr     dv;
  team_ptr    tm;

  for (j = 0; j < eventcount && e_names[j]; j++)
    (void)fprintf(f, "e %d \"%s\"\n", j + 1, e_names[j]);
  for (dv = first_div; ISdiv(dv); dv = dv->td_next)
    (void)fprintf(f, "d %d.%d \"%s\" \t%d %d\n", dv->td_number, dv->td_subnumber, dv->td_name,
                  dv->td_range[TD_LIMIT], dv->td_range[TD_BASE]);
  for (tm = first_team; ISteam(tm); tm = tm->td_next)
    (void)fprintf(f, "t %d \"%s\" \"%s\"\n", tm->td_number, tm->td_name, (tm->td_info) ? tm->td_info : "");
  (void)fprintf(f, "meet \"%s\"\n", meet_title);
  (void)fprintf(f, "host \"%s\"\n", host_location);
  (void)fprintf(f, "method %d %d\n", method, team_scores_count);
  (void)fprintf(f, "seed %d\n", seed_value);
  (void)fprintf(f, "highscore %g\n", highscore);
  (void)fprintf(f, "break %s\n", breakit ? "on" : "off");
  (void)fprintf(f, "lowscore %s\n", lowscore ? "on" : "off");
  if (cformat_text()[0])
    (void)fprintf(f, "fields c %s\n", cformat_text());
  for (al = alias_head; al; al = al->next)
    (void)fprintf(f, "alias %s %s\n", al->name, al->text);
  } /* write_setup_lines */

int write_template_text(char *filename)
  {
  FILE       *f = fopen(filename, "w");

  if (!f)
    {
    (void)eprintf("File failed to open. '%s'\n", filename);
    return (0);
    }
  (void)fprintf(f, "# EZScoring template: plain text, edit freely.  Read it with TEMplate <name>.\n");
  (void)fprintf(f, "# e <n> \"event\"   d <n.s> \"division\" <limit> <base>   t <n> \"team\" \"info\"\n");
  write_setup_lines(f);
  (void)fclose(f);
  return (1);
  } /* write_template_text */

/* 2.0: the setup lines a template could hold, shown on the screen (and the */
/* printer while PRInt is on)                                                 */
int show_template_setup(void)
  {
  FILE *f = tmpfile();
  char  line[TLEN];

  if (!f)
    return (0);
  write_setup_lines(f);
  rewind(f);
  while (fgets(line, sizeof(line), f))
    if (!tprintf("  %s", line))
      break;
  (void)fclose(f);
  return (1);
  } /* show_template_setup */

/* 2.0: EXPort -text: the meet as plain editable text.  setup = the events, */
/* divisions, teams and settings; scores = each competitor's scores.  The   */
/* competitor lines are always classic order, so they read the same under   */
/* any template; the meet's own format is switched back after them.         */
int export_meet_text(char *filename, int setup, int scores)
  {
  FILE       *f = fopen(filename, "w");
  comp_ptr    c;
  int         j;

  if (!f)
    {
    (void)eprintf("File failed to open. '%s'\n", filename);
    return (0);
    }
  (void)fprintf(f, "# EZScoring meet text: plain text, edit freely, give it the .ez2 extension.\n");
  (void)fprintf(f, "# %s%s%s\n", setup ? "setup, " : "", "competitors",
                scores ? ", scores" : " (no scores)");
  if (setup)
    write_setup_lines(f);
  if (cformat_text()[0])
    (void)fprintf(f, "fields c classic\n");
  (void)fprintf(f, "# custom#   div team \"competitor\"  number%s\n", scores ? " {scores}" : "");
  for (c = first_comp; IScomp(c); c = c->next_comp)
    {
    (void)fprintf(f, "c %-8s %d.%d %3d  \"%s\"  %03d", c->customno,
                  c->div_info->td_number, c->div_info->td_subnumber,
                  c->team_info->td_number, c->name, c->comp_number);
    if (scores)
      {
      for (j = 0; j < eventcount; j++)
        (void)fprintf(f, " %6.3lf", CSCORE(c, j));
      (void)fprintf(f, " %6.3lf", CSCORE(c, eventcount));
      }
    (void)fprintf(f, "\n");
    }
  if (cformat_text()[0])
    (void)fprintf(f, "fields c %s\n", cformat_text());
  (void)fclose(f);
  return (1);
  } /* export_meet_text */

int update_output(char *filename)
  {
  int j;
  alias_ptr alias;
  /* Do not check for existing file if the file */
  /* name is equal to the default output file   */
  /* (void)printf(" update_output\n"); */
  if (strcmp(filename, update_file) && !check_overwrite(filename))
    return(0);
  if (meetdb_is_db_name(filename))      /* 2.0: a meet is a SQLite file */
    return (meetdb_save(filename));
    
  if ((data = fopen(filename,"w")) != NULL)
    {
    if (!strcmp(filename, printer_name))
      (void)fprintf(data,"%c", cnd_print);
    /* print required event data */
    (void)fprintf(data, "# event information\n");
    for (j = 0; j < eventcount && e_names[j]; j++)
      (void) fprintf(data, "e %d \"%s\"\n", j + 1, e_names[j]);
    /* print required division data */
    (void)fprintf(data, "# division information\n");
    udiv = first_div;
    while (ISdiv(udiv))
      {
      (void) fprintf(data, "d %d.%d \"%s\" \t%d %d\n", udiv->td_number, udiv->td_subnumber, udiv->td_name , udiv->td_range[TD_LIMIT], udiv->td_range[TD_BASE] );
      udiv = udiv->td_next;
      }
    /* print required team data */
    (void)fprintf(data, "# team information\n");
    uteam = first_team;
    while (ISteam(uteam))
      {
      (void) fprintf(data, "t %d \"%s\" \"%s\"\n", uteam->td_number, uteam->td_name, (uteam->td_info) ? uteam->td_info : "");
      uteam = uteam->td_next;
      }
    (void)fprintf(data,"meet \"%s\"\n",meet_title);
    (void)fprintf(data,"host \"%s\"\n",host_location);
    (void)fprintf(data,"method %d %d\n",method, team_scores_count);              
    (void)fprintf(data,"seed %d\n", seed_value);
    (void)fprintf(data,"break %s\n", breakit ? "on" : "off");
    (void)fprintf(data,"lowscore %s\n", lowscore ? "on" : "off");
    alias = alias_head;
    while(alias)
      {
      (void) fprintf(data,"alias %s %s\n", alias->name, alias->text);
      alias = alias->next;
      }

    (void)fprintf(data,"# competitor information\n# custom#      div team competitor          Number {scores}   \n"); 
    (void)printf("data saved to file %s (output format == %s)\n",
                 filename, (outputformat == DIV) ? "division" : (outputformat == TEAM) ? "team" : "original"); 

    if (outputformat == ORIG)
      {
      ucomp = first_comp;
      while (IScomp(ucomp))
        {
        (void)fprintf(data,"c %-8s %d.%d %3d  \"%s\" %s  %03d ", 
                      ucomp->customno, 
                      ucomp->div_info->td_number, 
                      ucomp->div_info->td_subnumber, 
                      ucomp->team_info->td_number, 
                      ucomp->name, 
                      sp1(full_name_len - (strlen(ucomp->name)) + 1), 
                      ucomp->comp_number);
        for (j = 0; j < eventcount; j++)
          (void)fprintf(data," %6.3lf", CSCORE(ucomp, j));
        (void)fprintf(data," %6.3lf \n", /* all around */
                      CSCORE(ucomp, eventcount));
        ucomp = ucomp->next_comp;
        }
      }
  
    if (outputformat == DIV)
      {
      udiv = first_div;
      while (ISdiv(udiv))
        {
        ucomp = udiv->first_member;
        while (IScomp(ucomp))
          {
          (void)fprintf(data,"c %-8s %d.%d %3d  \"%s\" %s  %03d ", 
                        ucomp->customno, 
                        ucomp->div_info->td_number, 
                        ucomp->div_info->td_subnumber, 
                        ucomp->team_info->td_number, 
                        ucomp->name, 
                        sp1(full_name_len - (strlen(ucomp->name)) + 1), 
                        ucomp->comp_number);
          for (j = 0; j < eventcount; j++)
            (void)fprintf(data," %6.3lf", CSCORE(ucomp, j));
          (void)fprintf(data," %6.3lf \n", /* all around */
                        CSCORE(ucomp, eventcount));
          ucomp = ucomp->next_div;
          }
        udiv = udiv->td_next;
        }
      }
  
    if (outputformat == TEAM)
      {
      uteam = first_team;
      while (ISteam(uteam))
        {
        ucomp = uteam->first_member;
        while (IScomp(ucomp))
          {
          (void)fprintf(data,"c %-8s %d.%d %3d  \"%s\" %s  %03d ", 
                        ucomp->customno, 
                        ucomp->div_info->td_number, 
                        ucomp->div_info->td_subnumber, 
                        ucomp->team_info->td_number, 
                        ucomp->name, 
                        sp1(full_name_len - (strlen(ucomp->name)) + 1), 
                        ucomp->comp_number);
          for (j = 0; j < eventcount; j++)
            (void)fprintf(data," %6.3lf", CSCORE(ucomp, j));
          (void)fprintf(data," %6.3lf \n", /* all around */
                        CSCORE(ucomp, eventcount));
          ucomp = ucomp->next_team;
          }
        uteam = uteam->td_next;
        }
      }
  
    if (!strcmp(filename, printer_name))
      (void)fprintf(data, "%c", std_print);
    (void) fclose(data);
    needs_to_update = 0;
    return (1);
    }
  else
    {
    (void)eprintf("File failed to open. '%s'\n", filename);
    return (0);
    }
  } /* update_output */

/*****************************************************************************
/*            W P R I N T F
/*****************************************************************************/
int ez_wprintf(char *fmt, ...)
  {
  va_list args;
  va_start(args, fmt);
  (void)fprintf(stdout, "\aWarning: ");
  (void)vfprintf(stdout, fmt, args);
  if (pause_on_error)
    return(continue_y_n());
  return (1);
  } /* ez_wprintf */
