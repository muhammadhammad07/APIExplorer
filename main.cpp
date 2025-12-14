#include <QApplication>
#include "APIExplorerPro.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    APIExplorerPro window;
    window.show();

    return app.exec();
}
