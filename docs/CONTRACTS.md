# AI contract renewals

Renewal policy uses age and role to choose term, applies payroll headroom and limits a raise to 100%. Willingness can reject the offer. Player satisfaction smooths playing time relative to role with monthly weight 0.25. Club level blends class and division at 60/40. Player history and traits influence decisions. Long-term effects remain uncertain.

## Follow a renewal

[fl26renova.c](../src/fl26renova.c) distinguishes a native offer from an additional renewal opportunity. In the branch where the native term is positive, a player aged 31 or older gets one year. Players aged 23 or younger in role codes 1–3 receive three to five years. Role code 5 at those ages has a three-year minimum. Other cases can retain the original term. These rules do not describe every negotiation path.

The extra-renewal path checks the remaining days, loan status and age threshold. Separately, willingness can stop an otherwise affordable agreement. The optional renewal-target table is absent from this source package.

## Regression exercise

Compare identical synthetic offers at ages 23, 24, 30 and 31. Keep role and salary fixed, then vary only payroll headroom. Record the proposed term and rejection reason. Repeat around January and reconcile total payroll before and after the window because renewals can inflate costs.

[Player state](PLAYER_BEHAVIOUR.md) · [Finances](CLUB_ECONOMY.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
