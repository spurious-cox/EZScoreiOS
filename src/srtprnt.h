/*
      COPYRIGHT © 1993 Tim McCoy,  All rights reserved.

EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.x
  Program concept and original AMIGA Code by
    Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
  Macintosh/PC compatibility, cleanup, coding and debugging by
    Charlie Kahle, Escondido, Ca.
*/

#ifndef SRTPRNTED 
#define SRTPRNTED 
  void  credits              (void);
  int   delete_comp_member   (comp_ptr comp);
  int   delete_div_member    (comp_ptr comp);
  int   delete_team_member   (comp_ptr comp);
  int   display_events       (comp_ptr comp);
  int   eprintf              (char *fmt, ...);
  char *fget_data            (FILE *file, char *data);
  int   insert_comp_member   (comp_ptr comp);
  int   insert_div_member    (comp_ptr comp);
  int   insert_team_member   (comp_ptr comp);
  int   open_printer         (char *new_printer);
  int   presort_div_scores   (int div, int subdiv, int event);
  int   presort_team_numbers (team_ptr team);
  int   presort_team_scores  (int team, int subteam, int event);
  int   print_final          (char *print_file, int two_line);
  int   print_award          (int div, int subdiv, int places, int event, int header);
  int   print_awards         (int div, int subdiv, int places);
  int   print_label          (int div, int subdiv, int places, int event);
  int   print_labels         (int div, int subdiv, int places);
  int   print_roster         (char *roster_file, int columns, int together);
  int   process_file         (char *fname);
  int   sort_comp            (void);
  int   sort_division        (int div, int subdiv, int event, int all, int stat);
  int   sort_team            (int team, int subteam, int event, int all, int stat);
  char *repeat               (int num, char it);
  char *sp1                  (int num);
  char *sp2                  (int num);
  int   tprintf              (char *fmt, ...);
  int   ez_wprintf              (char *fmt, ...);
#endif         
int write_template_text (char *filename);
int show_template_setup (void);
int export_meet_text    (char *filename, int setup, int scores);
int  cups_resolve (char *name, char *queue, int say);
int  printer_is_job (void);
void cups_list (void);
void save_printer_name (void);
void load_printer_name (void);
extern int team_by_division;
extern int team_div_aa;
