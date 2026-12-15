# Linux loopback SDK probe

Build from the SDK root using Bash and GCC.

```bash
gcc -I. -ffunction-sections -fdata-sections -Wl,--gc-sections Samples/headless/sdk_probe.c common/{gsAvailable,gsPlatformSocket,gsPlatformUtil,gsStringUtil,darray,gsMemory,gsDebug,gsAssert}.c natneg/{natneg,NATify}.c -o /tmp/sdk-probe -lm
```

Use UniSpyServer branch test/sdk-headless-replay, src/frontends/tests/sdk_loopback.py with the binary path as its argument. This runs the availability step from GP/gptest and gstats/track without MFC, then the INIT phase from natneg/simpletest for both indices and both socket modes. It stops at ns_initack. No account login, score submission or peer connection is attempted.
