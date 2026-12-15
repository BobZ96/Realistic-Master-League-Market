# Configure a football world

Work on local copies of the [synthetic examples](examples/). Never assign their identifiers to real records automatically. Build a crosswalk between competition IDs, regulation keys, countries, tiers and teams before editing. Competition IDs select a recruiting market. Regulation keys select standings and financial rules.

## Reproduce the offline exercise

With Python 3.10+ run `python -I -B check_example.py` from this directory. The checker accepts the two synthetic divisions and their cup and rejects duplicate identifiers, dangling references, out-of-range ratios and unsupported keys. To extend the exercise, add a division with a fresh positive regulation key and point the cup at it. Removing that division should fail validation.

| Directive | Arguments | Meaning |
|---|---|---|
| migrar | 0 | New careers only |
| livro | 2 | Transaction ledger without individual renewal detail |
| div | regulation, tier, payroll ratio, operating cost | Last two in thousandths. The first example spends 55% of revenue on payroll |
| comp | regulation, reference division, participation, title | Prize rates in thousandths |

The checker deliberately accepts only this teaching subset. It cannot validate native field widths, game IDs or runtime behavior.

For a third fictional tier, add `div 74 3 500 150` and change the cup line to `comp 73 74 10 25`. Keep both flags and all existing divisions. Run the checker on a disposable checkout. Restore the sample after the exercise.

## File reference

```ini
lua.module = "fl26mercado.lua"
lua.module = "fl26economia.lua"
lua.module = "fl26valor.lua"
; keep the existing regeneration module here
lua.module = "fl26tecnicos.lua"
```

| File | Example interpretation | Validation |
|---|---|---|
| [fl26mercado_geo.tsv](examples/fl26mercado_geo.tsv) | `71 411 4 1` maps competition 71 to country 411, confederation 4, tier 1 | Match the competition key in your patch. A row beginning with `t` associates a team and country when the primary mapping is unavailable. |
| [fl26tecnicos_ligas.tsv](examples/fl26tecnicos_ligas.tsv) | `71 0 411 1 0.1` identifies regulation 71 and group 0 | Keep the country and tier consistent with geography. The coach loader accepts turnover rates from 0 to 1.5. |
| [fl26tecnicos_pool.tsv](examples/fl26tecnicos_pool.tsv) | ID, nationality and a name that may contain spaces | Resolve every ID against the local unemployed pool. |
| [fl26valor_clubes.tsv](examples/fl26valor_clubes.tsv) | Team and adjustment in thousandths of log value | Start at zero. Compare [valuation sensitivity](docs/VALUATION.md) before tuning. |

## Runtime switches

Read the defaults in [fl26mercado.lua](src/fl26mercado.lua) and [fl26economia.lua](src/fl26economia.lua). After changing a source template, rebuild into a new output folder.

| Setting | Supplied value | Effect |
|---|---|---|
| NIVEL | 8 | Daily queue multiplier. The defined presets are 1, 4, 6, 8, 12 and 16. |
| GEO | true | Load regional recruiting rules. Missing geography stops the geography install. |
| GANCHO_C | false | Leave the additional queue alternation off. |
| P1_ELENCO | 30 | Squad-size threshold for the additional opening-day request. |
| RENOVA / JOGADOR | 1 / 1 | Enable renewal and player decisions through the market loader. |
| migrar / livro | 0 / 2 in the example | Use new careers and ledger logging. |
| fin / dinamica / diario | 0 by default | Keep advanced finance, dynamic adjustments and journal export off during the baseline. |

The `migra` and `migrar` settings are separate. Do not enable either migration path for the exercise. Optional buyer profiles, renewal targets, economic initialization and volume data are omitted. The journal export is absent in this build.

[Installation](INSTALLATION.md) · [Testing](docs/TESTING.md)


[Market home](README.md) · [Architecture](docs/ARCHITECTURE.md) · [Known issues](docs/KNOWN_ISSUES.md)
