#pragma once

#include "ru/contrato_ru.hpp"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QImage>
#include <QLabel>
#include <QPointF>
#include <QPushButton>
#include <QRectF>
#include <QWidget>
#include <array>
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
    void definirAoMoverCamera(std::function<void(const Vec3& delta)> callback);
    void definirAoGirarCamera(std::function<void(double deltaYaw, double deltaPitch)> callback);
    void definirAoZoom(std::function<void(bool aproximar)> callback);

    const QImage& imagemAtual() const noexcept { return imagem_; }
    QRectF retanguloDestino() const noexcept { return destino_; }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QImage imagem_;
    Quadro quadro_;
    QRectF destino_;

    bool pressionado_{false};
    bool arrastando_{false};
    QPointF posPress_;
    QPointF posAnterior_;

    std::function<void(IdObjeto)> aoSelecionarObjeto_;
    std::function<void(const Vec3&)> aoMoverCamera_;
    std::function<void(double, double)> aoGirarCamera_;
    std::function<void(bool)> aoZoom_;
};

class JanelaPrincipal : public QWidget {
public:
    explicit JanelaPrincipal(QWidget* parent = nullptr);

    const Camera& cameraAtual() const noexcept { return camera_; }

private:
    void construirMapaObjetos();
    void renderizarAgora();
    void tratarPick(IdObjeto id);

    void transladarCamera(const Vec3& deltaLocal);
    void rotacionarCamera(double deltaYaw, double deltaPitch);
    void aplicarZoom(bool aproximar);
    void alterarProjecao(int indice);
    void aplicarCameraDoFormulario();
    void sincronizarFormularioCamera();
    void limparEstilosErro();

    Cena cena_;
    Camera camera_;
    OpcoesRender opcoes_;
    std::unordered_map<IdObjeto, std::string> nomesObjetos_;

    CanvasRender* canvas_{nullptr};
    QLabel* labelSelecionado_{nullptr};
    QLabel* labelStatusCamera_{nullptr};

    QComboBox* comboProjecao_{nullptr};
    std::array<QDoubleSpinBox*, 3> spinObliqua_{};
    QPushButton* btnZoomIn_{nullptr};
    QPushButton* btnZoomOut_{nullptr};

    std::array<QDoubleSpinBox*, 3> spinEye_{};
    std::array<QDoubleSpinBox*, 3> spinAt_{};
    std::array<QDoubleSpinBox*, 3> spinUp_{};
    QDoubleSpinBox* spinD_{nullptr};
    QDoubleSpinBox* spinXmin_{nullptr};
    QDoubleSpinBox* spinXmax_{nullptr};
    QDoubleSpinBox* spinYmin_{nullptr};
    QDoubleSpinBox* spinYmax_{nullptr};
    QPushButton* btnAplicarCamera_{nullptr};

    bool atualizandoCampos_{false};
};

std::unique_ptr<QWidget> criarJanela();

} // namespace ru