/* cformat.h -- EZScoring 2.0 per-meet competitor input format */
char *cformat_text      (void);
void  cformat_suspend   (int on);
int   cformat_active    (void);
int   cformat_command   (char *line);
void  cformat_restore   (char *text);
int   cformat_translate (char *in, char *out);
