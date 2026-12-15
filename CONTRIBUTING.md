# Contributing to Realistic Master League Market

Start with a question that has an observable outcome. For example, does a fictional buyer still pursue a transfer when the fee stays fixed but the wage would exceed its budget?

1. Read the [feature status](FEATURES.md) and [known issues](docs/KNOWN_ISSUES.md). Identify the owning module in the [architecture guide](docs/ARCHITECTURE.md).
2. Use an invented club, player and competition. Record the source revision, active switches, units, starting balance, wage bill, offer and decision. Change one variable at a time. Distinguish a predicted decision from a recorded one.
3. From the root run `python -I -B check_example.py` and the relevant [offline checks](VALIDATION.md). Report failures as well as passes. The example checker validates the recipe only.
4. For a build report include the toolchain and [local checksums](docs/BUILD.md). For balance research report sample size, number of seasons, exclusions and the comparison baseline. Separate first-window results from later seasons.
5. Submit a minimal synthetic case through [Issues](https://github.com/BobZ96/Realistic-Master-League-Market/issues) or propose a focused change with a regression test and matching documentation. State which behavior still requires a native check.

Do not attach saves, logs containing personal paths, credentials, game files, generated source, player records, research datasets or fitted third-party tables. Review every staged file. Preserve the [license](LICENSE), [credits](CREDITS.md) and [third-party notices](THIRD_PARTY_NOTICES.md).
