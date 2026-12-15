#include "qr2/qr2regkeys.h"
#include "common/gsCommon.h"
#include "common/gsAvailable.h"
#include "GP/gp.h"
#include "gstats/gstats.h"
#include "serverbrowsing/sb_serverbrowsing.h"
extern char GPSearchManagerHostname[];
static int done;
extern char GPConnectionManagerHostname[];
static void account_cb(GPConnection *c, void *arg, void *p) {
  done = (*(GPResult *)arg == GP_NO_ERROR);
  printf("account %d\n", done);
}
static void gp_cb(GPConnection *c, void *arg, void *p) {
  GPIsValidEmailResponseArg *a = arg;
  printf("valid %d %d\n", a->result, a->isValid);
  done = a->result == GP_NO_ERROR;
}
static void sb_cb(ServerBrowser b, SBCallbackReason r, SBServer s, void *p) {
  printf("SB %d count %d\n", r, ServerBrowserCount(b));
  if (r == sbc_updatecomplete)
    done = ServerBrowserCount(b) > 0;
}
int main(int argc, char **argv) {
  strcpy(GSIACHostname, "127.0.0.1");
  GSIStartAvailableCheck("gmtest");
  for (int i = 0; i < 150 && GSIAvailableCheckThink() == GSIACWaiting; i++)
    msleep(10);
  if (GSIGetAvailable() != GSIACAvailable)
    return 8;
  if (argc != 2)
    return 64;
  if (!strcmp(argv[1], "valid") || !strcmp(argv[1], "account")) {
    GPConnection c;
    strcpy(GPSearchManagerHostname, "127.0.0.1");
    if (gpInitialize(&c, 0, 0, GP_PARTNERID_GAMESPY) != GP_NO_ERROR)
      return 2;
    if (!strcmp(argv[1], "account")) {
      strcpy(GPConnectionManagerHostname, "127.0.0.1");
      gpNewUser(&c, "sdkuser", "sdkuser", "probe@example.com", "test1234", NULL,
                GP_BLOCKING, account_cb, NULL);
      if (!done)
        return 4;
      done = 0;
      gpConnect(&c, "sdkuser", "probe@example.com", "test1234", GP_FIREWALL,
                GP_BLOCKING, account_cb, NULL);
      gpDestroy(&c);
      return !done;
    }
    gpIsValidEmail(&c, "sdk@example.com", GP_BLOCKING, gp_cb, NULL);
    gpDestroy(&c);
    return !done;
  }
  if (!strcmp(argv[1], "stats")) {
    strcpy(gcd_gamename, "gmtest");
    strcpy(gcd_secret_key, "HA6zkS");
    strcpy(StatsServerHostname, "127.0.0.1");
    int err = InitStatsAsync(25000, 2500);
    while (err == GE_CONNECTING) {
      msleep(10);
      err = InitStatsThink();
    }
    printf("stats %d\n", err);
    return err != GE_NOERROR;
  }
  if (strcmp(argv[1], "browser"))
    return 64;
  ServerBrowser b = ServerBrowserNew("gmtest", "gmtest", "HA6zkS", 0, 5,
                                     QVERSION_QR2, SBFalse, sb_cb, NULL);
  unsigned char keys[] = {HOSTNAME_KEY, NUMPLAYERS_KEY};
  if (!b)
    return 3;
  int rc = ServerBrowserUpdate(b, SBTrue, SBTrue, keys, 2, "");
  for (int i = 0; !rc && !done && i < 300; i++) {
    ServerBrowserThink(b);
    msleep(10);
  }
  ServerBrowserFree(b);
  return !done || rc;
}
