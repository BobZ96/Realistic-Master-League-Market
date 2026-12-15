# Calibrate with your own data

Dynamic valuation models log value with an intercept, rating and age splines, potential gap, position group, class, log popularity, club anchor, log revenue ratio, reputation change, performance and awards. To recalibrate, use independently licensed observations, align currency and dates, reject ambiguous cross-source matches and separate holdout players before fitting. Compare median absolute log error against the native estimate on positive values. Inspect residuals by age and tier and monitor drift across seasons. Refit locally without exporting observations or coefficients.

## A reproducible fitting cycle

1. Document the source, date range, currency basis, license and allowed uses of every input. Keep observations and matching keys private. Consult [third-party notices](../THIRD_PARTY_NOTICES.md).
2. Match observations at the same date. Assign all observations for one player to the same split. Reserve a later period to test drift.
3. Fit the knot structure described in [valuation](VALUATION.md). Keep coefficient counts aligned with each knot array. Rebuild after changing your private parameter header.
4. On positive pairs, calculate `abs(log(predicted) - log(observed))` for each observation and compare medians against the native baseline. Report sample sizes and inspect separate age and division bands.
5. For geography, compare domestic, same-confederation and international recruitment shares across windows. Compare the sparse-data fallback separately. For finances, track negative cash, wage burden and failed renewals together.

A better price fit alone cannot establish career balance. Keep the demonstration model available for comparison. Do not submit merged datasets, fitted tables, real player records or generated game-dependent files with an issue.


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
