<div align="center">

**BOBZ96　 / 　FOOTBALL SIMULATION MODDING**

# Realistic Master League Market

### ¿Venderías a tu goleador para financiar las próximas tres temporadas?

![Football Life 2027](https://img.shields.io/badge/Football_Life-2027-124036?style=flat-square) ![Status](https://img.shields.io/badge/Experimental-D97706?style=flat-square) ![Source](https://img.shields.io/badge/Acceso_gratuito-0E7490?style=flat-square) [![Discord](https://img.shields.io/badge/Discord-FL_Mod_Studio-5865F2?style=flat-square)](https://discord.gg/StQqtk3G3M)

[English](README.md)　·　[Português brasileiro](README.pt-BR.md)　·　[Español](README.es.md)

[Sistemas](#systems)　·　[Para jugadores](#play)　·　[MegaPack CONMEBOL](#megapack)　·　[Para desarrolladores](#dev)

[Probar el valor de mercado y la elección de entrenadores sin abrir el juego](VALIDATION.md) · [Probar las finanzas de los clubes](FINANCE_LAB.md)

</div>

A tu goleador le queda un año de contrato. Llega una oferta de un club con más recursos. Puedes retenerlo para luchar por el título, subirle el sueldo o venderlo para fichar a dos jóvenes. Su reemplazo quizá cueste menos, pero podría exigir más minutos de los que puedes ofrecerle.

BobZ96 busca que ambas partes tengan motivos para rechazar un acuerdo. El mismo jugador puede ser una gran inversión para un club y un error costoso para otro.

> **Código fuente experimental.** El ejemplo ilustra la propuesta del mod. Los sistemas siguen en desarrollo y este repositorio no ofrece un instalador independiente.

<a id="systems"></a>

## ¿Qué cambia en la Liga Máster?

La tercera columna describe lo que ya contempla el código público. Falta probar los seis sistemas juntos en una carrera con una instalación limpia.

| Sistema | En la carrera original | Qué aporta el mod |
|---|---|---|
| [Fichajes](docs/TRANSFER_AI.md) | Buscar un refuerzo y presentar una oferta. | Los filtros de la IA y los patrones geográficos influyen en qué clubes pujan por un jugador. |
| [Economía de los clubes](docs/CLUB_ECONOMY.md) | Gestionar el presupuesto de fichajes y los salarios. | Las cuentas mensuales tienen en cuenta ingresos y gastos por división. Puede haber dinero para el traspaso y poco margen para el sueldo. |
| [Conducta del jugador](docs/PLAYER_BEHAVIOUR.md) | Acordar condiciones con el futbolista. | Los minutos disputados en relación con su rol afectan a su satisfacción. La falta de interés puede frustrar una oferta. |
| [Valor de mercado](docs/VALUATION.md) | Comparar el precio con la valoración general del jugador. | La estimación incluye edad, potencial, reputación y rendimiento. El modelo público emplea coeficientes sintéticos. |
| [Contratos](docs/CONTRACTS.md) | Decidir cuándo renovar y cuánto ofrecer. | Los clubes de la IA evalúan edad, función y margen salarial para negociar una renovación. |
| [Mercado de entrenadores](docs/COACHING_MARKET.md) | Seguir los cambios de entrenador. | El sistema compara la posición final con la fuerza prevista del equipo y contempla técnicos libres, fichajes de rivales e intercambios. |

**Cómo influye una decisión en el próximo mercado.** El diagrama muestra el objetivo del proyecto. La búsqueda proactiva de fichajes y parte de la integración financiera siguen en desarrollo.

```mermaid
flowchart TD
  A["Club · división, reputación y fondos"] --> C{"¿Interesa el acuerdo a ambas partes?"}
  B["Jugador · edad, potencial y ambición"] --> C
  C --> D["Fichar o vender"]
  C --> E["Renovar o mantener la plantilla"]
  D --> F["Masa salarial, minutos y resultados"]
  E --> F
  F -.-> A
  F -.-> B
```

<a id="play"></a>

## Para jugadores

**¿Quieres jugar?** Consulta [instalación y compatibilidad](INSTALLATION.md) antes de modificar un perfil. El proyecto toma como referencia un ejecutable específico de Football Life 2027. Para las pruebas usa una instalación separada y una carrera nueva y desechable. Consulta las [funciones y su estado](FEATURES.md) y la [configuración](CONFIGURATION.md).

### Problemas conocidos

- En carreras de desarrollo anteriores, **entre el 26 % y el 42 % de los clubes de la IA acabaron con saldo negativo**. El objetivo es bajar del 15 %. Las renovaciones de enero pueden disparar los salarios y la reputación puede crecer demasiado con el tiempo.
- ECO-ORC y GANCHO_C siguen desactivados. Las etapas L2–L8 de contratación proactiva están previstas. Aún faltan la búsqueda de talentos por la IA y las solicitudes de salida de jugadores.
- Pruebas anteriores cubrieron cesiones, agentes libres, ventanas de fichajes y protección de plantillas. Consulta los [límites de estas pruebas](docs/KNOWN_ISSUES.md).

<a id="megapack"></a>

## MegaPack CONMEBOL

El mercado nació de [BobZ Expansion](https://github.com/BobZ96/BobZ-Expansion). El mundo completo reúne **7.494 clubes**. BobZ MegaPack CONMEBOL aporta **2.593** en diez países. Los otros **4.901** provienen del **GigaPack de [Matozanato](https://github.com/Matozanato)**.

**[ Descargas y comunidad → FL Mod Studio Discord](https://discord.gg/StQqtk3G3M)**

<a id="dev"></a>

## Para desarrolladores

Explora la [arquitectura](docs/ARCHITECTURE.md) de los seis módulos nativos y los cuatro cargadores de Sider. [Compila localmente](docs/BUILD.md), adapta los ejemplos a tu proyecto y [prueba una carrera](docs/TESTING.md). Comparte casos ficticios en [Issues](https://github.com/BobZ96/Realistic-Master-League-Market/issues). Evita adjuntar partidas, archivos del juego o datos privados. [Historial](CHANGELOG.md) · [Próximos pasos](ROADMAP.md)

### Investigación, metodología y referencias

Football Manager 26 y Transfermarkt sirvieron para comparar valores de mercado. Capology y Deloitte aportaron referencias sobre salarios y finanzas de clubes. La investigación sobre flujos geográficos utilizó ofb-data. La [guía de calibración](docs/CALIBRATION.md) explica cómo evaluar predicciones con observaciones independientes y datos que tengas licencia para usar. No se incluyen las bases originales ni las tablas de coeficientes ajustados.

---

**BobZ96** · Powered by FL ModStudio
[FL Mod Studio](https://github.com/Matozanato/FootballLife-new-leagues) — Matozanato y colaboradores · [Sider](https://mapote.com/doc/sider7/) — Juce
[Créditos](CREDITS.md) · [Avisos de terceros](THIRD_PARTY_NOTICES.md) · [LICENSE](LICENSE) · [MIT](LICENSE-MIT) · [Cómo contribuir](CONTRIBUTING.md)
