#include "raio.hpp"

namespace ru::motor
{

CameraPreparada::CameraPreparada(const Camera& c, const OpcoesRender& o) : camera(c)
{
    if (o.largura <= 0 || o.altura <= 0) throw std::invalid_argument("A resolução deve ser positiva.");
    dx = (c.xmax - c.xmin) / o.largura;
    dy = (c.ymax - c.ymin) / o.altura;
    if (!(dx > 0 && dy > 0 && c.d > 0) || !finito({dx, dy, c.d}) || !finito(c.direcaoObliqua))
        throw std::invalid_argument("Janela ou parâmetros de câmera inválidos.");

    w = unitario(c.eye - c.at);
    const Vec3 direita = vetorial(unitario(c.upPoint - c.eye), w);
    if (norma(direita) < 1e-12) throw std::invalid_argument("Up point colinear com a visada.");
    u = unitario(direita);
    v = vetorial(w, u);

    paralela = -w;
    if (c.projecao == Projecao::Obliqua)
    {
        const Vec3 a = c.direcaoObliqua;
        if (a.z >= 0) throw std::invalid_argument("Direção oblíqua deve ter z negativo.");
        paralela = unitario(u * a.x + v * a.y + w * a.z);
    }
}

Raio CameraPreparada::raio(int coluna, int linha) const
{
    // A primeira linha do canvas corresponde ao topo da janela.
    const double x = camera.xmin + (coluna + 0.5) * dx;
    const double y = camera.ymax - (linha + 0.5) * dy;
    const Vec3 deslocamento = u * x + v * y;
    if (camera.projecao == Projecao::Perspectiva)
        return {camera.eye, unitario(deslocamento - w * camera.d)};
    return {camera.eye + deslocamento, paralela};
}

} // namespace ru::motor
