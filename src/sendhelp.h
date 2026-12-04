/*
      COPYRIGHT © 1993 Tim McCoy,  All rights reserved.

EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.0
  Program concept and original AMIGA Code by
    Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
  Macintosh/PC compatibility, cleanup, coding and debugging by
    Charlie Kahle, Escondido, Ca.
*/

#ifndef SENDHELPED
#define SENDHELPED
  int process_help(void);
  help_ptr find_help_item(char *helpkey);
  int print_help_item(help_ptr helpitem);
  int print_help_topics(void);
  int clearhelp(void);
  int send_help(char *line);
  extern int help_short;            /* 2.4-r42: 1 = first sentence only */
#endif
