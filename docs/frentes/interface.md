# Frente 3 · Interface, navegação e apresentação

Implemente a aplicação Qt em `src/ui/`. Ela recebe uma `Cena`, produz estados de `Camera` e `OpcoesRender` e exibe cada `Quadro` recebido. Consulte o [contrato](../../include/ru/contrato_ru.hpp) e o [roteiro de aceite](../../PLANO.md). Use `make ui-demo` durante o desenvolvimento. A faixa de cima é fundo, a metade esquerda inferior representa “Cadeira de teste” e a direita representa “Mesa de teste”.

## 1. Canvas e pick

Separe a área de desenho do painel de controles. Mantenha o último quadro apresentado com seus IDs e uma tabela ID→nome construída ao carregar a cena. Converta RGB8 para QImage respeitando o stride de cada linha. Mantenha a imagem válida durante a pintura e a exportação. O código inicial já copia as linhas para uma QImage de armazenamento próprio.

Ajuste a imagem ao canvas preservando a proporção. Guarde o mesmo retângulo de destino usado na pintura. Para um clique dentro dele, calcule `coluna = floor((mx − esquerda) * larguraImagem / larguraDesenhada)` e a linha de forma análoga. Exclua as bordas direita e inferior da região válida. Leia `ids[linha * larguraImagem + coluna]` e mostre o nome correspondente. Se o clique cair nas margens, ignore-o. Faça a conta em coordenadas lógicas de widget tanto para o mouse quanto para o retângulo, inclusive em telas HiDPI. Diferencie clique de arraste pelo limiar de movimento do Qt.

## 2. Controles e estados de câmera

- WASD desloca a câmera no piso; Q desce e E sobe. Ao transladar, mover Eye, At e Up point pelo mesmo delta. Arrastar altera a direção de visada. Recalcular Up point ao girar, mantendo uma base válida nos extremos de inclinação. Para digitar números nos campos, os atalhos de navegação só atuam quando a área de visita tem foco.
- Campos numéricos editam Eye, At, Up point, d e os quatro limites. Aplicar um conjunto coerente de valores por vez. Indicar o campo inválido e conservar o último estado válido quando a visada for nula, Up point for colinear, d não for positivo ou os limites se cruzarem. A direção superior é obtida subtraindo Eye de Up point.
- Zoom atua sobre a janela. Para aproximar, multiplicar ambas as semiextensões por 0,8, preservando o centro (mesmo se deslocado); para afastar, dividir pelo mesmo fator. O seletor de projeção conserva os parâmetros editáveis. Na oblíqua, o vetor inicial em câmera é (0,5; −0,5; −1).
- Fornecer quatro controles de iluminação, uma área com o nome selecionado, seletor de vistas e ação “Salvar PNG”. Exportar a imagem do último quadro apresentado a 800 × 600 por padrão. Mostrar falha de gravação com o caminho de destino.

## 3. Vistas reproduzíveis

Valores iniciais em metros para a [planta](cena.md). Para as três perspectivas, usar d=1 e janela X=[−0,8; 0,8], Y=[−0,6; 0,6]. Os números usam ponto decimal na tabela para facilitar a transcrição em C++.

| Vista | Eye | At | Up point | O que conferir |
|---|---|---|---|---|
| 1 ponto | (5.9, 1.8, 8.0) | (5.9, 1.8, 2.0) | (5.9, 2.8, 8.0) | Visada em −Z. Arestas em X e Y ficam paralelas no quadro. |
| 2 pontos | (11.4, 1.8, 7.8) | (6.0, 1.8, 3.2) | (11.4, 2.8, 7.8) | Visada diagonal horizontal. Arestas verticais ficam paralelas. |
| 3 pontos | (11.4, 2.9, 7.8) | (6.0, 0.8, 3.2) | (11.4, 3.9, 7.8) | Visada diagonal inclinada. As três famílias convergem. |
| Planta | (8.35, 13.0, 4.75) | (8.35, 0.2, 4.75) | (8.35, 13.0, 3.75) | Ortográfica, X=[−8; 8], Y=[−6; 6]. O corredor aparece à direita e a árvore embaixo. |

## 4. Atualização assíncrona e teste

Manter widgets e QPixmap na thread gráfica. Construir a cena uma vez e mantê-la viva até o término do worker. A cada mudança, guardar uma cópia dos parâmetros com um número de revisão crescente. Manter no máximo um render executando e o pedido mais recente pendente. Ao terminar, encaminhar o resultado à thread gráfica; publicar cor e IDs juntos apenas se a revisão ainda for atual. Se houver pedido mais recente, iniciar esse render. Ao fechar a janela, parar novos pedidos e aguardar a thread terminar antes de liberar a cena. Propagar erros de renderização de volta ao painel.

O teste inicial usa o simulador e verifica três pixels apresentados pela janela. Ao substituir o QLabel por um canvas próprio ou introduzir o worker, atualizar o teste para exercitar o novo widget durante seu ciclo normal de eventos. Estender para clique à esquerda, direita, fundo e margens; zoom em janela assimétrica; translação que preserva a orientação; cancelamento de um estado inválido; dois pedidos rápidos com descarte de quadro antigo; fechamento durante um render; PNG com dimensões e cores esperadas. Testes que gravam arquivos devem usar diretório temporário. A entrega passa em `make teste-ui` e pode ser demonstrada em `make ui-demo` sem a implementação das outras pessoas.

**Prompt para começar**

> Desenvolva a frente 3 em src/ui e tests/ui com Qt 6 Widgets. Comece por redimensionamento e pick no simulador. Depois implemente câmera, controles, presets, atualização assíncrona e exportação. Rode make teste-ui, preserve a ligação de make ui-demo e confira o roteiro de apresentação.
