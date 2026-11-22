/*
SPDX-License-Identifier: GPL-3.0-or-later

Copyright (C) 2026 Lionel Tchernatinsky mailto:lionel@tchernatins.ky
*/

/* Headless test runner for the LH5801 Sail model.
   It reads test cases from .lht files (format: test/README.md), runs each
   one through lh5801_step() on a private flat memory, and compares the
   complete machine state: every register, flag and memory byte that a
   case does not list in "expect" must be unchanged. */

#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lh5801_model.h"

#define MEM_SIZE 0x10000
#define MAX_LINE 1024
#define MAX_NAME 128
#define MAX_MSG 4096

static uint8_t mem[2][MEM_SIZE];
static uint8_t mem_expected[2][MEM_SIZE];

static uint64_t hook_read(uint64_t me, uint64_t addr)
{
  return mem[me & 1][addr & 0xFFFF];
}

static void hook_write(uint64_t me, uint64_t addr, uint64_t byte)
{
  mem[me & 1][addr & 0xFFFF] = (uint8_t)byte;
}

/* ---- register table -------------------------------------------------- */

enum reg_id { R_PC, R_S, R_X, R_Y, R_U, R_V, R_A, R_T, R_TM, R_IN, R_IR,
              R_PU, R_PV, R_DISP, R_HALT, R_COUNT };

static const struct { const char *name; unsigned mask; } reg_info[R_COUNT] = {
  {"PC", 0xFFFF}, {"S", 0xFFFF}, {"X", 0xFFFF}, {"Y", 0xFFFF},
  {"U", 0xFFFF}, {"V", 0xFFFF}, {"A", 0xFF}, {"T", 0x1F},
  {"TM", 0x1FF}, {"IN", 0xFF}, {"IR", 0x0F},
  {"PU", 1}, {"PV", 1}, {"DISP", 1}, {"HALT", 1},
};

/* Flags are bits of T: H=4 V=3 Z=2 IE=1 C=0. They are written T.C, T.Z...
   because V alone is the V register. */
static const struct { const char *name; unsigned bit; } flag_info[] = {
  {"T.C", 0}, {"T.IE", 1}, {"T.Z", 2}, {"T.V", 3}, {"T.H", 4},
};
#define FLAG_COUNT (sizeof(flag_info) / sizeof(flag_info[0]))

typedef struct { unsigned v[R_COUNT]; } state_t;

static void state_to_model(const state_t *s)
{
  struct lh5801_regs r;
  r.pc = s->v[R_PC]; r.s = s->v[R_S]; r.x = s->v[R_X]; r.y = s->v[R_Y];
  r.u = s->v[R_U]; r.v = s->v[R_V]; r.a = s->v[R_A]; r.t = s->v[R_T];
  r.tm = s->v[R_TM]; r.in = s->v[R_IN]; r.ir = s->v[R_IR];
  r.pu = s->v[R_PU]; r.pv = s->v[R_PV]; r.disp = s->v[R_DISP];
  lh5801_reset(r.pc);
  lh5801_set_regs(&r);
  lh5801_set_halt(s->v[R_HALT]);
}

static void state_from_model(state_t *s)
{
  struct lh5801_regs r;
  lh5801_get_regs(&r);
  s->v[R_PC] = r.pc; s->v[R_S] = r.s; s->v[R_X] = r.x; s->v[R_Y] = r.y;
  s->v[R_U] = r.u; s->v[R_V] = r.v; s->v[R_A] = r.a; s->v[R_T] = r.t & 0x1F;
  s->v[R_TM] = r.tm; s->v[R_IN] = r.in; s->v[R_IR] = r.ir;
  s->v[R_PU] = r.pu; s->v[R_PV] = r.pv; s->v[R_DISP] = r.disp;
  s->v[R_HALT] = lh5801_get_halt();
}

/* ---- one test case --------------------------------------------------- */

typedef struct {
  char name[MAX_NAME];
  char xfail[MAX_LINE];
  int is_xfail;
  int start_line;
  state_t init;
  state_t expect;       /* built at "step": starts as a copy of init */
  int steps;
  int stepped;          /* "step" seen: later lines must be expectations */
  long expect_cycles;   /* -1: not checked */
} case_t;

static const char *cur_file;
static int cur_line;

static void parse_error(const char *fmt, ...)
{
  va_list ap;
  fprintf(stderr, "%s:%d: error: ", cur_file, cur_line);
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
  exit(2);
}

static unsigned parse_hex(const char *s, unsigned mask, const char *what)
{
  char *end;
  unsigned long v;

  if (*s == '\0')
    parse_error("missing value for %s", what);
  v = strtoul(s, &end, 16);
  if (*end != '\0')
    parse_error("bad hexadecimal value '%s' for %s", s, what);
  if (v & ~(unsigned long)mask)
    parse_error("value %s does not fit in %s", s, what);
  return (unsigned)v;
}

/* NAME=HEX for a register or a flag. Returns 0 when NAME is unknown. */
static int assign(state_t *st, const char *name, const char *value)
{
  for (int i = 0; i < R_COUNT; i++)
    if (strcmp(name, reg_info[i].name) == 0)
      {
        st->v[i] = parse_hex(value, reg_info[i].mask, name);
        return 1;
      }
  for (size_t i = 0; i < FLAG_COUNT; i++)
    if (strcmp(name, flag_info[i].name) == 0)
      {
        unsigned b = parse_hex(value, 1, name);
        st->v[R_T] = (st->v[R_T] & ~(1u << flag_info[i].bit)) | (b << flag_info[i].bit);
        return 1;
      }
  return 0;
}

/* "ADDR: BB BB ..." into the given memory image. */
static void parse_mem(uint8_t *image, char *args)
{
  char *colon = strchr(args, ':');
  char *tok;
  unsigned addr;
  int count = 0;

  if (!colon)
    parse_error("expected 'ADDR: BYTE ...'");
  *colon = '\0';
  while (*args == ' ' || *args == '\t')
    args++;
  for (char *e = args + strlen(args); e > args && isspace((unsigned char)e[-1]); )
    *--e = '\0';
  addr = parse_hex(args, 0xFFFF, "address");
  for (tok = strtok(colon + 1, " \t"); tok; tok = strtok(NULL, " \t"))
    {
      if (addr >= MEM_SIZE)
        parse_error("memory data runs past FFFF");
      image[addr++] = (uint8_t)parse_hex(tok, 0xFF, "byte");
      count++;
    }
  if (count == 0)
    parse_error("no bytes after the address");
}

static void parse_assignments(case_t *c, state_t *st, char *args, int allow_cycles)
{
  int count = 0;

  for (char *tok = strtok(args, " \t"); tok; tok = strtok(NULL, " \t"))
    {
      char *eq = strchr(tok, '=');
      if (!eq)
        parse_error("expected NAME=VALUE, got '%s'", tok);
      *eq = '\0';
      if (allow_cycles && strcmp(tok, "cycles") == 0)
        {
          char *end;
          c->expect_cycles = strtol(eq + 1, &end, 10);
          if (*end != '\0' || eq[1] == '\0' || c->expect_cycles < 0)
            parse_error("bad decimal cycle count '%s'", eq + 1);
        }
      else if (!assign(st, tok, eq + 1))
        parse_error("unknown register or flag '%s'", tok);
      count++;
    }
  if (count == 0)
    parse_error("nothing to assign");
}

/* ---- running and comparing ------------------------------------------- */

static int msg_append(char *msg, const char *fmt, ...)
{
  size_t n = strlen(msg);
  va_list ap;

  va_start(ap, fmt);
  vsnprintf(msg + n, MAX_MSG - n, fmt, ap);
  va_end(ap);
  return 1;
}

/* Returns the number of mismatches and describes them in msg. */
static int run_case(const case_t *c, char *msg)
{
  state_t got;
  long cycles = 0;
  int bad = 0;

  msg[0] = '\0';
  state_to_model(&c->init);
  for (int i = 0; i < c->steps; i++)
    {
      int n = lh5801_step();
      if (n < 0)
        return msg_append(msg, "    step %d: decode failed or Sail exception\n", i + 1);
      cycles += n;
    }
  state_from_model(&got);

  for (int i = 0; i < R_COUNT; i++)
    if (got.v[i] != c->expect.v[i])
      {
        bad += msg_append(msg, "    %-4s expected %X, got %X\n",
                          reg_info[i].name, c->expect.v[i], got.v[i]);
        if (i == R_T)
          for (size_t f = 0; f < FLAG_COUNT; f++)
            {
              unsigned e = (c->expect.v[R_T] >> flag_info[f].bit) & 1;
              unsigned g = (got.v[R_T] >> flag_info[f].bit) & 1;
              if (e != g)
                msg_append(msg, "      %-4s expected %u, got %u\n",
                           flag_info[f].name, e, g);
            }
      }
  if (c->expect_cycles >= 0 && cycles != c->expect_cycles)
    bad += msg_append(msg, "    cycles expected %ld, got %ld\n", c->expect_cycles, cycles);

  for (int me = 0; me < 2; me++)
    {
      int shown = 0;
      for (unsigned a = 0; a < MEM_SIZE; a++)
        if (mem[me][a] != mem_expected[me][a])
          {
            bad++;
            if (shown++ < 8)
              msg_append(msg, "    %s %04X expected %02X, got %02X\n",
                         me ? "mem1" : "mem ", a, mem_expected[me][a], mem[me][a]);
          }
      if (shown > 8)
        msg_append(msg, "    ... %d more differences in %s\n", shown - 8, me ? "mem1" : "mem");
    }
  return bad;
}

/* ---- driver ---------------------------------------------------------- */

static struct {
  int pass, fail, xfail, xpass, skipped;
} totals;

static int opt_verbose;
static int opt_expect_fail;
static const char *opt_filter;

static void finish_case(const case_t *c)
{
  char msg[MAX_MSG];
  int bad;

  if (!c->stepped)
    {
      cur_line = c->start_line;
      parse_error("test '%s' has no 'step' line", c->name);
    }
  if (opt_filter && !strstr(c->name, opt_filter))
    {
      totals.skipped++;
      return;
    }
  bad = run_case(c, msg);
  if (opt_expect_fail)
    bad = !bad, snprintf(msg, sizeof msg, "    the runner did not detect the mismatch\n");

  if (c->is_xfail && bad)
    {
      totals.xfail++;
      if (opt_verbose)
        printf("xfail  %s:%d %s (%s)\n", cur_file, c->start_line, c->name, c->xfail);
    }
  else if (c->is_xfail)
    {
      totals.xpass++;
      printf("XPASS  %s:%d %s: passes now, remove 'xfail' (%s)\n",
             cur_file, c->start_line, c->name, c->xfail);
    }
  else if (bad)
    {
      totals.fail++;
      printf("FAIL   %s:%d %s\n%s", cur_file, c->start_line, c->name, msg);
    }
  else
    {
      totals.pass++;
      if (opt_verbose)
        printf("ok     %s:%d %s\n", cur_file, c->start_line, c->name);
    }
}

static void run_file(const char *path)
{
  FILE *f = fopen(path, "r");
  char line[MAX_LINE];
  case_t c;
  int in_case = 0;

  if (!f)
    {
      perror(path);
      exit(2);
    }
  cur_file = path;
  cur_line = 0;
  while (fgets(line, sizeof line, f))
    {
      char *p = line, *args, *hash;

      cur_line++;
      if ((hash = strchr(line, '#')) != NULL)
        *hash = '\0';
      for (char *e = line + strlen(line); e > line && isspace((unsigned char)e[-1]); )
        *--e = '\0';
      while (isspace((unsigned char)*p))
        p++;
      if (*p == '\0')
        continue;
      args = p;
      while (*args && !isspace((unsigned char)*args))
        args++;
      if (*args)
        *args++ = '\0';
      while (isspace((unsigned char)*args))
        args++;

      if (strcmp(p, "test") == 0)
        {
          if (in_case)
            parse_error("'test' inside test '%s': missing 'end'", c.name);
          if (*args == '\0' || strlen(args) >= MAX_NAME)
            parse_error("missing or too long test name");
          memset(&c, 0, sizeof c);
          strcpy(c.name, args);
          c.start_line = cur_line;
          c.steps = 1;
          c.expect_cycles = -1;
          memset(mem, 0, sizeof mem);
          in_case = 1;
          continue;
        }
      if (!in_case)
        parse_error("'%s' outside a test", p);

      if (strcmp(p, "end") == 0)
        {
          finish_case(&c);
          in_case = 0;
        }
      else if (strcmp(p, "xfail") == 0)
        {
          if (*args == '\0')
            parse_error("'xfail' needs a reason");
          c.is_xfail = 1;
          strcpy(c.xfail, args);
        }
      else if (strcmp(p, "step") == 0)
        {
          if (c.stepped)
            parse_error("only one 'step' line per test");
          if (*args)
            {
              char *end;
              c.steps = (int)strtol(args, &end, 10);
              if (*end != '\0' || c.steps < 1)
                parse_error("bad step count '%s'", args);
            }
          c.stepped = 1;
          c.expect = c.init;
          memcpy(mem_expected, mem, sizeof mem);
        }
      else if (strcmp(p, "reg") == 0 || strcmp(p, "mem") == 0 || strcmp(p, "mem1") == 0)
        {
          if (c.stepped)
            parse_error("'%s' after 'step': use 'expect %s ...'", p, p);
          if (p[0] == 'r')
            parse_assignments(&c, &c.init, args, 0);
          else
            parse_mem(mem[p[3] == '1'], args);
        }
      else if (strcmp(p, "expect") == 0)
        {
          if (!c.stepped)
            parse_error("'expect' before 'step'");
          if (strncmp(args, "mem1", 4) == 0 && isspace((unsigned char)args[4]))
            parse_mem(mem_expected[1], args + 4);
          else if (strncmp(args, "mem", 3) == 0 && isspace((unsigned char)args[3]))
            parse_mem(mem_expected[0], args + 3);
          else
            parse_assignments(&c, &c.expect, args, 1);
        }
      else
        parse_error("unknown directive '%s'", p);
    }
  if (in_case)
    parse_error("test '%s' has no 'end'", c.name);
  fclose(f);
}

int main(int argc, char **argv)
{
  int files = 0;

  lh5801_set_mem_hooks(hook_read, hook_write);
  lh5801_set_flat_mem(1);
  lh5801_model_init();

  for (int i = 1; i < argc; i++)
    {
      if (strcmp(argv[i], "-v") == 0)
        opt_verbose = 1;
      else if (strcmp(argv[i], "--expect-fail") == 0)
        opt_expect_fail = 1;
      else if (strcmp(argv[i], "-k") == 0 && i + 1 < argc)
        opt_filter = argv[++i];
      else if (argv[i][0] == '-')
        {
          fprintf(stderr, "usage: %s [-v] [-k SUBSTRING] [--expect-fail] FILE.lht ...\n", argv[0]);
          return 2;
        }
      else
        {
          run_file(argv[i]);
          files++;
        }
    }
  if (files == 0)
    {
      fprintf(stderr, "%s: no test file given\n", argv[0]);
      return 2;
    }

  printf("%d passed, %d failed, %d expected failures, %d unexpected passes",
         totals.pass, totals.fail, totals.xfail, totals.xpass);
  if (totals.skipped)
    printf(", %d filtered out", totals.skipped);
  printf(" (%d files)\n", files);
  if (totals.pass + totals.fail + totals.xfail + totals.xpass == 0)
    {
      fprintf(stderr, "no test ran\n");
      return 2;
    }
  return (totals.fail || totals.xpass) ? 1 : 0;
}
