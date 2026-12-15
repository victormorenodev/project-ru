#pragma once

// Matemática de transformação usada só pelo teste da cena, independente do motor.
// Segue o contrato: operações na ordem da lista, vetores-coluna, mão direita,
// e cisalhamento com o primeiro índice como eixo alterado (zy: z' = z + zy·y).

#include "ru/contrato_ru.hpp"

#include <vector>

namespace teste {

ru::Vec3 soma(ru::Vec3 a, ru::Vec3 b);
ru::Vec3 diferenca(ru::Vec3 a, ru::Vec3 b);
ru::Vec3 vezes(ru::Vec3 a, double k);
double escalar(ru::Vec3 a, ru::Vec3 b);
ru::Vec3 vetorial(ru::Vec3 a, ru::Vec3 b);
double norma(ru::Vec3 a);

ru::Vec3 aplicar(const ru::Transformacao& op, ru::Vec3 p);
ru::Vec3 aplicar(const std::vector<ru::Transformacao>& ops, ru::Vec3 p);

// Pontos que limitam a peça no espaço local: todos os vértices de uma malha ou
// os oito cantos da caixa envolvente de uma primitiva curva.
std::vector<ru::Vec3> pontosLimitantes(const ru::Geometria& g);

struct Limites { ru::Vec3 minimo, maximo; };
// Limite conservador no mundo: como as operações são afins, a imagem dos pontos
// limitantes contém a imagem da peça, e o mínimo por eixo é um limite inferior.
Limites limitesNoMundo(const ru::Peca& peca);
ru::Vec3 centro(const Limites& l);

} // namespace teste
