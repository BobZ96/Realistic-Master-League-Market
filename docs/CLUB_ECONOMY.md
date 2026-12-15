# Club finances

The shadow budget estimates annual revenue as membership income plus division anchor times club scale. The anchor starts at median payroll divided by the payroll ratio less membership income. Annual anchor growth is capped at 3%. Broadcast merit ranges from 1.3 at the top to 0.7 at the bottom. A window allowance can carry unused spending authority forward without creating cash.

## Follow a monthly close

[fl26economia.lua](../src/fl26economia.lua) loads the division terms, migration flag and logging level. [fl26economia.c](../src/fl26economia.c) performs the calculations. The annual anchor clamp uses 97% to 103% of the previous anchor in the adjustment path. For a previous value of 10,000, the permitted interval is 9,700 to 10,300.

For a table with multiple clubs, the broadcast merit factor in thousandths is `1300 - 600 * (position - 1) / (rows - 1)` using integer arithmetic. In an eleven-team division, first, sixth and last receive factors of 1.30, 1.00 and 0.70. This multiplier applies to the entire broadcast component when the standings path is active.

Keep three quantities distinct when testing. Cash is the current balance. Payroll headroom governs recurring obligations. Window authority limits what may be spent. Reconcile a completed transfer against the ledger before interpreting an apparent increase in spending power as new income.

## Balance risk

Historical negative cash affected 26% to 42% of AI clubs. Track the proportion at a consistent point in the season and separate newly promoted clubs from incumbents. Leave ECO-ORC, migration, dynamic finance and transaction charging off in the baseline. [Configuration](../CONFIGURATION.md) · [Contracts](CONTRACTS.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)

[Reproduce the finance calculations](../FINANCE_LAB.md) with synthetic values.
