#include "geometria.hpp"
#include "ru/contrato_ru.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

// Teste da frente 2: valida a cena sem o motor e sem janela.

namespace {

using ru::Vec3;
using teste::Limites;

int falhas = 0;

void verificar(bool condicao, const std::string& mensagem)
{
    if (!condicao) {
        ++falhas;
        std::cerr << "FALHA: " << mensagem << '\n';
    }
}

bool perto(double a, double b, double tolerancia) { return std::abs(a - b) <= tolerancia; }

bool comeca(const std::string& texto, const std::string& prefixo)
{
    return texto.rfind(prefixo, 0) == 0;
}

std::string texto(Vec3 v)
{
    return "(" + std::to_string(v.x) + ", " + std::to_string(v.y) + ", " + std::to_string(v.z) + ")";
}

template <typename T>
bool contem(const std::vector<ru::Transformacao>& ops)
{
    for (const auto& op : ops)
        if (std::holds_alternative<T>(op)) return true;
    return false;
}

struct Indice {
    std::map<ru::IdObjeto, std::string> nomes;
    std::map<ru::IdObjeto, std::vector<const ru::Peca*>> pecas;

    explicit Indice(const ru::Cena& cena)
    {
        for (const auto& o : cena.objetos) nomes[o.id] = o.nome;
        for (const auto& p : cena.pecas) pecas[p.objeto].push_back(&p);
    }
    std::vector<ru::IdObjeto> comPrefixo(const std::string& prefixo) const
    {
        std::vector<ru::IdObjeto> ids;
        for (const auto& [id, nome] : nomes)
            if (comeca(nome, prefixo)) ids.push_back(id);
        return ids;
    }
    ru::IdObjeto unico(const std::string& nome) const
    {
        for (const auto& [id, n] : nomes)
            if (n == nome) return id;
        return ru::fundo;
    }
    // Limites do conjunto das peças de um objeto que passam no filtro.
    template <typename Filtro>
    Limites limites(ru::IdObjeto id, Filtro filtro) const
    {
        Limites total{{1e9, 1e9, 1e9}, {-1e9, -1e9, -1e9}};
        auto it = pecas.find(id);
        if (it == pecas.end()) return total;
        for (const auto* p : it->second) {
            if (!filtro(*p)) continue;
            const auto l = teste::limitesNoMundo(*p);
            total.minimo = {std::min(total.minimo.x, l.minimo.x), std::min(total.minimo.y, l.minimo.y),
                            std::min(total.minimo.z, l.minimo.z)};
            total.maximo = {std::max(total.maximo.x, l.maximo.x), std::max(total.maximo.y, l.maximo.y),
                            std::max(total.maximo.z, l.maximo.z)};
        }
        return total;
    }
    Limites limites(ru::IdObjeto id) const
    {
        return limites(id, [](const ru::Peca&) { return true; });
    }
};

// ------------------------------------------------------------------ IDs e referências

void testarReferencias(const ru::Cena& cena, const Indice& indice)
{
    verificar(!cena.pecas.empty(), "a cena não tem peças");
    std::set<ru::IdObjeto> ids;
    for (const auto& obj : cena.objetos) {
        verificar(obj.id != ru::fundo, "objeto com ID de fundo: " + obj.nome);
        verificar(!obj.nome.empty(), "objeto sem nome, ID " + std::to_string(obj.id));
        verificar(ids.insert(obj.id).second, "ID repetido: " + std::to_string(obj.id));
        verificar(indice.pecas.count(obj.id) == 1, "objeto sem peças: " + obj.nome);
    }
    std::set<std::string> nomes;
    for (const auto& obj : cena.objetos)
        verificar(nomes.insert(obj.nome).second, "nome repetido: " + obj.nome);
    for (const auto& peca : cena.pecas) {
        verificar(ids.count(peca.objeto) == 1, "peça com objeto inexistente");
        verificar(peca.material < cena.materiais.size(), "peça com material inexistente");
    }
    for (const auto& material : cena.materiais)
        verificar(!material.textura || *material.textura < cena.texturas.size(),
                  "material com textura inexistente: " + material.nome);
}

void testarContagens(const Indice& indice)
{
    const std::pair<const char*, std::size_t> esperado[] = {
        {"Cadeira ", 18}, {"Mesa ", 3},  {"Pilar ", 2},  {"Bufê ", 2},
        {"Cuba de ", 6},  {"Concha", 1}, {"Árvore", 1}, {"Enfeite", 1},
        {"Cortina", 1},   {"Piso", 1},   {"Paredes", 1}, {"Porta", 1},
    };
    for (const auto& [prefixo, quantidade] : esperado)
        verificar(indice.comPrefixo(prefixo).size() == quantidade,
                  std::string("quantidade de '") + prefixo + "' = " +
                      std::to_string(indice.comPrefixo(prefixo).size()) + ", esperado " +
                      std::to_string(quantidade));
}

// ------------------------------------------------------------------ malhas, UVs e textura

void testarMalhas(const ru::Cena& cena)
{
    std::size_t caixas = 0;
    for (const auto& peca : cena.pecas) {
        const auto& material = cena.materiais[peca.material];
        const auto* malha = std::get_if<ru::Malha>(&peca.geometria);
        if (material.textura) {
            verificar(malha && malha->uvs.size() == malha->vertices.size(),
                      "material texturizado sem UVs completas: " + material.nome);
        }
        if (!malha) continue;
        verificar(malha->uvs.empty() || malha->uvs.size() == malha->vertices.size(),
                  "malha com UVs parciais");
        for (const auto& f : malha->faces) {
            const bool valida = f[0] < malha->vertices.size() && f[1] < malha->vertices.size() &&
                                f[2] < malha->vertices.size();
            verificar(valida, "face com índice fora da malha");
            if (!valida) continue;
            const Vec3 a = malha->vertices[f[0]], b = malha->vertices[f[1]], c = malha->vertices[f[2]];
            const Vec3 n = teste::vetorial(teste::diferenca(b, a), teste::diferenca(c, a));
            verificar(teste::norma(n) > 1e-9, "triângulo degenerado");
            // Caixas convexas centradas na origem: a normal deve apontar para fora.
            if (malha->vertices.size() == 24 && malha->faces.size() == 12) {
                const Vec3 centroide = teste::vezes(teste::soma(teste::soma(a, b), c), 1.0 / 3);
                verificar(teste::escalar(n, centroide) > 0, "face de caixa voltada para dentro");
            }
        }
        if (malha->vertices.size() == 24 && malha->faces.size() == 12) ++caixas;
    }
    verificar(caixas > 0, "nenhuma caixa triangulada encontrada");
}

void testarTextura(const ru::Cena& cena, const Indice& indice)
{
    verificar(cena.texturas.size() == 1, "a madeira deve ser carregada exatamente uma vez");
    if (cena.texturas.empty()) return;
    const auto& t = cena.texturas[0];
    verificar(t.largura == 512 && t.altura == 512, "dimensões da madeira diferentes de 512 × 512");
    verificar(t.pixels.size() == static_cast<std::size_t>(t.largura) * t.altura,
              "quantidade de pixels incoerente com as dimensões");

    // Leitura independente do arquivo para conferir os valores carregados.
    std::ifstream arquivo("assets/texturas/madeira.ppm", std::ios::binary);
    std::string magico;
    int w = 0, h = 0, maximo = 0;
    arquivo >> magico >> w >> h >> maximo;
    arquivo.get();
    std::vector<unsigned char> bytes(static_cast<std::size_t>(w) * h * 3);
    arquivo.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    verificar(arquivo && magico == "P6" && w == t.largura && h == t.altura,
              "leitura independente de assets/texturas/madeira.ppm falhou");
    if (arquivo && w == t.largura && h == t.altura) {
        for (std::size_t i : {std::size_t{0}, t.pixels.size() / 2 + 37, t.pixels.size() - 1}) {
            const auto p = t.pixels[i];
            verificar(p.r == bytes[3 * i] && p.g == bytes[3 * i + 1] && p.b == bytes[3 * i + 2],
                      "pixel " + std::to_string(i) + " da madeira difere do arquivo");
        }
    }

    // Cada mesa tem um tampo de material associado à textura 0.
    for (auto id : indice.comPrefixo("Mesa ")) {
        bool temTampo = false;
        for (const auto* p : indice.pecas.at(id))
            temTampo = temTampo || cena.materiais[p->material].textura == std::optional<std::size_t>{0};
        verificar(temTampo, "mesa sem tampo texturizado: " + indice.nomes.at(id));
    }
}

// ------------------------------------------------------------------ transformações e luzes

void testarTransformacoes(const ru::Cena& cena, const Indice& indice)
{
    std::set<std::size_t> tipos;
    for (const auto& p : cena.pecas)
        for (const auto& op : p.operacoes) tipos.insert(op.index());
    verificar(tipos.size() == std::variant_size_v<ru::Transformacao>,
              "nem todo tipo de transformação aparece na cena");

    // Encosto: cisalhamento zy antes do giro da cadeira em Y.
    for (auto id : indice.comPrefixo("Cadeira ")) {
        bool encosto = false;
        for (const auto* p : indice.pecas.at(id)) {
            const auto& ops = p->operacoes;
            for (std::size_t i = 0; i < ops.size(); ++i) {
                const auto* c = std::get_if<ru::Cisalhamento>(&ops[i]);
                if (!c || c->zy == 0) continue;
                for (std::size_t j = i + 1; j < ops.size(); ++j) {
                    const auto* r = std::get_if<ru::Rotacao>(&ops[j]);
                    encosto = encosto || (r && r->eixo == ru::Eixo::Y);
                }
            }
        }
        verificar(encosto, "cadeira sem encosto cisalhado antes do giro: " + indice.nomes.at(id));
    }

    // Concha: rotação arbitrária em torno de (1,0,1) mantém o pivô fixo.
    const auto concha = indice.unico("Concha de servir");
    bool quaternio = false;
    if (indice.pecas.count(concha))
        for (const auto* p : indice.pecas.at(concha))
            for (const auto& op : p->operacoes)
                if (const auto* r = std::get_if<ru::RotacaoArbitraria>(&op)) {
                    quaternio = r->radianos != 0 && perto(r->eixo.x, r->eixo.z, 1e-12) && r->eixo.y == 0;
                    const Vec3 fixo = teste::aplicar(op, r->pivo);
                    verificar(teste::norma(teste::diferenca(fixo, r->pivo)) < 1e-12,
                              "a rotação da concha move o pivô");
                }
    verificar(quaternio, "concha sem rotação arbitrária em torno de (1,0,1)");

    // Enfeite: estrela de 5 pontas onde as pontas direitas são o espelho das esquerdas
    // no plano oblíquo (normal (1,0,1)) do mundo.
    const auto enfeite = indice.unico("Enfeite da copa");
    std::vector<const ru::Peca*> pontasOriginais;
    std::vector<const ru::Peca*> pontasRefletidas;
    if (indice.pecas.count(enfeite)) {
        for (const auto* p : indice.pecas.at(enfeite)) {
            if (!std::holds_alternative<ru::Cone>(p->geometria)) continue;
            if (contem<ru::Reflexao>(p->operacoes)) {
                pontasRefletidas.push_back(p);
            } else if (p->operacoes.size() > 2) {
                pontasOriginais.push_back(p);
            }
        }
    }

    verificar(pontasOriginais.size() == 2 && pontasRefletidas.size() == 2,
              "estrela deve ter 2 pares de pontas original/refletida");

    for (std::size_t i = 0; i < pontasOriginais.size() && i < pontasRefletidas.size(); ++i) {
        const auto* orig = pontasOriginais[i];
        const auto* refl = pontasRefletidas[i];
        const auto* plano = std::get_if<ru::Reflexao>(&refl->operacoes[3]);
        const auto* final = std::get_if<ru::Translacao>(&refl->operacoes.back());
        verificar(plano && final, "ordem da ponta refletida deve ser [T, R, R, Reflexão, T]");
        verificar(plano && plano->normal.x != 0 && plano->normal.z != 0,
                  "plano do enfeite não é oblíquo");
        if (plano && final) {
            const ru::Reflexao noMundo{teste::soma(plano->ponto, final->delta), plano->normal};
            const Vec3 apiceOrig = teste::aplicar(orig->operacoes, {0.0, 0.145, 0.0});
            const Vec3 apiceRefl = teste::aplicar(refl->operacoes, {0.0, 0.145, 0.0});
            const double erro = teste::norma(teste::diferenca(teste::aplicar(noMundo, apiceOrig), apiceRefl));
            const double dist = teste::norma(teste::diferenca(apiceOrig, apiceRefl));
            verificar(erro < 1e-9, "ponta refletida não é espelho da original");
            verificar(dist > 0.05, "as pontas da estrela coincidem");
        }
    }
}

void testarLuzes(const ru::Cena& cena)
{
    verificar(cena.ambiente.x > 0 && cena.ambiente.y > 0 && cena.ambiente.z > 0, "sem luz ambiente");
    std::set<std::size_t> tipos;
    for (const auto& luz : cena.luzes) tipos.insert(luz.fonte.index());
    verificar(tipos.size() == 3, "faltam luzes pontual, spot ou direcional");

    for (const auto& luz : cena.luzes) {
        if (const auto* s = std::get_if<ru::Spot>(&luz.fonte)) {
            verificar(perto(s->semiangulo, 20 * 3.14159265358979323846 / 180, 1e-9),
                      "semiângulo do spot diferente de 20°");
            // O eixo do spot passa pela copa da árvore.
            const Vec3 copa{10.30, 1.35, 7.25};
            const Vec3 d = teste::vezes(s->direcao, 1 / teste::norma(s->direcao));
            const Vec3 ate = teste::diferenca(copa, s->posicao);
            const double t = teste::escalar(ate, d);
            const double distancia = teste::norma(teste::diferenca(ate, teste::vezes(d, t)));
            verificar(t > 0 && distancia < 0.05, "spot não aponta para a copa");
        }
        if (const auto* d = std::get_if<ru::Direcional>(&luz.fonte))
            verificar(d->direcao.y < 0, "direcional deve descer em direção à cena");
    }
}

// Nenhuma fonte pontual ou spot fica dentro de uma peça.
void testarCaminhoDasLuzes(const ru::Cena& cena)
{
    for (const auto& luz : cena.luzes) {
        Vec3 p{};
        if (const auto* l = std::get_if<ru::Pontual>(&luz.fonte)) p = l->posicao;
        else if (const auto* s = std::get_if<ru::Spot>(&luz.fonte)) p = s->posicao;
        else continue;
        for (const auto& peca : cena.pecas) {
            const auto l = teste::limitesNoMundo(peca);
            const bool dentro = p.x > l.minimo.x && p.x < l.maximo.x && p.y > l.minimo.y &&
                                p.y < l.maximo.y && p.z > l.minimo.z && p.z < l.maximo.z;
            verificar(!dentro, "fonte de luz dentro de uma peça em " + texto(p));
        }
    }
}

// ------------------------------------------------------------------ planta

void testarPlanta(const Indice& indice)
{
    const double tol = 0.03;
    auto conferirCentro = [&](const std::string& nome, double x, double z) {
        const auto id = indice.unico(nome);
        verificar(id != ru::fundo, "objeto ausente: " + nome);
        if (id == ru::fundo) return;
        const Vec3 c = teste::centro(indice.limites(id));
        verificar(perto(c.x, x, tol) && perto(c.z, z, tol),
                  nome + " fora do croqui: centro " + texto(c));
    };
    conferirCentro("Mesa superior esquerda", 3.25, 3.05);
    conferirCentro("Mesa inferior esquerda", 3.15, 6.35);
    conferirCentro("Mesa inferior central", 7.40, 6.45);
    conferirCentro("Pilar superior", 5.25, 2.95);
    conferirCentro("Pilar inferior", 5.25, 6.25);
    conferirCentro("Bufê superior", 8.80, 2.25);
    conferirCentro("Bufê inferior", 8.80, 3.60);

    for (const char* nome : {"Bufê superior", "Bufê inferior"}) {
        const auto l = indice.limites(indice.unico(nome));
        const double dx = l.maximo.x - l.minimo.x, dz = l.maximo.z - l.minimo.z;
        verificar(perto(dx, 3.05, 0.1) && perto(dz, 0.67, 0.1), std::string(nome) + " com medidas fora do croqui");
    }
    for (const char* nome : {"Pilar superior", "Pilar inferior"}) {
        const auto l = indice.limites(indice.unico(nome));
        verificar(perto(l.minimo.y, 0.20, 1e-9) && perto(l.maximo.y, 3.20, 1e-9),
                  std::string(nome) + " deve ir do piso ao pé-direito");
    }

    const auto arvore = indice.limites(indice.unico("Árvore de Natal"));
    const Vec3 ca = teste::centro(arvore);
    verificar(perto(ca.x, 10.30, 0.05) && perto(ca.z, 7.25, 0.05), "árvore fora do croqui");
    verificar(arvore.maximo.y - 0.20 <= 2.1, "árvore mais alta que 2,1 m");

    const auto cortina = indice.limites(indice.unico("Cortina"));
    verificar(cortina.minimo.x > 12.2 && cortina.maximo.x < 12.4 && cortina.minimo.z > 5.5 &&
                  cortina.maximo.z < 6.5,
              "cortina fora do vão da parede direita");
    const auto porta = indice.limites(indice.unico("Porta de entrada"));
    verificar(porta.maximo.x >= 15.7 && porta.minimo.x > 15.5 && porta.minimo.z >= 1.0 - 1e-9 &&
                  porta.maximo.z <= 2.0 + 1e-9,
              "porta fora do extremo do corredor");

    // Cadeiras: 6 por mesa, a ±0,83 m em X e −0,68, 0, +0,68 m em Z, encosto para fora.
    const std::vector<Vec3> mesas{{3.25, 0, 3.05}, {3.15, 0, 6.35}, {7.40, 0, 6.45}};
    std::vector<int> porMesa(mesas.size(), 0);
    for (auto id : indice.comPrefixo("Cadeira ")) {
        const auto semEncosto = [](const ru::Peca& p) { return !contem<ru::Cisalhamento>(p.operacoes); };
        const auto soEncosto = [](const ru::Peca& p) { return contem<ru::Cisalhamento>(p.operacoes); };
        const Vec3 c = teste::centro(indice.limites(id, semEncosto));
        const Vec3 e = teste::centro(indice.limites(id, soEncosto));
        const auto horizontal = [&c](Vec3 m) { return std::hypot(c.x - m.x, c.z - m.z); };
        std::size_t melhor = 0;
        for (std::size_t i = 1; i < mesas.size(); ++i)
            if (horizontal(mesas[i]) < horizontal(mesas[melhor])) melhor = i;
        const Vec3 m = mesas[melhor];
        const double dx = c.x - m.x, dz = c.z - m.z;
        const bool posicao = perto(std::abs(dx), 0.83, tol) &&
                             (perto(dz, -0.68, tol) || perto(dz, 0, tol) || perto(dz, 0.68, tol));
        verificar(posicao, indice.nomes.at(id) + " fora da posição: " + texto(c));
        verificar(std::abs(e.x - m.x) > std::abs(dx) + 0.1,
                  indice.nomes.at(id) + " com encosto voltado para a mesa");
        ++porMesa[melhor];
    }
    for (std::size_t i = 0; i < porMesa.size(); ++i)
        verificar(porMesa[i] == 6, "mesa " + std::to_string(i + 1) + " com " + std::to_string(porMesa[i]) + " cadeiras");
}

// ------------------------------------------------------------------ primeiro octante

// Exemplos sintéticos: o validador por pontos limitantes pega casos que uma
// checagem só pelos centros deixaria passar.
void testarValidadorOctante()
{
    const ru::Peca bolaBaixa{1, 0, ru::Esfera{0.15}, {ru::Translacao{{1, 0.10, 1}}}};
    verificar(teste::limitesNoMundo(bolaBaixa).minimo.y < 0, "validador não percebe a borda da bola");

    const ru::Peca bracoRefletido{1, 0, ru::Cilindro{0.02, 0.5},
                                  {ru::Rotacao{ru::Eixo::Z, -1.2},
                                   ru::Reflexao{{0, 0, 0}, {1, 0, 1}},
                                   ru::Translacao{{0.3, 1, 0.3}}}};
    verificar(teste::limitesNoMundo(bracoRefletido).minimo.z < 0,
              "validador não percebe o braço refletido para fora do octante");
}

Vec3 testarOctante(const ru::Cena& cena, const Indice& indice)
{
    Vec3 global{1e9, 1e9, 1e9};
    for (const auto& peca : cena.pecas) {
        const auto l = teste::limitesNoMundo(peca);
        global = {std::min(global.x, l.minimo.x), std::min(global.y, l.minimo.y),
                  std::min(global.z, l.minimo.z)};
        verificar(l.minimo.x > 0 && l.minimo.y > 0 && l.minimo.z > 0,
                  "peça de '" + indice.nomes.at(peca.objeto) + "' fora do primeiro octante: mínimo " +
                      texto(l.minimo));
    }
    // Casos explícitos do guia: face inferior do piso, borda de uma bola, enfeite refletido.
    const auto piso = indice.limites(indice.unico("Piso"));
    verificar(perto(piso.minimo.y, 0.10, 1e-9), "face inferior do piso deveria estar em Y = 0,10");
    for (const auto* p : indice.pecas.at(indice.unico("Árvore de Natal")))
        if (const auto* e = std::get_if<ru::Esfera>(&p->geometria)) {
            const Vec3 centro = teste::aplicar(p->operacoes, {0, 0, 0});
            verificar(teste::limitesNoMundo(*p).minimo.y <= centro.y - e->raio + 1e-12,
                      "limite da bola deve alcançar a borda, não o centro");
        }
    for (const auto* p : indice.pecas.at(indice.unico("Enfeite da copa"))) {
        const auto l = teste::limitesNoMundo(*p);
        verificar(l.minimo.x > 0 && l.minimo.y > 0 && l.minimo.z > 0, "enfeite refletido fora do octante");
    }
    return global;
}

} // namespace

int main()
{
    ru::Cena cena;
    try {
        cena = ru::criarRestaurante();
    } catch (const std::exception& e) {
        std::cerr << "FALHA ao criar a cena: " << e.what() << '\n';
        return 1;
    }
    const Indice indice(cena);

    testarReferencias(cena, indice);
    if (falhas) return 1;  // os testes seguintes assumem referências válidas
    testarContagens(indice);
    testarMalhas(cena);
    testarTextura(cena, indice);
    testarTransformacoes(cena, indice);
    testarLuzes(cena);
    testarCaminhoDasLuzes(cena);
    testarPlanta(indice);
    testarValidadorOctante();
    const Vec3 minimo = testarOctante(cena, indice);

    if (falhas) {
        std::cerr << falhas << " verificação(ões) falharam\n";
        return 1;
    }
    std::cout << "Cena: " << cena.objetos.size() << " objetos, " << cena.pecas.size() << " peças, "
              << cena.materiais.size() << " materiais, " << cena.luzes.size() << " luzes\n"
              << "Cena: mínimos no mundo X=" << minimo.x << " Y=" << minimo.y << " Z=" << minimo.z
              << " (primeiro octante estrito)\n"
              << "Cena: IDs, malhas, textura, transformações, luzes e planta OK\n";
}
