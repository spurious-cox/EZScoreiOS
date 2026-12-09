/*****************************************************************************
/*   meetdb.c -- EZScoring 2.0: a meet is a SQLite database.
/*
/*   meetdb_save() writes the engine's meet (events, divisions, teams,
/*   competitors, scores, meet settings, aliases) into one SQLite file.
/*   meetdb_load() reads it back by writing the same command lines the old
/*   text file held into a temporary script and running that script through
/*   process_file(), so every load rule of the engine still applies.
/*   Old text meets (.ez) load with process_file() as before; saving them
/*   to a .ez2 name imports them.
/*****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sqlite3.h>
#include "ezscoring.h"
#include "editcmd.h"
#include "sendhelp.h"
#include "keyword.h"
#include "ezstat.h"
#include "srtprnt.h"
#include "meetdb.h"
#include "cformat.h"
#include "ezscoring.ext"

#define SCHEMA_VERSION "1"

char meetdb_template[ILEN] = "";     /* template recorded in the meet last loaded */

static const char *schema_sql =
  "CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT);"
  "CREATE TABLE events(num INTEGER PRIMARY KEY, name TEXT NOT NULL);"
  "CREATE TABLE divisions(number INTEGER, subnumber INTEGER, name TEXT NOT NULL,"
  "  range_limit INTEGER, range_base INTEGER, ord INTEGER, PRIMARY KEY(number, subnumber));"
  "CREATE TABLE teams(number INTEGER PRIMARY KEY, name TEXT NOT NULL, info TEXT, ord INTEGER);"
  "CREATE TABLE competitors(comp_number INTEGER PRIMARY KEY, custom TEXT, name TEXT NOT NULL,"
  "  div_number INTEGER, div_subnumber INTEGER, team_number INTEGER, ord INTEGER);"
  "CREATE TABLE scores(comp_number INTEGER, event_num INTEGER, score REAL,"
  "  PRIMARY KEY(comp_number, event_num));"
  "CREATE TABLE aliases(name TEXT PRIMARY KEY, text TEXT, ord INTEGER);";

static int meta_put(sqlite3 *db, const char *key, const char *value)
  {
  sqlite3_stmt *st;
  if (sqlite3_prepare_v2(db, "INSERT OR REPLACE INTO meta VALUES(?,?)", -1, &st, NULL))
    return (0);
  sqlite3_bind_text(st, 1, key, -1, SQLITE_STATIC);
  sqlite3_bind_text(st, 2, value, -1, SQLITE_STATIC);
  sqlite3_step(st);
  sqlite3_finalize(st);
  return (1);
  } /* meta_put */

int meetdb_is_db_name(char *name)
  {
  size_t n = strlen(name);
  return (n > 4 && !strcmp(name + n - 4, ".ez2"));
  } /* meetdb_is_db_name */

/*****************************************************************************
/*            M E E T D B _ S A V E
/*****************************************************************************/
static int save_db(char *filename, int setup_only)
  {
  sqlite3       *db = NULL;
  sqlite3_stmt  *st;
  char           tmp[TLEN * 2];
  char           nbuf[64];
  int            j, ord;
  alias_ptr      al;
  div_ptr        dv;
  team_ptr       tm;
  comp_ptr       cp;

  /* build in a temporary file and rename it over the meet: a failed or  */
  /* interrupted save never damages the existing meet                    */
  (void)snprintf(tmp, sizeof tmp, "%s.tmp", filename);
  (void)remove(tmp);
  if (sqlite3_open(tmp, &db) != SQLITE_OK)
    {
    (void)eprintf("Could not create meet file '%s'.\n", filename);
    return (0);
    }
  sqlite3_exec(db, "PRAGMA journal_mode=OFF; BEGIN;", NULL, NULL, NULL);
  if (sqlite3_exec(db, schema_sql, NULL, NULL, NULL) != SQLITE_OK)
    {
    (void)eprintf("Meet file error: %s\n", sqlite3_errmsg(db));
    sqlite3_close(db);
    (void)remove(tmp);
    return (0);
    }
  meta_put(db, "schema_version", SCHEMA_VERSION);
  meta_put(db, "program", PGM);
  meta_put(db, "program_version", VERSION);
  meta_put(db, "meet", ISchar(meet_title) ? meet_title : "");
  meta_put(db, "host", ISchar(host_location) ? host_location : "");
  (void)ez_sprintf(nbuf, "%d", method);            meta_put(db, "method", nbuf);
  (void)ez_sprintf(nbuf, "%d", team_scores_count); meta_put(db, "team_scores_count", nbuf);
  (void)ez_sprintf(nbuf, "%d", seed_value);        meta_put(db, "seed", nbuf);
  meta_put(db, "competitor_format", cformat_text());
  meta_put(db, "template", setup_only ? "" : template_base_name());
  (void)ez_sprintf(nbuf, "%g", highscore);         meta_put(db, "highscore", nbuf);
  meta_put(db, "break", breakit ? "on" : "off");
  meta_put(db, "lowscore", lowscore ? "on" : "off");

  sqlite3_prepare_v2(db, "INSERT INTO events VALUES(?,?)", -1, &st, NULL);
  for (j = 0; j < eventcount && e_names[j]; j++)
    {
    sqlite3_bind_int(st, 1, j + 1);
    sqlite3_bind_text(st, 2, e_names[j], -1, SQLITE_STATIC);
    sqlite3_step(st); sqlite3_reset(st);
    }
  sqlite3_finalize(st);

  sqlite3_prepare_v2(db, "INSERT INTO divisions VALUES(?,?,?,?,?,?)", -1, &st, NULL);
  for (ord = 0, dv = first_div; ISdiv(dv); dv = dv->td_next, ord++)
    {
    sqlite3_bind_int(st, 1, dv->td_number);
    sqlite3_bind_int(st, 2, dv->td_subnumber);
    sqlite3_bind_text(st, 3, dv->td_name, -1, SQLITE_STATIC);
    sqlite3_bind_int(st, 4, dv->td_range[TD_LIMIT]);
    sqlite3_bind_int(st, 5, dv->td_range[TD_BASE]);
    sqlite3_bind_int(st, 6, ord);
    sqlite3_step(st); sqlite3_reset(st);
    }
  sqlite3_finalize(st);

  sqlite3_prepare_v2(db, "INSERT INTO teams VALUES(?,?,?,?)", -1, &st, NULL);
  for (ord = 0, tm = first_team; ISteam(tm); tm = tm->td_next, ord++)
    {
    sqlite3_bind_int(st, 1, tm->td_number);
    sqlite3_bind_text(st, 2, tm->td_name, -1, SQLITE_STATIC);
    sqlite3_bind_text(st, 3, tm->td_info ? tm->td_info : "", -1, SQLITE_STATIC);
    sqlite3_bind_int(st, 4, ord);
    sqlite3_step(st); sqlite3_reset(st);
    }
  sqlite3_finalize(st);

  for (ord = 0, al = alias_head; al; al = al->next, ord++)
    {
    sqlite3_prepare_v2(db, "INSERT INTO aliases VALUES(?,?,?)", -1, &st, NULL);
    sqlite3_bind_text(st, 1, al->name, -1, SQLITE_STATIC);
    sqlite3_bind_text(st, 2, al->text, -1, SQLITE_STATIC);
    sqlite3_bind_int(st, 3, ord);
    sqlite3_step(st);
    sqlite3_finalize(st);
    }

  if (!setup_only)
  {
  sqlite3_stmt *sc;
  sqlite3_prepare_v2(db, "INSERT INTO competitors VALUES(?,?,?,?,?,?,?)", -1, &st, NULL);
  sqlite3_prepare_v2(db, "INSERT INTO scores VALUES(?,?,?)", -1, &sc, NULL);
  for (ord = 0, cp = first_comp; IScomp(cp); cp = cp->next_comp, ord++)
    {
    sqlite3_bind_int(st, 1, cp->comp_number);
    sqlite3_bind_text(st, 2, cp->customno ? cp->customno : "", -1, SQLITE_STATIC);
    sqlite3_bind_text(st, 3, cp->name, -1, SQLITE_STATIC);
    sqlite3_bind_int(st, 4, cp->div_info->td_number);
    sqlite3_bind_int(st, 5, cp->div_info->td_subnumber);
    sqlite3_bind_int(st, 6, cp->team_info->td_number);
    sqlite3_bind_int(st, 7, ord);
    sqlite3_step(st); sqlite3_reset(st);
    for (j = 0; j < eventcount; j++)
      {
      sqlite3_bind_int(sc, 1, cp->comp_number);
      sqlite3_bind_int(sc, 2, j + 1);
      sqlite3_bind_double(sc, 3, CSCORE(cp, j));
      sqlite3_step(sc); sqlite3_reset(sc);
      }
    }
  sqlite3_finalize(st);
  sqlite3_finalize(sc);
  }

  if (sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL) != SQLITE_OK)
    {
    (void)eprintf("Meet file error: %s\n", sqlite3_errmsg(db));
    sqlite3_close(db);
    (void)remove(tmp);
    return (0);
    }
  sqlite3_close(db);
  if (rename(tmp, filename))
    {
    (void)eprintf("Could not replace meet file '%s'.\n", filename);
    (void)remove(tmp);
    return (0);
    }
  if (!setup_only)
    needs_to_update = 0;
  return (1);
  } /* save_db */

int meetdb_save(char *filename)          { return (save_db(filename, 0)); }

/*****************************************************************************
/*            M E E T D B _ L O A D
/*
/*  Writes the meet as engine command lines into a temporary script and
/*  runs it with process_file().
/*****************************************************************************/
static char *q(const char *s)
  { /* the text format has no escape for a quote; drop any in a name */
  static char buf[8][ILEN];
  static int  k = 0;
  char       *o = buf[k = (k + 1) & 7];
  size_t      i = 0;
  for (; s && *s && i < ILEN - 1; s++)
    if (*s != '"')
      o[i++] = *s;
  o[i] = '\0';
  return (o);
  } /* q */

static char cfmt[TLEN];

int meetdb_load(char *filename)
  {
  sqlite3       *db = NULL;
  sqlite3_stmt  *st;
  FILE          *f;
  char           script[TLEN];
  const char    *td = getenv("TMPDIR");
  char           cmd[TLEN * 2];
  int            fd, rc;

  if (sqlite3_open_v2(filename, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK ||
      sqlite3_prepare_v2(db, "SELECT value FROM meta WHERE key='schema_version'", -1, &st, NULL) != SQLITE_OK ||
      sqlite3_step(st) != SQLITE_ROW)
    {
    (void)eprintf("'%s' is not an EZScoring meet file.\n", filename);
    sqlite3_close(db);
    return (0);
    }
  sqlite3_finalize(st);
  (void)snprintf(script, sizeof script, "%s/ezscoring_load_XXXXXX", (td && *td) ? td : "/tmp");
  fd = mkstemp(script);
  if (fd < 0 || !(f = fdopen(fd, "w")))
    {
    (void)eprintf("Could not create a work file for the meet.\n");
    sqlite3_close(db);
    return (0);
    }

  sqlite3_prepare_v2(db, "SELECT num, name FROM events ORDER BY num", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    (void)fprintf(f, "e %d \"%s\"\n", sqlite3_column_int(st, 0), q((char *) sqlite3_column_text(st, 1)));
  sqlite3_finalize(st);

  sqlite3_prepare_v2(db, "SELECT number, subnumber, name, range_limit, range_base FROM divisions ORDER BY ord", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    (void)fprintf(f, "d %d.%d \"%s\" \t%d %d\n", sqlite3_column_int(st, 0), sqlite3_column_int(st, 1),
                  q((char *) sqlite3_column_text(st, 2)), sqlite3_column_int(st, 3), sqlite3_column_int(st, 4));
  sqlite3_finalize(st);

  sqlite3_prepare_v2(db, "SELECT number, name, info FROM teams ORDER BY ord", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    {
    (void)fprintf(f, "t %d \"%s\"", sqlite3_column_int(st, 0), q((char *) sqlite3_column_text(st, 1)));
    (void)fprintf(f, " \"%s\"\n", q(sqlite3_column_text(st, 2) ? (char *) sqlite3_column_text(st, 2) : ""));
    }
  sqlite3_finalize(st);

  meetdb_template[0] = '\0';
  sqlite3_prepare_v2(db, "SELECT key, value FROM meta", -1, &st, NULL);
  {
  char meet[ILEN] = "", host[ILEN] = "", meth[32] = "0", tsc[32] = "3", seed[32] = "0", hs[32] = "10", brk[8] = "on", low[8] = "off";
  cformat_restore("");
  while (sqlite3_step(st) == SQLITE_ROW)
    {
    const char *k = (const char *) sqlite3_column_text(st, 0);
    const char *v = (const char *) sqlite3_column_text(st, 1);
    if (!v) v = "";
    if (!strcmp(k, "meet")) (void)snprintf(meet, sizeof meet, "%s", q((char *) v));
    else if (!strcmp(k, "host")) (void)snprintf(host, sizeof host, "%s", q((char *) v));
    else if (!strcmp(k, "method")) (void)snprintf(meth, sizeof meth, "%s", v);
    else if (!strcmp(k, "team_scores_count")) (void)snprintf(tsc, sizeof tsc, "%s", v);
    else if (!strcmp(k, "seed")) (void)snprintf(seed, sizeof seed, "%s", v);
    else if (!strcmp(k, "template")) (void)snprintf(meetdb_template, sizeof meetdb_template, "%s", v);
    else if (!strcmp(k, "highscore")) (void)snprintf(hs, sizeof hs, "%s", v);
    else if (!strcmp(k, "break")) (void)snprintf(brk, sizeof brk, "%s", v);
    else if (!strcmp(k, "lowscore")) (void)snprintf(low, sizeof low, "%s", v);
    else if (!strcmp(k, "competitor_format")) (void)snprintf(cfmt, sizeof cfmt, "%s", v);
    }
  (void)fprintf(f, "meet \"%s\"\nhost \"%s\"\nmethod %s %s\nseed %s\nhighscore %s\nbreak %s\nlowscore %s\n", meet, host, meth, tsc, seed, hs, brk, low);
  }
  sqlite3_finalize(st);

  sqlite3_prepare_v2(db, "SELECT name, text FROM aliases ORDER BY ord", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    (void)fprintf(f, "alias %s %s\n", sqlite3_column_text(st, 0), sqlite3_column_text(st, 1));
  sqlite3_finalize(st);

  {
  sqlite3_stmt *sc;
  sqlite3_prepare_v2(db, "SELECT comp_number, custom, name, div_number, div_subnumber, team_number FROM competitors ORDER BY ord", -1, &st, NULL);
  sqlite3_prepare_v2(db, "SELECT score FROM scores WHERE comp_number=? ORDER BY event_num", -1, &sc, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    {
    int    cn = sqlite3_column_int(st, 0);
    double sum = 0;
    (void)fprintf(f, "c %s %d.%d %d \"%s\" %d ",
                  sqlite3_column_text(st, 1) && sqlite3_column_text(st, 1)[0] ? (char *) sqlite3_column_text(st, 1) : "0",
                  sqlite3_column_int(st, 3), sqlite3_column_int(st, 4), sqlite3_column_int(st, 5),
                  q((char *) sqlite3_column_text(st, 2)), cn);
    sqlite3_bind_int(sc, 1, cn);
    while (sqlite3_step(sc) == SQLITE_ROW)
      {
      (void)fprintf(f, " %6.3f", sqlite3_column_double(sc, 0));
      sum += sqlite3_column_double(sc, 0);
      }
    (void)fprintf(f, " %6.3f\n", sum);
    sqlite3_reset(sc);
    }
  sqlite3_finalize(st);
  sqlite3_finalize(sc);
  }
  if (cfmt[0])                          /* the format applies to input typed after the load */
    (void)fprintf(f, "fields c %s\n", cfmt);
  else
    (void)fprintf(f, "fields c default\n");
  (void)fclose(f);
  sqlite3_close(db);

  (void)snprintf(cmd, sizeof cmd, "\"%s\"", script);
  rc = process_file(cmd);
  (void)remove(script);
  return (rc);
  } /* meetdb_load */

/*****************************************************************************
/*            M E E T D B _ D E S C R I B E
/*
/*  Prints the setup a meet file defines (title, events, divisions, teams,
/*  competitor format, high score) without loading it.
/*****************************************************************************/
int meetdb_describe(char *filename)
  {
  sqlite3       *db = NULL;
  sqlite3_stmt  *st;

  if (sqlite3_open_v2(filename, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK ||
      sqlite3_prepare_v2(db, "SELECT value FROM meta WHERE key='schema_version'", -1, &st, NULL) != SQLITE_OK ||
      sqlite3_step(st) != SQLITE_ROW)
    {
    sqlite3_close(db);
    return (0);
    }
  sqlite3_finalize(st);
  sqlite3_prepare_v2(db, "SELECT key, value FROM meta WHERE key IN ('meet','host','highscore','competitor_format','method','team_scores_count')", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    {
    const char *v = (const char *) sqlite3_column_text(st, 1);
    if (v && v[0])
      (void)tprintf("  %-18s %s\n", (const char *) sqlite3_column_text(st, 0), v);
    }
  sqlite3_finalize(st);
  sqlite3_prepare_v2(db, "SELECT num, name FROM events ORDER BY num", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    (void)tprintf("  event %d      %s\n", sqlite3_column_int(st, 0), sqlite3_column_text(st, 1));
  sqlite3_finalize(st);
  sqlite3_prepare_v2(db, "SELECT number, subnumber, name, range_limit, range_base FROM divisions ORDER BY ord", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    (void)tprintf("  division %d.%d  %s  [numbers %03d - %03d]\n", sqlite3_column_int(st, 0), sqlite3_column_int(st, 1),
                  sqlite3_column_text(st, 2), sqlite3_column_int(st, 4) + 1, sqlite3_column_int(st, 4) + sqlite3_column_int(st, 3));
  sqlite3_finalize(st);
  sqlite3_prepare_v2(db, "SELECT number, name, info FROM teams ORDER BY ord", -1, &st, NULL);
  while (sqlite3_step(st) == SQLITE_ROW)
    (void)tprintf("  team %d        %s  %s\n", sqlite3_column_int(st, 0), sqlite3_column_text(st, 1),
                  sqlite3_column_text(st, 2) ? (const char *) sqlite3_column_text(st, 2) : "");
  sqlite3_finalize(st);
  sqlite3_close(db);
  return (1);
  } /* meetdb_describe */

/* 2.0: a .ez2 is normally a SQLite database but may be a plain text meet  */
/* (templates are saved as text so they can be edited); this tells which   */
int meetdb_is_sqlite(char *path)
  {
  FILE  *f = fopen(path, "rb");
  char   magic[16];
  int    ok = 0;
  if (f)
    {
    ok = (fread(magic, 1, 15, f) == 15) && !memcmp(magic, "SQLite format 3", 15);
    (void)fclose(f);
    }
  return (ok);
  } /* meetdb_is_sqlite */

/* 2.0: the meet title and competitor count of a saved meet, for MATches */
int meetdb_summary(char *filename, char *title, int tlen, int *ncomp)
  {
  sqlite3       *db = NULL;
  sqlite3_stmt  *st;
  int            ok = 0;

  title[0] = '\0';
  *ncomp = 0;
  if (sqlite3_open_v2(filename, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK)
    {
    sqlite3_close(db);
    return (0);
    }
  if (sqlite3_prepare_v2(db, "SELECT value FROM meta WHERE key='meet'", -1, &st, NULL) == SQLITE_OK)
    {
    if (sqlite3_step(st) == SQLITE_ROW && sqlite3_column_text(st, 0))
      {
      (void)strncpy(title, (const char *) sqlite3_column_text(st, 0), (size_t) (tlen - 1));
      title[tlen - 1] = '\0';
      ok = 1;
      }
    sqlite3_finalize(st);
    }
  if (sqlite3_prepare_v2(db, "SELECT count(*) FROM competitors", -1, &st, NULL) == SQLITE_OK)
    {
    if (sqlite3_step(st) == SQLITE_ROW)
      *ncomp = sqlite3_column_int(st, 0);
    sqlite3_finalize(st);
    }
  sqlite3_close(db);
  return (ok);
  } /* meetdb_summary */
