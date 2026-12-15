#pragma once

// Geradores privados da frente 2. Não fazem parte do contrato público.

#include "ru/contrato_ru.hpp"

#include <string>

namespace ru::modelagem {

// Cubo unitário centrado na origem, com quatro vértices por face para que cada
// face tenha UVs próprias. `repeticoesUV` diz quantas vezes a textura se repete
// ao longo de cada eixo local (use as dimensões em metros para 1 repetição/m).
Malha caixa(Vec3 repeticoesUV = {1, 1, 1});

// Tecido no plano XY local: largura em +X, altura em +Y a partir de y = 0,
// ondulações em Z ao longo da largura e dois triângulos por célula. Dupla face.
Malha tecido(double largura, double altura, int colunas, int linhas, int dobras,
             double amplitude);

// Lê um PPM binário (P6, maxval 255). Lança std::runtime_error citando o caminho.
Textura lerPPM(const std::string& caminho);

} // namespace ru::modelagem
