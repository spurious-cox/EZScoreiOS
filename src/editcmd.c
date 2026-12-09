/*****************************************************************************
/*
/*                             E D I T C M D
/*
/*       COPYRIGHT (c) 1993 Tim McCoy,  All rights reserved.
/*
/*   EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.x
/*    Program concept, original and continued AMIGA/PC Code by
/*     Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
/*
/*****************************************************************************/

/*****************************************************************************/
/*
/*  Parse all commands that start with 'e'
/*
/*****************************************************************************/

#include <stdlib.h>
#include <stdio.h> 
#include <string.h>         

/*****************************************************************************
/*
/*            E X T E R N A L   F U N C T I O N S 
/*
/*****************************************************************************/
#include "ezscoring.h"
#include "editcmd.h"
#include "cformat.h"
#include <ctype.h>
#include "countries.h"
#include "sendhelp.h"
#include "keyword.h"
#include "ezstat.h"
#include "srtprnt.h"

/*****************************************************************************
/*
/*                     G L O B A L    D E C L A R A T I O N S
/*
/*****************************************************************************/


/*****************************************************************************
/*            E D I T C M D
/*****************************************************************************/
/* 2.0: the d and t listings; also shown before the first competitor is added */

static int list_echo = 0;   /* 1 = d and t commands also write to the print file */

void list_divisions(void)
  {
  div_ptr dv;
  if (!ISdiv(ez.first_div))
    {
    (void)printf("Divisions are undefined ( REAd <ez2 file> or < <ez2 file>)\n");
    return;
    }
  for (dv = ez.first_div; ISdiv(dv); dv = dv->td_next)
    {
    if (list_echo)
      (void)tprintf("Division [%d.%d] = '%s'\n", dv->td_number, dv->td_subnumber, dv->td_name);
    else
      (void)printf("Division [%d.%d] = '%s'\n", dv->td_number, dv->td_subnumber, dv->td_name);
    }
  } /* list_divisions */

void list_teams(void)
  {
  team_ptr tm;
  if (!ISteam(ez.first_team))
    {
    (void)printf("Teams are undefined ( REAd <ez2 file> or < <ez2 file>)\n");
    return;
    }
  for (tm = ez.first_team; ISteam(tm); tm = tm->td_next)
    {
    char  tl[TLEN + ILEN];
    (void)ez_sprintf(tl, "Team [%d] = '%s'%s%s%s%s%s%s\n", tm->td_number, tm->td_name,
                 country_code(tm->td_name) ? " (" : "",
                 country_code(tm->td_name) ? country_code(tm->td_name) : "",
                 country_code(tm->td_name) ? ")" : "",
                 (tm->td_info && tm->td_info[0]) ? "  coach: '" : "",
                 (tm->td_info && tm->td_info[0]) ? tm->td_info : "",
                 (tm->td_info && tm->td_info[0]) ? "'" : "");
    if (list_echo)
      (void)tprintf("%s", tl);
    else
      (void)printf("%s", tl);
    }
  } /* list_teams */

int editcmd(char *input)
  {
  static int          j, k, l, m, subk, subl, trange ;
  static int          successful = 1;
  static int          t_int, t_intsub;
  static int          continu;
  static char         sarray[TLEN];
  static char         custom_num[ILEN];
  static char         comp_name[ILEN];
  static char         *b;
  static char         token[ILEN];
  static comp_ptr     ucomp; /* utility comp pointer */
  static char         buffer[TLEN];

  /* return: 0 = error, user requested to stop input                  */
  /*         1 = no errors, or user requested to continue with errors */

#ifdef DEBUG
  if (ez.debug == 2)
    (void)printf("process_input: %s\n", input);
#endif
  sarray[0] = '\0';
  for (b = input; ((*b == ' ') && *b);b++) 
    {
    } /* skip blanks */

  if (cformat_command(b))               /* 2.0: fields c ...  */
    return(1);
  if (process_keyword(b))
    return(1);
               
  continu = 1;
  switch ( *b )
    { /* begin switch, initialize these */
  case '?' : /* help */
    (void)send_help("-single");
    break;
  case '#' : /* comment */
    (void)printf("%s\n",b);
    break;
  case 'x' : /* scratch */
    b++;
    j = 0;
    if (gettoken(b, token, &j, 0))
      {                     
      j = atoi(token);
      ucomp = ez.first_comp;   /* SETucomp, into this function's own ucomp */
      while (IScomp(ucomp) && ucomp->comp_number != j) ucomp = ucomp->next_comp;
      if (IScomp(ucomp))
        {
        (void)delete_div_member(ucomp);
        (void)delete_team_member(ucomp);
        (void)printf("Competitor  %03d '%s' is scratched.\n", j, ucomp->name) ;
        (void)delete_comp_member(ucomp);
        ez.needs_to_update = 1;
        }  
      else 
        (void)eprintf("Competitor  %03d is not found.\n", j) ;
      }
    else
      continu = eprintf("Scratch NOT done!\n");
    break;
  case 'c' : /* competitor */
    b++;
    t_int = t_intsub = 0;
    buffer[0] = '\0';
    successful = 1;
    for (; ((*b == ' ') && *b); b++) 
      {
      } /* skip blanks */
    if (*b && cformat_active())          /* 2.0: per-meet competitor format */
      {
      static char cf_out[TLEN];
      if (cformat_translate(b, cf_out))
        b = cf_out;
      else
        {
        continu = 0;
        break;
        }
      }
    if (*b) 
      {
      j = k = l = 0;
      (void)ez_strcpy(sarray, b);
      if (!gettoken(sarray, custom_num, &j, 0)) /* custom number */
        {
        continu = eprintf("Failed to provide custom number.\n");
        successful = 0;
        }
      if (successful && gettoken(sarray, token, &j, 0)) /* division */
        {
        (void)capture_sub(token, &k, &subk);
        SETudiv(k, subk);
        if (!ISdiv(ez.udiv))
          {
          continu = eprintf("Division # %d.%d is NOT defined for competitor.\n", k, subk);
          successful = 0;
          }
        }
      if (successful && gettoken(sarray, token, &j, 0)) /* team */
        {
        (void)capture_sub(token, &l, &subl);
        SETuteam(l, subl);
        if (!ISteam(ez.uteam))
          {
          continu = eprintf("Team # %d is NOT defined for competitor.\n", l);
          successful = 0;
          l = 0;
          }
        }
      if (successful)
        if (!gettoken(sarray, comp_name, &j, 0)) /* full name */
          {
          continu = eprintf("Failed to provide competitor name.\n");
          successful = 0 ;
          }
          
      if (successful)
        {
        for (m = strlen(comp_name) - 1; comp_name[m] == ' '; m--)
          comp_name[m] = '\0';
        m = strlen(comp_name);
        if (m > ez.full_name_len)
          ez.full_name_len = m;
        /* 2.4-r9: a single word name has no space; strrchr returns    */
        /* NULL and the original +1 dereference crashed the program    */
        b = strrchr(comp_name, (int) ' ');
        m = strlen((b) ? b + 1 : comp_name);
        if (m > ez.last_name_len)
          ez.last_name_len = m;
        m = add_comp(k, subk, l, subl, comp_name, custom_num, sarray+j); /* pass remainder too */
        if (m > 0) 
          {
          if (ez.comp_action != 2)         /* a name already in this division and team is ignored */
            {
            ez.comps_noted++;
            ez.needs_to_update = 1;
            { /* a competitor read with scores shows them in the NOTE */
            char  sc[MAXEVENTS * 10 + 4];
            int   e, any = 0;

            sc[0] = '\0';
            ucomp = ez.first_comp;   /* SETucomp, into this function's own ucomp */
            while (IScomp(ucomp) && ucomp->comp_number != m) ucomp = ucomp->next_comp;
            if (IScomp(ucomp))
              {
              for (e = 0; e < ez.eventcount; e++)
                if (CSCORE(ucomp, e) != 0.0)
                  any = 1;
              if (any)
                for (e = 0; e < ez.eventcount; e++)
                  (void)ez_sprintf_n(sc + strlen(sc), sizeof sc - strlen(sc), "%s%.3f", (e) ? " " : "", CSCORE(ucomp, e));
              }
            (void)printf("NOTE: %s  [c %03d] [d %d.%d] [t %d] '%s'%s%s%s\n",
                         (ez.comp_action == 1) ? "Moved" : "Added", m, k, subk, l, comp_name,
                         (any) ? "  scores: " : "", sc, "");
            }
            }
          }
        else
          {
          (void)printf("NOTE: competitor '%s' NOT added.\n", comp_name);
          continu = m;
          }
        }
      else
        {
        (void)printf("Failed to provide minimum competitor info.\n");
        (void)printf("c <custom#> <div#> <team#> <\"comp name\"> [comp#] [score pairs]\n");
        }
      }
    else  
      continu = eprintf("Failed to provide competitor info.\n");
    break;

  case 'e' : /* events */
    b++;
    t_int = t_intsub = 0;
    buffer[0]     = '\0';
    for (; ((*b == ' ') && *b); b++) 
      {
      } /* skip blanks */
    if (*b) 
      {
      j = 0;
      (void)ez_strcpy(sarray, b);
      if ((gettoken(sarray, token, &j, 0)) && ((t_int = atoi(token)) != 0))
        (void)gettoken(sarray, buffer, &j, 0);
      }
    else
      {
      for (j = 0; j < ez.eventcount; j++)
        {
        if (!tprintf("Event [#%d] = '%s'\n", j+1, ez.e_names[j]))
          break;
        }
      break;
      }

    if ((t_int > ez.eventcount) && IScomp(ez.first_comp))
      {
      continu = eprintf("Can not add more events after competitor entry.\n");
      break;
      }

    if ((t_int > 0) && (t_int <= ez.eventcount + 1) && (t_int <= MAXEVENTS))
      {
      m = strlen(buffer);
      if (m)
        {
        if (m > MAX_EVENT_LEN)
          continu = eprintf("Event title > %d characters.\n", MAX_EVENT_LEN);
        else
          {
          if (t_int <= ez.eventcount && !strcmp(ez.e_names[t_int - 1], buffer))
            break;                      /* unchanged: nothing to report */
          ez.needs_to_update = 1;
          if (t_int > ez.eventcount)
            {
            ez.eventcount = t_int;
            (void)printf("NOTE: defined event %d to %s\n", t_int, buffer);
            (void) ez_strcpy(ez.e_names[t_int], "AA");
            ez.e_names_len[t_int] = strlen(ez.e_names[t_int]);
            }
          else
            (void)printf("NOTE: redefined event %d to %s\n", t_int, buffer);
          (void) ez_strcpy(ez.e_names[t_int - 1], buffer);
          ez.e_names_len[t_int - 1] = strlen(buffer);
          }
        }
      else
        continu = eprintf("Failed to provide event title.\n");
      }
    else
      continu = eprintf("Illegal value (%d) for event (range = [1-%d])\n",t_int, ez.eventcount + 1);
    break;

  case 'D' : /* divisions */
  case 'd' : /* divisions */
    b++;
    t_int = t_intsub = 0;
    buffer[0]     = '\0';
    for (; ((*b == ' ') && *b); b++) 
      {
      } /* skip blanks */
    if (*b) 
      {
      j = 0;
      trange = 0;
      (void)ez_strcpy(sarray, b);
      if (gettoken(sarray, token, &j, 0))
        { 
        /* 2.0: a division number alone, or part of a title, shows members */
        /* 2.4-r44: a number with no quoted title reports: [event#] [-all] [-statistics] */
        {
        int  numeric = (strspn(token, "0123456789.") == strlen(token));
        if (numeric && !strpbrk(b, "\"'"))
          {
          int  ev = 0, all = 0, st = 0, bad = 0;
          while (gettoken(sarray, buffer, &j, 0))
            {
            if (!strncmp(buffer, "-all", MAX(strlen(buffer), 4)))
              all++;
            else if (!strncmp(buffer, "-statistics", MAX(strlen(buffer), 4)))
              st++;
            else if (strspn(buffer, "0123456789") == strlen(buffer))
              ev = atoi(buffer);
            else
              bad = 1;
            }
          (void)capture_sub(token, &t_int, &t_intsub);
          if (bad)
            continu = eprintf("A division title must be in quotes; after the number give an event number, -all or -statistics.\n");
          else if (ev < 0 || ev > ez.eventcount + 1)
            continu = eprintf("Illegal value (%d) for event (range = [1-%d])\n", ev, ez.eventcount + 1);
          else
            (void)show_division_members(t_int, t_intsub, ev, all, st);
          break;
          }
        if (!numeric)
          {
          div_ptr  found[64];
          int      nf, q;
          nf = div_find(b, found, 64);
          if (!nf)
            continu = eprintf("No division matches '%s'.\n", b);
          for (q = 0; q < nf; q++)
            (void)show_division_members(found[q]->td_number, found[q]->td_subnumber, 0, 0, 0);
          break;
          }
        }
        (void)capture_sub(token, &t_int, &t_intsub);
        if (t_int && (t_int > 0))
          {
          (void)gettoken(sarray, buffer, &j, 0);
          if (gettoken(sarray, token, &j, 0))
            trange = atoi(token);
          if (gettoken(sarray, ez.utoken, &j, 0))
            ez.first_base = atoi(ez.utoken);
          }
        }
      }
    else
      {
      if (ISdiv(ez.first_div))
        (void)display_divs("");           /* 2.4-r44: the same list as DIVision */
      else
        list_divisions();
      break;
      }
    if (t_int > 0)
      {
      m = strlen(buffer);
      if (m) 
        {
        if (m > MAX_DIV_LEN)
          continu = eprintf("Division title > %d characters.\n", MAX_DIV_LEN);
        else
          {
          if (!add_div(t_int, t_intsub, buffer, trange))
            continu = 0;
          else if (ez.comp_action != 2)
            ez.needs_to_update = 1;
          }
        }
      else
        continu = eprintf("Failed to provide division title.\n");
      }
    else
      continu = eprintf("Illegal division info in '%s' (must be greater than zero)\n", sarray);
    break;

  case 'T' : /* teams */
  case 't' : /* teams */
    b++;
    t_int = t_intsub = 0;
    buffer[0]     = '\0';
    for (; ((*b == ' ') && *b); b++) 
      {
      } /* skip blanks */
    if (*b) 
      {
      j = 0;
      (void)ez_strcpy(sarray, b);
      if (gettoken(sarray, token, &j, 0))
        { 
        /* 2.0: a team number, name or country code alone shows its members */
        /* 2.4-r44: with no quoted title it reports: [event#] [-all] [-statistics] */
        if (!strpbrk(b, "\"'"))
          {
          int tn = team_find(token);
          int ev = 0, all = 0, st = 0, bad = 0;
          while (gettoken(sarray, buffer, &j, 0))
            {
            if (!strncmp(buffer, "-all", MAX(strlen(buffer), 4)))
              all++;
            else if (!strncmp(buffer, "-statistics", MAX(strlen(buffer), 4)))
              st++;
            else if (strspn(buffer, "0123456789") == strlen(buffer))
              ev = atoi(buffer);
            else
              bad = 1;
            }
          if (tn <= 0)
            continu = eprintf("No team matches '%s'.\n", token);
          else if (bad)
            continu = eprintf("A team title must be in quotes; after the team give an event number, -all or -statistics.\n");
          else if (ev < 0 || ev > ez.eventcount + 1)
            continu = eprintf("Illegal value (%d) for event (range = [1-%d])\n", ev, ez.eventcount + 1);
          else
            (void)show_team_members(tn, ev, all, st);
          break;
          }
        (void)capture_sub(token, &t_int, &t_intsub);
        t_intsub = 0; /* sub teams ignored */
        if (t_int)
          {
          (void)gettoken(sarray, buffer, &j, 0);
          (void)gettoken(sarray, ez.utoken, &j, 0);
          }
        }
      }
    else
      {
      if (ISteam(ez.first_team))
        (void)display_teams("");          /* 2.4-r44: the same list as TEAM */
      else
        list_teams();
      break;
      }
    if (t_int > 0)
      {
      m = strlen(buffer);
      if (m)
        {
        if (m > MAX_TEAM_LEN)
          continu = eprintf("Team title > %d characters.\n", MAX_TEAM_LEN);
        else
          {
          if (m > ez.team_len)
            ez.team_len = m;
          if (!add_team(t_int, t_intsub, buffer, ez.utoken))
            continu = 0;
          else if (ez.comp_action != 2)
            ez.needs_to_update = 1;
          }
        }
      else
        continu = eprintf("Failed to provide team title.\n");
      }
    else
      continu = eprintf("Illegal team info in '%d' (must be greater than zero)\n", t_int);
    break;

    default  : 
    continu = eprintf("Invalid edit request! '%s'\n",input);
    break;
    } /* end switch */

  return(continu);
  } /* editcmd */

