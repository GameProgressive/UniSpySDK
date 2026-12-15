// Headless startup checks from GP/gptest, gstats/track and natneg/simpletest.
#include "common/gsCommon.h"
#include "common/gsAvailable.h"
#include "natneg/natneg.h"
#include <unistd.h>

extern unsigned int matchup1ip, matchup2ip, matchup3ip;
static int acknowledged;
static SOCKET negotiated = INVALID_SOCKET;
static SOCKADDR_IN peer;

static int exchange(int index) {
  unsigned char data[1400], received[1500];
  memset(data, 0x42 + index, sizeof(data));
  data[0] = 0;
  data[7] = 7; // opaque game data, even if byte 7 resembles a NATNEG ping
  int small = 0, large = 0;
  for (int i = 0; i < 60; i++) {
    sendto(negotiated, data, i % 2 ? sizeof(data) : 64, 0, (SOCKADDR *)&peer, sizeof(peer));
    usleep(20000);
    while (CanReceiveOnSocket(negotiated)) {
      SOCKADDR_IN src;
      socklen_t len = sizeof(src);
      int n = recvfrom(negotiated, received, sizeof(received), 0, (SOCKADDR *)&src, &len);
      if ((n != sizeof(data) && n != 64) || src.sin_port != peer.sin_port ||
          src.sin_addr.s_addr != peer.sin_addr.s_addr)
        continue;
      int j;
      for (j = 0; j < n; j++)
        if (received[j] != (j == 0 ? 0 : j == 7 ? 7 : 0x43 - index))
          break;
      if (j == n)
        (n == 64 ? small++ : large++);
    }
  }
  printf("relay role %d received %d small and %d large datagrams\n", index, small, large);
  fflush(stdout);
  return small > 0 && large > 0;
}

static void progress(NegotiateState state, void *context) {
  if (state == ns_initack)
    acknowledged = 1;
}

static void complete(NegotiateResult result, SOCKET sock, SOCKADDR_IN *addr,
                     void *context) {
  if (result == nr_success && addr) {
    negotiated = sock;
    peer = *addr;
  }
  acknowledged = result == nr_success ? 2 : -1;
  printf("completed %d\n", result);
}

int main(int argc, char **argv) {
  if ((argc < 2 || argc > 4) || strlen(argv[1]) > 58)
    return 2;
  int index = argc >= 3 && !strcmp(argv[2], "1");
  const char *adapter = index ? "127.0.0.3" : "127.0.0.2";
  strcpy(GSIACHostname, getenv("UNISPY_RELAY_QR") ? adapter : "127.0.0.1");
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
  const char *relay = getenv("UNISPY_RELAY_PAIR");
  unsigned int host = inet_addr(relay ? adapter : "127.0.0.1");
  matchup1ip = matchup2ip = matchup3ip = host;
  int cookie = argc == 4 ? 666 : 667;
  SOCKET sock = INVALID_SOCKET;
  if (argc == 4) {
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
      return 6;
  }
  NegotiateError error =
      sock == INVALID_SOCKET
          ? NNBeginNegotiation(cookie, index, progress, complete, NULL)
          : NNBeginNegotiationWithSocket(sock, cookie, index, progress, complete,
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
  if (relay && acknowledged == 2 &&
      (peer.sin_addr.s_addr != host || negotiated == INVALID_SOCKET || !exchange(index)))
    acknowledged = -1;
  if (relay && acknowledged == 2 && getenv("UNISPY_RELAY_RESTART")) {
    sleep(22);
    if (!exchange(index))
      acknowledged = -1;
  }
  if (sock != INVALID_SOCKET)
    closesocket(sock);
  NNCancel(cookie);
  NNFreeNegotiateList();
  return acknowledged == 2 ? 0 : 5;
}
