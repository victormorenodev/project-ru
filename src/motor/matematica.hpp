#pragma once

#include "ru/contrato_ru.hpp"
#include <cmath>
#include <stdexcept>

namespace ru::motor
{

inline Vec3 operator+(Vec3 a, Vec3 b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline Vec3 operator-(Vec3 a, Vec3 b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline Vec3 operator-(Vec3 a)
{
    return {-a.x, -a.y, -a.z};
}
inline Vec3 operator*(Vec3 a, double k)
{
    return {a.x * k, a.y * k, a.z * k};
}
inline Vec3 modular(Vec3 a, Vec3 b)
{
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}
inline double escalar(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline Vec3 vetorial(Vec3 a, Vec3 b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double norma(Vec3 a)
{
    return std::sqrt(escalar(a, a));
}
inline bool finito(Vec3 a)
{
    return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z);
}
inline Vec3 unitario(Vec3 a)
{
    const double comprimento = norma(a);
    if (!(comprimento > 0) || !std::isfinite(comprimento))
        throw std::invalid_argument("Vetor nulo ou não finito.");
    return a * (1 / comprimento);
}

// Matriz homogênea por colunas. A última linha é sempre (0,0,0,1).
struct Matriz
{
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, deslocamento{};
    Vec3 vetor(Vec3 v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 ponto(Vec3 p) const { return vetor(p) + deslocamento; }
};

Matriz compor(const std::vector<Transformacao>& operacoes);
Matriz inversa(const Matriz& m);
Matriz transpostaLinear(const Matriz& m);

} // namespace ru::motor
