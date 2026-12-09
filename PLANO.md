# Plano de implementação · RU de Natal

Entregar uma visita interativa a um pequeno restaurante universitário decorado para o Natal. A imagem principal deve vir de raios emitidos pela câmera em C++. Qt apresenta os pixels, recebe eventos e salva o PNG. A entrega inclui uma vista comparável à [planta fornecida](referencia.jpeg) e uma demonstração reproduzível de cada item da disciplina.

## Como começar em paralelo

Distribuir a mesma cópia desta base para as três pessoas. Cada pessoa abre seu guia, roda seu teste, implementa o primeiro marco e aumenta a cobertura do próprio teste. Os três alvos compilam de forma independente. As três frentes podem ser integradas em qualquer ordem.

| Frente | Produz | Consome durante o desenvolvimento | Guia com prompt inicial |
|---|---|---|---|
| 1 · Motor | Imagem RGB8 e IDs por pixel | Cenas sintéticas escritas no teste do motor | [Ray casting, câmera matemática e iluminação](docs/frentes/motor.md) |
| 2 · Cena | Restaurante completo, materiais e luzes | Dados C++ e textura local. Valida a geometria sem abrir janela | [Planta métrica, modelagem e ativos](docs/frentes/cena.md) |
| 3 · Interface | Aplicação Qt, navegação, seleção, PNG | Cena e renderizador simulados, com IDs conhecidos | [Controles, concorrência e demonstração](docs/frentes/interface.md) |

A base já disponibiliza os tipos, os pontos de ligação, um executável, uma textura PPM e testes mínimos. O motor inicial preenche o fundo, a cena inicial contém uma bola e a interface inicial apresenta um quadro estático. Os marcos dos guias descrevem o trabalho a desenvolver.

## Contrato entre as frentes

A definição compilável é [contrato_ru.hpp](include/ru/contrato_ru.hpp). O motor e a cena usam somente C++17. Os nomes e assinaturas públicos abaixo são os mesmos nos executáveis reais e nos simuladores.

```cpp
ru::Cena ru::criarRestaurante();
ru::Quadro ru::renderizar(const Cena&, const Camera&, const OpcoesRender&);
```

1. A cena é construída uma vez e possui seus objetos, peças, materiais, texturas e luzes. IDs positivos e estáveis identificam objetos lógicos. Todas as peças de uma cadeira compartilham o mesmo ID. Materiais e texturas usam índices de vetor a partir de zero. Uma textura ausente usa `std::nullopt`. O nome para o pick vem de `Cena::objetos`.
2. O motor recebe uma cena imutável e uma fotografia dos parâmetros da câmera e das luzes. Uma chamada devolve dois buffers de exatamente `largura × altura` elementos, na mesma ordem. A origem da imagem é o canto superior esquerdo. Um pixel de fundo recebe `corFundo` e ID zero. Um pixel em sombra conserva o ID do objeto atingido.
3. Mundo destro em metros. Na planta, X cresce para a direita, Z cresce para baixo e Y é altura. A geometria local pode estar centrada na origem. A condição do primeiro octante é **estrita e medida no mundo** depois da composição de todas as operações, inclusive nas superfícies curvas e na parte inferior do piso.
4. Operações atuam na ordem da lista, com vetores-coluna. Para `[S, R, T]`, usar `M = T·R·S`. Eixos de rotação seguem a mão direita, ângulos estão em radianos. Pivô, ponto do plano, normal e eixo estão no sistema em que a operação é aplicada naquele passo. Rotação canônica, escala e cisalhamento usam a origem desse sistema. O motor normaliza as direções recebidas.
5. Textura é uma imagem RGB8 em memória. UVs repetem a cada unidade; `(0,0)` é o canto superior esquerdo. Usar vizinho mais próximo com parte fracionária, inclusive para UV negativa. Modular as parcelas ambiente e difusa pela cor da textura convertida para [0,1]. Aplicar o termo especular do material separadamente. O motor devolve canais lineares limitados a [0,1] e quantizados para [0,255].
6. O `upPoint` é um **ponto no mundo**. A direção superior é `upPoint − eye`. A janela no referencial da câmera está em `z = −d`. O retângulo pode ser assimétrico. As direções de luz spot e direcional apontam da fonte para a cena. A imagem final padrão é 800 × 600; testes podem usar imagens menores.

## Integração entre branches

Usar uma branch por frente a partir da mesma revisão, por exemplo `frente/motor`, `frente/cena` e `frente/interface`. Manter teste e implementação do módulo juntos. O Makefile descobre os arquivos `.cpp` diretamente em cada diretório de módulo e de testes. Cada executável de teste tem um único `main`. Adicionar funções auxiliares de teste em outros arquivos do mesmo diretório quando necessário.

Uma alteração que precise atravessar o contrato entra em uma mudança pequena e compartilhada. Descrever o caso que a assinatura atual não expressa, atualizar cabeçalho, exemplos e simulador afetado, rodar os quatro testes e propagar a mesma revisão. Preferir helpers privados para trabalho interno. As simulações são ligadas apenas em `teste-ui` e `ui-demo`.

Depois de cada merge, rodar `make -j4 ru teste`. O teste de integração atual verifica dimensões, buffers e validade dos IDs entre cena e motor. Quando ambos os módulos estiverem prontos, acrescentar o teste de pelo menos um acerto visível e um ponto de fundo em uma vista controlada. Com a interface integrada, executar o roteiro abaixo em `make run`.

## Roteiro de aceite e apresentação

| Rubrica | Ação do apresentador | Evidência de conclusão |
|---|---|---|
| 1.1–1.2 · Tema e octante | Abrir a planta superior e executar o validador da cena | Mesas, 18 cadeiras, 2 pilares, 2 bufês, árvore, corredor e tecido nas posições do croqui. Mínimos mundiais de X, Y e Z maiores que zero. |
| 1.3 · Objetos, materiais, textura | Aproximar a câmera da árvore, do tecido e de uma mesa | Bola esférica, pilar cilíndrico, copa cônica e cortina triangular identificáveis. Madeira com veios, inox com brilho, concreto fosco e tecido distinguíveis. |
| 1.4 · Transformações | Mostrar uma cadeira, a concha de servir e o enfeite simétrico; abrir os testes correspondentes | Translação e escala definem dimensões e posição, uma cadeira gira em Y, a concha gira por quatérnio, o encosto sofre cisalhamento e os braços do enfeite se refletem num plano oblíquo. |
| 1.5 e 4 · Luzes e sombra | Alternar ambiente, pontual, spot e direcional. Isolar a pontual perto das mesas | A luz ambiente alcança áreas em sombra, o spot tem cone de alcance, a direcional produz sombras paralelas e um pé de mesa projeta sombra no piso. |
| 2 e 3.1.1 · Câmera e zoom | Editar Eye, At, Up point, d e os quatro limites; comparar zoom in/out com Eye fixo | A posição, visada e rolagem respondem separadamente. Uma janela menor amplia o objeto. Limites assimétricos deslocam o enquadramento. |
| 3.1.2 · Pontos de fuga | Alternar os presets de 1, 2 e 3 pontos | Observar as famílias de arestas paralelas nos bufês, mesas e pilares. Uma, duas ou três famílias dos eixos do salão convergem para pontos finitos conforme a orientação. |
| 3.2–3.3 · Projeções | Alternar ortográfica e oblíqua conservando o alvo | Na ortográfica superior é possível contar as cadeiras. Na oblíqua, a profundidade desloca as arestas, preservando o paralelismo. |
| 5 · Pick e GUI | Andar, clicar em assento e pé da mesma cadeira, clicar no fundo | Ambos os acertos mostram o mesmo nome. Fundo limpa a seleção ou informa “Fundo”. Funciona com canvas redimensionado. |
| 6 · Ray casting | Salvar a imagem da vista principal em PNG | PNG 800 × 600, correspondente ao quadro exibido. A equipe consegue seguir no código o trajeto pixel → raio → acerto → iluminação → pixel. |
| 7 · Criatividade e beleza | Exibir uma vista interna com árvore, mesas e bufês | Luz focal valoriza a decoração, cubas têm alimentos distinguíveis, textura tem escala coerente e circulação permanece legível. A pontuação artística cabe ao avaliador. |

## Referências disponíveis

A escala foi estimada pelo quadrado de 1 m no desenho. As cotas de mobiliário, a altura do salão e os presets numéricos são decisões de implementação para dar às três pessoas uma referência comum. O corredor superior direito é a entrada e o pick identifica o objeto clicado.

Na máquina de origem, `../tarefas/tarefa5/` contém a implementação didática de interseções, Phong, PPM, malha e matrizes; `../AP2/aulas/` contém o plano de aulas 2026.2 e o material de câmera e transformações. Esses caminhos são referências opcionais. A turma não foi localizada na pasta Classroom do Drive durante o planejamento. A referência pública consultada também contém exemplos C++17 das tarefas. [Repositório de referência, revisão consultada](https://github.com/Rivanio00/computer-graphics-implementation/tree/6a63202ad410497bfc466ee9329cd34087736a3e)
