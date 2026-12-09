/*****************************************************************************
/*
/*                               A V E R Y
/*
/*       COPYRIGHT (c) 2026 Tim McCoy,  All rights reserved.
/*
/*  Award labels on label sheets.  The queued labels are drawn at their
/*  real positions on US Letter pages and written as a PDF, which the
/*  caller sends to a printer or saves.  Fonts are the built in Helvetica
/*  and Helvetica Bold, so nothing is embedded.  Sizes are in inches; the
/*  PDF uses points (72 to the inch).
/*
/*****************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "avery.h"
#include "ezstr.h"

#define PAGE_W  612.0
#define PAGE_H  792.0

typedef struct
  {
  const char *name;
  int         cols, rows;
  double      w, h;          /* label size */
  double      left, top;     /* sheet margins to the first label */
  double      px, py;        /* distance from one label to the next */
  } sheet_t;

/* Letter sheets.  The numbers follow Avery's published templates; check */
/* a new sheet with LABELSHEet -test before printing on real labels.     */
static const sheet_t presets[] =
  {
  { "5160", 3, 10, 2.625, 1.000, 0.1875, 0.500, 2.750, 1.000 },   /* address, 30 up     */
  { "5163", 2,  5, 4.000, 2.000, 0.1560, 0.500, 4.188, 2.000 },   /* shipping, 10 up    */
  { "5395", 2,  4, 3.375, 2.333, 0.6875, 0.550, 3.750, 2.523 }    /* name badge, 8 up   */
  };
#define NPRESETS ((int) (sizeof(presets) / sizeof(presets[0])))

int            avery_on = 0;
static sheet_t cur;
static char    cur_name[32] = "";
static double  ox = 0.0, oy = 0.0;

typedef struct { char t[5][160]; } cell_t;
static cell_t *q = NULL;
static int     nq = 0, qcap = 0;

/* Helvetica advance widths for characters 32..126, in 1/1000 of the size */
static const short wid_reg[95] = {
  278,278,355,556,556,889,667,191,333,333,389,584,278,333,278,278,556,556,556,556,556,556,556,556,556,556,278,278,584,584,584,556,1015,667,667,722,722,667,611,778,722,278,500,667,556,833,722,778,667,778,722,667,611,722,667,944,667,667,611,278,278,278,469,556,333,556,556,500,556,556,278,556,556,222,222,500,222,833,556,556,556,556,333,500,278,556,500,722,500,500,500,334,260,334,584 };

static const short wid_bold[95] = {
  278,333,474,556,556,889,722,238,333,333,389,584,278,333,278,278,556,556,556,556,556,556,556,556,556,556,333,333,584,584,584,611,975,722,722,722,722,667,611,778,722,278,556,722,611,833,722,778,667,778,722,667,611,722,667,944,667,667,611,333,278,333,584,556,333,556,611,556,611,556,333,611,611,278,278,556,278,889,611,611,611,611,389,556,333,611,556,778,556,556,500,389,280,389,584 };


/*****************************************************************************
/*  setup
/*****************************************************************************/
static void set_sheet(const sheet_t *s, const char *name)
  {
  cur = *s;
  (void) strncpy(cur_name, name, sizeof(cur_name) - 1);
  cur_name[sizeof(cur_name) - 1] = '\0';
  avery_on = 1;
  } /* set_sheet */

int avery_select(const char *name)
  {
  int  j;
  for (j = 0; j < NPRESETS; j++)
    if (!strcmp(name, presets[j].name))
      {
      set_sheet(&presets[j], presets[j].name);
      return (1);
      }
  return (0);
  } /* avery_select */

int avery_custom(int cols, int rows, double w, double h,
                 double left, double top, double px, double py)
  {
  sheet_t  s;

  if (cols < 1 || rows < 1 || w <= 0.0 || h <= 0.0 || px < w || py < h ||
      left < 0.0 || top < 0.0 ||
      left + (cols - 1) * px + w > 8.5001 || top + (rows - 1) * py + h > 11.0001)
    return (0);
  s.name = "custom";
  s.cols = cols; s.rows = rows; s.w = w; s.h = h;
  s.left = left; s.top = top; s.px = px; s.py = py;
  set_sheet(&s, "custom");
  return (1);
  } /* avery_custom */

void avery_off(void)
  {
  avery_on = 0;
  nq = 0;
  } /* avery_off */

void avery_offset(double dx, double dy)
  {
  ox = dx;
  oy = dy;
  } /* avery_offset */

void avery_info(void)
  {
  int  j;

  if (avery_on)
    (void) printf("Label sheet %s: %d across, %d down, labels %.3f x %.3f in, first label %.3f in from the left and %.3f in from the top, spacing %.3f x %.3f in.\n",
                  cur_name, cur.cols, cur.rows, cur.w, cur.h, cur.left, cur.top, cur.px, cur.py);
  else
    (void) printf("Label sheets are off: LABel prints text lines.\n");
  if (ox != 0.0 || oy != 0.0)
    (void) printf("Alignment offset: %.3f in right, %.3f in down.\n", ox, oy);
  (void) printf("Sheets: ");
  for (j = 0; j < NPRESETS; j++)
    (void) printf("%s%s", presets[j].name, (j + 1 < NPRESETS) ? ", " : "\n");
  } /* avery_info */

/*****************************************************************************
/*  the queue of labels
/*****************************************************************************/
static cell_t *next_cell(void)
  {
  if (nq >= qcap)
    {
    int      ncap = qcap ? qcap * 2 : 64;
    cell_t  *nqp = (cell_t *) realloc(q, (size_t) ncap * sizeof(cell_t));
    if (!nqp)
      return (NULL);
    q = nqp;
    qcap = ncap;
    }
  (void) memset(&q[nq], 0, sizeof(cell_t));
  return (&q[nq++]);
  } /* next_cell */

void avery_skip(int n)
  {
  while (n-- > 0)
    if (!next_cell())
      break;
  } /* avery_skip */

void avery_add(const char *l1, const char *l2, const char *l3,
               const char *l4, const char *l5)
  {
  const char *src[5];
  cell_t     *c = next_cell();
  int         j;

  if (!c)
    return;
  src[0] = l1; src[1] = l2; src[2] = l3; src[3] = l4; src[4] = l5;
  for (j = 0; j < 5; j++)
    if (src[j])
      (void) strncpy(c->t[j], src[j], sizeof(c->t[j]) - 1);
  } /* avery_add */

int avery_count(void)
  {
  return (nq);
  } /* avery_count */

/*****************************************************************************
/*  a growing buffer for the PDF
/*****************************************************************************/
typedef struct { char *b; long n, cap; } buf_t;

static void bput(buf_t *x, const char *s, long len)
  {
  if (x->n + len + 1 > x->cap)
    {
    long   ncap = (x->cap ? x->cap : 4096);
    char  *nb;
    while (ncap < x->n + len + 1)
      ncap *= 2;
    nb = (char *) realloc(x->b, (size_t) ncap);
    if (!nb)
      return;
    x->b = nb;
    x->cap = ncap;
    }
  (void) memcpy(x->b + x->n, s, (size_t) len);
  x->n += len;
  x->b[x->n] = '\0';
  } /* bput */

static void bprintf(buf_t *x, const char *fmt, ...)
  {
  char     tmp[512];
  va_list  ap;
  int      len;

  va_start(ap, fmt);
  len = vsnprintf(tmp, sizeof tmp, fmt, ap);
  va_end(ap);
  if (len > 0)
    bput(x, tmp, (len < (int) sizeof tmp) ? len : (int) sizeof tmp - 1);
  } /* bprintf */

/*****************************************************************************
/*  text: UTF-8 in, WinAnsi out; widths from the table
/*****************************************************************************/
/* the next character of s as a Latin-1 code (? when it has none); *adv is its length */
static int next_char(const unsigned char *s, int *adv)
  {
  if (s[0] < 0x80)
    {
    *adv = 1;
    return ((s[0] < 32) ? ' ' : s[0]);
    }
  if ((s[0] == 0xC2 || s[0] == 0xC3) && (s[1] & 0xC0) == 0x80)
    {
    *adv = 2;
    return (((s[0] & 0x03) << 6) | (s[1] & 0x3F));
    }
  *adv = 1;
  while ((s[*adv] & 0xC0) == 0x80)
    (*adv)++;                       /* skip the rest of a longer sequence */
  return ('?');
  } /* next_char */

static double text_width(const char *str, int bold, double size)
  {
  const unsigned char *s = (const unsigned char *) str;
  double               w = 0.0;
  int                  adv, ch;

  while (*s)
    {
    ch = next_char(s, &adv);
    w += (ch >= 32 && ch <= 126) ? (bold ? wid_bold[ch - 32] : wid_reg[ch - 32]) : 556;
    s += adv;
    }
  return (w * size / 1000.0);
  } /* text_width */

static void put_text(buf_t *c, int bold, double size, double x, double y, const char *str)
  {
  const unsigned char *s = (const unsigned char *) str;
  int                  adv, ch;

  bprintf(c, "BT /F%d %.2f Tf %.2f %.2f Td (", bold ? 2 : 1, size, x, y);
  while (*s)
    {
    ch = next_char(s, &adv);
    if (ch == '(' || ch == ')' || ch == '\\')
      bprintf(c, "\\%c", ch);
    else if (ch >= 32 && ch <= 126)
      bprintf(c, "%c", ch);
    else
      bprintf(c, "\\%03o", ch);
    s += adv;
    }
  bprintf(c, ") Tj ET\n");
  } /* put_text */

/*****************************************************************************
/*  one label: up to five centered lines, each shrunk to fit the width,
/*  the whole block centered up and down
/*****************************************************************************/
static void draw_label(buf_t *c, double xin, double yin, const cell_t *cell)
  {
  static const double base[5] = { 8.0, 7.5, 13.0, 10.5, 8.0 };
  static const int    bold[5] = { 0, 0, 1, 1, 0 };
  double  size[5], total = 0.0, pad = 0.10 * 72.0;
  double  avail = cur.w * 72.0 - 2.0 * pad;
  double  boxh = cur.h * 72.0 - 2.0 * pad;
  double  y, x0 = xin * 72.0, top = PAGE_H - yin * 72.0;
  double  k = cur.h / 1.4;               /* bigger labels get bigger type */
  int     j;

  if (k < 0.7) k = 0.7;
  if (k > 1.7) k = 1.7;

  for (j = 0; j < 5; j++)
    {
    size[j] = 0.0;
    if (!cell->t[j][0])
      continue;
    size[j] = base[j] * k;
    while (size[j] > 5.0 && text_width(cell->t[j], bold[j], size[j]) > avail)
      size[j] -= 0.25;
    total += size[j] * 1.25;
    }
  if (total > boxh && total > 0.0)
    {
    double  f = boxh / total;
    for (j = 0; j < 5; j++)
      size[j] *= f;
    total = boxh;
    }
  y = top - pad - (boxh - total) / 2.0;
  for (j = 0; j < 5; j++)
    {
    if (size[j] <= 0.0)
      continue;
    put_text(c, bold[j], size[j],
             x0 + (cur.w * 72.0 - text_width(cell->t[j], bold[j], size[j])) / 2.0,
             y - size[j] * 0.95, cell->t[j]);
    y -= size[j] * 1.25;
    }
  } /* draw_label */

/*****************************************************************************
/*  assemble the PDF.  Page i uses objects 5+2i (page) and 6+2i (content).
/*****************************************************************************/
static long *offs = NULL;

static void obj_begin(buf_t *x, int n)
  {
  offs[n] = x->n;
  bprintf(x, "%d 0 obj\n", n);
  } /* obj_begin */

static char *build_pdf(buf_t *pages, int npages, long *len)
  {
  buf_t  x = { NULL, 0, 0 };
  int    j, nobj = 4 + 2 * npages;
  long   xref;

  offs = (long *) calloc((size_t) nobj + 1, sizeof(long));
  if (!offs)
    return (NULL);
  bprintf(&x, "%%PDF-1.4\n");
  obj_begin(&x, 1);
  bprintf(&x, "<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");
  obj_begin(&x, 2);
  bprintf(&x, "<< /Type /Pages /Count %d /Kids [", npages);
  for (j = 0; j < npages; j++)
    bprintf(&x, " %d 0 R", 5 + 2 * j);
  bprintf(&x, " ] >>\nendobj\n");
  obj_begin(&x, 3);
  bprintf(&x, "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>\nendobj\n");
  obj_begin(&x, 4);
  bprintf(&x, "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>\nendobj\n");
  for (j = 0; j < npages; j++)
    {
    obj_begin(&x, 5 + 2 * j);
    bprintf(&x, "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Contents %d 0 R "
                "/Resources << /Font << /F1 3 0 R /F2 4 0 R >> >> >>\nendobj\n", 6 + 2 * j);
    obj_begin(&x, 6 + 2 * j);
    bprintf(&x, "<< /Length %ld >>\nstream\n", pages[j].n);
    bput(&x, pages[j].b ? pages[j].b : "", pages[j].n);
    bprintf(&x, "endstream\nendobj\n");
    }
  xref = x.n;
  bprintf(&x, "xref\n0 %d\n0000000000 65535 f \n", nobj + 1);
  for (j = 1; j <= nobj; j++)
    bprintf(&x, "%010ld 00000 n \n", offs[j]);
  bprintf(&x, "trailer\n<< /Size %d /Root 1 0 R >>\nstartxref\n%ld\n%%%%EOF\n", nobj + 1, xref);
  free(offs);
  offs = NULL;
  *len = x.n;
  return (x.b);
  } /* build_pdf */

static int send_pages(buf_t *pages, int npages)
  {
  long   len = 0;
  char  *pdf = build_pdf(pages, npages, &len);
  int    j, ok = 0;

  if (pdf)
    ok = deliver_pdf(pdf, len);
  free(pdf);
  for (j = 0; j < npages; j++)
    free(pages[j].b);
  free(pages);
  return (ok);
  } /* send_pages */

/*****************************************************************************
/*  the queued labels
/*****************************************************************************/
int avery_flush(void)
  {
  int     per = cur.cols * cur.rows;
  int     npages, j, ok;
  buf_t  *pages;

  if (!avery_on || nq <= 0)
    {
    nq = 0;
    (void) printf("No labels to print.\n");
    return (0);
    }
  npages = (nq + per - 1) / per;
  pages = (buf_t *) calloc((size_t) npages, sizeof(buf_t));
  if (!pages)
    return (0);
  for (j = 0; j < nq; j++)
    {
    int  idx = j % per;
    if (q[j].t[0][0] || q[j].t[1][0] || q[j].t[2][0] || q[j].t[3][0] || q[j].t[4][0])
      draw_label(&pages[j / per],
                 cur.left + (idx % cur.cols) * cur.px + ox,
                 cur.top + (idx / cur.cols) * cur.py + oy, &q[j]);
    }
  (void) printf("%d label%s on %d sheet%s.\n", nq, (nq == 1) ? "" : "s", npages, (npages == 1) ? "" : "s");
  nq = 0;
  ok = send_pages(pages, npages);
  return (ok);
  } /* avery_flush */

/*****************************************************************************
/*  the alignment page: every label outlined and numbered
/*****************************************************************************/
int avery_test(void)
  {
  int     per, j;
  buf_t  *pages;
  char    a[64], b[64], num[16];

  if (!avery_on)
    {
    (void) printf("Choose a sheet first: LABELSHEet 5395.\n");
    return (0);
    }
  per = cur.cols * cur.rows;
  pages = (buf_t *) calloc(1, sizeof(buf_t));
  if (!pages)
    return (0);
  bprintf(&pages[0], "0.5 w\n");
  for (j = 0; j < per; j++)
    {
    double  x = (cur.left + (j % cur.cols) * cur.px + ox) * 72.0;
    double  y = PAGE_H - (cur.top + (j / cur.cols) * cur.py + oy + cur.h) * 72.0;
    cell_t  cell;

    bprintf(&pages[0], "%.2f %.2f %.2f %.2f re S\n", x, y, cur.w * 72.0, cur.h * 72.0);
    (void) memset(&cell, 0, sizeof cell);
    (void) ez_sprintf(num, "%d", j + 1);
    (void) ez_sprintf(a, "Sheet %s", cur_name);
    (void) ez_sprintf(b, "%.3f x %.3f in", cur.w, cur.h);
    (void) ez_strcpy(cell.t[2], num);
    (void) ez_strcpy(cell.t[3], a);
    (void) ez_strcpy(cell.t[4], b);
    draw_label(&pages[0], cur.left + (j % cur.cols) * cur.px + ox,
               cur.top + (j / cur.cols) * cur.py + oy, &cell);
    }
  (void) printf("Alignment page: %d outlines. Print it at 100%% (actual size), lay it over a label sheet and hold both to the light.\n", per);
  return (send_pages(pages, 1));
  } /* avery_test */
