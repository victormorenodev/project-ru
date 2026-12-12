#pragma once

#include "ru/contrato_ru.hpp"

#include <QImage>
#include <QLabel>
#include <QPointF>
#include <QRectF>
#include <QWidget>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace ru {

class CanvasRender : public QWidget {
public:
    explicit CanvasRender(QWidget* parent = nullptr);

    void definirQuadro(const Quadro& quadro);
    void definirAoSelecionarObjeto(std::function<void(IdObjeto)> callback);

    const QImage& imagemAtual() const noexcept { return imagem_; }
    QRectF retanguloDestino() const noexcept { return destino_; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QImage imagem_;
    Quadro quadro_;
    QRectF destino_;

    bool pressionado_{false};
    QPointF posPress_;
    std::function<void(IdObjeto)> aoSelecionarObjeto_;
};

class JanelaPrincipal : public QWidget {
public:
    explicit JanelaPrincipal(QWidget* parent = nullptr);

private:
    void construirMapaObjetos();
    void renderizarInicial();
    void tratarPick(IdObjeto id);

    Cena cena_;
    Camera camera_;
    OpcoesRender opcoes_;
    std::unordered_map<IdObjeto, std::string> nomesObjetos_;

    CanvasRender* canvas_{nullptr};
    QLabel* labelSelecionado_{nullptr};
};

std::unique_ptr<QWidget> criarJanela();

} // namespace ru