/* templates.h -- EZScoring engine: templates and bundled examples (2.4-r59: split out of ezscoring.c) */
#ifndef TEMPLATESD
#define TEMPLATESD
int delete_template_file(char *name);
void list_examples(void);
void list_matches(void);
void list_templates(void);
int save_template_file(char *name);
void show_example(char *name, int install);
void show_template(void);
int template_meet_file(char *name);
#endif
