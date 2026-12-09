#include "ru/contrato_ru.hpp"

#include <iostream>
#include <set>

int main()
{
    const auto cena = ru::criarRestaurante();
    if (cena.pecas.empty()) return 1;
    std::set<ru::IdObjeto> ids;
    for (const auto& obj : cena.objetos) {
        if (obj.id == ru::fundo || obj.nome.empty() || !ids.insert(obj.id).second) return 1;
    }
    for (const auto& peca : cena.pecas) {
        if (!ids.count(peca.objeto) || peca.material >= cena.materiais.size()) return 1;
    }
    for (const auto& material : cena.materiais) {
        if (material.textura && *material.textura >= cena.texturas.size()) return 1;
    }
    std::cout << "Cena: IDs e referências OK\n";
}
