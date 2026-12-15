# Coaching market

The [coach policy](../src/tec_politica.h) estimates where each club should finish based on squad strength. `tec_esperada` counts stronger clubs and breaks equal-strength ties by earlier table position. The decision compares performance against this expectation with a tolerance. Finishing below expectation can make a club a candidate for change.

## Policy defaults

| Parameter | Initial value |
|---|---:|
| Minimum slack | 1 |
| Fractional slack | 0.20 |
| Pool selection parameter | 0.55 |
| Poaching parameter | 0.35 |
| Per-league cap | 8 |
| Global cap | 600 |
| Executions | 2 |
| Rate factor | 1.5 |

These are initial parameters in `tec_param_padrao`. The loader can override several of them. They do not guarantee a particular number of dismissals. `tec_pool_escolher` prefers available coaches of matching nationality, falling back to the full available pool. The planner can also use hires from other clubs and swaps.

## Test the pool

Supply a fictional league and two eligible unemployed coaches with different nationalities. Check selection when a local candidate exists, then repeat with that candidate unavailable. Confirm no coach holds two jobs and the user club remains unaffected. Inspect [fl26tecnicos.c](../src/fl26tecnicos.c) and the loader status before attributing a change to the mod.

[Configuration](../CONFIGURATION.md) · [Known issues](KNOWN_ISSUES.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
