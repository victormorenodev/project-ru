#include "ru/contrato_ru.hpp"

namespace ru {

Cena criarRestaurante()
{
    // Base da frente 2: uma instância visível para integração do primeiro raio.
    Cena cena;
    cena.ambiente = {0.2, 0.2, 0.2};
    cena.luzes.push_back({Pontual{{6, 4, 5}}, {0.9, 0.9, 0.9}});
    cena.materiais.push_back({"Vermelho natalino", {0.3, 0.03, 0.02},
                              {0.8, 0.08, 0.04}, {0.6, 0.6, 0.6}, 32, std::nullopt});
    cena.objetos.push_back({1, "Bola de Natal"});
    cena.pecas.push_back({1, 0, Esfera{0.15}, {Translacao{{5.0, 1.3, 3.2}}}});
    return cena;
}

} // namespace ru
