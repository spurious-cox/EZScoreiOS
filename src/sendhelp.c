/* New keywords must also be placed in the keyword.c file 
/*****************************************************************************
/*
/*                             E N D H E L P
/*
/*       COPYRIGHT (c) 1993 Tim McCoy,  All rights reserved.
/*
/*   EZScoring (Gymnastics scoring for Personal Computers) Version 2.3.x
/*    Program concept, original and continued AMIGA/PC Code by
/*     Tim McCoy, 65-B N. San Marcos Road, Santa Barbara, CA 93111 
/*
/*****************************************************************************/
/*****************************************************************************/

/*****************************************************************************/
/*
/*  Handle all help requests
/*
/*****************************************************************************/

#include <stdlib.h>
#include <stdio.h> 
#include <string.h>
#include <ctype.h>

#include "ezscoring.h"
#include "editcmd.h"
#include "sendhelp.h"
#include "keyword.h"
#include "ezstat.h"
#include "srtprnt.h"

/*****************************************************************************
/*
/*                     G L O B A L    D E C L A R A T I O N S
/*
/*****************************************************************************/

#include "ezscoring.ext"
             
int                 long_keyword_len;

/*****************************************************************************
/*
/*            L O C A L   F U N C T I O N S 
/*
/*****************************************************************************/

/*****************************************************************************
/*            P R O C E S S _ H E L P
/*****************************************************************************/
int process_help(void)
  {
  FILE               *data;
  char                stoken[80];
  char                abuf[TLEN];
  char               *line = abuf;
  int                 j;
  help_ptr            last_help = HELPNIL;
  help_ptr            this_help = HELPNIL;
  text_ptr            this_text = TEXTNIL;
  text_ptr            last_text = TEXTNIL;

  long_keyword_len = 0;  
  first_help = current_help = HELPNIL;
  j = 0;
  if ((data = fopen(help_filename, "r")) != NULL)
    {
    /* 2.4-r14: the file is read silently; announcing it was noise */
    while ((line = (char *) fget_data(data, abuf)) != (char *) NULL)
      {
      /* printf("Debug: abuf = '%s'\n", abuf); */
      if (*line)
        {
        if (*line == '\'') 
          { /* allocate a help_ptr */
          last_text = TEXTNIL;
          this_help = (help_ptr) calloc((size_t) 1, (size_t) sizeof(help_rec));
          if (this_help)
            {
            if (first_help == HELPNIL)
              {
              current_help = first_help = this_help;
              this_help->next_help = HELPNIL;
              }
            else
              {
              this_help->next_help = first_help;
              last_help->next_help = this_help;
              }
            last_help = this_help;
            this_help->first_line = TEXTNIL;
            j = 0;
            if (gettoken(abuf, stoken, &j, 0))
              {
              this_help->kword = (char *) calloc((size_t) 1, (size_t) strlen(stoken) + 1);
              this_help->first_line = (text_ptr) calloc((size_t) 1, (size_t) sizeof(text_rec));
              last_text = this_help->first_line;
              if (this_help->kword)
                {
                for ( j = 0; j < strlen(stoken); j++)
                  {
                  if (isupper(stoken[j]))
                    {
                    this_help->forlen = j + 1;
                    this_help->kword[j] = tolower(stoken[j]);
                    }
                  else
                    this_help->kword[j] = stoken[j];
                  }
                /* printf("Debug: kword: '%s'\n", this_help->kword); */
                if (this_help->kword[0] != '=') /* 2.4-r7: section headers */
                  long_keyword_len = (j > long_keyword_len) ? j : long_keyword_len;
                }
              else /* can't allocate for kword */
                {
                (void)eprintf("Unable to allocate space for '%s'\n", stoken);
                return (0);
                }
              if (last_text != TEXTNIL)
                {
                last_text->next_text = TEXTNIL;
                last_text->lot = (char *) calloc((size_t) 1, (size_t) strlen(line) + 1);
                if (last_text->lot)
                  {
                  (void)ez_strcpy_fit(last_text->lot, line);
                  /* printf("Debug: [k] lot: '%s' [%ld]\n", last_text->lot, last_text->lot); */
                  }
                else /* insufficient memory for line of text */
                  {
                  (void)eprintf("no memory available for line of text: '%s'\n", abuf );
                  return (0);
                  }
                }
              else /* insufficient memory for text_rec */
                { 
                (void)eprintf("no memory available for text_rec: '%s'\n", abuf );
                return (0);
                }
              } /* gettoken must pass */
            }
          else /* insufficient memory for help_rec */
            {
            (void)eprintf("no memory available for '%s'\n", abuf );
            return (0);
            }
          }
        else /* process a line of text. */
          {
          if (last_text != TEXTNIL)
            {
            this_text = (text_ptr) calloc((size_t) 1, (size_t) sizeof(text_rec));
            if (this_text != TEXTNIL)
              {
              last_text->next_text = this_text;
              this_text->next_text = TEXTNIL;
              this_text->lot = (char *) calloc((size_t) 1, (size_t) strlen(line) + 1);
              last_text = this_text;
              if (this_text->lot)
                {
                (void)ez_strcpy_fit(this_text->lot, line);
                *this_text->lot = '\t';
                /* printf("Debug: [r] lot: '%s' [%ld]\n", this_text->lot, this_text->lot); */
                }
              else /* insufficient memory for line of text */
                {
                (void)eprintf("no memory available for line of text: '%s'\n", abuf );
                return (0);
                }
              }
            else /* insufficient memory for text_rec */
              { 
              (void)eprintf("no memory available for text_rec: '%s'\n", abuf );
              return (0);
              }
            }
          else /* text before the first topic: the file banner line */
            {
            /* 2.4-r14: ignored silently; it used to echo on screen */
            }
          }
        }
      }
    /* printf("file closed.\n"); */
    (void) fclose(data);
    }
  else
    {
    (void)eprintf("File '%s' failed to open. (not done)\n", help_filename);
    if (first_help != HELPNIL)
      (void)send_help("helpfile");
    return (0);
    }
  current_help = first_help;
  return (1);
  } /* process_help */

/*****************************************************************************
/*            F I N D _ H E L P _ I T E M
/*****************************************************************************/
help_ptr find_help_item(char *helpkey)
  {
  static help_ptr     this_help = HELPNIL;
  if (first_help)
    {
    if (!current_help)
      current_help = first_help;
    this_help = current_help;
    if (!strncmp(this_help->kword, helpkey, MAX(strlen(helpkey), (int) this_help->forlen)))
      {
      /* (void)printf("[1] keyword= '%s'\n", this_help->kword); */
      current_help = this_help;
      }
    else
      {
      this_help = this_help->next_help;
      if (this_help)
        while ((this_help != current_help) && (strncmp(this_help->kword, helpkey, MAX(strlen(helpkey), (int) this_help->forlen))))
          {
          /* (void)printf("[2] keyword= '%s'\n", this_help->kword); */
          this_help = this_help->next_help;
          }
      current_help = (this_help != current_help) ? this_help : HELPNIL ;
      }
    }
  else /* should be defined */
    current_help = HELPNIL;
  return (current_help);
  } /* find_help_item */

/*****************************************************************************
/*            P R I N T _ H E L P _ I T E M
/*****************************************************************************/
int help_short = 0;       /* 2.4-r42: HELPMode short prints only the first sentence */

/* index just past the first sentence end in a help line, or -1: a period   */
/* followed by a space or the end of the line, not part of '..' or '1.0'    */
static int sentence_end(const char *t)
  {
  int  k;
  for (k = 0; t[k]; k++)
    if (t[k] == '.' && (k == 0 || t[k - 1] != '.') && (t[k + 1] == '\0' || t[k + 1] == ' '))
      return (k + 1);
  return (-1);
  } /* sentence_end */

int print_help_item(help_ptr helpitem)
  {
  static text_ptr     this_text = TEXTNIL;
  if (helpitem)
    {
    /* (void)printf("[3] keyword= '%s' [%ld]\n", helpitem->kword, helpitem->first_line); */
    this_text = helpitem->first_line;
    while (this_text)
      {
      if (help_short)
        {
        int  e = sentence_end(this_text->lot);
        if (e >= 0)
          {
          if (!tprintf("%.*s\n", e, this_text->lot))
            return (0);
          break;                      /* first sentence done */
          }
        }
      if (!tprintf("%s\n", this_text->lot))
        return (0);
      this_text = this_text->next_text;
      }
    }
  else /* should be defined */
    current_help = HELPNIL;
  return ((helpitem != HELPNIL) ? 1 : 0);
  } /* print_help_item */

/* 2.0: sort key for 'help -all': alphabetical, but a command and its opposite  */
/* (FOPen/FCLose, ALIAS/UNALIAS, LABEL/ALABEL) are kept side by side              */
static int help_strict = 0;   /* 1: plain alphabetical, opposites are not kept together */

static void help_key(help_ptr h, char *key)
  {
  static const char *pairs[][2] = { {"fclose", "fopen1"}, {"fopen", "fopen0"},
                                    {"unalias", "alias1"}, {"alias", "alias0"},
                                    {"alabel", "label1"}, {"label", "label0"},
                                    {"unhide", "hide1"}, {"hide", "hide0"} };
  int  i;
  strncpy(key, h->kword, 63);
  key[63] = '\0';
  for (i = 0; key[i]; i++)
    key[i] = tolower((unsigned char) key[i]);
  for (i = 0; i < 8 && !help_strict; i++)
    if (!strcmp(key, pairs[i][0]))
      {
      ez_strcpy_n(key, 64, pairs[i][1]);
      break;
      }
  } /* help_key */

static int help_cmp(const void *a, const void *b)
  {
  char  ka[64], kb[64];
  help_key(*(help_ptr *) a, ka);
  help_key(*(help_ptr *) b, kb);
  return (strcmp(ka, kb));
  } /* help_cmp */

/* 2.4: the help entries in alphabetical order; mode 0 = single character commands,  */
/* 1 = keyword topics (opposites together), 3 = keyword topics (strict A-Z), 2 = both.  Section headers ('=') are left out.  The caller     */
/* frees the array; *count gets the number of entries.                                */
static help_ptr *sorted_help(int mode, int *count)
  {
  help_ptr *list;
  help_ptr  h;
  int       n = 0;
  h = first_help;
  do
    {
    n++;
    h = h->next_help;
    } while (h != first_help);
  list = (help_ptr *) malloc((n + 1) * sizeof(help_ptr));
  if (!list)
    return (NULL);
  n = 0;
  h = first_help;
  do
    {
    if ((h->kword[0] != '=') &&
        ((mode == 2) || (mode == 0 && h->forlen == 0) || ((mode == 1 || mode == 3) && h->forlen > 0)))
      list[n++] = h;
    h = h->next_help;
    } while (h != first_help);
  help_strict = (mode != 1);
  qsort(list, n, sizeof(help_ptr), help_cmp);
  help_strict = 0;
  *count = n;
  return (list);
  } /* sorted_help */

/*****************************************************************************
/*            P R I N T _ H E L P _ T O P I C S
/*****************************************************************************/
int print_help_topics(void)
  {
  /* a single character command that has a long name is shown beside it:  TEAM ('t')  */
  static const char *twin[][2] = { {"t", "team"}, {"d", "division"}, {"e", "event"},
                                   {"<", "read"}, {">", "save"},
                                   {"c", "comp"}, {"x", "scratch"} };
  int          k, l, c = 0, q, n = 0, w, ntw = (int) (sizeof twin / sizeof twin[0]), t;
  int          ns = 0, nk = 0;
  help_ptr    *singles = sorted_help(0, &ns);
  help_ptr    *words = sorted_help(3, &nk);
  help_ptr    *list = (singles && words) ? (help_ptr *) malloc((ns + nk + 1) * sizeof(help_ptr)) : NULL;
  char       **label = NULL, lk[64];
  help_ptr     this_help;
  if (list)
    {
    for (q = 0; q < ns; q++)
      { /* keep only the single characters that have no long name listed */
      help_key(singles[q], lk);
      for (t = 0; t < ntw; t++)
        if (!strcmp(lk, twin[t][0]))
          {
          for (k = 0; k < nk; k++)
            {
            char  wk[64];
            help_key(words[k], wk);
            if (!strcmp(wk, twin[t][1]))
              break;
            }
          if (k < nk)
            singles[q] = NULL;
          break;
          }
      }
    for (q = 0; q < ns; q++)
      if (singles[q])
        list[n++] = singles[q];
    for (q = 0; q < nk; q++)
      list[n++] = words[q];
    label = (char **) calloc(n + 1, sizeof(char *));
    }
  free(singles);
  free(words);
  if (list && label)
    {
    w = 0;
    for (q = 0; q < n; q++)
      {
      this_help = list[q];
      label[q] = (char *) malloc(strlen(this_help->kword) + 16);
      if (!label[q])
        {
        n = q;
        break;
        }
      for (k = 0; k <= (l = (int) strlen(this_help->kword)); k++)
        label[q][k] = (k < this_help->forlen) ? toupper(this_help->kword[k]) : this_help->kword[k];
      help_key(this_help, lk);
      for (t = 0; t < ntw && this_help->forlen > 0; t++)
        if (!strcmp(lk, twin[t][1]))
          {
          (void)ez_sprintf_n(label[q] + l, strlen(this_help->kword) + 16 - l, "' ('%s", twin[t][0]);
          break;
          }
      if ((int) strlen(label[q]) + 2 > w)
        w = (int) strlen(label[q]) + 2;
      }
    if (!tprintf("  The following help topics are available:\n"))
      n = -1;
    for (q = 0; q >= 0 && q < n; q++)
      {
      paged_count = 0;
      /* the closing quote follows the label; a twin is shown as  'TEAM' ('t')  */
      if (strstr(label[q], "' ('"))
        {
        if (!tprintf("  '%s')%s%s", label[q], sp1(w - (int) strlen(label[q]) - 2 + 1), ((c+1) % 4 == 0) ? "\n" : ""))
          { n = -1; break; }
        }
      else if (!tprintf("  '%s'%s%s", label[q], sp1(w - (int) strlen(label[q]) - 2 + 2), ((c+1) % 4 == 0) ? "\n" : ""))
        { n = -1; break; }
      c++;
      }
    if (n >= 0)
      {
      (void)tprintf("\n");
      (void)tprintf("  Enter 'help <topic>' for details on a topic, or 'help -all' for every topic.\n");
      }
    }
  else
    (void)eprintf("Could not allocate space for temporary keyword storage.\n");
  if (label)
    {
    for (q = 0; q < ns + nk + 1; q++)
      free(label[q]);
    free(label);
    }
  free(list);
  if (!n)
    (void)eprintf("No keywords are defined.\n");
  return (n);
  } /* print_help_topics */

/*****************************************************************************
/*           C L E A R H E L P
/*****************************************************************************/
int clearhelp(void)
  {
  text_ptr     this_text = TEXTNIL;
  text_ptr     next_text = TEXTNIL;
  help_ptr     this_help = HELPNIL;
  help_ptr     next_help = HELPNIL;
  if (first_help)
    {
    this_help = first_help;
    while (this_help->next_help != first_help)
      {
      next_help = this_help->next_help;
      this_text = this_help->first_line;
      while (this_text)
        {
        next_text = this_text->next_text;
        /* printf("free text : '%s'\n", this_text->lot); */
        free(this_text->lot);
        free(this_text);
        this_text = next_text;
        }
      /* printf("free kword: '%s'\n", this_help->kword); */
      /* printf("free help: '%s'\n",  this_help->kword); */
      free(this_help->kword);
      free(this_help);
      this_help = next_help;
      }
    /* still have to clean up the last one */
    this_text = this_help->first_line;
    while (this_text)
      {
      next_text = this_text->next_text;
      /* printf("free text : '%s'\n", this_text->lot); */
      free(this_text->lot);
      free(this_text);
      this_text = next_text;
      }
    /* printf("free kword: '%s'\n", this_help->kword); */
    /* printf("free help: '%s'\n",  this_help->kword); */
    free(this_help->kword);
    free(this_help);
    first_help = current_help = HELPNIL;
    }
  else /* should be defined */
    return(0);

  first_help = current_help = HELPNIL;
  return (1);
  } /* clearhelp */

/*****************************************************************************
/*            S E N D _ H E L P 
/*****************************************************************************/

int send_help(char *line)
  {
  int  k = 0;
  static char htoken[80];
  static help_ptr helper;

#ifdef DEBUG
  if (debug)
    (void) printf("debug: (sendhelp) '%s'\n", line);
#endif
  if ((int) (first_help == HELPNIL) )
    (void) process_help();

  /* printf("line='%s'\n", line); */

  if (first_help != HELPNIL)
    {
    if (!gettoken(line, htoken, &k, 0))
      return(print_help_topics());
    else 
      {
      (void) lowercase(htoken);
      if (!strcmp(htoken, "-single"))
        { /* 2.0: '?' lists every single character command */
        if (!tprintf("\n***** %s accepts these single character commands:\n\n", PGM))
          return(0);
        { help_ptr *list = sorted_help(0, &k);
        int q;
        if (!list)
          return (0);
        for (q = 0; q < k; q++)
          if (!print_help_item(list[q]))
            {
            free(list);
            return (0);
            }
        free(list);
        }
        return (1);
        }
      else if (!strcmp(htoken, "-all"))
        {
        current_help = first_help;
        if (!tprintf("\n"))
          return(0);
        if (!tprintf("***** %s accepts these single character commands:\n", PGM))
          return(0);
        if (!tprintf("\n"))
          return(0);
    
        { help_ptr *list = sorted_help(0, &k);
        int q;
        if (!list)
          return (0);
        for (q = 0; q < k; q++)
          if (!print_help_item(list[q]))
            {
            free(list);
            return (0);
            }
        free(list);
        }
    
        if (!tprintf("\n"))
          return(0);
        if (!tprintf("***** %s accepts these keyword commands:\n", PGM)) 
          return(0);
        if (!tprintf("\t(UPPERCASE CHARACTERS INDICATE MINIMUM SYNTAX)\n"))
          return(0);
        if (!tprintf("\n"))
          return(0);
    
        { /* 2.0: keyword topics in alphabetical order; opposites stay together */
        help_ptr  *sorted;
        int        nh = 0, q;
        helper = first_help;
        do
          {
          if (helper->forlen > 0)
            nh++;
          helper = helper->next_help;
          } while (helper != first_help);
        sorted = (help_ptr *) malloc((nh + 1) * sizeof(help_ptr));
        if (!sorted)
          return (0);
        nh = 0;
        helper = first_help;
        do
          {
          if (helper->forlen > 0)
            sorted[nh++] = helper;
          helper = helper->next_help;
          } while (helper != first_help);
        qsort(sorted, nh, sizeof(help_ptr), help_cmp);
        for (q = 0; q < nh; q++)
          if (!print_help_item(sorted[q]))
            {
            free(sorted);
            return (0);
            }
        free(sorted);
        }
        }
      else
        if (!print_help_item(find_help_item(htoken)))
          {
          if (!find_help_item(htoken))
            (void)eprintf("No help available for topic '%s'\n", htoken);
          return (0);
          }
        else
          return (1);
      }
    }  
  else
    (void)eprintf("No help available for topic '%s'\n", line);
  return (0);
  } /* send_help */

