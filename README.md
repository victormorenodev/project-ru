# RU de Natal

Base de um restaurante universitário 3D em C++17, com ray casting em CPU e interface em Qt 6 Widgets. Comece pelo [plano de implementação e aceite](PLANO.md) e pela [planta](referencia.jpeg).

| Pessoa | Primeira leitura | Trabalhar em | Primeiro comando |
|---|---|---|---|
| 1 · Motor | [Guia do motor](docs/frentes/motor.md) | `src/motor/`, `tests/motor/` | `make teste-motor` |
| 2 · Cena | [Guia de modelagem](docs/frentes/cena.md) | `src/cena/`, `assets/`, `tests/cena/` | `make teste-cena` |
| 3 · Interface | [Guia de Qt e interação](docs/frentes/interface.md) | `src/ui/`, `tests/ui/` | `make teste-ui` e `make ui-demo` |

## Executar a base

Em Linux, use GNU Make, um compilador C++17 com threads e, para a interface, Qt 6 Widgets com os arquivos de desenvolvimento acessíveis a `pkg-config`. Verifique a instalação com `pkg-config --modversion Qt6Widgets`. Execute na raiz do projeto.

```sh
make -j4 ru teste
make run
```

`make ru` gera `build/ru`. Na base inicial, a janela mostra a cor de fundo de um quadro de 800 × 600. A cena já descreve uma esfera e uma luz. A implementação das interseções tornará a esfera visível. `make ui-demo` abre a interface com três regiões coloridas de teste, úteis para implementar o pick antes do motor ficar pronto. `make teste-ui` usa Qt em modo offscreen e funciona sem monitor.

Os módulos compartilham o [contrato C++](include/ru/contrato_ru.hpp). Os testes entregues verificam a base de integração. Os testes e as demonstrações necessários para o trabalho final estão descritos no plano e nos guias.
