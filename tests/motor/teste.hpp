#pragma once

#include "../../src/motor/raio.hpp"
#include <cassert>

namespace ru::motor
{
inline bool perto(double a, double b)
{
    return std::abs(a - b) < 1e-8;
}
inline bool perto(Vec3 a, Vec3 b)
{
    return norma(a - b) < 1e-8;
}
inline bool igual(RGB8 a, RGB8 b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b;
}
template <class F> void invalido(F testar)
{
    try
    {
        testar();
    }
    catch (const std::invalid_argument&)
    {
        return;
    }
    assert(false && "Esperava std::invalid_argument");
}
inline Camera frontal()
{
    return {{0, 0, 0}, {0, 0, -1}, {0, 1, 0}, 1, -.75, .75, -.75, .75};
}
void testarCamera();
void testarGeometria();
void testarTransformacoes();
void testarLuzes();
void testarDesempenho();
}
