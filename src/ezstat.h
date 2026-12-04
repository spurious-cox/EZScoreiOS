/*
      COPYRIGHT © 1993 Tim McCoy,  All rights reserved.

EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.0
  Program concept and original AMIGA Code by
    Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
  Macintosh/PC compatibility, cleanup, coding and debugging by
    Charlie Kahle, Escondido, Ca.
*/

#ifndef EZSTATED
#define EZSTATED
  int   allocate_space       (int elements);
  int   stcompare            (const void *j, const void *i);
  int   find_deviation       (double mean, double *deviation, double *variance, double *standard);
  int   find_stmode          (double *mode, int *values);
  int   presort              (int quantity);
  int   process_input        (double stdata);
  void  stat_help            (void);
  int   stat_division        (int div, int subdiv, int event, int nosort);
  int   stat_team            (int team, int subteam, int event, int nosort);
#endif  
