# Linux SDK probes

Run only against a disposable local UniSpyServer database. The account probe creates a synthetic user. The binaries write local GP state files, so use a fresh output directory for each run. Keep the common SDK and server test branches together.

From the SDK root run `bash Samples/headless/build.sh` with GCC and OpenSSL. The build generates a temporary RSA key for this isolated legacy test. Export `UNISPY_AUTH_KEY=/absolute/output/directory/auth.pem` in the frontend shell before starting services. Never commit the private file. Use the same build directory for the clients and run `bash Samples/headless/run-live.sh /absolute/output/directory`. The latter reports failures and returns nonzero on any failure, including unexpected acceptance of a wrong password. For setup see UniSpyServer src/frontends/tests/SDK_LIVE.md.

- live qr runs the bundled qr2csample until stopped. live chat checks registration and PONG.
- multi valid, account, stats and browser use GP, GStats and ServerBrowser APIs. The browser requires at least one listed server.
- web peer tests peerConnect. web sake tests GetMyRecords. web auth tests LoginProfile and certificate verification. web wrong-password requires an explicit rejection. For the two SOAP calls the single-use process exits in the callback to avoid hanging during SDK cleanup. This tests the reply, not shutdown.
- pair gmtest 0 socket and pair gmtest 1 socket run concurrently. The runner also starts both peers without socket, using the SDK’s normal local address discovery. These tests are local only.

The existing sdk_probe.c remains the smaller initialization-only probe.
