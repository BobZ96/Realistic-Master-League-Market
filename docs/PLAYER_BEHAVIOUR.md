# Playing time, reputation and willingness

The player module keeps career-specific information about minutes, role, satisfaction, ambition and reputation. The market loader starts [fl26jogador.c](../src/fl26jogador.c) through `fl26_jogador_install`. The default `JOGADOR = 1` selects the decision path.

## Two smoothing stages

The first observation initializes playing share. On a regular monthly update the share average moves one quarter of the way toward the observed share. The satisfaction target starts at 50, adjusts by seven tenths of the gap between smoothed share and expected minutes, accounts for the ambition penalty where applicable and clamps to 0–100. Satisfaction then moves toward that target with its own smoothing parameter of three. A single substitute appearance therefore need not change willingness immediately.

When division information exists, club level gives class 60% and division 40%. Otherwise the class signal is used alone. Pay, development prospects, personal history and traits can alter willingness. A rejection need not indicate a budget failure.

## Test a role change

Use two separate copies of a new career. Give a fictional prospect regular starts in one and limited minutes in the other. Record monthly share, satisfaction and renewal outcomes. Compare again after a reload. Reputation can be unavailable at first close and drift upward. No player-initiated exit request is implemented.

[Renewals](CONTRACTS.md) · [Reputation and price](VALUATION.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
