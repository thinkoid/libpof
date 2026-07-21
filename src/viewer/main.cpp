// -*- mode: c++; -*-
#include <viewer/document.hh>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QUrl>

namespace {

// The HUD typeface. QML's font value type exposes only `family` -- no fallback
// list, no style hint -- so naming a font that is not installed resolves to the
// proportional system default and quietly wrecks the readout. Resolve it here
// instead: Iosevka if the machine has it, otherwise whatever fixed-pitch face
// the system offers.
QString
mono_family()
{
    const QString wanted = QStringLiteral("Iosevka");
    if (QFontDatabase::families().contains(wanted, Qt::CaseInsensitive))
        return wanted;
    return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
}

} // namespace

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
    engine.rootContext()->setContextProperty(QStringLiteral("monoFamily"),
                                             mono_family());
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    if (argc > 1)
        doc.load(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));

    return app.exec();
}
