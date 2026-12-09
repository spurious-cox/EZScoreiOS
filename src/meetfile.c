/*****************************************************************************
/*  meetfile.c -- EZScoring engine: meet files: paths, saving, backups, reading, LISt and DELete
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

/* A case-sensitive file system (the iPad's) does not find a file whose name differs */
/* only in letter case: when path does not exist, look in the same directory for   */
/* such a name and rewrite path to it.  Returns 1 when path (as rewritten) exists. */
int path_fix_case(char *path)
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
  (void)snprintf(dir, sizeof dir, "%s", path);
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
      (void)snprintf(path, TLEN * 2, "%s/%s", dir, e->d_name);
      found = 1;
      }
  (void)closedir(d);
  return (found);
  } /* path_fix_case */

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
char *resolve_meet_path(char *name, int forsave)
  {
  static char  rbuf[TLEN * 2];
  char         dbuf[TLEN];
  char        *home;
  char        *slash;
  char        *dot;

  if (ISchar(strchr(name, '/')))
    (void)ez_strcpy(rbuf, name);
  else
    {
    home = getenv("HOME");
    (void)ez_sprintf(dbuf, "%s/" EZ_DATA_DIR, (ISchar(home)) ? home : ".");
    if (forsave)
      (void)mkdir(dbuf, 0755);
    (void)ez_sprintf(rbuf, "%s/%s", dbuf, name);
    }
  slash = strrchr(rbuf, (int) '/');
  dot   = strrchr(rbuf, (int) '.');
  if ((!ISchar(dot)) || (ISchar(slash) && (dot < slash)))
    { /* the name has no extension */
    if (forsave)
      (void)ez_strcat(rbuf, ".ez2");
    else
      { /* 2.0: a SQLite meet (.ez2) is preferred; an old text meet (.ez) is imported */
      char  trial[TLEN * 2];
      (void)ez_sprintf(trial, "%s.ez2", rbuf);
      if (path_fix_case(trial))
        (void)ez_strcpy(rbuf, trial);
      else
        {
        (void)ez_strcat(rbuf, ".ez");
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
  (void)ez_sprintf(path, "%s/" EZ_DATA_DIR "/.lastmeet", (ISchar(home)) ? home : ".");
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

int last_meet_name(char *out, size_t len)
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

int save_meet_file(char *name)
  {
  char  *path = resolve_meet_path(name, 1);
  if (update_output(path))
    {
    (void)printf("file '%s' update successful.\n", ez_leaf(path));
    if (meetdb_is_db_name(path))
      { /* 2.0: a saved database becomes the file later saves go to */
      free(ez.update_file);
      ez.update_file = (char *) malloc(strlen(path) + 1);
      (void)ez_strcpy_fit(ez.update_file, path);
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
      (void)ez_strcat(nbuf, ".bak");
    path = resolve_meet_path(nbuf, 1);
    }
  else
    {
    if (!strcmp(ez.update_file, "ezscoring.dat"))
      {
      (void)eprintf("No working file yet; give a name: BACKup <name>.\n");
      return (0);
      }
    (void)strncpy(nbuf, ez.update_file, sizeof(nbuf) - 5);
    nbuf[sizeof(nbuf) - 5] = '\0';
    dot = strrchr(nbuf, (int) '.');
    slash = strrchr(nbuf, (int) '/');
    if (ISchar(dot) && !(ISchar(slash) && dot < slash))
      *dot = '\0';
    (void)ez_strcat(nbuf, ".bak");
    path = nbuf;
    }
  if (!check_overwrite(path))
    return (0);
  if (meetdb_save(path))
    {
    (void)printf("backup '%s' written.\n", ez_leaf(path));
    return (1);
    }
  (void)eprintf("backup '%s' failed.\n", ez_leaf(path));
  return (0);
  } /* backup_meet_file */

/* 2.0: save into the working file.  The untouched default name means no  */
/* meet file has been read or saved yet, so a name is asked for.          */
/* returns 1 saved, 0 failed, 2 no name given (nothing saved)             */
int save_to_working_file(void)
  {
  static char  resp[TLEN];
  static char  stoken[ILEN];
  int          k = 0;

  if (strcmp(ez.update_file, "ezscoring.dat"))
    {
    if (update_output(ez.update_file))
      {
      (void)printf("file '%s' update successful.\n", ez_leaf(ez.update_file));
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
int list_meet_files(void)
  {
  int             n, j, shown = 0;
  char            dbuf[TLEN];
  static char     fbuf[TLEN * 2];
  char           *home = getenv("HOME");
  struct dirent **names;
  struct stat     st;
  struct tm      *tmv;
  char            when[24];

  (void)ez_sprintf(dbuf, "%s/" EZ_DATA_DIR, (ISchar(home)) ? home : ".");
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
      (void)ez_sprintf(fbuf, "%s/%s", dbuf, names[j]->d_name);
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

/* 2.0: a new meet starts empty: no competitors, divisions, teams or     */
/* events; no title, aliases or competitor format; high score back to 10; */
/* and no working file, so the first save asks for a name.                */
void new_meet_state(void)
  {
  (void)close_down();
  ez.eventcount = 0;
  ez.rotate_count = 0;                /* 2.4-r60: the rotation count follows the new meet's events */
  (void)ez_strcpy(ez.e_names[0], "AA");
  ez.e_names_len[0] = strlen(ez.e_names[0]);
  free(ez.meet_title);
  ez.meet_title = (char *) malloc(1);
  ez.meet_title[0] = '\0';
  free(ez.host_location);
  ez.host_location = (char *) malloc(1);
  ez.host_location[0] = '\0';
  ez.highscore = 10.0;
  ez.lowscore = 0;
  while (ez.alias_head)
    (void)unalias(ez.alias_head->name);
  cformat_restore("");
  free(ez.update_file);
  ez.update_file = (char *) malloc(strlen("ezscoring.dat") + 1);
  (void)ez_strcpy_fit(ez.update_file, "ezscoring.dat");
  ez.needs_to_update = 0;
  } /* new_meet_state */

/* 2.0: after REAd the meet's database is the working file.  A .ez2 is    */
/* already one; a text meet (.ez) is saved at once as a .ez2 of the same   */
/* name in ~/.EZScoring.  update_file then names the database, so SAVe,    */
/* '>', purge and the quit prompt all save into it.                        */
int read_meet_file(char *name)
  {
  static char  qbuf[(TLEN * 2) + 4];
  char         path[TLEN * 2], dbp[TLEN * 2], *slash, *dot, *home;
  FILE        *f;
  int          rc;

  int          locked = (ez.current_template[0] != '\0');

  (void)ez_strcpy(path, resolve_meet_path(name, 0));
  (void)ez_sprintf(qbuf, "\"%s\"", path);
  rc = process_file(qbuf);
  if (!rc)
    return (rc);
  if (locked)
    {
    (void)printf("Template in use: the file's setup replaced the template's where they differ (the template file is unchanged).  TEMplate -save updates the template from the current setup.\n");
    ez.needs_to_update = 1;                /* merged into the open meet; saved with it */
    return (rc);
    }
  ez.current_template[0] = '\0';
  if (meetdb_is_db_name(path) && !meetdb_is_sqlite(path))
    { /* a text .ez2 (a template or a hand-written meet): read, but never made the working file */
    (void)printf("'%s' is a text file; it was read but is not the working file.  SAVe <name> to save this meet.\n", ez_leaf(path));
    ez.needs_to_update = 1;
    return (rc);
    }
  if (meetdb_is_db_name(path) && ez.meetdb_template[0])
    (void)ez_strcpy(ez.current_template, ez.meetdb_template);   /* the meet remembers its template */
  if (meetdb_is_db_name(path))
    (void)ez_strcpy(dbp, path);
  else
    {
    home = getenv("HOME");
    slash = strrchr(path, (int) '/');
    (void)ez_sprintf(dbp, "%s/" EZ_DATA_DIR, (ISchar(home)) ? home : ".");
    (void)mkdir(dbp, 0755);
    (void)ez_sprintf_n(dbp + strlen(dbp), sizeof dbp - strlen(dbp), "/%s", (slash) ? slash + 1 : path);
    dot = strrchr(dbp, (int) '.');
    if (ISchar(dot) && (dot > strrchr(dbp, (int) '/')))
      *dot = '\0';
    (void)ez_strcat(dbp, ".ez2");
    f = fopen(dbp, "r");
    if (ISfile(f))
      {
      (void)fclose(f);
      (void)printf("'%s' already exists.  Replace it with this meet?\n", ez_leaf(dbp));
      if (!continue_y_n())
        {
        (void)printf("Not saved; the meet was read but the database is unchanged.\n");
        return (rc);
        }
      }
    }
  free(ez.update_file);                    /* naming it first skips the overwrite prompt */
  ez.update_file = (char *) malloc(strlen(dbp) + 1);
  (void)ez_strcpy_fit(ez.update_file, dbp);
  if (!meetdb_is_db_name(path))
    {
    if (update_output(dbp))
      (void)printf("meet saved to database '%s'.\n", ez_leaf(dbp));
    }
  ez.needs_to_update = 0;
  remember_last_meet(ez.update_file);
  return (rc);
  } /* read_meet_file */

/* 2.4-r25: DELete removes a stored file, after asking */
int del_meet_file(char *name)
  {
  char  *path = resolve_meet_path(name, 0);
  FILE  *f = fopen(path, "r");

  if (!ISfile(f))
    {
    (void)eprintf("File '%s' not found.\n", ez_leaf(path));
    return (0);
    }
  (void)fclose(f);
  (void)printf("Delete '%s'?\n", ez_leaf(path));
  if (!continue_y_n())
    {
    (void)printf("Not deleted.\n");
    return (0);
    }
  if (remove(path))
    {
    (void)eprintf("Could not delete '%s'.\n", ez_leaf(path));
    return (0);
    }
  (void)printf("'%s' deleted.\n", ez_leaf(path));
  return (1);
  } /* del_meet_file */

/*  SAVe and REAd keywords, handled ahead of process_keyword because   */
/*  keyword.c has an older 'read' that bypasses path resolution.       */
int meet_file_cmd(char *line)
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
        if (!ez.current_template[0])
          (void)printf("No template is defined.\n");
        else
          {
          ez.current_template[0] = '\0';
          ez.needs_to_update = 1;
          (void)printf("Template forgotten: no template is defined now; reading a file loads its setup as well.\n");
          }
        }
      else
        (void)template_meet_file(mtoken);
      }
    else if (ez.current_template[0])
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
