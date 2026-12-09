/*****************************************************************************
/*  labels.c -- EZScoring engine: award labels: columns and label sheets
/*
/*  2.4-r59: split out of srtprnt.c with no change to the code; see CHANGELOG.md.
/*****************************************************************************/

#include <stdlib.h>
#include <stdio.h> 
#include <string.h>         
#include <ctype.h>
#include <sys/stat.h>
#include <stdarg.h>


#include "ezscoring.h"
#include "editcmd.h"
#include "sendhelp.h"
#include "keyword.h"
#include "ezstat.h"
#include "srtprnt.h"
#include "meetdb.h"
#include "cformat.h"
#include "avery.h"
#ifndef EZ_IOS
#include <spawn.h>
#include <sys/wait.h>
#endif
#include <fcntl.h>
#include <unistd.h>

static       char labelline[256];

/*****************************************************************************
/*            P R I N T _ A L A B E L 
/*****************************************************************************/
int print_alabel(comp_ptr tcomp, int event)
  {
  static int loop_cnt, loop_cnt2;
  static char blnk[24];
  char   *al = labelline;  
  /* (void)printf(" print_alabel\n"); */

  (void)set_div_positions(tcomp->div_info->td_number, tcomp->div_info->td_subnumber);
  ez_sprintf(blnk, "%%%ds", ez.label_indent);
  ez_sprintf_n(al, sizeof labelline, "%s%%s\n%s@ %%s\n%s%%s of %%s\n%s%%s Place %%s (%%6.3f)\n%s%%s\n",blnk,blnk,blnk,blnk,blnk);
  /* printf("'%s'\n", aline); */
  /* printf("'%s'\n", "   %s\\n   @ %s\\n   %s of %s\\n   %s Place %s (%6.3f)\\n   %s\\n"); */
  /* skip for the top margin at the start of each page */
  if (ez.sheet_feed && ((ez.labels_printed % ez.page) == 0))
    for (loop_cnt = 0; loop_cnt < ez.top_margin; loop_cnt++)
      (void)fprintf(ez.printer, "\n");
  /* check to see if we need to skip any labels on page 1 */
  if (ez.sheet_feed && !ez.labels_printed)
    {
    for (loop_cnt = 0; loop_cnt < ez.skip; loop_cnt++)
      {
      (void)fprintf(ez.printer, "\n\n\n\n\n");
      for (loop_cnt2 = 0; loop_cnt2 < ez.extra_lines; loop_cnt2++)
        (void)fprintf(ez.printer, "\n");
      ez.labels_printed++;
      }
    }
  
  /* print the label...
   *   meet title
   *   host location
   *   gymnast & gym 
   *   place (tie) event (score)
   *   division 
   */

  (void)fprintf(ez.printer, al,
                " ", ez.meet_title, /* the name of this meet */
                " ", ez.host_location, /* host and location */
                " ", tcomp->name, /* gymnast */
                tcomp->team_info->td_name, /* gym team */ 
                " ", CPOS(tcomp, event - 1), /* (tie) */
                ez.e_names[event - 1], /* event name */
                CSCORE(tcomp, event - 1), /* event score */ 
                " ", tcomp->div_info->td_name); /* division name */
/*  
/*   (void)fprintf(printer,"   %s\n   @ %s\n   %s of %s\n   %s Place %s (%6.3f)\n   %s\n",
/*                 meet_title, /* the name of this meet */
/*                 host_location, /* host and location */
/*                 tcomp->name, /* gymnast */
/*                 tcomp->team_info->td_name, /* gym team */ 
/*                 CPOS(tcomp, event - 1), /* (tie) */
/*                 e_names[event - 1], /* event name */
/*                 CSCORE(tcomp, event - 1), /* event score */ 
/*                 tcomp->div_info->td_name); /* division name */
/* */
  
  /* skip any extra inter-label lines */
  for (loop_cnt = 0; loop_cnt < ez.extra_lines; loop_cnt++)
    (void)fprintf(ez.printer, "\n"); 
  ez.labels_printed++; 

  return (1);       
  } /* print_alabel */


/*****************************************************************************
/*            P R I N T _ L A B E L _ S H E E T
/*
/*  LABELSHEet is on: queue one label for each place awarded in the event;
/*  avery_flush draws and sends them when the command is done.
/*****************************************************************************/
static int print_label_sheet(int div, int subdiv, int places, int event)
  {
  int     k, l, m, n, total;
  double  temp, last, next;
  char    who[400], res[200];

  (void)printf("Printing labels for [%d] %s.\n", event, ez.e_names[event - 1]);
  (void)set_div_positions(div, subdiv);
  if (!presort_div_scores(div, subdiv, event))
    {
    (void)ez_wprintf("No competitors in division [%d.%d] [No labels printed].\n", div, subdiv);
    return (0);
    }
  temp = next = (SRANK(0, event - 1));
  if (!competed(ez.sort_ptr[0], event - 1))
    {
    (void)ez_wprintf("The top score is 0.0 [No labels printed].\n");
    return (0);
    }
  if (!avery_count() && ez.skip > 0)
    avery_skip(ez.skip);                          /* spots already used on the first sheet */
  for (k = l = m = 0, last = 0.0, n = 1;
       ((((k < ez.sort_ptr_len) && (m < places)) || ((temp == next) && (k < ez.sort_ptr_len))) &&
        (!ez.lowscore || competed(ez.sort_ptr[k], event - 1))); k++)
    {
    temp = SRANK(k, event - 1);
    next = (k + 1 < ez.sort_ptr_len) ? SRANK(k + 1, event - 1) : 0.0;
    if (ez.breakit)
      {
      if (temp == last)
        n++;
      else
        {
        l += n;
        n = 1;
        }
      }
    else
      if (temp != last)
        l++;
    m++;
    last = temp;
    }
  total = k;
  for (k = 0; k < total; k++)
    {
    (void)ez_sprintf(who, "%s of %s", ez.sort_ptr[k]->name, ez.sort_ptr[k]->team_info->td_name);
    (void)ez_sprintf(res, "%s: %s   %.3f", ez.e_names[event - 1], SPOS(k, event - 1), SCSCORE(k, event - 1));
    avery_add(ISchar(ez.meet_title) ? ez.meet_title : "", ISchar(ez.host_location) ? ez.host_location : "",
              who, res, ez.sort_ptr[k]->div_info->td_name);
    }
  return (total > 0);
  } /* print_label_sheet */

/*****************************************************************************
/*            P R I N T _ L A B E L _ C O L U M N 
/*****************************************************************************/
int print_label_column(int div, int subdiv, int places, int event)
  {
  if (avery_on)
    return (print_label_sheet(div, subdiv, places, event));
  static int k, l, m, n, loop_cnt, loop_cnt2;
  double  temp, last, next;
  static char buff[TLEN];
  static char blnk[257];
  /* (void)printf(" print_label_column\n"); */
  for (k = 0; k < (sizeof(blnk) - 1); k++) { blnk[k] = ' ';  blnk[k+1] = '\0'; }
  ez.label_indent = ((ez.label_indent <= 256) && (ez.label_indent >= 0)) ? ez.label_indent : 0;
  blnk[ez.label_indent] = '\0';
  
  (void)printf("Printing labels for [%d] %s.\n", event, ez.e_names[event - 1]);
  if (event)
    {
    (void)set_div_positions(div, subdiv);
    if (presort_div_scores(div, subdiv, event))
      {
      temp = next = (SRANK(0, event - 1));
      /* now use this loop to calculate how many to print */
      /* save columnar printing till we determine number  */
      /* labels we are to print */
      if (competed(ez.sort_ptr[0], event - 1)) 
        {
        for (k = l = m = 0 ,last = 0.0, n = 1;
             ((((k < ez.sort_ptr_len) && (m < places)) || ((temp == next) && (k < ez.sort_ptr_len))) &&
              (!ez.lowscore || competed(ez.sort_ptr[k], event - 1))) ; k++)
          {
          temp = SRANK(k, event - 1);
          next = (k+1 < ez.sort_ptr_len) ? SRANK(k+1, event - 1) : 0.0;
          if (ez.breakit)
            {
            if (temp == last)
              n++;
            else
              {
              l += n;
              n = 1;
              }
            }
          else
            if (temp != last)
              l++; 
  
          /* skip for the top margin at the start of each page */
          if (ez.sheet_feed && ((ez.labels_printed % ez.page) == 0))
            for (loop_cnt = 0; loop_cnt < ez.top_margin; loop_cnt++)
              (void)fprintf(ez.printer, "\n");
          /* check to see if we need to skip any labels on page 1 */
          if (ez.sheet_feed && !ez.labels_printed)
            {
            for (loop_cnt = 0; loop_cnt < ez.skip; loop_cnt++)
              {
              (void)fprintf(ez.printer, "\n\n\n\n\n");
              for (loop_cnt2 = 0; loop_cnt2 < ez.extra_lines; loop_cnt2++)
                (void)fprintf(ez.printer, "\n");
              ez.labels_printed++;
              }
            }
  
          m++;             
          last = temp;
          }
        /* we are gonna print k-1 labels.  Now determine how we print them */
        if (k-1)
          {
          m = k - 1;
          for ( k = 0; k <= m; )
            {
            for (l = k, n = (k+ez.label_columns-1); (l <= n) && (l <= m); l++ )
              { /* meet title */
              ez_sprintf(buff, "%s%s", blnk, ez.meet_title);
              (void) fprintf(ez.printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(ez.label_width-strlen(buff)) : "\n" );
              }
            for (l = k, n = (k+ez.label_columns-1); (l <= n) && (l <= m); l++ )
              { /* host location */
              ez_sprintf(buff, "%s%s",  blnk, ez.host_location);
              (void) fprintf(ez.printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(ez.label_width-strlen(buff)) : "\n" );
              }
            for (l = k, n = (k+ez.label_columns-1); (l <= n) && (l <= m); l++ )
              { /* comp name of team name */
              ez_sprintf(buff, "%s%s of %s", blnk, ez.sort_ptr[l]->name, ez.sort_ptr[l]->team_info->td_name);
              (void) fprintf(ez.printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(ez.label_width-strlen(buff)) : "\n" );
              }
             for (l = k, n = (k+ez.label_columns-1); (l <= n) && (l <= m); l++ )
              { /* event, position, and score */
              ez_sprintf(buff, "%s%-s: %-s    %-6.3f", blnk, 
                   ez.e_names[event - 1], SPOS(l, event - 1), SCSCORE(l, event - 1));
              (void) fprintf(ez.printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(ez.label_width-strlen(buff)) : "\n" );
              }
            for (l = k, n = (k+ez.label_columns-1); (l <= n) && (l <= m); l++ )
              { /* division name */
              ez_sprintf(buff, "%s%s", blnk, ez.sort_ptr[l]->div_info->td_name);
              (void) fprintf(ez.printer,"%s%s", buff, ((l < n) && ( l < m)) ? sp1(ez.label_width-strlen(buff)) : "\n" );
              }
            for (loop_cnt = 0; loop_cnt < ez.extra_lines; loop_cnt++)
              (void)fprintf(ez.printer, "\n"); 
            ez.labels_printed++;
            k += ez.label_columns;
            }
          }
        }
      else
        {
        (void)ez_wprintf("The top score is 0.0 [No labels printed].\n");
        return (0);
        }
      }
    else 
      {
      (void)ez_wprintf("No competitors in division [%d.%d] [No labels printed].\n",
                    div, subdiv);
      return (0);
      }
    }
  else 
    return (0);
  return (1);       
  } /* print_label_column */

/*****************************************************************************
/*            P R I N T _ L A B E L S 
/*****************************************************************************/
int print_labels(int div, int subdiv, int places)
  {
  static int j;
  int    result = 0;
  /* (void)printf(" print_labels\n"); */
  SETudn(div, subdiv);
  if (ISdiv(ez.dname))
    {
    (void)printf("Printing labels for division [%d.%d] to %d places.\n",div, subdiv, places);
    for (j = 0; j <= ez.eventcount; j++)
      result += print_label_column(div, subdiv, places, j + 1);
    }
  else
    (void)eprintf("Requested division [%d.%d] is not defined.\n", div, subdiv) ;

  return (result);       
  } /* print_labels */

int print_label(int div, int subdiv, int places, int event)
{
    return print_label_column(div, subdiv, places, event);
}
