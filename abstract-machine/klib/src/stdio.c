#include <klib.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

typedef void (*emit_fn)(char ch, void *ctx);

struct buf_ctx {
  char *buf;
  size_t limit;
  size_t written;
  int bounded;
};

static void emit_putch(char ch, void *ctx) {
  (void)ctx;
  putch(ch);
}

static void emit_buf(char ch, void *ctx) {
  struct buf_ctx *c = ctx;
  if (!c->bounded) {
    c->buf[c->written] = ch;
  } else if (c->limit > 0 && c->written + 1 < c->limit) {
    c->buf[c->written] = ch;
  }
  c->written++;
}

static int format(emit_fn emit, void *ctx, const char *fmt, va_list ap) {
  int total = 0;
  const char *p = fmt;
  while (*p != '\0') {
    if (*p != '%') {
      emit(*p, ctx);
      total++;
      p++;
      continue;
    }
    p++;
    if (*p == '%') {
      emit('%', ctx);
      total++;
      p++;
      continue;
    }
    if (*p == 's') {
      const char *s = va_arg(ap, const char *);
      if (s == NULL) {
        s = "(null)";
      }
      while (*s != '\0') {
        emit(*s, ctx);
        total++;
        s++;
      }
      p++;
      continue;
    }
    if (*p == 'd') {
      int d = va_arg(ap, int);
      unsigned int u;
      if (d < 0) {
        emit('-', ctx);
        total++;
        u = 0u - (unsigned int)d;
      } else {
        u = (unsigned int)d;
      }
      char buf[12];
      int k = 0;
      do {
        buf[k] = '0' + (int)(u % 10);
        k++;
        u = u / 10;
      } while (u != 0);
      while (k > 0) {
        k--;
        emit(buf[k], ctx);
        total++;
      }
      p++;
      continue;
    }
    panic("stdio: unsupported format");
  }
  return total;
}

int vprintf(const char *fmt, va_list ap) {
  return format(emit_putch, NULL, fmt, ap);
}

int printf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vprintf(fmt, ap);
  va_end(ap);
  return r;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  struct buf_ctx c = { .buf = out, .limit = 0, .written = 0, .bounded = 0 };
  int r = format(emit_buf, &c, fmt, ap);
  out[c.written] = '\0';
  return r;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsprintf(out, fmt, ap);
  va_end(ap);
  return r;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  struct buf_ctx c = { .buf = out, .limit = n, .written = 0, .bounded = 1 };
  int r = format(emit_buf, &c, fmt, ap);
  if (n > 0) {
    size_t pos = (c.written < n - 1) ? c.written : n - 1;
    out[pos] = '\0';
  }
  return r;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return r;
}

int __am_vsscanf_internal(const char *str, const char **end_pstr, const char *fmt, va_list ap) {
  const char *pstr = str;
  const char *pfmt = fmt;
  int item = -1;
  while (*pfmt) {
    char ch = *pfmt ++;
    if (isspace(ch)) {
      for (ch = *pfmt; isspace(ch); ch = *(++ pfmt));
      for (ch = *pstr; isspace(ch); ch = *(++ pstr));
      item ++;
      continue;
    }
    switch (ch) {
      case '%': break;
      default:
        if (*pstr == ch) { // match
          pstr ++;
          item ++;
          continue;
        }
        goto end; // fail
    }

    char *p;
    ch = *pfmt ++;
    switch (ch) {
      // conversion specifier
      case 'd':
        *(va_arg(ap, int *)) = strtol(pstr, &p, 10);
        if (p == pstr) goto end; // fail
        pstr = p;
        item ++;
        break;

      case 'c':
        *(va_arg(ap, char *)) = *pstr ++;
        item ++;
        break;

      default:
        printf("Unsupported conversion specifier '%c'\n", ch);
        assert(0);
    }
  }

end:
  if (end_pstr) {
    *end_pstr = pstr;
  }
  return item;
}

int vsscanf(const char *str, const char *fmt, va_list ap) {
  return __am_vsscanf_internal(str, NULL, fmt, ap);
}

int sscanf(const char *str, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsscanf(str, fmt, ap);
  va_end(ap);
  return r;
}

int __isoc99_sscanf(const char *str, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int r = vsscanf(str, fmt, ap);
  va_end(ap);
  return r;
}

#endif
