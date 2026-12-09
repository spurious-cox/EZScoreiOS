/*****************************************************************************
/*  sorting.c -- EZScoring engine: presorting and sorting competitors, divisions and teams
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

/*****************************************************************************
/*            P R E S O R T _ D I V _ S C O R E S 
/*****************************************************************************/
int presort_div_scores(int div, int subdiv, int event)
  {
  int j;
  /* (void)printf(" presort_div_scores [event%d]\n", event); */
  SETudiv(div, subdiv);
  if (ISdiv(ez.udiv))
    {
    ez.sort_ptr_len = 0;
    if ((ISdiv(ez.udiv)) && (ez.udiv->td_members > 0))
      {
      if (ez.sort_ptr)
        free(ez.sort_ptr);
      ez.sort_ptr = (comp_ptr *) malloc((size_t) (ez.udiv->td_members*sizeof(comp_ptr)) ); /* init sort structure */   
      if (!ez.sort_ptr)
        {
        (void)eprintf("Unable to allocate space for sorting div info.\n");
        return (0);
        }
      ez.sort_ptr_len = ez.udiv->td_members;
 
      for (j = 0, ez.ucomp = ez.udiv->first_member; IScomp(ez.ucomp); ez.ucomp = ez.ucomp->next_div)
        {
        if (C_VISIBLE(ez.ucomp))
          {
          ez.sort_ptr[j] = ez.ucomp;
          j++;
          }
        /*
        else
          (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
        */
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
        }
      ez.sort_ptr_len = j;    
      SETuevent(event);
      if (ez.sort_ptr_len)
        qsort(ez.sort_ptr, ez.sort_ptr_len, (int) sizeof(comp_ptr), compare_scores);
      }
    else return (0);
    return (ez.sort_ptr_len);
    }
  else
    (void)eprintf("Requested division [%d.%d] is not defined.\n", div, subdiv) ;
  return (0);
  } /* presort_div_scores */

/*****************************************************************************
/*            P R E S O R T _ T E A M _ N U M B E R S
/*****************************************************************************/
int presort_team_numbers(team_ptr team)
  {
  int  j;
  /* (void)printf(" presort_team_members\n"); */
  if (ez.sort_ptr)
    free(ez.sort_ptr);
  ez.sort_ptr = (comp_ptr *) malloc((size_t) (ez.uteam->td_members * sizeof(comp_ptr)) ); /* init sort structure */   
  if (!ez.sort_ptr)
    {
    (void)eprintf("Unable to allocate space for sorting team info.\n");
    return (0);
    }
  ez.sort_ptr_len = 0;

  for (j = 0, ez.ucomp = ez.uteam->first_member; j < ez.uteam->td_members; j++, ez.ucomp = ez.ucomp->next_team)
    if (C_VISIBLE(ez.ucomp))               /* 2.0: hidden competitors, teams and divisions are skipped */
      ez.sort_ptr[ez.sort_ptr_len++] = ez.ucomp;
      
  if (ez.sort_ptr_len)
    {     
    qsort(ez.sort_ptr, ez.sort_ptr_len, (int) sizeof(comp_ptr), compare_numbers);
    return (1);
    }
  else
    return (0);
  } /* presort_team_numbers */

/*****************************************************************************
/*            P R E S O R T _ T E A M _ S C O R E S
/*****************************************************************************/
int presort_team_scores(int team, int subteam, int event)
  {
  int j;
  /* (void)printf(" presort_team_scores [event%d]\n", event); */
  SETuteam(team, subteam);
  if (ISteam(ez.uteam))
    {
    ez.sort_ptr_len = 0;
    if ((ISteam(ez.uteam)) && (ez.uteam->td_members > 0))
      {
      if (ez.sort_ptr)
        free(ez.sort_ptr);
      ez.sort_ptr = (comp_ptr *) malloc((size_t) (ez.uteam->td_members*sizeof(comp_ptr)) ); /* init sort structure */   
      if (!ez.sort_ptr)
        {
        (void)eprintf("Unable to allocate space for sorting team info.\n");
        return (0);
        }
      ez.sort_ptr_len = ez.uteam->td_members;
      for (j = 0, ez.ucomp = ez.uteam->first_member; IScomp(ez.ucomp); ez.ucomp = ez.ucomp->next_team)
        {
        if (C_VISIBLE(ez.ucomp))
          {
          ez.sort_ptr[j] = ez.ucomp;
          j++;
          }
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
        /*
        else
          (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
        */
        } 
      ez.sort_ptr_len = j;    
      SETuevent(event);
      if (ez.sort_ptr_len)
        qsort(ez.sort_ptr, ez.sort_ptr_len, (int) sizeof(comp_ptr), compare_scores);
      }
    else return (0);
    return (ez.sort_ptr_len);
    }
  else
    (void)eprintf("Requested team %d is not defined.\n", team) ;
  return (0);
  } /* presort_team_scores */


/*****************************************************************************
/*            S O R T _ C O M P
/*****************************************************************************/
int sort_comp()
  {
  int j, k;

  /* return   0 = user requested to stop output          */
  /*          1 = no division members found              */
  /*        > 1 = (division members -1) found and sorted */

  /* (void)printf(" sort_comp\n"); */
  ez.sort_ptr_len = j = k = 0;
  ez.ucomp = ez.first_comp;
  while (IScomp(ez.ucomp))
    {
    if (C_VISIBLE(ez.ucomp))
      j++;
    ez.ucomp = ez.ucomp->next_comp;
    }
  if (ez.sort_ptr)
    free(ez.sort_ptr);
  ez.sort_ptr=(comp_ptr *)malloc((size_t)(j * sizeof(comp_ptr)));
  if (ez.sort_ptr)
    {
    ez.ucomp = ez.first_comp;
    while (IScomp(ez.ucomp))
      {
      if (C_VISIBLE(ez.ucomp))
        {
        ez.sort_ptr[k] = ez.ucomp;
        k++;
        }
      ez.ucomp = ez.ucomp->next_comp;
      }
    ez.sort_ptr_len = j;    
    qsort(ez.sort_ptr, ez.sort_ptr_len, (int) sizeof(comp_ptr), compare_numbers);
    }
  else
    {
    (void)eprintf("Unable to allocate space for sorting competitor info.\n");
    return (0);
    }

  return (ez.sort_ptr_len + 1);
  } /* sort_comp */
    
/*****************************************************************************
/*            S O R T _ D I V I S I O N 
/*****************************************************************************/
int sort_division(int div, int subdiv, int event, int all, int stat)
  {
  int j;

  /* return   0 = user requested to stop output          */
  /*          1 = no division members found              */
  /*        > 1 = (division members -1) found and sorted */

  /* (void)printf(" sort_division\n"); */
  ez.sort_ptr_len = 0;
  SETudiv(div, subdiv);
  if ((ISdiv(ez.udiv)) && (ez.udiv->td_members > 0))
    {
    if (ez.sort_ptr)
      free(ez.sort_ptr);
    /* printf("malloc(%d)\n", (udiv->td_members * sizeof(comp_ptr))); */
    /* init sort structure */   
    ez.sort_ptr=(comp_ptr *)malloc((size_t)(ez.udiv->td_members * sizeof(comp_ptr)));
    if (!ez.sort_ptr)
      {
      (void)eprintf("Unable to allocate space for sorting division info.\n");
      return (0);
      }
    ez.sort_ptr_len = ez.udiv->td_members;
    for (j = 0, ez.ucomp = ez.udiv->first_member; IScomp(ez.ucomp); ez.ucomp = ez.ucomp->next_div)
      {
      if (C_VISIBLE(ez.ucomp))
        {
        ez.sort_ptr[j] = ez.ucomp;
        j++;
        }
      /*
      else
        (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
      */
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
      }
    ez.sort_ptr_len = j;    
    SETuevent(event);
    qsort(ez.sort_ptr, ez.sort_ptr_len, (int) sizeof(comp_ptr), compare_scores);
    if (!tprintf("\nDivision [%d.%d] %s \t(count = %2d) [SORTED BY %s]\n", 
                 ez.udiv->td_number, 
                 ez.udiv->td_subnumber, 
                 ez.udiv->td_name, 
                 ez.udiv->td_members, 
                 ez.e_names[ez.uevent - 1]))
      return(0);
    
    (void)set_position(div, subdiv, ez.uevent);
    
    for (j = 0; j < ez.sort_ptr_len; j++)
      {
      if (!tprintf("  %03d %s %s of %s %s [%6.3lf]  %s\n",
                   ez.sort_ptr[j]->comp_number,
                   SNAME(j),
                   sp1(ez.full_name_len - strlen(SNAME(j))),
                   ez.sort_ptr[j]->team_info->td_name,
                   sp2(ez.team_len - strlen(ez.sort_ptr[j]->team_info->td_name)),
                   SCSCORE(j, ez.uevent - 1),
                   SPOS(j, ez.uevent - 1)))
        return(0);
      }
    if (stat)
      (void)stat_division(div, subdiv, event, 1);
    }
  else 
    return (1);
  return (ez.sort_ptr_len + 1);
  } /* sort_division */

/*****************************************************************************
/*            S O R T _ T E A M 
/*****************************************************************************/
/* 2.0: the coach report lists a team by division, and by score within a  */
/* division; other team listings keep the plain score order               */

static int compare_div_scores(const void *j, const void *i)
  {
  comp_ptr  a = *(comp_ptr *) j;
  comp_ptr  b = *(comp_ptr *) i;

  if (a->div_info->td_number != b->div_info->td_number)
    return ((a->div_info->td_number > b->div_info->td_number) ? 1 : -1);
  if (a->div_info->td_subnumber != b->div_info->td_subnumber)
    return ((a->div_info->td_subnumber > b->div_info->td_subnumber) ? 1 : -1);
  return (compare_scores(j, i));
  } /* compare_div_scores */

int sort_team(int team, int subteam, int event, int all, int stat)
  {
  int j, k;

  /* return   0 = user requested to stop output      */
  /*          1 = no team members found              */
  /*        > 1 = (team members -1) found and sorted */

  /* (void)printf(" sort_team\n"); */
  /* 2.0: places are a competitor's place within his or her division; they  */
  /* are worked out division by division, so do every division first (this  */
  /* reorders sort_ptr, which is built below), or only the last division    */
  /* computed would show places in a team listing                           */
  {
  div_ptr  pd;
  for (pd = ez.first_div; ISdiv(pd); pd = pd->td_next)
    (void)set_div_positions(pd->td_number, pd->td_subnumber);
  }
  SETuteam(team, subteam);
  ez.sort_ptr_len = 0;
  if ((ISteam(ez.uteam)) && (ez.uteam->td_members > 0))
    {
    if (ez.sort_ptr)
      free(ez.sort_ptr);
    /* printf("malloc(%d)\n",(uteam->td_members*sizeof(comp_ptr))); */
    ez.sort_ptr = (comp_ptr *) malloc((size_t) (ez.uteam->td_members*sizeof(comp_ptr)) ); /* init sort structure */   
    if (!ez.sort_ptr)
      {
      (void)eprintf("Unable to allocate space for sorting team info.\n");
      return (0);
      }
    ez.sort_ptr_len = ez.uteam->td_members;
    for (j = 0, ez.ucomp = ez.uteam->first_member; IScomp(ez.ucomp); ez.ucomp = ez.ucomp->next_team)
      {
      if (C_VISIBLE(ez.ucomp))
        {
        ez.sort_ptr[j] = ez.ucomp;
        j++;
        /* (void)printf("ucomp = [%6ld] sort_ptr[%d] = [%6ld]\n", ucomp, j, sort_ptr[j]); */
        }
      /*
      else
        (void)ez_wprintf("%s %03d is NOT visible.\n", ucomp->name, ucomp->comp_number);
      */
      }
    ez.sort_ptr_len = j;    
    SETuevent(event);
    /* the coach report for one event is listed by division; the all-events */
    /* table (no event named) is listed by all around, highest first        */
    qsort(ez.sort_ptr, ez.sort_ptr_len, (int) sizeof(comp_ptr),
          ((ez.team_by_division && !all) || ez.team_div_aa) ? compare_div_scores : compare_scores);

    if (!tprintf("\nTeam [%d] %s \t(count = %2d) [%s%s] \t{%-7.3lf}\n", 
                 ez.uteam->td_number, 
                 ez.uteam->td_name, 
                 ez.uteam->td_members, 
                 ((ez.team_by_division && !all) || ez.team_div_aa) ? "BY DIVISION, THEN " : "SORTED BY ",
                 ez.e_names[ez.uevent - 1], 
                 ez.uteam->td_score))
      return(0);
    if (ez.uteam->td_info != (char *) NULL)
      if (!tprintf("%s\n", ez.uteam->td_info))
        return(0);

    for (j = 0; j < ez.sort_ptr_len; j++)
      {
      if (ez.team_by_division && j > 0 &&
          (ez.sort_ptr[j]->div_info != ez.sort_ptr[j - 1]->div_info) && !all)
        if (!tprintf("\n"))              /* a blank line between divisions */
          return(0);
      if (!all)
        {
        if (!tprintf("  %03d %s %s in %s %s [%6.3lf] %s\n",
                     ez.sort_ptr[j]->comp_number,
                     SNAME(j),
                     sp1(ez.full_name_len - strlen(SNAME(j))),
                     ez.sort_ptr[j]->div_info->td_name,
                     sp2(ez.div_len - strlen(ez.sort_ptr[j]->div_info->td_name)),
                     SCSCORE(j, ez.uevent-1),
                     SPOS(j, ez.uevent-1)))
          return(0);
        }
      else
        { /* all */
        { /* 2.0: say which divisions the places below refer to */
        div_ptr  ld;
        int      first_ld = 1;
        (void)tprintf("Places per comp divisions (div):");
        for (ld = ez.first_div; ISdiv(ld); ld = ld->td_next)
          {
          int  q, present = 0;
          for (q = 0; q < ez.sort_ptr_len; q++)
            if (ez.sort_ptr[q]->div_info == ld)
              present = 1;
          if (present)
            {
            (void)tprintf("%s %d.%d %s", first_ld ? "" : ",", ld->td_number, ld->td_subnumber, ld->td_name);
            first_ld = 0;
            }
          }
        (void)tprintf("\n");
        }
        { /* 2.4-r34: compact columns sized by the data actually shown */
        int  dw[MAXEVENTS + 1], pw[MAXEVENTS + 1], cw[MAXEVENTS + 1];
        char  cell[64];
        for (k = 0; k <= ez.eventcount; k++)
          {
          dw[k] = 5;
          pw[k] = 1;
          for (j = 0; j < ez.sort_ptr_len; j++)
            {
            (void)ez_sprintf(cell, "%.3lf", SCSCORE(j, k));
            if ((int) strlen(cell) > dw[k])
              dw[k] = (int) strlen(cell);
            if ((int) strlen(SPOS(j, k)) > pw[k])
              pw[k] = (int) strlen(SPOS(j, k));
            }
          cw[k] = dw[k] + 1 + pw[k];
          if (cw[k] < (int) strlen(ez.e_names[k]))
            cw[k] = (int) strlen(ez.e_names[k]);
          }
        (void)ez_sprintf(ez.outmsg, "%-7s %s%s%-4s%-4s",
                      "custom#",
                      "competitor",
                      sp2(ez.full_name_len-strlen("competitor") + 1),
                      "#", "div");
        for (j = 0; j <= ez.eventcount; j++)
          {
          (void)ez_sprintf(ez.token, "%-*s%c", cw[j], ez.e_names[j], (j == ez.eventcount) ? '\0' : ' ');
          (void)ez_strcat(ez.outmsg, ez.token);
          }
        if (!tprintf("%s\n", ez.outmsg))
          return(0);
        for (j = 0; j < ez.sort_ptr_len; j++)
          {
          if (ez.team_div_aa && j > 0 && ez.sort_ptr[j]->div_info != ez.sort_ptr[j - 1]->div_info)
            if (!tprintf("\n"))
              return(0);
          (void)ez_sprintf(ez.outmsg, "%-7s %s%s%03d %d.%-2d ",
                        ez.sort_ptr[j]->customno,
                        SNAME(j),
                        sp2(ez.full_name_len - strlen(SNAME(j)) + 1), 
                        ez.sort_ptr[j]->comp_number,
                        ez.sort_ptr[j]->div_info->td_number, ez.sort_ptr[j]->div_info->td_subnumber);
          for (k = 0; k <= ez.eventcount; k++)
            {
            (void)ez_sprintf(ez.token,"%*.3lf %-*s%c",
                          dw[k],
                          SCSCORE(j, k),
                          cw[k] - dw[k] - 1,
                          SPOS(j, k),
                          (k == ez.eventcount) ? '\0' : ' ');
            (void)ez_strcat(ez.outmsg, ez.token);
            }
          if (!tprintf("%s\n", ez.outmsg))
            return(0);
          }
        }
        } /* all */
      }
    if (stat && (!all))
      (void)stat_team(team, subteam, event, 1);
    }
  else
    { /* 2.0: say why nothing was listed instead of printing nothing */
    if (!ISteam(ez.uteam))
      (void)eprintf("Team %d is not defined.\n", team);
    else
      (void)printf("Team [%d] %s has no competitors.\n", ez.uteam->td_number, ez.uteam->td_name);
    return (1);
    }
  return (ez.sort_ptr_len + 1);
  } /* sort_team */
