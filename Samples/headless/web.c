#include "common/gsCommon.h"
#include "common/gsAvailable.h"
#include "common/gsCore.h"
#include "Peer/peer.h"
#include "webservices/AuthService.h"
#include "sake/sake.h"
extern char sakeiSoapUrl[];
static int done, reject;
static void login_cb(GHTTPResult http, WSLoginResponse *r, void *u) {
  printf("auth %d %d %d\n", http, r->mLoginResult, r->mResponseCode);
  done = http == GHTTPSuccess && r->mLoginResult == WSLogin_Success ? 1 : -1;
  if (reject)
    done = http == GHTTPSuccess && r->mLoginResult == WSLogin_ServerError && r->mResponseCode == 3 ? 1 : -1;
  fflush(stdout); _Exit(done == 1 ? 0 : 1);
}
static void records_cb(SAKE s, SAKERequest r, SAKERequestResult result, void *a,
                       void *b, void *c) {
  printf("records %d\n", result);
  done = result == SAKERequestResult_SUCCESS ? 1 : -1;
  fflush(stdout); _Exit(done == 1 ? 0 : 1);
}
static void peer_cb(PEER p, PEERBool ok, int why, void *ctx) {
  printf("peer %d %d\n", ok, why);
  done = ok ? 1 : -1;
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
  if (!strcmp(argv[1], "peer")) {
    PEERCallbacks cb = {0};
    PEER p = peerInitialize(&cb);
    PEERBool rooms[3] = {0};
    if (!p || !peerSetTitle(p, "gmtest", "HA6zkS", "gmtest", "HA6zkS", 0, 5,
                            PEERFalse, rooms, rooms))
      return 2;
    peerConnect(p, "peerprobe", 0, NULL, peer_cb, NULL, PEERFalse);
    for (int i = 0; i < 350 && !done; i++) {
      peerThink(p);
      msleep(10);
    }
    peerShutdown(p);
    return done != 1;
  }
  gsCoreInitialize();
  SAKE s = NULL;
  SAKEGetMyRecordsInput input = {0};
  char *fields[] = {"recordid", "ownerid"};
  reject = !strcmp(argv[1], "wrong-password");
  if (reject || !strcmp(argv[1], "auth")) {
    strcpy(wsAuthServiceURL,
           "http://127.0.0.1:18080/AuthService/AuthService.asmx");
    if (wsLoginProfile(1, 0, 0, "sdkuser", "probe@example.com", reject ? "negative" : "test1234", "",
                       login_cb, NULL))
      return 3;
  } else {
    if (strcmp(argv[1], "sake"))
      return 64;
    strcpy(sakeiSoapUrl,
           "http://127.0.0.1:18080/SakeStorageServer/StorageServer.asmx");
    if (sakeStartup(&s))
      return 4;
    sakeSetGame(s, "gmtest", 1, "HA6zkS");
    sakeSetProfile(s, 3, "test");
    input.mTableId = "test";
    input.mFieldNames = fields;
    input.mNumFields = 2;
    if (!sakeGetMyRecords(s, &input, records_cb, NULL))
      return 5;
  }
  for (int i = 0; i < 350 && !done; i++) {
    gsCoreThink(0);
    msleep(10);
  }
  if (!done)
    return 7;
  // One-shot probes exit after the callback. Core shutdown can block on Linux.
  fflush(stdout);
  return done != 1;
}
