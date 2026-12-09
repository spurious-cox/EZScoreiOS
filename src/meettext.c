/*****************************************************************************
/*  meettext.c -- EZScoring engine: meets and templates written as text, and the update file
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

  for (j = 0; j < ez.eventcount && ez.e_names[j]; j++)
    (void)fprintf(f, "e %d \"%s\"\n", j + 1, ez.e_names[j]);
  for (dv = ez.first_div; ISdiv(dv); dv = dv->td_next)
    (void)fprintf(f, "d %d.%d \"%s\" \t%d %d\n", dv->td_number, dv->td_subnumber, dv->td_name,
                  dv->td_range[TD_LIMIT], dv->td_range[TD_BASE]);
  for (tm = ez.first_team; ISteam(tm); tm = tm->td_next)
    (void)fprintf(f, "t %d \"%s\" \"%s\"\n", tm->td_number, tm->td_name, (tm->td_info) ? tm->td_info : "");
  (void)fprintf(f, "meet \"%s\"\n", ez.meet_title);
  (void)fprintf(f, "host \"%s\"\n", ez.host_location);
  (void)fprintf(f, "method %d %d\n", ez.method, ez.team_scores_count);
  (void)fprintf(f, "seed %d\n", ez.seed_value);
  (void)fprintf(f, "highscore %g\n", ez.highscore);
  (void)fprintf(f, "break %s\n", ez.breakit ? "on" : "off");
  (void)fprintf(f, "lowscore %s\n", ez.lowscore ? "on" : "off");
  if (cformat_text()[0])
    (void)fprintf(f, "fields c %s\n", cformat_text());
  for (al = ez.alias_head; al; al = al->next)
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
  for (c = ez.first_comp; IScomp(c); c = c->next_comp)
    {
    (void)fprintf(f, "c %-8s %d.%d %3d  \"%s\"  %03d", c->customno,
                  c->div_info->td_number, c->div_info->td_subnumber,
                  c->team_info->td_number, c->name, c->comp_number);
    if (scores)
      {
      for (j = 0; j < ez.eventcount; j++)
        (void)fprintf(f, " %6.3lf", CSCORE(c, j));
      (void)fprintf(f, " %6.3lf", CSCORE(c, ez.eventcount));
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
  if (strcmp(filename, ez.update_file) && !check_overwrite(filename))
    return(0);
  if (meetdb_is_db_name(filename))      /* 2.0: a meet is a SQLite file */
    return (meetdb_save(filename));
    
  if ((ez.data = fopen(filename,"w")) != NULL)
    {
    if (!strcmp(filename, ez.printer_name))
      (void)fprintf(ez.data,"%c", ez.cnd_print);
    /* print required event data */
    (void)fprintf(ez.data, "# event information\n");
    for (j = 0; j < ez.eventcount && ez.e_names[j]; j++)
      (void) fprintf(ez.data, "e %d \"%s\"\n", j + 1, ez.e_names[j]);
    /* print required division data */
    (void)fprintf(ez.data, "# division information\n");
    ez.udiv = ez.first_div;
    while (ISdiv(ez.udiv))
      {
      (void) fprintf(ez.data, "d %d.%d \"%s\" \t%d %d\n", ez.udiv->td_number, ez.udiv->td_subnumber, ez.udiv->td_name , ez.udiv->td_range[TD_LIMIT], ez.udiv->td_range[TD_BASE] );
      ez.udiv = ez.udiv->td_next;
      }
    /* print required team data */
    (void)fprintf(ez.data, "# team information\n");
    ez.uteam = ez.first_team;
    while (ISteam(ez.uteam))
      {
      (void) fprintf(ez.data, "t %d \"%s\" \"%s\"\n", ez.uteam->td_number, ez.uteam->td_name, (ez.uteam->td_info) ? ez.uteam->td_info : "");
      ez.uteam = ez.uteam->td_next;
      }
    (void)fprintf(ez.data,"meet \"%s\"\n",ez.meet_title);
    (void)fprintf(ez.data,"host \"%s\"\n",ez.host_location);
    (void)fprintf(ez.data,"method %d %d\n",ez.method, ez.team_scores_count);              
    (void)fprintf(ez.data,"seed %d\n", ez.seed_value);
    (void)fprintf(ez.data,"break %s\n", ez.breakit ? "on" : "off");
    (void)fprintf(ez.data,"lowscore %s\n", ez.lowscore ? "on" : "off");
    alias = ez.alias_head;
    while(alias)
      {
      (void) fprintf(ez.data,"alias %s %s\n", alias->name, alias->text);
      alias = alias->next;
      }

    (void)fprintf(ez.data,"# competitor information\n# custom#      div team competitor          Number {scores}   \n"); 
    (void)printf("data saved to file %s (output format == %s)\n",
                 filename, (ez.outputformat == DIV) ? "division" : (ez.outputformat == TEAM) ? "team" : "original"); 

    if (ez.outputformat == ORIG)
      {
      ez.ucomp = ez.first_comp;
      while (IScomp(ez.ucomp))
        {
        (void)fprintf(ez.data,"c %-8s %d.%d %3d  \"%s\" %s  %03d ", 
                      ez.ucomp->customno, 
                      ez.ucomp->div_info->td_number, 
                      ez.ucomp->div_info->td_subnumber, 
                      ez.ucomp->team_info->td_number, 
                      ez.ucomp->name, 
                      sp1(ez.full_name_len - (strlen(ez.ucomp->name)) + 1), 
                      ez.ucomp->comp_number);
        for (j = 0; j < ez.eventcount; j++)
          (void)fprintf(ez.data," %6.3lf", CSCORE(ez.ucomp, j));
        (void)fprintf(ez.data," %6.3lf \n", /* all around */
                      CSCORE(ez.ucomp, ez.eventcount));
        ez.ucomp = ez.ucomp->next_comp;
        }
      }
  
    if (ez.outputformat == DIV)
      {
      ez.udiv = ez.first_div;
      while (ISdiv(ez.udiv))
        {
        ez.ucomp = ez.udiv->first_member;
        while (IScomp(ez.ucomp))
          {
          (void)fprintf(ez.data,"c %-8s %d.%d %3d  \"%s\" %s  %03d ", 
                        ez.ucomp->customno, 
                        ez.ucomp->div_info->td_number, 
                        ez.ucomp->div_info->td_subnumber, 
                        ez.ucomp->team_info->td_number, 
                        ez.ucomp->name, 
                        sp1(ez.full_name_len - (strlen(ez.ucomp->name)) + 1), 
                        ez.ucomp->comp_number);
          for (j = 0; j < ez.eventcount; j++)
            (void)fprintf(ez.data," %6.3lf", CSCORE(ez.ucomp, j));
          (void)fprintf(ez.data," %6.3lf \n", /* all around */
                        CSCORE(ez.ucomp, ez.eventcount));
          ez.ucomp = ez.ucomp->next_div;
          }
        ez.udiv = ez.udiv->td_next;
        }
      }
  
    if (ez.outputformat == TEAM)
      {
      ez.uteam = ez.first_team;
      while (ISteam(ez.uteam))
        {
        ez.ucomp = ez.uteam->first_member;
        while (IScomp(ez.ucomp))
          {
          (void)fprintf(ez.data,"c %-8s %d.%d %3d  \"%s\" %s  %03d ", 
                        ez.ucomp->customno, 
                        ez.ucomp->div_info->td_number, 
                        ez.ucomp->div_info->td_subnumber, 
                        ez.ucomp->team_info->td_number, 
                        ez.ucomp->name, 
                        sp1(ez.full_name_len - (strlen(ez.ucomp->name)) + 1), 
                        ez.ucomp->comp_number);
          for (j = 0; j < ez.eventcount; j++)
            (void)fprintf(ez.data," %6.3lf", CSCORE(ez.ucomp, j));
          (void)fprintf(ez.data," %6.3lf \n", /* all around */
                        CSCORE(ez.ucomp, ez.eventcount));
          ez.ucomp = ez.ucomp->next_team;
          }
        ez.uteam = ez.uteam->td_next;
        }
      }
  
    if (!strcmp(filename, ez.printer_name))
      (void)fprintf(ez.data, "%c", ez.std_print);
    (void) fclose(ez.data);
    ez.needs_to_update = 0;
    return (1);
    }
  else
    {
    (void)eprintf("File failed to open. '%s'\n", filename);
    return (0);
    }
  } /* update_output */
