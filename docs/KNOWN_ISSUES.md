# Known issues and support boundaries

Six C modules and four Sider loaders from development builds are included. The coaches and valuation candidates previously reproduced the installed DLLs before sanitization. The other four candidates differed in compiled code. This source release uses a synthetic valuation model. Do not expect identical financial outcomes. The six DLLs compile offline. A clean game smoke test is outstanding. Use disposable careers only.

## Evidence and limitations

* Historical RT-ML7 checks covered loans, free agents, window timing and squad protection in the development stack only.
* Implemented without full sign-off are budgets, renewals, player choices, valuations, rankings, coaching moves, board evaluation, generated players and career economics. Board evaluation does not consume financial health.
* Known defect. Between 26% and 42% of AI clubs ran negative cash against a target below 15%. January renewals can inflate payroll. Reputation can be unavailable at first close and drift upward thereafter.
* Disabled pending validation are ECO-ORC and GANCHO_C. Proactive recruitment L2–L8 remains proposed. AI scouting and player exit requests are absent.

## Troubleshooting

| Symptom | Check first | Response |
|---|---|---|
| Build refuses the executable | Compare the full SHA-256 with [BUILD.md](BUILD.md) | Stop on mismatch. Never bypass the check. |
| Missing upstream header | Confirm the Git clone has complete history | Obtain the full upstream history and retry in a fresh output directory. |
| Geography status 5 | File path, competition keys and nonempty valid rows | Repair the local geography table and restart the test process. |
| Coach generator appears unchanged | Inspect the loader status | A nonzero install status leaves the native generator running. |
| Journal does not start | The current economy DLL lacks the optional daily export | Keep `diario` at zero. |
| Unexpected finances | Check January renewals, missing mappings and demonstration valuation coefficients | Compare a clean baseline at the same date. Avoid production careers. |

Ranking, board evaluation and generated-player behavior depend on the wider development stack. This repository does not bundle all those systems. No support is established for other executable builds. [Rollback](../INSTALLATION.md) · [Test protocol](TESTING.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md)
