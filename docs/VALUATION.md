# Dynamic valuation

The source models log value. It combines rating, age, potential gap, position group, class, popularity, a local club anchor, revenue, reputation, performance and awards. [fl26valor_params.h](../src/fl26valor_params.h) contains synthetic coefficients. Several effects are deliberately zero in the example, including the reputation coefficients.

## Reproduce the model structure

In [fl26valor.c](../src/fl26valor.c), `spline` starts with `k[0] * x`. Each crossed knot adds `k[j+1] * (x - knot[j])`. Rating uses seven knots, age uses six. Adding a knot requires a matching slope adjustment.

| Input | Transformation |
|---|---|
| Potential | Positive gap above current rating, scaled by a weight |
| Club class and popularity | Class constrained to 0–9 and log of one plus popularity constrained to 0–4095 |
| Club adjustment | Add the local adjustment divided by 1,000 |
| Revenue change | Log ratio limited to the interval from −3.5 to 3.5 when both values are positive |
| Reputation | Change limited to ±500, divided by ten, with the coefficient chosen by revenue availability |
| Performance and awards | Hype limited to ±1,100 and divided by 1,000, plus log of one plus positive awards |

The conversion begins with `exp(ln) / 100`. A local adjustment of 100 adds 0.1 in log space, a multiplier of about 1.105 before subsequent limits. Estimated value and agreed fee can differ. [Calibrate your own model](CALIBRATION.md).


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
