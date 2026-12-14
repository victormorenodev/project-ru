# Frente 1 · Motor de ray casting

Para estudar a implementação, consulte o [roteiro de apresentação e simulado](revisao-motor.md).
Use `RU_DEMO_MOTOR=1 make teste-motor` para gerar as três projeções de uma cena didática em `saidas/` e medir o tempo de renderização.

Entregue `ru::renderizar` em `src/motor/`. Seu consumidor é a aplicação Qt, mas você pode concluir esta frente usando apenas `make teste-motor`. Comece lendo o [contrato](../../include/ru/contrato_ru.hpp) e as [convenções numéricas](../../PLANO.md). A cena do teste pode ser montada diretamente como um valor `ru::Cena`.

## 1. Primeiro pixel e câmera

Implemente vetores, produtos e a base da câmera no módulo. Defina `w = unit(eye − at)`, `u = unit((upPoint − eye) × w)`, `v = w × u`. Para a coluna i e a linha j de um quadro W × H, use o centro do pixel.

```text
x = xmin + (i + 0.5) * (xmax - xmin) / W
y = ymax - (j + 0.5) * (ymax - ymin) / H
p = eye + x*u + y*v
perspectiva    origem = eye       direção = unit(p - d*w - eye)
ortográfica    origem = p         direção = -w
oblíqua        origem = p         direção = unit(ax*u + ay*v + az*w)
```

Na oblíqua, `(ax, ay, az)` vem de `direcaoObliqua` com `az < 0`. Validar resolução positiva, `d > 0`, limites ordenados, câmera finita e vetores não degenerados; comunicar entrada inválida por `std::invalid_argument`. Começar com esfera em frente a uma câmera olhando para −Z e um quadro com dimensões ímpares. O pixel central deve atingir a esfera. Renderizar uma segunda esfera mais próxima para conferir a escolha do menor t positivo.

## 2. Superfícies e transformações

- Na esfera, resolver a quadrática e considerar as duas raízes, inclusive quando a origem está dentro. No cilindro local, usar `x² + z² = r²` e limitar Y a [0,h]. Para o cone local, usar `x² + z² = (r/h)²(h−y)²`, com ápice em Y=h. Testar os discos das tampas separadamente. Tratar raio paralelo ao eixo, equação linear degenerada e normal no ápice sem gerar NaN.
- Para cada triângulo, obter t e baricêntricas; guardar face vencedora, normal e UV interpolada. Para tecido de dupla face, aceitar ambos os lados e orientar a normal para o observador no sombreamento. Processar a reflexão de uma malha de face única com coerência entre orientação e culling.
- Compor `M`, sua inversa e a inversa transposta da parte linear uma vez por peça antes do laço de pixels. No espaço local, transformar a origem como ponto e a direção como vetor. Manter o comprimento da direção local resultante para que t continue comparável entre peças com escalas diferentes. Voltar a normal ao mundo e normalizá-la.
- Para rotação arbitrária, usar `q = (cos(θ/2), unit(eixo)·sin(θ/2))`; girar o deslocamento em relação ao pivô por `q·(0,v)·conj(q)` ou pela matriz derivada desse quatérnio. Para o espelho, `p' = p − 2·dot(p−p0,n)·n`, com n unitária. Para o cisalhamento, `x' = x + xy*y + xz*z`, e analogamente para Y e Z a partir das coordenadas originais. Rejeitar matrizes singulares.

## 3. Material, textura e sombra

Para cada luz habilitada, calcular L do ponto atingido para a luz e V contrário ao raio primário. Acumular ambiente uma vez e depois difusa e especular de Phong quando N·L > 0 e a fonte estiver visível. Usar intensidade RGB constante por fonte como nas tarefas. No spot, comparar a direção fonte→acerto com o eixo normalizado e com `cos(semiangulo)`. Na direcional, L é o oposto da direção de propagação.

Deslocar a origem do raio de sombra por uma pequena margem em metros para evitar auto-interseção. Com raios mundiais unitários, limitar t à distância até a pontual ou o spot. Para a direcional, testar até o infinito. O ID do pixel vem do acerto primário. Uma textura de dois por dois pixels com quatro cores conhecidas permite testar a orientação V, a repetição e a interpolação de UV sem carregar arquivos.

## 4. Desempenho e entrega

Começar pela imagem correta e medir o custo a 800 × 600. Usar caixas de mundo por peça e processar blocos de linhas em threads com partes exclusivas dos buffers. Preparar geometria, normais e limites antes das threads. Registrar o tempo de um quadro na máquina da apresentação. Para comparar as versões, repetir com a mesma câmera e verificar igualdade dos IDs e das cores. Manter o motor sem estado global mutável.

Ampliar `tests/motor/` com um caso para cada primitiva, tampas, objeto atrás do olho, peça escalada, pivô fixo do quatérnio, ponto sobre o plano de reflexão e normal perpendicular às tangentes após cisalhamento. Testar um anteparo antes e depois da fonte, spot por dentro e por fora, zoom com Eye fixo e janela assimétrica. A frente termina quando os casos passam em `make teste-motor` e a miniatura conhecida tem a cor e o ID esperados no pixel escolhido.

**Prompt para começar**

> Implemente a frente 1 em src/motor e tests/motor seguindo este guia e o contrato. Comece com câmera, esfera e um teste de oclusão. Depois complete as primitivas, transformações, materiais, luzes, projeções e sombras. Rode make teste-motor a cada marco e relate quais casos numéricos comprovam o resultado.
