# Validation protocol

## Reproduce the offline exercise

With Python 3.10+ run `python -I -B check_example.py` from the repository root. The checker accepts the two synthetic divisions and their cup and rejects duplicate identifiers, dangling references, out-of-range ratios and unsupported keys. To extend the exercise, add a division with a fresh positive regulation key and point the cup at it. Removing that division should fail validation.

| Directive | Arguments | Meaning |
|---|---|---|
| migrar | 0 | New careers only |
| livro | 2 | Transaction ledger without individual renewal detail |
| div | regulation, tier, payroll ratio, operating cost | Last two in thousandths. The first example spends 55% of revenue on payroll |
| comp | regulation, reference division, participation, title | Prize rates in thousandths |

The checker deliberately accepts only this teaching subset. It cannot validate native field widths, game IDs or runtime behavior.

## Runtime constraints and reproduction plan

Reference executable FL_2027.exe SHA-256 B95B754394CC03E81C43038FD5DC6A47CA0F00F524694C89859D32FFAC2BE57B. A matching digest identifies the research target only. No compatibility claim for other patches or builds.

1. Obtain Football Life from SmokePatch, Sider 7 from [Juce](https://mapote.com/doc/sider7/) and [FL ModStudio](https://github.com/Matozanato/FootballLife-new-leagues) independently. Use a disposable installation with independent save storage. Record hashes and compare the executable before loading modules. Stop on mismatch.
2. Establish an unmodified baseline with a fresh career. The reference stack uses ModStudio capacity support, live club classes and a competition recipe for representative-team exclusions. Missing exclusions can admit ineligible participants. Rebuild regulation mappings locally before testing.
3. Test the core pair fl26mercado and fl26economia first. Preserve the observed Lua order of capacity support, market, economy, valuation, regeneration, coaches, ranking and competition logic. The market loader selects fl26renova and fl26jogador via RENOVA and JOGADOR. Treat these as required for renewal and player decisions. Valuation and coach behavior require their own modules. Independent operation of subsets remains unverified.
4. Advance through a transfer window and a monthly close. Check debits against credits, loans, free signings, goalkeeper cover and duplicate registrations. Save and reload. Check that the economy and player state sidecars use the same career key and balances survive. Stop on overspending, a missing goalkeeper, fewer than 16 players or duplicate ownership. Discard test saves after rollback.
5. For portability, separate layout and loader checks per executable, generate division and exclusion maps from the target patch, replace fitted tables with local inputs and retest missing-table behavior, including the fixed geography fallback. Compare at least three consecutive checkpoints and repeat across seasons.

## Record the result

| Checkpoint | Capture | Reject the run if |
|---|---|---|
| Startup | Module order, executable hash, loader status and enabled flags | Any required component failed to load |
| First transfer | Ownership, balances, payroll and remaining authority before and after settlement | Ownership duplicates or an unexplained second debit appears |
| Monthly close | Revenue, wages, operating expenses and cash distribution | Ledger entries cannot explain the change |
| Save and reload | Career key, player state and financial balances | State crosses careers or a monthly event repeats |
| New season | Updated regulation mappings, promoted clubs and active managers | A club retains the wrong division or a coach has two jobs |

Compare equivalent saves with one configuration change at a time. Keep logs private. Share a minimal synthetic case and aggregate outcomes in Issues. Historical RT-ML7 observations are limited to the development stack. See [known issues](KNOWN_ISSUES.md).


[Market home](../README.md) · [Features](../FEATURES.md) · [Known issues](KNOWN_ISSUES.md)
