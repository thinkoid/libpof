// -*- mode: c++; -*-
#include <viewer/document.hh>

#include <viewer/pof_geometry.hh>

#include <model/async_progress.hh>
#include <model/file.hh>

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QQmlEngine>
#include <QQuick3DTextureData>

namespace pof::viewer {

namespace {

// Wrap a decoded image as a Quick3D texture buffer (tightly packed RGBA8).
QQuick3DTextureData *
make_texture_data(const QImage &src)
{
    const QImage img = src.convertToFormat(QImage::Format_RGBA8888);
    auto *td = new QQuick3DTextureData();
    QQmlEngine::setObjectOwnership(td, QQmlEngine::CppOwnership);
    td->setSize(img.size());
    td->setFormat(QQuick3DTextureData::RGBA8);
    td->setHasTransparency(false);
    td->setTextureData(QByteArray(
        reinterpret_cast< const char * >(img.constBits()), img.sizeInBytes()));
    return td;
}

} // namespace

document_t::document_t(QObject *parent)
    : QObject(parent)
    , m_model(std::make_unique< pof::model::model_t >())
{
}

document_t::~document_t()
{
    clear_groups();
}

void
document_t::clear_groups()
{
    qDeleteAll(m_geoms);
    m_geoms.clear();
    qDeleteAll(m_texdata);
    m_texdata.clear();
    m_textures.clear();
}

QQuick3DGeometry *
document_t::groupGeometry(int i) const
{
    return (i >= 0 && i < m_geoms.size()) ? m_geoms.at(i) : nullptr;
}

QString
document_t::groupTexture(int i) const
{
    return (i >= 0 && i < m_textures.size()) ? m_textures.at(i) : QString();
}

QQuick3DTextureData *
document_t::groupTextureData(int i) const
{
    return (i >= 0 && i < m_texdata.size()) ? m_texdata.at(i) : nullptr;
}

bool
document_t::load(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QFileInfo info(path);
    const QString name = info.fileName();

    AsyncProgress progress; // no-op sink; the viewer has no progress bar
    m_model->Reset();

    const std::string p = path.toStdString();
    const int rc = path.endsWith(QStringLiteral(".pmf"), Qt::CaseInsensitive)
        ? m_model->LoadFromPMF(p, &progress)
        : m_model->LoadFromPOF(p, &progress);

    clear_groups();

    if (rc != 0) {
        m_status = QStringLiteral("Failed to load %1").arg(name);
        Q_EMIT changed();
        return false;
    }

    // FS2 keeps bitmaps in the sibling data/maps; also check the model dir.
    const QString dir = info.absolutePath();
    m_loader.set_search_paths(
        { QDir::cleanPath(dir + QStringLiteral("/../maps")), dir });

    const std::vector< std::string > tex_names = m_model->get_textures();
    for (group_t &g : build_groups(*m_model)) {
        auto *geo = new pof_geometry_t(nullptr);
        QQmlEngine::setObjectOwnership(geo, QQmlEngine::CppOwnership);
        geo->set_data(g.vertices, g.lo, g.hi);
        m_geoms.append(geo);

        const QString tex_name
            = (g.texture_id >= 0 && g.texture_id < int(tex_names.size()))
            ? QString::fromStdString(tex_names[g.texture_id])
            : QString();
        m_textures.append(tex_name);

        QImage img = tex_name.isEmpty() ? QImage() : m_loader.load(tex_name);
        m_texdata.append(img.isNull() ? nullptr : make_texture_data(img));
    }

    m_radius = m_model->GetMaxRadius();
    if (m_radius <= 0.0f)
        m_radius = 100.0f;
    m_status = name;
    Q_EMIT changed();
    return true;
}

} // namespace pof::viewer
