/*****************************************************************************
/*  avery.h -- award labels on label sheets (drawn as PDF pages)
/*****************************************************************************/
#ifndef AVERY_H
#define AVERY_H

extern int  avery_on;                        /* 1 = LABel fills a label sheet */

int   avery_select   (const char *name);     /* a preset such as 5395: 1 if found */
int   avery_custom   (int cols, int rows, double w, double h,
                      double left, double top, double px, double py);
void  avery_off      (void);
void  avery_info     (void);                 /* the current sheet and the presets */
void  avery_offset   (double dx, double dy); /* inches: right and down */
void  avery_skip     (int n);                /* leave n label spots empty */
void  avery_add      (const char *l1, const char *l2, const char *l3,
                      const char *l4, const char *l5);
int   avery_count    (void);                 /* spots queued so far */
int   avery_flush    (void);                 /* draw the queued labels and send them */
int   avery_test     (void);                 /* a grid of outlines to check alignment */

/* supplied by srtprnt.c: sends or saves a finished PDF; 1 on success */
int   deliver_pdf    (const char *buf, long n);

#endif
