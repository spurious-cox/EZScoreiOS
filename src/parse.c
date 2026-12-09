/*****************************************************************************
/*  parse.c -- EZScoring engine: tokens, name search and aliases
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
      (void)ez_sprintf(hbuf, "%s%s", home, tok + 1);
      (void)ez_strcpy_n(tok, TLEN, hbuf);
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
    if (num && IScomp(ez.ucomp))
      {
      (void)tprintf("  %03d %s of t[%d] '%s' in d[%d.%d] '%s'\n",
                    ez.ucomp->comp_number, ez.ucomp->name, ez.ucomp->team_info->td_number, ez.ucomp->team_info->td_name,
                    ez.ucomp->div_info->td_number, ez.ucomp->div_info->td_subnumber,
                    ez.ucomp->div_info->td_name);
      return (1);
      }
    }
  ez.ucomp = ez.first_comp;
  while (IScomp(ez.ucomp))
    {
    if (ISchar(my_strstr(ez.ucomp->name, str)))
      {
      found++;
      if (!tprintf("  %03d %s of t[%d] '%s' in d[%d.%d] '%s'\n",
                   ez.ucomp->comp_number,
                   ez.ucomp->name,
                   ez.ucomp->team_info->td_number,
                   ez.ucomp->team_info->td_name,
                   ez.ucomp->div_info->td_number,
                   ez.ucomp->div_info->td_subnumber,
                   ez.ucomp->div_info->td_name))
        return (found);
      }
    ez.ucomp = ez.ucomp->next_comp;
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
  alias_ptr  alias = ez.alias_head;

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
    (void)ez_sprintf(shown, "\"%.*s\"", ILEN - 1, text);
  else
    (void)ez_sprintf(shown, "%.*s", ILEN - 1, text);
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
  alias = ez.alias_head;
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
    (void)ez_strcpy_fit(alias->name, aname);
    alias->next = ez.alias_head;
    ez.alias_head = alias;
    }
  else
    free(alias->text);
  alias->text = (char *) malloc(strlen(rest) + 1);
  if (alias->text)
    (void)ez_strcpy_fit(alias->text, rest);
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
  (void)ez_sprintf(expanded, "%s%s", text, original + j);
  expanded[TLEN - 1] = '\0';   /* result must still fit the line buffers */
  return (expanded);
  } /* alias_expand */

int unalias(char *name)
  {
  alias_ptr  alias = ez.alias_head;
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
    ez.alias_head = alias->next;
  free(alias->name);
  free(alias->text);
  free(alias);
  return (1);
  } /* unalias */
