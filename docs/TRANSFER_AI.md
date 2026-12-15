# Transfer decisions

The design combines squad need, purchasing power and willingness to move. Optimal assignment of starters exposes vacancies, weak starters, missing reserve keepers and succession needs. Recruitment samples a geographic category then an origin. Sparse profiles fall back through country and tier, confederation and global pools. Annual pay must fit payroll headroom and estimated value must fit the fee ceiling. The purchase debits the budget on completion.

## Trace one search

1. Start with [fl26mercado.lua](../src/fl26mercado.lua). `NIVEL` controls daily throughput. More searches can increase simulation time without improving squad fit.
2. Inspect `load_geo` in [fl26mercado.c](../src/fl26mercado.c). Competition membership supplies country, confederation and tier. The team fallback covers missing membership. A missing or empty geography table stops installation when GEO is enabled.
3. Follow `load_perfil` and `perfil`. Buyer-specific research tables are not bundled. Compare the fixed fallback against a locally calibrated profile before drawing conclusions about recruitment flows.
4. Inspect `nota_comprador`, `comprador` and `comprador_emp` to distinguish buyer scoring and loan selection. The surrounding world recipe supplies representative-team exclusions.

## A controlled comparison

Use two equivalent synthetic squads. Give only one a backup keeper. Hold geography, fee ceiling and available payroll constant. Record whether a keeper enters the candidate pool, whether a loan is considered and whether either club completes a deal. Compare multiple windows because candidate sampling is stochastic.

Additional queue alternation remains disabled. AI scouting and the proposed proactive recruitment stages are outside this build. [Economy](CLUB_ECONOMY.md) · [Willingness](PLAYER_BEHAVIOUR.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
