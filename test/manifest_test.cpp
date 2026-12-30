#include "../leskalight/manifest.h"
#include <stdio.h>
int fehler = 0;
void soll(const char *t, bool gut, int build = 0, const char *v = "") {
  Manifest m = {0, ""};
  bool r = liesManifest(t, m);
  if (r != gut || (gut && (m.build != build || strcmp(m.version, v)))) { printf("FEHLER: %s\n", t); fehler++; }
}
int main() {
  soll("{\n  \"version\": \"0.2.15\",\n  \"build\": 15,\n  \"sha256\": \"ab\"\n}", true, 15, "0.2.15");
  soll("{\"build\":7,\"version\":\"0.2.7\"}", true, 7, "0.2.7");
  soll("", false); soll("Not Found", false); soll("{\"version\":\"0.2.1\"}", false);
  soll("{\"build\":-3,\"version\":\"0.2.1\"}", false); soll("{\"build\":0,\"version\":\"0.2.1\"}", false);
  soll("{\"build\":5,\"version\":\"../../boese\"}", false); soll("{\"build\":5,\"version\":\"1.2", false);
  soll("{\"build\":5,\"version\":\"111111111111111111111111\"}", false); soll("{\"build\":5,\"version\":", false);
  puts(fehler ? "nicht bestanden" : "alles bestanden");
  return fehler;
}
