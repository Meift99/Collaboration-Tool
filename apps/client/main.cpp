#include <QApplication>

#include "client/MainWindow.h"

int main(int argc, char *argv[]) {
    // Application entrypoint for the desktop client.
    QApplication app(argc, argv);

    MainWindow window;
    window.beginLoginFlow();

    return app.exec();
}
