#include "ru/contrato_ru.hpp"

#include <algorithm>
#include <iostream>

int main()
{
    const auto cena = ru::criarRestaurante();
    const auto quadro = ru::renderizar(cena, {}, {80, 60});
    if (cena.pecas.empty() || quadro.largura != 80 || quadro.altura != 60 ||
        quadro.ids.size() != 4800 || quadro.pixels.size() != quadro.ids.size()) return 1;
    for (auto id : quadro.ids) {
        if (id != ru::fundo && std::none_of(cena.objetos.begin(), cena.objetos.end(),
            [id](const ru::Objeto& o) { return o.id == id; })) return 1;
    }
    std::cout << "Integração: cena real e quadro compatíveis\n";
}
