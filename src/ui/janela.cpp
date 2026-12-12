#include "janela.hpp"

#include <QApplication>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace ru {

// CanvasRender
CanvasRender::CanvasRender(QWidget* parent)
    : QWidget(parent)
{
    setObjectName("canvas");
    setMinimumSize(400, 300);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CanvasRender::definirQuadro(const Quadro& quadro)
{
    quadro_ = quadro;

    if (quadro_.largura <= 0 || quadro_.altura <= 0 ||
        quadro_.pixels.size() != static_cast<std::size_t>(quadro_.largura) * quadro_.altura) {
        imagem_ = QImage();
        update();
        return;
    }

    QImage novaImagem(quadro_.largura, quadro_.altura, QImage::Format_RGB888);
    for (int y = 0; y < quadro_.altura; ++y) {
        auto* linha = novaImagem.scanLine(y);
        const std::size_t offset = static_cast<std::size_t>(y) * quadro_.largura;
        for (int x = 0; x < quadro_.largura; ++x) {
            const RGB8 cor = quadro_.pixels[offset + x];
            linha[3 * x] = cor.r;
            linha[3 * x + 1] = cor.g;
            linha[3 * x + 2] = cor.b;
        }
    }

    imagem_ = std::move(novaImagem);
    update();
}

void CanvasRender::definirAoSelecionarObjeto(std::function<void(IdObjeto)> callback)
{
    aoSelecionarObjeto_ = std::move(callback);
}

void CanvasRender::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor(18, 20, 26)); // Cor das margens (letterbox)

    if (imagem_.isNull() || width() <= 0 || height() <= 0) {
        destino_ = QRectF();
        return;
    }

    const double larguraWidget = static_cast<double>(width());
    const double alturaWidget = static_cast<double>(height());
    const double larguraImg = static_cast<double>(imagem_.width());
    const double alturaImg = static_cast<double>(imagem_.height());

    const double escala = std::min(larguraWidget / larguraImg, alturaWidget / alturaImg);
    const double larguraDesenhada = larguraImg * escala;
    const double alturaDesenhada = alturaImg * escala;
    const double esquerda = (larguraWidget - larguraDesenhada) * 0.5;
    const double topo = (alturaWidget - alturaDesenhada) * 0.5;

    destino_ = QRectF(esquerda, topo, larguraDesenhada, alturaDesenhada);
    painter.drawImage(destino_, imagem_);
}

void CanvasRender::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        pressionado_ = true;
        posPress_ = event->position();
    }
    QWidget::mousePressEvent(event);
}

void CanvasRender::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && pressionado_) {
        pressionado_ = false;
        const QPointF posRelease = event->position();
        const double deslocamento = (posRelease - posPress_).manhattanLength();

        if (deslocamento < QApplication::startDragDistance() &&
            !destino_.isEmpty() &&
            quadro_.largura > 0 && quadro_.altura > 0 &&
            quadro_.ids.size() == static_cast<std::size_t>(quadro_.largura) * quadro_.altura) {

            const double mx = posRelease.x();
            const double my = posRelease.y();

            // Ignora cliques nas margens e exclui as bordas direita e inferior exatas
            if (mx >= destino_.left() && mx < destino_.right() &&
                my >= destino_.top() && my < destino_.bottom()) {

                int coluna = static_cast<int>(
                    std::floor((mx - destino_.left()) * quadro_.largura / destino_.width()));
                int linha = static_cast<int>(
                    std::floor((my - destino_.top()) * quadro_.altura / destino_.height()));

                coluna = std::clamp(coluna, 0, quadro_.largura - 1);
                linha = std::clamp(linha, 0, quadro_.altura - 1);

                const IdObjeto id = quadro_.ids[static_cast<std::size_t>(linha) * quadro_.largura + coluna];
                if (aoSelecionarObjeto_) {
                    aoSelecionarObjeto_(id);
                }
            }
        }
    }
    QWidget::mouseReleaseEvent(event);
}

// JanelaPrincipal
JanelaPrincipal::JanelaPrincipal(QWidget* parent)
    : QWidget(parent)
    , cena_(criarRestaurante())
{
    setWindowTitle("RU de Natal");
    resize(1160, 660);

    construirMapaObjetos();

    auto* layoutPrincipal = new QHBoxLayout(this);
    layoutPrincipal->setContentsMargins(8, 8, 8, 8);
    layoutPrincipal->setSpacing(10);

    // Área de desenho à esquerda
    canvas_ = new CanvasRender(this);
    canvas_->definirAoSelecionarObjeto([this](IdObjeto id) {
        tratarPick(id);
    });
    layoutPrincipal->addWidget(canvas_, 1);

    // Painel lateral à direita
    auto* scrollPainel = new QScrollArea(this);
    scrollPainel->setWidgetResizable(true);
    scrollPainel->setFixedWidth(330);

    auto* painelConteudo = new QWidget(scrollPainel);
    auto* layoutPainel = new QVBoxLayout(painelConteudo);
    layoutPainel->setAlignment(Qt::AlignTop);
    layoutPainel->setSpacing(10);

    // Grupo de Seleção (Pick)
    auto* grupoPick = new QGroupBox("Objeto Selecionado (Pick)", painelConteudo);
    auto* layoutPick = new QVBoxLayout(grupoPick);
    labelSelecionado_ = new QLabel("Nenhum (clique na cena)", grupoPick);
    labelSelecionado_->setObjectName("labelSelecionado");
    labelSelecionado_->setWordWrap(true);
    layoutPick->addWidget(labelSelecionado_);
    layoutPainel->addWidget(grupoPick);

    scrollPainel->setWidget(painelConteudo);
    layoutPrincipal->addWidget(scrollPainel);

    renderizarInicial();
}

void JanelaPrincipal::construirMapaObjetos()
{
    nomesObjetos_.clear();
    nomesObjetos_[fundo] = "Fundo";
    for (const auto& obj : cena_.objetos) {
        nomesObjetos_[obj.id] = obj.nome;
    }
}

void JanelaPrincipal::renderizarInicial()
{
    // Render síncrono provisório; na Tarefa 9 passará para a worker thread.
    const Quadro quadro = renderizar(cena_, camera_, opcoes_);
    canvas_->definirQuadro(quadro);
}

void JanelaPrincipal::tratarPick(IdObjeto id)
{
    if (!labelSelecionado_) return;

    const auto it = nomesObjetos_.find(id);
    if (it != nomesObjetos_.end()) {
        labelSelecionado_->setText(QString::fromStdString(it->second));
    } else if (id == fundo) {
        labelSelecionado_->setText("Fundo");
    } else {
        labelSelecionado_->setText(QString("Objeto desconhecido (ID %1)").arg(id));
    }
}

std::unique_ptr<QWidget> criarJanela()
{
    return std::make_unique<JanelaPrincipal>();
}

} // namespace ru