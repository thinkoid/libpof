// -*- mode: c++; -*-
#include <viewer/document.hh>

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>

int
main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("pofview"));

    // The chrome is a custom translucent HUD drawn from primitives (see
    // Main.qml), so the Controls style only paints the window backdrop the
    // View3D covers anyway. The neutral Basic style is pinned in
    // qtquickcontrols2.conf.

    pof::viewer::document_t doc;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("doc"), &doc);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    if (argc > 1)
        doc.load(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));

    return app.exec();
}
