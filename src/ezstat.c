/*****************************************************************************
/*
/*                              E Z S T A T 
/*
/*       COPYRIGHT (c) 1993 Tim McCoy,  All rights reserved.
/*
/*   EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.x
/*    Program concept, original and continued AMIGA/PC Code by
/*     Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
/*
/*****************************************************************************/

#include <stdlib.h>         /* Tim McCoy UNISYS 01/07/93 */
#include <string.h>
#include <stdio.h> 
#include <math.h>
#include <ctype.h>

#include "ezscoring.h"
#include "editcmd.h"
#include "keyword.h"
#include "sendhelp.h"
#include "ezstat.h"

/*****************************************************************************
/*
/*            E X T E R N A L   D E C L A R A T I O N S 
/*
/*****************************************************************************/


/*****************************************************************************
/*
/*                         I N - L I N E   M A C R O S
/*
/*****************************************************************************/
#define CALC_MED ez.stat_ptr[((int)(ez.nonblanks-1)/2)]
#ifndef TINY_VAL
#define TINY_VAL -99999.0
#endif
/* sufficient for our needs, HUGE_VAL is defined in math.h and elsewhere */

int allocate_space(int elements)
  {
  free(ez.array);
  ez.array = (double *) malloc( (int) sizeof(double)*elements); /* init our new structure */
  return( (ez.array) ? 1 : 0);
  }

int process_input(double stdata) 
  {
  double rnddata = 0.0;
  static char temp[10];
  (void)ez_sprintf(temp, "%6.3lf", stdata);  
  rnddata = atof(temp);
  if (rnddata > 0.0)   
    { 
    ez.array[ez.nonblanks] = rnddata;  
    ez.sum += ez.array[ez.nonblanks]; 
    ez.stmin = (ez.array[ez.nonblanks] < ez.stmin) ? ez.array[ez.nonblanks] : ez.stmin  ;  
    ez.stmax = (ez.array[ez.nonblanks] > ez.stmax) ? ez.array[ez.nonblanks] : ez.stmax ;
    ez.nonblanks++;  
    ez.stmean = ez.sum / ez.nonblanks; 
    }    
  else
    ez.blanks++;
  return(ez.nonblanks); 
  } /* process_input */

int stcompare(const void *j, const void *i)
  {
  /* 2.4-r2: original compared the pointers, not the values, leaving   */
  /* stat_ptr effectively unsorted so mode and median were unreliable. */
  return ( ( *(double *)i > *(double *)j) ? -1 : ( *(double *)i < *(double *)j) ? 1 : 0);
  }

int presort(int quantity)
  {
  int j; 
  double *tosort = ez.array; 
  free (ez.stat_ptr);
  /* init sort structure */   
  ez.stat_ptr = (double *) malloc((int) (quantity*sizeof(double)) );
  if (!ez.stat_ptr)
    {
    (void)eprintf("Unable to allocate space for statistics info.\n");
    return (0);
    }
  ez.stat_ptr_len = quantity;
  for (j = 0; j < ez.stat_ptr_len; j++, tosort++)
    ez.stat_ptr[j] = *tosort;
  qsort(ez.stat_ptr, ez.stat_ptr_len, (int) sizeof(double), stcompare);
  return (ez.stat_ptr_len);
  } /* presort */
 
int find_stmode(double *stmode, int *values)
  {
  static int j;
  double laststmode = 0.0;
  static int highcount;
  int count = 1;
  highcount = 0;
  for (j = 0; j < ez.stat_ptr_len; j++)
    { 
    /* tprintf("stat_ptr[%d] = %18.12lf\n",j, stat_ptr[j]); */
    if (ez.stat_ptr[j] == laststmode)
      count++;
    else
      { /* its the same as the laststmode */
      if (count > highcount)
        {
        *stmode = (j > 0) ? ez.stat_ptr[j - 1] : ez.stat_ptr[j];
        highcount = count;
        }
      laststmode = ez.stat_ptr[j];
      count = 1;
      }
    }
  if (count > highcount)
    {
    *stmode = ez.stat_ptr[ez.stat_ptr_len - 1];
    highcount = count;
    }
  return(highcount);
  }

int find_deviation(double stmean, 
                   double *deviation, 
                   double *variance, 
                   double *standard)
  {
  static int j;
  double temp;
  double running_dev = 0.0;
  double running_var = 0.0;

  for (j = 0; j < ez.stat_ptr_len; j++)
    {
    temp = stmean - ez.stat_ptr[j]; 
    temp = (temp >= 0) ? temp : (-(temp));
    running_dev += (temp) ;
    running_var += (temp * temp);
    /* tprintf("temp = %10.3lf, running_dev = %10.3lf, running_var = %10.3lf\n", temp, running_dev, running_var); */
    }
  if (ez.nonblanks)
    {
    *deviation = running_dev/ez.nonblanks;
    *variance  = running_var/ez.nonblanks;
    *standard  = sqrt(*variance);

    }
  else return(0);
  return(1);
  }

/*****************************************************************************
/*            S T A T _ D I V I S I O N 
/*****************************************************************************/
int stat_division(int div, int subdiv, int event, int nosort)
  {
  int j, stcnt, count;

  ez.blanks = ez.nonblanks = 0;
  ez.ad = ez.av = ez.sd = ez.sum = ez.stmean = ez.stmode = 0.0;
  ez.stmax = TINY_VAL; /* init lowest possible value */                       
  ez.stmin = HUGE_VAL; /* init highest possible value */                         

  (void)ez_sprintf(ez.aformat," zero  val  freq    sum     min     max     avg    mode     med      sd\n\
%%3d   %%3d   %%3d  %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf\n", 
          "7.3", "7.3", "7.3", "7.3", "7.3", "7.3", "7.3");

  if (!nosort)
    if (presort_div_scores(div, subdiv, event))
      {
      if ((ISdiv(ez.udiv)) && (ez.udiv->td_members > 0))
        (void) tprintf("Division [%d.%d] %s (count = %2d) stats for %s\n", 
                       ez.udiv->td_number, 
                       ez.udiv->td_subnumber, 
                       ez.udiv->td_name, 
                       ez.udiv->td_members, 
                       ez.e_names[ez.uevent - 1]);
      }
    else ;
  else
    if ((ISdiv(ez.udiv)) && (ez.udiv->td_members > 0))
      (void) tprintf(" --------------------------------- stats -------------------------------\n");

  if ((ISdiv(ez.udiv)) && (ez.udiv->td_members > 0))
    {
    (void)allocate_space(ez.sort_ptr_len);
    for (j = 0; j < ez.sort_ptr_len; j++)
      (void)process_input(SCSCORE(j, ez.uevent - 1));

    (void)presort(ez.nonblanks);
    stcnt = find_stmode(&ez.stmode, &count); /* stcnt is frequency of stmode */
    (void)find_deviation(ez.stmean, &ez.ad, &ez.av, &ez.sd);
    (void)tprintf(ez.aformat, ez.blanks, ez.nonblanks, stcnt, ez.sum, ez.stmin, ez.stmax, ez.stmean, ez.stmode, CALC_MED, ez.sd);
    }
  else return (0);
  return (ez.sort_ptr_len + 1);
  } /* stat_division */

/*****************************************************************************
/*            S T A T _ T E A M 
/*****************************************************************************/
int stat_team(int team, int subteam, int event, int nosort)
  {
  int j, stcnt, count;
  ez.blanks = ez.nonblanks = 0;
  ez.ad = ez.av = ez.sd = ez.sum = ez.stmean = ez.stmode = 0.0;
  ez.stmax = atof("10E-308"); /* init lowest possible value */                       
  ez.stmin = atof("10E+308"); /* init highest possible value */                         
  (void)ez_sprintf(ez.aformat," zero  val  freq    sum     min     max     avg    mode     med      sd\n\
%%3d   %%3d   %%3d  %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf\n", 
          "7.3", "7.3", "7.3", "7.3", "7.3", "7.3", "7.3");

  if (!nosort)
    if (presort_team_scores(team, subteam, event))
      {
      if ((ISteam(ez.uteam)) && (ez.uteam->td_members > 0))
        (void) tprintf("\nTeam [%d] %s (count = %2d) stats for %s\n", 
                 ez.uteam->td_number, 
                 ez.uteam->td_name, 
                 ez.uteam->td_members, 
                 ez.e_names[ez.uevent - 1]);
      }
    else ;
  else
    if ((ISteam(ez.uteam)) && (ez.uteam->td_members > 0))
      (void) tprintf(" --------------------------------- stats -------------------------------\n");

  if ((ISteam(ez.uteam)) && (ez.uteam->td_members > 0))
    {
    (void)allocate_space(ez.sort_ptr_len);
    for (j = 0; j < ez.sort_ptr_len; j++)
      (void)process_input(SCSCORE(j, ez.uevent - 1));

    (void)presort(ez.nonblanks);
    stcnt = find_stmode(&ez.stmode, &count); /* stcnt is frequency of stmode */
    (void)find_deviation(ez.stmean, &ez.ad, &ez.av, &ez.sd);
    (void)tprintf(ez.aformat, ez.blanks, ez.nonblanks, stcnt, ez.sum, ez.stmin, ez.stmax, ez.stmean, ez.stmode, CALC_MED, ez.sd);
    }
  else return (0);
  return (ez.sort_ptr_len + 1);
  } /* stat_team */

