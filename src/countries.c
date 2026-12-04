/*****************************************************************************
/*   countries.c -- EZScoring 2.0: team lookup by number, name or country code
/*
/*   team_find("usa" | "us" | "brazil" | "br" | "3") returns the team number.
/*   country_code(team name) returns the 2 character code for a team that
/*   is a country (matched by name, 3 letter code or 2 letter code).
/*****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "ezscoring.h"
#include "countries.h"
#include "ezscoring.ext"

typedef struct { const char *a2, *a3, *alt, *name; } country;
static const country tab[] = {
 {"AR","ARG","","Argentina"},{"AU","AUS","","Australia"},{"AT","AUT","","Austria"},
 {"AZ","AZE","","Azerbaijan"},{"BY","BLR","","Belarus"},{"BE","BEL","","Belgium"},
 {"BR","BRA","","Brazil"},{"BG","BGR","BUL","Bulgaria"},{"CA","CAN","","Canada"},
 {"CL","CHL","CHI","Chile"},{"CN","CHN","","China"},{"CO","COL","","Colombia"},
 {"HR","HRV","CRO","Croatia"},{"CU","CUB","","Cuba"},{"CZ","CZE","","Czech Republic"},
 {"DK","DNK","DEN","Denmark"},{"EG","EGY","","Egypt"},{"EE","EST","","Estonia"},
 {"FI","FIN","","Finland"},{"FR","FRA","","France"},{"DE","DEU","GER","Germany"},
 {"GB","GBR","","Great Britain"},{"GR","GRC","GRE","Greece"},{"HU","HUN","","Hungary"},
 {"IN","IND","","India"},{"ID","IDN","INA","Indonesia"},{"IR","IRN","","Iran"},
 {"IE","IRL","","Ireland"},{"IL","ISR","","Israel"},{"IT","ITA","","Italy"},
 {"JP","JPN","","Japan"},{"KZ","KAZ","","Kazakhstan"},{"KR","KOR","","South Korea"},
 {"MX","MEX","","Mexico"},{"NL","NLD","NED","Netherlands"},{"NZ","NZL","","New Zealand"},
 {"NO","NOR","","Norway"},{"PE","PER","","Peru"},{"PH","PHL","","Philippines"},
 {"PL","POL","","Poland"},{"PT","PRT","POR","Portugal"},{"RO","ROU","","Romania"},
 {"RS","SRB","","Serbia"},{"SK","SVK","","Slovakia"},{"SI","SVN","","Slovenia"},
 {"ZA","ZAF","RSA","South Africa"},{"ES","ESP","","Spain"},{"SE","SWE","","Sweden"},
 {"CH","CHE","SUI","Switzerland"},{"TH","THA","","Thailand"},{"TR","TUR","","Turkey"},
 {"UA","UKR","","Ukraine"},{"US","USA","","United States"},{"VE","VEN","","Venezuela"},
 {"VN","VNM","","Vietnam"},
 {NULL,NULL,NULL,NULL}
};

static int ieq(const char *a, const char *b)
  {
  for (; *a && *b; a++, b++)
    if (tolower((unsigned char) *a) != tolower((unsigned char) *b))
      return (0);
  return (*a == *b);
  }

/* does text t name country e (by name, 3 letter, IOC or 2 letter code)? */
static int names(const country *e, const char *t)
  {
  return (ieq(t, e->name) || ieq(t, e->a3) || ieq(t, e->a2) ||
          (e->alt[0] && ieq(t, e->alt)));
  }

char *country_code(const char *teamname)
  {
  const country *e;
  for (e = tab; e->a2; e++)
    if (names(e, teamname))
      return ((char *) e->a2);
  return (NULL);
  } /* country_code */

int team_find(const char *w)
  {
  team_ptr       t;
  const country *e;
  int            n = 0, hit = 0, i;
  size_t         len = strlen(w);

  if (!len)
    return (0);
  for (i = 0; w[i] && isdigit((unsigned char) w[i]); i++)
    ;
  if (!w[i])
    return (atoi(w));
  for (t = first_team; ISteam(t); t = t->td_next)       /* the exact name */
    if (ieq(t->td_name, w))
      return (t->td_number);
  for (e = tab; e->a2; e++)                             /* a country code */
    if (names(e, w))
      for (t = first_team; ISteam(t); t = t->td_next)
        if (names(e, t->td_name))
          return (t->td_number);
  for (t = first_team; ISteam(t); t = t->td_next)       /* a unique prefix */
    if (!strncasecmp(t->td_name, w, len))
      {
      n++;
      hit = t->td_number;
      }
  if (n == 1)
    return (hit);
  if (n > 1)
    (void)eprintf("'%s' matches %d teams; be more specific.\n", w, n);
  return (0);
  } /* team_find */

/* 2.0: divisions whose title contains text (case blind); returns the count  */
/* and fills divs[] with up to max pointers                                   */
int div_find(const char *text, div_ptr *divs, int max)
  {
  div_ptr  d;
  int      n = 0;
  size_t   len = strlen(text), i;

  if (!len)
    return (0);
  for (d = first_div; ISdiv(d) && n < max; d = d->td_next)
    for (i = 0; d->td_name[i]; i++)
      if (!strncasecmp(d->td_name + i, text, len))
        {
        divs[n++] = d;
        break;
        }
  return (n);
  } /* div_find */
