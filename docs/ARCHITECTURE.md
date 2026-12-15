# Runtime architecture

Four Lua loaders initialize six DLLs. The transfer loader also starts renewal and player-state logic. Each component depends on the matching game layout. A DLL present on disk does not establish that the corresponding feature is active.

```mermaid
flowchart TD
    A[Sider and Mod Studio capacity support] --> B[Market loader]
    B --> C[Recruitment and offers]
    B --> D[Renewals]
    B --> E[Player state]
    A --> F[Economy loader]
    F --> G[Club budgets]
    A --> H[Valuation loader]
    H --> I[Estimated value]
    A --> J[Coach loader]
    J --> K[Coach policy]
    G -. affordability .-> C
    G -. payroll .-> D
    E -. willingness .-> D
    I -. price signal .-> C
```

Solid arrows represent loading relationships. Dotted arrows describe decision inputs when available. The diagram omits other patch modules. See [installation order](../INSTALLATION.md).

## Source map

| Module | Entry point and behavior |
|---|---|
| fl26mercado.c | fl26_mercado_install loads geography, applies buyer filters and manages transfer offers. NIVEL changes daily queue throughput. GANCHO_C stays false. |
| fl26renova.c | fl26_renova_install handles AI renewals. Loaded by the market Lua file with RENOVA. |
| fl26jogador.c | fl26_jogador_install tracks career state and willingness. JOGADOR selects the mode. |
| fl26economia.c | fl26_economia_install receives division terms and manages monthly finances. ECO-ORC remains disabled. |
| fl26valor.c | fl26_valor_install uses fl26valor_params.h for the spline and potential model. Replace the demonstration coefficients with your own fit and rebuild. |
| fl26tecnicos.c | The coach loader uses tec_politica.h to compare finishing position and strength rank and choose pool recruits, poaching or swaps. |

## State and integration

Use [fl26_layout.h](../src/fl26_layout.h) to review the date lookup. The helper accepts a relocated value only if three references agree and it falls within bounds. The shared save-directory helper comes from the pinned upstream revision in [BUILD.md](BUILD.md). Verify the economy and player sidecars against the same career key after a reload.

Representative-team exclusions rely on a local world recipe. Preserve separate identifiers for geography, standings and club handles. An absent table can change recruitment even if the career continues to advance. Regeneration, ranking and competition modules belong to the surrounding patch.

[Configuration](../CONFIGURATION.md) · [Integration tests](TESTING.md)


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
