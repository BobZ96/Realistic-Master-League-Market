# Realistic Master League Market

Experimental native source by BobZ96 for Football Life 2027. Powered by FL ModStudio.

Six C modules and four Sider loaders from development builds are included. The coaches and valuation candidates previously reproduced the installed DLLs before sanitization. The other four candidates differed in compiled code. This source release uses a synthetic valuation model. Do not expect identical financial outcomes. The six DLLs compile offline. A clean game smoke test is outstanding. Use disposable careers only.

## Build on Windows x64

Use Git, Python 3.10+, Zig 0.15.2 and a locally licensed installation matching the SHA-256 below. From this checkout in PowerShell, substituting your own paths, run

```powershell
git clone https://github.com/Matozanato/FootballLife-new-leagues.git ../studio
python -IB build.py ../game/FL_2027.exe ../studio ../zig/zig.exe ../private-build
```

The build requires upstream history for tools/native/fl26savedir.h at commit 46703116d48f50d46e3fe8b540c7587a806c5c43. A shallow checkout may miss the pinned blob. Build into a fresh directory each time. The script checks the exact game hash, resolves local verification bytes marked @LOCAL in the source templates and compiles with Zig cc -shared -target x86_64-windows-gnu -O2 -s -lkernel32. Keep the generated files private. Never copy src templates straight into Sider.

## Prepare a disposable profile

1. Back up your separate QA profile. Check that the save directory is isolated. Never use production saves. Install the compatible FL Mod Studio capacity and competition modules in this test profile first.
2. Adapt examples to your own patch. Each space-separated fl26mercado_geo.tsv row maps competition ID, country, confederation and division. A t row gives a fallback team ID and country. Use country keys 1 through 511. The two example competition IDs happen to equal their regulation keys. In fl26tecnicos_ligas.tsv use regulation, group, country, tier and turnover rate. In fl26tecnicos_pool.tsv use a local available coach ID, nationality and name. In fl26valor_clubes.tsv use a team ID and local anchor adjustment from -20000 through 20000. Never deploy the synthetic IDs. Supply your own fl26world.txt if you use representative teams.
3. Copy the adapted files plus six DLLs and four generated Lua files into the QA Sider modules folder. In the Sider module list enable each loader once, preserving your other dependencies. In sider.ini syntax the entries are

```ini
lua.module = "fl26mercado.lua"
lua.module = "fl26economia.lua"
lua.module = "fl26valor.lua"
; keep the existing regeneration module here
lua.module = "fl26tecnicos.lua"
```

4. Start a new test career. Inspect sider.log for load errors and status codes. Geography status 5 means the mapping is missing or empty. Exit immediately on a signature mismatch or partial install. To roll back, close the process, restore the QA profile and discard its save and sidecars.
5. Start with the simple configuration. Optional research inputs for buyer profiles, renewal targets, economic initialization and transfer volume are intentionally absent. Do not enable migration, dynamic finance or transaction charging until their local inputs and accounting are validated. The daily journal export is absent from this economy candidate. Keep diario at zero.

## Source map

| Module | Entry point and behavior |
|---|---|
| fl26mercado.c | fl26_mercado_install loads geography, applies buyer filters and manages transfer offers. NIVEL changes daily queue throughput. GANCHO_C stays false. |
| fl26renova.c | fl26_renova_install handles AI renewals. Loaded by the market Lua file with RENOVA. |
| fl26jogador.c | fl26_jogador_install tracks career state and willingness. JOGADOR selects the mode. |
| fl26economia.c | fl26_economia_install receives division terms and manages monthly finances. ECO-ORC remains disabled. |
| fl26valor.c | fl26_valor_install uses fl26valor_params.h for the spline and potential model. Replace the demonstration coefficients with your own fit and rebuild. |
| fl26tecnicos.c | The coach loader uses tec_politica.h to compare finishing position and strength rank and choose pool recruits, poaching or swaps. |

## Reproduce the offline exercise

With Python 3.10+ run `python -I -B check_example.py` from this directory. The checker accepts the two synthetic divisions and their cup and rejects duplicate identifiers, dangling references, out-of-range ratios and unsupported keys. To extend the exercise, add a division with a fresh positive regulation key and point the cup at it. Removing that division should fail validation.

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

## Decision pipeline

The design combines squad need, purchasing power and willingness to move. Optimal assignment of starters exposes vacancies, weak starters, missing reserve keepers and succession needs. Recruitment samples a geographic category then an origin. Sparse profiles fall back through country and tier, confederation and global pools. Annual pay must fit payroll headroom and estimated value must fit the fee ceiling. The purchase debits the budget on completion.

The shadow budget estimates annual revenue as membership income plus division anchor times club scale. The anchor starts at median payroll divided by the payroll ratio less membership income. Annual anchor growth is capped at 3%. Broadcast merit ranges from 1.3 at the top to 0.7 at the bottom. A window allowance can carry unused spending authority forward without creating cash.

Renewal policy uses age and role to choose term, applies payroll headroom and limits a raise to 100%. Willingness can reject the offer. Player satisfaction smooths playing time relative to role with monthly weight 0.25. Club level blends class and division at 60/40. Player history and traits influence decisions. Long-term effects remain uncertain.

Dynamic valuation models log value with an intercept, rating and age splines, potential gap, position group, class, log popularity, club anchor, log revenue ratio, reputation change, performance and awards. To recalibrate, use independently licensed observations, align currency and dates, reject ambiguous cross-source matches and separate holdout players before fitting. Compare median absolute log error against the native estimate on positive values. Inspect residuals by age and tier and monitor drift across seasons. Refit locally without exporting observations or coefficients.

## Evidence and limitations

* Historical RT-ML7 checks covered loans, free agents, window timing and squad protection in the development stack only.
* Implemented without full sign-off are budgets, renewals, player choices, valuations, rankings, coaching moves, board evaluation, generated players and career economics. Board evaluation does not consume financial health.
* Known defect. Between 26% and 42% of AI clubs ran negative cash against a target below 15%. January renewals can inflate payroll. Reputation can be unavailable at first close and drift upward thereafter.
* Disabled pending validation are ECO-ORC and GANCHO_C. Proactive recruitment L2–L8 remains proposed. AI scouting and player exit requests are absent.

## Community and source policy

[BobZ Expansion](https://github.com/BobZ96/BobZ-Expansion) · [FL Mod Studio Discord](https://discord.gg/StQqtk3G3M) · [Credits and calibration sources](THIRD_PARTY_NOTICES.md)

Share a synthetic reproduction, module list and test results in Issues. Never upload game files, generated code, saves or real player data. Keep the original notices and Powered by FL ModStudio branding. LICENSE and LICENSE-MIT document the terms of the upstream components. No rights to third-party data are granted here.
