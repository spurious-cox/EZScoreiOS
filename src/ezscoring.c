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
/*   RECONSTRUCTION (Version 2.4-r56, December 2026):
/*   r9: fixed a 1993 crash on single word competitor names (strrchr
/*       NULL dereference in editcmd.c and keyword.c).
/*   r10: screen paging is off by default (screensize 999); terminals
/*        scroll now.  'screen 24' restores the 1993 pause behavior.
/*   r11: EZScoring.app bundle (make install): Terminal launcher, help
/*        file found beside the executable, data in ~/Documents/EZScoring.
/*   r12: native GUI app (app/EZScoringGUI.m) replaces the Terminal
/*        launcher; stdout is line buffered when piped so the window
/*        sees output immediately.
/*   r13: standard menu bar in the GUI; the Help menu is built from
/*        ezscoring.hlp and topics print their instruction details.
/*   r14: help loads quietly (no file banner); 'help credits' details
/*        the credits, and the menu CREDits item runs the command.
/*   r15: score entry help topic moved from the single character
/*        group to scores and standings, listed as SCORE.
/*   r16: credits modernized: copyright now 1993, 2026; shareware
/*        registration text and mailing address removed.
/*   r17: no 'EZScoring> ' prompt when input is piped; the GUI window
/*        provides its own command field.
/*   r20: SAVe and REAd commands; they and > and < resolve names in
/*        ~/.EZScoring with a default .ez extension (SAVe with no name
/*        prompts).  The print spooler name is now 'printer' and jobs
/*        are formatted for 8.5 x 11 portrait pages.
/*   r21: report columns are sized by the event name (plus two spaces)
/*        rather than fixed widths (colw in srtprnt.c); any event
/*        based competition gets natural column spacing.
/*   r22: short event names (V, AA) floor at the data width: 6 for a
/*        score cell (xx.xxx), 12 when the place shares the cell.
/*   r23: the score column floor follows the highscore setting (and
/*        the all around column allows for the sum over every event),
/*        so high scoring competitions keep aligned columns.
/*   r24: optional scoring retired (gymnastics no longer separates
/*        compulsory and optional): the optional and elitefactor
/*        commands are gone, files save one score per event (legacy
/*        pair files load with each pair summed), and -3/-4 final
/*        reports collapse to the two line style.  New LISt command
/*        shows the files stored in ~/.EZScoring.
/*   r25: CATfile <file> shows a stored file's contents and DELfile
/*        <file> removes one (after asking); both use the LISt names
/*        (minimum syntax CAT and DEL; renamed in r26).
/*   r27: ABout c|t|d <#> displays everything about one competitor,
/*        team, or division: identity, members, scores, visibility.
/*   r28: a second EZScoring started in the same directory is warned
/*        that the data file is in use (flock on .ezscoring.lock).
/*   r29: score entry accepts a bracketed group of judges' scores,
/*        '<comp#> [ 8.5 8.7 ]', entered as their average.
/*   r30: trailing blanks on an interactive line are ignored.
/*   r31: rotation shuffle no longer copies the middle entry onto itself
/*        (odd counts aborted the iPad build).
/*   r32: the random rotation shuffle skips a swap with itself as well.
/*   r33: the rotation heading no longer repeats the typed keyword.
/*   r34: the coach list (team -all) sizes its columns by the data
/*        shown, so it is about 20 characters narrower.
/*   r35: coach list note shortened to "Places per comp divisions (div):".
/*   r36: the last meet read or saved is remembered in .lastmeet; a bare
/*        "<" reloads it.
/*   r37: a bare "<" no longer reads; it offers "< <meet>" on the entry
/*        line (Did you mean ...) for Return to confirm.
/*   r38: file messages show the leaf name only; iPad: .lastmeet lives in
/*        the Meets folder.
/*   r56: EXAmples prints the  < path  line again; the closing 'example template' line is gone.
/*   r55: EXAmples no longer prints the  < path  line (-install does it).
/*   r54: the other EXAmples lines (load path, closing line) start with '# ' too.
/*   r53: printed #! notes start with '# ' so they read as comments.
/*   r52: EXAmples <name> -install loads the example as a new meet.
/*   r51: EXAmples <name> prints the exact  < path  that loads the example.
/*   r50: EXAmples <name> also shows the example's #! notes.
/*   r49: the dressage example tells, in #! notes, how to see its scores.
/*   r48: bundled dressage example (16 riders, three judges' percentages).
/*   r47: a #! line in a file is shown after the file loads (template notes); the
/*        d and t listings no longer print on a load (the NOTE lines say it).
/*   r46: bundled dressage template (USEF tests, one event per judge).
/*   r45: CREDits also prints the background of the program.
/*   r44: d and t (and DIVision and TEAM, now the same commands) list with
/*        counts, show members in the member report, and take an event
/*        number, -all and -statistics after the number; a title must be
/*        in quotes to define or rename.
/*   r43: a line with an unclosed quote no longer runs past the end of the
/*        line buffer (it crashed the program).
/*   r42: HELPMode [short|long] toggles one-sentence help (remembered).
/*   r41: ZEROscores [d|t|comp#...] sets scores to zero after asking.
/*   r40: bare '<' shows a meet in the meet folder by name on the iPad too.
/*   r39: renamed EZScoring everywhere (program, files, bundle).
/*
/*   r2: fixed stcompare() in ezstat.c (compared pointers, not values).
/*   r3: restored the STATistics command (stat_help in ezscoring.h showed
/*       the lost ezscoring.c had one; it was missed in r1).
/*   r4: interactive prompt now uses libedit so backspace, arrow keys
/*       and command history work at the terminal.
/*   r5: printer name 'lpr' pipes print output to the system printer
/*       (open_printer in srtprnt.c), restoring 1993 paper printing.
/*   r6: gettoken expands a leading ~/ in tokens to $HOME so shell
/*       style file names work in every file taking command.
/*   r7: help topics grouped by function ('=' section headers in the
/*       help file; print_help_topics in sendhelp.c renders them).
/*   r8: the word forms EVent/EVents are accepted for the 'e' command
/*       ('event 1 ...' previously failed parsing 'vent' as number 0).
/*
/*   The original ezscoring.c was lost with the Trinity volume.  This file
/*   was reconstructed from the surviving modules (editcmd.c, keyword.c,
/*   sendhelp.c, ezstat.c, srtprnt.c), the master header ezscoring.h (which
/*   preserved every function signature), and ezscoring.ext (which preserved
/*   the exact type of every global variable).  Behavior was inferred from
/*   the call sites in the surviving code; where the original behavior was
/*   not recoverable it is documented at the function involved.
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

static void load_help_mode(void);      /* 2.4-r42 */

/* 2.4-r38: messages name a file by its leaf (newmeet.ez2), never its path */
static const char *leaf(const char *p)
  {
  const char  *s = strrchr(p, (int) '/');
  return ((s) ? s + 1 : p);
  } /* leaf */

/*****************************************************************************
/*
/*            G L O B A L    D E F I N I T I O N S
/*
/*  These are the definitions for every global declared in ezscoring.ext,
/*  except those owned by other modules: data, printer (srtprnt.c),
/*  tm, evnt (keyword.c) and long_keyword_len (sendhelp.c).
/*
/*****************************************************************************/

char                aformat[256];
char                buffer[TLEN];
char                cmdln_info[TLEN];
char                e_names[MAXEVENTS] [MAX_EVENT_LEN + 1];
char                final_print[TLEN];
char                outmsg[TLEN];
char                p_fname[TLEN];
char                printer_name[TLEN];
char                password[SLEN];
char                s1[TLEN];
char                s2[TLEN];
char                token[TLEN];
char                utoken[TLEN];
char               *update_file    = (char *) NULL;
char               *help_filename  = (char *) NULL;
char               *host_location  = (char *) NULL;
char               *lineptr        = (char *) NULL;
char               *linestart      = (char *) NULL;
char               *meet_title     = (char *) NULL;
alias_ptr           alias_head     = ANIL;
comp_ptr            first_comp     = CNIL;
comp_ptr            ucomp          = CNIL;
comp_ptr           *sort_ptr       = (comp_ptr *) NULL;
div_ptr             dname          = DNIL;
div_ptr             first_div      = DNIL;
div_ptr             udiv           = DNIL;
double              ad;
double              av;
double              highscore      = 10.0;
double              low[MAXEVENTS];
double              sd;
double              stmax;
double              stmean;
double              stmin;
double              stmode;
double              sum;
double             *array          = (double *) NULL;
double             *stat_ptr       = (double *) NULL;
help_ptr            first_help     = HELPNIL;
help_ptr            current_help   = HELPNIL;
int                 autohelp       = 1;
int                 blanks         = 0;
int                 breakit        = 1;   /* 2.0: ties share a place and the next place is skipped (1, 1, 3) */
int                 lowscore       = 0;   /* LOWscore on: the lowest score wins; a zero (did not compete) ranks last */
int                 cnd_print      = 15;   /* Epson SI: condensed print */
int                 cols           = 80;
int                 label_width    = 40;
int                 label_columns  = 1;
int                 label_indent   = 3;
#ifdef DEBUG
int                 debug          = 0;
#endif
int                 div_len        = 0;
int                 divcount       = 0;
int                 dprint         = 0;
int                 e_names_len[MAXEVENTS];
int                 eventcount     = 0;
int                 extra_lines    = 1;
int                 first_base     = 0;
int                 full_name_len  = 0;
int                 labels_printed = 0;
int                 last_name_len  = 0;
int                 method         = AMETHOD;
int                 needs_to_update = 0;
int                 comp_action     = 0;   /* add_comp: 0 added, 1 moved, 2 already there */
int                 nonblanks      = 0;
int                 nrows          = 24;
int                 num_errors     = 0;
int                 num_warnings   = 0;
int                 optional       = 0;     /* fixed: optional scoring  */
                                             /* was retired in 2.4-r24;  */
                                             /* kept for ezscoring.ext     */
int                 outputformat   = ORIG;
int                 page           = 10;
int                 paged_count    = 0;
int                 pause_on_error = 0;
int                 rotate_count   = 0;
int                 screensize     = 999;  /* 2.4-r10: paging off by      */
                                           /* default; 'screen 24' brings */
                                           /* back the 1993 behavior      */
int                 seed_value     = 0;
int                 sheet_feed     = 0;
int                 skip           = 0;
int                 sort_ptr_len   = 0;
int                 stat_ptr_len   = 0;
int                 std_print      = 18;   /* Epson DC2: cancel condensed */
int                 team_len       = 0;
int                 team_scores_count = 3;
int                 teamcount      = 0;
int                 top_margin     = 0;
int                 uevent         = 0;
int                 update_count   = 0;
int                 update_limit   = 20;
team_ptr            first_team     = TNIL;
team_ptr            tname          = TNIL;
team_ptr            uteam          = TNIL;

/*****************************************************************************
/*            G E T T O K E N
/*
/*  Pull the next whitespace delimited (or double quoted) token from
/*  input starting at offset *loc.  *loc is advanced past the token
/*  unless retain is set.  Returns nonzero when a token was found.
/*****************************************************************************/
int gettoken(char *input, char *tok, int *loc, int retain)
  {
  int  i;
  int  k = 0;
  int  quoted = 0;

  tok[0] = '\0';
  if (!ISchar(input))
    return (0);
  i = *loc;
  while (input[i] && isspace((unsigned char) input[i]))
    i++;
  if (!input[i])
    {
    if (!retain)
      *loc = i;
    return (0);
    }
  if ((input[i] == '"') || (input[i] == '\''))
    { /* single quotes also group, as the help file topic lines show */
    char  q = input[i];
    quoted = 1;
    i++;
    while (input[i] && (input[i] != q))
      {
      if (k < TLEN - 1)                 /* never write past a TLEN token buffer */
        tok[k++] = input[i];
      i++;
      }
    if (input[i] == q)
      i++;
    }
  else
    {
    while (input[i] && (!isspace((unsigned char) input[i])))
      {
      if (k < TLEN - 1)
        tok[k++] = input[i];
      i++;
      }
    }
  tok[k] = '\0';
  /* 2.4-r6: expand a leading ~/ to the home directory so file names   */
  /* like ~/Desktop/info.ez work as they do at the shell               */
  if ((tok[0] == '~') && (tok[1] == '/'))
    {
    char  *home = getenv("HOME");
    static char hbuf[TLEN];
    if (ISchar(home) && ((strlen(home) + k) < TLEN))
      {
      (void)sprintf(hbuf, "%s%s", home, tok + 1);
      (void)strcpy(tok, hbuf);
      k = strlen(tok);
      }
    }
  /* advance past trailing whitespace so the saved offset rests on the */
  /* next token; the rotation keyword's switch blanking depends on it  */
  while (input[i] && isspace((unsigned char) input[i]))
    i++;
  if (!retain)
    *loc = i;
  return (k + quoted);
  } /* gettoken */

/*****************************************************************************
/*            C A P T U R E _ S U B
/*
/*  Interpret a token of the form "n" or "n.m" as item n, sub item m.
/*  Non numeric tokens yield item = 0 (callers test item for validity).
/*****************************************************************************/
int capture_sub(char *tok, int *item, int *sub)
  {
  char  *dot;

  *item = atoi(tok);
  *sub  = 0;
  if (*item < 0)
    *item = 0;
  dot = strchr(tok, (int) '.');
  if (ISchar(dot))
    *sub = atoi(dot + 1);
  if (*sub < 0)
    *sub = 0;
  return (*item);
  } /* capture_sub */

/*****************************************************************************
/*            L O W E R C A S E  /  U P P E R C A S E
/*****************************************************************************/
char *lowercase(char *tok)
  {
  char  *t;
  for (t = tok; *t; t++)
    *t = tolower((unsigned char) *t);
  return (tok);
  } /* lowercase */


/*****************************************************************************
/*            M Y _ S T R S T R
/*
/*  Case insensitive substring search.
/*****************************************************************************/
char *my_strstr(char *source, char *part)
  {
  char  *s;
  char  *a;
  char  *b;

  if ((!ISchar(source)) || (!ISchar(part)) || (!*part))
    return (source);
  for (s = source; *s; s++)
    {
    for (a = s, b = part;
         *a && *b && (tolower((unsigned char) *a) == tolower((unsigned char) *b));
         a++, b++)
      {
      }
    if (!*b)
      return (s);
    }
  return ((char *) 0);
  } /* my_strstr */

/*****************************************************************************
/*            S E A R C H _ F O R
/*
/*  List every competitor whose name contains str (case insensitive).
/*****************************************************************************/
int search_for(char *str)
  {
  int   found = 0, num = 0;

  while (*str && isspace((unsigned char) *str))
    str++;
  if (!*str)
    {
    (void)eprintf("Search string required.\n");
    return (0);
    }
  if ((strlen(str) < 2) && !isdigit((unsigned char) *str))
    {
    (void)ez_wprintf("A search needs at least two letters.\n");
    return (0);
    }
  if (strspn(str, "0123456789") == strlen(str))
    { /* 2.0: digits alone are a competitor # first; names are searched only if none has it */
    num = atoi(str);
    SETucomp(num);
    if (num && IScomp(ucomp))
      {
      (void)tprintf("  %03d %s of t[%d] '%s' in d[%d.%d] '%s'\n",
                    ucomp->comp_number, ucomp->name, ucomp->team_info->td_number, ucomp->team_info->td_name,
                    ucomp->div_info->td_number, ucomp->div_info->td_subnumber,
                    ucomp->div_info->td_name);
      return (1);
      }
    }
  ucomp = first_comp;
  while (IScomp(ucomp))
    {
    if (ISchar(my_strstr(ucomp->name, str)))
      {
      found++;
      if (!tprintf("  %03d %s of t[%d] '%s' in d[%d.%d] '%s'\n",
                   ucomp->comp_number,
                   ucomp->name,
                   ucomp->team_info->td_number,
                   ucomp->team_info->td_name,
                   ucomp->div_info->td_number,
                   ucomp->div_info->td_subnumber,
                   ucomp->div_info->td_name))
        return (found);
      }
    ucomp = ucomp->next_comp;
    }
  if (!found)
    (void)printf("No competitor name contains '%s'%s.\n", str, num ? " and no competitor has that number" : "");
  return (found);
  } /* search_for */

/*****************************************************************************
/*            A L I A S   S U P P O R T
/*****************************************************************************/
char *alias_get(char *input)
  {
  alias_ptr  alias = alias_head;

  while (alias)
    {
    if (!strcmp(alias->name, input))
      return (alias->text);
    alias = alias->next;
    }
  return ((char *) 0);
  } /* alias_get */

/* 2.0: an alias text as it would be typed: plain, or in double quotes when it   */
/* starts or ends with a space (the quotes are then needed to keep the space)   */
char *alias_shown(char *text)
  {
  static char  shown[ILEN + 4];
  int          n = strlen(text);
  if (n && (text[0] == ' ' || text[n - 1] == ' '))
    (void)sprintf(shown, "\"%.*s\"", ILEN - 1, text);
  else
    (void)sprintf(shown, "%.*s", ILEN - 1, text);
  return (shown);
  } /* alias_shown */

int alias_set(char *alias_text)
  {
  int        j = 0;
  char      *rest;
  char      *text;
  alias_ptr  alias;
  static char aname[ILEN];

  if (!gettoken(alias_text, aname, &j, 0))
    return (0);                  /* no name: caller lists all aliases */
  rest = alias_text + j;
  while (*rest && isspace((unsigned char) *rest))
    rest++;
  if (!*rest)
    { /* name only: display that alias if it exists */
    text = alias_get(aname);
    if (ISchar(text))
      (void)tprintf("        alias %s %s\n", aname, alias_shown(text));
    else
      (void)eprintf("%s is not an alias.\n", aname);
    return (1);
    }
  /* strip optional surrounding quotes from the alias text */
  if (((*rest == '"') || (*rest == '\'')) && (rest[strlen(rest) - 1] == *rest) && (strlen(rest) > 1))
    {
    rest[strlen(rest) - 1] = '\0';
    rest++;
    }
  alias = alias_head;
  while (alias && strcmp(alias->name, aname))
    alias = alias->next;
  if (!alias)
    {
    alias = (alias_ptr) calloc((size_t) 1, (size_t) sizeof(*alias));
    if (!alias)
      {
      (void)eprintf("Unable to allocate space for alias '%s'.\n", aname);
      return (1);
      }
    alias->name = (char *) malloc(strlen(aname) + 1);
    if (!alias->name)
      {
      free(alias);
      (void)eprintf("Unable to allocate space for alias '%s'.\n", aname);
      return (1);
      }
    (void)strcpy(alias->name, aname);
    alias->next = alias_head;
    alias_head = alias;
    }
  else
    free(alias->text);
  alias->text = (char *) malloc(strlen(rest) + 1);
  if (alias->text)
    (void)strcpy(alias->text, rest);
  else
    (void)eprintf("Unable to allocate space for alias text.\n");
  return (1);
  } /* alias_set */

char *alias_expand(char *original)
  {
  int          j = 0;
  char        *text;
  static char  atoken[ILEN];
  static char  expanded[TLEN * 2];

  if (!gettoken(original, atoken, &j, 0))
    return (original);
  text = alias_get(atoken);
  if (!ISchar(text))
    return (original);
  (void)sprintf(expanded, "%s%s", text, original + j);
  expanded[TLEN - 1] = '\0';   /* result must still fit the line buffers */
  return (expanded);
  } /* alias_expand */

int unalias(char *name)
  {
  alias_ptr  alias = alias_head;
  alias_ptr  prev  = ANIL;

  while (alias && strcmp(alias->name, name))
    {
    prev = alias;
    alias = alias->next;
    }
  if (!alias)
    return (0);
  if (prev)
    prev->next = alias->next;
  else
    alias_head = alias->next;
  free(alias->name);
  free(alias->text);
  free(alias);
  return (1);
  } /* unalias */

/*****************************************************************************
/*            A D D _ D I V
/*
/*  Define (or redefine) a division.  The competitor number base comes
/*  from the global first_base (set by the optional fourth token of the
/*  'd' command in editcmd.c); after each new division first_base is
/*  advanced past the division's range so consecutive divisions receive
/*  non overlapping competitor numbers by default.
/*****************************************************************************/
int add_div(int divno, int subdivno, char *divname, int range)
  {
  div_ptr  nd;

  SETudiv(divno, subdivno);
  comp_action = 0;
  if (ISdiv(udiv))
    { /* redefine title (and range when given) */
    if (!strcmp(udiv->td_name, divname) && (range <= 0 || range == udiv->td_range[TD_LIMIT]))
      {
      comp_action = 2;                  /* identical: nothing to change or report */
      return (1);
      }
    free(udiv->td_name);
    udiv->td_name = (char *) malloc(strlen(divname) + 1);
    if (!udiv->td_name)
      {
      (void)eprintf("Unable to allocate space for division title.\n");
      return (0);
      }
    (void)strcpy(udiv->td_name, divname);
    if (range > 0)
      udiv->td_range[TD_LIMIT] = range;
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
    (void)strcpy(nd->td_name, divname);
    nd->td_info             = (char *) NULL;
    nd->td_number           = divno;
    nd->td_subnumber        = subdivno;
    nd->td_range[TD_LIMIT]  = (range > 0) ? range : 100;
    nd->td_range[TD_BASE]   = first_base;
    nd->td_range[TD_HIGH]   = first_base;
    nd->td_members          = 0;
    nd->td_mark             = 1;
    nd->first_member        = CNIL;
    nd->last_member         = CNIL;
    nd->td_next             = DNIL;
    if (ISNOTdiv(first_div))
      first_div = nd;
    else
      {
      udiv = first_div;
      while (ISdiv(udiv->td_next))
        udiv = udiv->td_next;
      udiv->td_next = nd;
      }
    divcount++;
    first_base = nd->td_range[TD_BASE] + nd->td_range[TD_LIMIT];
    (void)printf("NOTE: division [%d.%d] '%s' added. [numbers %03d - %03d]\n",
                 divno, subdivno, divname,
                 nd->td_range[TD_BASE] + 1,
                 nd->td_range[TD_BASE] + nd->td_range[TD_LIMIT]);
    }
  if ((int) strlen(divname) > div_len)
    div_len = strlen(divname);
  return (1);
  } /* add_div */

/*****************************************************************************
/*            A D D _ T E A M
/*****************************************************************************/
int add_team(int teamno, int subteamno, char *teamname, char *info)
  {
  team_ptr  nt;

  SETuteam(teamno, subteamno);
  comp_action = 0;
  if (ISteam(uteam))
    { /* redefine title and info */
    if (!strcmp(uteam->td_name, teamname) &&
        (!ISchar(info) || !info[0] || (uteam->td_info && !strcmp(uteam->td_info, info))))
      {
      comp_action = 2;                  /* identical: nothing to change or report */
      return (1);
      }
    free(uteam->td_name);
    uteam->td_name = (char *) malloc(strlen(teamname) + 1);
    if (!uteam->td_name)
      {
      (void)eprintf("Unable to allocate space for team title.\n");
      return (0);
      }
    (void)strcpy(uteam->td_name, teamname);
    if (ISchar(info) && strlen(info))
      {
      free(uteam->td_info);
      uteam->td_info = (char *) malloc(strlen(info) + 1);
      if (uteam->td_info)
        (void)strcpy(uteam->td_info, info);
      }
    if (uteam->td_info && uteam->td_info[0])
      (void)printf("NOTE: redefined team [%d] to '%s' coach '%s'\n", teamno, teamname, uteam->td_info);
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
    (void)strcpy(nt->td_name, teamname);
    nt->td_info = (char *) NULL;
    if (ISchar(info) && strlen(info))
      {
      nt->td_info = (char *) malloc(strlen(info) + 1);
      if (nt->td_info)
        (void)strcpy(nt->td_info, info);
      }
    nt->td_number    = teamno;
    nt->td_subnumber = subteamno;
    nt->td_members   = 0;
    nt->td_mark      = 1;
    nt->td_score     = 0.0;
    nt->first_member = CNIL;
    nt->last_member  = CNIL;
    nt->td_next      = TNIL;
    if (ISNOTteam(first_team))
      first_team = nt;
    else
      {
      uteam = first_team;
      while (ISteam(uteam->td_next))
        uteam = uteam->td_next;
      uteam->td_next = nt;
      }
    teamcount++;
    if (ISchar(info) && info[0])
      (void)printf("NOTE: team [%d] '%s' coach '%s' added.\n", teamno, teamname, info);
    else
      (void)printf("NOTE: team [%d] '%s' added.\n", teamno, teamname);
    }
  if ((int) strlen(teamname) > team_len)
    team_len = strlen(teamname);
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
  comp_ptr  c     = first_comp;

  while (IScomp(c))
    {
    if ((c != cmp) && ISchar(c->customno) && ISchar(cmp->customno) &&
        cmp->customno[0] && strcmp(cmp->customno, "0") && (!strcmp(c->customno, cmp->customno)))
      {
      int  was = pause_on_error;
      count++;
      pause_on_error = 0;             /* a warning only; loading a file does not stop to ask */
      (void)ez_wprintf("custom number %s is also assigned to  %03d '%s'.\n",
                    cmp->customno, c->comp_number, c->name);
      pause_on_error = was;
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
  while ((count < ((eventcount + 1) * 2)) && gettoken(etc, stoken, &j, 0))
    {
    if ((!isdigit((unsigned char) stoken[0])) && (stoken[0] != '.') &&
        (stoken[0] != '-'))
      break;
    vals[count++] = atof(stoken);
    }
  if (!count)
    return (0);
  if (count > (eventcount + 1))
    { /* legacy pair format (files saved before 2.4-r24): sum each    */
      /* compulsory/optional pair into the single event score         */
    for (k = 0; k < eventcount; k++)
      if (((k * 2) + 1) < count)
        DSCORE(comp, k) = vals[k * 2] + vals[(k * 2) + 1];
    }
  else
    { /* one score per event; a trailing all around value is ignored  */
    for (k = 0; (k < count) && (k < eventcount); k++)
      DSCORE(comp, k) = vals[k];
    }
  /* track the last event that holds a score for the verify command */
  comp->last_event = 0;
  for (k = 0; k < eventcount; k++)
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
  if (ISNOTdiv(udiv))
    {
    (void)eprintf("Division # %d.%d is NOT defined for competitor.\n",
                  div, subdiv);
    return (0);
    }
  newdiv = udiv;
  SETuteam(team, subteam);
  if (ISNOTteam(uteam))
    {
    (void)eprintf("Team # %d is NOT defined for competitor.\n", team);
    return (0);
    }
  newteam = uteam;

  /* an existing competitor of the same name is moved, not duplicated */
  comp_action = 0;
  nc = first_comp;
  while (IScomp(nc) && strcmp(nc->name, compname))
    nc = nc->next_comp;
  if (IScomp(nc))
    {
    if ((nc->div_info == newdiv) && (nc->team_info == newteam))
      {
      comp_action = 2;                  /* already there: nothing to do */
      return (nc->comp_number);
      }
    comp_action = 1;
    (void)delete_div_member(nc);
    (void)delete_team_member(nc);
    nc->div_info  = newdiv;
    nc->team_info = newteam;
    udiv = newdiv;
    if (!insert_div_member(nc))
      return (0);
    (void)insert_team_member(nc);
    needs_to_update = 1;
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
  nc->scores = (double *) calloc((size_t) ((eventcount + 1) * 2),
                                 (size_t) sizeof(double));
  nc->epos   = (pos *) calloc((size_t) (eventcount + 1), (size_t) sizeof(pos));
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
  (void)strcpy(nc->name, compname);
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

  udiv = newdiv;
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
  needs_to_update = 1;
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

  for (k = 0; k < eventcount; k++)
    dtotal += CSCORE(comp, k);
  DSCORE(comp, eventcount) = dtotal;
  OSCORE(comp, eventcount) = 0.0;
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
      if ((v < 0.0) || (v > highscore))
        {
        (void)ez_wprintf("Score exceeds the high score limit of %6.3f. (not entered)\n",
                      highscore);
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
  if ((v < 0.0) || (v > highscore))
    {
    (void)ez_wprintf("Score exceeds the high score limit of %6.3f. (not entered)\n",
                  highscore);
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
    if (comp->last_event >= eventcount)
      {
      while (*p && isspace((unsigned char) *p))
        p++;
      if (*p)
        (void)eprintf("All %d events are scored for  %03d '%s'. ('verify -init' resets)\n",
                      eventcount, comp->comp_number, comp->name);
      break;
      }
    r = next_score_item(&p, &cval, &judges);
    if (r <= 0)
      break;
    ev = comp->last_event;            /* zero based index of next event */
    DSCORE(comp, ev) = cval;
    comp->last_event++;
    entered++;
    needs_to_update = 1;
    update_count++;
    (void)printf(" %03d %s  %s = %6.3f%s%s\n",
                 comp->comp_number, comp->name, e_names[ev],
                 CSCORE(comp, ev),
                 (judges > 1) ? "  (judges' average)" : "",
                 (comp->last_event >= eventcount) ? "  [all events scored]" : "");
    }
  (void)recalc_aa(comp);
  if ((update_limit > 0) && (update_count >= update_limit))
    {
    if (update_output(update_file))
      update_count = 0;
    }
  return (entered);
  } /* set_score */

/*****************************************************************************
/*            C O M P A R E   F U N C T I O N S   ( q s o r t )
/*
/*  compare_scores orders comp_ptr entries by the combined score of the
/*  current event (global uevent, 1 based; eventcount+1 = all around)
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

  if (!lowscore)
    return (CSCORE(c, e));
  if (e < eventcount)
    return ((CSCORE(c, e) != 0.0) ? CSCORE(c, e) : highscore);
  if (CSCORE(c, e) == 0.0)
    return (highscore * eventcount);        /* no event scored */
  for (t = 0.0, k = 0; k < eventcount; k++)
    t += (CSCORE(c, k) != 0.0) ? CSCORE(c, k) : highscore;
  return (t);
  } /* rank_score */

int compare_scores(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;
  int       e = uevent - 1;
  double    diff;

  if (lowscore)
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
  for (k = 0; k < sort_ptr_len; k++)
    {
    temp = SRANK(k, e);
    next = ((k + 1) < sort_ptr_len) ? SRANK(k + 1, e) : -1.0;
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
    tie = ((temp == last) || (temp == next));
    if (lowscore)                /* a zero is not a tie: it did not compete */
      tie = (competed(sort_ptr[k], e) &&
             ((temp == last) || (((k + 1) < sort_ptr_len) && competed(sort_ptr[k + 1], e) && (temp == next))));
    if (!competed(sort_ptr[k], e))
      SETNILSTR(SPOS(k, e));
    else
      {
      sfx = ((l % 10 == 1) && (l % 100 != 11)) ? "st" :
            ((l % 10 == 2) && (l % 100 != 12)) ? "nd" :
            ((l % 10 == 3) && (l % 100 != 13)) ? "rd" : "th";
      (void)sprintf(SPOS(k, e), "%d%s%s", l, sfx, (tie) ? "T" : "");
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

  for (ev = 1; ev <= (eventcount + 1); ev++)
    {
    if (presort_div_scores(div, subdiv, ev))
      (void)set_position(div, subdiv, ev);
    }
  return (sort_ptr_len);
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
  int        n = (team_scores_count > 0) ? team_scores_count : 3;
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

  if (method == MMETHOD)
    { /* keep only the top n+1 all around scorers */
    int  keep = ((n + 1) < members) ? (n + 1) : members;
    /* simple selection by all around score */
    for (j = 0; j < keep; j++)
      {
      int  best = j;
      for (k = j + 1; k < members; k++)
        if (lowscore ? (rank_score(mlist[k], eventcount) < rank_score(mlist[best], eventcount))
                     : (CSCORE(mlist[k], eventcount) > CSCORE(mlist[best], eventcount)))
          best = k;
      c = mlist[j];
      mlist[j] = mlist[best];
      mlist[best] = c;
      }
    members = keep;
    }

  if (method == AMETHOD)
    {
    for (j = 0; j < members; j++)
      aa[j] = rank_score(mlist[j], eventcount);
    qsort(aa, members, sizeof(double), lowscore ? ts_dbl_asc : ts_dbl_desc);
    used = (n < members) ? n : members;
    for (j = 0; j < used; j++)
      total += aa[j];
    if (lowscore)                     /* a missing team member counts as the high score */
      total += (n - used) * highscore * eventcount;
    if (display)
      (void)tprintf("Team [%d] %s: top %d all around scores total %7.3f\n",
                    team->td_number, team->td_name, used, total);
    }
  else
    { /* EMETHOD and MMETHOD add the top n scores per event */
    for (e = 0; e < eventcount; e++)
      {
      for (j = 0; j < members; j++)
        evs[j] = rank_score(mlist[j], e);
      qsort(evs, members, sizeof(double), lowscore ? ts_dbl_asc : ts_dbl_desc);
      used = (n < members) ? n : members;
      etotal = 0.0;
      for (j = 0; j < used; j++)
        etotal += evs[j];
      if (lowscore)                   /* a missing team member counts as the high score */
        etotal += (n - used) * highscore;
      total += etotal;
      if (display)
        (void)tprintf("Team [%d] %s: %-16s top %d total %7.3f\n",
                      team->td_number, team->td_name, e_names[e], used, etotal);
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
  team_ptr  t = first_team;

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
  comp_ptr  c = first_comp;

  while (IScomp(c))
    {
    if (C_VISIBLE(c))
      {
      count = 0;
      for (k = 0; k < eventcount; k++)
        if (CSCORE(c, k) != 0.0)
          count++;
      if (count != non_zeros)
        {
        reported++;
        if (!tprintf("  %03d %s %s has %d non-zero score%s (expected %d).\n",
                     c->comp_number,
                     c->name,
                     sp1(full_name_len - strlen(c->name) + 1),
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

static int statistics_cmd(char *line, int j)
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
    if (!((tevent > 0) && (tevent <= eventcount + 1)))
      {
      (void)eprintf("Invalid event: %s\n", stoken);
      if (autohelp)
        stat_help();
      return (1);
      }
    }
  paged_count = 0;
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
  (void)printf("File '%s' already exists.  Overwrite it?\n", leaf(filename));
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
/* the template the meet was started from: a full path (TEMplate <file>) or  */
/* a bare name restored from the meet file; empty when none is in use         */
static char  current_template[TLEN * 2] = "";

char *template_base_name(void)
  {
  static char  b[TLEN];
  char        *sl = strrchr(current_template, (int) '/'), *dot;
  (void)strcpy(b, (sl) ? sl + 1 : current_template);
  dot = strrchr(b, (int) '.');
  if (dot && (!strcmp(dot, ".ez2") || !strcmp(dot, ".ez")))
    *dot = '\0';
  return (b);
  } /* template_base_name */

int close_down(void)
  {
  comp_ptr  c, nextc;
  team_ptr  t, nextt;
  div_ptr   d, nextd;

  c = first_comp;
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
  first_comp = ucomp = CNIL;

  t = first_team;
  while (ISteam(t))
    {
    nextt = t->td_next;
    free(t->td_name);
    free(t->td_info);
    free(t);
    t = nextt;
    }
  first_team = uteam = tname = TNIL;

  d = first_div;
  while (ISdiv(d))
    {
    nextd = d->td_next;
    free(d->td_name);
    free(d->td_info);
    free(d);
    d = nextd;
    }
  first_div = udiv = dname = DNIL;

  if (sort_ptr)
    free(sort_ptr);
  sort_ptr = (comp_ptr *) NULL;
  sort_ptr_len = 0;

  divcount = teamcount = 0;
  full_name_len = last_name_len = team_len = div_len = 0;
  first_base = 0;
  needs_to_update = 0;
  update_count = 0;
  current_template[0] = '\0';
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
  update_file = (char *) malloc(strlen("ezscoring.dat") + 1);
  (void)strcpy(update_file, "ezscoring.dat");
  help_filename = (char *) malloc(strlen("ezscoring.hlp") + 1);
  (void)strcpy(help_filename, "ezscoring.hlp");
  host_location = (char *) malloc(1);
  host_location[0] = '\0';
  meet_title = (char *) malloc(1);
  meet_title[0] = '\0';

  (void)strcpy(printer_name, DEFAULT_PRINTER_NAME);
  load_printer_name();                  /* 2.0: the printer chosen last time */
  load_help_mode();                     /* 2.4-r42: short or long help */
  p_fname[0]  = '\0';
  password[0] = '\0';
  buffer[0]   = '\0';
  lineptr = linestart = buffer;

  (void)strcpy(e_names[0], "AA");
  e_names_len[0] = strlen(e_names[0]);
  for (j = 0; j < MAXEVENTS; j++)
    low[j] = 0.0;

  cmdln_info[0] = '\0';
  for (j = 0; j < argc; j++)
    {
    if ((strlen(cmdln_info) + strlen(argv[j]) + 2) < TLEN)
      {
      (void)strcat(cmdln_info, argv[j]);
      (void)strcat(cmdln_info, " ");
      }
    }

#if defined(__APPLE__) && !defined(EZ_IOS)
  /* 2.4-r11: when there is no ezscoring.hlp in the working directory    */
  /* fall back to the copy that lives beside the executable, so the    */
  /* /Applications bundle finds its help no matter where it is run     */
  {
  FILE      *hf = fopen(help_filename, "r");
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
      (void)strcat(exe, "/ezscoring.hlp");
      hf = fopen(exe, "r");
      if (ISfile(hf))
        {
        (void)fclose(hf);
        free(help_filename);
        help_filename = (char *) malloc(strlen(exe) + 1);
        if (ISchar(help_filename))
          (void)strcpy(help_filename, exe);
        }
      }
    }
  }
#endif
  return (1);
  } /* initialize */

/*****************************************************************************
/*            M E E T   F I L E   P A T H S   ( 2 . 4 - r 2 0 )
/*
/*  SAVe / > and REAd / < resolve their file names the same way:
/*    - a name containing '/' is used exactly as given;
/*    - otherwise the file lives in ~/.EZScoring (created when saving);
/*    - saving: no extension means .ez is appended; .ez stays .ez;
/*      any other extension is kept as typed;
/*    - reading: the name is tried as given, then with .ez appended.
/*****************************************************************************/
/* The iPad file system is case sensitive (macOS is not): when a path does   */
/* not exist, look for a file in the same directory whose name differs only  */
/* in letter case and rewrite the path to it.  Returns 1 when path exists.   */
static int path_fix_case(char *path)
  {
  char            dir[TLEN * 2], *slash;
  struct dirent  *e;
  DIR            *d;
  FILE           *f = fopen(path, "r");
  int             found = 0;

  if (ISfile(f))
    {
    (void)fclose(f);
    return (1);
    }
  (void)strcpy(dir, path);
  slash = strrchr(dir, (int) '/');
  if (!ISchar(slash))
    return (0);
  *slash = '\0';
  d = opendir(dir);
  if (!d)
    return (0);
  while (!found && (e = readdir(d)) != NULL)
    if (!strcasecmp(e->d_name, slash + 1))
      {
      (void)sprintf(path, "%s/%s", dir, e->d_name);
      found = 1;
      }
  (void)closedir(d);
  return (found);
  } /* path_fix_case */

static char *resolve_meet_path(char *name, int forsave)
  {
  static char  rbuf[TLEN * 2];
  char         dbuf[TLEN];
  char        *home;
  char        *slash;
  char        *dot;
  FILE        *f;

  if (ISchar(strchr(name, '/')))
    (void)strcpy(rbuf, name);
  else
    {
    home = getenv("HOME");
    (void)sprintf(dbuf, "%s/Meets", (ISchar(home)) ? home : ".");
    if (forsave)
      (void)mkdir(dbuf, 0755);
    (void)sprintf(rbuf, "%s/%s", dbuf, name);
    }
  slash = strrchr(rbuf, (int) '/');
  dot   = strrchr(rbuf, (int) '.');
  if ((!ISchar(dot)) || (ISchar(slash) && (dot < slash)))
    { /* the name has no extension */
    if (forsave)
      (void)strcat(rbuf, ".ez2");
    else
      { /* 2.0: a SQLite meet (.ez2) is preferred; an old text meet (.ez) is imported */
      char  trial[TLEN * 2];
      (void)sprintf(trial, "%s.ez2", rbuf);
      if (path_fix_case(trial))
        (void)strcpy(rbuf, trial);
      else
        {
        (void)strcat(rbuf, ".ez");
        (void)path_fix_case(rbuf);
        }
      }
    }
  else if (!forsave)
    (void)path_fix_case(rbuf);          /* an extension was typed: match its case too */
  return (rbuf);
  } /* resolve_meet_path */

/* 2.4-r36: the last meet read or saved is remembered in               */
/* ~/.EZScoring/.lastmeet (like .printername); '<' alone reloads it.      */
static char *last_meet_path(void)
  {
  static char  path[TLEN];
  char        *home = getenv("HOME");
  (void)sprintf(path, "%s/Meets/.lastmeet", (ISchar(home)) ? home : ".");
  return (path);
  } /* last_meet_path */

static void remember_last_meet(char *meet)
  {
  FILE  *f;
  if (!meetdb_is_db_name(meet))
    return;
  f = fopen(last_meet_path(), "w");
  if (f)
    {
    (void)fprintf(f, "%s\n", meet);
    (void)fclose(f);
    }
  } /* remember_last_meet */

static int last_meet_name(char *out, size_t len)
  {
  FILE  *f = fopen(last_meet_path(), "r");
  int    ok = 0;
  if (f)
    {
    if (fgets(out, (int) len, f))
      {
      out[strcspn(out, "\r\n")] = '\0';
      ok = (out[0] != '\0');
      }
    (void)fclose(f);
    }
  return (ok);
  } /* last_meet_name */

static int save_meet_file(char *name)
  {
  char  *path = resolve_meet_path(name, 1);
  if (update_output(path))
    {
    (void)printf("file '%s' update successful.\n", leaf(path));
    if (meetdb_is_db_name(path))
      { /* 2.0: a saved database becomes the file later saves go to */
      free(update_file);
      update_file = (char *) malloc(strlen(path) + 1);
      (void)strcpy(update_file, path);
      remember_last_meet(path);
      }
    return (1);
    }
  return (0);
  } /* save_meet_file */

/* BACKup [file]: write a copy of the meet (SQLite) without changing the   */
/* working file.  A bare name goes to ~/.EZScoring; no extension gets .bak.  */
/* With no name the working file's name is used with .bak in place of .ez2. */
static int backup_meet_file(char *name)
  {
  static char  nbuf[TLEN * 2];
  char        *slash, *dot, *path;

  if (name)
    {
    (void)strncpy(nbuf, name, sizeof(nbuf) - 5);
    nbuf[sizeof(nbuf) - 5] = '\0';
    slash = strrchr(nbuf, (int) '/');
    dot   = strrchr(nbuf, (int) '.');
    if ((!ISchar(dot)) || (ISchar(slash) && (dot < slash)))
      (void)strcat(nbuf, ".bak");
    path = resolve_meet_path(nbuf, 1);
    }
  else
    {
    if (!strcmp(update_file, "ezscoring.dat"))
      {
      (void)eprintf("No working file yet; give a name: BACKup <name>.\n");
      return (0);
      }
    (void)strncpy(nbuf, update_file, sizeof(nbuf) - 5);
    nbuf[sizeof(nbuf) - 5] = '\0';
    dot = strrchr(nbuf, (int) '.');
    slash = strrchr(nbuf, (int) '/');
    if (ISchar(dot) && !(ISchar(slash) && dot < slash))
      *dot = '\0';
    (void)strcat(nbuf, ".bak");
    path = nbuf;
    }
  if (!check_overwrite(path))
    return (0);
  if (meetdb_save(path))
    {
    (void)printf("backup '%s' written.\n", leaf(path));
    return (1);
    }
  (void)eprintf("backup '%s' failed.\n", leaf(path));
  return (0);
  } /* backup_meet_file */

/* 2.0: save into the working file.  The untouched default name means no  */
/* meet file has been read or saved yet, so a name is asked for.          */
/* returns 1 saved, 0 failed, 2 no name given (nothing saved)             */
static int save_to_working_file(void)
  {
  static char  resp[TLEN];
  static char  stoken[ILEN];
  int          k = 0;

  if (strcmp(update_file, "ezscoring.dat"))
    {
    if (update_output(update_file))
      {
      (void)printf("file '%s' update successful.\n", leaf(update_file));
      return (1);
      }
    return (0);
    }
  (void)printf("Save to file: ");
  (void)fflush(stdout);
  if (!ISchar(fget_data(stdin, resp)) || !gettoken(resp, stoken, &k, 0))
    {
    (void)printf("No file name given. (not done)\n");
    return (2);
    }
  return (save_meet_file(stoken));
  } /* save_to_working_file */

/* 2.4-r24: LISt shows what is stored in the meet file directory */
static int list_meet_files(void)
  {
  int             n, j, shown = 0;
  char            dbuf[TLEN];
  static char     fbuf[TLEN * 2];
  char           *home = getenv("HOME");
  struct dirent **names;
  struct stat     st;
  struct tm      *tmv;
  char            when[24];

  (void)sprintf(dbuf, "%s/Meets", (ISchar(home)) ? home : ".");
  n = scandir(dbuf, &names, NULL, alphasort);
  if (n < 0)
    {
    (void)eprintf("Could not read '%s'.\n", dbuf);
    return (0);
    }
  (void)tprintf("Meet files in %s:\n", dbuf);
  for (j = 0; j < n; j++)
    {
    { /* 2.0: only meet files: .ez2 (database) and .ez (old text) */
    size_t  nl = strlen(names[j]->d_name);
    int     is_meet = (names[j]->d_name[0] != '.') &&
                      ((nl > 4 && !strcmp(names[j]->d_name + nl - 4, ".ez2")) ||
                       (nl > 3 && !strcmp(names[j]->d_name + nl - 3, ".ez")));
    if (is_meet)
      {
      (void)sprintf(fbuf, "%s/%s", dbuf, names[j]->d_name);
      when[0] = '\0';
      if (!stat(fbuf, &st))
        {
        tmv = localtime(&st.st_mtime);
        (void)strftime(when, sizeof(when), "%Y-%m-%d %H:%M", tmv);
        (void)tprintf("  %-28s %8ld  %s\n",
                      names[j]->d_name, (long) st.st_size, when);
        shown++;
        }
      }
    }
    free(names[j]);
    }
  free(names);
  if (!shown)
    (void)tprintf("  (no files yet - SAVe creates them)\n");
  else
    (void)tprintf("REAd <name> (or < <name>) loads one; .ez2 is tried first, then .ez.  TEMplate lists templates.\n");
  return (shown);
  } /* list_meet_files */


/* 2.0: TEMplate -list shows the templates in ~/.EZScoring/templates */
static int name_cmp(const void *a, const void *b)
  {
  return (strcasecmp(*(char * const *) a, *(char * const *) b));
  } /* name_cmp */

/* the visible file names in a directory, sorted alphabetically; returns the */
/* count and the caller frees each name                                       */
static int sorted_names(char *dir, char *names[], int max)
  {
  DIR            *d = opendir(dir);
  struct dirent  *e;
  int             n = 0;

  if (!d)
    return (0);
  while (n < max && (e = readdir(d)) != NULL)
    if (e->d_name[0] != '.' && (names[n] = strdup(e->d_name)) != NULL)
      n++;
  (void)closedir(d);
  qsort(names, (size_t) n, sizeof(char *), name_cmp);
  return (n);
  } /* sorted_names */

static void list_templates(void)
  {
  char   dir[TLEN], *home = getenv("HOME"), *names[512];
  int    n, j;

  (void)sprintf(dir, "%s/Meets/templates", (ISchar(home)) ? home : ".");
  n = sorted_names(dir, names, 512);
  for (j = 0; j < n; j++)
    {
    char *dot = strrchr(names[j], (int) '.');
    int   len = (int) (dot ? dot - names[j] : (long) strlen(names[j]));
    if (!j)
      (void)printf("Templates available (in %s):\n", dir);
    (void)printf("  %.*s%s%s\n", len, names[j],
                 (dot && !strcmp(dot, ".ez")) ? "  (text)" : "",
                 (current_template[0] && !strncmp(template_base_name(), names[j], len) &&
                  strlen(template_base_name()) == (size_t) len) ? "  <- in use" : "");
    free(names[j]);
    }
  if (!n)
    (void)printf("No templates in %s.\n", dir);
  else
    (void)printf("TEMplate <name> starts a new meet from one; TEMplate -show prints the template in use.\n");
  } /* list_templates */

/* 2.0: TEMplate -save [name] writes the setup of the current meet (events,   */
/* divisions, teams, title, scoring, high score, competitor format, aliases)  */
/* as a template, without competitors or scores.  With no name the template   */
/* in use is updated.  An existing template is replaced after you confirm.    */
static int find_template(char *name, char *path);

static int save_template_file(char *name)
  {
  char   path[TLEN * 2], dir[TLEN], *home = getenv("HOME");
  FILE  *f;

  (void)sprintf(dir, "%s/Meets/templates", (ISchar(home)) ? home : ".");
  if (ISchar(name))
    {
    if (ISchar(strchr(name, '/')))
      (void)strcpy(path, name);
    else
      (void)sprintf(path, "%s/%s", dir, name);
    }
  else if (current_template[0])
    {
    if (ISchar(strchr(current_template, '/')))
      (void)strcpy(path, current_template);
    else if (!find_template(current_template, path))
      (void)sprintf(path, "%s/%s", dir, current_template);
    }
  else
    return (eprintf("Template name required (no template is in use to update).\n"));
  if (!meetdb_is_db_name(path))
    {
    char *dot = strrchr(path, (int) '.');
    char *sl  = strrchr(path, (int) '/');
    if (dot && sl && dot > sl)
      *dot = '\0';                      /* a template is always a .ez2 database */
    (void)strcat(path, ".ez2");
    }
  if (!ISdiv(first_div) && !eventcount)
    return (eprintf("The meet has no events or divisions to save as a template.\n"));
  (void)mkdir(dir, 0755);
  f = fopen(path, "r");
  if (ISfile(f))
    {
    (void)fclose(f);
    (void)printf("Template '%s' exists.  Replace it with this meet's setup?\n", leaf(path));
    if (!continue_y_n())
      {
      (void)printf("Template not saved.\n");
      return (0);
      }
    }
  if (!write_template_text(path))        /* plain text, editable, .ez2 extension */
    return (0);
  (void)printf("Template saved: %s  (%d events, %d divisions, %d teams; no competitors)\n",
               path, eventcount, divcount, teamcount);
  return (1);
  } /* save_template_file */

/* 2.0: TEMplate with no name prints the template the meet was started from */
static int find_template(char *name, char *path);

static void show_template(void)
  {
  static char  line[TLEN];
  char         tpath[TLEN * 2];
  FILE        *f;

  if (!current_template[0])
    {
    (void)printf("No template is defined.  TEMplate -list shows the templates available; TEMplate <name> starts a new meet from one.\n");
    return;
    }
  (void)strcpy(tpath, current_template);
  if (!ISchar(strchr(tpath, '/')) && !find_template(current_template, tpath))
    {
    (void)printf("Template: %s  (the template file was not found; this meet keeps its own copy of the setup)\n",
                 current_template);
    return;
    }
  (void)printf("Template: %s\n", tpath);
  if (meetdb_is_db_name(tpath) && meetdb_is_sqlite(tpath))
    {
    if (!meetdb_describe(tpath))
      (void)eprintf("Template '%s' could not be read.\n", leaf(tpath));
    return;
    }
  f = fopen(tpath, "r");
  if (!ISfile(f))
    {
    (void)eprintf("Template '%s' could not be read.\n", leaf(tpath));
    return;
    }
  while (ISchar(fget_data(f, line)))   /* the setup lines, not the competitors */
    if (line[0] == 'e' || line[0] == 'd' || line[0] == 't' ||
        !strncmp(line, "meet", 4) || !strncmp(line, "host", 4) ||
        !strncmp(line, "method", 6) || !strncmp(line, "seed", 4) ||
        !strncmp(line, "highscore", 9) || !strncmp(line, "fields", 6) ||
        !strncmp(line, "alias", 5))
      (void)tprintf("  %s\n", line);
  (void)fclose(f);
  } /* show_template */

/* EXAmples [name]: the ready-made example meets in ~/.EZScoring/examples.     */
/* With no name (or -list) it lists them; with a name it shows that example's */
/* setup and counts.  Nothing is loaded and no meet is changed.               */
static void examples_dir(char *dir)
  {
  char  *home = getenv("HOME");
  (void)sprintf(dir, "%s/Meets/examples", (ISchar(home)) ? home : ".");
  } /* examples_dir */

static void list_examples(void)
  {
  char   dir[TLEN], *names[512];
  int    n, j;

  examples_dir(dir);
  n = sorted_names(dir, names, 512);
  for (j = 0; j < n; j++)
    {
    char *dot = strrchr(names[j], (int) '.');
    int   len = (int) (dot ? dot - names[j] : (long) strlen(names[j]));
    if (!j)
      (void)printf("Examples available (in %s):\n", dir);
    (void)printf("  %.*s\n", len, names[j]);
    free(names[j]);
    }
  if (!n)
    (void)printf("No examples in %s.\n", dir);
  else
    (void)printf("These are example templates with scores.  EXAmples <name> shows one.\n");
  } /* list_examples */

static int start_meet_from(char *path);

static void show_example(char *name, int install)
  {
  static char  line[TLEN];
  char         dir[TLEN], path[TLEN * 2];
  char        *ext[3] = { ".ez2", ".ez", "" };
  FILE        *f = NULL;
  int          e, comps = 0, scored = 0, nn = 0, k;
  char        *notes[64];               /* 2.4-r51: the example's #! lines */

  examples_dir(dir);
  for (e = 0; e < 3 && !ISfile(f); e++)
    {
    (void)sprintf(path, "%s/%s%s", dir, name, ext[e]);
    if (path_fix_case(path))
      f = fopen(path, "r");
    }
  if (!ISfile(f))
    {
    (void)eprintf("Example '%s' not found.  EXAmples -list shows the examples available.\n", name);
    return;
    }
  (void)fclose(f);
  (void)printf("Example: %s\n", path);
  if (meetdb_is_db_name(path) && meetdb_is_sqlite(path))
    {
    if (!meetdb_describe(path))
      (void)eprintf("Example '%s' could not be read.\n", leaf(path));
    return;
    }
  f = fopen(path, "r");
  if (!ISfile(f))
    {
    (void)eprintf("Example '%s' could not be read.\n", leaf(path));
    return;
    }
  while (ISchar(fget_data(f, line)))   /* the setup lines, then a count of the competitors */
    {
    if (line[0] == '#' && line[1] == '!' && nn < 64)
      {
      notes[nn] = (char *) malloc(strlen(line) + 1);
      if (notes[nn])
        (void)strcpy(notes[nn++], line + 2 + (line[2] == ' '));
      }
    else if (line[0] == 'e' || line[0] == 'd' || line[0] == 't' ||
        !strncmp(line, "meet", 4) || !strncmp(line, "host", 4) ||
        !strncmp(line, "method", 6) || !strncmp(line, "seed", 4) ||
        !strncmp(line, "highscore", 9) || !strncmp(line, "fields", 6) ||
        !strncmp(line, "alias", 5))
      {
      if (line[0] != 'c')
        (void)tprintf("  %s\n", line);
      }
    else if (line[0] == 'c' && isspace((unsigned char) line[1]))
      {
      char  *q = strrchr(line, (int) '"');
      int    j = 0, n = 0;
      static char  tk[ILEN];
      comps++;                           /* after the name: comp# then the scores */
      if (ISchar(q))
        while (gettoken(q + 1, tk, &j, 0))
          n++;
      if (n > 1)
        scored++;
      }
    }
  (void)fclose(f);
  (void)printf("  %d competitors, %d with scores\n", comps, scored);
  (void)printf("# To load it as a meet:  < %s\n", path);
  for (k = 0; k < nn; k++)
    {
    (void)printf("# %s\n", notes[k]);
    free(notes[k]);
    }
  if (install)                          /* 2.4-r52: EXAmples <name> -install */
    (void)start_meet_from(path);
  } /* show_example */

/* 2.0: EXPort -template [file].  With a file name the meet's setup (what a   */
/* template holds: events, divisions, teams, title, scoring, aliases; no      */
/* competitors or scores) is written there as plain text.  With no name the   */
/* template in use is shown, or, when none is defined, the setup that could   */
/* be saved as a template.                                                    */
int export_template(char *name)
  {
  if (name)
    {
    if (!eventcount && !divcount)
      return (eprintf("The meet has no events or divisions to write as a template.\n"));
    if (!write_template_text(name))
      return (0);
    (void)printf("Template written to %s  (%d events, %d divisions, %d teams; no competitors)\n",
                 name, eventcount, divcount, teamcount);
    return (1);
    }
  if (current_template[0])
    {
    show_template();
    return (1);
    }
  (void)tprintf("No template is defined.  This setup could be saved as one (TEMplate -save <name>\nor EXPort -template <file>):\n");
  return (show_template_setup());
  } /* export_template */

/* 2.0: a new meet starts empty: no competitors, divisions, teams or     */
/* events; no title, aliases or competitor format; high score back to 10; */
/* and no working file, so the first save asks for a name.                */
static void new_meet_state(void)
  {
  (void)close_down();
  eventcount = 0;
  (void)strcpy(e_names[0], "AA");
  e_names_len[0] = strlen(e_names[0]);
  free(meet_title);
  meet_title = (char *) malloc(1);
  meet_title[0] = '\0';
  free(host_location);
  host_location = (char *) malloc(1);
  host_location[0] = '\0';
  highscore = 10.0;
  lowscore = 0;
  while (alias_head)
    (void)unalias(alias_head->name);
  cformat_restore("");
  free(update_file);
  update_file = (char *) malloc(strlen("ezscoring.dat") + 1);
  (void)strcpy(update_file, "ezscoring.dat");
  needs_to_update = 0;
  } /* new_meet_state */

/* 2.0: TEMplate <file> starts a new meet from a template file.  The      */
/* template is any meet file (.ez2 or .ez), normally saved without         */
/* competitors; it is read into an empty meet and is never changed.       */
/* 2.0: a bare template name is looked for in ~/.EZScoring/templates      */
/* (.ez2, then .ez, then exactly as typed); returns 1 and the path if found */
/* 2.0: TEMplate -delete <name> removes a template file (never a meet) */
static int delete_template_file(char *name)
  {
  char  path[TLEN * 2], cpath[TLEN * 2];
  int   in_use = 0;

  if (ISchar(strchr(name, '/')) || !find_template(name, path))
    return (eprintf("No template named '%s' (TEMplate -list shows them).\n", name));
  if (current_template[0] &&
      (ISchar(strchr(current_template, '/')) ? !strcmp(current_template, path)
       : (find_template(current_template, cpath) && !strcmp(cpath, path))))
    in_use = 1;
  (void)printf("Delete template '%s'%s?  This cannot be undone.\n", leaf(path),
               in_use ? " (the template this meet uses)" : "");
  if (!continue_y_n())
    {
    (void)printf("Template not deleted.\n");
    return (0);
    }
  if (unlink(path))
    return (eprintf("Could not delete '%s'.\n", leaf(path)));
  if (in_use)
    {
    current_template[0] = '\0';
    needs_to_update = 1;
    }
  (void)printf("Template deleted: %s\n", path);
  return (1);
  } /* delete_template_file */

/* 2.0: MATches lists every saved meet in ~/.EZScoring, the current one marked */
static int compare_names(const void *a, const void *b)
  {
  return (strcmp(*(char * const *) a, *(char * const *) b));
  } /* compare_names */

static void list_matches(void)
  {
  char            dir[TLEN], path[TLEN * 2], title[80], *names[512];
  char           *home = getenv("HOME");
  DIR            *d;
  struct dirent  *e;
  int             n = 0, i, ncomp, sql;

  (void)sprintf(dir, "%s/Meets", (ISchar(home)) ? home : ".");
  d = opendir(dir);
  if (d)
    {
    while ((e = readdir(d)) != NULL && n < 512)
      {
      char *dot = strrchr(e->d_name, (int) '.');
      if (e->d_name[0] != '.' && dot && (!strcmp(dot, ".ez2") || !strcmp(dot, ".ez")))
        names[n++] = strdup(e->d_name);
      }
    (void)closedir(d);
    }
  if (!n)
    {
    (void)printf("No matches saved in %s.\n", dir);
    return;
    }
  qsort(names, (size_t) n, sizeof(char *), compare_names);
  (void)printf("Matches (in %s):\n", dir);
  for (i = 0; i < n; i++)
    {
    char *dot = strrchr(names[i], (int) '.');
    int   len = (int) (dot - names[i]);
    int   current = 0;

    (void)sprintf(path, "%s/%s", dir, names[i]);
    if (ISchar(update_file) && strcmp(update_file, "ezscoring.dat"))
      {
      char *base = strrchr(update_file, (int) '/');
      current = !strcmp(base ? base + 1 : update_file, names[i]);
      }
    title[0] = '\0';
    ncomp = 0;
    sql = meetdb_is_sqlite(path);
    if (sql)
      (void)meetdb_summary(path, title, (int) sizeof(title), &ncomp);
    (void)printf("  %-16.*s", len, names[i]);
    { /* when the file was last saved: yymmdd:hhmmss */
    struct stat  sb;
    char         when[16] = "";
    if (!stat(path, &sb))
      (void)strftime(when, sizeof(when), "%y%m%d:%H%M%S", localtime(&sb.st_mtime));
    (void)printf(" %s", when);
    }
    if (sql)
      (void)printf(" %3d competitors  %s", ncomp, title);
    else
      (void)printf(" (text file)");
    (void)printf("%s\n", current ? "  <- current" : "");
    free(names[i]);
    }
  (void)printf("REAd <name> opens one.\n");
  } /* list_matches */

static int find_template(char *name, char *path)
  {
  char  *home = getenv("HOME");
  char  *ext[3] = { ".ez2", ".ez", "" };
  FILE  *f;
  int    e;

  if (ISchar(strchr(name, '/')))
    return (0);
  for (e = 0; e < 3; e++)
    {
    (void)sprintf(path, "%s/Meets/templates/%s%s", (ISchar(home)) ? home : ".", name, ext[e]);
    (void)f;
    if (path_fix_case(path))
      return (1);
    }
  path[0] = '\0';
  return (0);
  } /* find_template */

static int template_meet_file(char *name)
  {
  static char  qbuf[(TLEN * 2) + 4];
  char         path[TLEN * 2];
  FILE        *f;

  path[0] = '\0';
  (void)find_template(name, path);
  if (!path[0])
    (void)strcpy(path, resolve_meet_path(name, 0));
  f = fopen(path, "r");
  if (!ISfile(f))
    {
    (void)eprintf("Template '%s' not found.\n", name);
    return (0);
    }
  (void)fclose(f);
  return (start_meet_from(path));
  } /* template_meet_file */

/* 2.4-r52: start a new meet from a template or example file.             */
static int start_meet_from(char *path)
  {
  static char  qbuf[(TLEN * 2) + 4];

  if (needs_to_update)
    {
    (void)ez_wprintf("The current meet has unsaved changes.  Discard it and start from the template?\n");
    if (!continue_y_n())
      {
      (void)printf("Template not loaded.\n");
      return (0);
      }
    }
  new_meet_state();
  (void)sprintf(qbuf, "\"%s\"", path);
  if (!process_file(qbuf))
    return (0);
  free(update_file);                    /* the template itself is never the working file */
  update_file = (char *) malloc(strlen("ezscoring.dat") + 1);
  (void)strcpy(update_file, "ezscoring.dat");
  needs_to_update = 0;                  /* nothing to save until the meet is changed */
  (void)strcpy(current_template, path);
  (void)printf("New meet started from template '%s'.  SAVe <name> to keep it.\n", leaf(path));
  return (1);
  } /* start_meet_from */

/* 2.0: after REAd the meet's database is the working file.  A .ez2 is    */
/* already one; a text meet (.ez) is saved at once as a .ez2 of the same   */
/* name in ~/.EZScoring.  update_file then names the database, so SAVe,    */
/* '>', purge and the quit prompt all save into it.                        */
static int read_meet_file(char *name)
  {
  static char  qbuf[(TLEN * 2) + 4];
  char         path[TLEN * 2], dbp[TLEN * 2], *slash, *dot, *home;
  FILE        *f;
  int          rc;

  int          locked = (current_template[0] != '\0');

  (void)strcpy(path, resolve_meet_path(name, 0));
  (void)sprintf(qbuf, "\"%s\"", path);
  rc = process_file(qbuf);
  if (!rc)
    return (rc);
  if (locked)
    {
    (void)printf("Template in use: the file's setup replaced the template's where they differ (the template file is unchanged).  TEMplate -save updates the template from the current setup.\n");
    needs_to_update = 1;                /* merged into the open meet; saved with it */
    return (rc);
    }
  current_template[0] = '\0';
  if (meetdb_is_db_name(path) && !meetdb_is_sqlite(path))
    { /* a text .ez2 (a template or a hand-written meet): read, but never made the working file */
    (void)printf("'%s' is a text file; it was read but is not the working file.  SAVe <name> to save this meet.\n", leaf(path));
    needs_to_update = 1;
    return (rc);
    }
  if (meetdb_is_db_name(path) && meetdb_template[0])
    (void)strcpy(current_template, meetdb_template);   /* the meet remembers its template */
  if (meetdb_is_db_name(path))
    (void)strcpy(dbp, path);
  else
    {
    home = getenv("HOME");
    slash = strrchr(path, (int) '/');
    (void)sprintf(dbp, "%s/Meets", (ISchar(home)) ? home : ".");
    (void)mkdir(dbp, 0755);
    (void)sprintf(dbp + strlen(dbp), "/%s", (slash) ? slash + 1 : path);
    dot = strrchr(dbp, (int) '.');
    if (ISchar(dot) && (dot > strrchr(dbp, (int) '/')))
      *dot = '\0';
    (void)strcat(dbp, ".ez2");
    f = fopen(dbp, "r");
    if (ISfile(f))
      {
      (void)fclose(f);
      (void)printf("'%s' already exists.  Replace it with this meet?\n", leaf(dbp));
      if (!continue_y_n())
        {
        (void)printf("Not saved; the meet was read but the database is unchanged.\n");
        return (rc);
        }
      }
    }
  free(update_file);                    /* naming it first skips the overwrite prompt */
  update_file = (char *) malloc(strlen(dbp) + 1);
  (void)strcpy(update_file, dbp);
  if (!meetdb_is_db_name(path))
    {
    if (update_output(dbp))
      (void)printf("meet saved to database '%s'.\n", leaf(dbp));
    }
  needs_to_update = 0;
  remember_last_meet(update_file);
  return (rc);
  } /* read_meet_file */

/* 2.4-r42: HELPMode [short|long]: short help prints only the first         */
/* sentence of a topic; the choice is remembered in Meets/.helpmode.        */
static char *help_mode_path(void)
  {
  static char  path[TLEN];
  char        *home = getenv("HOME");
  (void)sprintf(path, "%s/Meets/.helpmode", (ISchar(home)) ? home : ".");
  return (path);
  } /* help_mode_path */

static void load_help_mode(void)
  {
  FILE  *f = fopen(help_mode_path(), "r");
  char   w[16];
  if (f)
    {
    if (fgets(w, sizeof w, f))
      help_short = (!strncmp(w, "short", 5));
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
      help_short = 1;
    else if (!strncmp(mtok, "long", MAX(strlen(mtok), 1)))
      help_short = 0;
    else
      {
      (void)eprintf("HELPMode short or long expected, not '%s'.\n", mtok);
      return (0);
      }
    }
  else
    help_short = !help_short;              /* no word: toggle */
  f = fopen(help_mode_path(), "w");
  if (f)
    {
    (void)fprintf(f, "%s\n", (help_short) ? "short" : "long");
    (void)fclose(f);
    }
  (void)printf("Help is now %s.%s\n", (help_short) ? "short (first sentence of each topic)" : "long (full text)",
               (help_short) ? "  HELPMode long shows everything." : "");
  return (1);
  } /* help_mode_cmd */

/* 2.4-r41: ZEROscores [d <div#>...|t <team#>...|<comp#>...] sets the event   */
/* scores (and the all around) to zero.  With nothing after it, everyone in    */
/* the meet.  It asks first; the competitors, teams and divisions are kept.    */
static int zero_scores_cmd(char *line, int j)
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
  for (c = first_comp; IScomp(c); c = c->next_comp)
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
  for (c = first_comp; IScomp(c); c = c->next_comp)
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
    for (ev = 0; ev <= eventcount; ev++)
      {
      DSCORE(c, ev) = 0.0;
      OSCORE(c, ev) = 0.0;
      }
    c->last_event = 0;
    }
  needs_to_update = 1;
  update_count++;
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
  int       ev = (about_ev < 0) ? eventcount : about_ev;
  double    diff = CSCORE(b, ev) - CSCORE(a, ev);

  if (lowscore)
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
  return ((about_ev < 0) ? eventcount : about_ev);
  } /* about_idx */

static char *about_label(void)
  {
  return ((about_ev < 0 || about_ev >= eventcount) ? "AA" : e_names[about_ev]);
  } /* about_label */

static int about_cmd(char *line, int j)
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
    if (autohelp)
      (void)send_help("about");
    return (1);
    }
  (void)lowercase(atoken);
  if ((strlen(atoken) != 1) ||
      ((atoken[0] != 'c') && (atoken[0] != 't') && (atoken[0] != 'd')))
    {
    (void)eprintf("Expected c, t or d in '%s'.\n", atoken);
    if (autohelp)
      (void)send_help("about");
    return (1);
    }
  which = atoken[0];
  if (!gettoken(line, atoken, &j, 0))
    {
    (void)eprintf("%s number required.\n",
                  (which == 'c') ? "Competitor" :
                  (which == 't') ? "Team" : "Division");
    if (autohelp)
      (void)send_help("about");
    return (1);
    }
  (void)capture_sub(atoken, &item, &sub);
  paged_count = 0;
  switch (which)
    {
  case 'c' :
    SETucomp(item);
    if (!IScomp(ucomp))
      {
      (void)eprintf("Competitor %d is not found.\n", item);
      return (1);
      }
    c = ucomp;   /* set_div_positions walks the global ucomp to NULL  */
    (void)set_div_positions(c->div_info->td_number,
                            c->div_info->td_subnumber);
    (void)display_events(c);
    (void)tprintf("     last event entered: %d   [%sVISIBLE]\n",
                  c->last_event, (C_VISIBLE(c)) ? "" : "IN");
    break;
  case 't' :
    SETuteam(item, 0);
    if (!ISteam(uteam))
      {
      (void)eprintf("Team %d is not found.\n", item);
      return (1);
      }
    tv = uteam;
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
      for (ld = first_div; ISdiv(ld); ld = ld->td_next)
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
                      sp1(full_name_len - strlen(c->name)),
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
    if (!ISdiv(udiv))
      {
      (void)eprintf("Division [%d.%d] is not found.\n", item, sub);
      return (1);
      }
    dv = udiv;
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
                      sp1(full_name_len - strlen(c->name)),
                      c->team_info->td_name,
                      sp2(team_len - strlen(c->team_info->td_name)),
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
  e1 = e2 = (event > 0) ? event : eventcount + 1;
  if (all)
    {
    e1 = 1;
    e2 = eventcount + 1;
    }
  (void)sprintf(tline, "t %d", teamno);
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
  e1 = e2 = (event > 0) ? event : eventcount + 1;
  if (all)
    {
    e1 = 1;
    e2 = eventcount + 1;
    }
  (void)sprintf(dline, "d %d.%d", div, sub);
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

/* 2.4-r25: DELete removes a stored file, after asking */
static int del_meet_file(char *name)
  {
  char  *path = resolve_meet_path(name, 0);
  FILE  *f = fopen(path, "r");

  if (!ISfile(f))
    {
    (void)eprintf("File '%s' not found.\n", leaf(path));
    return (0);
    }
  (void)fclose(f);
  (void)printf("Delete '%s'?\n", leaf(path));
  if (!continue_y_n())
    {
    (void)printf("Not deleted.\n");
    return (0);
    }
  if (remove(path))
    {
    (void)eprintf("Could not delete '%s'.\n", leaf(path));
    return (0);
    }
  (void)printf("'%s' deleted.\n", leaf(path));
  return (1);
  } /* del_meet_file */

/*  SAVe and REAd keywords, handled ahead of process_keyword because   */
/*  keyword.c has an older 'read' that bypasses path resolution.       */
static int meet_file_cmd(char *line)
  {
  int          j = 0;
  static char  mtoken[ILEN];

  if (!gettoken(line, mtoken, &j, 0))
    return (0);
  (void)lowercase(mtoken);
  if (!strncmp(mtoken, "save", MAX(strlen(mtoken), 3)))
    {
    if (!gettoken(line, mtoken, &j, 0))
      { /* no name given: save into the working file (asks for a name if none) */
      (void)save_to_working_file();
      return (1);
      }
    (void)save_meet_file(mtoken);
    return (1);
    }
  if (!strncmp(mtoken, "backup", MAX(strlen(mtoken), 4)))
    {
    if (gettoken(line, mtoken, &j, 0))
      (void)backup_meet_file(mtoken);
    else
      (void)backup_meet_file((char *) NULL);
    return (1);
    }
  if (!strncmp(mtoken, "matches", MAX(strlen(mtoken), 3)))
    {
    list_matches();
    return (1);
    }
  if (!strncmp(mtoken, "template", MAX(strlen(mtoken), 3)))
    {
    if (gettoken(line, mtoken, &j, 0))
      {
      if (!strcmp(mtoken, "-list"))
        list_templates();
      else if (!strcmp(mtoken, "-show"))
        show_template();
      else if (!strcmp(mtoken, "-save"))
        {
        if (gettoken(line, mtoken, &j, 0))
          (void)save_template_file(mtoken);
        else
          (void)save_template_file((char *) NULL);
        }
      else if (!strcmp(mtoken, "-delete"))
        {
        if (gettoken(line, mtoken, &j, 0))
          (void)delete_template_file(mtoken);
        else
          (void)eprintf("Template name required: TEMplate -delete <name>.\n");
        }
      else if (!strcmp(mtoken, "-forget"))
        { /* release the template: the meet no longer records one */
        if (!current_template[0])
          (void)printf("No template is defined.\n");
        else
          {
          current_template[0] = '\0';
          needs_to_update = 1;
          (void)printf("Template forgotten: no template is defined now; reading a file loads its setup as well.\n");
          }
        }
      else
        (void)template_meet_file(mtoken);
      }
    else if (current_template[0])
      { /* no name: the template in use if there is one, else those available */
      show_template();
      (void)printf("TEMplate -list shows the templates available.\n");
      }
    else
      {
      (void)printf("No template is defined.\n");
      list_templates();
      }
    return (1);
    }
  if (!strncmp(mtoken, "examples", MAX(strlen(mtoken), 3)))
    {
    if (!gettoken(line, mtoken, &j, 0) || !strcmp(mtoken, "-list"))
      list_examples();
    else
      {
      char  opt[ILEN];
      int   inst = (gettoken(line, opt, &j, 0) && !strncmp(opt, "-install", MAX(strlen(opt), 2)));
      show_example(mtoken, inst);
      }
    return (1);
    }
  if (!strncmp(mtoken, "read", MAX(strlen(mtoken), 3)))
    {
    if (gettoken(line, mtoken, &j, 0))
      (void)read_meet_file(mtoken);
    else
      (void)eprintf("File name required.\n");
    return (1);
    }
  return (0);
  } /* meet_file_cmd */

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
  (void)sprintf(pbuf, "%d\n", (int) getpid());
  (void)ftruncate(lock_fd, 0);
  (void)write(lock_fd, pbuf, strlen(pbuf));
#endif
  } /* acquire_instance_lock */

/*****************************************************************************
/*            Q U I T _ S E Q U E N C E
/*****************************************************************************/
static int quit_sequence(void)
  {
  if (needs_to_update)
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
    f = fopen(help_filename, "r");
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
  (void)sprintf(buf, "%s%s%s", names[hit[0]], (line[rest_offset]) ? " " : "", line + rest_offset);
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
    if (gettoken(b + 1, utoken, &j, 0))
      (void)read_meet_file(utoken);     /* same path rules as REAd */
    else if (last_meet_name(utoken, sizeof utoken))
      { /* 2.4-r37: '<' alone offers the last meet read or saved; Return reads it */
      static char  sbuf[TLEN * 2 + 4];
      char        *nm = utoken, *dot;
      { /* 2.4-r40: a meet inside the meet folder shows by name; match the folder by */
        /* its name (the path may be spelled /private/var... or /var...)             */
        char  *m = strstr(nm, "/Meets/");
        if (!m)
          m = strstr(nm, "/.EZScoring/");
        if (m)
          nm = strchr(m + 1, '/') + 1;
      }
      dot = strrchr(nm, (int) '.');
      if (ISchar(dot) && !strcmp(dot, ".ez2") && nm == utoken + (nm - utoken) && !strchr(nm, '/'))
        *dot = '\0';
      (void)printf("Did you mean \"< %s\"?\n", nm);
      (void)sprintf(sbuf, "< %s", nm);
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
    if (gettoken(b + 1, utoken, &j, 0))
      (void)save_meet_file(utoken);     /* same path rules as SAVe */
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
      (void)gettoken(b, utoken, &j, 0);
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
      SETucomp(atoi(utoken));
      if (IScomp(ucomp))
        (void)set_score(ucomp, b + j);
      else
        (void)eprintf("Competitor %s is not found.\n", utoken);
      }
    else
      {
      j = 0;
      (void)gettoken(b, utoken, &j, 0);
      (void)lowercase(utoken);
      if (!strncmp(utoken, "statistics", MAX(strlen(utoken), 4)))
        (void)statistics_cmd(b, j);
      else if (!strncmp(utoken, "list", MAX(strlen(utoken), 3)))
        (void)list_meet_files();
      else if (!strncmp(utoken, "delfile", MAX(strlen(utoken), 3)))
        {
        if (gettoken(b, utoken, &j, 0))
          (void)del_meet_file(utoken);
        else
          (void)eprintf("File name required.\n");
        }
      else if (!strncmp(utoken, "about", MAX(strlen(utoken), 2)))
        (void)about_cmd(b, j);
      else if (!strncmp(utoken, "helpmode", MAX(strlen(utoken), 5)))
        (void)help_mode_cmd(b, j);          /* 2.4-r42 */
      else if (!strncmp(utoken, "zeroscores", MAX(strlen(utoken), 4)))
        (void)zero_scores_cmd(b, j);        /* 2.4-r41 */
      else if (!strncmp(utoken, "events", MAX(strlen(utoken), 2)))
        { /* 2.4-r8: EVent(s) is accepted as the word form of 'e';     */
          /* editcmd alone would read the 'vent' as event number 0     */
        static char ebuf[TLEN];
        (void)sprintf(ebuf, "e %s", b + j);
        (void)editcmd(ebuf);
        }
      else if (!strncmp(utoken, "comp", MAX(strlen(utoken), 4)) ||
               !strncmp(utoken, "scratch", MAX(strlen(utoken), 3)))
        { /* 2.4: COMP is the word form of 'c' and SCRatch of 'x' */
        static char wbuf[TLEN];
        (void)sprintf(wbuf, "%c %s", (utoken[0] == 'c') ? 'c' : 'x', b + j);
        (void)editcmd(wbuf);
        }
      else if ((strlen(utoken) > 1) && (utoken[0] != '#') && (utoken[0] != '?') &&
               !(strlen(utoken) >= 4 && !strncmp("fields", utoken, strlen(utoken))))
        {
        if (!search_for(b))     /* 2.0: not a command: search for it, as '/ <text>' */
          suggest_command(b, utoken, j);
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
  lineptr = linestart = buffer;
  paged_count = 0;
  if (!cmd[0])
    return (0);
  expanded = alias_expand(cmd);
  if (expanded != cmd)
    {
    (void)strcpy(cmd, expanded);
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
        (void)strcpy(line, seg);    /* the engine's own routines read the global line buffer */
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
    (void)sprintf(buffer, "\"%s\"", argv[2]);
    if (!process_file(buffer))
      return (1);
    (void)strcpy(base, (argc > 3) ? argv[3] : ((sl = strrchr(argv[2], '/')) ? sl + 1 : argv[2]));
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
    (void)sprintf(buffer, "%s", argv[j]);
    (void)process_file(buffer);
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
      (void)strncpy(buffer, eline, TLEN - 1);
      buffer[TLEN - 1] = '\0';
      if (buffer[0])
        add_history(buffer);
      free(eline);
      }
    else
#endif
      { /* piped or redirected input reads plainly; no prompt is       */
        /* printed (2.4-r17) - the GUI window has its own input field  */
      if (!ISchar(fget_data(stdin, buffer)))
        {
        (void)quit_sequence();
        break;
        }
      }
    if (run_typed_line(buffer))
      break;
    }
  return (0);
  } /* main */
