#include "modelos.hpp"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

// Frente 2 · Planta e modelagem do RU de Natal.
//
// Mundo em metros, X para a direita e Z para baixo na planta (referencia.jpeg),
// Y é a altura. Piso acabado em Y = 0,20, face inferior em Y = 0,10, pé-direito
// de 3 m. O salão ocupa X = 1,0…12,4 e Z = 1,0…8,5; as paredes ficam do lado de
// fora desse retângulo, com 0,15 m de espessura. A entrada é o corredor em
// X = 12,4…15,7, Z = 1,0…2,0, com a porta verde no extremo direito.

namespace ru {
namespace {

using modelagem::caixa;

constexpr double pi = 3.14159265358979323846;
constexpr double baseLaje = 0.10;
constexpr double piso = 0.20;
constexpr double peDireito = 3.0;
constexpr double topo = piso + peDireito;
constexpr double espParede = 0.15;
constexpr const char* caminhoMadeira = "assets/texturas/madeira.ppm";

Vec3 mais(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 menos(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
double graus(double g) { return g * pi / 180; }

struct Materiais {
    std::size_t concreto, parede, pilar, madeiraTampo, madeiraCadeira, inox, laminado,
        tecido, porta, vermelho, dourado, copa, tronco, arroz, feijao, salada, macarrao,
        frango, farofa;
};

// Acumula objetos, peças e materiais e distribui IDs estáveis em ordem de criação.
class Construtor {
public:
    explicit Construtor(Cena& cena) : cena_(cena) {}

    IdObjeto objeto(std::string nome)
    {
        const IdObjeto id = proximo_++;
        cena_.objetos.push_back({id, std::move(nome)});
        return id;
    }

    void peca(IdObjeto id, std::size_t material, Geometria geometria,
              std::vector<Transformacao> operacoes)
    {
        cena_.pecas.push_back({id, material, std::move(geometria), std::move(operacoes)});
    }

    std::size_t material(Material m)
    {
        cena_.materiais.push_back(std::move(m));
        return cena_.materiais.size() - 1;
    }

    // Caixa alinhada aos eixos dada pelos cantos mínimo e máximo no mundo:
    // escala seguida de translação.
    void bloco(IdObjeto id, std::size_t material, Vec3 minimo, Vec3 maximo)
    {
        const Vec3 tamanho = menos(maximo, minimo);
        const Vec3 centro{(minimo.x + maximo.x) / 2, (minimo.y + maximo.y) / 2,
                          (minimo.z + maximo.z) / 2};
        peca(id, material, caixa(tamanho), {Escala{tamanho}, Translacao{centro}});
    }

private:
    Cena& cena_;
    IdObjeto proximo_{1};
};

Material phong(std::string nome, Vec3 ka, Vec3 kd, Vec3 ke, double brilho,
               std::optional<std::size_t> textura = std::nullopt)
{
    return {std::move(nome), ka, kd, ke, brilho, textura};
}

Vec3 cinza(double v) { return {v, v, v}; }

Materiais criarMateriais(Construtor& b, std::size_t texturaMadeira)
{
    Materiais m{};
    m.concreto = b.material(phong("Concreto do piso", cinza(0.18), {0.50, 0.50, 0.48},
                                  cinza(0.05), 6));
    m.parede = b.material(phong("Reboco claro", {0.22, 0.21, 0.19}, {0.78, 0.75, 0.68},
                                cinza(0.03), 4));
    m.pilar = b.material(phong("Concreto aparente", cinza(0.17), {0.60, 0.60, 0.58},
                               cinza(0.04), 4));
    // A textura modula ambiente e difusa, por isso kd fica próximo do branco.
    m.madeiraTampo = b.material(phong("Madeira do tampo", cinza(0.25), cinza(0.90),
                                      cinza(0.15), 24, texturaMadeira));
    m.madeiraCadeira = b.material(phong("Madeira escura", {0.12, 0.07, 0.04},
                                        {0.45, 0.27, 0.15}, cinza(0.10), 16));
    m.inox = b.material(phong("Inox escovado", {0.12, 0.12, 0.13}, {0.30, 0.31, 0.33},
                              cinza(0.90), 120));
    m.laminado = b.material(phong("Laminado verde do balcão", {0.06, 0.11, 0.09},
                                  {0.22, 0.40, 0.31}, cinza(0.20), 30));
    m.tecido = b.material(phong("Tecido vermelho", {0.15, 0.02, 0.03}, {0.60, 0.07, 0.09},
                                cinza(0.02), 2));
    m.porta = b.material(phong("Porta verde", {0.03, 0.12, 0.05}, {0.10, 0.50, 0.20},
                               cinza(0.20), 20));
    m.vermelho = b.material(phong("Vermelho natalino", {0.30, 0.03, 0.02},
                                  {0.80, 0.08, 0.04}, cinza(0.80), 80));
    m.dourado = b.material(phong("Dourado", {0.20, 0.15, 0.04}, {0.75, 0.55, 0.15},
                                 {0.90, 0.80, 0.50}, 90));
    m.copa = b.material(phong("Folhagem", {0.02, 0.10, 0.04}, {0.08, 0.42, 0.15},
                              cinza(0.05), 8));
    m.tronco = b.material(phong("Tronco", {0.10, 0.06, 0.03}, {0.38, 0.22, 0.10},
                                cinza(0.02), 4));
    m.arroz = b.material(phong("Arroz", {0.24, 0.24, 0.22}, {0.93, 0.92, 0.86},
                               cinza(0.08), 6));
    m.feijao = b.material(phong("Feijão", {0.06, 0.03, 0.02}, {0.24, 0.12, 0.07},
                                cinza(0.15), 20));
    m.salada = b.material(phong("Salada", {0.05, 0.14, 0.03}, {0.25, 0.68, 0.15},
                                cinza(0.10), 10));
    m.macarrao = b.material(phong("Macarrão", {0.22, 0.18, 0.06}, {0.92, 0.76, 0.30},
                                  cinza(0.10), 10));
    m.frango = b.material(phong("Frango assado", {0.18, 0.10, 0.04}, {0.70, 0.42, 0.17},
                                cinza(0.20), 20));
    m.farofa = b.material(phong("Farofa", {0.20, 0.16, 0.10}, {0.80, 0.66, 0.42},
                                cinza(0.02), 4));
    return m;
}

// ---------------------------------------------------------------- estrutura

void adicionarPiso(Construtor& b, const Materiais& m)
{
    const IdObjeto id = b.objeto("Piso");
    const double x0 = 1.0 - espParede, x1 = 12.4 + espParede;
    const double z0 = 1.0 - espParede, z1 = 8.5 + espParede;
    b.bloco(id, m.concreto, {x0, baseLaje, z0}, {x1, piso, z1});
    // Piso do corredor de entrada, até a porta.
    b.bloco(id, m.concreto, {x1, baseLaje, z0}, {15.7 + espParede, piso, 2.0 + espParede});
}

void adicionarParedes(Construtor& b, const Materiais& m)
{
    const IdObjeto id = b.objeto("Paredes");
    const double e = espParede;
    auto parede = [&](double x0, double z0, double x1, double z1, double y0 = baseLaje,
                      double y1 = topo) { b.bloco(id, m.parede, {x0, y0, z0}, {x1, y1, z1}); };

    // Superior: do canto esquerdo até o fim do corredor.
    parede(1.0 - e, 1.0 - e, 15.7 + e, 1.0);
    // Esquerda.
    parede(1.0 - e, 1.0, 1.0, 8.5 + e);
    // Inferior com a janela da luz direcional em X = 4,6…6,4 e Y = piso+0,9…piso+2,3.
    parede(1.0, 8.5, 4.6, 8.5 + e);
    parede(6.4, 8.5, 12.4 + e, 8.5 + e);
    parede(4.6, 8.5, 6.4, 8.5 + e, baseLaje, piso + 0.9);
    parede(4.6, 8.5, 6.4, 8.5 + e, piso + 2.3, topo);
    // Direita: aberta para o corredor (Z = 1,0…2,0) e com o vão da cortina
    // (Z = 5,6…6,4), que tem verga acima do varão.
    parede(12.4, 2.0, 12.4 + e, 5.6);
    parede(12.4, 6.4, 12.4 + e, 8.5);
    parede(12.4, 5.6, 12.4 + e, 6.4, piso + 2.45, topo);
    // Corredor: parede inferior e verga sobre a porta.
    parede(12.4 + e, 2.0, 15.7 + e, 2.0 + e);
    parede(15.7, 1.0, 15.7 + e, 2.0, piso + 2.1, topo);
}

void adicionarPorta(Construtor& b, const Materiais& m)
{
    const IdObjeto id = b.objeto("Porta de entrada");
    b.bloco(id, m.porta, {15.7, piso, 1.0}, {15.7 + espParede, piso + 2.1, 2.0});
    // Maçaneta voltada para o corredor.
    b.peca(id, m.dourado, Esfera{0.035}, {Translacao{{15.66, piso + 1.05, 1.82}}});
}

void adicionarPilar(Construtor& b, const Materiais& m, const std::string& nome, double x,
                    double z)
{
    const IdObjeto id = b.objeto(nome);
    b.peca(id, m.pilar, Cilindro{0.20, peDireito}, {Translacao{{x, piso, z}}});
}

// ---------------------------------------------------------------- mobiliário

// Mesa com tampo de 1,00 × 2,30 m alongado em Z, superfície 0,75 m acima do piso.
void adicionarMesa(Construtor& b, const Materiais& m, IdObjeto id, Vec3 centro)
{
    const double largura = 1.0, comprimento = 2.3, espessura = 0.04, altura = 0.75;
    // UVs em metros: a madeira se repete uma vez por metro e não fica esticada.
    b.peca(id, m.madeiraTampo, caixa({largura, espessura, comprimento}),
           {Escala{{largura, espessura, comprimento}},
            Translacao{mais(centro, {0, altura - espessura / 2, 0})}});
    for (double sx : {-1.0, 1.0})
        for (double sz : {-1.0, 1.0})
            b.peca(id, m.madeiraCadeira, Cilindro{0.03, altura - espessura},
                   {Translacao{mais(centro, {sx * 0.40, 0, sz * 1.03})}});
}

// Cadeira modelada na origem com o encosto em +Z local. `giroY` orienta o
// encosto para fora da mesa; o cisalhamento zy inclina o encosto antes do giro.
void adicionarCadeira(Construtor& b, const Materiais& m, IdObjeto id, Vec3 posicao,
                      double giroY)
{
    const double lado = 0.38, assento = 0.45, espAssento = 0.04;
    const double altEncosto = 0.42, espEncosto = 0.03, pe = 0.03;
    const double alturaPe = assento - espAssento;
    auto noMundo = [&](std::vector<Transformacao> ops) {
        ops.push_back(Rotacao{Eixo::Y, giroY});
        ops.push_back(Translacao{posicao});
        return ops;
    };

    b.peca(id, m.madeiraCadeira, caixa(),
           noMundo({Escala{{lado, espAssento, lado}},
                    Translacao{{0, assento - espAssento / 2, 0}}}));
    for (double sx : {-1.0, 1.0})
        for (double sz : {-1.0, 1.0})
            b.peca(id, m.madeiraCadeira, caixa(),
                   noMundo({Escala{{pe, alturaPe, pe}},
                            Translacao{{sx * 0.16, alturaPe / 2, sz * 0.16}}}));
    // Encosto: z' = z + 0,22·y inclina o topo para trás.
    b.peca(id, m.madeiraCadeira, caixa(),
           noMundo({Escala{{lado, altEncosto, espEncosto}},
                    Cisalhamento{0, 0, 0, 0, 0, 0.22},
                    Translacao{{0, assento + altEncosto / 2, lado / 2 - espEncosto / 2}}}));
}

void adicionarConjuntoMesa(Construtor& b, const Materiais& m, const std::string& nome,
                           double x, double z, int& numeroCadeira)
{
    const Vec3 centro{x, piso, z};
    adicionarMesa(b, m, b.objeto(nome), centro);
    for (int ladoX : {-1, 1})
        for (double dz : {-0.68, 0.0, 0.68}) {
            const IdObjeto id = b.objeto("Cadeira " + std::to_string(numeroCadeira++));
            // +Z local gira para +X com +90° em Y e para −X com −90°.
            adicionarCadeira(b, m, id, mais(centro, {ladoX * 0.83, 0, dz}),
                             ladoX * pi / 2);
        }
}

// Balcão de 3,05 × 0,67 m alongado em X, com tampo de inox. Devolve a cota do tampo.
double adicionarBufe(Construtor& b, const Materiais& m, const std::string& nome, double x,
                     double z)
{
    const IdObjeto id = b.objeto(nome);
    const double comprimento = 3.05, profundidade = 0.67, altura = 0.90, tampo = 0.05;
    const double corpo = altura - tampo;
    b.bloco(id, m.laminado, {x - comprimento / 2, piso, z - profundidade / 2},
            {x + comprimento / 2, piso + corpo, z + profundidade / 2});
    b.bloco(id, m.inox, {x - comprimento / 2 - 0.03, piso + corpo, z - profundidade / 2 - 0.02},
            {x + comprimento / 2 + 0.03, piso + altura, z + profundidade / 2 + 0.02});
    return piso + altura;
}

enum class Alimento { Arroz, Feijao, Salada, Macarrao, Frango, Farofa };

// Cuba de inox apoiada em `base` (centro da face inferior) com o alimento por cima.
// Alimentos se distinguem por cor e volume: elipsoides de alturas diferentes
// ou montes de pequenas esferas.
void adicionarCuba(Construtor& b, const Materiais& m, const std::string& nome, Vec3 base,
                   Alimento alimento)
{
    const IdObjeto id = b.objeto(nome);
    const double largura = 0.62, altura = 0.10, profundidade = 0.46;
    b.peca(id, m.inox, caixa(),
           {Escala{{largura, altura, profundidade}}, Translacao{mais(base, {0, altura / 2, 0})}});
    const Vec3 borda = mais(base, {0, altura, 0});
    auto domo = [&](std::size_t material, Vec3 semieixos) {
        b.peca(id, material, Esfera{1}, {Escala{semieixos}, Translacao{borda}});
    };
    auto monte = [&](std::size_t material, Vec3 semieixos) {
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 2; ++k) {
                const Vec3 desloc{(i - 1) * 0.17, 0.01 * ((i + k) % 2), (k - 0.5) * 0.17};
                b.peca(id, material, Esfera{1},
                       {Escala{semieixos}, Translacao{mais(borda, desloc)}});
            }
    };
    switch (alimento) {
    case Alimento::Arroz: domo(m.arroz, {0.27, 0.07, 0.19}); break;
    case Alimento::Feijao: domo(m.feijao, {0.28, 0.03, 0.20}); break;
    case Alimento::Macarrao: domo(m.macarrao, {0.27, 0.055, 0.19}); break;
    case Alimento::Farofa: domo(m.farofa, {0.28, 0.04, 0.20}); break;
    case Alimento::Salada: monte(m.salada, {0.07, 0.06, 0.07}); break;
    case Alimento::Frango: monte(m.frango, {0.08, 0.045, 0.055}); break;
    }
}

// Concha de servir: modelada com a cuba na origem e o cabo em +Y, inclinada por
// rotação arbitrária (quatérnio) em torno de (1,0,1) pelo ponto de apoio do cabo.
void adicionarConcha(Construtor& b, const Materiais& m, Vec3 apoioNoMundo)
{
    const IdObjeto id = b.objeto("Concha de servir");
    const Vec3 apoioLocal{0, 0.12, 0};
    const RotacaoArbitraria inclinacao{apoioLocal, {1, 0, 1}, 0.55};
    const Translacao paraMundo{menos(apoioNoMundo, apoioLocal)};
    b.peca(id, m.inox, Esfera{0.045}, {inclinacao, paraMundo});
    b.peca(id, m.inox, Cilindro{0.01, 0.34}, {Translacao{{0, 0.02, 0}}, inclinacao, paraMundo});
}

// ---------------------------------------------------------------- decoração

void adicionarArvore(Construtor& b, const Materiais& m, double x, double z)
{
    const IdObjeto id = b.objeto("Árvore de Natal");
    const double alturaTronco = 0.30, raioCopa = 0.65, alturaCopa = 1.55;
    const double baseCopa = piso + alturaTronco;
    b.peca(id, m.tronco, Cilindro{0.11, alturaTronco}, {Translacao{{x, piso, z}}});
    b.peca(id, m.copa, Cone{raioCopa, alturaCopa}, {Translacao{{x, baseCopa, z}}});

    // Bolas sobre a superfície do cone: r(h) = R·(1 − h/H).
    struct Bola { double h, grausAngulo; };
    const Bola bolas[] = {{0.20, 200}, {0.25, 320}, {0.45, 90},  {0.55, 250},
                          {0.70, 20},  {0.85, 150}, {1.00, 280}, {1.15, 60}};
    int i = 0;
    for (const auto& bola : bolas) {
        const double r = raioCopa * (1 - bola.h / alturaCopa) + 0.03;
        const double a = graus(bola.grausAngulo);
        b.peca(id, (i++ % 2) ? m.dourado : m.vermelho, Esfera{0.055},
               {Translacao{{x + r * std::cos(a), baseCopa + bola.h, z + r * std::sin(a)}}});
    }
}

// Enfeite no topo da copa: estrela de 5 pontas dourada alinhada à diagonal do salão.
// O lado direito da estrela é gerado por reflexão no plano oblíquo (normal (1,0,1))
// que passa pelo centro da estrela; a translação para o mundo vem por último.
void adicionarEnfeite(Construtor& b, const Materiais& m, Vec3 centro)
{
    const IdObjeto id = b.objeto("Enfeite da copa");
    const Translacao paraMundo{centro};
    // Normal (1, 0, -1) deixa a face frontal da estrela virada diretamente para a diagonal (1, 0, 1)
    const Reflexao planoSimetria{{0.0, 0.0, 0.0}, {1.0, 0.0, -1.0}};

    // Miolo central
    b.peca(id, m.dourado, Esfera{0.038}, {paraMundo});

    // Ponta superior (no próprio plano de simetria)
    const Cone ponta{0.024, 0.145};
    b.peca(id, m.dourado, ponta, {Translacao{{0.0, 0.02, 0.0}}, paraMundo});

    // Ângulos das pontas esquerda (72° e 144° a partir do topo)
    const double angulosEsquerda[2] = {1.256637, 2.513274};
    for (double angulo : angulosEsquerda) {
        const std::vector<Transformacao> pontaEsq{
            Translacao{{0.0, 0.02, 0.0}},
            Rotacao{Eixo::Z, angulo},
            Rotacao{Eixo::Y, 0.78539816} // +45°: alinha a face frontal da estrela com a câmera
        };

        auto esqMundo = pontaEsq;
        esqMundo.push_back(paraMundo);
        b.peca(id, m.dourado, ponta, esqMundo);

        auto dirMundo = pontaEsq;
        dirMundo.push_back(planoSimetria);
        dirMundo.push_back(paraMundo);
        b.peca(id, m.dourado, ponta, dirMundo);
    }
}

// Cortina no vão da parede direita: varão horizontal e tecido ondulado com dupla face.
void adicionarCortina(Construtor& b, const Materiais& m)
{
    const IdObjeto id = b.objeto("Cortina");
    const double x = 12.30, z0 = 5.52, z1 = 6.48;
    // Cilindro com eixo +Y deitado em +Z por +90° em X.
    b.peca(id, m.dourado, Cilindro{0.015, z1 - z0},
           {Rotacao{Eixo::X, pi / 2}, Translacao{{x, piso + 2.35, z0}}});
    // Largura local em +X vai para +Z com −90° em Y; a ondulação fica em X.
    b.peca(id, m.tecido, modelagem::tecido(0.86, 2.25, 16, 10, 4, 0.035),
           {Rotacao{Eixo::Y, -pi / 2}, Translacao{{x, piso + 0.07, 5.57}}});
}

// ---------------------------------------------------------------- luzes

void adicionarLuzes(Cena& cena)
{
    cena.ambiente = {0.22, 0.22, 0.22};
    // Pontual entre as mesas e os pilares, abaixo da altura das paredes.
    cena.luzes.push_back({Pontual{{5.3, 2.85, 4.7}}, {0.75, 0.72, 0.66}});
    // Spot quente dirigido à copa: direção = alvo − posição.
    const Vec3 posicaoSpot{10.3, 3.05, 6.0};
    const Vec3 alvoSpot{10.3, 1.35, 7.25};
    cena.luzes.push_back({Spot{posicaoSpot, menos(alvoSpot, posicaoSpot), graus(20)},
                          {1.0, 0.82, 0.55}});
    // Direcional baixa entrando pela janela da parede inferior (Z = 8,5) rumo a −Z.
    cena.luzes.push_back({Direcional{{0.25, -0.45, -1.0}}, {0.45, 0.45, 0.42}});
}

} // namespace

Cena criarRestaurante()
{
    Cena cena;
    cena.texturas.push_back(modelagem::lerPPM(caminhoMadeira));
    Construtor b(cena);
    const Materiais m = criarMateriais(b, cena.texturas.size() - 1);

    adicionarPiso(b, m);
    adicionarParedes(b, m);
    adicionarPorta(b, m);

    int numeroCadeira = 1;
    adicionarConjuntoMesa(b, m, "Mesa superior esquerda", 3.25, 3.05, numeroCadeira);
    adicionarConjuntoMesa(b, m, "Mesa inferior esquerda", 3.15, 6.35, numeroCadeira);
    adicionarConjuntoMesa(b, m, "Mesa inferior central", 7.40, 6.45, numeroCadeira);

    adicionarPilar(b, m, "Pilar superior", 5.25, 2.95);
    adicionarPilar(b, m, "Pilar inferior", 5.25, 6.25);

    struct Bufe { const char* nome; double z; Alimento cubas[3]; const char* nomes[3]; };
    const Bufe bufes[] = {
        {"Bufê superior", 2.25, {Alimento::Arroz, Alimento::Feijao, Alimento::Salada},
         {"Cuba de arroz", "Cuba de feijão", "Cuba de salada"}},
        {"Bufê inferior", 3.60, {Alimento::Macarrao, Alimento::Frango, Alimento::Farofa},
         {"Cuba de macarrão", "Cuba de frango", "Cuba de farofa"}},
    };
    const double xBufe = 8.80;
    for (const auto& bufe : bufes) {
        const double tampo = adicionarBufe(b, m, bufe.nome, xBufe, bufe.z);
        for (int i = 0; i < 3; ++i)
            adicionarCuba(b, m, bufe.nomes[i], {xBufe + (i - 1) * 0.95, tampo, bufe.z},
                          bufe.cubas[i]);
    }
    // Concha apoiada na borda direita da cuba de arroz.
    adicionarConcha(b, m, {xBufe - 0.95 + 0.24, piso + 0.90 + 0.12, 2.25});

    adicionarArvore(b, m, 10.30, 7.25);
    adicionarEnfeite(b, m, {10.30, piso + 0.30 + 1.55 + 0.08, 7.25});
    adicionarCortina(b, m);
    adicionarLuzes(cena);
    return cena;
}

} // namespace ru
