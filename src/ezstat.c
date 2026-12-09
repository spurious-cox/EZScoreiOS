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

#include "ezscoring.ext"

/*****************************************************************************
/*
/*                         I N - L I N E   M A C R O S
/*
/*****************************************************************************/
#define CALC_MED stat_ptr[((int)(nonblanks-1)/2)]
#ifndef TINY_VAL
#define TINY_VAL -99999.0
#endif
/* sufficient for our needs, HUGE_VAL is defined in math.h and elsewhere */

int allocate_space(int elements)
  {
  free(array);
  array = (double *) malloc( (int) sizeof(double)*elements); /* init our new structure */
  return( (array) ? 1 : 0);
  }

int process_input(double stdata) 
  {
  double rnddata = 0.0;
  static char temp[10];
  (void)ez_sprintf(temp, "%6.3lf", stdata);  
  rnddata = atof(temp);
  if (rnddata > 0.0)   
    { 
    array[nonblanks] = rnddata;  
    sum += array[nonblanks]; 
    stmin = (array[nonblanks] < stmin) ? array[nonblanks] : stmin  ;  
    stmax = (array[nonblanks] > stmax) ? array[nonblanks] : stmax ;
    nonblanks++;  
    stmean = sum / nonblanks; 
    }    
  else
    blanks++;
  return(nonblanks); 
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
  double *tosort = array; 
  free (stat_ptr);
  /* init sort structure */   
  stat_ptr = (double *) malloc((int) (quantity*sizeof(double)) );
  if (!stat_ptr)
    {
    (void)eprintf("Unable to allocate space for statistics info.\n");
    return (0);
    }
  stat_ptr_len = quantity;
  for (j = 0; j < stat_ptr_len; j++, tosort++)
    stat_ptr[j] = *tosort;
  qsort(stat_ptr, stat_ptr_len, (int) sizeof(double), stcompare);
  return (stat_ptr_len);
  } /* presort */
 
int find_stmode(double *stmode, int *values)
  {
  static int j;
  double laststmode = 0.0;
  static int highcount;
  int count = 1;
  highcount = 0;
  for (j = 0; j < stat_ptr_len; j++)
    { 
    /* tprintf("stat_ptr[%d] = %18.12lf\n",j, stat_ptr[j]); */
    if (stat_ptr[j] == laststmode)
      count++;
    else
      { /* its the same as the laststmode */
      if (count > highcount)
        {
        *stmode = (j > 0) ? stat_ptr[j - 1] : stat_ptr[j];
        highcount = count;
        }
      laststmode = stat_ptr[j];
      count = 1;
      }
    }
  if (count > highcount)
    {
    *stmode = stat_ptr[stat_ptr_len - 1];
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

  for (j = 0; j < stat_ptr_len; j++)
    {
    temp = stmean - stat_ptr[j]; 
    temp = (temp >= 0) ? temp : (-(temp));
    running_dev += (temp) ;
    running_var += (temp * temp);
    /* tprintf("temp = %10.3lf, running_dev = %10.3lf, running_var = %10.3lf\n", temp, running_dev, running_var); */
    }
  if (nonblanks)
    {
    *deviation = running_dev/nonblanks;
    *variance  = running_var/nonblanks;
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

  blanks = nonblanks = 0;
  ad = av = sd = sum = stmean = stmode = 0.0;
  stmax = TINY_VAL; /* init lowest possible value */                       
  stmin = HUGE_VAL; /* init highest possible value */                         

  (void)ez_sprintf(aformat," zero  val  freq    sum     min     max     avg    mode     med      sd\n\
%%3d   %%3d   %%3d  %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf\n", 
          "7.3", "7.3", "7.3", "7.3", "7.3", "7.3", "7.3");

  if (!nosort)
    if (presort_div_scores(div, subdiv, event))
      {
      if ((ISdiv(udiv)) && (udiv->td_members > 0))
        (void) tprintf("Division [%d.%d] %s (count = %2d) stats for %s\n", 
                       udiv->td_number, 
                       udiv->td_subnumber, 
                       udiv->td_name, 
                       udiv->td_members, 
                       e_names[uevent - 1]);
      }
    else ;
  else
    if ((ISdiv(udiv)) && (udiv->td_members > 0))
      (void) tprintf(" --------------------------------- stats -------------------------------\n");

  if ((ISdiv(udiv)) && (udiv->td_members > 0))
    {
    (void)allocate_space(sort_ptr_len);
    for (j = 0; j < sort_ptr_len; j++)
      (void)process_input(SCSCORE(j, uevent - 1));

    (void)presort(nonblanks);
    stcnt = find_stmode(&stmode, &count); /* stcnt is frequency of stmode */
    (void)find_deviation(stmean, &ad, &av, &sd);
    (void)tprintf(aformat, blanks, nonblanks, stcnt, sum, stmin, stmax, stmean, stmode, CALC_MED, sd);
    }
  else return (0);
  return (sort_ptr_len + 1);
  } /* stat_division */

/*****************************************************************************
/*            S T A T _ T E A M 
/*****************************************************************************/
int stat_team(int team, int subteam, int event, int nosort)
  {
  int j, stcnt, count;
  blanks = nonblanks = 0;
  ad = av = sd = sum = stmean = stmode = 0.0;
  stmax = atof("10E-308"); /* init lowest possible value */                       
  stmin = atof("10E+308"); /* init highest possible value */                         
  (void)ez_sprintf(aformat," zero  val  freq    sum     min     max     avg    mode     med      sd\n\
%%3d   %%3d   %%3d  %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf %%%slf\n", 
          "7.3", "7.3", "7.3", "7.3", "7.3", "7.3", "7.3");

  if (!nosort)
    if (presort_team_scores(team, subteam, event))
      {
      if ((ISteam(uteam)) && (uteam->td_members > 0))
        (void) tprintf("\nTeam [%d] %s (count = %2d) stats for %s\n", 
                 uteam->td_number, 
                 uteam->td_name, 
                 uteam->td_members, 
                 e_names[uevent - 1]);
      }
    else ;
  else
    if ((ISteam(uteam)) && (uteam->td_members > 0))
      (void) tprintf(" --------------------------------- stats -------------------------------\n");

  if ((ISteam(uteam)) && (uteam->td_members > 0))
    {
    (void)allocate_space(sort_ptr_len);
    for (j = 0; j < sort_ptr_len; j++)
      (void)process_input(SCSCORE(j, uevent - 1));

    (void)presort(nonblanks);
    stcnt = find_stmode(&stmode, &count); /* stcnt is frequency of stmode */
    (void)find_deviation(stmean, &ad, &av, &sd);
    (void)tprintf(aformat, blanks, nonblanks, stcnt, sum, stmin, stmax, stmean, stmode, CALC_MED, sd);
    }
  else return (0);
  return (sort_ptr_len + 1);
  } /* stat_team */

