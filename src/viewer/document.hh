// -*- mode: c++; -*-

#pragma once

#include <viewer/texture_loader.hh>

#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

#include <memory>

class QQuick3DGeometry;
class QQuick3DTextureData;

namespace pof::model {
class model_t;
}

namespace pof::viewer {

class pof_geometry_t;

// The loaded document: owns a POF model and the per-texture Quick3D geometry
// groups built from it, and exposes them to QML. `load` swaps in a new file;
// everything the UI binds to refreshes through the single `changed` signal.
//
// QML draws one Model per group (Repeater3D over groupCount), giving each the
// group's geometry and, in textured mode, the group's decoded bitmap. We hand
// the pixels over as a QQuick3DTextureData (public API) rather than via an
// image provider -- Quick3D's Texture does not resolve image:// providers.
class document_t : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString fileName READ fileName NOTIFY changed)
    Q_PROPERTY(int fileSize READ fileSize NOTIFY changed) // bytes
    Q_PROPERTY(int triangleCount READ triangleCount NOTIFY changed)
    Q_PROPERTY(int vertexCount READ vertexCount NOTIFY changed)
    Q_PROPERTY(float radius READ radius NOTIFY changed)
    Q_PROPERTY(int groupCount READ groupCount NOTIFY changed)

public:
    explicit document_t(QObject *parent = nullptr);
    ~document_t() override;

    QString status() const { return m_status; }
    QString fileName() const { return m_file_name; }
    int fileSize() const { return m_file_size; }
    int triangleCount() const { return m_triangles; }
    int vertexCount() const { return m_vertices; }
    float radius() const { return m_radius; }
    int groupCount() const { return int(m_geoms.size()); }

    // Per-group accessors for the QML Repeater3D delegate.
    Q_INVOKABLE QQuick3DGeometry *groupGeometry(int i) const;
    Q_INVOKABLE QString groupTexture(int i) const;         // "" if untextured
    Q_INVOKABLE QQuick3DTextureData *groupTextureData(int i) const; // or null

    // Load a .pof (or .pmf) file. Returns true on success.
    Q_INVOKABLE bool load(const QUrl &url);

Q_SIGNALS:
    void changed();

private:
    void clear_groups();

    std::unique_ptr< pof::model::model_t > m_model;
    texture_loader_t m_loader;
    QList< pof_geometry_t * > m_geoms;
    QStringList m_textures;                 // per-group name, parallel to geoms
    QList< QQuick3DTextureData * > m_texdata; // per-group bitmap, or nullptr
    QString m_status = QStringLiteral("NO MODEL");
    QString m_file_name;
    int m_file_size = 0;
    int m_triangles = 0;
    int m_vertices = 0;
    float m_radius = 100.0f;
};

} // namespace pof::viewer
