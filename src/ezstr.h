#ifndef EZSTR_H
#define EZSTR_H
#include <stdio.h>
#include <string.h>

/* Bounded string helpers.  The destination must be a char ARRAY: its size is taken with  */
/* sizeof, and a pointer destination is a compile error (use the _n form with a size).   */
#define EZ_NEED_ARRAY(a)  ((void) sizeof(char[1 - 2 * __builtin_types_compatible_p(__typeof__(a), __typeof__(&(a)[0]))]))
#define ez_sprintf(dst, ...)   (EZ_NEED_ARRAY(dst), snprintf((dst), sizeof(dst), __VA_ARGS__))
#define ez_strcpy(dst, src)    (EZ_NEED_ARRAY(dst), snprintf((dst), sizeof(dst), "%s", (src)))
#define ez_strcat(dst, src)    (EZ_NEED_ARRAY(dst), (void) strlcat((dst), (src), sizeof(dst)))
#define ez_sprintf_n(dst, n, ...)  snprintf((dst), (n), __VA_ARGS__)
#define ez_strcpy_n(dst, n, src)   snprintf((dst), (n), "%s", (src))
#define ez_strcat_n(dst, n, src)   ((void) strlcat((dst), (src), (n)))
/* dst was allocated with strlen(src) + 1 bytes just before: the copy cannot overflow */
#define ez_strcpy_fit(dst, src)    ((void) memcpy((dst), (src), strlen(src) + 1))

#endif
