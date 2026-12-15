# Reproduce the club finance arithmetic

From the repository root in an x64 Visual Studio 2022 Developer Command Prompt, run Python 3.10+ with the MSVC C tools installed.

~~~text
python -IB check_finance.py
~~~

Expect "Ten finance assertions passed". [The harness](check_finance.py) compiles the three standalone calculations and their clamp helper directly from [the economy source](src/fl26economia.c) in a temporary folder. Only the export decoration is removed. It requires no DLL, executable from the game, career or research database. If the block changes, inspect its boundaries before updating the harness.

## Follow a fictitious division

Use annual monetary units throughout. Integer division in C truncates toward zero. These examples assume nonnegative revenue.

| Stage | Calculation | Result |
|---|---|---|
| Estimated revenue | Median payroll 5,500 times 1,000 divided by payroll ratio 550 | 10,000 |
| Division anchor | Larger of 30% of that estimate and the estimate less median memberships of 2,000 | 8,000 |
| Floor case | Increase median memberships to 9,500 | 3,000 |
| Club base | Original anchor 8,000 times scale 1,000 divided by 1,000 | 8,000 |
| Neutral split | Broadcast 55%, sponsorship 45% | 4,400 and 3,600 |
| One class higher | Multiply broadcast by 1.15 and sponsorship by 1.55 | 5,060 and 5,580 |
| Neutral monthly example | Opening balance zero, revenue 10,000, operating costs 200 thousandths and annual payroll 5,500 | 208 |

In fl26_economia_ancora a nonpositive payroll or ratio returns zero. In fl26_economia_receita each component uses its own multiplier raised to the class change clamped to the interval from -4 to +4. Round each component independently to the nearest integer with ties away from zero. The anchor and components each cap at 99,999,999.

The runtime receitas function can further modify this split. With standings support enabled, eligible tables with 2 to 48 rows apply merit to the entire broadcast component. First place turns 4,400 into 5,720. Last place turns it into 3,080. Sponsorship stays at 3,600 in this example. With dynamic finance and a valid reputation response, the sponsorship branch instead applies a factor bounded between 600 and 1,800 thousandths to the rounded 45% base. Add memberships after these adjustments.

## Where the example stops

The standalone fl26_economia_mes_ia helper computes annual net income after operating costs and payroll, divides it by 12 and adds the result to opening cash. An annual loss of 11 produces a monthly change of zero. The helper clamps the result between minus one and one and a half times annual revenue. There is no direct call to this exported helper elsewhere in the published C file. This exercise cannot establish what the career ledger actually charges.

For the [balance target](ROADMAP.md), count each eligible AI club once per checkpoint. Exclude the user club and representative teams. Report missing balances separately and withhold a pass if any eligible balance is missing. Zero cash is outside the negative group. With 20 eligible clubs, two negatives pass and three fail because the target is strictly below 15%. Compare identical checkpoints before and after January renewals, split promoted clubs from incumbents and reconcile transfer payments and wages separately. Keep raw records private. Only an independent career trial can validate the outcome.

[Club finances](docs/CLUB_ECONOMY.md) | [Testing](docs/TESTING.md)
