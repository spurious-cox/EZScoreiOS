/*****************************************************************************
/*  members.c -- EZScoring engine: linking competitors into the meet, division and team lists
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
/*            D E L E T E _ C O M P _ M E M B E R 
/*****************************************************************************/
int delete_comp_member(comp_ptr comp)
  {
  /* (void)printf(" delete_comp_member\n"); */
  if ((comp != ez.first_comp) && (comp != ez.first_comp->last_comp))
    { /* if not first or last member */
    comp->prev_comp->next_comp = comp->next_comp;
    comp->next_comp->prev_comp = comp->prev_comp;
    }
  else
    {
    if (comp == ez.first_comp)
      { /* if first member */
      if (IScomp(comp->next_comp))
        {
        comp->next_comp->last_comp = ez.first_comp->last_comp;
        ez.first_comp = comp->next_comp;
        ez.first_comp->prev_comp = CNIL;
        }
      else
        ez.first_comp = CNIL;
      }
    if ((ez.first_comp) && (comp == ez.first_comp->last_comp))
      { /* if last member */
      if (IScomp(comp->prev_comp))
        {
        ez.first_comp->last_comp = comp->prev_comp;
        comp->prev_comp->next_comp = CNIL;
        }
      }
    }

  free(comp->customno);
  free(comp->name);
  free(comp->scores);
  free(comp->epos);
  free(comp);
  return (1);
  } /* delete_comp_member */

/*****************************************************************************
/*            D E L E T E _ D I V _ M E M B E R 
/*****************************************************************************/
int delete_div_member(comp_ptr comp)
  {
  comp_ptr      temp;
  /* (void)printf(" delete_div_member\n"); */

  ez.udiv = comp->div_info;
  if (ISdiv(ez.udiv))
    {
    temp = ez.udiv->first_member;
    while ((IScomp(temp)) && (temp != comp))
      temp = temp->next_div;
    if (comp == temp)
      {
      if ((comp != ez.udiv->first_member) && (comp != ez.udiv->last_member))
        { /* if not first or last member */
        comp->prev_div->next_div = comp->next_div;
        comp->next_div->prev_div = comp->prev_div;
        }
      else
        {
        if (comp == ez.udiv->first_member)
          { /* if first member */
          if (IScomp(comp->next_div))
            {
            comp->next_div->prev_div = CNIL;
            ez.udiv->first_member = comp->next_div;
            }
          else
            ez.udiv->first_member = CNIL;
          }
        if (comp == ez.udiv->last_member)
          { /* if last member */
          if (IScomp(comp->prev_div))
            {
            comp->prev_div->next_div = CNIL;
            ez.udiv->last_member = comp->prev_div;
            }
          else
            ez.udiv->last_member = CNIL;
          }
        }
      ez.udiv->td_members--;
      return (1);
      }
    }
  return (0);
  } /* delete_div_member */

/*****************************************************************************
/*            D E L E T E _ T E A M _ M E M B E R 
/*****************************************************************************/
int delete_team_member(comp_ptr comp)
  {
  comp_ptr      temp;
  /* (void)printf(" delete_team_member\n"); */

  ez.uteam = comp->team_info;
  if (ISteam(ez.uteam))
    {
    temp = ez.uteam->first_member;
    while ((IScomp(temp)) && (temp != comp))
      temp = temp->next_team;
    if (comp == temp)
      {
      if ((comp != ez.uteam->first_member) && (comp != ez.uteam->last_member))
        { /* if not first or last member */
        comp->prev_team->next_team = comp->next_team;
        comp->next_team->prev_team = comp->prev_team;
        }
      else
        {
        if (comp == ez.uteam->first_member)
          { /* if first member */
          if (IScomp(comp->next_team))
            {
            comp->next_team->prev_team = CNIL;
            ez.uteam->first_member = comp->next_team;
            }
          else
            ez.uteam->first_member = CNIL;
          }
        if (comp == ez.uteam->last_member)
          { /* if last member */
          if (IScomp(comp->prev_team))
            {
            comp->prev_team->next_team = CNIL;
            ez.uteam->last_member = comp->prev_team;
            }
          else
            ez.uteam->last_member = CNIL;
          }
        }
      ez.uteam->td_members--;
      return (1);
      }
    }
  return (0);
  } /* delete_team_member */
                
/*****************************************************************************
/*            I N S E R T _ C O M P _ M E M B E R 
/*****************************************************************************/
int insert_comp_member(comp_ptr comp)
  {
  comp_ptr    temp;

  temp = ez.first_comp;
  if (!IScomp(temp))
    {
    ez.first_comp = comp;
    ez.first_comp->last_comp = comp;
    ez.first_comp->prev_comp = CNIL;
    ez.first_comp->next_comp = CNIL;
    } 
  else 
    {
    ez.first_comp->last_comp->next_comp = comp;
    comp->prev_comp = ez.first_comp->last_comp;
    ez.first_comp->last_comp = comp;
    }
  return (1);
  } /* insert_comp_member */
                    
/*****************************************************************************
/*            I N S E R T _ D I V _ M E M B E R 
/*****************************************************************************/
int insert_div_member(comp_ptr comp)
  {
  /* return:   0 = error, the competitor could not be placed    */
  /*        >= 1 = comp# of member that was entered             */
  /* The division's numbers are base+1 through base+limit.  A requested  */
  /* number inside that range is kept; otherwise (none, or outside) the  */
  /* lowest number not yet used in the division is given.  The           */
  /* competitor is linked in only after a number is settled, so a        */
  /* refusal leaves the division untouched.                              */
  int       base, limit, n, taken = 0;
  char     *used;
  comp_ptr  m;

  ez.paged_count = 0;
  ez.udiv = comp->div_info;
  if (!ISdiv(ez.udiv))
    return (0);
  base  = ez.udiv->td_range[TD_BASE];
  limit = ez.udiv->td_range[TD_LIMIT];
  if ((comp->comp_number > base) && (comp->comp_number <= (base + limit)))
    for (m = ez.udiv->first_member; IScomp(m); m = m->next_div)
      if (m != comp && m->comp_number == comp->comp_number)
        taken = 1;                          /* the requested number is already in use */
  if (ez.udiv->td_members >= limit)
    n = 0;                                  /* the division is full */
  else if ((comp->comp_number > base) && (comp->comp_number <= (base + limit)) && !taken)
    n = comp->comp_number - base;           /* a good number as requested */
  else
    {
    used = (char *) calloc((size_t) limit + 1, (size_t) 1);
    if (!used)
      n = 0;
    else
      {
      for (m = ez.udiv->first_member; IScomp(m); m = m->next_div)
        if ((m->comp_number > base) && (m->comp_number <= (base + limit)))
          used[m->comp_number - base] = 1;
      for (n = 1; (n <= limit) && used[n]; n++)
        {
        }
      if (n > limit)
        n = 0;                              /* every number is taken */
      free(used);
      }
    }
  if (!n)
    {
    eprintf("'%s' could not be added (Div %d.%d limited to %d competitors.)  Manual corrections are required.\n",
            comp->name, ez.udiv->td_number, ez.udiv->td_subnumber, limit);
    return (0);
    }
  if (taken)
    (void)printf("NOTE: number %03d is already used in division %d.%d; '%s' is given %03d.\n",
                 comp->comp_number, ez.udiv->td_number, ez.udiv->td_subnumber, comp->name, base + n);
  comp->comp_number = base + n;
  ez.udiv->td_members++;
  if (!IScomp(ez.udiv->first_member))
    { /* first one */
    ez.udiv->first_member = comp;
    comp->prev_div = CNIL;
    comp->next_div = CNIL;
    ez.udiv->last_member = comp;
    }
  else
    { /* add to end */
    comp->prev_div = ez.udiv->last_member;
    comp->next_div = CNIL;
    ez.udiv->last_member->next_div = comp;
    ez.udiv->last_member = comp;
    }
  if (comp->comp_number > ez.udiv->td_range[TD_HIGH])
    ez.udiv->td_range[TD_HIGH] = comp->comp_number;
  return (comp->comp_number);
  } /* insert_div_member */

/*****************************************************************************
/*            I N S E R T _ T E A M _ M E M B E R 
/*****************************************************************************/
int insert_team_member(comp_ptr comp)
  {
  /* (void)printf(" insert_team_member\n"); */
  ez.uteam = comp->team_info;
  if (ISteam(ez.uteam))
    {
    ez.uteam->td_members++;
    if (!IScomp(ez.uteam->first_member))
      { /* first one */
      ez.uteam->first_member = comp;
      ez.uteam->first_member->prev_team = CNIL;
      ez.uteam->first_member->next_team = CNIL;
      ez.uteam->last_member = comp;
      }
    else
      { /* add to end */
      comp->prev_team = ez.uteam->last_member;
      comp->next_team = CNIL;
      ez.uteam->last_member->next_team = comp;
      ez.uteam->last_member = comp;
      }
    return (1);
    }
  return (0);
  } /* insert_team_member */
