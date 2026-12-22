/* Compile once against libc and once against the actual AM objects. */
#include <limits.h>
#include <stddef.h>
#ifdef ORACLE
#include <stdio.h>
#include <string.h>
#else
#include <klib.h>
static char serial[32];
static size_t used;
void putch(char c) { if (used < sizeof(serial)) serial[used++] = c; }
void halt(int code) { __builtin_trap(); }
#endif

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

static int same(const char *a, const char *b, size_t n) {
  for (size_t i = 0; i < n; i++) if (a[i] != b[i]) return 0;
  return 1;
}

int main(void) {
  char a[32], b[32], hi[] = { (char)0xff, 0 }, lo[] = { (char)0x80, 0 };
  CHECK(strlen("") == 0 && strlen("abc") == 3);
  CHECK(strcmp(hi, lo) > 0 && strcmp("", "x") < 0 && strcmp("a", "a") == 0);
  CHECK(strncmp(hi, "a", 1) > 0 && strncmp("ab", "ac", 1) == 0);
  CHECK(strncmp("ab", "ac", 2) < 0 && strncmp("a", "z", 0) == 0);
  a[3] = '!';
  CHECK(strcpy(a, "aa") == a && same(a, "aa\0!", 4));
  CHECK(strchr(a, 'a') == a && strrchr(a, 'a') == a + 1);
  CHECK(strchr(a, 0) == a + 2 && strrchr(a, 'q') == NULL);
  CHECK(strcat(a, "b") == a && same(a, "aab", 4));
  CHECK(memcmp(hi, lo, 1) > 0 && memcmp("a", "b", 0) == 0);
  for (int n = 0; n <= 8; n++) {
    for (int i = 0; i < 10; i++) a[i] = b[i] = '!';
    for (int i = 0; i < n; i++) b[i+1] = i < 3 ? "abc"[i] : 0;
    CHECK(strncpy(a+1, "abc", n) == a+1 && same(a, b, 10));
    for (int x = 1; x+n <= 9; x++) {
      for (int i = 0; i < 10; i++) a[i] = b[i] = 'a'+i;
      for (int i = 0; i < n; i++) b[x+i] = 'X';
      CHECK(memset(a+x, 0x158, n) == a+x && same(a, b, 10));
      for (int y = 1; y+n <= 9; y++) {
        char src[] = "0123456789";
        for (int i = 0; i < 10; i++) a[i] = b[i] = src[i];
        for (int i = 0; i < n; i++) b[x+i] = src[y+i];
        CHECK(memmove(a+x, a+y, n) == a+x && same(a, b, 10));
        for (int i = 0; i < 10; i++) a[i] = src[i];
        CHECK(memcpy(a+x, src+y, n) == a+x && same(a, b, 10));
      }
    }
  }
  CHECK(sprintf(a, "") == 0 && !a[0]);
  a[16] = '!';
  CHECK(sprintf(a, "%s:%d%%", "ok", INT_MIN) == 15);
  CHECK(same(a, "ok:-2147483648%", 16) && a[16] == '!');
  CHECK(snprintf(NULL, 0, "%d", 0) == 1);
  for (int n = 0; n <= 8; n++) {
    for (int i = 0; i < 10; i++) a[i] = b[i] = '!';
    for (int i = 0; i+1 < n && i < 5; i++) b[1+i] = "ab:-1"[i];
    if (n) b[n < 6 ? n : 6] = 0;
    CHECK(snprintf(a+1, n, "%s:%d", "ab", -1) == 5 && same(a, b, 10));
  }
#ifndef ORACLE
  CHECK(printf("%d/%s", 0, "ok") == 4 && used == 4 && same(serial, "0/ok", 4));
#endif
  return 0;
}
