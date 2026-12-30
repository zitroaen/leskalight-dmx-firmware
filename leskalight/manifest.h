// Liest die kleine Datei, die beschreibt, welche Version die neueste ist. Ohne Arduino-Teile, damit sie sich am PC testen laesst.
#pragma once
#include <stdlib.h>
#include <string.h>

struct Manifest { int build; char version[20]; };

inline bool liesManifest(const char *text, Manifest &m) {
  const char *b = strstr(text, "\"build\":"), *v = strstr(text, "\"version\":");
  if (!b || !v) return false;
  char *ende;
  b += 8;
  long n = strtol(b, &ende, 10);
  if (ende == b || n <= 0 || n > 1000000000L) return false;
  v = strchr(v + 10, '"');
  if (!v) return false;
  v++;
  size_t l = strspn(v, "0123456789.");     // nur Ziffern und Punkte, die Version wird Teil der Adresse
  if (l == 0 || l >= sizeof m.version || v[l] != '"') return false;
  memcpy(m.version, v, l); m.version[l] = 0; m.build = (int)n;
  return true;
}
