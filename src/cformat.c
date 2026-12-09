/*****************************************************************************
/*   cformat.c -- EZScoring 2.0: per-meet competitor input format.
/*
/*   FIELds c <field> <field> ...     sets what the 'c' command expects
/*   FIELds c default                 back to the classic order
/*   FIELds                           shows the current format
/*
/*   Fields: custom div team name comp scores.  [brackets] mark a field
/*   optional (an optional field may only be followed by optional fields;
/*   scores, if present, is last).  'name' is always required.  A field the
/*   format leaves out gets a default: custom 0, the first division, the first
/*   team (a division or team "All" is created when none exists), the next
/*   free competitor number.  The line is rewritten into the canonical
/*   command and handed to the normal 'c' code, so every engine rule
/*   still applies.  A name or division typed where another field belongs is
/*   swapped into its slot (and reported).
/*****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "ezscoring.h"
#include "editcmd.h"
#include "keyword.h"
#include "srtprnt.h"
#include "cformat.h"
#include "ezscoring.ext"

enum { F_CUSTOM, F_DIV, F_TEAM, F_NAME, F_COMP, F_SCORES, F_COUNT };
static const char *fname[F_COUNT] = { "custom", "div", "team", "name", "comp", "scores" };

static int   n_slots = 0;
static int   slot_id[F_COUNT], slot_opt[F_COUNT];
static char  spec_text[TLEN] = "";      /* "" = classic format */
static int   suspended = 0;

#define MAXTOK 64

char *cformat_text(void) { return (spec_text); }
void  cformat_suspend(int on) { suspended = on; }
int   cformat_active(void) { return (n_slots > 0 && !suspended); }

static int field_id(const char *w)
  {
  int k;
  size_t n = strlen(w);
  for (k = 0; k < F_COUNT; k++)
    if (n >= 2 && n <= strlen(fname[k]) && !strncmp(w, fname[k], n))
      return (k);
  if (!strcmp(w, "number") || !strcmp(w, "comp#") || !strcmp(w, "competitor"))
    return (F_COMP);
  if (!strcmp(w, "custom#") || !strcmp(w, "division") || !strcmp(w, "team#"))
    return (!strcmp(w, "custom#") ? F_CUSTOM : !strcmp(w, "team#") ? F_TEAM : F_DIV);
  return (-1);
  } /* field_id */

static void show_format(void)
  {
  int k;
  if (!n_slots)
    {
    (void)printf("Competitor format: custom div team name [comp] [scores]  (classic)\n");
    return;
    }
  (void)printf("Competitor format:");
  for (k = 0; k < n_slots; k++)
    (void)printf(slot_opt[k] ? " [%s]" : " %s", fname[slot_id[k]]);
  (void)printf("\n");
  } /* show_format */

/* parse the words after 'fields c'; returns 1 when the format was set */
static int set_format(char *rest)
  {
  int  j = 0, n = 0, k, seen[F_COUNT] = { 0 };
  int  id[F_COUNT], opt[F_COUNT];
  char w[ILEN], low[ILEN], text[TLEN] = "";

  while (gettoken(rest, w, &j, 0))
    {
    int o = 0;
    size_t l;
    char *p = w;
    if (n >= F_COUNT)
      return (eprintf("Too many fields in the format.\n"), 0);
    if (*p == '[')
      { o = 1; p++; l = strlen(p); if (l && p[l - 1] == ']') p[l - 1] = '\0'; }
    (void)ez_strcpy(low, p);
    (void)lowercase(low);
    k = field_id(low);
    if (k < 0)
      return (eprintf("Unknown field '%s' (use custom div team name comp scores).\n", p), 0);
    if (seen[k])
      return (eprintf("Field '%s' is listed twice.\n", fname[k]), 0);
    seen[k] = 1; id[n] = k; opt[n] = o; n++;
    }
  if (!n)
    return (eprintf("List the fields, e.g.  fields c name [comp] [scores]\n"), 0);
  if (!seen[F_NAME])
    return (eprintf("The format must include name.\n"), 0);
  for (k = 0; k < n; k++)
    if (id[k] == F_SCORES && k != n - 1)
      return (eprintf("scores must be the last field.\n"), 0);
  for (k = 0; k < n; k++)
    {
    slot_id[k] = id[k]; slot_opt[k] = opt[k];
    (void)ez_strcat(text, k ? " " : "");
    (void)ez_strcat(text, opt[k] ? "[" : "");
    (void)ez_strcat(text, fname[id[k]]);
    (void)ez_strcat(text, opt[k] ? "]" : "");
    }
  n_slots = n;
  (void)ez_strcpy(spec_text, text);
  needs_to_update = 1;
  return (1);
  } /* set_format */

/* 'fields' command; returns 1 when the line was a fields command */
int cformat_command(char *line)
  {
  int   j = 0;
  char  w[ILEN];

  if (!gettoken(line, w, &j, 0))
    return (0);
  (void)lowercase(w);
  if (strlen(w) < 4 || strncmp(w, "fields", strlen(w)))
    return (0);
  if (!gettoken(line, w, &j, 0))
    { show_format(); return (1); }
  (void)lowercase(w);
  if (strcmp(w, "c"))
    { (void)eprintf("Only the competitor format ('fields c ...') can be set.\n"); return (1); }
  {
  char *rest = line + j, low[ILEN];
  int   k = 0;
  if (gettoken(rest, low, &k, 0))
    {
    (void)lowercase(low);
    if (!strcmp(low, "default") || !strcmp(low, "classic") || !strcmp(low, "reset"))
      {
      n_slots = 0; spec_text[0] = '\0'; needs_to_update = 1;
      show_format();
      return (1);
      }
    }
  else
    { show_format(); return (1); }
  if (set_format(rest))
    show_format();
  }
  return (1);
  } /* cformat_command */

/* restore a format read from a meet file */
void cformat_restore(char *text)
  {
  n_slots = 0;
  spec_text[0] = '\0';
  if (text && text[0])
    (void)set_format(text);
  } /* cformat_restore */

static int has_letter(const char *s)
  {
  for (; *s; s++) if (isalpha((unsigned char) *s)) return (1);
  return (0);
  }
static int is_div(const char *s)
  {
  int dot = 0;
  if (!*s) return (0);
  for (; *s; s++) { if (*s == '.') dot++; else if (!isdigit((unsigned char) *s)) return (0); }
  return (dot == 1);
  }

/* default division/team: the first defined, created as "All" when none */
static void default_div(char *out)
  {
  if (!ISdiv(first_div))
    {
    (void)editcmd("d 1.0 \"All\" 10000 0");
    }
  (void)ez_sprintf_n(out, ILEN, "%d.%d", first_div->td_number, first_div->td_subnumber);
  }
static void default_team(char *out)
  {
  if (!ISteam(first_team))
    (void)editcmd("t 1 \"All\" \"\"");
  (void)ez_sprintf_n(out, ILEN, "%d", first_team->td_number);
  }

static int is_int(const char *s)
  {
  if (!*s) return (0);
  for (; *s; s++) if (!isdigit((unsigned char) *s)) return (0);
  return (1);
  }

/* does token t look like field id?  (used to decide whether an optional */
/* field is present)                                                      */
static int fits(int id, const char *t)
  {
  switch (id)
    {
    case F_COMP: return (is_int(t));
    case F_TEAM: return (is_int(t));
    case F_DIV:  return (is_div(t));
    case F_NAME: return (has_letter(t));
    default:     return (1);
    }
  } /* fits */

/* rewrite a 'c' line (without the leading c) into the canonical form.  */
/* Optional fields are present only when the next item looks like them   */
/* (comp and team are whole numbers, div has a decimal point, name has a */
/* letter); required fields take the next item in order.  A name or      */
/* division sitting in another field's place is swapped into its own.    */
int cformat_translate(char *in, char *out)
  {
  static char tk[MAXTOK][ILEN];
  int   j = 0, nt = 0, k, i, used = 0;
  int   at[F_COUNT];                   /* token index assigned to each field */
  char  custom[ILEN] = "0", dv[ILEN], tm[ILEN], nm[ILEN] = "", cn[ILEN] = "";
  int   have_comp = 0, have_scores = 0;

  while (nt < MAXTOK && gettoken(in, tk[nt], &j, 0))
    nt++;
  for (k = 0; k < F_COUNT; k++) at[k] = -1;

  for (k = 0; k < n_slots; k++)
    {
    int id = slot_id[k];
    if (id == F_SCORES)
      {
      have_scores = (used < nt);
      break;
      }
    if (used >= nt)
      {
      if (!slot_opt[k])
        return (eprintf("Missing %s. Format: %s\n", fname[id], spec_text), 0);
      continue;
      }
    if (slot_opt[k] && !fits(id, tk[used]))
      continue;                         /* optional field left out */
    at[id] = used++;
    }
  if (used < nt && slot_id[n_slots - 1] != F_SCORES)
    return (eprintf("Too many items for the format: %s\n", spec_text), 0);

  /* conform: a name or division typed in another field's slot is swapped */
  for (k = 0; k < 2; k++)
    {
    int id = (k == 0) ? F_NAME : F_DIV;
    if (at[id] >= 0 && !fits(id, tk[at[id]]))
      for (i = 0; i < F_COUNT; i++)
        if (i != id && i != F_CUSTOM && i != F_SCORES && at[i] >= 0 && fits(id, tk[at[i]]))
          {
          char t[ILEN];
          (void)ez_strcpy(t, tk[at[i]]); (void)ez_strcpy(tk[at[i]], tk[at[id]]); (void)ez_strcpy(tk[at[id]], t);
          (void)printf("NOTE: '%s' moved to the %s field.\n", tk[at[id]], fname[id]);
          break;
          }
    }

  dv[0] = tm[0] = '\0';
  if (at[F_CUSTOM] >= 0) (void)ez_strcpy(custom, tk[at[F_CUSTOM]]);
  if (at[F_DIV]  >= 0) (void)ez_strcpy(dv, tk[at[F_DIV]]);
  if (at[F_TEAM] >= 0) (void)ez_strcpy(tm, tk[at[F_TEAM]]);
  if (at[F_NAME] >= 0) (void)ez_strcpy(nm, tk[at[F_NAME]]);
  if (at[F_COMP] >= 0) { (void)ez_strcpy(cn, tk[at[F_COMP]]); have_comp = 1; }
  if (!nm[0])
    return (eprintf("Missing name. Format: %s\n", spec_text), 0);
  if (!dv[0]) default_div(dv);
  if (!tm[0]) default_team(tm);

  (void)ez_sprintf_n(out, TLEN, "%s %s %s \"%s\"", custom, dv, tm, nm);
  if (have_comp)
    (void)ez_sprintf_n(out + strlen(out), TLEN - strlen(out), " %s", cn);
  else if (have_scores)
    (void)ez_strcat_n(out, TLEN, " 0");
  for (i = used; i < nt; i++)
    (void)ez_sprintf_n(out + strlen(out), TLEN - strlen(out), " %s", tk[i]);
  return (1);
  } /* cformat_translate */
