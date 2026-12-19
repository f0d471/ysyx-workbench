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

#include <isa.h>
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <errno.h>
#include <memory/vaddr.h>
#include <memory/paddr.h>

enum {
  TK_NOTYPE = 256,
  TK_EQ,
  TK_NEQ,
  TK_AND,
  TK_DEC,
  TK_HEX,
  TK_REG,
  TK_NEG,
  TK_DEREF,
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},             // spaces
  {"\\+", '+'},                  // plus
  {"-", '-'},                    // minus
  {"\\*", '*'},                  // multiply
  {"/", '/'},                    // divide
  {"\\(", '('},                  // left parenthesis
  {"\\)", ')'},                  // right parenthesis
  {"==", TK_EQ},                 // equal
  {"!=", TK_NEQ},                // not equal
  {"&&", TK_AND},                // logical and
  {"0[xX][0-9a-fA-F]+", TK_HEX}, // hexadecimal number (must be before TK_DEC!)
  {"[0-9]+", TK_DEC},            // decimal number
  {"\\$[a-zA-Z0-9$]+", TK_REG},  // register name
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */

void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[65536] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        // Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
        //     i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        if (rules[i].token_type == TK_NOTYPE) {
          break;
        }

        if (nr_token >= (int)ARRLEN(tokens)) {
          printf("Too many tokens\n");
          return false;
        }

        tokens[nr_token].type = rules[i].token_type;
        switch (rules[i].token_type) {
          case TK_HEX:
          case TK_REG:
          case TK_DEC:
            if (substr_len >= (int)sizeof(tokens[nr_token].str)) {
              printf("Token too long: %.*s\n", substr_len, substr_start);
              return false;
            }
            memcpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            break;
          default:
            tokens[nr_token].str[0] = '\0';
            break;
        }
        nr_token ++;

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

static bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')') {
    return false;
  }

  int depth = 0;
  for (int i = p; i <= q; i ++) {
    if (tokens[i].type == '(') {
      depth ++;
    } else if (tokens[i].type == ')') {
      depth --;
    }

    if (depth < 0) {
      return false;
    }
    if (depth == 0 && i < q) {
      return false;
    }
  }

  return depth == 0;
}

static int op_precedence(int type) {
  switch (type) {
    case TK_AND:
      return 1;
    case TK_EQ:
    case TK_NEQ:
      return 2;
    case '+':
    case '-':
      return 3;
    case '*':
    case '/':
      return 4;
    case TK_NEG:
    case TK_DEREF:
      return 5;
    default:
      return 0;
  }
}

static int find_dominant_op(int p, int q, bool *success) {
  int op = -1;
  int min_prec = 100;
  int depth = 0;

  for (int i = p; i <= q; i ++) {
    int t = tokens[i].type;
    if (t == '(') {
      depth ++;
      continue;
    }
    if (t == ')') {
      depth --;
      if (depth < 0) {
        *success = false;
        return -1;
      }
      continue;
    }
    if (depth > 0) {
      continue;
    }

    int prec = op_precedence(t);
    if (t == TK_NEG || t == TK_DEREF) {
      if (prec < min_prec) {
        min_prec = prec;
        op = i;
      }
    } else if (prec > 0 && prec <= min_prec) {
      min_prec = prec;
      op = i;
    }
  }

  if (depth != 0 || op == -1) {
    *success = false;
    return -1;
  }

  return op;
}

// A skipped operand still needs well-formed syntax and known register names.
static word_t eval(int p, int q, bool *success, bool execute) {
  if (p > q) {
    *success = false;
    return 0;
  } else if (p == q) {
    if (tokens[p].type == TK_DEC || tokens[p].type == TK_HEX) {
      int base = (tokens[p].type == TK_HEX) ? 16 : 10;
      errno = 0;
      unsigned long val = strtoul(tokens[p].str, NULL, base);
      if (errno != 0 || val > UINT32_MAX) {
        printf("Number out of range: %s\n", tokens[p].str);
        *success = false;
        return 0;
      }
      return (word_t)val;
    } else if (tokens[p].type == TK_REG) {
      return isa_reg_str2val(tokens[p].str + 1, success);
    } else {
      *success = false;
      return 0;
    }
  } else if (check_parentheses(p, q)) {
    return eval(p + 1, q - 1, success, execute);
  }

  int op = find_dominant_op(p, q, success);
  if (!(*success)) {
    return 0;
  }

  if (tokens[op].type == TK_NEG) {
    if (op != p) {
      *success = false;
      return 0;
    }
    word_t val = eval(op + 1, q, success, execute);
    if (!(*success)) {
      return 0;
    }
    return execute ? -val : 0;
  }

  if (tokens[op].type == TK_DEREF) {
    if (op != p) {
      *success = false;
      return 0;
    }
    word_t val = eval(op + 1, q, success, execute);
    if (!(*success)) {
      return 0;
    }
    if (!execute) {
      return 0;
    }
    if (!in_pmem(val) || !in_pmem(val + 3)) {
      printf("Address " FMT_WORD " is out of physical memory bounds\n", val);
      *success = false;
      return 0;
    }
    return vaddr_read(val, 4);
  }

  if (tokens[op].type == TK_AND) {
    word_t val1 = eval(p, op - 1, success, execute);
    if (!(*success)) {
      return 0;
    }
    bool evaluate_rhs = execute && val1 != 0;
    word_t val2 = eval(op + 1, q, success, evaluate_rhs);
    if (!(*success)) {
      return 0;
    }
    return evaluate_rhs && val2 != 0;
  }

  word_t val1 = eval(p, op - 1, success, execute);
  if (!(*success)) {
    return 0;
  }
  word_t val2 = eval(op + 1, q, success, execute);
  if (!(*success)) {
    return 0;
  }

  if (!execute) {
    return 0;
  }

  switch (tokens[op].type) {
    case '+': return val1 + val2;
    case '-': return val1 - val2;
    case '*': return val1 * val2;
    case '/':
      if (val2 == 0) {
        printf("Division by zero\n");
        *success = false;
        return 0;
      }
      return val1 / val2;
    case TK_EQ:  return val1 == val2;
    case TK_NEQ: return val1 != val2;
    default:
      *success = false;
      return 0;
  }
}

static bool is_value_token(int type) {
  return type == TK_DEC || type == TK_HEX || type == TK_REG || type == ')';
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  if (nr_token == 0) {
    *success = false;
    return 0;
  }

  for (int i = 0; i < nr_token; i ++) {
    if (tokens[i].type == '-' && (i == 0 || !is_value_token(tokens[i - 1].type))) {
      tokens[i].type = TK_NEG;
    } else if (tokens[i].type == '*' && (i == 0 || !is_value_token(tokens[i - 1].type))) {
      tokens[i].type = TK_DEREF;
    }
  }

  *success = true;
  return eval(0, nr_token - 1, success, true);
}
