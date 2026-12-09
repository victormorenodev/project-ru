# Instruções de desenvolvimento do RU de Natal

Este projeto acadêmico usa C++17, ray casting em CPU e Qt 6 Widgets. Consulte o [plano e a rubrica](PLANO.md), o [contrato público](include/ru/contrato_ru.hpp) e o guia da frente atribuída. A [planta](referencia.jpeg) define a disposição. O [README](README.md) identifica os alvos disponíveis e o comportamento da base inicial.

## Escolher a frente

| Pedido | Arquivos de trabalho | Comando local |
|---|---|---|
| Motor, interseções, câmera matemática, luz ou sombra | `src/motor/`, `tests/motor/`, [guia do motor](docs/frentes/motor.md) | `make teste-motor` |
| Objetos do RU, malhas, materiais, texturas ou planta | `src/cena/`, `tests/cena/`, `assets/`, [guia da cena](docs/frentes/cena.md) | `make teste-cena` |
| Navegação, pick, controles, enquadramento, presets ou PNG | `src/ui/`, `tests/ui/`, [guia da interface](docs/frentes/interface.md) | `make teste-ui`, `make ui-demo` |
| Integração das três entregas | `tests/integracao/`, Makefile e documentação comum | `make -j4 ru teste` |

## Regras para as mudanças

- Trabalhe no módulo da tarefa e mantenha o teste independente das outras frentes. Para uma mudança na câmera, distinga o cálculo do raio (motor) da edição de parâmetros (interface). Para uma transformação, distinga sua aplicação matemática (motor) da peça que a utiliza (cena).
- Mantenha a interface pública compilável em C++17 padrão. Não exponha tipos Qt, ponteiros para widgets ou classes internas do motor no contrato. Trate a cena como imutável durante o render. Consulte o plano antes de mudar unidades, origem do canvas, ordem das operações, sentido das luzes ou significado de IDs.
- Use nomes de domínio em português e concentre funções auxiliares no módulo que as consome. Coloque novos fontes diretamente no diretório da frente para serem encontrados pelo Makefile. Widgets podem usar conexões por lambda; se introduzir geração de código Qt (moc, uic ou rcc), inclua a regra de compilação correspondente e teste uma compilação do zero.
- Preserve o croqui e versione os ativos de entrada necessários para uma cópia nova do projeto. Guarde capturas locais em `saidas/` e binários em `build/`; ambos estão no .gitignore. Os exercícios da máquina de origem servem como consulta e não fazem parte do caminho de execução.
- Em uma mudança pública, atualize o cabeçalho, os simuladores e as instruções afetadas em conjunto. Registre no resumo qual frente consome a mudança. Execute o teste da frente e, para integração ou mudança de contrato, `make -j4 ru teste`.
- Ao concluir, informe o comportamento entregue, os comandos executados e os itens da rubrica verificados. Diferencie teste de contrato, demonstração visual e funcionalidade pendente.
