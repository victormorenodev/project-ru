#include "janela.hpp"
#include <QApplication>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    auto janela = ru::criarJanela();
    janela->show();
    return app.exec();
}
