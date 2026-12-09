/* reports.h -- EZScoring engine: the STATistics, ZEROscores and ABOut commands (2.4-r59: split out of ezscoring.c) */
#ifndef REPORTSD
#define REPORTSD
int about_cmd(char *line, int j);
int statistics_cmd(char *line, int j);
int zero_scores_cmd(char *line, int j);
#endif
