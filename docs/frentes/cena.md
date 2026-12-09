# Frente 2 · Planta e modelagem do restaurante

Entregue `ru::criarRestaurante` em `src/cena/`. Trabalhe com o [croqui](../../referencia.jpeg), a [textura do tampo](../../assets/texturas/madeira.ppm) e os tipos do [contrato](../../include/ru/contrato_ru.hpp). Seu teste é `make teste-cena`. A cena pequena já fornecida é um exemplo de como relacionar ID, geometria, material e transformações.

## 1. Marcar a planta em metros

Use X para a direita e Z para baixo na imagem. Adote piso acabado em Y=0,20 m, face inferior em Y=0,10 m e pé-direito de 3 m. Reserve o retângulo X=1,0…12,4 e Z=1,0…8,5 ao salão. A tabela localiza os centros aproximados com base no quadrado de 1 m. Ajustes de acabamento preservam essas relações.

| Elemento | X, Z em metros | Forma e medida inicial |
|---|---|---|
| Mesa superior esquerda | 3,25; 3,05 | Tampo 1,00 × 2,30 m alongado em Z, superfície 0,75 m acima do piso |
| Mesa inferior esquerda | 3,15; 6,35 | Mesmo modelo, três cadeiras em cada lado longo |
| Mesa inferior central | 7,40; 6,45 | Mesmo modelo, seis cadeiras |
| Pilares | 5,25; 2,95 e 5,25; 6,25 | Cilindros verticais de raio 0,20 m, do piso ao pé-direito |
| Bufês | 8,80; 2,25 e 8,80; 3,60 | Dois balcões de aproximadamente 3,05 × 0,67 m alongados em X |
| Árvore | 10,30; 7,25 | Tronco e copa com até 2,1 m de altura e raio inferior próximo de 0,65 m |
| Cortina | X próximo de 12,4; Z de 5,6 a 6,4 | Vão na parede direita, tecido pendurado por um varão |
| Entrada | X de 12,4 a 15,7; Z de 1,0 a 2,0 | Corredor aberto para o salão, com porta verde no extremo direito |

Modele paredes em segmentos, reservando os vãos da cortina, da janela para a luz direcional e do corredor. Use piso de extensão finita e deixe o salão aberto por cima para a planta ortográfica. Para cada mesa, coloque cadeiras com assentos de cerca de 0,38 × 0,38 m, centros afastados aproximadamente 0,83 m do centro da mesa em X e deslocamentos −0,68, 0 e +0,68 m em Z. Oriente os encostos para fora da mesa.

## 2. Montar modelos reutilizáveis

Crie geradores privados de caixa triangulada, cadeira, mesa, bufê e árvore. Uma caixa com UVs pode usar quatro vértices distintos por face para que cada face tenha coordenadas próprias. Dê um ID estável a cada cadeira, mesa, pilar, bufê, cortina e árvore. Para as cubas e a concha que quiser identificar individualmente, registre nomes próprios. Cada ID retorna exatamente um nome, inclusive para objetos compostos.

Diferencie os alimentos das cubas por volume e cor, por exemplo arroz claro, feijão escuro e salada verde. Use inox com especular concentrada, concreto com especular baixa, tecido fosco e bolas natalinas brilhantes. No tecido, crie uma grade de vértices com pequenas ondulações ao longo da largura e dois triângulos por célula. Ative `duplaFace`. No tampo, leia o PPM P6 distribuído com o projeto e preencha `Cena::texturas` uma vez. Execute a aplicação na raiz e abra `assets/texturas/madeira.ppm` por caminho relativo. Em caso de falha, informe o caminho solicitado. Teste os valores lidos e a associação do tampo ao índice da textura.

Use as operações do contrato para que a demonstração seja inspecionável. Aplique escala seguida de translação nas caixas. Gire as cadeiras do lado oposto em torno de Y. No encosto, use `zy` para inclinar Z conforme a altura Y, antes de girar a cadeira. Incline a concha com `RotacaoArbitraria`, por exemplo em torno de (1,0,1) pelo ponto de apoio do cabo. No enfeite da copa, crie um braço e gere o outro por `Reflexao`, usando plano pelo centro do enfeite com normal oblíqua, por exemplo (1,0,1). Aplique depois a translação do conjunto para o mundo.

## 3. Iluminar e validar

Combine ambiente suave, luz pontual sobre as mesas, spot quente dirigido à copa e direcional incidindo por uma abertura. Para compor o spot, subtraia sua posição da posição-alvo. Comece com semiângulo de 20° convertido para radianos. A geometria visível da luminária deve deixar o caminho da fonte até a cena livre. Avalie se o inox tem contraste, se os veios aparecem e se a árvore se separa do fundo quando o motor estiver integrado.

Em `tests/cena/`, conte as instâncias e confira IDs únicos, referências válidas, faces com índices válidos, triângulos não degenerados, UVs completas em materiais texturizados e presença de cada tipo de transformação e de luz. Valide o primeiro octante independentemente do motor. Para malhas, componha as operações e examine cada vértice. Para superfícies curvas, transforme os oito cantos da caixa local que as contém e use o mínimo por eixo como limite conservador. Quando o limite encostar em zero, refine o limite ou reposicione a peça. Inclua casos do piso, da borda de uma bola e do enfeite refletido. Uma checagem que examina só os centros perde esses casos.

**Prompt para começar**

> Implemente a frente 2 em src/cena, assets e tests/cena. Use a tabela métrica e os tipos públicos. Comece por piso, mesas, cadeiras e testes de contagem. Depois modele os detalhes, aplique os materiais e as transformações demonstráveis e valide o primeiro octante. Rode make teste-cena e indique os objetos que a equipe deve mostrar na apresentação.
