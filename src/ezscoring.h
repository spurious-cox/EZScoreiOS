/*
      COPYRIGHT © 1993 Tim McCoy,  All rights reserved.

EZScoring (Gymnastics scoring for Personal Computers) Version 2.4
  Program concept and original AMIGA Code by
    Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
  Macintosh/PC compatibility, cleanup, coding and debugging by
    Charlie Kahle, Escondido, Ca.
*/

#ifndef EZSCORINGD 
#define EZSCORINGD 

/*****************************************************************************/
/*  ezscoring.h, header file, for ezscoring.c
/*  Gymnastics scoring program for Amiga, Mac and PC computers.  
/*  Tested, except for label printing, on Apollo H/W running Unix System 5.3 OS
/*  To maintain portability, several compiler directives must be
/*  correctly (via define or undef in ezscoring.h file).  These include: 
/*  MAC          : set for compilation on Mac's
/*	AMIGA        : set for compilation on Amiga's
/*  PC           : set for compilation on PC's (and APOLLO) 
/*****************************************************************************/

#define DEFAULT_PRINTER_NAME   "lpt1"

#define PGM            "EZScoring"
#define VERSION        "2.0"      /* TAM 06/18/94 */

#define AMOUNT         "$20.00"
#define SLEN            32
#define ILEN           256
#define TLEN           256
#define ORIG             0
#define TEAM             1
#define DIV              2
#define ZEROLINE         0
#define ONELINE          1
#define TWOLINE          2
#define THREELINE        3
#define FOURLINE         4
#define AMETHOD          0
#define EMETHOD          1
#define MMETHOD          2
/* the data folder: ~/.EZScoring on the Mac, ~/Meets on the iPad (Files shows it) */
#ifdef EZ_IOS
#define EZ_DATA_DIR  "Meets"
#else
#define EZ_DATA_DIR  ".EZScoring"
#endif

#include "ezstr.h"

#define MAX(a,b)         ((a > b) ? a : b)     
#define MAXEVENTS       10
#define MAX_TEAM_LEN    20
#define MAX_DIV_LEN     25
#define MAX_EVENT_LEN   13
#define MAX_CUSTOM_LEN     6
#define POS_LEN          8
#define TD_BASE          0
#define TD_LIMIT         1
#define TD_HIGH          2
#define TD_MAX           3
#define ISchar(t)    ((char *)   0 != t)
#define ANIL         ((alias_ptr) 0)
#define CNIL         ((comp_ptr) 0)
#define DNIL         ((div_ptr ) 0)
#define TNIL         ((team_ptr) 0)
#define IScomp(t)    ((comp_ptr) 0 != t)
#define ISNOTcomp(t) ((comp_ptr) 0 == t)
#define ISdiv(t)     ((div_ptr)  0 != t)
#define ISNOTdiv(t)  ((div_ptr)  0 == t)
#define ISteam(t)    ((team_ptr) 0 != t)
#define ISNOTteam(t) ((team_ptr) 0 == t)
#define ISfile(t)    ((FILE *)   0 != t)
#define SETNILSTR(a) (void)strcpy(a, "\0")        
#define HELPNIL      ((help_ptr) 0)
#define TEXTNIL      ((text_ptr) 0)
#define TURNONOFF(tok,v) ((!strcmp(tok,"on")) || (!strcmp(tok,"1"))) ? 1 : ((!strcmp(tok,"off")) || (!strcmp(tok,"0"))) ? 0 : v

#define SETucomp(t) ez.ucomp = ez.first_comp; \
  while (ez.ucomp != (comp_ptr) 0 && ez.ucomp->comp_number != t) ez.ucomp = ez.ucomp->next_comp;
#define SETudiv(t,u)  ez.udiv = ez.first_div; \
  while ((ez.udiv != (div_ptr) 0 ) && ((ez.udiv->td_number != t) || (ez.udiv->td_subnumber != u))) ez.udiv = ez.udiv->td_next;
#define SETuteam(t,u) ez.uteam = ez.first_team; \
  while ((ez.uteam != (team_ptr)0) && ((ez.uteam->td_number != t) || (ez.uteam->td_subnumber != u))) ez.uteam = ez.uteam->td_next;
#define SETudn(t,u) ez.dname = ez.first_div; \
  while ((ez.dname != (div_ptr) 0 ) && ((ez.dname->td_number != t) || (ez.dname->td_subnumber != u))) ez.dname = ez.dname->td_next;
#define SETutn(t,u) ez.tname = ez.first_team; \
  while ((ez.tname != (team_ptr) 0 ) && ((ez.tname->td_number != t) || (ez.tname->td_subnumber != u))) ez.tname = ez.tname->td_next;
#define SETuevent(t) ez.uevent = ((t > ez.eventcount) || (t < 1)) ? ez.eventcount + 1:t ;
#define COMPARE(t) ((t > 0.0) ? 1 : (t < 0.0) ? -1 : 0)
#define ISSPACE(t) ((t == ' ') ? 1 : 0)
#define SNAME(s) ez.sort_ptr[s]->name
#define CCOMPETITOR(s) s->name

/* compulsory normal score */
#define DSCORE(s,e) (s->scores[(e)*2])

/* optional normal score */
#define OSCORE(s,e) (s->scores[((e)*2)+1])

/* combined normal score */
#define CSCORE(s,e) ((s->scores[(e)*2])+(s->scores[((e)*2)+1]))

/* compulsory sorted score */
#define SDSCORE(s,e) (ez.sort_ptr[s]->scores[(e)*2])

/* optional sorted score */
#define SOSCORE(s,e) (ez.sort_ptr[s]->scores[((e)*2)+1])

/* combined sorted score */
#define SCSCORE(s,e) ((ez.sort_ptr[s]->scores[(e)*2]+ez.sort_ptr[s]->scores[((e)*2)+1]))

/* LOWscore: the value a sorted entry ranks by (a zero scores as the high score) */
#define SRANK(s,e) rank_score(ez.sort_ptr[s], (e))
#define SPOS(s,j) (ez.sort_ptr[s]->epos[j])
#define CPOS(s,j) (s->epos[j])
#define C_VISIBLE(c) (c->mark && c->team_info->td_mark && c->div_info->td_mark)
#define S_VISIBLE(s) (ez.sort_ptr[s]->mark && ez.sort_ptr[s]->team_info->td_mark && ez.sort_ptr[s]->div_info->td_mark)

/*****************************************************************************
/*
/*                     G L O B A L    T Y P E D E F S
/*
/*****************************************************************************/

typedef char   pos[POS_LEN];
typedef struct comp
  {
  struct teamdiv  *team_info;    /* this competitors team         */
  struct comp     *prev_team;    /* backward link pointer         */
  struct comp     *next_team;    /* forward link pointer          */
                 
  struct teamdiv  *div_info;     /* this competitors division     */
  struct comp     *prev_div;     /* backward link pointer         */
  struct comp     *next_div;     /* forward link pointer          */
                 
  struct comp     *prev_comp;    /* backward link to comp         */
  struct comp     *next_comp;    /* forward link to comp          */
  struct comp     *last_comp;    /* last known competitor (only first_comp) */
                 
  double          *scores;       /* competitor scores             */
  pos             *epos;         /* competitor place in division  */
  char            *name;         /* competitor full name          */
  char            *customno;       /* competitor custom number        */
  int              comp_number;  /* competitor number             */
  int              last_event;   /* last event entered for this competitor */
  int              mark;         /* mark this competitor */
  } comp_rec, *comp_ptr;

typedef struct teamdiv
  {
  struct comp     *first_member;
  struct comp     *last_member;
  struct teamdiv  *td_next;
  char            *td_name;
  char            *td_info;
  double           td_score;
  int              td_range[TD_MAX];
  int              td_number;
  int              td_subnumber;
  int              td_members;
  int              td_mark;
  } div_rec, *div_ptr, team_rec, *team_ptr;

/* nyi
typedef struct event
  {
  char          *event_name;
  int            event_len;
  struct event  *next_event;
  } event_rec, event_ptr;
*/

typedef struct session
  {
  int   count;
  char  members[2048];
  } session_rec, *session_ptr;

typedef struct rot
  {
  char  line[TLEN];
  } rot_rec, *rot_ptr;

typedef struct helptext
  {
  char            *lot;
  struct helptext *next_text;
  } text_rec, *text_ptr;

typedef struct helpinfo
  {
  char             *kword;
  int               forlen;
  struct helptext  *first_line;
  struct helpinfo  *next_help;
  } help_rec, *help_ptr;

typedef struct aliasinfo
  {
  char              *name;
  char              *text;
  struct aliasinfo  *next;
  } *alias_ptr;
 
/*****************************************************************************
/*
/*                     M E E T   S T A T E
/*
/*  2.4-r59: every variable the modules share lives in this one struct, and
/*  the one instance is the global ez (defined, with its starting values, in
/*  ezscoring.c).  The engine scores one meet per process, and the qsort
/*  comparators and SET* macros reach the state with no argument to carry
/*  it, so a single instance is used rather than a pointer passed to every
/*  function.  A field keeps the name the global had: eventcount is now
/*  ez.eventcount.  Variables private to one module stay static there.
/*
/*****************************************************************************/
typedef struct meet_state
  {
  /* -- the meet: what a meet file saves and NEW clears ---------------- */
  char         *meet_title;
  char         *host_location;
  char          password[SLEN];
  char          e_names[MAXEVENTS + 1] [MAX_EVENT_LEN + 1];   /* slot [eventcount] is "AA"; +1 so a full 10 events fit */
  int           e_names_len[MAXEVENTS + 1];
  int           eventcount;
  comp_ptr      first_comp;
  div_ptr       first_div;
  team_ptr      first_team;
  int           divcount;
  int           teamcount;
  int           first_base;          /* first number of the next new division */
  alias_ptr     alias_head;
  double        highscore;
  double        low[MAXEVENTS + 1];
  int           lowscore;            /* LOWscore on: the lowest score wins; a zero (did not compete) ranks last */
  int           breakit;             /* 2.0: ties share a place and the next place is skipped (1, 1, 3) */
  int           method;
  int           team_scores_count;
  int           seed_value;
  session_ptr   tm;                  /* team rotations (keyword.c) */
  session_ptr   evnt;                /* event rotations (keyword.c) */
  int           rotate_count;
  char          meetdb_template[ILEN];   /* template recorded in the meet last loaded */
  char          current_template[TLEN * 2];   /* the template this meet was started from: a full path or a bare name; "" = none */

  /* -- the working file and loading ---------------------------------- */
  char         *update_file;
  int           needs_to_update;
  int           update_count;
  int           update_limit;
  int           comp_action;         /* add_comp: 0 added, 1 moved, 2 already there */
  int           comps_noted;         /* competitors announced since a file load began */

  /* -- column widths measured from the meet --------------------------- */
  int           div_len;
  int           team_len;
  int           full_name_len;
  int           last_name_len;

  /* -- sorting and statistics work areas ------------------------------ */
  comp_ptr     *sort_ptr;
  int           sort_ptr_len;
  double       *stat_ptr;
  int           stat_ptr_len;
  double       *array;
  double        ad, av, sd, sum;
  double        stmax, stmean, stmin, stmode;
  int           blanks;
  int           nonblanks;
  char          aformat[256];

  /* -- output, printing and labels ------------------------------------ */
  FILE         *data;                /* the FOPen echo file (srtprnt.c) */
  FILE         *printer;
  char          printer_name[TLEN];
  char          p_fname[TLEN];
  char          final_print[TLEN];
  int           open_append;         /* 1 = FOPen -APPend: add to the file instead of replacing it */
  int           dprint;
  int           outputformat;
  int           cols;
  int           page;
  int           screensize;          /* 2.4-r10: paging off by default; 'screen 24' brings back the 1993 behavior */
  int           nrows;
  int           paged_count;
  int           skip;
  int           extra_lines;
  int           top_margin;
  int           sheet_feed;
  int           cnd_print;           /* Epson SI: condensed print */
  int           std_print;           /* Epson DC2: cancel condensed */
  int           label_width;
  int           label_columns;
  int           label_indent;
  int           labels_printed;
  int           team_by_division;    /* 2.0: the coach report lists a team by division */
  int           team_div_aa;         /* plain COACh: every event, by division then all around */

  /* -- help ------------------------------------------------------------ */
  char         *help_filename;
  help_ptr      first_help;
  help_ptr      current_help;
  int           autohelp;
  int           help_short;          /* 2.4-r42: HELPMode short prints only the first sentence */
  int           long_keyword_len;

  /* -- input, messages and scratch buffers ---------------------------- */
  char          cmdln_info[TLEN];
  char          buffer[TLEN];
  char         *lineptr;
  char         *linestart;
  char          token[TLEN];
  char          utoken[TLEN];
  char          s1[TLEN];
  char          s2[TLEN];
  char          outmsg[TLEN];
  int           num_errors;
  int           num_warnings;
  int           pause_on_error;
#ifdef DEBUG
  int           debug;
#endif

  /* -- lookup cursors the SET* macros fill ---------------------------- */
  comp_ptr      ucomp;
  div_ptr       udiv;
  team_ptr      uteam;
  div_ptr       dname;
  team_ptr      tname;
  int           uevent;
  } meet_state;

extern meet_state ez;

/*****************************************************************************
/*
/*            F U N C T I O N   F O R W A R D   D E F I N I T I O N S
/*
/*****************************************************************************/
  int   accept_scores        (comp_ptr comp, char *etc);
  int   add_comp             (int div, int subdiv, int team, int subteam, char *compname, char *custom, char *etc);
  int   add_div              (int divno, int subdivno, char *divname, int range);
  int   add_team             (int teamno, int subteamno, char *teamname, char *info);
  char *alias_expand         (char *original);
  char *alias_get            (char *input);
  int   alias_set            (char *alias_text);
  char *alias_shown          (char *text);
  int   unalias              (char *token);
  const char *ez_leaf        (const char *p);   /* 2.4-r38: a path's last component (r59: was leaf) */
  int   allocate_space       (int elements);
  int   biggest_team         (void);
  int   capture_sub          (char *token, int *item, int *sub);
  int   check_for_duplicates (comp_ptr cmp);
  int   check_overwrite      (char *filename);
  int   clearhelp            (void);
  int   close_down           (void);
  int   compare_scores       (const void *j, const void *i); 
  int   compare_numbers      (const void *j, const void *i); 
  int   compute_team_score   (team_ptr team, int display);
  int   compute_team_scores  (int display);
  int   continue_y_n         (void);
  void  credits              (void);
  void  background           (void);
  int   delete_comp_member   (comp_ptr comp);
  int   delete_div_member    (comp_ptr comp);
  int   delete_team_member   (comp_ptr comp);
  int   display_events       (comp_ptr comp);
  int   display_teams        (char *info);
  int   display_divs         (char *info);
  int   eprintf              (char *fmt, ...);
  char *fget_data            (FILE *file, char *data);
  help_ptr find_help_item    (char *helpkey);
  int   find_deviation       (double mean, double *deviation, double *variance, double *standard);
  int   find_stmode          (double *mode, int *values);
  int   gettoken             (char *input, char *tok, int *loc, int retain);
  int   insert_comp_member   (comp_ptr comp);
  int   insert_div_member    (comp_ptr comp);
  int   insert_team_member   (comp_ptr comp);
  char *lowercase            (char *tok);
  char *my_strstr            (char *source, char *part);
  int   open_printer         (char *new_printer);
  int   paged_output         (int continu, int dprint);
  int   presort              (int quantity);
  int   presort_div_scores   (int div, int subdiv, int event);
  int   presort_team_numbers (team_ptr team);
  int   presort_team_scores  (int team, int subteam, int event);
  int   process_help         (void);
  int   process_file         (char *fname);
  int   print_final          (char *print_file, int two_line);
  int   print_award          (int div, int subdiv, int places, int event, int header);
  int   print_awards         (int div, int subdiv, int places);
  int   print_help_item      (help_ptr helpitem);
  int   print_help_topics    (void);
  int   print_label          (int div, int subdiv, int places, int event);
  int   print_label_column   (int div, int subdiv, int places, int event);
  int   print_labels         (int div, int subdiv, int places);
  int   export_template      (char *name);
  void  list_divisions       (void);
  void  list_teams           (void);
  int   print_roster         (char *roster_file, int columns, int together);
  int   process_input        (double stdata);
  int   recalc_aa            (comp_ptr comp);
  int   competed             (comp_ptr c, int e);
  double rank_score          (comp_ptr c, int e);
  int   search_for           (char *str);
  int   set_div_positions    (int div, int subdiv);
  int   process_keyword      (char *line);
  int   set_position         (int div, int subdiv, int event);
  int   set_score            (comp_ptr comp, char *line);
  int   send_help            (char *line);
  int   scan_for_non_zeros   (int non_zeros);
  int   smallest_event       (void);
  int   sort_comp            (void);
  int   sort_division        (int div, int subdiv, int event, int all, int stat);
  int   sort_team            (int team, int subteam, int event, int all, int stat);
  char *repeat               (int num, char it);
  char *sp1                  (int num);
  char *sp2                  (int num);
  int   stat_division        (int div, int subdiv, int event, int nosort);
  void  stat_help            (void);
  int   stat_team            (int team, int subteam, int event, int nosort);
  int   stcompare            (const void *j, const void *i);
  int   toggle_comp_visibility (comp_ptr comp);
  int   toggle_div_visibility  (div_ptr div);
  int   toggle_team_visibility (team_ptr team);
  int   tprintf              (char *fmt, ...);
  int   update_output        (char *filename);
  int   ez_wprintf              (char *fmt, ...);
#endif         
