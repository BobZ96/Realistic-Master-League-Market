<div align="center">

**BOBZ96　 / 　FOOTBALL SIMULATION MODDING**

# Realistic Master League Market

### Would you sell your best striker to pay for the next three seasons?

![Football Life 2027](https://img.shields.io/badge/Football_Life-2027-124036?style=flat-square) ![Status](https://img.shields.io/badge/Experimental-D97706?style=flat-square) ![Source](https://img.shields.io/badge/Free_access-0E7490?style=flat-square) [![Discord](https://img.shields.io/badge/Discord-FL_Mod_Studio-5865F2?style=flat-square)](https://discord.gg/StQqtk3G3M)

[English](README.md)　·　[Português brasileiro](README.pt-BR.md)　·　[Español](README.es.md)

[Systems](#systems)　·　[For players](#play)　·　[MegaPack CONMEBOL](#megapack)　·　[For developers](#dev)

[Test valuation and coaching decisions offline](VALIDATION.md) · [Test club finances](FINANCE_LAB.md)

</div>

Your top scorer has a year left on his contract. A richer club makes an offer. You could keep him for a title run, give him a raise or sell now and fund two younger signings. His replacement might cost less but expect more minutes than you can offer.

The ambition behind the mod is to give both sides of the deal a reason to say no. BobZ96 is developing a transfer market where the same player can be a sensible investment for one club and an expensive mistake for another.

> **Experimental source release.** The club and player systems are in development. This scenario illustrates the design. There is no ready-to-install standalone download here.

<a id="systems"></a>

## What changes in Master League?

Start with familiar career decisions. The third column describes what the public code models today. All six systems still need testing together in a clean career.

| System | In the original career | What the mod adds |
|---|---|---|
| [Transfers](docs/TRANSFER_AI.md) | Search for a player and make an offer. | AI buyer filters and geographic recruitment patterns affect which clubs enter the conversation. |
| [Club economy](docs/CLUB_ECONOMY.md) | Manage a transfer budget and wage bill. | Monthly accounts model revenue and costs by division. A large transfer allowance can coexist with tight payroll. |
| [Player behaviour](docs/PLAYER_BEHAVIOUR.md) | Agree terms with the player. | Minutes relative to squad role affect satisfaction. A player's willingness can block an offer. |
| [Valuation](docs/VALUATION.md) | Compare the asking price to the player's rating. | Age, potential, reputation and performance enter the estimate. The public model uses synthetic coefficients. |
| [Contracts](docs/CONTRACTS.md) | Decide when to renew and how much to offer. | AI clubs weigh age, role and room for a raise when extending deals. |
| [Coaching market](docs/COACHING_MARKET.md) | Follow managerial changes over a season. | The model compares league finish with expected strength and considers available coaches, hires from rivals and swaps. |

**How a decision can shape the next window.** This diagram shows the design goal. Proactive recruitment and some financial links are still incomplete.

```mermaid
flowchart TD
  A["Club · division, reputation, cash"] --> C{"Does the deal fit both sides?"}
  B["Player · age, potential, ambition"] --> C
  C --> D["Sign or sell"]
  C --> E["Renew or keep"]
  D --> F["New wage bill, playing time and results"]
  E --> F
  F -.-> A
  F -.-> B
```

<a id="play"></a>

## For players

**Looking to play?** Check [installation and compatibility](INSTALLATION.md) before changing a profile. This release targets one Football Life 2027 executable. Test only with a separate installation and a new disposable save. See [features and status](FEATURES.md) and [configuration](CONFIGURATION.md).

### What still needs work

- Earlier development careers saw **26–42% of AI clubs with negative cash**, above the target of less than 15%. January renewals can push payroll up. Reputation may drift over long careers.
- ECO-ORC and GANCHO_C remain off. Proactive recruitment stages L2–L8 are planned. AI scouting and player requests to leave are absent.
- Historical checks covered loans, free agents, transfer windows and squad protection. [Known issues](docs/KNOWN_ISSUES.md) explain the limits of that evidence.

<a id="megapack"></a>

## MegaPack CONMEBOL

The market grew out of [BobZ Expansion](https://github.com/BobZ96/BobZ-Expansion). The full world has **7,494 clubs**. BobZ MegaPack CONMEBOL contributes **2,593** across ten countries. The other **4,901** come from **[Matozanato](https://github.com/Matozanato) and his GigaPack**.

**[ Downloads and community → FL Mod Studio Discord](https://discord.gg/StQqtk3G3M)**

<a id="dev"></a>

## For developers

Follow the [architecture](docs/ARCHITECTURE.md) across six native modules and four Sider loaders. [Build locally](docs/BUILD.md), adapt the examples to your own world and [test a career](docs/TESTING.md). Share synthetic cases in [Issues](https://github.com/BobZ96/Realistic-Master-League-Market/issues). Keep saves, game files and private data out of reports. [Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md)

### Research, methodology and inspiration

Football Manager 26 and Transfermarkt informed player value comparisons. Capology and Deloitte helped frame wages and club finances. Geographic recruitment research drew on ofb-data. The [calibration guide](docs/CALIBRATION.md) explains how to compare predictions against separate observations using your own licensed inputs. No source datasets or original fitted tables are bundled.

---

**BobZ96** · Powered by FL ModStudio
[FL Mod Studio](https://github.com/Matozanato/FootballLife-new-leagues) — Matozanato and contributors · [Sider](https://mapote.com/doc/sider7/) — Juce
[Credits](CREDITS.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [LICENSE](LICENSE) · [MIT](LICENSE-MIT) · [Contribute](CONTRIBUTING.md)
