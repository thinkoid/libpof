// -*- mode: c++; -*-
#include "viewer/document.hh"

#include "viewer/pof_geometry.hh"

#include "model/async_progress.hh"
#include "model/file.hh"

#include <QFileInfo>
#include <QQmlEngine>

namespace pof::viewer {

document_t::document_t(QObject *parent)
    : QObject(parent)
    , m_model(std::make_unique< pof::model::model_t >())
    , m_geometry(new pof_geometry_t(nullptr))
{
    // The document owns the geometry; keep QML from garbage-collecting it.
    QQmlEngine::setObjectOwnership(m_geometry, QQmlEngine::CppOwnership);
}

document_t::~document_t()
{
    delete m_geometry;
}

QQuick3DGeometry *
document_t::geometry() const
{
    return m_geometry;
}

bool
document_t::load(const QUrl &url)
{
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QString name = QFileInfo(path).fileName();

    AsyncProgress progress; // no-op sink; the viewer has no progress bar
    m_model->Reset();

    const std::string p = path.toStdString();
    const int rc = path.endsWith(QStringLiteral(".pmf"), Qt::CaseInsensitive)
        ? m_model->LoadFromPMF(p, &progress)
        : m_model->LoadFromPOF(p, &progress);

    if (rc != 0) {
        m_status = QStringLiteral("Failed to load %1").arg(name);
        Q_EMIT changed();
        return false;
    }

    m_geometry->rebuild(*m_model);
    m_radius = m_model->GetMaxRadius();
    if (m_radius <= 0.0f)
        m_radius = 100.0f;
    m_status = name;
    Q_EMIT changed();
    return true;
}

} // namespace pof::viewer
