/* meetdb.h -- EZScoring 2.0 SQLite meet files */
int meetdb_is_db_name (char *name);
int meetdb_save       (char *filename);
int meetdb_load       (char *filename);
int meetdb_describe (char *filename);
extern char meetdb_template[];
char *template_base_name (void);
int meetdb_is_sqlite (char *path);
int meetdb_summary (char *filename, char *title, int tlen, int *ncomp);
