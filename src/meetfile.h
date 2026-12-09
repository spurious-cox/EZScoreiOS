/* meetfile.h -- EZScoring engine: meet files (2.4-r59: split out of ezscoring.c) */
#ifndef MEETFILED
#define MEETFILED
int del_meet_file(char *name);
int last_meet_name(char *out, size_t len);
int list_meet_files(void);
int meet_file_cmd(char *line);
void new_meet_state(void);
int path_fix_case(char *path);
int read_meet_file(char *name);
char *resolve_meet_path(char *name, int forsave);
int save_meet_file(char *name);
int save_to_working_file(void);
#endif
