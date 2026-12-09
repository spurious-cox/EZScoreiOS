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
/*   2.4-r59: this file keeps the screen output (tprintf, eprintf, CREDits),
/*   the d, t and event listings, the final, award and roster reports and
/*   command files.  The rest moved by responsibility: members.c (member
/*   lists), printer.c (print queues, PDF, OPEn_PRINTER), sorting.c,
/*   labels.c and meettext.c (meets and templates as text, the update file).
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
  double       maxv = ez.highscore;
  if (k == ez.eventcount)              /* the all around sums the events */
    maxv *= (double) ((ez.eventcount) ? ez.eventcount : 1);
  (void)ez_sprintf(t, "%.3lf", maxv);
  return ((int) strlen(t));
  }

/* width of the place field that may share the cell ("112thT") */
#define PLACE_WIDTH 6

static int colw(int k, int withplace)
  {
  int  dm = data_width(k) + ((withplace) ? (PLACE_WIDTH + 1) : 0);
  int  w  = ez.e_names_len[k];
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
  ez.paged_count = 0;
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
    for ( j = k = 0; j < (ez.eventcount * 2); j += 2, k++)
      {
      if (!tprintf(" [%d] %-16s %6.3lf %s\n",k + 1, ez.e_names[k], CSCORE(comp,k), CPOS(comp, k)))
        return (0);
      }
    if (!tprintf("     All Around       %6.3lf\n", CSCORE(comp,ez.eventcount)))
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
  if (gettoken(info, ez.token, &j, 0))
    {
    (void)ez_strcpy(ez.utoken, ez.token);
    xteam = xtsub = 0;
    (void) capture_sub( ez.token, &xteam, &xtsub);
    /* subteams are now ignored */
    xtsub = 0;
    while (gettoken(info, ez.token, &j, 0))
      {
      /* printf("%s\n", token); */
      if ((!strncmp(ez.token, "-all", MAX(strlen(ez.token), 4))) || (!strncmp(ez.token, "-statistics", MAX(strlen(ez.token), 4))))
        {
        if (!strncmp(ez.token, "-all", MAX(strlen(ez.token), 4)))
          all++;
        if (!strncmp(ez.token, "-statistics", MAX(strlen(ez.token), 4)))
          stat++;
        }
      else
        atok = atoi(ez.token);
      }
    ez.team_by_division = 0;               /* the TEAM listing keeps the plain score order */
    ez.team_div_aa = 0;
    if (xteam)
      if (all)
        for ( j = 1; j <= (ez.eventcount + 1); j++)
          (void)sort_team(xteam, xtsub, j, 0, stat);
      else
        (void)sort_team(xteam, xtsub, atok, 0, stat);
    else
      return 0;
    }
  else
    {
    ez.uteam = ez.first_team;
    while (ISteam(ez.uteam))
      {
      if (!tprintf("Team [%d] %-20s \t(count = %2d) %sVISIBLE]   \t{%7.3lf}\n", 
                   ez.uteam->td_number, ez.uteam->td_name, 
                   ez.uteam->td_members, 
                   (ez.uteam->td_mark) ? "  [" : "[IN",
                   ez.uteam->td_score))
        break;
      ez.uteam = ez.uteam->td_next;                                                          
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
  if (gettoken(info, ez.token, &j, 0))
    {
    (void)ez_strcpy(ez.utoken, ez.token);
    xdiv = xdsub = 0;
    (void) capture_sub( ez.token, &xdiv, &xdsub);
    /* (void)printf("division=%d subdivision=%d\n", xdiv, xdsub); */
    while (gettoken(info, ez.token, &j, 0))
      {
      /* printf("%s\n", token); */
      if ((!strncmp(ez.token, "-all", MAX(strlen(ez.token), 4))) || (!strncmp(ez.token, "-statistics", MAX(strlen(ez.token), 4))))
        {
        if (!strncmp(ez.token, "-all", MAX(strlen(ez.token), 4)))
          all++;
        if (!strncmp(ez.token, "-statistics", MAX(strlen(ez.token), 4)))
          stat++;
        }
      else
        atok = atoi(ez.token);
      }
    SETudiv(xdiv, xdsub);
    if (ISdiv(ez.udiv))
      if (all)
        for ( j = 1; j <= (ez.eventcount + 1); j++)
        (void)sort_division(xdiv, xdsub, j, all, stat);
      else
        (void)sort_division(xdiv, xdsub, (atok) ? atok : ez.eventcount + 1, all, stat);   /* no event: the all around */
    else
      return 0;
    }
  else
    { 
    ez.udiv = ez.first_div;
    ez.paged_count = 0;
    while (ISdiv(ez.udiv))
      {
      set_div_positions(ez.udiv->td_number, ez.udiv->td_subnumber);
      if (!tprintf("Division [%d.%d] %s %s \t(count = %2d) %sVISIBLE]\n", 
                   ez.udiv->td_number, ez.udiv->td_subnumber, ez.udiv->td_name, 
                   sp1(ez.div_len - strlen(ez.udiv->td_name)),
                   ez.udiv->td_members,
                   (ez.udiv->td_mark) ? "  [" : "[IN"))
        break;
      ez.udiv = ez.udiv->td_next;                                                          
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
  if (ez.pause_on_error)
    {
    (void)fprintf(stdout, "%s\n", ez.lineptr);
    (void)fprintf(stdout,"\aError: ");
    (void)vfprintf(stdout, fmt, args);
    if (!continue_y_n())
      return(0);
    ez.paged_count = 0;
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
/*            P R I N T _ F I N A L   
/*****************************************************************************/
int print_final(char *print_file, int how_line)
  {
  int              j, k;
  int              max_len;
  int              divisions_printed = 0;
  int              scored;
  /* (void)printf(" print_final\n"); */
  if (!open_printer(ez.final_print))
    return (14);

  (void)fprintf(ez.printer, "\nScoring by %s Version %s \n", PGM, VERSION);
  (void)fprintf(ez.printer, "meet: %s\nhost: %s\n", ez.meet_title, ez.host_location); 
  /* print required team data */

  max_len = (ez.full_name_len > (ez.team_len + 3)) ? ez.full_name_len : ez.team_len + 3;

  ez.udiv = ez.first_div;
  while (ISfile(ez.printer) && ISdiv(ez.udiv))
    {
    if (ez.udiv->td_members)
      {
      (void)set_div_positions(ez.udiv->td_number, ez.udiv->td_subnumber);
      scored = 0;                       /* 2.0: a division prints once any competitor has any score */
      for (j = 0; j < ez.sort_ptr_len && !scored; j++)
        for (k = 0; k <= ez.eventcount; k++)
          if (SCSCORE(j, k) != 0.0)
            {
            scored = 1;
            break;
            }
      if ((ez.sort_ptr_len) && (scored || how_line == ZEROLINE)) /* avoid undone division report */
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
            (void)fprintf(ez.printer, "\n\n%s\n", ez.udiv->td_name);
            for (k = 0; k < strlen(ez.udiv->td_name); k++)
              (void)fprintf(ez.printer, "-");
            (void)fprintf(ez.printer, "\n%-8s %s%s",
                          "custom#",
                          "competitor",
                          sp1(max_len - strlen("competitor")));
            for (k = 0; k <= ez.eventcount; k++)
              (void)fprintf(ez.printer,"%*s", colw(k, 0), ez.e_names[k]);
            (void)fprintf(ez.printer, "\n");

            /* write 2 lines per competitor, with a blank before each  */
            for (j = 0; j < ez.sort_ptr_len; j++)
              {
              (void)fprintf(ez.printer, "\n");
              /* line 1  */
              (void)fprintf(ez.printer, "%-8s %s%s",
                            ez.sort_ptr[j]->customno,
                            SNAME(j),
                            sp1(max_len - strlen(SNAME(j))));
              for (k = 0; k <= ez.eventcount; k++)
                (void)fprintf(ez.printer,"%*.3lf", colw(k, 0), SCSCORE(j, k));
              (void)fprintf(ez.printer, "\n");
              /* line 2 */
              (void)fprintf(ez.printer, "     %03d of %s%s",
                            ez.sort_ptr[j]->comp_number,
                            ez.sort_ptr[j]->team_info->td_name,
                            sp1(max_len - (strlen(ez.sort_ptr[j]->team_info->td_name)) - 3));
              for (k = 0; k <= ez.eventcount; k++)
                (void)fprintf(ez.printer,"%*s", colw(k, 0), SPOS(j, k));
              (void)fprintf(ez.printer, "\n");
              }
            break;
          case ZEROLINE:
            ez.udiv = ez.udiv->td_next;                                                          
            while (ISdiv(ez.udiv))
              {
              if (ez.udiv->td_members)
                (void)set_div_positions(ez.udiv->td_number, ez.udiv->td_subnumber);
              ez.udiv = ez.udiv->td_next;                                                          
              }
            /* the preceeding loop sets all the div scores and permits exit of the loop normally */
            if (sort_comp())
              {
              (void)fprintf(ez.printer, "\n%-8s %s%s%s%s%-4s  ",
                            "custom#", 
                            "team",
                            sp1(ez.team_len-strlen("team") + 1),
                            "competitor",
                            sp2(ez.full_name_len-strlen("competitor") + 1),
                            "#");
      
              for (j = 0; j <= ez.eventcount; j++)
                (void)fprintf(ez.printer,"%-*s%c", colw(j, 1), ez.e_names[j], (j == ez.eventcount) ? '\n' : ' ');
              for (j = 0; j < ez.sort_ptr_len; j++)
                {
                (void)fprintf(ez.printer, "%-8s %s%s%s%s %03d  ",
                              ez.sort_ptr[j]->customno,
                              ez.sort_ptr[j]->team_info->td_name,
                              sp1(ez.team_len - (strlen(ez.sort_ptr[j]->team_info->td_name)) + 1),
                              SNAME(j),
                              sp2(ez.full_name_len - strlen(SNAME(j)) + 1),
                              ez.sort_ptr[j]->comp_number);
                for (k = 0; k <= ez.eventcount; k++)
                  (void)fprintf(ez.printer,"%*.3lf %-*s%c",
                                data_width(k),
                                SCSCORE(j, k),
                                place_width(k),
                                SPOS(j, k),
                                (k == ez.eventcount) ? '\n' : ' ');
                }
              }
            break;
          case ONELINE:
          default:
            (void)fprintf(ez.printer, "\n%s\n", ez.udiv->td_name);
            (void)fprintf(ez.printer, "%-8s %s%s%s%s%-4s  ",
                          "custom#", 
                          "team",
                          sp1(ez.team_len-strlen("team") + 1),
                          "competitor",
                          sp2(ez.full_name_len-strlen("competitor") + 1),
                          "#");
    
            for (j = 0; j <= ez.eventcount; j++)
              (void)fprintf(ez.printer,"%-*s%c", colw(j, 1), ez.e_names[j], (j == ez.eventcount) ? '\n' : ' ');
            for (j = 0; j < ez.sort_ptr_len; j++)
              {
              (void)fprintf(ez.printer, "%-8s %s%s%s%s %03d  ",
                            ez.sort_ptr[j]->customno,
                            ez.sort_ptr[j]->team_info->td_name,
                            sp1(ez.team_len - (strlen(ez.sort_ptr[j]->team_info->td_name)) + 1),
                            SNAME(j),
                            sp2(ez.full_name_len - strlen(SNAME(j)) + 1),
                            ez.sort_ptr[j]->comp_number);
              for (k = 0; k <= ez.eventcount; k++)
                (void)fprintf(ez.printer,"%*.3lf %-*s%c",
                              data_width(k),
                              SCSCORE(j, k),
                              place_width(k),
                              SPOS(j, k),
                              (k == ez.eventcount) ? '\n' : ' ');
              }
            break;
          }
        divisions_printed++;
        }
      }
    ez.udiv = (ez.udiv) ? ez.udiv->td_next : DNIL;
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
        if (!tprintf("\nAward division: [%d.%d] %s\n", div, subdiv, ez.dname->td_name))
          return(0);
        }
      temp = next = (SRANK(0, event - 1));
      if (competed(ez.sort_ptr[0], event - 1)) 
        {
        if (!tprintf("  %s\n", ez.e_names[event - 1]))
          return(0);
        for (k = l = m = 0 ,last = 0.0, n = 1;
             ((((k < ez.sort_ptr_len) && (m < places)) || ((temp == next) && (k < ez.sort_ptr_len))) &&
              (!ez.lowscore || competed(ez.sort_ptr[k], event - 1))) ; k++)
          {
          temp = SRANK(k, event - 1);
          next = (k+1 < ez.sort_ptr_len) ? SRANK(k+1, event - 1) : 0.0;
          if (ez.breakit)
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
                       ez.sort_ptr[k]->name, /* gymnast */
                       ez.sort_ptr[k]->team_info->td_name)) /* gym team */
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
  if (ISdiv(ez.dname))
    {
    if (!tprintf("\nAward division: [%d.%d] %s\n", div, subdiv, ez.dname->td_name))
      return(0);
  
    for (j = 0; j <= ez.eventcount; j++)
      if (!print_award(div, subdiv, places, j + 1, 0))
        return 0;
    }
  else
    (void)eprintf("Requested division [%d.%d] is not defined.\n", div, subdiv) ;
  return (result);       
  } /* print_awards */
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
    out = ez.printer;
    }
  page_mode = (print_file != NULL) || (ez.printer != NULL);
  /* gather the lines: a heading for each team, then its competitors */
  cw = 24;
  for (tm = ez.first_team; ISteam(tm); tm = tm->td_next)
    {
    ez.uteam = tm;
    (void)presort_team_numbers(ez.uteam);
    if (!ez.sort_ptr_len)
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
    for (j = 0; j < ez.sort_ptr_len; j++)
      {
      (void)ez_sprintf(line, " %03d - %s", ez.sort_ptr[j]->comp_number, ez.sort_ptr[j]->name);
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
    ez.paged_count = 0;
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
        if (ez.printer)
          (void)fputs("\f", ez.printer);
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
          ez.paged_count = 0;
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

  if (gettoken(fname, ez.token, &j, 0))
    if (meetdb_is_db_name(ez.token) && meetdb_is_sqlite(ez.token))   /* 2.0: SQLite meet file */
      return (meetdb_load(ez.token));
    else if ((ez.data = fopen(ez.token, "r")) != NULL)
      {
      err_save = ez.num_errors;
      warn_save = ez.num_warnings;
      ez.pause_on_error = 1;
      cformat_suspend(1);               /* meet files hold canonical c lines */
      loop_on_infile = 1;
      ez.comps_noted = 0;
      nnotes = 0;
      while (loop_on_infile && (fname = fget_data(ez.data, ez.buffer)) != NULL)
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
      (void) fclose(ez.data);
      cformat_suspend(0);
      ez.comps_noted = 0;
      for (k = 0; k < nnotes; k++)      /* 2.4-r48: the file's #! notes */
        {
        (void)printf("# %s\n", notes[k]);
        free(notes[k]);
        }
      nnotes = 0;
      if (err_save != ez.num_errors)
        (void)printf("*** %d ERRORS ENCOUNTERED DURING '<' COMMAND ***\n",
                     ez.num_errors - err_save);
      if (warn_save != ez.num_warnings)
        (void)printf("*** %d WARNINGS ENCOUNTERED DURING '<' COMMAND ***\n",
                     ez.num_warnings - warn_save);
      ez.pause_on_error = 0;
      return (1);
      }
    else
      {
      (void)eprintf("File failed to open. '%s'\n",ez.token);
      return (0);
      }
  else 
    {
    (void)eprintf("Filename required. (not done)\n");
    if (ez.autohelp)
      (void)send_help("<");
    return (0);
    }
  } /* process_file */
/*****************************************************************************
/*            R E P E A T
/*****************************************************************************/
/* generate spaces to fill in fixed width fields with */
char *repeat(int num, char it)
  {
  int j;

  ez.s1[0] = '\0';
  if (num > 0)
    {
    for (j = 0; j < num ; j++)
      ez.s1[j] = it;
    ez.s1[num] = '\0';
    }
  return(ez.s1);
  } /* repeat */
 
/*****************************************************************************
/*            S P 1 
/*****************************************************************************/
/* generate spaces to fill in fixed width fields with */
char *sp1(int num)
  {
  int j;

  ez.s1[0] = '\0';
  if (num > 0)
    {
    for (j = 0; j < num ; j++)
      ez.s1[j] = ' ';
    ez.s1[num] = '\0';
    }
  return(ez.s1);
  } /* sp1 */
 
/*****************************************************************************
/*            S P 2 
/*****************************************************************************/
char *sp2(int num) /* bug with AZTEC C prohibits two of this */
  {                /* function in the same fprintf call      */
  int j;

  ez.s2[0] = '\0';
  if (num > 0)
    {
    for (j = 0; j < num ; j++)
      ez.s2[j] = ' ';
    ez.s2[num] = '\0';
    }
  return(ez.s2);
  } /* sp2 */
    
/*****************************************************************************
/*            T P R I N T F
/*****************************************************************************/
int tprintf(char *fmt, ...)
  {
  va_list args;
  va_start(args, fmt);
  if (ez.paged_count >= (ez.screensize - 1))
    {
    ez.paged_count = 0;
    if (!continue_y_n())
      return(0);
    }
  if (ez.printer) /* print to auxiliary file if indicated */
    (void) vfprintf(ez.printer, fmt, args);  
  (void) vfprintf(stdout, fmt, args); /* print to screen (aka: stdout, always) */
  va_end(args);
  ez.paged_count++;
  return (1);
  } /* tprintf */

/*****************************************************************************
/*            W P R I N T F
/*****************************************************************************/
int ez_wprintf(char *fmt, ...)
  {
  va_list args;
  va_start(args, fmt);
  (void)fprintf(stdout, "\aWarning: ");
  (void)vfprintf(stdout, fmt, args);
  if (ez.pause_on_error)
    return(continue_y_n());
  return (1);
  } /* ez_wprintf */
