#include "Chat/chat.h"
#include "qr2/qr2csample/qr2csample.c"
extern char qr2_hostname[];
static int ready, pong;
static void connected_cb(CHAT c, CHATBool ok, int reason, void *p) {
  ready = ok ? 1 : -1;
}
static void raw_cb(CHAT c, const char *line, void *p) {
  puts(line);
  if (strstr(line, " PONG"))
    pong = 1;
}
int main(int argc, char **argv) {
  if (argc != 2)
    return 64;
  if (!strcmp(argv[1], "qr")) {
    strcpy(qr2_hostname, "127.0.0.1");
    char *args[] = {"qr", "127.0.0.1", NULL};
    return test_main(2, args);
  }
  if (strcmp(argv[1], "chat"))
    return 64;
  chatGlobalCallbacks cb = {0};
  cb.raw = raw_cb;
  CHAT c = chatConnect("127.0.0.1", 6667, "sdkguest", "sdk", "Test", &cb, NULL,
                       connected_cb, NULL, CHATFalse);
  if (!c)
    return 2;
  for (int i = 0; i < 250 && !ready; i++) {
    chatThink(c);
    msleep(10);
  }
  if (ready != 1)
    return 3;
  chatSendRaw(c, "PING :sdk");
  for (int i = 0; i < 100; i++) {
    chatThink(c);
    msleep(10);
  }
  chatDisconnect(c);
  return !pong;
}
