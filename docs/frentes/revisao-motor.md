# Motor do RU de Natal • roteiro de apresentação

## A resposta de 30 segundos

O motor desenha em C++ na CPU. Para cada pixel, a câmera lança um raio pelo centro dele. Testamos quais peças o raio atravessa e escolhemos a superfície mais próxima à frente da câmera. Calculamos a cor com o material, a textura e as luzes que chegam ao ponto. Gravamos a cor para exibição e o ID para seleção. O Qt recebe esse quadro pronto.

```text
câmera → raio → peça mais próxima → ponto, normal e UV → Phong → RGB e ID
                  ↓ se errar                            ↑
                fundo e ID 0                    raios de sombra
```

Comece a leitura por [pintarPixel](../../src/motor/renderizar.cpp). A entrada pública é `ru::renderizar`. Tudo que ela recebe está no [contrato](../../include/ru/contrato_ru.hpp).

## Dia 1 • De onde vem a cor da bola?

**1. O raio é uma régua.** Em `P(t) = O + tD`, O é o início e D é a direção. Se D tiver comprimento 1, t mede metros. O produto escalar de dois vetores unitários mede o cosseno do ângulo entre eles. O vetorial produz um vetor perpendicular aos dois. Veja [matematica.hpp](../../src/motor/matematica.hpp) e [raio.hpp](../../src/motor/raio.hpp).

**2. A câmera orienta a régua.** Eye é o olho, At é o alvo e Up point é um ponto que indica o alto. Subtraímos Eye de Up point para obter uma direção. A base da câmera tem direita u, cima v e trás w. Na perspectiva, o raio sai do olho na direção de `x u + y v − d w`. O primeiro pixel está em cima e à esquerda. Somamos meio pixel para passar pelo centro. Veja [camera.cpp](../../src/motor/camera.cpp).

**3. Qual parte da bola aparece?** Imagine uma esfera de raio 1 em (0, 0, −3) e o olho na origem. O raio central segue por −Z. Substituir a reta na equação da esfera dá `(3 − t)² = 1`. Ele entra em 2 e sai em 4. Vemos a entrada. Se o olho começar dentro da bola, a saída será a raiz positiva.

Na [miniatura de teste](../../tests/motor/iluminacao.cpp), o centro da imagem 5 × 5 ocupa o índice `2 × 5 + 2 = 12`. A esfera tem ID 7 e só recebe ambiente. A cor (1, 0.5, 0) vira (255, 128, 0). Os pontos abaixo têm ID zero.

```text
.....
..7..
.777.
..7..
.....
```

**4. Por que parece uma bola?** A normal N é perpendicular à superfície. Ela muda ao redor da esfera. L aponta para a luz, V aponta para o olho e R é a direção refletida. Em [iluminacao.cpp](../../src/motor/iluminacao.cpp), Phong soma três contribuições.

| Parcela | O que observar |
|---|---|
| Ambiente | Iluminação de base, aplicada uma vez se habilitada. |
| Difusa | Aumenta quando a superfície se volta para a luz, conforme `max(0, N·L)`. |
| Especular | Forma o brilho quando R se alinha com V. Aumentar o expoente concentra esse brilho. |

O motor acumula luz RGB linear, limita cada canal ao intervalo de 0 a 1 e arredonda após multiplicar por 255.

## Dia 2 • Como reutilizamos formas?

**5. Quatro formas bastam para muitos objetos.** A bola é uma esfera. O pé da mesa é um cilindro. A copa é um cone. Nos dois últimos, limitamos a lateral pela altura e testamos os discos das bases. O tampo é uma caixa de 12 triângulos. Veja [intersecoes.cpp](../../src/motor/intersecoes.cpp).

**6. Por que transformar o raio?** Cada forma tem uma equação simples em seu próprio sistema. Aplicamos a inversa da matriz da peça ao raio. A translação afeta a origem, pois ela é um ponto. A direção é um vetor. Mantemos seu comprimento local para que o mesmo t continue comparável entre peças de escalas diferentes. A normal volta ao mundo pela inversa transposta, que preserva a perpendicularidade às tangentes, e então volta a ter comprimento 1.

**7. Por que a ordem importa?** Um ponto em x = 1, ampliado por 2 e deslocado por 3, termina em 5. Inverter a ordem dá 8. Com vetores-coluna, a lista escala, rotação e translação produz `T R S`. A matriz afim 4 × 4 guarda só as primeiras três linhas. A última é sempre (0, 0, 0, 1).

Em [transformacoes.cpp](../../src/motor/transformacoes.cpp), o quatérnio gira em torno de um eixo mantendo o pivô fixo. O cisalhamento inclina uma peça ao fazer uma coordenada depender de outra. A reflexão espelha a peça em um plano e mantém os pontos do plano fixos. Os [testes](../../tests/motor/transformacoes.cpp) demonstram cada operação.

**8. Como o piso recebe o xadrez?** Os pesos baricêntricos indicam quanto cada vértice contribui no ponto atingido. Usamos os mesmos pesos para interpolar as coordenadas UV. Em [textura.cpp](../../src/motor/textura.cpp), (0, 0) fica no topo esquerdo. A imagem se repete a cada unidade, então −0,2 equivale a 0,8. A textura multiplica ambiente e difusa. O brilho especular vem do material.

## Dia 3 • Por que aparece sombra? O que muda entre as vistas?

**9. Existe algo entre o ponto e a fonte?** Um raio secundário começa um micrômetro adiante para evitar atingir a própria superfície por arredondamento. Na pontual e no spot, só conta um obstáculo anterior à fonte. O spot também exige que o ponto esteja dentro do cone. Na direcional, a luz chega de uma direção fixa e testamos até o infinito. A sombra remove as parcelas diretas daquela fonte. O ID continua sendo o do acerto primário.

**10. Qual projeção escolher?** Na perspectiva, os raios partem do olho e divergem. Uma janela menor amplia a imagem com Eye fixo. Se a janela for assimétrica, a imagem se desloca. Cada família de arestas paralelas com componente na direção de profundidade tem um ponto de fuga finito. Ao girar a câmera, um, dois ou três eixos do salão podem apresentar essa convergência.

Na ortográfica e na oblíqua, cada pixel tem sua própria origem e os raios são paralelos. Na ortográfica, seguem perpendiculares à janela, o que ajuda a ler a planta. Na oblíqua, seguem inclinados, deslocando a imagem de acordo com a profundidade.

**11. Como aceleramos?** [aceleracao.cpp](../../src/motor/aceleracao.cpp) prepara matrizes, triângulos e uma caixa alinhada aos eixos por peça. Se o raio erra a caixa, podemos pular a peça. Se acerta, ainda precisamos testar a geometria. As threads leem os mesmos dados imutáveis e escrevem em faixas separadas do quadro.

**12. Como funciona o clique?** Cor e ID ficam no mesmo índice `linha × largura + coluna`. O tampo e os pés podem compartilhar o mesmo ID. A interface pode consultar esse ID para mostrar o nome da mesa. A conversão do clique e a exportação PNG são da frente de interface.

## Demonstração e rubrica

| Comando na raiz | Evidência |
|---|---|
| `make teste-motor` | Testes numéricos das formas, materiais e operações (1.3–1.5), câmera e projeções (2 e 3), sombras (4), IDs (parte de 5) e renderização (6). |
| `RU_DEMO_MOTOR=1 make teste-motor` | Gera perspectiva, ortográfica e oblíqua em PPM em `saidas/`. Compara cada cor e ID da perspectiva em três versões. |
| `make -j4 ru teste` | Compila a aplicação e executa os quatro testes da base. A interface de teste usa o simulador. |
| `make run` | Abre a aplicação com a modelagem real disponível, inicialmente apenas uma bola de Natal. |

A [cena didática](../../tests/motor/demonstracao.cpp) usa piso xadrez, mesa, bola, árvore e tecido. Em uma execução a 800 × 600 no i5-11300H, a perspectiva levou 381 ms na versão direta, 162 ms com caixas e 47 ms com caixas e threads. Os tempos variam com a máquina e a cena. A planta, o primeiro octante, a madeira do restaurante, os controles, os presets e a apresentação artística precisam da integração com as demais frentes.

## Simulado • 15 perguntas de múltipla escolha

Escolha uma alternativa por linha e abra a correção de cada bloco depois de responder.

| Dia 1 | A | B | C |
|---|---|---|---|
| 1. Quem calcula a imagem? | Qt | Motor em CPU | Arquivo PPM |
| 2. Em um raio mundial unitário, o que mede t? | Distância | Brilho | Altura |
| 3. Qual raiz representa a parte visível entre −1, 2 e 5? | −1 | 5 | 2 |
| 4. Qual vetor é perpendicular à superfície? | L | N | V |
| 5. Qual parcela cria o brilho concentrado? | Especular | Ambiente | Difusa |

<details>
<summary>Correção do dia 1</summary>

1. **B.** O Qt apresenta as cores calculadas pelo motor.
2. **A.** Cada unidade de t equivale a um metro com direção unitária.
3. **C.** O valor negativo fica atrás e 5 está mais longe que 2.
4. **B.** A normal N indica a orientação da superfície.
5. **A.** O brilho depende do alinhamento entre reflexão e observador.

</details>

| Dia 2 | A | B | C |
|---|---|---|---|
| 6. O que limita a lateral do cilindro? | Cor | UV | Altura |
| 7. O que leva o raio ao espaço da peça? | Matriz inversa | Matriz da câmera | Produto escalar |
| 8. Por que manter o comprimento local da direção? | Clarear a forma | Comparar t | Mudar a escala da textura |
| 9. Como trazer a normal ao mundo após cisalhar? | Somar a translação | Copiar a direção do raio | Usar a inversa transposta e normalizar |
| 10. O que interpola a UV no triângulo? | Pesos baricêntricos | Índice do pixel | Distância da luz |

<details>
<summary>Correção do dia 2</summary>

6. **C.** A lateral só vale entre a base e a altura da peça.
7. **A.** A inversa desfaz as operações da peça para testar sua forma local.
8. **B.** Renormalizar mudaria a unidade do parâmetro de cada peça.
9. **C.** Essa transformação mantém a normal perpendicular à superfície.
10. **A.** Os três pesos somam 1 e combinam as UVs dos vértices.

</details>

| Dia 3 | A | B | C |
|---|---|---|---|
| 11. Um objeto além da luz pontual faz sombra no ponto? | Sempre | Não | Só se for grande |
| 12. Qual luz verifica um cone? | Direcional | Ambiente | Spot |
| 13. Qual vista usa raios paralelos perpendiculares à janela? | Ortográfica | Oblíqua | Perspectiva |
| 14. Acertar a caixa garante atingir a peça? | Sim | Não | Só na perspectiva |
| 15. O que identifica uma cadeira em sombra? | Cor preta | ID da luz | ID do acerto primário |

<details>
<summary>Correção do dia 3</summary>

11. **B.** O trecho relevante termina na fonte pontual.
12. **C.** O spot compara a direção para o ponto com a abertura do cone.
13. **A.** Na oblíqua os raios também são paralelos, mas inclinados.
14. **B.** A caixa pode conter espaço vazio.
15. **C.** A sombra muda a iluminação e preserva o objeto atingido.

</details>
