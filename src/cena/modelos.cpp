#include "modelos.hpp"

#include <cctype>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace ru::modelagem {

Malha caixa(Vec3 rep)
{
    Malha m;
    // a, b, c, d em sentido anti-horário vistos de fora; d é o canto superior
    // esquerdo da face e recebe UV (0,0), como no contrato.
    auto face = [&m](Vec3 a, Vec3 b, Vec3 c, Vec3 d, double ru, double rv) {
        const auto base = m.vertices.size();
        m.vertices.insert(m.vertices.end(), {a, b, c, d});
        m.uvs.insert(m.uvs.end(), {Vec2{0, rv}, Vec2{ru, rv}, Vec2{ru, 0}, Vec2{0, 0}});
        m.faces.push_back({base, base + 1, base + 2});
        m.faces.push_back({base, base + 2, base + 3});
    };
    const double h = 0.5;
    face({-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h}, rep.x, rep.y);      // +Z
    face({h, -h, -h}, {-h, -h, -h}, {-h, h, -h}, {h, h, -h}, rep.x, rep.y);  // -Z
    face({h, -h, h}, {h, -h, -h}, {h, h, -h}, {h, h, h}, rep.z, rep.y);      // +X
    face({-h, -h, -h}, {-h, -h, h}, {-h, h, h}, {-h, h, -h}, rep.z, rep.y);  // -X
    face({-h, h, h}, {h, h, h}, {h, h, -h}, {-h, h, -h}, rep.x, rep.z);      // +Y
    face({-h, -h, -h}, {h, -h, -h}, {h, -h, h}, {-h, -h, h}, rep.x, rep.z);  // -Y
    return m;
}

Malha tecido(double largura, double altura, int colunas, int linhas, int dobras,
             double amplitude)
{
    constexpr double pi = 3.14159265358979323846;
    Malha m;
    m.duplaFace = true;
    for (int j = 0; j <= linhas; ++j) {
        const double v = static_cast<double>(j) / linhas;
        for (int i = 0; i <= colunas; ++i) {
            const double u = static_cast<double>(i) / colunas;
            const double onda = amplitude * std::sin(u * 2 * pi * dobras);
            m.vertices.push_back({u * largura, altura * (1 - v), onda});
            m.uvs.push_back({u * dobras, v});
        }
    }
    auto indice = [colunas](int i, int j) {
        return static_cast<std::size_t>(j * (colunas + 1) + i);
    };
    for (int j = 0; j < linhas; ++j)
        for (int i = 0; i < colunas; ++i) {
            m.faces.push_back({indice(i, j), indice(i, j + 1), indice(i + 1, j + 1)});
            m.faces.push_back({indice(i, j), indice(i + 1, j + 1), indice(i + 1, j)});
        }
    return m;
}

Textura lerPPM(const std::string& caminho)
{
    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo)
        throw std::runtime_error("Não foi possível abrir a textura '" + caminho +
                                 "'. Execute a aplicação a partir da raiz do projeto.");

    // Lê um token do cabeçalho ignorando comentários; consome exatamente um
    // caractere de espaço depois do token, como pede o formato antes dos dados.
    auto token = [&arquivo]() {
        std::string t;
        char ch;
        while (arquivo.get(ch)) {
            if (t.empty() && ch == '#') {
                std::string comentario;
                std::getline(arquivo, comentario);
            } else if (std::isspace(static_cast<unsigned char>(ch))) {
                if (!t.empty()) break;
            } else {
                t.push_back(ch);
            }
        }
        return t;
    };

    const auto erro = [&caminho](const std::string& motivo) {
        return std::runtime_error("Textura inválida em '" + caminho + "': " + motivo);
    };
    if (token() != "P6") throw erro("esperado PPM binário P6");
    int largura = 0, altura = 0, maximo = 0;
    try {
        largura = std::stoi(token());
        altura = std::stoi(token());
        maximo = std::stoi(token());
    } catch (const std::exception&) {
        throw erro("cabeçalho incompleto");
    }
    if (largura <= 0 || altura <= 0) throw erro("dimensões não positivas");
    if (maximo != 255) throw erro("apenas maxval 255 é suportado");

    const auto total = static_cast<std::size_t>(largura) * static_cast<std::size_t>(altura);
    std::vector<unsigned char> bytes(total * 3);
    arquivo.read(reinterpret_cast<char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    if (arquivo.gcount() != static_cast<std::streamsize>(bytes.size()))
        throw erro("dados de pixel truncados");

    Textura t{largura, altura, std::vector<RGB8>(total)};
    for (std::size_t i = 0; i < total; ++i)
        t.pixels[i] = {bytes[3 * i], bytes[3 * i + 1], bytes[3 * i + 2]};
    return t;
}

} // namespace ru::modelagem
