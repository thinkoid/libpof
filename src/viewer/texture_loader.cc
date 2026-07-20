// -*- mode: c++; -*-
#include <viewer/texture_loader.hh>

#include <viewer/pcx.hh>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>

namespace pof::viewer {

namespace {

// Extensions we try, in preference order. PCX first (the retail format); the
// rest fall through to Qt's own image loaders.
const char *const kExtensions[] = { "pcx", "png", "dds", "tga",
                                    "tif", "jpg", "bmp" };

} // namespace

void
texture_loader_t::set_search_paths(const QStringList &dirs)
{
    m_index.clear();
    for (const QString &d : dirs) {
        QDir dir(d);
        if (!dir.exists())
            continue;
        const QFileInfoList files = dir.entryInfoList(QDir::Files);
        for (const QFileInfo &fi : files)
            // First directory listed wins on a name clash.
            m_index.insert(fi.fileName().toLower(), fi.absoluteFilePath());
    }
}

QImage
texture_loader_t::load(const QString &name) const
{
    QString path;
    for (const char *ext : kExtensions) {
        const QString key
            = (name + QLatin1Char('.') + QLatin1String(ext)).toLower();
        const auto it = m_index.constFind(key);
        if (it != m_index.constEnd()) {
            path = it.value();
            break;
        }
    }
    if (path.isEmpty())
        return {};

    if (path.endsWith(QStringLiteral(".pcx"), Qt::CaseInsensitive)) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly))
            return decode_pcx(f.readAll());
        return {};
    }

    QImage img;
    img.load(path);
    return img;
}

} // namespace pof::viewer
