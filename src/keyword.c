/* New keywords must also be placed in the sendhelp.c file 
/*****************************************************************************
/*
/*                             K E Y W O R D 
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
/*  Process all keywords including single letter commands
/*
/*****************************************************************************/

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h> 
#include <string.h>         

#include "ezscoring.h"
#include "editcmd.h"
#include "keyword.h"
#include "sendhelp.h"
#include "ezstat.h"
#include "avery.h"
#include "srtprnt.h"

/*****************************************************************************
/*
/*            E X T E R N A L   D E C L A R A T I O N S 
/*
/*****************************************************************************/


/*****************************************************************************
/*            P R O C E S S _ K E Y W O R D 
/*****************************************************************************/

int biggest_team(void)
  {
  static int item;
  int whch = 0;
  int big = 0;
  for (item = 1; item <= ez.teamcount; item++)
    if (ez.tm[item].count > big)
      {
      big = ez.tm[item].count;
      whch  = item;
      }
  return (whch);
  }

int smallest_event(void)
  {
  static int item;
  int whch = 0;
  int small = 1000;
  for (item = 1; item <= ez.rotate_count; item++)
    if (ez.evnt[item].count < small)
      {
      small = ez.evnt[item].count;
      whch  = item;
      }
  return (whch);
  }

static int vis_want = 0;   /* 2.0: HIDe sets 0, UNHIDe sets 1 */

int toggle_comp_visibility(comp_ptr comp)
  {
  comp->mark = vis_want;
  (void)printf(" %03d %s of team #%d in division [%d.%d] is now %sVisible.\n",
                comp->comp_number, comp->name, comp->team_info->td_number, 
                comp->div_info->td_number, comp->div_info->td_subnumber, (comp->mark) ? "" : "IN");
  if (comp->mark && (!(C_VISIBLE(comp))))
    (void)ez_wprintf("Competitor is still invisible due to other invisibility.\n");
  return(comp->mark);
  }
     
int toggle_div_visibility(div_ptr div)
  {
  div->td_mark = vis_want;
  (void)printf("Division [%d.%d] %s is now %sVisible.\n", div->td_number, div->td_subnumber, div->td_name, 
     (div->td_mark) ? "" : "IN");
  ez.ucomp = div->first_member;
  if (div->td_mark)
    while (IScomp(ez.ucomp))
      {
      if (!(C_VISIBLE(ez.ucomp)))
        (void)ez_wprintf(" %03d %s is still invisible due to other invisibility.\n",
          ez.ucomp->comp_number, ez.ucomp->name);
      ez.ucomp = ez.ucomp->next_div;
    }
  return(div->td_mark);
  }
  
int toggle_team_visibility(team_ptr team)
  {
  team->td_mark = vis_want;
  (void)printf("Team '%s' [%d] is now %sVisible.\n",team->td_name,  team->td_number, (team->td_mark) ? "" : "IN");
  ez.ucomp = team->first_member;
  if (team->td_mark)
    while (IScomp(ez.ucomp))
      {
      if (!(C_VISIBLE(ez.ucomp)))
        (void)ez_wprintf(" %03d %s is still invisible due to other invisibility.\n",
          ez.ucomp->comp_number, ez.ucomp->name);
      ez.ucomp = ez.ucomp->next_team;
      }
  return(team->td_mark);
  }

int process_keyword(char *line)
  {
  int limit, tvar, tvar1, total_members, max, name;
  int all, localdivs, adiv;
  int j = 0, loc, subloc, plc, tevent;
  int i, k, l, line_report, max_len;
  int non_zeros;
  int xteam, xtsub, found;
  int r_val = 0;
  static int  *team_info  = (int *) NULL;
  static char *divno      = (char *) NULL;
  static char lotoken[ILEN];
  static char *lower      = lotoken;
  static char *aptr       = (char *) NULL;
  static char name_format[25];
  static rot_ptr roto      = (rot_ptr) NULL;
  static rot_ptr roto1     = (rot_ptr) NULL;
  static rot_ptr hold_roto = (rot_ptr) NULL;
  static rot_rec swap      = { '\0' };
  static comp_ptr tcomp    = (comp_ptr) NULL;
  static alias_ptr alias   = (alias_ptr) NULL;
  FILE *data;

  if (gettoken(line, ez.token, &j, 0))
    {
    (void)ez_strcpy_n(lower, ILEN, ez.token);
    (void)lowercase(lower);
    if (++r_val && (!strncmp(lower, "current", MAX(strlen(lower), 4))))
      {
      (void)printf("The current program states are:\n"); 
      (void)printf("  'autohelp'    == %s \n", (ez.autohelp) ? "on" : "off");
      (void)printf("  'break   '    == %s\n",  (ez.breakit)  ? "on" : "off"); 
      (void)printf("  'lowscore'    == %s\n",  (ez.lowscore) ? "on" : "off"); 
      (void)printf("  'format'      == %s\n",
        (ez.outputformat == TEAM) ? "team" : (ez.outputformat == DIV) ? "division" : "original"); 
      (void)printf("  'defaultfile' == '%s'\n", ez.update_file);
      (void)printf("  'helpfile'    == '%s'\n", ez.help_filename);
      (void)printf("  'highscore'   == %6.3f\n", ez.highscore);
      (void)printf("  'host'        == '%s'\n", ez.host_location);
      (void)printf("  'labelstyle'  == label_columns=%d, label_width=%d, label_indent=%d\n", 
         ez.label_columns, ez.label_width, ez.label_indent);
      (void)printf("  'labelsheet'  == %s\n", (avery_on) ? "on (LABELSHEet shows the sheet)" : "off");
      (void)printf("  'meet'        == '%s'\n", ez.meet_title); 
      (void)printf("  'method'      == %s\n",
        (ez.method == AMETHOD) ? "all around" :
        (ez.method == EMETHOD) ? "event" : "modified");
      (void)printf("  'password'    == %sdefined\n", (!strlen(ez.password)) ? "un" : "");
      (void)printf("  'print'       == %s [filename = '%s']\n", (ez.dprint) ? "on" : "off", ez.p_fname);
      (void)printf("  'printername' == '%s'\n", ez.printer_name);
      (void)printf("  'rotate'      == %d\n", ez.rotate_count);
      (void)printf("  'seed'        == %d\n", ez.seed_value);
      (void)printf("  'screen'      == %d\n", ez.screensize);
      (void)printf("  'setup'       == type=%d(%s), top margin=%d, lines=%d, page=%d, cols=%d, cond=%d, std=%d\n",
        ez.sheet_feed, (ez.sheet_feed) ? "sheet" : "tractor" , ez.top_margin, ez.extra_lines, ez.page, ez.cols, ez.cnd_print, ez.std_print);
      (void)printf("  'skip'        == %d\n", ez.skip);
      (void)printf("  'update'      == %d\n", ez.update_limit);
      (void)printf("  'alias'       == %sdefined\n", (ez.alias_head) ? "" : "un");
      return(r_val);
      } /* current */

    else if (++r_val && (!strncmp(lower, "purge", MAX(strlen(lower), 5))))
      {
      if (ez.needs_to_update)
        {
        (void)ez_wprintf("Scores have been altered do you want to update first?\n");
        if (continue_y_n())
          {
          if (update_output(ez.update_file))
            close_down();
          else
            (void)tprintf("Could NOT update output file.  Purge NOT completed.\n");
          }
        else
          {
          (void)ez_wprintf("Do you still want to purge anyway?\n");
          if (continue_y_n())
            {
            close_down();
            (void)tprintf("Update NOT done.  Purge completed.\n");
            } 
          else
            (void)tprintf("Update NOT done.  Purge NOT completed.)\n");
          }
        }
      else
        close_down();
      return (r_val);
      } /* purge */

    else if (++r_val && (!strncmp(lower, "custom", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, ez.utoken, &j, 0))
        {
        k = atoi(ez.utoken);
        SETucomp(k);
        if (IScomp(ez.ucomp))
          {
          if (gettoken(line, ez.utoken, &j, 0))
            {
            ez.needs_to_update = 1;
            if (ez.ucomp->customno)
              free(ez.ucomp->customno);
            if (strlen(ez.utoken) > MAX_CUSTOM_LEN)
              ez.utoken[MAX_CUSTOM_LEN] = '\0';          /* truncated on the right; reports pad it */
            ez.ucomp->customno = (char *) malloc(MAX_CUSTOM_LEN + 1);
            if (ez.ucomp->customno)
              (void)ez_strcpy_n(ez.ucomp->customno, MAX_CUSTOM_LEN + 1, ez.utoken);
            else
              (void)eprintf("Unable to allocate space for altered customno.\n"); 
            }
          else
            if (ez.autohelp)
              (void)send_help("custom");
          }
        else
          {
          (void)eprintf("Competitor %s does NOT exist.\n", ez.utoken);
          }
        }
      else
        {
        tvar = 0;
        ez.ucomp = ez.first_comp;
        while IScomp(ez.ucomp) 
          {                        
          if (!ez.ucomp->customno[0] || !strcmp(ez.ucomp->customno, "0"))
            {
            if (!tvar)
              {
              if (!tprintf("\n%20s  #      CUSTOM       %s\n", "Team Name", "Competitor"))
                return(r_val);
              if (!tprintf("%20s ---     ------     %s\n", "---------", "----------"))
                return(r_val);
              }
            if (!tprintf("%20s %03d [            ] %s\n", ez.ucomp->team_info->td_name, ez.ucomp->comp_number, ez.ucomp->name))
              return(r_val);
            tvar++;
            }
          ez.ucomp = ez.ucomp->next_comp;
          }
        }
      return (r_val);
      } /* custom */

    else if (++r_val && (!strncmp(lower, "range", MAX(strlen(lower), 4))))
      {
      tvar = 0;
      ez.udiv = ez.first_div;
      while ISdiv(ez.udiv) 
        {
        if (!tvar)
          {
          if (!tprintf("\n #  [   range   ] Division title\n"))
            return(r_val);
          if (!tprintf(  " -----------------------------\n"))
            return(r_val);
          }
        if (!tprintf("%d.%d [%03d - %03d] %s\n", ez.udiv->td_number, ez.udiv->td_subnumber, ez.udiv->td_range[TD_BASE] + 1, 
                     (ez.udiv->td_range[TD_BASE] + ez.udiv->td_range[TD_LIMIT]), ez.udiv->td_name))
          return(r_val);
        tvar++;
        ez.udiv = ez.udiv->td_next;
        }
      return (r_val);
      } /* range */

    else if (++r_val && (!strncmp(lower, "break", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        k = ez.breakit;
        ez.breakit = TURNONOFF(ez.token, ez.breakit);
        if (k == ez.breakit)
          return (r_val);               /* unchanged: nothing to report */
        }
      else
        ez.breakit = !ez.breakit;     /* BREak alone toggles */
      (void)printf("NOTE: break    = %s\n", (ez.breakit) ? "on" : "off"); 
      return (r_val);
      } /* break */

    else if (++r_val && (!strncmp(lower, "update", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        k = atoi(ez.token);
        ez.update_limit = (k) ? k : ez.update_limit;
        }
      (void)printf("NOTE: update = %d\n", ez.update_limit); 
      return (r_val);
      } /* update */

    else if (++r_val && (!strncmp(lower, "autohelp", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        ez.autohelp = TURNONOFF(ez.token, ez.autohelp);
      else
        ez.autohelp = !ez.autohelp;   /* AUTOhelp alone toggles */
      (void)printf("NOTE: autohelp = %s\n", (ez.autohelp) ? "on" : "off"); 
      return (r_val);
      } /* autohelp */

    else if (++r_val && (!strncmp(lower, "password", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        (void)ez_strcpy(ez.password, ez.token);
      (void)printf("NOTE:  password == %sdefined\n", (!strlen(ez.password)) ? "un" : "");
      return (r_val);
      } /* password */

    else if (++r_val && (!strncmp(lower, "method", MAX(strlen(lower), 4))))
      {
      int  method_given = 0;
      if (gettoken(line, ez.token, &j, 0))
        {
        int  old_method = ez.method, old_count = ez.team_scores_count;
        method_given = 1;
        k = atoi(ez.token);
        ez.method = (k == AMETHOD) ? AMETHOD : 
          (k == EMETHOD) ? EMETHOD :
          (k == MMETHOD) ? MMETHOD : ez.method;
        if (gettoken(line, ez.token, &j, 0))
          ez.team_scores_count = atoi(ez.token);
        if ((ez.method == old_method) && (ez.team_scores_count == old_count))
          return (r_val);               /* unchanged: nothing to report */
        ez.needs_to_update = 1;
        }
      (void)printf("NOTE: Team scoring is based on the %s method.\n", 
        (ez.method == AMETHOD) ? "all around" :
        (ez.method == EMETHOD) ? "event" : "modified");
      switch ( ez.method )
        {
      case AMETHOD:
        (void)printf("      [The top %d all around scores contribute.]\n",
          ez.team_scores_count);
        break;
      case EMETHOD:
        (void)printf("      [The top %d event scores contribute.]\n",
          ez.team_scores_count);
        break;
      case MMETHOD:
        (void)printf("      [The top %d event scores of the top %d all around scorers contribute.]\n",
          ez.team_scores_count, ez.team_scores_count + 1);
        break;
        }
      if (!method_given)
        (void)printf("      Enter 'help method' for the available methods and details.\n");
      return (r_val);
      } /* method */
    else if (++r_val && (!strncmp(lower, "coach", MAX(strlen(lower), 4))))
      {
      ez.team_by_division = 1;             /* 2.0: the coach report is listed by division */
      ez.team_div_aa = 1;                  /* ... then by all around (or the event named) */
      all = k = 0;
      (void)ez_strcpy(ez.utoken, "\0");
      (void)compute_team_scores(0);     /* 2.0: the team score in the header must not be 0.000 */
      if (gettoken(line, ez.token, &j, 0))
        {
        (void)lowercase(ez.token);
        if (!strcmp(ez.token, "-all"))
          { /* 2.0: COACh -all = every team, every event */
          team_ptr  ct = ez.first_team;
          if (!ISteam(ct))
            return (eprintf("No teams are defined.\n"), r_val);
          while (ISteam(ct))
            {
            compute_team_score(ct, 0);
            if (!sort_team(ct->td_number, 0, 0, 1, 0))
              break;
            ct = ct->td_next;
            }
          return (r_val);
          }
        xteam = xtsub = 0;
        (void) capture_sub( ez.token, &xteam, &xtsub);
        if (gettoken(line, ez.token, &j, 0))
          {
          (void)lowercase(ez.token);
          if (!strcmp(ez.token, "-all"))
            all++;
          else
            k = atoi(ez.token);
          if ((k <= ez.eventcount) || all)
            if (!sort_team(xteam, xtsub, k, all, 0))
              return (r_val);
          }
        else
          {
          all++;
          if (!sort_team(xteam, xtsub, k, all, 0))
            return (r_val);
          }
        }
      else
        { 
        team_ptr  ct = ez.first_team;      /* 2.0: every team, by division then all around */
        ez.team_div_aa = 1;
        while (ISteam(ct))
          {
          compute_team_score(ct, 0);
          if (!sort_team(ct->td_number, 0, 0, 1, 0))
            break;
          ct = ct->td_next;
          }
        ez.team_div_aa = 0;
        }
      return (r_val);
      } /* coach */
    else if (++r_val && (!strncmp(lower, "alias", MAX(strlen(lower), 5))))
      {
      if (!alias_set(line + j))
        {
        alias = ez.alias_head;
        if (alias)  tprintf("The following alias' are defined:\n");
        while (alias)
          {
          tprintf("        alias %s %s\n", alias->name, alias_shown(alias->text));
          alias = alias->next;
          }
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "unalias", MAX(strlen(lower), 7))))
      {
      while (gettoken(line, ez.token, &j, 0))
        {
        if (!unalias(ez.token))
          (void)eprintf("%s is not an alias.\n", ez.token); 
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "award", MAX(strlen(lower), 5))))
      {
      if (gettoken(line, ez.token, &j, 0))
        { 
        loc = subloc = 0;
        (void)capture_sub(ez.token, &loc, &subloc);
        if ((loc) &&
            (gettoken(line, ez.utoken, &j, 0) && (plc = atoi(ez.utoken))))
          {
          tevent = 0;
          if (gettoken(line, ez.token, &j, 0))
            { 
            tevent = atoi(ez.token);
            if (!((tevent > 0) && (tevent <= ez.eventcount + 1)))
              {
              (void)eprintf("Invalid event: %s\n", ez.token); 
              if (ez.autohelp)
                (void)send_help("award");
              return(r_val);
              }
            }
          }
        else
          {
          (void)eprintf("Number of places to print for division awards is required.\n");
          if (ez.autohelp)
            (void)send_help("award");
          return (r_val);
          }
        ez.paged_count = 0;
        SETudn(loc, subloc);
        if (!ISdiv(ez.dname))
          {
          (void)eprintf("Requested division [%d.%d] is not defined.\n", loc, subloc) ;
          return (r_val);
          }
        if (tevent)
          {
          if (!open_printer(ez.printer_name))
            return (r_val);
          if (print_award(loc, subloc, plc, tevent, 1))
            ez.skip = 0;
          (void)open_printer((char *) NULL);
          }
        else 
          {
          if (!open_printer(ez.printer_name))
            return (r_val);
          if (print_awards(loc, subloc, plc))
            ez.skip = 0;
          (void)open_printer((char *) NULL);
          }
        }
      else
        {
        (void)eprintf("Valid division and # of places required.\n");
        if (ez.autohelp)
          (void)send_help("award");
        }
      return (r_val);
      } /* award */
    else if (++r_val && (!strncmp(lower, "labelstyle", MAX(strlen(lower), 10))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        k = atoi(ez.token);
        if (k)
          ez.label_columns = k;
        if (gettoken(line, ez.token, &j, 0))
          {
          k = atoi(ez.token);
          if (k)
            ez.label_width = k;
          if (gettoken(line, ez.token, &j, 0))
            {
            k = atoi(ez.token);
            if (k)
              ez.label_indent = k;
            }
          }
        }
      (void)printf("NOTE: label columns = %d, label width = %d, label indent = %d\n", ez.label_columns, ez.label_width, ez.label_indent ); 
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "team", MAX(strlen(lower), 4))))
      { /* 2.4-r44: TEAM is the same command as t */
      static char  tl[ILEN];
      (void)ez_sprintf(tl, "t %.*s", (int) (ILEN - 4), line + j);
      (void)editcmd(tl);
      return (r_val);
      } 
    else if (++r_val && (!strncmp(lower, "division", MAX(strlen(lower), 3))))
      { /* 2.4-r44: DIVision is the same command as d */
      static char  dl[ILEN];
      (void)ez_sprintf(dl, "d %.*s", (int) (ILEN - 4), line + j);
      (void)editcmd(dl);
      return (r_val);
      } 
    else if (++r_val && (!strncmp(lower, "printername", MAX(strlen(lower), 11))))
      {
      char  queue[96];
      if (gettoken(line, ez.token, &j, 0))
        {
        if (!strcmp(ez.token, "-list") || !strcmp(ez.token, "?"))
          {
          cups_list();
          return (r_val);
          }
        if (strlen(ez.token) > TLEN)
          (void)eprintf("Requested filename is too long. (limit = %d) characters.\n", TLEN);
        else if (strcmp(ez.token, "printer") && strcmp(ez.token, "lpr") && cups_resolve(ez.token, queue, 1))
          { /* 2.0: a system print queue, spelled loosely */
          (void)ez_strcpy(ez.printer_name, queue);
          save_printer_name();
          (void)printf("NOTE: printername = %s (system print queue; remembered)\n", ez.printer_name);
          return (r_val);
          }
        else
          {
          (void)ez_strcpy(ez.printer_name, ez.token);
          save_printer_name();
          }
        }
      if (!strcmp(ez.printer_name, ""))
        ez_strcpy(ez.printer_name, DEFAULT_PRINTER_NAME);
      (void)printf("NOTE: printername = %s\n", ez.printer_name ); 
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "label", MAX(strlen(lower), 5))))
      {
      if (gettoken(line, ez.token, &j, 0))
        { 
        loc = subloc = 0;
        (void)capture_sub(ez.token, &loc, &subloc);
        if ((loc) && (gettoken(line, ez.utoken, &j, 0) && (plc = atoi(ez.utoken))))
          {
          tevent = 0;
          if (gettoken(line, ez.token, &j, 0))
            { 
            tevent = atoi(ez.token);
            if (!((tevent > 0) && (tevent <= ez.eventcount + 1)))
              {
              (void)eprintf("Invalid event: %s\n", ez.token); 
              if (ez.autohelp)
                (void)send_help("label");
              return(r_val);
              }
            }
          }
        else
          {
          (void)eprintf("Number of places to print for division labels is required.\n");
          if (ez.autohelp)
            (void)send_help("label");
          return (r_val);
          }
        SETudn(loc, subloc);
        if (!ISdiv(ez.dname))
          {
          (void)eprintf("Requested division [%d.%d] is not defined.\n", loc, subloc) ;
          return (r_val);
          }
        if (!avery_on && !open_printer(ez.printer_name))
          return (r_val);
        if (!ez.sheet_feed && !avery_on)
          {
          (void)printf("Align printer press enter key\n");
          if (!continue_y_n())
            return (r_val);
          }
        ez.labels_printed = 0;
        if (tevent)
          {
          if (print_label_column(loc, subloc, plc, tevent))
            ez.skip = 0;
          }
        else if (print_labels(loc, subloc, plc))
          ez.skip = 0;
        if (avery_on)
          (void)avery_flush();
        else
          (void)open_printer((char *) NULL);
        }
      else
        {
        (void)eprintf("Valid division and # of places required.\n");
        if (ez.autohelp)
          (void)send_help("label");
        }
      return (r_val);
      } /* label */ 
    else if (++r_val && (!strncmp(lower, "alabel", MAX(strlen(lower), 6))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        SETucomp(atoi(ez.token));
        if (IScomp(ez.ucomp))
          {
          tcomp = ez.ucomp;
          tevent = 0;
          if (gettoken(line, ez.token, &j, 0))
            { 
            tevent = atoi(ez.token);
            if (!((tevent > 0) && (tevent <= ez.eventcount + 1)))
              {
              (void)eprintf("Invalid event: %s\n", ez.token); 
              if (ez.autohelp)
                (void)send_help("alabel");
              return(r_val);
              }
            }
          else /* no token */
            {
            }
          }
        else
          {
          (void)eprintf("Invalid competitor: %s\n", ez.token); 
          if (ez.autohelp)
            (void)send_help("alabel");
          return(r_val);
          }
        ez.labels_printed = 0;
        if (!avery_on && !open_printer(ez.printer_name))
          return (r_val);
        if (!ez.sheet_feed && !avery_on)
          {
          (void)printf("Align printer press enter key\n");
          if (!continue_y_n())
            return (r_val);
          }
        if (tevent)
          {
          if (print_label(tcomp->div_info->td_number, tcomp->div_info->td_subnumber, 1, tevent))
            ez.skip = 0;
          }
        else 
          {
          for ( j = 1; j <= ez.eventcount + 1; j++)
            if (print_label(tcomp->div_info->td_number, tcomp->div_info->td_subnumber, 1, j))
              ez.skip = 0;
          }
        if (avery_on)
          (void)avery_flush();
        else
          (void)open_printer((char *) NULL);
        }
      else
        {
        (void)eprintf("Valid competitor [and optional event] required.\n");
        if (ez.autohelp)
          (void)send_help("alabel");
        }
      return (r_val);
      } /* alabel */ 

    else if (++r_val && (!strncmp(lower, "host", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.host_location && !strcmp(ez.host_location, ez.token))
          return (r_val);               /* unchanged: nothing to report */
        ez.needs_to_update = 1;
        if (ez.host_location)
          free(ez.host_location);
        ez.host_location = (char *) malloc((strlen(ez.token) + 1));
        if (ez.host_location)
          (void)ez_strcpy_fit(ez.host_location, ez.token);
        else
          (void)eprintf("Unable to allocate space for host location.\n"); 
        }
      (void)printf("NOTE: host / location = '%s'\n", ez.host_location); 
      return (r_val);
      } /* host */

    else if (++r_val && (!strncmp(lower, "meet", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.meet_title && !strcmp(ez.meet_title, ez.token))
          return (r_val);               /* unchanged: nothing to report */
        ez.needs_to_update = 1;
        if (ez.meet_title)
          free(ez.meet_title);
        ez.meet_title = (char *) malloc((strlen(ez.token) + 1));
        if (ez.meet_title)
          (void)ez_strcpy_fit(ez.meet_title, ez.token);
        else
          (void)eprintf("Unable to allocate space for meet title.\n"); 
        }
      (void)printf("NOTE: meet title = '%s'\n", ez.meet_title);
      return (r_val);
      } /* meet */

    else if (++r_val && (!strncmp(lower, "highscore", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.highscore == (double) atof(ez.token))
          return (r_val);               /* unchanged: nothing to report */
        ez.highscore = (double) atof(ez.token);
        ez.needs_to_update = 1;
        }
      (void)printf("NOTE: highscore = '%f'\n", ez.highscore);
      return (r_val);
      } /* highscore */
    else if (++r_val && (!strncmp(lower, "helpfile", MAX(strlen(lower), 5))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.help_filename)
          {
          (void)clearhelp();
          free(ez.help_filename);
          }
        ez.help_filename = (char *) malloc((strlen(ez.token) + 1));
        if (ez.help_filename)
          (void)ez_strcpy_fit(ez.help_filename, ez.token);
        else
          (void)eprintf("Unable to allocate space for help file name.\n"); 
        }
      (void)printf("NOTE: helpfile = '%s'\n", ez.help_filename);
      return (r_val);
      } /* helpfile */
    else if (++r_val && (!strncmp(lower, "defaultfile", MAX(strlen(lower), 7))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.update_file)
          free(ez.update_file);
        ez.update_file = (char *) malloc((strlen(ez.token) + 1));
        if (ez.update_file)
          (void)ez_strcpy_fit(ez.update_file, ez.token);
        else
          (void)eprintf("Unable to allocate space for default update file name.\n"); 
        }
      (void)printf("NOTE: default update file = '%s'\n", ez.update_file);
      return (r_val);
      } /* defaultfile */
    else if (++r_val && (!strncmp(lower, "format", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        j = atoi(ez.token);
        ez.outputformat = (j == TEAM) ? TEAM : (j == DIV) ? DIV : ORIG;
        }
      (void)printf("NOTE: output format == %s\n", 
        (ez.outputformat == DIV) ? "list by division" : (ez.outputformat == TEAM) ? "list by team" : "list as in  original"); 
      return (r_val);
      } /* format */

    else if (++r_val && (!strncmp(lower, "print", MAX(strlen(lower), 3))))
      {
      { /* PRInt alone toggles; PRInt on|off [file] sets */
      int havearg = gettoken(line, ez.token, &j, 0);
      k = (havearg) ? TURNONOFF(ez.token, ez.dprint) : (ez.dprint ? 0 : 1);
      if (k == 0 || k == 1)
        {
        ez.dprint = k;
        if (ez.dprint)
          {
          if (havearg && gettoken(line, ez.token, &j, 0))
            {
            if (!open_printer(ez.token))
              return(r_val);
            }
          else
            (void)open_printer(ez.printer_name);
          }
        else
          (void)open_printer((char *) NULL);
        }
      }
      (void)printf(" print == %s (filename = '%s')\n", (ez.dprint) ? "on" : "off", ez.p_fname); 
      return (r_val);
      } /* print */

    else if (++r_val && (!strncmp(lower, "fopen", MAX(strlen(lower), 3))))
      { /* 2.0: FOPen <filename> echoes output to a file (the printer is PRInt) */
      char  qn[96];
      int   app = 0, havename;
      havename = gettoken(line, ez.token, &j, 0);
      if (havename && strlen(ez.token) >= 4 && !strncasecmp(ez.token, "-append", strlen(ez.token)))
        {
        app = 1;
        havename = gettoken(line, ez.token, &j, 0);
        }
      if (!havename)
        {
        (void)eprintf("File name required.\n");
        if (ez.autohelp)
          (void)send_help("fopen");
        return (r_val);
        }
      if (!strcmp(ez.token, "printer") || !strcmp(ez.token, "lpr") ||
          (cups_resolve(ez.token, qn, 0) && !strcmp(qn, ez.token)))
        {
        (void)eprintf("'%s' is a printer; use PRInt on to print.  FOPen writes a file.\n", ez.token);
        return (r_val);
        }
      ez.open_append = app;
      k = open_printer(ez.token);
      ez.open_append = 0;
      if (!k)
        return (r_val);
      ez.dprint = 1;
      (void)printf(" file output == on (filename = '%s'); FCLose closes it.\n", ez.p_fname);
      return (r_val);
      } /* fopen */
     
    else if (++r_val && (!strncmp(lower, "fclose", MAX(strlen(lower), 3))))
      { /* 2.0: FCLose closes the file FOPen opened */
      if (printer_is_job())
        (void)printf("Output is going to the printer; PRInt off ends the job.\n");
      else if (!ez.p_fname[0])
        (void)printf("No print file is open.\n");
      else
        {
        ez.dprint = 0;
        (void)open_printer((char *) NULL);
        }
      return (r_val);
      } /* fclose */

    else if (++r_val && (!strncmp(lower, "seed", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.seed_value == atoi(ez.token))
          return (r_val);               /* unchanged: nothing to report */
        ez.seed_value = atoi(ez.token);
        ez.needs_to_update = 1;
        }
      ez.seed_value = (ez.seed_value <= 0) ? ez.eventcount : ez.seed_value ;
      (void)printf("NOTE: seed == %d\n", ez.seed_value); 
      return (r_val);
      } /* seed */

    else if (++r_val && (!strncmp(lower, "rotate", MAX(strlen(lower), 6))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        if (ez.rotate_count == atoi(ez.token))
          return (r_val);               /* unchanged: nothing to report */
        ez.rotate_count = atoi(ez.token);
        ez.needs_to_update = 1;
        }
      ez.rotate_count = (ez.rotate_count <= 0) ? ez.eventcount : ez.rotate_count ;
      (void)printf("NOTE: rotate == %d\n", ez.rotate_count); 
      return (r_val);
      } /* rotate */

    else if (++r_val && (!strncmp(lower, "final", MAX(strlen(lower), 5))))
      {
      line_report = ONELINE;
      if (!ez.p_fname[0])
        (void)open_printer((char *) NULL);
      (void)ez_strcpy(ez.final_print, ez.printer_name);
      if (gettoken(line, ez.token, &j, 0))
        {
        if ((!strcmp("-0", ez.token)) || (!strcmp("-1", ez.token)) || (!strcmp("-2", ez.token)) || (!strcmp("-3", ez.token)) || (!strcmp("-4", ez.token)))
          {
          line_report = (int) -(atoi(ez.token));
          if (gettoken(line, ez.token, &j, 0))
            (void)ez_strcpy(ez.final_print, ez.token);
          }
        else
          (void)ez_strcpy(ez.final_print, ez.token);
        (void)printf("Generating %d line report to %s\n", line_report , ez.final_print);
        } 
      if (! print_final(ez.final_print, line_report))  
        (void)eprintf("Division information was NOT successfully written.\n");
      return (r_val);
      } /* final */

    else if (++r_val && (!strncmp(lower, "skip", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, ez.token, &j, 0))
        ez.skip = atoi(ez.token);
      (void)printf("NOTE: skip == %d\n", ez.skip);
      return (r_val);
      } /* skip */

    else if (++r_val && (!strncmp(lower, "roster", MAX(strlen(lower), 3))))
      {
      { /* ROSter [-COLumns n] [-TOGether] [file] */
      int    rcols = 0, rtog = 0;
      char  *rfile = (char *) NULL;
      static char rname[ILEN];
      while (gettoken(line, ez.token, &j, 0))
        {
        (void)ez_strcpy(ez.utoken, ez.token);
        (void)lowercase(ez.utoken);
        if (!strncmp(ez.utoken, "-columns", MAX(strlen(ez.utoken), 4)))
          {
          if (gettoken(line, ez.token, &j, 0) && atoi(ez.token) > 0 && atoi(ez.token) <= 8)
            rcols = atoi(ez.token);
          else
            {
            (void)eprintf("-COLumns needs a number from 1 to 8.\n");
            return (r_val);
            }
          }
        else if (!strncmp(ez.utoken, "-together", MAX(strlen(ez.utoken), 4)))
          rtog = 1;
        else
          {
          (void)ez_strcpy(rname, ez.token);
          rfile = rname;
          }
        }
      (void)print_roster(rfile, rcols, rtog);
      return (r_val);
      }
      } /* roster */

    else if (++r_val && (!strncmp(lower, "setup", MAX(strlen(lower), 3))))
      {  
      if (gettoken(line, ez.token, &j, 0))
        {
        ez.sheet_feed = atoi(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          ez.top_margin = atoi(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          ez.extra_lines = atoi(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          ez.page = atoi(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          ez.cols = atoi(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          ez.cnd_print = atoi(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          ez.std_print = atoi(ez.token);
        }
      (void)printf("NOTE: type=%d, top margin=%d, lines=%d, page=%d, cols=%d, cond=%d, std=%d\n",
         ez.sheet_feed, ez.top_margin, ez.extra_lines, ez.page, ez.cols, ez.cnd_print, ez.std_print);
      return (r_val);
      } /* setup */

    else if (++r_val && (!strncmp(lower, "information", MAX(strlen(lower), 4))))
      {
      if (ez.teamcount && ez.divcount && ez.eventcount)
        {
        localdivs = all = 0;
        if (team_info)
          free(team_info);
        if (divno)
          free(divno);
        if (!(divno = (char*) calloc( 8 * sizeof(char), ez.divcount + 1)))
          {
          (void)eprintf("Unable to allocate space for information completion.\n"); 
          return(r_val);
          }
        if (!(team_info = (int *) calloc( (ez.teamcount+2) * (ez.divcount+1), (size_t) sizeof(int))))
          {
          (void)eprintf("Unable to allocate space for information completion.\n"); 
          return(r_val);
          }
        tvar = 0;
        while (gettoken( line, ez.token, &j, 0 ))
          {
          if (!strcmp(ez.token,"-all"))
            {
            if (localdivs)
              (void)eprintf("-all switch ignored after division(s)\n"); 
            else
              {
              (void)ez_strcpy_n(line, TLEN, "\0");
              j = 0;
              all++;
              }
            }
          else
            (void)capture_sub(ez.token, &i, &k);
          ez.udiv = ez.first_div;
          while (ISdiv(ez.udiv))
            {
            if (all)
              {
              i = ez.udiv->td_number;
              k = ez.udiv->td_subnumber;
              }
            if ((ez.udiv->td_number == i) && (ez.udiv->td_subnumber == k))
              {
              localdivs++;
              (void)ez_sprintf_n(divno + localdivs*8, 8, "[%d.%d]:", i, k);
              tvar += ez.udiv->td_members;
              (team_info[(localdivs*(ez.teamcount+1))+ez.teamcount+1]) = ez.udiv->td_members;
              ez.ucomp = ez.udiv->first_member;
              while (IScomp(ez.ucomp))
                {
                /* increment the division team counter */
                (team_info[localdivs*(ez.teamcount+1)+ez.ucomp->team_info->td_number])++ ;
                /* increment the total team counter */
                (team_info[ez.ucomp->team_info->td_number])++ ;
                ez.ucomp = ez.ucomp->next_div;
                }
              }
            ez.udiv = ez.udiv->td_next;
            }
          }
        if (localdivs)
          {
          if (!tprintf("\nInformation: A total of %d competitors per your request.\n", tvar))
            return(r_val);
          ez.rotate_count = (ez.rotate_count <= 0) ? ez.eventcount : ez.rotate_count;
          i = (int) tvar / ez.rotate_count;
          k = (int) tvar % ez.rotate_count;
          if (!tprintf("%s estimate: %d competitors per event with %d extras%s\n",PGM, i, k, (k) ? "" : "."))
            return(r_val);
          if (k)
            {
            if (!tprintf("  or %d rotation(s) with %d members and %d with %d members.\n",
                         k, i+1, (ez.rotate_count-k), i))
              return(r_val);
            }
          (void)ez_sprintf(ez.outmsg, "Team : "); 
          ez.uteam = ez.first_team;
          while (ISteam(ez.uteam))
            {
            (void) ez_sprintf(ez.token, " %2d", ez.uteam->td_number );
            (void)ez_strcat(ez.outmsg, ez.token);
            ez.uteam = ez.uteam->td_next;
            } 

          if (!tprintf("%s\n", ez.outmsg))
            return(r_val);
  
          ez.outmsg[0] = '\0';
          for (l = 1; l <= ez.teamcount; l++)   
            {
            (void) ez_sprintf(ez.token, "---%s", (l == ez.teamcount) ? "--------+\0" : "\0" );
            (void)ez_strcat(ez.outmsg, ez.token);
            }
          if (!tprintf("%s\n", ez.outmsg))
            return(r_val);

          for (k = 1; k <= localdivs; k++)
            {
            ez.outmsg[0] = '\0';
            (void)ez_sprintf(ez.token, "%-7s", divno + (k * 8)); 
            (void)ez_strcat(ez.outmsg, ez.token);
            for (l = 1; l <= ez.teamcount; l++)
              {
              (void) ez_sprintf(ez.token," %2d", (team_info[k*(ez.teamcount+1)+l]));
              (void)ez_strcat(ez.outmsg, ez.token);
              }
            (void)ez_sprintf(ez.token," | : %2d", team_info[k*(ez.teamcount+1)+l]); 
            (void)ez_strcat(ez.outmsg, ez.token);
            if (!tprintf("%s\n", ez.outmsg))
              return(r_val);
            }

          ez.outmsg[0] = '\0';
          for (l = 1; l <= ez.teamcount; l++)   
            {
            (void) ez_sprintf(ez.token, "---%s", (l == ez.teamcount) ? "--------+\0" : "\0" );
            (void)ez_strcat(ez.outmsg, ez.token);
            }
          if (!tprintf("%s\n", ez.outmsg))
            return(r_val);

          (void)ez_sprintf(ez.outmsg,"Total: "); 
          for (l = 1; l <= ez.teamcount; l++)   
            {
            (void) ez_sprintf(ez.token," %2d%s", team_info[l], (l == ez.teamcount) ? "\0" : "\0" );
            (void)ez_strcat(ez.outmsg, ez.token);
            }
          if (!tprintf("%s\n", ez.outmsg))
            return(r_val);
          }
        else
          if (ez.divcount && ez.teamcount)
            {
            (void)ez_strcpy_n(line, TLEN, "information -all\0");
            (void)process_keyword(line);
            }
        }
      else 
        (void)eprintf("Information not available without event, division and team data.\n"); 
      if (team_info)
        free(team_info);
      if (divno)
        free(divno); 
      divno = (char *) NULL;
      team_info = (int *) NULL;
      return (r_val);
      } /* end information */
    else if (++r_val && (!strncmp(lower, "rotation", MAX(strlen(lower), 4))))
      {
      name = all = adiv = 0;
      (void)ez_sprintf(name_format, "%%s%%4s %%-%ds", ez.last_name_len); 
      /* (void)printf("%s\n", name_format); */
      if (ez.divcount && ez.teamcount && ez.eventcount)
        {
        ez.rotate_count = (ez.rotate_count <= 0) ? ez.eventcount : ez.rotate_count ;
        localdivs = all = name = 0 ;
        tvar = j;
        if (gettoken(line, ez.token, &j, 0))
          { /* if we get a token then we examine it else just set all to -all && -name */
          j = tvar1 = tvar;
          while (gettoken(line, ez.token, &j, 0))
            {
            found = 0;
            if (!strcmp(ez.token, "-all"))
              {
              /* 2.0: blank exactly the token just read (the 1993 code rewound j and blanked 4 characters, which looped forever with '-all -name') */
              (void) memset(line + j - strlen(ez.token), ' ', strlen(ez.token));
              all++;
              }
            else
              {
              if (!strcmp(ez.token, "-name"))
                {
                (void) memset(line + j - strlen(ez.token), ' ', strlen(ez.token));
                name++;
                }
              else
                {
                (void)capture_sub(ez.token, &i, &k);
                if (i)
                  {
                  adiv++;
                  ez.udiv = ez.first_div;
                  while (ISdiv(ez.udiv))
                    {
                    if ((ez.udiv->td_number == i) && (ez.udiv->td_subnumber == k)) 
                      found++;
                    ez.udiv = ez.udiv->td_next;
                    }
                  if ((i) && (!found))
                    {
                    k = strlen(ez.token) + 1;
                    adiv--;
                    (void) strncpy(line+j-k, "                           ", k);
                    /* j = tvar1; */
                    (void)eprintf("Unable to interpret '%s' as a division. (ignored)\n", ez.token); 
                    /* printf("line = '%s' token = '%s'\n", line, token); */
                    }
                  }
                else
                  {
                  k = strlen(ez.token) + 1;
                  (void) strncpy(line+j-k, "                           ", k);
                  /* j = tvar1; */
                  (void)eprintf("Unable to interpret '%s' as a division. (ignored)\n", ez.token); 
                  }
                }
              }
            tvar1 = j;
            }
          if (!adiv)
            all = 1;
          }
        else
          all = 1;

        if (all)
          { /* load the line with the division numbers */
          line[j] = '\0';
          ez.udiv = ez.first_div;
          while (ISdiv(ez.udiv))
            {
            if (ez.udiv->td_mark)
              {
              (void) ez_sprintf(ez.token, " %d.%d", ez.udiv->td_number, ez.udiv->td_subnumber);
              (void) ez_strcat_n(line, TLEN, ez.token);
              }
            ez.udiv = ez.udiv->td_next;
            }
          }

        /* we have built or confirmed the data on the line, reset j to point to begin */
        j = tvar;

        ez.uteam = ez.first_team;
        if (ez.tm)    
          free(ez.tm);
        if (!(ez.tm = (session_ptr) calloc(ez.teamcount + 1, (size_t) sizeof(session_rec))))
          (void)eprintf("Unable to allocate space for rotation completion. [tm]\n"); 
        if (ez.evnt)    
          free(ez.evnt);
        if (!(ez.evnt = (session_ptr) calloc(ez.rotate_count + 1, (size_t) sizeof(session_rec))))
          (void)eprintf("Unable to allocate space for rotation completion. [evnt]\n"); 
        if ((!ez.tm) || (!ez.evnt))
          return(r_val);
        total_members = 0;
        while (ISteam(ez.uteam))
          {
          while (gettoken( line, ez.token, &j , 0))
            {
            (void)capture_sub(ez.token, &i, &k);
            if ((!i) && (ez.uteam == ez.first_team)) 
              (void)eprintf("Unable to interpret '%s' as a division. (ignored)\n", ez.token); 
            else
              {
              ez.udiv = ez.first_div;
              while (ISdiv(ez.udiv))
                {
                ez.ucomp = ez.udiv->first_member;                                                                                                                
                while (IScomp(ez.ucomp))
                  {
                  if ((ez.ucomp->team_info->td_number == ez.uteam->td_number) && ((ez.ucomp->div_info->td_number == i) && (ez.ucomp->div_info->td_subnumber == k ) && (C_VISIBLE(ez.ucomp)) ))
                    {
                    (void)ez_sprintf(ez.outmsg, " %03d", ez.ucomp->comp_number);
                    total_members++;
                    ez.tm[ez.ucomp->team_info->td_number].count++;
                    (void)ez_strcat(ez.tm[ez.ucomp->team_info->td_number].members, ez.outmsg);
                    }
                  ez.ucomp = ez.ucomp->next_div;
                  }
                ez.udiv = ez.udiv->td_next;
                }
              }
            } /* gettoken */
          j = tvar;
          ez.uteam = ez.uteam->td_next;
          }
        }
      else 
        {
        (void)eprintf("Rotation not available without event, division and team data.\n"); 
        return(r_val);
        }

      /*
      for (j = 1; j < teamcount; j++)
        {
        if (tm[j].count)
          printf("%d %s\n", tm[j].count, tm[j].members);
        }
        */
      ez.rotate_count = (ez.rotate_count <= 0) ? ez.eventcount : ez.rotate_count;
      i = (int) total_members / ez.rotate_count;
      j = (int) total_members % ez.rotate_count;
      max = (j) ? i + 1 : i;
      tvar = 0;
      limit = 0;

      while ((biggest_team()) && (tvar < 50))
        {
        i = smallest_event();
        j = biggest_team();
        /* (void)printf("smallest event = %d, biggest_team = %d\n", i, j); */ 
        if (( ez.tm[j].count >= max ) && ( !ez.evnt[i].count ))
          {     
          if (ez.tm[j].count)
            {
            (void)ez_strcat(ez.evnt[i].members, ez.tm[j].members);
            ez.evnt[i].count += ez.tm[j].count;
            ez.tm[j].count = 0;
            limit = (ez.evnt[i].count > limit) ? ez.evnt[i].count : limit;
            }
          }
        else
          {
          if ( ez.tm[j].count + ez.evnt[i].count <= max + 1 ) /* fudge a little bit */
            {
            if (ez.tm[j].count)
              {
              (void)ez_strcat(ez.evnt[i].members, ez.tm[j].members);
              ez.evnt[i].count += ez.tm[j].count;
              ez.tm[j].count = 0;
              limit = (ez.evnt[i].count > limit) ? ez.evnt[i].count : limit;
              }
            }
          }
        tvar++;
        }

      { /* 2.4-r33: show the arguments, not the typed keyword again */
      char  *rargs = line;
      while (*rargs && isspace((unsigned char) *rargs))
        rargs++;
      while (*rargs && !isspace((unsigned char) *rargs))
        rargs++;
      while (*rargs && isspace((unsigned char) *rargs))
        rargs++;
      if (!tprintf("\n%s rotation: %s %s\n", PGM, rargs, (name) ? "-name" : ""))
        return(r_val);
      }

      if (roto)
        free(hold_roto);

      if (!(roto = (rot_ptr) calloc(limit + 1, (size_t) sizeof(rot_rec))))
          {
          (void)eprintf("Unable to allocate space for rotation completion.\n"); 
          return(r_val);
          }
      hold_roto = roto;

      for ( j = 1; j <= limit; j++)
        {
        ez.outmsg[0] = '\0';
        for ( k = 1; k <= ez.rotate_count; k++ )
          {
          aptr = ez.evnt[k].members;
          aptr += (j-1)*4;
          lotoken[0] = '\0';
          (void)strncpy(lotoken, aptr, 4);
          lotoken[4] = '\0';
          /* printf("Debug: lotoken='%s'\n", lotoken); */
          if (name) 
            {
            if (strlen(lotoken))
              {
              SETucomp(atoi(lotoken));
              /* 2.4-r9: guard against single word names (no space) */
              (void)ez_sprintf(ez.token, name_format , " ", lotoken,
                            (strrchr(ez.ucomp->name, (int) ' ')) ?
                             strrchr(ez.ucomp->name, (int) ' ') + 1 : ez.ucomp->name );
              }
            else
              (void)ez_sprintf(ez.token, name_format , " ", " ", " ");
            }
          else
            (void)ez_sprintf(ez.token, "       %4s", (strlen(lotoken)) ? lotoken : "    ");
          /* printf("Debug:   lotoken='%s'\n", lotoken); */
          (void)ez_strcat(ez.outmsg, ez.token);
          }
        (void)ez_strcpy(roto->line, ez.outmsg);
        roto++;
        }        
                            
      srand(ez.seed_value);
      roto  = hold_roto;
      roto1 = hold_roto;
      k = (ez.evnt[smallest_event()].count - 1);
      roto1 += k;
      /* shuffle here */
      for (; (roto <= roto1) ; roto+=2, roto1-=2) 
        {
        /* printf("swap : %s\nwith : %s\n", roto->line, roto1->line); */
        if (roto != roto1)          /* 2.4-r31: odd count, middle entry has no partner */
          {
          (void)ez_strcpy(swap.line, roto->line);
          (void)ez_strcpy(roto->line, roto1->line);
          (void)ez_strcpy(roto1->line, swap.line);
          }
        }                     

      roto  = hold_roto;
      roto1 = hold_roto;
      roto1 += k;
      /* randomize here */
      for (; (roto <= roto1) ; roto+=1) 
        {
        j = (k > 0) ? (rand() % k) : 0;   /* 2.0: a value from 0 to k-1 (the 1993 loop waited for rand() < k and never ended on modern rand()) */
        /* printf("swap : %s [%d]\nwith : %s [%d]\n", roto->line, ((roto) - hold_roto), (hold_roto + j)->line, j); */
        if ((hold_roto + j) != roto)   /* 2.4-r32: never copy an entry onto itself */
          {
          (void)ez_strcpy(swap.line, roto->line);
          (void)ez_strcpy(roto->line, (hold_roto + j)->line);
          (void)ez_strcpy((hold_roto + j)->line, swap.line);
          }
        }

      roto = hold_roto;
      for ( j = 1; j <= limit; j++)
        {
        /* This is my yet to be completed attempt to put 
           event info in the rotation; it's good enough.
        if ((((j % ((int) (limit + 1) / rotate_count)) == 0) || (j == 1)) && (j != limit))
          {
          printf("\n");
          } 
        */
        (void)ez_strcpy(ez.outmsg, roto->line);
        if (!tprintf("%s\n", ez.outmsg))
          return(r_val);
        roto++;
        }

      tvar = 0;
      ez.uteam = ez.first_team;
      for (j = 1; j < ez.teamcount; j++)
        {
        if (ez.tm[j].count)
          {
          if (!tvar)       
            (void)printf("\n%s could not place some teams!\n", PGM);
          (void)printf("%s could not place team %d with %d members!\n", PGM, ez.uteam->td_number, ez.tm[j].count);
          aptr = ez.tm[j].members; 
          for (i = 0; i <= ez.tm[j].count; i++)
            {
            lotoken[0] = '\0';
            (void)strncpy(lotoken, aptr, 4);
            lotoken[4] = '\0';
            if (!tprintf(" %4s\n", (strlen(lotoken)) ? lotoken : "    "))
              return(r_val);
            aptr += 4;
            }
          tvar++;
          }
        ez.uteam = ez.uteam->td_next;
        }
      if (ez.tm)    
        free(ez.tm);                    
      if (ez.evnt)    
        free(ez.evnt);
      ez.tm = (session_ptr) NULL;
      ez.evnt = (session_ptr) NULL;
      return (r_val);
      } /* rotation */

    else if (++r_val && (!strncmp(lower, "screen", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        ez.screensize = atoi(ez.token);
      ez.screensize = (ez.screensize) ? ez.screensize : ez.nrows;
      (void)printf("NOTE:  screen == %d\n", ez.screensize);
      return (r_val);
      }

    else if (++r_val && (!strncmp(lower, "terminal", MAX(strlen(lower), 4))))
      { /* 2.0: the EZScoring window handles TERMinal itself; here there is no window */
      (void)printf("TERMinal moves the command field of the EZScoring window; it has no effect here.\n");
      return (r_val);
      } /* terminal */

    else if (++r_val && (!strncmp(lower, "credits", MAX(strlen(lower), 4))))
      {
      credits();
      background();
      return (r_val);
      } /* credits */

    else if (++r_val && (!strncmp(lower, "maximum", MAX(strlen(lower), 3))))
      {
      ez.paged_count = 0;
      if (!tprintf("Length of meet info = %d\n", (int)strlen(ez.meet_title)))
        return (r_val);
      if (!tprintf( "Length of host info = %d\n", (int)strlen(ez.host_location)))
        return (r_val);
      if (!tprintf( "Length of longest competitor name = %d\n", ez.full_name_len))
        return (r_val);
      if (!tprintf( "Length of longest team name = %d\n", ez.team_len))
        return (r_val);

      max_len = 9 + ((ez.team_len > ez.full_name_len) ? ez.team_len : ez.full_name_len) + 2;
      for (i = 0; i <= ez.eventcount; i++)
        {
        if (!tprintf( "Length of event name %d = %d\n", i + 1, ez.e_names_len[i]))
          return (r_val);
        max_len += ((ez.e_names_len[i] < 9) ? 9 : (ez.e_names_len[i] + 2));
        }
      i = 8 + 1 + ez.team_len + 2 + ez.full_name_len + 2 + 6 + ((6 + 1 + 8 + 1) * 5);
      if (!tprintf( "Length of longest final report line (single line) = %d\n", i))
        return (r_val);
      if (!tprintf( "Length of longest final report line (double line) = %d\n", max_len))
        return (r_val);
   
      max_len = 0;
      ez.udiv = ez.first_div;
      i = 0;
      j = 0;
      /*  loop through all the divisions, printing division name      */
      /*  lengths, competitor names if they are of length = full_name_len, */
      /*  and calculating the length of the longest label line        */            
      while (ISdiv(ez.udiv))
        {
        i++;
        if (!tprintf( "Length of division name %d = %d\n", i, (int)strlen(ez.udiv->td_name)))
          return (r_val);
        ez.ucomp = ez.udiv->first_member;
        while (IScomp(ez.ucomp))
          {
          j++;
          if (strlen(ez.ucomp->name) == ez.full_name_len)
            {
            if (!tprintf( "  %s of this division has one of the longest names.\n", ez.ucomp->name))
              return (r_val);
            }
          k = strlen(ez.ucomp->name) + strlen(ez.ucomp->team_info->td_name) + 4;
          if (k > max_len)
            {
            max_len = k;
            (void)ez_strcpy(ez.final_print, ez.ucomp->name);
            (void)ez_strcat(ez.final_print, " of ");
            (void)ez_strcat(ez.final_print, ez.ucomp->team_info->td_name);
            }
          ez.ucomp = ez.ucomp->next_div;
          }
        ez.udiv = ez.udiv->td_next;
        }
      if (!tprintf( "Length of longest label line (comp name + team name) = %d\n", max_len))
        return (r_val);
      (void)ez_strcpy(ez.outmsg, "  ");
      (void)ez_strcat(ez.outmsg, ez.final_print);
      if (!tprintf("%s\n", ez.outmsg))
        return (r_val);
      if (!tprintf( "There are a total of %d competitors in the meet.\n", j))
        return (r_val);
      return (r_val);
      } /* max */

    else if (++r_val && (!strncmp(lower, "export", MAX(strlen(lower), 3))))
      {
      { /* 2.0: EXPort -text [-NOSCores] [-NOSEtup] <file> writes plain editable meet text; */
      /* EXPort -template [file] writes or shows the setup a template holds             */
      int   text = 0, noscores = 0, nosetup = 0, bad = 0, tmpl = 0;
      char  name[ILEN];
      name[0] = '\0';
      while (gettoken(line, ez.token, &j, 0))
        {
        (void)ez_strcpy(ez.utoken, ez.token);
        (void)lowercase(ez.utoken);
        if (ez.utoken[0] != '-')
          (void)ez_strcpy(name, ez.token);
        else if (strlen(ez.utoken) >= 4 && !strncmp(ez.utoken, "-template", strlen(ez.utoken)))
          tmpl = 1;
        else if (strlen(ez.utoken) >= 2 && !strncmp(ez.utoken, "-text", strlen(ez.utoken)))
          text = 1;
        else if (strlen(ez.utoken) >= 5 && !strncmp(ez.utoken, "-noscores", strlen(ez.utoken)))
          noscores = 1;
        else if (strlen(ez.utoken) >= 5 && !strncmp(ez.utoken, "-nosetup", strlen(ez.utoken)))
          nosetup = 1;
        else
          { (void)eprintf("Unknown option '%s'.\n", ez.token); bad = 1; }
        }
      if (bad)
        return (r_val);
      if (tmpl)
        { /* 2.0: EXPort -template [file]: the setup a template holds, to a file or the screen */
        if (text || noscores || nosetup)
          {
          (void)eprintf("-template stands alone (no -text, -NOSCores or -NOSEtup).\n");
          return (r_val);
          }
        if (name[0] && !check_overwrite(name))
          return (r_val);
        (void)export_template((name[0]) ? name : (char *) NULL);
        return (r_val);
        }
      if ((noscores || nosetup) && !text)
        {
        (void)eprintf("-NOSCores and -NOSEtup go with -text.\n");
        return (r_val);
        }
      if (!name[0])
        {
        (void)eprintf("File name required.\n"); 
        if (ez.autohelp)
          (void)send_help("export");
        return(r_val);
        }
      if (!check_overwrite(name))
        return(r_val);
      if (text)
        {
        if (export_meet_text(name, !nosetup, !noscores))
          (void)printf("Meet text written to %s%s%s.\n", name, nosetup ? " (no setup)" : "",
                       noscores ? " (no scores)" : "");
        return (r_val);
        }
      (void)ez_strcpy(ez.token, name);
      }
      if ((data = fopen(ez.token, "w")) == NULL)
        return(r_val);
      (void)fprintf(data, "%s\n", ez.meet_title); 
      (void)fprintf(data, "@ %s\n", ez.host_location); 

      (void)fprintf(data, "CUSTOM #\tName\tComp #\tDivision\tTeam"); 
      for (i = 0; i <= ez.eventcount; i++)
        {
        (void)fprintf(data, "\t%s", ez.e_names[i]);
        }
      (void)fprintf(data, "\n");
         
      ez.udiv = ez.first_div;
      while (ISdiv(ez.udiv))
        {
        ez.ucomp = ez.udiv->first_member;
        while (IScomp(ez.ucomp))
          {
          (void)fprintf(data, "%s\t%s\t%03d\t%s\t%s", 
                  ez.ucomp->customno,
                  ez.ucomp->name,
                  ez.ucomp->comp_number,
                  ez.udiv->td_name,
                  ez.ucomp->team_info->td_name);
          for (i = 0; i <= ez.eventcount; i++)
            {
            (void)fprintf(data, "\t%6.3f", DSCORE(ez.ucomp,i));
            }
          (void)fprintf(data, "\n");
          ez.ucomp = ez.ucomp->next_div;
          }
        ez.udiv = ez.udiv->td_next;
        }
      (void)fclose(data);
      return(r_val);
      } /* export */
    else if (++r_val && (!strncmp(lower, "verify", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, ez.utoken, &j, 0))
        {
        (void)lowercase(ez.utoken);
        if (!strncmp(ez.utoken, "-initialize", MAX(strlen(ez.utoken), 2)))
          {
          ez.ucomp = ez.first_comp;
          while (IScomp(ez.ucomp))
            {
            ez.ucomp->last_event = 0;
            ez.ucomp = ez.ucomp->next_comp;
            }
          }
        else
          (void)eprintf("Invalid parameter in '%s'\n", ez.utoken); 
        }
      else
        {
        for ( j = 0; j < ez.eventcount; j++)
          {
          if (!tprintf("\n%s %s Number  Event: %s\n", "competitor", sp1(ez.full_name_len - 10 + 1), ez.e_names[j]))
            return (r_val);
          ez.uteam = ez.first_team;
          while (ISteam(ez.uteam))
            {
            ez.ucomp = ez.uteam->first_member;
            while (IScomp(ez.ucomp))
              {
              if ((ez.ucomp->last_event == ( j + 1)) && (C_VISIBLE(ez.ucomp)))
                if (!tprintf(" %s %s  %03d         %6.3lf\n", ez.ucomp->name, 
                  sp1(ez.full_name_len - (strlen(ez.ucomp->name)) + 1), 
                  ez.ucomp->comp_number, 
                  CSCORE(ez.ucomp,j)))
                  return (r_val);
              ez.ucomp = ez.ucomp->next_team;
              }
            ez.uteam = ez.uteam->td_next;
            }
          }
        }
      return(r_val);
      } /* verify */
    else if (++r_val && (!strncmp(lower, "read", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.utoken, &j, 0))
        (void) process_file(ez.utoken);
      else
        (void)eprintf("File name required.\n"); 
      return (r_val);
      } /* read */
    else if (++r_val && (!strncmp(lower, "manual", MAX(strlen(lower), 3))))
      {
      /* printf("Debug1: %s\n ", line); */
      tvar = 0;
      while (gettoken(line, ez.utoken, &j, 0))
        {
        (void)capture_sub(ez.utoken, &i, &k);
        if (!i) 
          {
          (void)eprintf("Invalid request in '%s'. (ignored)", ez.utoken);
          break;
          }
        SETudiv(i,k);
        if (ISdiv(ez.udiv) && ez.udiv->td_mark)
          {   
          (void)tprintf("\n"); 
          if (!tvar)
            (void)tprintf("   %s\n   %s\n", ez.meet_title, ez.host_location); 
          tvar++;
          (void)tprintf("   EZScoring: Division: [%d.%d] %s\n", ez.udiv->td_number, ez.udiv->td_subnumber, ez.udiv->td_name);
          (void)tprintf("||=%s===+======+", repeat(ez.full_name_len, '=') ); 
          for ( l = 0; l < ez.eventcount; l++)
            (void)tprintf("=%s=+", repeat(strlen(ez.e_names[l]), '=') );
          (void)tprintf("============|\n"); /* all around */

          (void)tprintf("|| Competitor %s  | #### |", sp1(ez.full_name_len - strlen("Competitor"))); 
          for ( l = 0; l < ez.eventcount; l++)
             (void)tprintf(" %s |", ez.e_names[l]);
          (void)tprintf(" All Around |\n");

          (void)tprintf("||=%s===+======+", repeat(ez.full_name_len, '=') ); 
          for ( l = 0; l < ez.eventcount; l++)
            (void)tprintf("=%s=+", repeat(strlen(ez.e_names[l]), '=') );
          (void)tprintf("============|\n"); /* all around */
          ez.paged_count = 0; /* suppress stopping. (send it to a file if ya wanna look at it ) */

          ez.ucomp = ez.udiv->first_member;
          while (IScomp(ez.ucomp))
            {
            if (C_VISIBLE(ez.ucomp))
              {
              (void)tprintf("|| %s %s |  %03d |", ez.ucomp->name, 
                  sp1(ez.full_name_len - (strlen(ez.ucomp->name)) + 1), 
                  ez.ucomp->comp_number);
              for ( l = 0; l < ez.eventcount; l++)
                (void)tprintf(" %s |", sp2(strlen(ez.e_names[l])) );
              (void)tprintf("            |\n"); /* all around */
              ez.paged_count = 0; /* suppress stopping. (send it to a file if ya wanna look at it ) */
              (void)tprintf("||-%s---+------+", repeat(ez.full_name_len, '-') ); 
              for ( l = 0; l < ez.eventcount; l++)
                (void)tprintf("-%s-+", repeat(strlen(ez.e_names[l]), '-') );
              (void)tprintf("------------|\n"); /* all around */
              ez.paged_count = 0; /* suppress stopping. (send it to a file if ya wanna look at it ) */
              }
            ez.ucomp = ez.ucomp->next_div;
            }
          }
        else
          (void)eprintf("Invalid request in '%s'. (ignored)", ez.utoken);
        }
      if (!tvar)
        {
        j = 0;
        (void)ez_strcpy_n(line, TLEN, "manual \0");
        ez.udiv = ez.first_div;
        while (ISdiv(ez.udiv))
          {
          if (ez.udiv->td_mark) 
            {
            tvar++;
            (void)ez_sprintf(ez.utoken, "%d.%d ", ez.udiv->td_number, ez.udiv->td_subnumber);
            (void)ez_strcat_n(line, TLEN, ez.utoken);
            }
          ez.udiv = ez.udiv->td_next;
          }
        if (tvar)
          return(process_keyword(line));
        }
      return (r_val);
      } /* manual */
    else if (++r_val && (!strncmp(lower, "hide", MAX(strlen(lower), 3)) ||
                         !strncmp(lower, "unhide", MAX(strlen(lower), 3))))
      { /* 2.0: HIDe and UNHIDe replace the VISible toggle */
      vis_want = (lower[0] == 'u');
      k = j;
      if (gettoken(line, ez.utoken, &j, 0))
        {
        (void)lowercase(ez.utoken);
        switch (*ez.utoken)
          {
        case '?':
          ez.ucomp = ez.first_comp;
          while (IScomp(ez.ucomp))
            {
            if (!C_VISIBLE(ez.ucomp))
              if (!tprintf(" %s %s  %03d (%c), team [%2d] (%c), division [%d.%d] (%c).\n",
                         ez.ucomp->name, 
                         sp1(ez.full_name_len - (strlen(ez.ucomp->name)) + 1), 
                         ez.ucomp->comp_number,    
                         (ez.ucomp->mark) ? 'v' : 'i',
                         ez.ucomp->team_info->td_number, 
                         (ez.ucomp->team_info->td_mark) ? 'v' : 'i', 
                         ez.ucomp->div_info->td_number, 
                         ez.ucomp->div_info->td_subnumber,
                         (ez.ucomp->div_info->td_mark) ? 'v' : 'i' ))
              break;
            ez.ucomp = ez.ucomp->next_comp;
            }
          break;
        case '-':
          if (!strcmp(ez.utoken, "-all"))
            { /* every team, division and competitor */
            l = vis_want;
            ez.uteam = ez.first_team;
            while ISteam(ez.uteam) 
              {
              ez.uteam->td_mark = l;
              ez.uteam = ez.uteam->td_next;
              }
            ez.udiv = ez.first_div;
            while ISdiv(ez.udiv) 
              {
              ez.udiv->td_mark = l;
              ez.udiv = ez.udiv->td_next;
              }
            ez.ucomp = ez.first_comp;
            while IScomp(ez.ucomp) 
              {
              ez.ucomp->mark = l;
              ez.ucomp = ez.ucomp->next_comp;
              }
            (void)printf("NOTE: ALL teams, divisions, and competitors are %sVISIBLE.\n", (l) ? "" : "IN");
            }
          else
            (void)eprintf("Invalid request in '%s'. (ignored)\n", ez.utoken);
          break;
        case 'd':
          l = 0;
          if (strlen(ez.utoken) != 1)
            {
            (void)eprintf("Invalid request in '%s'. (ignored)\n", ez.utoken);
            break;
            }
          while (gettoken(line, ez.utoken, &j, 0))
            {
            (void)capture_sub(ez.utoken, &i, &k);
            if (!i) 
              {
              if (strcmp(ez.utoken, "-all"))
                {
                (void)eprintf("Invalid request in '%s'. (ignored)\n", ez.utoken);
                break;
                }
              else 
                {
                ez.udiv = ez.first_div;
                while ISdiv(ez.udiv) 
                  {
                  l++;
                  (void) toggle_div_visibility(ez.udiv);
                  ez.udiv = ez.udiv->td_next;
                  }
                }
              }
            else
              {
              SETudiv(i,k);
              if (ISdiv(ez.udiv))
                (void) toggle_div_visibility(ez.udiv);
              else
                (void)eprintf("Unknown division in '%s'.\n", ez.utoken);
              l++;
              }
            }
          
          if (!l)
            {
            (void)eprintf("Division information expected and not found in '%s'.\n", line);
            if (ez.autohelp)
              (void)send_help(vis_want ? "unhide" : "hide");
            }
          break;
        case 't':
          l = 0;
          if (strlen(ez.utoken) != 1)
            {
            (void)eprintf("Invalid request in '%s'. (ignored)\n", ez.utoken);
            break;
            }
          while (gettoken(line, ez.utoken, &j, 0))
            {
            (void)capture_sub(ez.utoken, &i, &k);
            if (!i) 
              {
              if (strcmp(ez.utoken, "-all"))
                {
                (void)eprintf("Invalid request in '%s'. (ignored)\n", ez.utoken);
                break;
                }
              else 
                {
                ez.uteam = ez.first_team;
                while ISteam(ez.uteam) 
                  {
                  l++;
                  (void) toggle_team_visibility(ez.uteam);
                  ez.uteam = ez.uteam->td_next;
                  }
                }
              }
            else
              {              
              SETuteam(i,k);
              if (ISdiv(ez.uteam))
                (void) toggle_team_visibility(ez.uteam);
              else
                (void)eprintf("Unknown team in '%s'.\n", ez.utoken);
              l++;
              }
            }
          if (!l)
            {
            (void)eprintf("Team information expected and not found in '%s'.\n", line);
            if (ez.autohelp)
              (void)send_help(vis_want ? "unhide" : "hide");
            }
          break;
        default:
          j = k; /* reset j to previous value so we can scan neatly */
          while (gettoken(line, ez.utoken, &j, 0))
            {
            (void)lowercase(ez.utoken);
            i = atoi(ez.utoken);
            SETucomp(i);
            if (IScomp(ez.ucomp))
              (void) toggle_comp_visibility(ez.ucomp);
            else
              {
              (void)eprintf("Unknown competitor in '%s'.\n", ez.utoken);
              break;
              }
            }
          break;
          } /* switch */
        }
      else
        {
        (void)eprintf("Token expected following '%s'.\n", line);
        if (ez.autohelp)
          (void)send_help(vis_want ? "unhide" : "hide");
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "move", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, ez.utoken, &j, 0))
        {
        i = atoi(ez.utoken);
        SETucomp(i);
        if (!IScomp(ez.ucomp))
          {
          (void)eprintf("Unknown competitor in '%s'.\n", ez.utoken);
          return(r_val);
          }
        else
          if (gettoken(line, ez.utoken, &j, 0))
            {
            (void)capture_sub(ez.utoken, &i, &k);
            SETudiv(i,k);
            if (ISdiv(ez.udiv) && (ez.ucomp->div_info == ez.udiv))
              {
              (void)printf("NOTE: competitor  %03d '%s' is already in division [%d.%d]; not moved.\n",
                           ez.ucomp->comp_number, ez.ucomp->name, i, k);
              return (r_val);
              }
            else if (ISdiv(ez.udiv))
              {
              /* do the deed here */
              if (add_comp(i,k, ez.ucomp->team_info->td_number, ez.ucomp->team_info->td_subnumber, ez.ucomp->name, ez.ucomp->customno, line+j))
                {
                ez.needs_to_update = 1;
                (void)printf("NOTE: competitor  %03d '%s' moved to division [%d.%d] team [%d].\n",
                             ez.ucomp->comp_number, ez.ucomp->name, i, k, ez.ucomp->team_info->td_number);
                }
              else
                {}
              }
            else
              {
              (void)eprintf("Unknown division in '%s'.\n", ez.utoken);
              return(r_val);
              }
            }
          else
            {
            (void)eprintf("Divsion info expected following '%s'.\n", line);
            if (ez.autohelp)
              (void)send_help("move");
            }
        }
      else
        {
        (void)eprintf("Competitor and division info expected following '%s'.\n", line);
        if (ez.autohelp)
          (void)send_help("move");
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "help", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.utoken, &j, 0))
        (void)send_help(ez.utoken); 
      else
        (void)send_help(ez.utoken); 
      return (r_val);
      } /* help */
    else if (++r_val && (!strncmp(lower, "nonzeros", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        non_zeros = atoi(ez.token);
        if ((non_zeros > ez.eventcount) || (non_zeros < 0))
           {
           (void)eprintf("Value must be from 0 to %d\n", ez.eventcount);
           if (ez.autohelp)
             (void)send_help("nonzeros");
           }
        else
           {
           scan_for_non_zeros(non_zeros);
           ez.needs_to_update = 1;
           }
        }
      return (r_val);
      } /* break */

    else if (++r_val && (!strncmp(lower, "labelsheet", MAX(strlen(lower), 7))))
      { /* LABELSHEet <avery#> | custom ... | offset dx dy | -test | off */
      if (!gettoken(line, ez.token, &j, 0))
        {
        avery_info();
        return (r_val);
        }
      (void)lowercase(ez.token);
      if (!strcmp(ez.token, "off"))
        {
        avery_off();
        (void)printf("NOTE: label sheets off; LABel prints text lines.\n");
        }
      else if (!strcmp(ez.token, "-test") || !strcmp(ez.token, "test"))
        (void)avery_test();
      else if (!strcmp(ez.token, "offset"))
        {
        double  dx = 0.0, dy = 0.0;
        if (gettoken(line, ez.token, &j, 0))
          dx = atof(ez.token);
        if (gettoken(line, ez.token, &j, 0))
          dy = atof(ez.token);
        avery_offset(dx, dy);
        (void)printf("NOTE: label alignment offset = %.3f in right, %.3f in down.\n", dx, dy);
        }
      else if (!strcmp(ez.token, "custom"))
        {
        double  v[8];
        int     q = 0;
        while (q < 8 && gettoken(line, ez.token, &j, 0))
          v[q++] = atof(ez.token);
        if (q == 8 && avery_custom((int) v[0], (int) v[1], v[2], v[3], v[4], v[5], v[6], v[7]))
          avery_info();
        else
          (void)eprintf("LABELSHEet custom <across> <down> <width> <height> <left> <top> <across-spacing> <down-spacing>, in inches, all on a Letter page.\n");
        }
      else if (avery_select(ez.token))
        avery_info();
      else
        {
        (void)eprintf("Unknown label sheet '%s'.\n", ez.token);
        avery_info();
        }
      return (r_val);
      } /* labelsheet */

    else if (++r_val && (!strncmp(lower, "lowscore", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, ez.token, &j, 0))
        {
        k = ez.lowscore;
        ez.lowscore = TURNONOFF(ez.token, ez.lowscore);
        if (k == ez.lowscore)
          return (r_val);               /* unchanged: nothing to report */
        }
      else
        ez.lowscore = !ez.lowscore;   /* LOWscore alone toggles */
      (void)printf("NOTE: lowscore = %s\n", (ez.lowscore) ? "on" : "off");
      return (r_val);
      } /* lowscore */

    /* I would like quit be last and it must be > 100 to exit */
    else if (++r_val && (!strncmp(lower, "quit", MAX(strlen(lower), 4))))
      {
      return(r_val + 100);
      } /* quit */
    }
  return (0);
  } /* process_keyword */
