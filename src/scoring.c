/*****************************************************************************
/*  scoring.c -- EZScoring engine: divisions, teams, competitors, scores, places and team scores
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
/*            A D D _ D I V
/*
/*  Define (or redefine) a division.  The competitor number base comes
/*  from ez.first_base (set by the optional fourth token of the
/*  'd' command in editcmd.c); after each new division first_base is
/*  advanced past the division's range so consecutive divisions receive
/*  non overlapping competitor numbers by default.
/*****************************************************************************/
int add_div(int divno, int subdivno, char *divname, int range)
  {
  div_ptr  nd;

  SETudiv(divno, subdivno);
  ez.comp_action = 0;
  if (ISdiv(ez.udiv))
    { /* redefine title (and range when given) */
    if (!strcmp(ez.udiv->td_name, divname) && (range <= 0 || range == ez.udiv->td_range[TD_LIMIT]))
      {
      ez.comp_action = 2;                  /* identical: nothing to change or report */
      return (1);
      }
    free(ez.udiv->td_name);
    ez.udiv->td_name = (char *) malloc(strlen(divname) + 1);
    if (!ez.udiv->td_name)
      {
      (void)eprintf("Unable to allocate space for division title.\n");
      return (0);
      }
    (void)ez_strcpy_fit(ez.udiv->td_name, divname);
    if (range > 0)
      ez.udiv->td_range[TD_LIMIT] = range;
    (void)printf("NOTE: redefined division [%d.%d] to '%s'\n",
                 divno, subdivno, divname);
    }
  else
    {
    nd = (div_ptr) calloc((size_t) 1, (size_t) sizeof(div_rec));
    if (!nd)
      {
      (void)eprintf("Unable to allocate space for division '%s'.\n", divname);
      return (0);
      }
    nd->td_name = (char *) malloc(strlen(divname) + 1);
    if (!nd->td_name)
      {
      free(nd);
      (void)eprintf("Unable to allocate space for division title.\n");
      return (0);
      }
    (void)ez_strcpy_fit(nd->td_name, divname);
    nd->td_info             = (char *) NULL;
    nd->td_number           = divno;
    nd->td_subnumber        = subdivno;
    nd->td_range[TD_LIMIT]  = (range > 0) ? range : 100;
    nd->td_range[TD_BASE]   = ez.first_base;
    nd->td_range[TD_HIGH]   = ez.first_base;
    nd->td_members          = 0;
    nd->td_mark             = 1;
    nd->first_member        = CNIL;
    nd->last_member         = CNIL;
    nd->td_next             = DNIL;
    if (ISNOTdiv(ez.first_div))
      ez.first_div = nd;
    else
      {
      ez.udiv = ez.first_div;
      while (ISdiv(ez.udiv->td_next))
        ez.udiv = ez.udiv->td_next;
      ez.udiv->td_next = nd;
      }
    ez.divcount++;
    ez.first_base = nd->td_range[TD_BASE] + nd->td_range[TD_LIMIT];
    (void)printf("NOTE: division [%d.%d] '%s' added. [numbers %03d - %03d]\n",
                 divno, subdivno, divname,
                 nd->td_range[TD_BASE] + 1,
                 nd->td_range[TD_BASE] + nd->td_range[TD_LIMIT]);
    }
  if ((int) strlen(divname) > ez.div_len)
    ez.div_len = strlen(divname);
  return (1);
  } /* add_div */

/*****************************************************************************
/*            A D D _ T E A M
/*****************************************************************************/
int add_team(int teamno, int subteamno, char *teamname, char *info)
  {
  team_ptr  nt;

  SETuteam(teamno, subteamno);
  ez.comp_action = 0;
  if (ISteam(ez.uteam))
    { /* redefine title and info */
    if (!strcmp(ez.uteam->td_name, teamname) &&
        (!ISchar(info) || !info[0] || (ez.uteam->td_info && !strcmp(ez.uteam->td_info, info))))
      {
      ez.comp_action = 2;                  /* identical: nothing to change or report */
      return (1);
      }
    free(ez.uteam->td_name);
    ez.uteam->td_name = (char *) malloc(strlen(teamname) + 1);
    if (!ez.uteam->td_name)
      {
      (void)eprintf("Unable to allocate space for team title.\n");
      return (0);
      }
    (void)ez_strcpy_fit(ez.uteam->td_name, teamname);
    if (ISchar(info) && strlen(info))
      {
      free(ez.uteam->td_info);
      ez.uteam->td_info = (char *) malloc(strlen(info) + 1);
      if (ez.uteam->td_info)
        (void)ez_strcpy_fit(ez.uteam->td_info, info);
      }
    if (ez.uteam->td_info && ez.uteam->td_info[0])
      (void)printf("NOTE: redefined team [%d] to '%s' coach '%s'\n", teamno, teamname, ez.uteam->td_info);
    else
      (void)printf("NOTE: redefined team [%d] to '%s'\n", teamno, teamname);
    }
  else
    {
    nt = (team_ptr) calloc((size_t) 1, (size_t) sizeof(team_rec));
    if (!nt)
      {
      (void)eprintf("Unable to allocate space for team '%s'.\n", teamname);
      return (0);
      }
    nt->td_name = (char *) malloc(strlen(teamname) + 1);
    if (!nt->td_name)
      {
      free(nt);
      (void)eprintf("Unable to allocate space for team title.\n");
      return (0);
      }
    (void)ez_strcpy_fit(nt->td_name, teamname);
    nt->td_info = (char *) NULL;
    if (ISchar(info) && strlen(info))
      {
      nt->td_info = (char *) malloc(strlen(info) + 1);
      if (nt->td_info)
        (void)ez_strcpy_fit(nt->td_info, info);
      }
    nt->td_number    = teamno;
    nt->td_subnumber = subteamno;
    nt->td_members   = 0;
    nt->td_mark      = 1;
    nt->td_score     = 0.0;
    nt->first_member = CNIL;
    nt->last_member  = CNIL;
    nt->td_next      = TNIL;
    if (ISNOTteam(ez.first_team))
      ez.first_team = nt;
    else
      {
      ez.uteam = ez.first_team;
      while (ISteam(ez.uteam->td_next))
        ez.uteam = ez.uteam->td_next;
      ez.uteam->td_next = nt;
      }
    ez.teamcount++;
    if (ISchar(info) && info[0])
      (void)printf("NOTE: team [%d] '%s' coach '%s' added.\n", teamno, teamname, info);
    else
      (void)printf("NOTE: team [%d] '%s' added.\n", teamno, teamname);
    }
  if ((int) strlen(teamname) > ez.team_len)
    ez.team_len = strlen(teamname);
  return (1);
  } /* add_team */

/*****************************************************************************
/*            C H E C K _ F O R _ D U P L I C A T E S
/*
/*  Warn when another competitor already carries this custom number.
/*****************************************************************************/
int check_for_duplicates(comp_ptr cmp)
  {
  int       count = 0;
  comp_ptr  c     = ez.first_comp;

  while (IScomp(c))
    {
    if ((c != cmp) && ISchar(c->customno) && ISchar(cmp->customno) &&
        cmp->customno[0] && strcmp(cmp->customno, "0") && (!strcmp(c->customno, cmp->customno)))
      {
      int  was = ez.pause_on_error;
      count++;
      ez.pause_on_error = 0;             /* a warning only; loading a file does not stop to ask */
      (void)ez_wprintf("custom number %s is also assigned to  %03d '%s'.\n",
                    cmp->customno, c->comp_number, c->name);
      ez.pause_on_error = was;
      }
    c = c->next_comp;
    }
  return (count);
  } /* check_for_duplicates */

/*****************************************************************************
/*            A C C E P T _ S C O R E S
/*
/*  Parse the score values that may trail a competitor entry.  Data
/*  files supply one score per event followed by the all around total,
/*  which is ignored here and recalculated.  Files saved before 2.4-r24
/*  carried compulsory/optional pairs; those are detected by their
/*  length and each pair is summed (optional scoring was retired from
/*  gymnastics and from EZScoring).
/*****************************************************************************/
int accept_scores(comp_ptr comp, char *etc)
  {
  int     j = 0;
  int     count = 0;
  int     k;
  double  vals[(MAXEVENTS + 1) * 2];
  static char stoken[ILEN];

  if (!ISchar(etc))
    return (0);
  while ((count < ((ez.eventcount + 1) * 2)) && gettoken(etc, stoken, &j, 0))
    {
    if ((!isdigit((unsigned char) stoken[0])) && (stoken[0] != '.') &&
        (stoken[0] != '-'))
      break;
    vals[count] = atof(stoken);
    if ((vals[count] < 0.0) || (vals[count] > ez.highscore))
      { /* 2.4-r58: a typed score is range checked; so is one on a c line or in a file */
      if (count >= ez.eventcount)
        break;                          /* 2.4-r60: the trailing all around total is ignored, not a score */
      (void)ez_wprintf("Score %s is outside 0 to the high score limit of %6.3f. (not entered)\n",
                       stoken, ez.highscore);
      break;
      }
    count++;
    }
  if (!count)
    return (0);
  if (count > (ez.eventcount + 1))
    { /* legacy pair format (files saved before 2.4-r24): sum each    */
      /* compulsory/optional pair into the single event score         */
    for (k = 0; k < ez.eventcount; k++)
      if (((k * 2) + 1) < count)
        DSCORE(comp, k) = vals[k * 2] + vals[(k * 2) + 1];
    }
  else
    { /* one score per event; a trailing all around value is ignored  */
    for (k = 0; (k < count) && (k < ez.eventcount); k++)
      DSCORE(comp, k) = vals[k];
    }
  /* track the last event that holds a score for the verify command */
  comp->last_event = 0;
  for (k = 0; k < ez.eventcount; k++)
    if (CSCORE(comp, k) != 0.0)
      comp->last_event = k + 1;
  return (count);
  } /* accept_scores */

/*****************************************************************************
/*            A D D _ C O M P
/*
/*  Add a competitor to a division and team.  When a competitor of the
/*  same name already exists this is a move: the existing record (and
/*  its scores) is relinked under the new division and team, which is
/*  how the 'move' keyword operates.  Returns the competitor number,
/*  or 0 on failure.
/*****************************************************************************/
int add_comp(int div, int subdiv, int team, int subteam,
             char *compname, char *custom, char *etc)
  {
  int       j;
  comp_ptr  nc;
  div_ptr   newdiv;
  team_ptr  newteam;
  static char stoken[ILEN];

  SETudiv(div, subdiv);
  if (ISNOTdiv(ez.udiv))
    {
    (void)eprintf("Division # %d.%d is NOT defined for competitor.\n",
                  div, subdiv);
    return (0);
    }
  newdiv = ez.udiv;
  SETuteam(team, subteam);
  if (ISNOTteam(ez.uteam))
    {
    (void)eprintf("Team # %d is NOT defined for competitor.\n", team);
    return (0);
    }
  newteam = ez.uteam;

  /* an existing competitor of the same name is moved, not duplicated */
  ez.comp_action = 0;
  nc = ez.first_comp;
  while (IScomp(nc) && strcmp(nc->name, compname))
    nc = nc->next_comp;
  if (IScomp(nc))
    {
    if ((nc->div_info == newdiv) && (nc->team_info == newteam))
      {
      ez.comp_action = 2;                  /* already there: nothing to do */
      return (nc->comp_number);
      }
    ez.comp_action = 1;
    (void)delete_div_member(nc);
    (void)delete_team_member(nc);
    nc->div_info  = newdiv;
    nc->team_info = newteam;
    ez.udiv = newdiv;
    if (!insert_div_member(nc))
      return (0);
    (void)insert_team_member(nc);
    ez.needs_to_update = 1;
    return (nc->comp_number);
    }

  nc = (comp_ptr) calloc((size_t) 1, (size_t) sizeof(comp_rec));
  if (!IScomp(nc))
    {
    (void)eprintf("Unable to allocate space for competitor '%s'.\n", compname);
    return (0);
    }
  nc->name   = (char *) malloc(strlen(compname) + 1);
  nc->customno = (char *) malloc(MAX_CUSTOM_LEN + 1);
  nc->scores = (double *) calloc((size_t) ((ez.eventcount + 1) * 2),
                                 (size_t) sizeof(double));
  nc->epos   = (pos *) calloc((size_t) (ez.eventcount + 1), (size_t) sizeof(pos));
  if ((!ISchar(nc->name)) || (!ISchar(nc->customno)) ||
      (!nc->scores) || (!nc->epos))
    {
    free(nc->name);
    free(nc->customno);
    free(nc->scores);
    free(nc->epos);
    free(nc);
    (void)eprintf("Unable to allocate space for competitor '%s'.\n", compname);
    return (0);
    }
  (void)ez_strcpy_fit(nc->name, compname);
  (void)strncpy(nc->customno, custom, MAX_CUSTOM_LEN);   /* 2.0: at most 6 characters; reports pad it */
  nc->customno[MAX_CUSTOM_LEN] = '\0';
  nc->div_info    = newdiv;
  nc->team_info   = newteam;
  nc->mark        = 1;
  nc->last_event  = 0;
  nc->comp_number = 0;

  /* a leading integer token (no decimal point) in etc is the requested */
  /* competitor number; everything after it is score data               */
  j = 0;
  if (ISchar(etc) && gettoken(etc, stoken, &j, 1))
    {
    if (isdigit((unsigned char) stoken[0]) &&
        (!ISchar(strchr(stoken, (int) '.'))))
      {
      nc->comp_number = atoi(stoken);
      (void)gettoken(etc, stoken, &j, 0);   /* consume it */
      }
    }

  ez.udiv = newdiv;
  if (!insert_div_member(nc))
    {
    free(nc->name);
    free(nc->customno);
    free(nc->scores);
    free(nc->epos);
    free(nc);
    return (0);
    }
  /* an accepted explicit number must advance the division high water  */
  /* mark or later automatic numbering would reissue it                */
  if (nc->comp_number > newdiv->td_range[TD_HIGH])
    newdiv->td_range[TD_HIGH] = nc->comp_number;
  (void)insert_team_member(nc);
  (void)insert_comp_member(nc);
  (void)check_for_duplicates(nc);
  if (ISchar(etc))
    (void)accept_scores(nc, etc + j);
  (void)recalc_aa(nc);
  ez.needs_to_update = 1;
  return (nc->comp_number);
  } /* add_comp */

/*****************************************************************************
/*            R E C A L C _ A A
/*
/*  Recompute the all around entry (the score pair at index eventcount)
/*  as the elite factor weighted sums of the event scores.
/*****************************************************************************/
int recalc_aa(comp_ptr comp)
  {
  int     k;
  double  dtotal = 0.0;

  for (k = 0; k < ez.eventcount; k++)
    dtotal += CSCORE(comp, k);
  DSCORE(comp, ez.eventcount) = dtotal;
  OSCORE(comp, ez.eventcount) = 0.0;
  return (1);
  } /* recalc_aa */

/*****************************************************************************
/*            S E T _ S C O R E
/*
/*  Process a hand entered score line: '<comp#> <score> [score ...]'.
/*  The competitor was already located by the caller.  A score is either
/*  one number or a bracketed group of judges' scores, '[ 8.5 8.7 ]',
/*  which is entered as their average (rounded to three decimals).  Each
/*  entry is applied to the competitor's next event (last_event + 1).
/*  After update_limit changes the data is written to the default file.
/*  (2.4-r29: bracket groups.)
/*****************************************************************************/
static int next_score_item(char **pp, double *val, int *judges)
  { /* 1 = item parsed, 0 = end of line, -1 = error (message printed) */
  char   *p = *pp;
  char   *e;
  double  v, sum = 0.0;
  int     n = 0;

  while (*p && isspace((unsigned char) *p))
    p++;
  if (!*p)
    {
    *pp = p;
    return (0);
    }
  if (*p == '[')
    {
    p++;
    for (;;)
      {
      while (*p && isspace((unsigned char) *p))
        p++;
      if (*p == ']')
        {
        p++;
        break;
        }
      if ((!isdigit((unsigned char) *p)) && (*p != '.'))
        {
        (void)eprintf("Judges' scores need a closing ']' and numbers only.\n");
        *pp = p + strlen(p);
        return (-1);
        }
      v = strtod(p, &e);
      if ((v < 0.0) || (v > ez.highscore))
        {
        (void)ez_wprintf("Score exceeds the high score limit of %6.3f. (not entered)\n",
                      ez.highscore);
        *pp = p + strlen(p);
        return (-1);
        }
      sum += v;
      n++;
      p = e;
      }
    if (!n)
      {
      (void)eprintf("Empty judges' scores '[ ]'.\n");
      *pp = p;
      return (-1);
      }
    *val = floor((sum / n) * 1000.0 + 0.5) / 1000.0;
    *judges = n;
    *pp = p;
    return (1);
    }
  if ((!isdigit((unsigned char) *p)) && (*p != '.'))
    {
    (void)eprintf("Invalid score '%.12s'.\n", p);
    *pp = p + strlen(p);
    return (-1);
    }
  v = strtod(p, &e);
  if ((v < 0.0) || (v > ez.highscore))
    {
    (void)ez_wprintf("Score exceeds the high score limit of %6.3f. (not entered)\n",
                  ez.highscore);
    *pp = e;
    return (-1);
    }
  *val = v;
  *judges = 1;
  *pp = e;
  return (1);
  } /* next_score_item */

int set_score(comp_ptr comp, char *line)
  {
  int     entered = 0;
  int     ev, r, judges;
  double  cval;
  char   *p = line;

  for (;;)
    {
    if (comp->last_event >= ez.eventcount)
      {
      while (*p && isspace((unsigned char) *p))
        p++;
      if (*p)
        (void)eprintf("All %d events are scored for  %03d '%s'. ('verify -init' resets)\n",
                      ez.eventcount, comp->comp_number, comp->name);
      break;
      }
    r = next_score_item(&p, &cval, &judges);
    if (r <= 0)
      break;
    ev = comp->last_event;            /* zero based index of next event */
    DSCORE(comp, ev) = cval;
    comp->last_event++;
    entered++;
    ez.needs_to_update = 1;
    ez.update_count++;
    (void)printf(" %03d %s  %s = %6.3f%s%s\n",
                 comp->comp_number, comp->name, ez.e_names[ev],
                 CSCORE(comp, ev),
                 (judges > 1) ? "  (judges' average)" : "",
                 (comp->last_event >= ez.eventcount) ? "  [all events scored]" : "");
    }
  (void)recalc_aa(comp);
  if ((ez.update_limit > 0) && (ez.update_count >= ez.update_limit))
    {
    if (update_output(ez.update_file))
      ez.update_count = 0;
    }
  return (entered);
  } /* set_score */

/*****************************************************************************
/*            C O M P A R E   F U N C T I O N S   ( q s o r t )
/*
/*  compare_scores orders comp_ptr entries by the combined score of the
/*  current event (ez.uevent, 1 based; ez.eventcount+1 = all around)
/*  highest first; ties fall back to competitor number.  compare_numbers
/*  orders by competitor number, lowest first.
/*****************************************************************************/
/*  LOWscore on: the lowest score wins.  A zero score means the competitor  */
/*  did not compete in that event; for ranking it counts as the high score, */
/*  so it sorts last and never wins a place.  The recorded score is never   */
/*  changed.  The all around ranks by the sum of the events, each zero      */
/*  counted as the high score.                                              */
int competed(comp_ptr c, int e)
  {
  return (CSCORE(c, e) != 0.0);
  } /* competed */

double rank_score(comp_ptr c, int e)
  {
  int     k;
  double  t;

  if (!ez.lowscore)
    return (CSCORE(c, e));
  if (e < ez.eventcount)
    return ((CSCORE(c, e) != 0.0) ? CSCORE(c, e) : ez.highscore);
  if (CSCORE(c, e) == 0.0)
    return (ez.highscore * ez.eventcount);        /* no event scored */
  for (t = 0.0, k = 0; k < ez.eventcount; k++)
    t += (CSCORE(c, k) != 0.0) ? CSCORE(c, k) : ez.highscore;
  return (t);
  } /* rank_score */

int compare_scores(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;
  int       e = ez.uevent - 1;
  double    diff;

  if (ez.lowscore)
    {
    double  ra = rank_score(a, e);
    double  rb = rank_score(b, e);

    if (ra != rb)
      return ((ra > rb) ? 1 : -1);
    if (competed(a, e) != competed(b, e))
      return (competed(a, e) ? -1 : 1);       /* a real score beats a zero of equal rank */
    }
  else
    {
    diff = CSCORE(b, e) - CSCORE(a, e);
    if (diff != 0.0)
      return (COMPARE(diff));
    }
  return ((a->comp_number > b->comp_number) ? 1 :
          (a->comp_number < b->comp_number) ? -1 : 0);
  } /* compare_scores */

int compare_numbers(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;

  return ((a->comp_number > b->comp_number) ? 1 :
          (a->comp_number < b->comp_number) ? -1 : 0);
  } /* compare_numbers */

/*****************************************************************************
/*            S E T _ P O S I T I O N
/*
/*  Record the place string ("1st", "2ndT", ...) for every entry of the
/*  presorted sort_ptr array for the given event (1 based).  Ties share
/*  a place and carry a 'T' suffix.  With 'break on' the place after a
/*  tie skips by the size of the tie (1,2,2,4); with 'break off' places
/*  are dense (1,2,2,3).  Zero scores receive a blank place.
/*****************************************************************************/
int set_position(int div, int subdiv, int event)
  {
  int     k, l, n;
  int     e = event - 1;
  int     tie;
  double  temp, last, next;
  char   *sfx;

  l = 0;
  n = 1;
  last = -1.0;
  for (k = 0; k < ez.sort_ptr_len; k++)
    {
    temp = SRANK(k, e);
    next = ((k + 1) < ez.sort_ptr_len) ? SRANK(k + 1, e) : -1.0;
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
    tie = ((temp == last) || (temp == next));
    if (ez.lowscore)                /* a zero is not a tie: it did not compete */
      tie = (competed(ez.sort_ptr[k], e) &&
             ((temp == last) || (((k + 1) < ez.sort_ptr_len) && competed(ez.sort_ptr[k + 1], e) && (temp == next))));
    if (!competed(ez.sort_ptr[k], e))
      SETNILSTR(SPOS(k, e));
    else
      {
      sfx = ((l % 10 == 1) && (l % 100 != 11)) ? "st" :
            ((l % 10 == 2) && (l % 100 != 12)) ? "nd" :
            ((l % 10 == 3) && (l % 100 != 13)) ? "rd" : "th";
      (void)ez_sprintf(SPOS(k, e), "%d%s%s", l, sfx, (tie) ? "T" : "");
      }
    last = temp;
    }
  return (1);
  } /* set_position */

/*****************************************************************************
/*            S E T _ D I V _ P O S I T I O N S
/*
/*  Sort a division by every event in turn (the all around last) and
/*  record the place strings.  On return sort_ptr is ordered by the all
/*  around standings, which print_final depends upon.
/*****************************************************************************/
int set_div_positions(int div, int subdiv)
  {
  int  ev;

  for (ev = 1; ev <= (ez.eventcount + 1); ev++)
    {
    if (presort_div_scores(div, subdiv, ev))
      (void)set_position(div, subdiv, ev);
    }
  return (ez.sort_ptr_len);
  } /* set_div_positions */

/*****************************************************************************
/*            C O M P U T E _ T E A M _ S C O R E
/*
/*  Calculate a team's score by the current method:
/*    all around : the top team_scores_count all around scores added.
/*    event      : the top team_scores_count scores on each event added.
/*    modified   : the top team_scores_count scores on each event among
/*                 the team's top team_scores_count+1 all around scorers.
/*  Only visible competitors contribute.
/*****************************************************************************/

static int ts_dbl_desc(const void *a, const void *b)
  {
  double diff = (*(const double *) b) - (*(const double *) a);
  return (COMPARE(diff));
  }

/* LOWscore: the lowest scores count, so they sort first */
static int ts_dbl_asc(const void *a, const void *b)
  {
  double diff = (*(const double *) a) - (*(const double *) b);
  return (COMPARE(diff));
  }

int compute_team_score(team_ptr team, int display)
  {
  int        j, k, e, used;
  int        members = 0;
  int        n = (ez.team_scores_count > 0) ? ez.team_scores_count : 3;
  double     total = 0.0;
  double     etotal;
  double    *aa;
  double    *evs;
  comp_ptr  *mlist;
  comp_ptr   c;

  team->td_score = 0.0;
  c = team->first_member;
  while (IScomp(c))
    {
    if (C_VISIBLE(c))
      members++;
    c = c->next_team;
    }
  if (!members)
    return (0);
  mlist = (comp_ptr *) malloc((size_t) (members * sizeof(comp_ptr)));
  aa    = (double *) malloc((size_t) (members * sizeof(double)));
  evs   = (double *) malloc((size_t) (members * sizeof(double)));
  if ((!mlist) || (!aa) || (!evs))
    {
    free(mlist);
    free(aa);
    free(evs);
    (void)eprintf("Unable to allocate space for team score calculation.\n");
    return (0);
    }
  for (j = 0, c = team->first_member; IScomp(c); c = c->next_team)
    if (C_VISIBLE(c))
      mlist[j++] = c;

  if (ez.method == MMETHOD)
    { /* keep only the top n+1 all around scorers */
    int  keep = ((n + 1) < members) ? (n + 1) : members;
    /* simple selection by all around score */
    for (j = 0; j < keep; j++)
      {
      int  best = j;
      for (k = j + 1; k < members; k++)
        if (ez.lowscore ? (rank_score(mlist[k], ez.eventcount) < rank_score(mlist[best], ez.eventcount))
                     : (CSCORE(mlist[k], ez.eventcount) > CSCORE(mlist[best], ez.eventcount)))
          best = k;
      c = mlist[j];
      mlist[j] = mlist[best];
      mlist[best] = c;
      }
    members = keep;
    }

  if (ez.method == AMETHOD)
    {
    for (j = 0; j < members; j++)
      aa[j] = rank_score(mlist[j], ez.eventcount);
    qsort(aa, members, sizeof(double), ez.lowscore ? ts_dbl_asc : ts_dbl_desc);
    used = (n < members) ? n : members;
    for (j = 0; j < used; j++)
      total += aa[j];
    if (ez.lowscore)                     /* a missing team member counts as the high score */
      total += (n - used) * ez.highscore * ez.eventcount;
    if (display)
      (void)tprintf("Team [%d] %s: top %d all around scores total %7.3f\n",
                    team->td_number, team->td_name, used, total);
    }
  else
    { /* EMETHOD and MMETHOD add the top n scores per event */
    for (e = 0; e < ez.eventcount; e++)
      {
      for (j = 0; j < members; j++)
        evs[j] = rank_score(mlist[j], e);
      qsort(evs, members, sizeof(double), ez.lowscore ? ts_dbl_asc : ts_dbl_desc);
      used = (n < members) ? n : members;
      etotal = 0.0;
      for (j = 0; j < used; j++)
        etotal += evs[j];
      if (ez.lowscore)                   /* a missing team member counts as the high score */
        etotal += (n - used) * ez.highscore;
      total += etotal;
      if (display)
        (void)tprintf("Team [%d] %s: %-16s top %d total %7.3f\n",
                      team->td_number, team->td_name, ez.e_names[e], used, etotal);
      }
    if (display)
      (void)tprintf("Team [%d] %s: team score %7.3f\n",
                    team->td_number, team->td_name, total);
    }
  team->td_score = total;
  free(mlist);
  free(aa);
  free(evs);
  return (1);
  } /* compute_team_score */

int compute_team_scores(int display)
  {
  team_ptr  t = ez.first_team;

  while (ISteam(t))
    {
    (void)compute_team_score(t, display);
    t = t->td_next;
    }
  return (1);
  } /* compute_team_scores */

/*****************************************************************************
/*            S C A N _ F O R _ N O N _ Z E R O S
/*
/*  Data entry audit: list every visible competitor whose count of
/*  non zero event scores differs from the expected count.
/*****************************************************************************/
int scan_for_non_zeros(int non_zeros)
  {
  int       k;
  int       count;
  int       reported = 0;
  comp_ptr  c = ez.first_comp;

  while (IScomp(c))
    {
    if (C_VISIBLE(c))
      {
      count = 0;
      for (k = 0; k < ez.eventcount; k++)
        if (CSCORE(c, k) != 0.0)
          count++;
      if (count != non_zeros)
        {
        reported++;
        if (!tprintf("  %03d %s %s has %d non-zero score%s (expected %d).\n",
                     c->comp_number,
                     c->name,
                     sp1(ez.full_name_len - strlen(c->name) + 1),
                     count,
                     (count == 1) ? "" : "s",
                     non_zeros))
          return (reported);
        }
      }
    c = c->next_comp;
    }
  if (!reported)
    (void)printf("All visible competitors have %d non-zero scores.\n",
                 non_zeros);
  return (reported);
  } /* scan_for_non_zeros */
