
#include <QApplication>

#include "gui/MainWindow.hpp"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("SIEVE");
    app.setApplicationVersion("0.1.0");
    app.setStyle("Fusion");

    MainWindow window;

    window.show();

    return app.exec();
}
