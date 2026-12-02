#include "glwidget.h"

#include <QApplication>
#include <QSurfaceFormat>

int main(int argc, char *argv[])
{
    QSurfaceFormat format;

    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    format.setDepthBufferSize(24);
    format.setOption(QSurfaceFormat::DeprecatedFunctions);

    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);

    GLWidget window;

    window.resize(600, 600);
    window.setWindowTitle(QStringLiteral("Зелёный треугольник"));
    window.show();

    return app.exec();
}
