# Claude Code · RU de Natal

@AGENTS.md

As instruções compartilhadas estão em [AGENTS.md](AGENTS.md). O [plano de implementação](PLANO.md) define a rubrica e o [cabeçalho público](include/ru/contrato_ru.hpp) define a comunicação entre módulos.

Para iniciar uma sessão, abra o guia da pessoa responsável e use o prompt no final dele. Cada guia informa os arquivos, o primeiro marco e como verificar o resultado com as outras duas frentes ainda em desenvolvimento.

- [Pessoa 1 · Motor](docs/frentes/motor.md) — `make teste-motor`
- [Pessoa 2 · Modelagem](docs/frentes/cena.md) — `make teste-cena`
- [Pessoa 3 · Interface Qt](docs/frentes/interface.md) — `make teste-ui` e `make ui-demo`

Para uma sessão de integração, execute `make -j4 ru teste` na raiz e siga o roteiro de apresentação em PLANO.md.
