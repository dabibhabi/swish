# Lens: networking

Check: protocol and transport choice; message framing; timeouts, retries and their interaction; head-of-line blocking; bandwidth and latency budget (including round trips); NAT and firewall constraints; serialisation cost.
Evidence: round-trip counts, message sizes and rates, the timeout values.
Traps: retries without idempotency; timeouts shorter than tail latency; assuming the LAN behaves like the WAN.
