/* countries.h -- EZScoring 2.0 team lookup and country codes */
char *country_code (const char *teamname);
int   team_find    (const char *word);
int   show_team_members (int teamno, int event, int all, int stat);
int   div_find    (const char *text, div_ptr *divs, int max);
int   show_division_members (int div, int sub, int event, int all, int stat);
