#include <QApplication>

#include "admin/AdminWindow.h"

int main(int argc, char *argv[]) {
    // Application entrypoint for the admin UI.
    QApplication app(argc, argv);

    AdminWindow window;
    window.beginLoginFlow();

    return app.exec();
}
