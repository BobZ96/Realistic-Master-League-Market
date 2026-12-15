<div align="center">

**BOBZ96　 / 　FOOTBALL SIMULATION MODDING**

# Realistic Master League Market

### Você venderia seu artilheiro para financiar as próximas três temporadas?

![Football Life 2027](https://img.shields.io/badge/Football_Life-2027-124036?style=flat-square) ![Status](https://img.shields.io/badge/Experimental-D97706?style=flat-square) ![Source](https://img.shields.io/badge/Acesso_gratuito-0E7490?style=flat-square) [![Discord](https://img.shields.io/badge/Discord-FL_Mod_Studio-5865F2?style=flat-square)](https://discord.gg/StQqtk3G3M)

[English](README.md)　·　[Português brasileiro](README.pt-BR.md)　·　[Español](README.es.md)

[Sistemas](#systems)　·　[Para jogadores](#play)　·　[MegaPack CONMEBOL](#megapack)　·　[Para desenvolvedores](#dev)

[Testar valores de mercado e decisões sobre técnicos sem abrir o jogo](VALIDATION.md) · [Testar as finanças dos clubes](FINANCE_LAB.md)

</div>

Falta um ano para o fim do contrato do seu artilheiro. Chega uma proposta de um clube mais rico. Você pode segurar o jogador para disputar o título, oferecer um aumento ou usar a venda para contratar dois jovens. O substituto pode custar menos e ainda assim exigir mais minutos do que você consegue oferecer.

O objetivo do BobZ96 é dar aos dois lados da negociação razões para dizer não. O mesmo jogador pode ser um ótimo investimento para um clube e um erro caro para outro.

> **Código-fonte experimental.** O cenário ilustra a proposta do mod. Os sistemas ainda estão em desenvolvimento e este repositório não oferece um instalador independente.

<a id="systems"></a>

## O que muda na Master Liga?

A terceira coluna mostra o que o código público já modela. Ainda falta testar os seis sistemas juntos em uma carreira limpa.

| Sistema | Na carreira original | O que o mod acrescenta |
|---|---|---|
| [Transferências](docs/TRANSFER_AI.md) | Buscar um reforço e fazer uma proposta. | Filtros da IA e padrões geográficos de contratação influenciam quais clubes entram na disputa. |
| [Economia dos clubes](docs/CLUB_ECONOMY.md) | Administrar a verba de transferências e a folha salarial. | A contabilidade mensal considera receitas e custos por divisão. Pode sobrar dinheiro para a compra e faltar margem para o salário. |
| [Comportamento dos jogadores](docs/PLAYER_BEHAVIOUR.md) | Acertar as condições com o atleta. | Os minutos em campo, comparados ao papel no elenco, afetam a satisfação. A falta de interesse pode inviabilizar a proposta. |
| [Valor de mercado](docs/VALUATION.md) | Comparar o preço pedido com a avaliação do jogador. | Idade, potencial, reputação e desempenho entram na estimativa. O modelo público usa coeficientes sintéticos. |
| [Contratos](docs/CONTRACTS.md) | Decidir quando renovar e quanto oferecer. | Os clubes da IA avaliam idade, função e margem para aumentos na hora da renovação. |
| [Mercado de técnicos](docs/COACHING_MARKET.md) | Acompanhar as mudanças de treinador. | O sistema compara a posição final com a força esperada do time e considera técnicos livres, contratações de rivais e trocas. |

**Como uma decisão pode mudar a próxima janela.** O diagrama mostra a proposta do projeto. A busca proativa de reforços e parte da integração financeira ainda estão em desenvolvimento.

```mermaid
flowchart TD
  A["Clube · divisão, reputação e caixa"] --> C{"O negócio interessa aos dois lados?"}
  B["Atleta · idade, potencial e ambição"] --> C
  C --> D["Contratar ou vender"]
  C --> E["Renovar ou manter o elenco"]
  D --> F["Nova folha salarial, minutos em campo e resultados"]
  E --> F
  F -.-> A
  F -.-> B
```

<a id="play"></a>

## Para jogadores

**Quer jogar?** Confira [instalação e compatibilidade](INSTALLATION.md) antes de alterar um perfil. O mod tem como referência um executável específico do Football Life 2027. Para testes, use uma instalação separada e uma carreira nova e descartável. Consulte [funcionalidades e estágio de desenvolvimento](FEATURES.md) e [configuração](CONFIGURATION.md).

### Problemas conhecidos

- Em carreiras anteriores de desenvolvimento, **26% a 42% dos clubes da IA ficaram com caixa negativo**. A meta é menos de 15%. Renovações de janeiro podem inflar a folha e a reputação pode subir demais com o tempo.
- ECO-ORC e GANCHO_C estão desligados. As etapas L2–L8 de contratação proativa estão planejadas. A observação de atletas pela IA e os pedidos de saída ainda não existem.
- Testes anteriores cobriram empréstimos, jogadores livres, janelas e proteção do elenco. Veja os [limites desses testes](docs/KNOWN_ISSUES.md).

<a id="megapack"></a>

## MegaPack CONMEBOL

O mercado nasceu do [BobZ Expansion](https://github.com/BobZ96/BobZ-Expansion). O mundo completo reúne **7.494 clubes**. O BobZ MegaPack CONMEBOL inclui **2.593** em dez países. Os outros **4.901** vêm do **GigaPack do [Matozanato](https://github.com/Matozanato)**.

**[ Downloads e comunidade → FL Mod Studio Discord](https://discord.gg/StQqtk3G3M)**

<a id="dev"></a>

## Para desenvolvedores

Conheça a [arquitetura](docs/ARCHITECTURE.md) dos seis módulos nativos e quatro carregadores do Sider. [Compile localmente](docs/BUILD.md), adapte os exemplos ao seu mundo e [teste uma carreira](docs/TESTING.md). Envie casos fictícios em [Issues](https://github.com/BobZ96/Realistic-Master-League-Market/issues). Preserve saves, arquivos do jogo e dados privados. [Histórico](CHANGELOG.md) · [Próximas etapas](ROADMAP.md)

### Pesquisa, metodologia e referências

Football Manager 26 e Transfermarkt serviram de referência para comparar valores de mercado. Capology e Deloitte ajudaram a contextualizar salários e finanças dos clubes. A pesquisa sobre fluxos geográficos utilizou ofb-data. O [guia de calibração](docs/CALIBRATION.md) ensina a avaliar previsões com observações separadas e dados que você tenha licença para usar. As bases e as tabelas ajustadas originais ficam de fora.

---

**BobZ96** · Powered by FL ModStudio
[FL Mod Studio](https://github.com/Matozanato/FootballLife-new-leagues) — Matozanato e colaboradores · [Sider](https://mapote.com/doc/sider7/) — Juce
[Créditos](CREDITS.md) · [Avisos de terceiros](THIRD_PARTY_NOTICES.md) · [LICENSE](LICENSE) · [MIT](LICENSE-MIT) · [Como contribuir](CONTRIBUTING.md)
