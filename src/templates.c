/*****************************************************************************
/*  templates.c -- EZScoring engine: templates and bundled examples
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


char *template_base_name(void)
  {
  static char  b[TLEN];
  char        *sl = strrchr(ez.current_template, (int) '/'), *dot;
  (void)ez_strcpy(b, (sl) ? sl + 1 : ez.current_template);
  dot = strrchr(b, (int) '.');
  if (dot && (!strcmp(dot, ".ez2") || !strcmp(dot, ".ez")))
    *dot = '\0';
  return (b);
  } /* template_base_name */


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

void list_templates(void)
  {
  char   dir[TLEN], *home = getenv("HOME"), *names[512];
  int    n, j;

  (void)ez_sprintf(dir, "%s/" EZ_DATA_DIR "/templates", (ISchar(home)) ? home : ".");
  n = sorted_names(dir, names, 512);
  for (j = 0; j < n; j++)
    {
    char *dot = strrchr(names[j], (int) '.');
    int   len = (int) (dot ? dot - names[j] : (long) strlen(names[j]));
    if (!j)
      (void)printf("Templates available (in %s):\n", dir);
    (void)printf("  %.*s%s%s\n", len, names[j],
                 (dot && !strcmp(dot, ".ez")) ? "  (text)" : "",
                 (ez.current_template[0] && !strncmp(template_base_name(), names[j], len) &&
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

int save_template_file(char *name)
  {
  char   path[TLEN * 2], dir[TLEN], *home = getenv("HOME");
  FILE  *f;

  (void)ez_sprintf(dir, "%s/" EZ_DATA_DIR "/templates", (ISchar(home)) ? home : ".");
  if (ISchar(name))
    {
    if (ISchar(strchr(name, '/')))
      (void)ez_strcpy(path, name);
    else
      (void)ez_sprintf(path, "%s/%s", dir, name);
    }
  else if (ez.current_template[0])
    {
    if (ISchar(strchr(ez.current_template, '/')))
      (void)ez_strcpy(path, ez.current_template);
    else if (!find_template(ez.current_template, path))
      (void)ez_sprintf(path, "%s/%s", dir, ez.current_template);
    }
  else
    return (eprintf("Template name required (no template is in use to update).\n"));
  if (!meetdb_is_db_name(path))
    {
    char *dot = strrchr(path, (int) '.');
    char *sl  = strrchr(path, (int) '/');
    if (dot && sl && dot > sl)
      *dot = '\0';                      /* a template is always a .ez2 database */
    (void)ez_strcat(path, ".ez2");
    }
  if (!ISdiv(ez.first_div) && !ez.eventcount)
    return (eprintf("The meet has no events or divisions to save as a template.\n"));
  (void)mkdir(dir, 0755);
  f = fopen(path, "r");
  if (ISfile(f))
    {
    (void)fclose(f);
    (void)printf("Template '%s' exists.  Replace it with this meet's setup?\n", ez_leaf(path));
    if (!continue_y_n())
      {
      (void)printf("Template not saved.\n");
      return (0);
      }
    }
  if (!write_template_text(path))        /* plain text, editable, .ez2 extension */
    return (0);
  (void)printf("Template saved: %s  (%d events, %d divisions, %d teams; no competitors)\n",
               path, ez.eventcount, ez.divcount, ez.teamcount);
  return (1);
  } /* save_template_file */

/* 2.0: TEMplate with no name prints the template the meet was started from */
static int find_template(char *name, char *path);

void show_template(void)
  {
  static char  line[TLEN];
  char         tpath[TLEN * 2];
  FILE        *f;

  if (!ez.current_template[0])
    {
    (void)printf("No template is defined.  TEMplate -list shows the templates available; TEMplate <name> starts a new meet from one.\n");
    return;
    }
  (void)ez_strcpy(tpath, ez.current_template);
  if (!ISchar(strchr(tpath, '/')) && !find_template(ez.current_template, tpath))
    {
    (void)printf("Template: %s  (the template file was not found; this meet keeps its own copy of the setup)\n",
                 ez.current_template);
    return;
    }
  (void)printf("Template: %s\n", tpath);
  if (meetdb_is_db_name(tpath) && meetdb_is_sqlite(tpath))
    {
    if (!meetdb_describe(tpath))
      (void)eprintf("Template '%s' could not be read.\n", ez_leaf(tpath));
    return;
    }
  f = fopen(tpath, "r");
  if (!ISfile(f))
    {
    (void)eprintf("Template '%s' could not be read.\n", ez_leaf(tpath));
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
  (void)ez_sprintf_n(dir, TLEN, "%s/" EZ_DATA_DIR "/examples", (ISchar(home)) ? home : ".");
  } /* examples_dir */

void list_examples(void)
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

void show_example(char *name, int install)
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
    (void)ez_sprintf(path, "%s/%s%s", dir, name, ext[e]);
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
      (void)eprintf("Example '%s' could not be read.\n", ez_leaf(path));
    return;
    }
  f = fopen(path, "r");
  if (!ISfile(f))
    {
    (void)eprintf("Example '%s' could not be read.\n", ez_leaf(path));
    return;
    }
  while (ISchar(fget_data(f, line)))   /* the setup lines, then a count of the competitors */
    {
    if (line[0] == '#' && line[1] == '!' && nn < 64)
      {
      notes[nn] = (char *) malloc(strlen(line) + 1);
      if (notes[nn])
        (void)ez_strcpy_fit(notes[nn++], line + 2 + (line[2] == ' '));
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
  if (install)                          /* 2.4-r53: EXAmples <name> -install */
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
    if (!ez.eventcount && !ez.divcount)
      return (eprintf("The meet has no events or divisions to write as a template.\n"));
    if (!write_template_text(name))
      return (0);
    (void)printf("Template written to %s  (%d events, %d divisions, %d teams; no competitors)\n",
                 name, ez.eventcount, ez.divcount, ez.teamcount);
    return (1);
    }
  if (ez.current_template[0])
    {
    show_template();
    return (1);
    }
  (void)tprintf("No template is defined.  This setup could be saved as one (TEMplate -save <name>\nor EXPort -template <file>):\n");
  return (show_template_setup());
  } /* export_template */

/* 2.0: TEMplate <file> starts a new meet from a template file.  The      */
/* template is any meet file (.ez2 or .ez), normally saved without         */
/* competitors; it is read into an empty meet and is never changed.       */
/* 2.0: a bare template name is looked for in ~/.EZScoring/templates      */
/* (.ez2, then .ez, then exactly as typed); returns 1 and the path if found */
/* 2.0: TEMplate -delete <name> removes a template file (never a meet) */
int delete_template_file(char *name)
  {
  char  path[TLEN * 2], cpath[TLEN * 2];
  int   in_use = 0;

  if (ISchar(strchr(name, '/')) || !find_template(name, path))
    return (eprintf("No template named '%s' (TEMplate -list shows them).\n", name));
  if (ez.current_template[0] &&
      (ISchar(strchr(ez.current_template, '/')) ? !strcmp(ez.current_template, path)
       : (find_template(ez.current_template, cpath) && !strcmp(cpath, path))))
    in_use = 1;
  (void)printf("Delete template '%s'%s?  This cannot be undone.\n", ez_leaf(path),
               in_use ? " (the template this meet uses)" : "");
  if (!continue_y_n())
    {
    (void)printf("Template not deleted.\n");
    return (0);
    }
  if (unlink(path))
    return (eprintf("Could not delete '%s'.\n", ez_leaf(path)));
  if (in_use)
    {
    ez.current_template[0] = '\0';
    ez.needs_to_update = 1;
    }
  (void)printf("Template deleted: %s\n", path);
  return (1);
  } /* delete_template_file */

/* 2.0: MATches lists every saved meet in ~/.EZScoring, the current one marked */
static int compare_names(const void *a, const void *b)
  {
  return (strcmp(*(char * const *) a, *(char * const *) b));
  } /* compare_names */

void list_matches(void)
  {
  char            dir[TLEN], path[TLEN * 2], title[80], *names[512];
  char           *home = getenv("HOME");
  DIR            *d;
  struct dirent  *e;
  int             n = 0, i, ncomp, sql;

  (void)ez_sprintf(dir, "%s/" EZ_DATA_DIR, (ISchar(home)) ? home : ".");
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

    (void)ez_sprintf(path, "%s/%s", dir, names[i]);
    if (ISchar(ez.update_file) && strcmp(ez.update_file, "ezscoring.dat"))
      {
      char *base = strrchr(ez.update_file, (int) '/');
      current = !strcmp(base ? base + 1 : ez.update_file, names[i]);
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
  int    e;

  if (ISchar(strchr(name, '/')))
    return (0);
  for (e = 0; e < 3; e++)
    {
    (void)ez_sprintf_n(path, TLEN * 2, "%s/" EZ_DATA_DIR "/templates/%s%s", (ISchar(home)) ? home : ".", name, ext[e]);
    if (path_fix_case(path))
      return (1);
    }
  path[0] = '\0';
  return (0);
  } /* find_template */

int template_meet_file(char *name)
  {
  char         path[TLEN * 2];
  FILE        *f;

  path[0] = '\0';
  (void)find_template(name, path);
  if (!path[0])
    (void)ez_strcpy(path, resolve_meet_path(name, 0));
  f = fopen(path, "r");
  if (!ISfile(f))
    {
    (void)eprintf("Template '%s' not found.\n", name);
    return (0);
    }
  (void)fclose(f);
  return (start_meet_from(path));
  } /* template_meet_file */

/* 2.4-r53: start a new meet from a template or example file.             */
static int start_meet_from(char *path)
  {
  static char  qbuf[(TLEN * 2) + 4];

  if (ez.needs_to_update)
    {
    (void)ez_wprintf("The current meet has unsaved changes.  Discard it and start from the template?\n");
    if (!continue_y_n())
      {
      (void)printf("Template not loaded.\n");
      return (0);
      }
    }
  new_meet_state();
  (void)ez_sprintf(qbuf, "\"%s\"", path);
  if (!process_file(qbuf))
    return (0);
  free(ez.update_file);                    /* the template itself is never the working file */
  ez.update_file = (char *) malloc(strlen("ezscoring.dat") + 1);
  (void)ez_strcpy_fit(ez.update_file, "ezscoring.dat");
  ez.needs_to_update = 0;                  /* nothing to save until the meet is changed */
  (void)ez_strcpy(ez.current_template, path);
  (void)printf("New meet started from template '%s'.  SAVe <name> to keep it.\n", ez_leaf(path));
  return (1);
  } /* start_meet_from */
