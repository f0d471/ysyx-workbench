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

#include "sdb.h"

#define NR_WP 32

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  char expr[256];
  word_t val;
} WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

static WP *new_wp() {
  if (free_ == NULL) {
    printf("No free watchpoints available (max %d)\n", NR_WP);
    return NULL;
  }

  WP *wp = free_;
  free_ = free_->next;

  wp->next = head;
  head = wp;

  return wp;
}

static void free_wp(WP *wp) {
  if (wp == NULL) {
    return;
  }

  if (head == wp) {
    head = wp->next;
  }else {
    WP *prev = head;
    while (prev != NULL && prev->next != wp) {
      prev = prev->next;
    }
    if (prev == NULL) {
      return;
    }
    prev->next = wp->next;
  }

  wp->next = free_;
  free_ = wp;
}

void wp_create(char *e) {
  if (e == NULL || e[0] == '\0') {
    printf("Usage: w EXPR\n");
    return;
  }

  if (strlen(e) >= sizeof(wp_pool[0].expr)) {
    printf("Expression too long (max %zu chars)\n", sizeof(wp_pool[0].expr) - 1);
    return;
  }

  bool success = false;
  word_t val = expr(e, &success);
  if (!success) {
    printf("Invalid expression: '%s'\n", e);
    return;
  }

  WP *wp = new_wp();
  if (wp == NULL) {
    return;
  }

  strcpy(wp->expr, e);
  wp->val = val;
  printf("Watchpoint %d: %s = %u (" FMT_WORD ")\n", wp->NO, wp->expr, wp->val, wp->val);
}

void wp_delete(int no) {
  for (WP *p = head; p != NULL; p = p->next) {
    if (p->NO == no) {
      free_wp(p);
      printf("Deleted watchpoint %d\n", no);
      return;
    }
  }

  printf("Watchpoint %d not found\n", no);
}

void wp_display(void) {
  if (head == NULL) {
    printf("No watchpoints.\n");
    return;
  }

  printf("%-4s %-12s %-12s %s\n", "NO", "Value(Dec)", "Value(Hex)", "Expr");
  for (WP *p = head; p != NULL; p = p->next) {
    printf("%-4d %-12u " FMT_WORD "   %s\n", p->NO, p->val, p->val, p->expr);
  }
}

bool wp_check(void) {
  bool triggered = false;
  for (WP *p = head; p != NULL; p = p->next) {
    bool success = false;
    word_t new_val = expr(p->expr, &success);
    if (!success) {
      printf("Watchpoint %d (%s) evaluation failed\n", p->NO, p->expr);
      continue;
    }

    if (new_val != p->val) {
      printf("Watchpoint %d: %s\n", p->NO, p->expr);
      printf("Old value = %u (" FMT_WORD ")\n", p->val, p->val);
      printf("New value = %u (" FMT_WORD ")\n", new_val, new_val);
      p->val = new_val;
      triggered = true;
    }
  }

  return triggered;
}