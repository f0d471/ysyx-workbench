/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>

// this should be enough
static char buf[65536] = {};
static char c_buf[65536] = {};
static char code_buf[65536 + 256] = {}; // a little larger than `c_buf`
static int buf_len = 0;
static int c_buf_len = 0;

static const char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

static uint32_t choose(uint32_t n) {
  return (uint32_t)rand() % n;
}

static void append_both(const char *nemu_str, const char *c_str) {
  buf_len += snprintf(buf + buf_len, sizeof(buf) - buf_len, "%s", nemu_str);
  c_buf_len += snprintf(c_buf + c_buf_len, sizeof(c_buf) - c_buf_len, "%s", c_str);
}

static void gen_spaces(void) {
  if (choose(3) == 0) {
    append_both(" ", " ");
  }
}

static void gen_num(void) {
  uint32_t num = choose(100);
  char nemu_num[16];
  char c_num[16];
  snprintf(nemu_num, sizeof(nemu_num), "%u", num);
  snprintf(c_num, sizeof(c_num), "%uu", num);
  append_both(nemu_num, c_num);
}

static void gen_rand_op(void) {
  switch (choose(4)) {
    case 0: append_both("+", "+"); break;
    case 1: append_both("-", "-"); break;
    case 2: append_both("*", "*"); break;
    default: append_both("/", "/"); break;
  }
}

static void gen_rand_expr_rec(int depth) {
  if (depth >= 8 || buf_len > 1000) {
    gen_spaces();
    gen_num();
    gen_spaces();
    return;
  }

  switch (choose(3)) {
    case 0:
      gen_spaces();
      gen_num();
      gen_spaces();
      break;
    case 1:
      gen_spaces();
      append_both("(", "(");
      gen_rand_expr_rec(depth + 1);
      append_both(")", ")");
      gen_spaces();
      break;
    default:
      gen_rand_expr_rec(depth + 1);
      gen_rand_op();
      gen_rand_expr_rec(depth + 1);
      break;
  }
}

static void gen_rand_expr(void) {
  buf_len = 0;
  c_buf_len = 0;
  buf[0] = '\0';
  c_buf[0] = '\0';
  gen_rand_expr_rec(0);
}

int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int count = 0;
  while (count < loop) {
    gen_rand_expr();

    snprintf(code_buf, sizeof(code_buf), code_format, c_buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc -Werror=div-by-zero /tmp/.code.c -o /tmp/.expr 2>/dev/null");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    unsigned result = 0;
    ret = fscanf(fp, "%u", &result);
    int status = pclose(fp);
    if (ret != 1 || status != 0) continue;

    printf("%u %s\n", result, buf);
    count ++;
  }
  return 0;
}