#include <klib.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  size_t n = 0;
  while (s[n] != '\0') {
    n++;
  }
  return n;
}

char *strcpy(char *dst, const char *src) {
  char *ret = dst;
  size_t i = 0;
  while (src[i] != '\0') {
    dst[i] = src[i];
    i++;
  }
  dst[i] = '\0';
  return ret;
}

char *strncpy(char *dst, const char *src, size_t n) {
  size_t i = 0;
  while (i < n && src[i] != '\0') {
    dst[i] = src[i];
    i++;
  }
  while (i < n) {
    dst[i] = '\0';
    i++;
  }
  return dst;
}

char *strcat(char *dst, const char *src) {
  char *ret = dst;
  size_t i = strlen(dst);
  size_t j = 0;
  while (src[j] != '\0') {
    dst[i] = src[j];
    i++;
    j++;
  }
  dst[i] = '\0';
  return ret;
}

int strcmp(const char *s1, const char *s2) {
  while (s1[0] == s2[0] && s1[0] != '\0') {
    s1++;
    s2++;
  }
  return (int)(unsigned char)s1[0] - (int)(unsigned char)s2[0];
}

int strncmp(const char *s1, const char *s2, size_t n) {
  size_t i = 0;
  while (i < n) {
    if (s1[i] != s2[i]) {
      return (int)(unsigned char)s1[i] - (int)(unsigned char)s2[i];
    }
    if (s1[i] == '\0') {
      return 0;
    }
    i++;
  }
  return 0;
}

void *memset(void *s, int c, size_t n) {
  unsigned char *p = s;
  unsigned char v = (unsigned char)c;
  for (size_t i = 0; i < n; i++) {
    p[i] = v;
  }
  return s;
}

void *memmove(void *dst, const void *src, size_t n) {
  unsigned char *d = dst;
  const unsigned char *s = src;
  if (d == s || n == 0) {
    return dst;
  }
  /* AM uses flat addresses; src and dst may be distinct objects. */
  if ((uintptr_t)d < (uintptr_t)s) {
    for (size_t i = 0; i < n; i++) {
      d[i] = s[i];
    }
  } else {
    for (size_t i = n; i > 0; i--) {
      d[i - 1] = s[i - 1];
    }
  }
  return dst;
}

void *memcpy(void *dst, const void *src, size_t n) {
  unsigned char *d = dst;
  const unsigned char *s = src;
  for (size_t i = 0; i < n; i++) {
    d[i] = s[i];
  }
  return dst;
}

int memcmp(const void *s1, const void *s2, size_t n) {
  const unsigned char *p1 = s1;
  const unsigned char *p2 = s2;
  for (size_t i = 0; i < n; i++) {
    if (p1[i] != p2[i]) {
      return (int)p1[i] - (int)p2[i];
    }
  }
  return 0;
}

char *strchr(const char *s, int c) {
  char target = (char)c;
  do {
    if (*s == target) return (char *)s;
    if (*s == '\0') break;
    s++;
  } while (1);
  return NULL;
}

char *strrchr(const char *s, int c) {
  char target = (char)c;
  const char *p = s + strlen(s);
  do {
    if (*p == target) return (char *)p;
    if (s == p) break;
    p--;
  } while (1);
  return NULL;
}

#endif
