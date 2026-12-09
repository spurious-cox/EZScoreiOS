/*****************************************************************************
/*  reports.c -- EZScoring engine: the STATistics, ZEROscores and ABOut commands and member lists
/*
/*  2.4-r59: split out of ezscoring.c with no change to the code; see CHANGELOG.md.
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

/*****************************************************************************
/*            S T A T I S T I C S
/*
/*  The STATistics keyword lived in the lost ezscoring.c (stat_help is
/*  declared in ezscoring.h but no surviving module defines or calls it).
/*  Reconstructed syntax:
/*      STATistics d <div#>[.sub] [event#]     division statistics
/*      STATistics t <team#>      [event#]     team statistics
/*  Without an event the all around is used.  Statistics may also be
/*  requested with the -statistics switch of the division and team
/*  commands.
/*****************************************************************************/
void stat_help(void)
  {
  (void)tprintf("statistics usage:\n");
  (void)tprintf("  STATistics d <div#>[.sub] [event#]   division statistics\n");
  (void)tprintf("  STATistics t <team#>      [event#]   team statistics\n");
  (void)tprintf("  (without an event number the all around is used)\n");
  } /* stat_help */

int statistics_cmd(char *line, int j)
  {
  int   item, sub;
  int   tevent = 0;
  char  which;
  static char stoken[ILEN];

  if (!gettoken(line, stoken, &j, 0))
    {
    stat_help();
    return (1);
    }
  (void)lowercase(stoken);
  which = stoken[0];
  if (((which != 'd') && (which != 't')) || (strlen(stoken) != 1))
    {
    stat_help();
    return (1);
    }
  if (!gettoken(line, stoken, &j, 0))
    {
    stat_help();
    return (1);
    }
  (void)capture_sub(stoken, &item, &sub);
  if (!item)
    {
    (void)eprintf("Unable to interpret '%s' as a %s.\n", stoken,
                  (which == 'd') ? "division" : "team");
    return (1);
    }
  if (gettoken(line, stoken, &j, 0))
    {
    tevent = atoi(stoken);
    if (!((tevent > 0) && (tevent <= ez.eventcount + 1)))
      {
      (void)eprintf("Invalid event: %s\n", stoken);
      if (ez.autohelp)
        stat_help();
      return (1);
      }
    }
  ez.paged_count = 0;
  if (which == 'd')
    {
    if (!stat_division(item, sub, tevent, 0))
      (void)eprintf("Division [%d.%d] has no competitors.\n", item, sub);
    }
  else
    {
    if (!stat_team(item, 0, tevent, 0))
      (void)eprintf("Team [%d] has no competitors.\n", item);
    }
  return (1);
  } /* statistics_cmd */

/* 2.4-r41: ZEROscores [d <div#>...|t <team#>...|<comp#>...] sets the event   */
/* scores (and the all around) to zero.  With nothing after it, everyone in    */
/* the meet.  It asks first; the competitors, teams and divisions are kept.    */
int zero_scores_cmd(char *line, int j)
  {
  static char  ztok[ILEN];
  comp_ptr     c;
  int          n = 0, k, ev, i, sub, mode = 0;    /* 0 all, 1 divisions, 2 teams, 3 competitors */
  int          sel[64], selsub[64], nsel = 0, any = 0;

  while (gettoken(line, ztok, &j, 0))
    {
    (void)lowercase(ztok);
    if (!strcmp(ztok, "d") || !strcmp(ztok, "t"))
      {
      if (mode)
        {
        (void)eprintf("Give divisions, teams or competitors, not a mix.\n");
        return (0);
        }
      mode = (ztok[0] == 'd') ? 1 : 2;
      continue;
      }
    if (!mode)
      mode = 3;
    if (nsel >= 64)
      break;
    (void)capture_sub(ztok, &i, &sub);
    if (!i)
      {
      (void)eprintf("Invalid request in '%s'. (ignored)\n", ztok);
      return (0);
      }
    sel[nsel] = i;
    selsub[nsel++] = sub;
    }
  if (mode && !nsel)
    {
    (void)eprintf("A division, team or competitor number is expected after '%s'.\n", line);
    return (0);
    }
  for (c = ez.first_comp; IScomp(c); c = c->next_comp)
    {
    any = (!mode);
    for (k = 0; k < nsel; k++)
      if ((mode == 1 && c->div_info->td_number == sel[k] &&
           (!selsub[k] || c->div_info->td_subnumber == selsub[k])) ||
          (mode == 2 && c->team_info->td_number == sel[k]) ||
          (mode == 3 && c->comp_number == sel[k]))
        any = 1;
    if (any)
      n++;
    }
  if (!n)
    {
    (void)eprintf("No competitors matched.\n");
    return (0);
    }
  (void)printf("Set all event scores of %d competitor%s to zero?  This cannot be undone.\n",
               n, (n == 1) ? "" : "s");
  if (!continue_y_n())
    {
    (void)printf("Scores unchanged.\n");
    return (0);
    }
  for (c = ez.first_comp; IScomp(c); c = c->next_comp)
    {
    any = (!mode);
    for (k = 0; k < nsel; k++)
      if ((mode == 1 && c->div_info->td_number == sel[k] &&
           (!selsub[k] || c->div_info->td_subnumber == selsub[k])) ||
          (mode == 2 && c->team_info->td_number == sel[k]) ||
          (mode == 3 && c->comp_number == sel[k]))
        any = 1;
    if (!any)
      continue;
    for (ev = 0; ev <= ez.eventcount; ev++)
      {
      DSCORE(c, ev) = 0.0;
      OSCORE(c, ev) = 0.0;
      }
    c->last_event = 0;
    }
  ez.needs_to_update = 1;
  ez.update_count++;
  (void)printf("NOTE: %d competitor%s set to zero.\n", n, (n == 1) ? "" : "s");
  return (n);
  } /* zero_scores_cmd */

/* 2.4-r27: ABout c|t|d <#> displays everything known about one      */
/* competitor, team, or division                                      */
/* highest all around score first; equal scores by competitor number */
static int  about_ev = -1;     /* event index a d or t report shows; -1 = all around */

static int compare_all_around(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;
  int       ev = (about_ev < 0) ? ez.eventcount : about_ev;
  double    diff = CSCORE(b, ev) - CSCORE(a, ev);

  if (ez.lowscore)
    {
    double  ra = rank_score(a, ev);
    double  rb = rank_score(b, ev);

    if (ra != rb)
      return ((ra > rb) ? 1 : -1);
    diff = 0.0;
    }
  if (diff != 0.0)
    return ((diff > 0.0) ? 1 : -1);
  return ((a->comp_number > b->comp_number) ? 1 :
          (a->comp_number < b->comp_number) ? -1 : 0);
  } /* compare_all_around */

/* 2.0: a team is listed by division, then highest all around first */
static int compare_div_all_around(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;

  if (a->div_info != b->div_info)
    {
    if (a->div_info->td_number != b->div_info->td_number)
      return ((a->div_info->td_number > b->div_info->td_number) ? 1 : -1);
    return ((a->div_info->td_subnumber > b->div_info->td_subnumber) ? 1 : -1);
    }
  return (compare_all_around(j, i));
  } /* compare_div_all_around */


static int about_idx(void)
  {
  return ((about_ev < 0) ? ez.eventcount : about_ev);
  } /* about_idx */

static char *about_label(void)
  {
  return ((about_ev < 0 || about_ev >= ez.eventcount) ? "AA" : ez.e_names[about_ev]);
  } /* about_label */

int about_cmd(char *line, int j)
  {
  int          item, sub;
  char         which;
  comp_ptr     c;
  div_ptr      dv;
  team_ptr     tv;
  static char  atoken[ILEN];

  if (!gettoken(line, atoken, &j, 0))
    {
    (void)printf("usage: ABout c|t|d <number>\n");
    if (ez.autohelp)
      (void)send_help("about");
    return (1);
    }
  (void)lowercase(atoken);
  if ((strlen(atoken) != 1) ||
      ((atoken[0] != 'c') && (atoken[0] != 't') && (atoken[0] != 'd')))
    {
    (void)eprintf("Expected c, t or d in '%s'.\n", atoken);
    if (ez.autohelp)
      (void)send_help("about");
    return (1);
    }
  which = atoken[0];
  if (!gettoken(line, atoken, &j, 0))
    {
    (void)eprintf("%s number required.\n",
                  (which == 'c') ? "Competitor" :
                  (which == 't') ? "Team" : "Division");
    if (ez.autohelp)
      (void)send_help("about");
    return (1);
    }
  (void)capture_sub(atoken, &item, &sub);
  ez.paged_count = 0;
  switch (which)
    {
  case 'c' :
    SETucomp(item);
    if (!IScomp(ez.ucomp))
      {
      (void)eprintf("Competitor %d is not found.\n", item);
      return (1);
      }
    c = ez.ucomp;   /* set_div_positions walks ez.ucomp to NULL      */
    (void)set_div_positions(c->div_info->td_number,
                            c->div_info->td_subnumber);
    (void)display_events(c);
    (void)tprintf("     last event entered: %d   [%sVISIBLE]\n",
                  c->last_event, (C_VISIBLE(c)) ? "" : "IN");
    break;
  case 't' :
    SETuteam(item, 0);
    if (!ISteam(ez.uteam))
      {
      (void)eprintf("Team %d is not found.\n", item);
      return (1);
      }
    tv = ez.uteam;
    (void)compute_team_score(tv, 0);
    (void)tprintf("Team [%d] '%s'%s%s%s  (count = %2d)  [%sVISIBLE]  {%7.3lf}\n",
                  tv->td_number, tv->td_name,
                  country_code(tv->td_name) ? " (" : "",
                  country_code(tv->td_name) ? country_code(tv->td_name) : "",
                  country_code(tv->td_name) ? ")" : "", tv->td_members,
                  (tv->td_mark) ? "" : "IN", tv->td_score);
    if (ISchar(tv->td_info) && strlen(tv->td_info))
      (void)tprintf("  %s\n", tv->td_info);
    { /* 2.0: members by division, then all around; places are within the division */
    comp_ptr  *order = (comp_ptr *) malloc((size_t) ((tv->td_members + 1) * sizeof(comp_ptr)));
    div_ptr    ld;
    int        n = 0, q;
    if (order)
      {
      for (ld = ez.first_div; ISdiv(ld); ld = ld->td_next)
        (void)set_div_positions(ld->td_number, ld->td_subnumber);
      for (c = tv->first_member; IScomp(c); c = c->next_team)
        order[n++] = c;
      qsort(order, n, sizeof(comp_ptr), compare_div_all_around);
      for (q = 0; q < n; q++)
        {
        c = order[q];
        if (q > 0 && c->div_info != order[q - 1]->div_info)
          (void)tprintf("\n");
        (void)tprintf("   %03d %s %s in [%d.%d] %s  %s %7.3lf  %s\n",
                      c->comp_number, c->name,
                      sp1(ez.full_name_len - strlen(c->name)),
                      c->div_info->td_number, c->div_info->td_subnumber,
                      c->div_info->td_name, about_label(),
                      CSCORE(c, about_idx()), CPOS(c, about_idx()));
        }
      free(order);
      }
    }
    break;
  case 'd' :
    SETudiv(item, sub);
    if (!ISdiv(ez.udiv))
      {
      (void)eprintf("Division [%d.%d] is not found.\n", item, sub);
      return (1);
      }
    dv = ez.udiv;
    (void)set_div_positions(item, sub);
    (void)tprintf("Division [%d.%d] '%s'  (count = %2d)  [%sVISIBLE]  [numbers %03d - %03d]\n",
                  dv->td_number, dv->td_subnumber, dv->td_name,
                  dv->td_members, (dv->td_mark) ? "" : "IN",
                  dv->td_range[TD_BASE] + 1,
                  dv->td_range[TD_BASE] + dv->td_range[TD_LIMIT]);
    { /* 2.0: the division is listed in place order (highest all around first) */
    comp_ptr  *order = (comp_ptr *) malloc((size_t) ((dv->td_members + 1) * sizeof(comp_ptr)));
    int        n = 0, q;
    if (order)
      {
      for (c = dv->first_member; IScomp(c); c = c->next_div)
        order[n++] = c;
      qsort(order, n, sizeof(comp_ptr), compare_all_around);
      for (q = 0; q < n; q++)
        {
        c = order[q];
        (void)tprintf("   %03d %s %s of %s %s %s %7.3lf  %s\n",
                      c->comp_number, c->name,
                      sp1(ez.full_name_len - strlen(c->name)),
                      c->team_info->td_name,
                      sp2(ez.team_len - strlen(c->team_info->td_name)),
                      about_label(), CSCORE(c, about_idx()), CPOS(c, about_idx()));
        }
      free(order);
      }
    }
    break;
    }
  return (1);
  } /* about_cmd */

/* 2.0: 't <number|name|country code>' shows the team and its members.   */
/* 2.4-r44: event is 1 to the all around (0 = all around), all shows every */
/* event then the all around, stat adds the statistics.                    */
int show_team_members(int teamno, int event, int all, int stat)
  {
  static char  tline[ILEN];
  int          e, e1, e2, r = 1;
  e1 = e2 = (event > 0) ? event : ez.eventcount + 1;
  if (all)
    {
    e1 = 1;
    e2 = ez.eventcount + 1;
    }
  (void)ez_sprintf(tline, "t %d", teamno);
  for (e = e1; e <= e2; e++)
    {
    about_ev = e - 1;
    r = about_cmd(tline, 0);
    about_ev = -1;
    if (stat)
      (void)stat_team(teamno, 0, e, 1);
    }
  return (r);
  } /* show_team_members */

/* 2.0: 'd <number|name>' shows the division and its members (see above) */
int show_division_members(int div, int sub, int event, int all, int stat)
  {
  static char  dline[ILEN];
  int          e, e1, e2, r = 1;
  e1 = e2 = (event > 0) ? event : ez.eventcount + 1;
  if (all)
    {
    e1 = 1;
    e2 = ez.eventcount + 1;
    }
  (void)ez_sprintf(dline, "d %d.%d", div, sub);
  for (e = e1; e <= e2; e++)
    {
    about_ev = e - 1;
    r = about_cmd(dline, 0);
    about_ev = -1;
    if (stat)
      (void)stat_division(div, sub, e, 1);
    }
  return (r);
  } /* show_division_members */
