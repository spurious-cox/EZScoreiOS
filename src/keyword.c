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

session_ptr tm   = (session_ptr) NULL;
session_ptr evnt = (session_ptr) NULL;

#include "ezscoring.ext"

/*****************************************************************************
/*            P R O C E S S _ K E Y W O R D 
/*****************************************************************************/

int biggest_team(void)
  {
  static int item;
  int whch = 0;
  int big = 0;
  for (item = 1; item <= teamcount; item++)
    if (tm[item].count > big)
      {
      big = tm[item].count;
      whch  = item;
      }
  return (whch);
  }

int smallest_event(void)
  {
  static int item;
  int whch = 0;
  int small = 1000;
  for (item = 1; item <= rotate_count; item++)
    if (evnt[item].count < small)
      {
      small = evnt[item].count;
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
  ucomp = div->first_member;
  if (div->td_mark)
    while (IScomp(ucomp))
      {
      if (!(C_VISIBLE(ucomp)))
        (void)ez_wprintf(" %03d %s is still invisible due to other invisibility.\n",
          ucomp->comp_number, ucomp->name);
      ucomp = ucomp->next_div;
    }
  return(div->td_mark);
  }
  
int toggle_team_visibility(team_ptr team)
  {
  team->td_mark = vis_want;
  (void)printf("Team '%s' [%d] is now %sVisible.\n",team->td_name,  team->td_number, (team->td_mark) ? "" : "IN");
  ucomp = team->first_member;
  if (team->td_mark)
    while (IScomp(ucomp))
      {
      if (!(C_VISIBLE(ucomp)))
        (void)ez_wprintf(" %03d %s is still invisible due to other invisibility.\n",
          ucomp->comp_number, ucomp->name);
      ucomp = ucomp->next_team;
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

  if (gettoken(line, token, &j, 0))
    {
    (void)ez_strcpy_n(lower, ILEN, token);
    (void)lowercase(lower);
    if (++r_val && (!strncmp(lower, "current", MAX(strlen(lower), 4))))
      {
      (void)printf("The current program states are:\n"); 
      (void)printf("  'autohelp'    == %s \n", (autohelp) ? "on" : "off");
      (void)printf("  'break   '    == %s\n",  (breakit)  ? "on" : "off"); 
      (void)printf("  'lowscore'    == %s\n",  (lowscore) ? "on" : "off"); 
      (void)printf("  'format'      == %s\n",
        (outputformat == TEAM) ? "team" : (outputformat == DIV) ? "division" : "original"); 
      (void)printf("  'defaultfile' == '%s'\n", update_file);
      (void)printf("  'helpfile'    == '%s'\n", help_filename);
      (void)printf("  'highscore'   == %6.3f\n", highscore);
      (void)printf("  'host'        == '%s'\n", host_location);
      (void)printf("  'labelstyle'  == label_columns=%d, label_width=%d, label_indent=%d\n", 
         label_columns, label_width, label_indent);
      (void)printf("  'labelsheet'  == %s\n", (avery_on) ? "on (LABELSHEet shows the sheet)" : "off");
      (void)printf("  'meet'        == '%s'\n", meet_title); 
      (void)printf("  'method'      == %s\n",
        (method == AMETHOD) ? "all around" :
        (method == EMETHOD) ? "event" : "modified");
      (void)printf("  'password'    == %sdefined\n", (!strlen(password)) ? "un" : "");
      (void)printf("  'print'       == %s [filename = '%s']\n", (dprint) ? "on" : "off", p_fname);
      (void)printf("  'printername' == '%s'\n", printer_name);
      (void)printf("  'rotate'      == %d\n", rotate_count);
      (void)printf("  'seed'        == %d\n", seed_value);
      (void)printf("  'screen'      == %d\n", screensize);
      (void)printf("  'setup'       == type=%d(%s), top margin=%d, lines=%d, page=%d, cols=%d, cond=%d, std=%d\n",
        sheet_feed, (sheet_feed) ? "sheet" : "tractor" , top_margin, extra_lines, page, cols, cnd_print, std_print);
      (void)printf("  'skip'        == %d\n", skip);
      (void)printf("  'update'      == %d\n", update_limit);
      (void)printf("  'alias'       == %sdefined\n", (alias_head) ? "" : "un");
      return(r_val);
      } /* current */

    else if (++r_val && (!strncmp(lower, "purge", MAX(strlen(lower), 5))))
      {
      if (needs_to_update)
        {
        (void)ez_wprintf("Scores have been altered do you want to update first?\n");
        if (continue_y_n())
          {
          if (update_output(update_file))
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
      if (gettoken(line, utoken, &j, 0))
        {
        k = atoi(utoken);
        SETucomp(k);
        if (IScomp(ucomp))
          {
          if (gettoken(line, utoken, &j, 0))
            {
            needs_to_update = 1;
            if (ucomp->customno)
              free(ucomp->customno);
            if (strlen(utoken) > MAX_CUSTOM_LEN)
              utoken[MAX_CUSTOM_LEN] = '\0';          /* truncated on the right; reports pad it */
            ucomp->customno = (char *) malloc(MAX_CUSTOM_LEN + 1);
            if (ucomp->customno)
              (void)ez_strcpy_n(ucomp->customno, MAX_CUSTOM_LEN + 1, utoken);
            else
              (void)eprintf("Unable to allocate space for altered customno.\n"); 
            }
          else
            if (autohelp)
              (void)send_help("custom");
          }
        else
          {
          (void)eprintf("Competitor %s does NOT exist.\n", utoken);
          }
        }
      else
        {
        tvar = 0;
        ucomp = first_comp;
        while IScomp(ucomp) 
          {                        
          if (!ucomp->customno[0] || !strcmp(ucomp->customno, "0"))
            {
            if (!tvar)
              {
              if (!tprintf("\n%20s  #      CUSTOM       %s\n", "Team Name", "Competitor"))
                return(r_val);
              if (!tprintf("%20s ---     ------     %s\n", "---------", "----------"))
                return(r_val);
              }
            if (!tprintf("%20s %03d [            ] %s\n", ucomp->team_info->td_name, ucomp->comp_number, ucomp->name))
              return(r_val);
            tvar++;
            }
          ucomp = ucomp->next_comp;
          }
        }
      return (r_val);
      } /* custom */

    else if (++r_val && (!strncmp(lower, "range", MAX(strlen(lower), 4))))
      {
      tvar = 0;
      udiv = first_div;
      while ISdiv(udiv) 
        {
        if (!tvar)
          {
          if (!tprintf("\n #  [   range   ] Division title\n"))
            return(r_val);
          if (!tprintf(  " -----------------------------\n"))
            return(r_val);
          }
        if (!tprintf("%d.%d [%03d - %03d] %s\n", udiv->td_number, udiv->td_subnumber, udiv->td_range[TD_BASE] + 1, 
                     (udiv->td_range[TD_BASE] + udiv->td_range[TD_LIMIT]), udiv->td_name))
          return(r_val);
        tvar++;
        udiv = udiv->td_next;
        }
      return (r_val);
      } /* range */

    else if (++r_val && (!strncmp(lower, "break", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, token, &j, 0))
        {
        k = breakit;
        breakit = TURNONOFF(token, breakit);
        if (k == breakit)
          return (r_val);               /* unchanged: nothing to report */
        }
      else
        breakit = !breakit;     /* BREak alone toggles */
      (void)printf("NOTE: break    = %s\n", (breakit) ? "on" : "off"); 
      return (r_val);
      } /* break */

    else if (++r_val && (!strncmp(lower, "update", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        k = atoi(token);
        update_limit = (k) ? k : update_limit;
        }
      (void)printf("NOTE: update = %d\n", update_limit); 
      return (r_val);
      } /* update */

    else if (++r_val && (!strncmp(lower, "autohelp", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        autohelp = TURNONOFF(token, autohelp);
      else
        autohelp = !autohelp;   /* AUTOhelp alone toggles */
      (void)printf("NOTE: autohelp = %s\n", (autohelp) ? "on" : "off"); 
      return (r_val);
      } /* autohelp */

    else if (++r_val && (!strncmp(lower, "password", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        (void)ez_strcpy(password, token);
      (void)printf("NOTE:  password == %sdefined\n", (!strlen(password)) ? "un" : "");
      return (r_val);
      } /* password */

    else if (++r_val && (!strncmp(lower, "method", MAX(strlen(lower), 4))))
      {
      int  method_given = 0;
      if (gettoken(line, token, &j, 0))
        {
        int  old_method = method, old_count = team_scores_count;
        method_given = 1;
        k = atoi(token);
        method = (k == AMETHOD) ? AMETHOD : 
          (k == EMETHOD) ? EMETHOD :
          (k == MMETHOD) ? MMETHOD : method;
        if (gettoken(line, token, &j, 0))
          team_scores_count = atoi(token);
        if ((method == old_method) && (team_scores_count == old_count))
          return (r_val);               /* unchanged: nothing to report */
        needs_to_update = 1;
        }
      (void)printf("NOTE: Team scoring is based on the %s method.\n", 
        (method == AMETHOD) ? "all around" :
        (method == EMETHOD) ? "event" : "modified");
      switch ( method )
        {
      case AMETHOD:
        (void)printf("      [The top %d all around scores contribute.]\n",
          team_scores_count);
        break;
      case EMETHOD:
        (void)printf("      [The top %d event scores contribute.]\n",
          team_scores_count);
        break;
      case MMETHOD:
        (void)printf("      [The top %d event scores of the top %d all around scorers contribute.]\n",
          team_scores_count, team_scores_count + 1);
        break;
        }
      if (!method_given)
        (void)printf("      Enter 'help method' for the available methods and details.\n");
      return (r_val);
      } /* method */
    else if (++r_val && (!strncmp(lower, "coach", MAX(strlen(lower), 4))))
      {
      team_by_division = 1;             /* 2.0: the coach report is listed by division */
      team_div_aa = 1;                  /* ... then by all around (or the event named) */
      all = k = 0;
      (void)ez_strcpy(utoken, "\0");
      (void)compute_team_scores(0);     /* 2.0: the team score in the header must not be 0.000 */
      if (gettoken(line, token, &j, 0))
        {
        (void)lowercase(token);
        if (!strcmp(token, "-all"))
          { /* 2.0: COACh -all = every team, every event */
          team_ptr  ct = first_team;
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
        (void) capture_sub( token, &xteam, &xtsub);
        if (gettoken(line, token, &j, 0))
          {
          (void)lowercase(token);
          if (!strcmp(token, "-all"))
            all++;
          else
            k = atoi(token);
          if ((k <= eventcount) || all)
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
        team_ptr  ct = first_team;      /* 2.0: every team, by division then all around */
        team_div_aa = 1;
        while (ISteam(ct))
          {
          compute_team_score(ct, 0);
          if (!sort_team(ct->td_number, 0, 0, 1, 0))
            break;
          ct = ct->td_next;
          }
        team_div_aa = 0;
        }
      return (r_val);
      } /* coach */
    else if (++r_val && (!strncmp(lower, "alias", MAX(strlen(lower), 5))))
      {
      if (!alias_set(line + j))
        {
        alias = alias_head;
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
      while (gettoken(line, token, &j, 0))
        {
        if (!unalias(token))
          (void)eprintf("%s is not an alias.\n", token); 
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "award", MAX(strlen(lower), 5))))
      {
      if (gettoken(line, token, &j, 0))
        { 
        loc = subloc = 0;
        (void)capture_sub(token, &loc, &subloc);
        if ((loc) &&
            (gettoken(line, utoken, &j, 0) && (plc = atoi(utoken))))
          {
          tevent = 0;
          if (gettoken(line, token, &j, 0))
            { 
            tevent = atoi(token);
            if (!((tevent > 0) && (tevent <= eventcount + 1)))
              {
              (void)eprintf("Invalid event: %s\n", token); 
              if (autohelp)
                (void)send_help("award");
              return(r_val);
              }
            }
          }
        else
          {
          (void)eprintf("Number of places to print for division awards is required.\n");
          if (autohelp)
            (void)send_help("award");
          return (r_val);
          }
        paged_count = 0;
        SETudn(loc, subloc);
        if (!ISdiv(dname))
          {
          (void)eprintf("Requested division [%d.%d] is not defined.\n", loc, subloc) ;
          return (r_val);
          }
        if (tevent)
          {
          if (!open_printer(printer_name))
            return (r_val);
          if (print_award(loc, subloc, plc, tevent, 1))
            skip = 0;
          (void)open_printer((char *) NULL);
          }
        else 
          {
          if (!open_printer(printer_name))
            return (r_val);
          if (print_awards(loc, subloc, plc))
            skip = 0;
          (void)open_printer((char *) NULL);
          }
        }
      else
        {
        (void)eprintf("Valid division and # of places required.\n");
        if (autohelp)
          (void)send_help("award");
        }
      return (r_val);
      } /* award */
    else if (++r_val && (!strncmp(lower, "labelstyle", MAX(strlen(lower), 10))))
      {
      if (gettoken(line, token, &j, 0))
        {
        k = atoi(token);
        if (k)
          label_columns = k;
        if (gettoken(line, token, &j, 0))
          {
          k = atoi(token);
          if (k)
            label_width = k;
          if (gettoken(line, token, &j, 0))
            {
            k = atoi(token);
            if (k)
              label_indent = k;
            }
          }
        }
      (void)printf("NOTE: label columns = %d, label width = %d, label indent = %d\n", label_columns, label_width, label_indent ); 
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
      if (gettoken(line, token, &j, 0))
        {
        if (!strcmp(token, "-list") || !strcmp(token, "?"))
          {
          cups_list();
          return (r_val);
          }
        if (strlen(token) > TLEN)
          (void)eprintf("Requested filename is too long. (limit = %d) characters.\n", TLEN);
        else if (strcmp(token, "printer") && strcmp(token, "lpr") && cups_resolve(token, queue, 1))
          { /* 2.0: a system print queue, spelled loosely */
          (void)ez_strcpy(printer_name, queue);
          save_printer_name();
          (void)printf("NOTE: printername = %s (system print queue; remembered)\n", printer_name);
          return (r_val);
          }
        else
          {
          (void)ez_strcpy(printer_name, token);
          save_printer_name();
          }
        }
      if (!strcmp(printer_name, ""))
        ez_strcpy(printer_name, DEFAULT_PRINTER_NAME);
      (void)printf("NOTE: printername = %s\n", printer_name ); 
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "label", MAX(strlen(lower), 5))))
      {
      if (gettoken(line, token, &j, 0))
        { 
        loc = subloc = 0;
        (void)capture_sub(token, &loc, &subloc);
        if ((loc) && (gettoken(line, utoken, &j, 0) && (plc = atoi(utoken))))
          {
          tevent = 0;
          if (gettoken(line, token, &j, 0))
            { 
            tevent = atoi(token);
            if (!((tevent > 0) && (tevent <= eventcount + 1)))
              {
              (void)eprintf("Invalid event: %s\n", token); 
              if (autohelp)
                (void)send_help("label");
              return(r_val);
              }
            }
          }
        else
          {
          (void)eprintf("Number of places to print for division labels is required.\n");
          if (autohelp)
            (void)send_help("label");
          return (r_val);
          }
        SETudn(loc, subloc);
        if (!ISdiv(dname))
          {
          (void)eprintf("Requested division [%d.%d] is not defined.\n", loc, subloc) ;
          return (r_val);
          }
        if (!avery_on && !open_printer(printer_name))
          return (r_val);
        if (!sheet_feed && !avery_on)
          {
          (void)printf("Align printer press enter key\n");
          if (!continue_y_n())
            return (r_val);
          }
        labels_printed = 0;
        if (tevent)
          {
          if (print_label_column(loc, subloc, plc, tevent))
            skip = 0;
          }
        else if (print_labels(loc, subloc, plc))
          skip = 0;
        if (avery_on)
          (void)avery_flush();
        else
          (void)open_printer((char *) NULL);
        }
      else
        {
        (void)eprintf("Valid division and # of places required.\n");
        if (autohelp)
          (void)send_help("label");
        }
      return (r_val);
      } /* label */ 
    else if (++r_val && (!strncmp(lower, "alabel", MAX(strlen(lower), 6))))
      {
      if (gettoken(line, token, &j, 0))
        {
        SETucomp(atoi(token));
        if (IScomp(ucomp))
          {
          tcomp = ucomp;
          tevent = 0;
          if (gettoken(line, token, &j, 0))
            { 
            tevent = atoi(token);
            if (!((tevent > 0) && (tevent <= eventcount + 1)))
              {
              (void)eprintf("Invalid event: %s\n", token); 
              if (autohelp)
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
          (void)eprintf("Invalid competitor: %s\n", token); 
          if (autohelp)
            (void)send_help("alabel");
          return(r_val);
          }
        labels_printed = 0;
        if (!avery_on && !open_printer(printer_name))
          return (r_val);
        if (!sheet_feed && !avery_on)
          {
          (void)printf("Align printer press enter key\n");
          if (!continue_y_n())
            return (r_val);
          }
        if (tevent)
          {
          if (print_label(tcomp->div_info->td_number, tcomp->div_info->td_subnumber, 1, tevent))
            skip = 0;
          }
        else 
          {
          for ( j = 1; j <= eventcount + 1; j++)
            if (print_label(tcomp->div_info->td_number, tcomp->div_info->td_subnumber, 1, j))
              skip = 0;
          }
        if (avery_on)
          (void)avery_flush();
        else
          (void)open_printer((char *) NULL);
        }
      else
        {
        (void)eprintf("Valid competitor [and optional event] required.\n");
        if (autohelp)
          (void)send_help("alabel");
        }
      return (r_val);
      } /* alabel */ 

    else if (++r_val && (!strncmp(lower, "host", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (host_location && !strcmp(host_location, token))
          return (r_val);               /* unchanged: nothing to report */
        needs_to_update = 1;
        if (host_location)
          free(host_location);
        host_location = (char *) malloc((strlen(token) + 1));
        if (host_location)
          (void)ez_strcpy_fit(host_location, token);
        else
          (void)eprintf("Unable to allocate space for host location.\n"); 
        }
      (void)printf("NOTE: host / location = '%s'\n", host_location); 
      return (r_val);
      } /* host */

    else if (++r_val && (!strncmp(lower, "meet", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (meet_title && !strcmp(meet_title, token))
          return (r_val);               /* unchanged: nothing to report */
        needs_to_update = 1;
        if (meet_title)
          free(meet_title);
        meet_title = (char *) malloc((strlen(token) + 1));
        if (meet_title)
          (void)ez_strcpy_fit(meet_title, token);
        else
          (void)eprintf("Unable to allocate space for meet title.\n"); 
        }
      (void)printf("NOTE: meet title = '%s'\n", meet_title);
      return (r_val);
      } /* meet */

    else if (++r_val && (!strncmp(lower, "highscore", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (highscore == (double) atof(token))
          return (r_val);               /* unchanged: nothing to report */
        highscore = (double) atof(token);
        needs_to_update = 1;
        }
      (void)printf("NOTE: highscore = '%f'\n", highscore);
      return (r_val);
      } /* highscore */
    else if (++r_val && (!strncmp(lower, "helpfile", MAX(strlen(lower), 5))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (help_filename)
          {
          (void)clearhelp();
          free(help_filename);
          }
        help_filename = (char *) malloc((strlen(token) + 1));
        if (help_filename)
          (void)ez_strcpy_fit(help_filename, token);
        else
          (void)eprintf("Unable to allocate space for help file name.\n"); 
        }
      (void)printf("NOTE: helpfile = '%s'\n", help_filename);
      return (r_val);
      } /* helpfile */
    else if (++r_val && (!strncmp(lower, "defaultfile", MAX(strlen(lower), 7))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (update_file)
          free(update_file);
        update_file = (char *) malloc((strlen(token) + 1));
        if (update_file)
          (void)ez_strcpy_fit(update_file, token);
        else
          (void)eprintf("Unable to allocate space for default update file name.\n"); 
        }
      (void)printf("NOTE: default update file = '%s'\n", update_file);
      return (r_val);
      } /* defaultfile */
    else if (++r_val && (!strncmp(lower, "format", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        j = atoi(token);
        outputformat = (j == TEAM) ? TEAM : (j == DIV) ? DIV : ORIG;
        }
      (void)printf("NOTE: output format == %s\n", 
        (outputformat == DIV) ? "list by division" : (outputformat == TEAM) ? "list by team" : "list as in  original"); 
      return (r_val);
      } /* format */

    else if (++r_val && (!strncmp(lower, "print", MAX(strlen(lower), 3))))
      {
      { /* PRInt alone toggles; PRInt on|off [file] sets */
      int havearg = gettoken(line, token, &j, 0);
      k = (havearg) ? TURNONOFF(token, dprint) : (dprint ? 0 : 1);
      if (k == 0 || k == 1)
        {
        dprint = k;
        if (dprint)
          {
          if (havearg && gettoken(line, token, &j, 0))
            {
            if (!open_printer(token))
              return(r_val);
            }
          else
            (void)open_printer(printer_name);
          }
        else
          (void)open_printer((char *) NULL);
        }
      }
      (void)printf(" print == %s (filename = '%s')\n", (dprint) ? "on" : "off", p_fname); 
      return (r_val);
      } /* print */

    else if (++r_val && (!strncmp(lower, "fopen", MAX(strlen(lower), 3))))
      { /* 2.0: FOPen <filename> echoes output to a file (the printer is PRInt) */
      char  qn[96];
      extern int open_append;
      int   app = 0, havename;
      havename = gettoken(line, token, &j, 0);
      if (havename && strlen(token) >= 4 && !strncasecmp(token, "-append", strlen(token)))
        {
        app = 1;
        havename = gettoken(line, token, &j, 0);
        }
      if (!havename)
        {
        (void)eprintf("File name required.\n");
        if (autohelp)
          (void)send_help("fopen");
        return (r_val);
        }
      if (!strcmp(token, "printer") || !strcmp(token, "lpr") ||
          (cups_resolve(token, qn, 0) && !strcmp(qn, token)))
        {
        (void)eprintf("'%s' is a printer; use PRInt on to print.  FOPen writes a file.\n", token);
        return (r_val);
        }
      open_append = app;
      k = open_printer(token);
      open_append = 0;
      if (!k)
        return (r_val);
      dprint = 1;
      (void)printf(" file output == on (filename = '%s'); FCLose closes it.\n", p_fname);
      return (r_val);
      } /* fopen */
     
    else if (++r_val && (!strncmp(lower, "fclose", MAX(strlen(lower), 3))))
      { /* 2.0: FCLose closes the file FOPen opened */
      if (printer_is_job())
        (void)printf("Output is going to the printer; PRInt off ends the job.\n");
      else if (!p_fname[0])
        (void)printf("No print file is open.\n");
      else
        {
        dprint = 0;
        (void)open_printer((char *) NULL);
        }
      return (r_val);
      } /* fclose */

    else if (++r_val && (!strncmp(lower, "seed", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (seed_value == atoi(token))
          return (r_val);               /* unchanged: nothing to report */
        seed_value = atoi(token);
        needs_to_update = 1;
        }
      seed_value = (seed_value <= 0) ? eventcount : seed_value ;
      (void)printf("NOTE: seed == %d\n", seed_value); 
      return (r_val);
      } /* seed */

    else if (++r_val && (!strncmp(lower, "rotate", MAX(strlen(lower), 6))))
      {
      if (gettoken(line, token, &j, 0))
        {
        if (rotate_count == atoi(token))
          return (r_val);               /* unchanged: nothing to report */
        rotate_count = atoi(token);
        needs_to_update = 1;
        }
      rotate_count = (rotate_count <= 0) ? eventcount : rotate_count ;
      (void)printf("NOTE: rotate == %d\n", rotate_count); 
      return (r_val);
      } /* rotate */

    else if (++r_val && (!strncmp(lower, "final", MAX(strlen(lower), 5))))
      {
      line_report = ONELINE;
      if (!p_fname[0])
        (void)open_printer((char *) NULL);
      (void)ez_strcpy(final_print, printer_name);
      if (gettoken(line, token, &j, 0))
        {
        if ((!strcmp("-0", token)) || (!strcmp("-1", token)) || (!strcmp("-2", token)) || (!strcmp("-3", token)) || (!strcmp("-4", token)))
          {
          line_report = (int) -(atoi(token));
          if (gettoken(line, token, &j, 0))
            (void)ez_strcpy(final_print, token);
          }
        else
          (void)ez_strcpy(final_print, token);
        (void)printf("Generating %d line report to %s\n", line_report , final_print);
        } 
      if (! print_final(final_print, line_report))  
        (void)eprintf("Division information was NOT successfully written.\n");
      return (r_val);
      } /* final */

    else if (++r_val && (!strncmp(lower, "skip", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, token, &j, 0))
        skip = atoi(token);
      (void)printf("NOTE: skip == %d\n", skip);
      return (r_val);
      } /* skip */

    else if (++r_val && (!strncmp(lower, "roster", MAX(strlen(lower), 3))))
      {
      { /* ROSter [-COLumns n] [-TOGether] [file] */
      int    rcols = 0, rtog = 0;
      char  *rfile = (char *) NULL;
      static char rname[ILEN];
      while (gettoken(line, token, &j, 0))
        {
        (void)ez_strcpy(utoken, token);
        (void)lowercase(utoken);
        if (!strncmp(utoken, "-columns", MAX(strlen(utoken), 4)))
          {
          if (gettoken(line, token, &j, 0) && atoi(token) > 0 && atoi(token) <= 8)
            rcols = atoi(token);
          else
            {
            (void)eprintf("-COLumns needs a number from 1 to 8.\n");
            return (r_val);
            }
          }
        else if (!strncmp(utoken, "-together", MAX(strlen(utoken), 4)))
          rtog = 1;
        else
          {
          (void)ez_strcpy(rname, token);
          rfile = rname;
          }
        }
      (void)print_roster(rfile, rcols, rtog);
      return (r_val);
      }
      } /* roster */

    else if (++r_val && (!strncmp(lower, "setup", MAX(strlen(lower), 3))))
      {  
      if (gettoken(line, token, &j, 0))
        {
        sheet_feed = atoi(token);
        if (gettoken(line, token, &j, 0))
          top_margin = atoi(token);
        if (gettoken(line, token, &j, 0))
          extra_lines = atoi(token);
        if (gettoken(line, token, &j, 0))
          page = atoi(token);
        if (gettoken(line, token, &j, 0))
          cols = atoi(token);
        if (gettoken(line, token, &j, 0))
          cnd_print = atoi(token);
        if (gettoken(line, token, &j, 0))
          std_print = atoi(token);
        }
      (void)printf("NOTE: type=%d, top margin=%d, lines=%d, page=%d, cols=%d, cond=%d, std=%d\n",
         sheet_feed, top_margin, extra_lines, page, cols, cnd_print, std_print);
      return (r_val);
      } /* setup */

    else if (++r_val && (!strncmp(lower, "information", MAX(strlen(lower), 4))))
      {
      if (teamcount && divcount && eventcount)
        {
        localdivs = all = 0;
        if (team_info)
          free(team_info);
        if (divno)
          free(divno);
        if (!(divno = (char*) calloc( 8 * sizeof(char), divcount + 1)))
          {
          (void)eprintf("Unable to allocate space for information completion.\n"); 
          return(r_val);
          }
        if (!(team_info = (int *) calloc( (teamcount+2) * (divcount+1), (size_t) sizeof(int))))
          {
          (void)eprintf("Unable to allocate space for information completion.\n"); 
          return(r_val);
          }
        tvar = 0;
        while (gettoken( line, token, &j, 0 ))
          {
          if (!strcmp(token,"-all"))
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
            (void)capture_sub(token, &i, &k);
          udiv = first_div;
          while (ISdiv(udiv))
            {
            if (all)
              {
              i = udiv->td_number;
              k = udiv->td_subnumber;
              }
            if ((udiv->td_number == i) && (udiv->td_subnumber == k))
              {
              localdivs++;
              (void)ez_sprintf_n(divno + localdivs*8, 8, "[%d.%d]:", i, k);
              tvar += udiv->td_members;
              (team_info[(localdivs*(teamcount+1))+teamcount+1]) = udiv->td_members;
              ucomp = udiv->first_member;
              while (IScomp(ucomp))
                {
                /* increment the division team counter */
                (team_info[localdivs*(teamcount+1)+ucomp->team_info->td_number])++ ;
                /* increment the total team counter */
                (team_info[ucomp->team_info->td_number])++ ;
                ucomp = ucomp->next_div;
                }
              }
            udiv = udiv->td_next;
            }
          }
        if (localdivs)
          {
          if (!tprintf("\nInformation: A total of %d competitors per your request.\n", tvar))
            return(r_val);
          rotate_count = (rotate_count <= 0) ? eventcount : rotate_count;
          i = (int) tvar / rotate_count;
          k = (int) tvar % rotate_count;
          if (!tprintf("%s estimate: %d competitors per event with %d extras%s\n",PGM, i, k, (k) ? "" : "."))
            return(r_val);
          if (k)
            {
            if (!tprintf("  or %d rotation(s) with %d members and %d with %d members.\n",
                         k, i+1, (rotate_count-k), i))
              return(r_val);
            }
          (void)ez_sprintf(outmsg, "Team : "); 
          uteam = first_team;
          while (ISteam(uteam))
            {
            (void) ez_sprintf(token, " %2d", uteam->td_number );
            (void)ez_strcat(outmsg, token);
            uteam = uteam->td_next;
            } 

          if (!tprintf("%s\n", outmsg))
            return(r_val);
  
          outmsg[0] = '\0';
          for (l = 1; l <= teamcount; l++)   
            {
            (void) ez_sprintf(token, "---%s", (l == teamcount) ? "--------+\0" : "\0" );
            (void)ez_strcat(outmsg, token);
            }
          if (!tprintf("%s\n", outmsg))
            return(r_val);

          for (k = 1; k <= localdivs; k++)
            {
            outmsg[0] = '\0';
            (void)ez_sprintf(token, "%-7s", divno + (k * 8)); 
            (void)ez_strcat(outmsg, token);
            for (l = 1; l <= teamcount; l++)
              {
              (void) ez_sprintf(token," %2d", (team_info[k*(teamcount+1)+l]));
              (void)ez_strcat(outmsg, token);
              }
            (void)ez_sprintf(token," | : %2d", team_info[k*(teamcount+1)+l]); 
            (void)ez_strcat(outmsg, token);
            if (!tprintf("%s\n", outmsg))
              return(r_val);
            }

          outmsg[0] = '\0';
          for (l = 1; l <= teamcount; l++)   
            {
            (void) ez_sprintf(token, "---%s", (l == teamcount) ? "--------+\0" : "\0" );
            (void)ez_strcat(outmsg, token);
            }
          if (!tprintf("%s\n", outmsg))
            return(r_val);

          (void)ez_sprintf(outmsg,"Total: "); 
          for (l = 1; l <= teamcount; l++)   
            {
            (void) ez_sprintf(token," %2d%s", team_info[l], (l == teamcount) ? "\0" : "\0" );
            (void)ez_strcat(outmsg, token);
            }
          if (!tprintf("%s\n", outmsg))
            return(r_val);
          }
        else
          if (divcount && teamcount)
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
      (void)ez_sprintf(name_format, "%%s%%4s %%-%ds", last_name_len); 
      /* (void)printf("%s\n", name_format); */
      if (divcount && teamcount && eventcount)
        {
        rotate_count = (rotate_count <= 0) ? eventcount : rotate_count ;
        localdivs = all = name = 0 ;
        tvar = j;
        if (gettoken(line, token, &j, 0))
          { /* if we get a token then we examine it else just set all to -all && -name */
          j = tvar1 = tvar;
          while (gettoken(line, token, &j, 0))
            {
            found = 0;
            if (!strcmp(token, "-all"))
              {
              /* 2.0: blank exactly the token just read (the 1993 code rewound j and blanked 4 characters, which looped forever with '-all -name') */
              (void) memset(line + j - strlen(token), ' ', strlen(token));
              all++;
              }
            else
              {
              if (!strcmp(token, "-name"))
                {
                (void) memset(line + j - strlen(token), ' ', strlen(token));
                name++;
                }
              else
                {
                (void)capture_sub(token, &i, &k);
                if (i)
                  {
                  adiv++;
                  udiv = first_div;
                  while (ISdiv(udiv))
                    {
                    if ((udiv->td_number == i) && (udiv->td_subnumber == k)) 
                      found++;
                    udiv = udiv->td_next;
                    }
                  if ((i) && (!found))
                    {
                    k = strlen(token) + 1;
                    adiv--;
                    (void) strncpy(line+j-k, "                           ", k);
                    /* j = tvar1; */
                    (void)eprintf("Unable to interpret '%s' as a division. (ignored)\n", token); 
                    /* printf("line = '%s' token = '%s'\n", line, token); */
                    }
                  }
                else
                  {
                  k = strlen(token) + 1;
                  (void) strncpy(line+j-k, "                           ", k);
                  /* j = tvar1; */
                  (void)eprintf("Unable to interpret '%s' as a division. (ignored)\n", token); 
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
          udiv = first_div;
          while (ISdiv(udiv))
            {
            if (udiv->td_mark)
              {
              (void) ez_sprintf(token, " %d.%d", udiv->td_number, udiv->td_subnumber);
              (void) ez_strcat_n(line, TLEN, token);
              }
            udiv = udiv->td_next;
            }
          }

        /* we have built or confirmed the data on the line, reset j to point to begin */
        j = tvar;

        uteam = first_team;
        if (tm)    
          free(tm);
        if (!(tm = (session_ptr) calloc(teamcount + 1, (size_t) sizeof(session_rec))))
          (void)eprintf("Unable to allocate space for rotation completion. [tm]\n"); 
        if (evnt)    
          free(evnt);
        if (!(evnt = (session_ptr) calloc(rotate_count + 1, (size_t) sizeof(session_rec))))
          (void)eprintf("Unable to allocate space for rotation completion. [evnt]\n"); 
        if ((!tm) || (!evnt))
          return(r_val);
        total_members = 0;
        while (ISteam(uteam))
          {
          while (gettoken( line, token, &j , 0))
            {
            (void)capture_sub(token, &i, &k);
            if ((!i) && (uteam == first_team)) 
              (void)eprintf("Unable to interpret '%s' as a division. (ignored)\n", token); 
            else
              {
              udiv = first_div;
              while (ISdiv(udiv))
                {
                ucomp = udiv->first_member;                                                                                                                
                while (IScomp(ucomp))
                  {
                  if ((ucomp->team_info->td_number == uteam->td_number) && ((ucomp->div_info->td_number == i) && (ucomp->div_info->td_subnumber == k ) && (C_VISIBLE(ucomp)) ))
                    {
                    (void)ez_sprintf(outmsg, " %03d", ucomp->comp_number);
                    total_members++;
                    tm[ucomp->team_info->td_number].count++;
                    (void)ez_strcat(tm[ucomp->team_info->td_number].members, outmsg);
                    }
                  ucomp = ucomp->next_div;
                  }
                udiv = udiv->td_next;
                }
              }
            } /* gettoken */
          j = tvar;
          uteam = uteam->td_next;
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
      rotate_count = (rotate_count <= 0) ? eventcount : rotate_count;
      i = (int) total_members / rotate_count;
      j = (int) total_members % rotate_count;
      max = (j) ? i + 1 : i;
      tvar = 0;
      limit = 0;

      while ((biggest_team()) && (tvar < 50))
        {
        i = smallest_event();
        j = biggest_team();
        /* (void)printf("smallest event = %d, biggest_team = %d\n", i, j); */ 
        if (( tm[j].count >= max ) && ( !evnt[i].count ))
          {     
          if (tm[j].count)
            {
            (void)ez_strcat(evnt[i].members, tm[j].members);
            evnt[i].count += tm[j].count;
            tm[j].count = 0;
            limit = (evnt[i].count > limit) ? evnt[i].count : limit;
            }
          }
        else
          {
          if ( tm[j].count + evnt[i].count <= max + 1 ) /* fudge a little bit */
            {
            if (tm[j].count)
              {
              (void)ez_strcat(evnt[i].members, tm[j].members);
              evnt[i].count += tm[j].count;
              tm[j].count = 0;
              limit = (evnt[i].count > limit) ? evnt[i].count : limit;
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
        outmsg[0] = '\0';
        for ( k = 1; k <= rotate_count; k++ )
          {
          aptr = evnt[k].members;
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
              (void)ez_sprintf(token, name_format , " ", lotoken,
                            (strrchr(ucomp->name, (int) ' ')) ?
                             strrchr(ucomp->name, (int) ' ') + 1 : ucomp->name );
              }
            else
              (void)ez_sprintf(token, name_format , " ", " ", " ");
            }
          else
            (void)ez_sprintf(token, "       %4s", (strlen(lotoken)) ? lotoken : "    ");
          /* printf("Debug:   lotoken='%s'\n", lotoken); */
          (void)ez_strcat(outmsg, token);
          }
        (void)ez_strcpy(roto->line, outmsg);
        roto++;
        }        
                            
      srand(seed_value);
      roto  = hold_roto;
      roto1 = hold_roto;
      k = (evnt[smallest_event()].count - 1);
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
        (void)ez_strcpy(outmsg, roto->line);
        if (!tprintf("%s\n", outmsg))
          return(r_val);
        roto++;
        }

      tvar = 0;
      uteam = first_team;
      for (j = 1; j < teamcount; j++)
        {
        if (tm[j].count)
          {
          if (!tvar)       
            (void)printf("\n%s could not place some teams!\n", PGM);
          (void)printf("%s could not place team %d with %d members!\n", PGM, uteam->td_number, tm[j].count);
          aptr = tm[j].members; 
          for (i = 0; i <= tm[j].count; i++)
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
        uteam = uteam->td_next;
        }
      if (tm)    
        free(tm);                    
      if (evnt)    
        free(evnt);
      tm = (session_ptr) NULL;
      evnt = (session_ptr) NULL;
      return (r_val);
      } /* rotation */

    else if (++r_val && (!strncmp(lower, "screen", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        screensize = atoi(token);
      screensize = (screensize) ? screensize : nrows;
      (void)printf("NOTE:  screen == %d\n", screensize);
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
      paged_count = 0;
      if (!tprintf("Length of meet info = %d\n", (int)strlen(meet_title)))
        return (r_val);
      if (!tprintf( "Length of host info = %d\n", (int)strlen(host_location)))
        return (r_val);
      if (!tprintf( "Length of longest competitor name = %d\n", full_name_len))
        return (r_val);
      if (!tprintf( "Length of longest team name = %d\n", team_len))
        return (r_val);

      max_len = 9 + ((team_len > full_name_len) ? team_len : full_name_len) + 2;
      for (i = 0; i <= eventcount; i++)
        {
        if (!tprintf( "Length of event name %d = %d\n", i + 1, e_names_len[i]))
          return (r_val);
        max_len += ((e_names_len[i] < 9) ? 9 : (e_names_len[i] + 2));
        }
      i = 8 + 1 + team_len + 2 + full_name_len + 2 + 6 + ((6 + 1 + 8 + 1) * 5);
      if (!tprintf( "Length of longest final report line (single line) = %d\n", i))
        return (r_val);
      if (!tprintf( "Length of longest final report line (double line) = %d\n", max_len))
        return (r_val);
   
      max_len = 0;
      udiv = first_div;
      i = 0;
      j = 0;
      /*  loop through all the divisions, printing division name      */
      /*  lengths, competitor names if they are of length = full_name_len, */
      /*  and calculating the length of the longest label line        */            
      while (ISdiv(udiv))
        {
        i++;
        if (!tprintf( "Length of division name %d = %d\n", i, (int)strlen(udiv->td_name)))
          return (r_val);
        ucomp = udiv->first_member;
        while (IScomp(ucomp))
          {
          j++;
          if (strlen(ucomp->name) == full_name_len)
            {
            if (!tprintf( "  %s of this division has one of the longest names.\n", ucomp->name))
              return (r_val);
            }
          k = strlen(ucomp->name) + strlen(ucomp->team_info->td_name) + 4;
          if (k > max_len)
            {
            max_len = k;
            (void)ez_strcpy(final_print, ucomp->name);
            (void)ez_strcat(final_print, " of ");
            (void)ez_strcat(final_print, ucomp->team_info->td_name);
            }
          ucomp = ucomp->next_div;
          }
        udiv = udiv->td_next;
        }
      if (!tprintf( "Length of longest label line (comp name + team name) = %d\n", max_len))
        return (r_val);
      (void)ez_strcpy(outmsg, "  ");
      (void)ez_strcat(outmsg, final_print);
      if (!tprintf("%s\n", outmsg))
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
      while (gettoken(line, token, &j, 0))
        {
        (void)ez_strcpy(utoken, token);
        (void)lowercase(utoken);
        if (utoken[0] != '-')
          (void)ez_strcpy(name, token);
        else if (strlen(utoken) >= 4 && !strncmp(utoken, "-template", strlen(utoken)))
          tmpl = 1;
        else if (strlen(utoken) >= 2 && !strncmp(utoken, "-text", strlen(utoken)))
          text = 1;
        else if (strlen(utoken) >= 5 && !strncmp(utoken, "-noscores", strlen(utoken)))
          noscores = 1;
        else if (strlen(utoken) >= 5 && !strncmp(utoken, "-nosetup", strlen(utoken)))
          nosetup = 1;
        else
          { (void)eprintf("Unknown option '%s'.\n", token); bad = 1; }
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
        if (autohelp)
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
      (void)ez_strcpy(token, name);
      }
      if ((data = fopen(token, "w")) == NULL)
        return(r_val);
      (void)fprintf(data, "%s\n", meet_title); 
      (void)fprintf(data, "@ %s\n", host_location); 

      (void)fprintf(data, "CUSTOM #\tName\tComp #\tDivision\tTeam"); 
      for (i = 0; i <= eventcount; i++)
        {
        (void)fprintf(data, "\t%s", e_names[i]);
        }
      (void)fprintf(data, "\n");
         
      udiv = first_div;
      while (ISdiv(udiv))
        {
        ucomp = udiv->first_member;
        while (IScomp(ucomp))
          {
          (void)fprintf(data, "%s\t%s\t%03d\t%s\t%s", 
                  ucomp->customno,
                  ucomp->name,
                  ucomp->comp_number,
                  udiv->td_name,
                  ucomp->team_info->td_name);
          for (i = 0; i <= eventcount; i++)
            {
            (void)fprintf(data, "\t%6.3f", DSCORE(ucomp,i));
            }
          (void)fprintf(data, "\n");
          ucomp = ucomp->next_div;
          }
        udiv = udiv->td_next;
        }
      (void)fclose(data);
      return(r_val);
      } /* export */
    else if (++r_val && (!strncmp(lower, "verify", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, utoken, &j, 0))
        {
        (void)lowercase(utoken);
        if (!strncmp(utoken, "-initialize", MAX(strlen(utoken), 2)))
          {
          ucomp = first_comp;
          while (IScomp(ucomp))
            {
            ucomp->last_event = 0;
            ucomp = ucomp->next_comp;
            }
          }
        else
          (void)eprintf("Invalid parameter in '%s'\n", utoken); 
        }
      else
        {
        for ( j = 0; j < eventcount; j++)
          {
          if (!tprintf("\n%s %s Number  Event: %s\n", "competitor", sp1(full_name_len - 10 + 1), e_names[j]))
            return (r_val);
          uteam = first_team;
          while (ISteam(uteam))
            {
            ucomp = uteam->first_member;
            while (IScomp(ucomp))
              {
              if ((ucomp->last_event == ( j + 1)) && (C_VISIBLE(ucomp)))
                if (!tprintf(" %s %s  %03d         %6.3lf\n", ucomp->name, 
                  sp1(full_name_len - (strlen(ucomp->name)) + 1), 
                  ucomp->comp_number, 
                  CSCORE(ucomp,j)))
                  return (r_val);
              ucomp = ucomp->next_team;
              }
            uteam = uteam->td_next;
            }
          }
        }
      return(r_val);
      } /* verify */
    else if (++r_val && (!strncmp(lower, "read", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, utoken, &j, 0))
        (void) process_file(utoken);
      else
        (void)eprintf("File name required.\n"); 
      return (r_val);
      } /* read */
    else if (++r_val && (!strncmp(lower, "manual", MAX(strlen(lower), 3))))
      {
      /* printf("Debug1: %s\n ", line); */
      tvar = 0;
      while (gettoken(line, utoken, &j, 0))
        {
        (void)capture_sub(utoken, &i, &k);
        if (!i) 
          {
          (void)eprintf("Invalid request in '%s'. (ignored)", utoken);
          break;
          }
        SETudiv(i,k);
        if (ISdiv(udiv) && udiv->td_mark)
          {   
          (void)tprintf("\n"); 
          if (!tvar)
            (void)tprintf("   %s\n   %s\n", meet_title, host_location); 
          tvar++;
          (void)tprintf("   EZScoring: Division: [%d.%d] %s\n", udiv->td_number, udiv->td_subnumber, udiv->td_name);
          (void)tprintf("||=%s===+======+", repeat(full_name_len, '=') ); 
          for ( l = 0; l < eventcount; l++)
            (void)tprintf("=%s=+", repeat(strlen(e_names[l]), '=') );
          (void)tprintf("============|\n"); /* all around */

          (void)tprintf("|| Competitor %s  | #### |", sp1(full_name_len - strlen("Competitor"))); 
          for ( l = 0; l < eventcount; l++)
             (void)tprintf(" %s |", e_names[l]);
          (void)tprintf(" All Around |\n");

          (void)tprintf("||=%s===+======+", repeat(full_name_len, '=') ); 
          for ( l = 0; l < eventcount; l++)
            (void)tprintf("=%s=+", repeat(strlen(e_names[l]), '=') );
          (void)tprintf("============|\n"); /* all around */
          paged_count = 0; /* suppress stopping. (send it to a file if ya wanna look at it ) */

          ucomp = udiv->first_member;
          while (IScomp(ucomp))
            {
            if (C_VISIBLE(ucomp))
              {
              (void)tprintf("|| %s %s |  %03d |", ucomp->name, 
                  sp1(full_name_len - (strlen(ucomp->name)) + 1), 
                  ucomp->comp_number);
              for ( l = 0; l < eventcount; l++)
                (void)tprintf(" %s |", sp2(strlen(e_names[l])) );
              (void)tprintf("            |\n"); /* all around */
              paged_count = 0; /* suppress stopping. (send it to a file if ya wanna look at it ) */
              (void)tprintf("||-%s---+------+", repeat(full_name_len, '-') ); 
              for ( l = 0; l < eventcount; l++)
                (void)tprintf("-%s-+", repeat(strlen(e_names[l]), '-') );
              (void)tprintf("------------|\n"); /* all around */
              paged_count = 0; /* suppress stopping. (send it to a file if ya wanna look at it ) */
              }
            ucomp = ucomp->next_div;
            }
          }
        else
          (void)eprintf("Invalid request in '%s'. (ignored)", utoken);
        }
      if (!tvar)
        {
        j = 0;
        (void)ez_strcpy_n(line, TLEN, "manual \0");
        udiv = first_div;
        while (ISdiv(udiv))
          {
          if (udiv->td_mark) 
            {
            tvar++;
            (void)ez_sprintf(utoken, "%d.%d ", udiv->td_number, udiv->td_subnumber);
            (void)ez_strcat_n(line, TLEN, utoken);
            }
          udiv = udiv->td_next;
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
      if (gettoken(line, utoken, &j, 0))
        {
        (void)lowercase(utoken);
        switch (*utoken)
          {
        case '?':
          ucomp = first_comp;
          while (IScomp(ucomp))
            {
            if (!C_VISIBLE(ucomp))
              if (!tprintf(" %s %s  %03d (%c), team [%2d] (%c), division [%d.%d] (%c).\n",
                         ucomp->name, 
                         sp1(full_name_len - (strlen(ucomp->name)) + 1), 
                         ucomp->comp_number,    
                         (ucomp->mark) ? 'v' : 'i',
                         ucomp->team_info->td_number, 
                         (ucomp->team_info->td_mark) ? 'v' : 'i', 
                         ucomp->div_info->td_number, 
                         ucomp->div_info->td_subnumber,
                         (ucomp->div_info->td_mark) ? 'v' : 'i' ))
              break;
            ucomp = ucomp->next_comp;
            }
          break;
        case '-':
          if (!strcmp(utoken, "-all"))
            { /* every team, division and competitor */
            l = vis_want;
            uteam = first_team;
            while ISteam(uteam) 
              {
              uteam->td_mark = l;
              uteam = uteam->td_next;
              }
            udiv = first_div;
            while ISdiv(udiv) 
              {
              udiv->td_mark = l;
              udiv = udiv->td_next;
              }
            ucomp = first_comp;
            while IScomp(ucomp) 
              {
              ucomp->mark = l;
              ucomp = ucomp->next_comp;
              }
            (void)printf("NOTE: ALL teams, divisions, and competitors are %sVISIBLE.\n", (l) ? "" : "IN");
            }
          else
            (void)eprintf("Invalid request in '%s'. (ignored)\n", utoken);
          break;
        case 'd':
          l = 0;
          if (strlen(utoken) != 1)
            {
            (void)eprintf("Invalid request in '%s'. (ignored)\n", utoken);
            break;
            }
          while (gettoken(line, utoken, &j, 0))
            {
            (void)capture_sub(utoken, &i, &k);
            if (!i) 
              {
              if (strcmp(utoken, "-all"))
                {
                (void)eprintf("Invalid request in '%s'. (ignored)\n", utoken);
                break;
                }
              else 
                {
                udiv = first_div;
                while ISdiv(udiv) 
                  {
                  l++;
                  (void) toggle_div_visibility(udiv);
                  udiv = udiv->td_next;
                  }
                }
              }
            else
              {
              SETudiv(i,k);
              if (ISdiv(udiv))
                (void) toggle_div_visibility(udiv);
              else
                (void)eprintf("Unknown division in '%s'.\n", utoken);
              l++;
              }
            }
          
          if (!l)
            {
            (void)eprintf("Division information expected and not found in '%s'.\n", line);
            if (autohelp)
              (void)send_help(vis_want ? "unhide" : "hide");
            }
          break;
        case 't':
          l = 0;
          if (strlen(utoken) != 1)
            {
            (void)eprintf("Invalid request in '%s'. (ignored)\n", utoken);
            break;
            }
          while (gettoken(line, utoken, &j, 0))
            {
            (void)capture_sub(utoken, &i, &k);
            if (!i) 
              {
              if (strcmp(utoken, "-all"))
                {
                (void)eprintf("Invalid request in '%s'. (ignored)\n", utoken);
                break;
                }
              else 
                {
                uteam = first_team;
                while ISteam(uteam) 
                  {
                  l++;
                  (void) toggle_team_visibility(uteam);
                  uteam = uteam->td_next;
                  }
                }
              }
            else
              {              
              SETuteam(i,k);
              if (ISdiv(uteam))
                (void) toggle_team_visibility(uteam);
              else
                (void)eprintf("Unknown team in '%s'.\n", utoken);
              l++;
              }
            }
          if (!l)
            {
            (void)eprintf("Team information expected and not found in '%s'.\n", line);
            if (autohelp)
              (void)send_help(vis_want ? "unhide" : "hide");
            }
          break;
        default:
          j = k; /* reset j to previous value so we can scan neatly */
          while (gettoken(line, utoken, &j, 0))
            {
            (void)lowercase(utoken);
            i = atoi(utoken);
            SETucomp(i);
            if (IScomp(ucomp))
              (void) toggle_comp_visibility(ucomp);
            else
              {
              (void)eprintf("Unknown competitor in '%s'.\n", utoken);
              break;
              }
            }
          break;
          } /* switch */
        }
      else
        {
        (void)eprintf("Token expected following '%s'.\n", line);
        if (autohelp)
          (void)send_help(vis_want ? "unhide" : "hide");
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "move", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, utoken, &j, 0))
        {
        i = atoi(utoken);
        SETucomp(i);
        if (!IScomp(ucomp))
          {
          (void)eprintf("Unknown competitor in '%s'.\n", utoken);
          return(r_val);
          }
        else
          if (gettoken(line, utoken, &j, 0))
            {
            (void)capture_sub(utoken, &i, &k);
            SETudiv(i,k);
            if (ISdiv(udiv) && (ucomp->div_info == udiv))
              {
              (void)printf("NOTE: competitor  %03d '%s' is already in division [%d.%d]; not moved.\n",
                           ucomp->comp_number, ucomp->name, i, k);
              return (r_val);
              }
            else if (ISdiv(udiv))
              {
              /* do the deed here */
              if (add_comp(i,k, ucomp->team_info->td_number, ucomp->team_info->td_subnumber, ucomp->name, ucomp->customno, line+j))
                {
                needs_to_update = 1;
                (void)printf("NOTE: competitor  %03d '%s' moved to division [%d.%d] team [%d].\n",
                             ucomp->comp_number, ucomp->name, i, k, ucomp->team_info->td_number);
                }
              else
                {}
              }
            else
              {
              (void)eprintf("Unknown division in '%s'.\n", utoken);
              return(r_val);
              }
            }
          else
            {
            (void)eprintf("Divsion info expected following '%s'.\n", line);
            if (autohelp)
              (void)send_help("move");
            }
        }
      else
        {
        (void)eprintf("Competitor and division info expected following '%s'.\n", line);
        if (autohelp)
          (void)send_help("move");
        }
      return (r_val);
      }
    else if (++r_val && (!strncmp(lower, "help", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, utoken, &j, 0))
        (void)send_help(utoken); 
      else
        (void)send_help(utoken); 
      return (r_val);
      } /* help */
    else if (++r_val && (!strncmp(lower, "nonzeros", MAX(strlen(lower), 4))))
      {
      if (gettoken(line, token, &j, 0))
        {
        non_zeros = atoi(token);
        if ((non_zeros > eventcount) || (non_zeros < 0))
           {
           (void)eprintf("Value must be from 0 to %d\n", eventcount);
           if (autohelp)
             (void)send_help("nonzeros");
           }
        else
           {
           scan_for_non_zeros(non_zeros);
           needs_to_update = 1;
           }
        }
      return (r_val);
      } /* break */

    else if (++r_val && (!strncmp(lower, "labelsheet", MAX(strlen(lower), 7))))
      { /* LABELSHEet <avery#> | custom ... | offset dx dy | -test | off */
      if (!gettoken(line, token, &j, 0))
        {
        avery_info();
        return (r_val);
        }
      (void)lowercase(token);
      if (!strcmp(token, "off"))
        {
        avery_off();
        (void)printf("NOTE: label sheets off; LABel prints text lines.\n");
        }
      else if (!strcmp(token, "-test") || !strcmp(token, "test"))
        (void)avery_test();
      else if (!strcmp(token, "offset"))
        {
        double  dx = 0.0, dy = 0.0;
        if (gettoken(line, token, &j, 0))
          dx = atof(token);
        if (gettoken(line, token, &j, 0))
          dy = atof(token);
        avery_offset(dx, dy);
        (void)printf("NOTE: label alignment offset = %.3f in right, %.3f in down.\n", dx, dy);
        }
      else if (!strcmp(token, "custom"))
        {
        double  v[8];
        int     q = 0;
        while (q < 8 && gettoken(line, token, &j, 0))
          v[q++] = atof(token);
        if (q == 8 && avery_custom((int) v[0], (int) v[1], v[2], v[3], v[4], v[5], v[6], v[7]))
          avery_info();
        else
          (void)eprintf("LABELSHEet custom <across> <down> <width> <height> <left> <top> <across-spacing> <down-spacing>, in inches, all on a Letter page.\n");
        }
      else if (avery_select(token))
        avery_info();
      else
        {
        (void)eprintf("Unknown label sheet '%s'.\n", token);
        avery_info();
        }
      return (r_val);
      } /* labelsheet */

    else if (++r_val && (!strncmp(lower, "lowscore", MAX(strlen(lower), 3))))
      {
      if (gettoken(line, token, &j, 0))
        {
        k = lowscore;
        lowscore = TURNONOFF(token, lowscore);
        if (k == lowscore)
          return (r_val);               /* unchanged: nothing to report */
        }
      else
        lowscore = !lowscore;   /* LOWscore alone toggles */
      (void)printf("NOTE: lowscore = %s\n", (lowscore) ? "on" : "off");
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
