// Headless startup checks from GP/gptest, gstats/track and natneg/simpletest.
#include "common/gsCommon.h"
#include "common/gsAvailable.h"
#include "natneg/natneg.h"
#include <unistd.h>

// Keep discovery inside loopback. The SDK explicitly skips 127.0.0.1.
HOSTENT *__wrap_getlocalhost(void) { return gethostbyname("127.0.0.2"); }

extern unsigned int matchup1ip, matchup2ip, matchup3ip;
static int acknowledged;

static void progress(NegotiateState state, void *context) {
  if (state == ns_initack)
    acknowledged = 1;
}

static void complete(NegotiateResult result, SOCKET sock, SOCKADDR_IN *addr,
                     void *context) {
  acknowledged = result == nr_success ? 2 : -1;
  printf("completed %d\n", result);
}

int main(int argc, char **argv) {
  if ((argc < 2 || argc > 4) || strlen(argv[1]) > 58)
    return 2;
  strcpy(GSIACHostname, "127.0.0.1");
  GSIStartAvailableCheck(argv[1]);
  // Stop before the SDK's timeout fallback can report a false success.
  gsi_time start = current_time();
  GSIACResult status;
  do {
    usleep(5000);
    status = GSIAvailableCheckThink();
  } while (status == GSIACWaiting && current_time() - start < 1500);
  if (status != GSIACAvailable || current_time() - start >= 1500)
    return 3;
  if (strcmp(argv[1], "gmtest"))
    return 0;
  matchup1ip = matchup2ip = matchup3ip = inet_addr("127.0.0.1");
  int index = argc >= 3 && !strcmp(argv[2], "1");
  SOCKET sock = INVALID_SOCKET;
  if (argc == 4) {
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
      return 6;
  }
  NegotiateError error =
      sock == INVALID_SOCKET
          ? NNBeginNegotiation(666, index, progress, complete, NULL)
          : NNBeginNegotiationWithSocket(sock, 666, index, progress, complete,
                                         NULL);
  if (error != ne_noerror)
    return 4;
  for (int i = 0; i < 3000 && acknowledged >= 0 && acknowledged < 2; ++i) {
    NNThink();
    if (sock != INVALID_SOCKET && CanReceiveOnSocket(sock)) {
      char buf[1024];
      SOCKADDR_IN src;
      socklen_t len = sizeof(src);
      int n = recvfrom(sock, buf, sizeof(buf), 0, (SOCKADDR *)&src, &len);
      if (n > 0)
        NNProcessData(buf, n, &src);
    }
    usleep(5000);
  }
  if (sock != INVALID_SOCKET)
    closesocket(sock);
  NNCancel(666);
  NNFreeNegotiateList();
  return acknowledged == 2 ? 0 : 5;
}
