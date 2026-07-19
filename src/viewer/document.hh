// -*- mode: c++; -*-
#pragma once

#include <QObject>
#include <QQuick3DGeometry>
#include <QString>
#include <QUrl>

#include <memory>

namespace pof::model {
class model_t;
}

namespace pof::viewer {

class pof_geometry_t;

// The loaded document: owns a POF model and the Quick3D geometry built from
// it, and exposes both to QML. `load` swaps in a new file; everything the UI
// binds to refreshes through the single `changed` signal.
class document_t : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QQuick3DGeometry *geometry READ geometry NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(float radius READ radius NOTIFY changed)

public:
    explicit document_t(QObject *parent = nullptr);
    ~document_t() override;

    QQuick3DGeometry *geometry() const;
    QString status() const { return m_status; }
    float radius() const { return m_radius; }

    // Load a .pof (or .pmf) file. Returns true on success.
    Q_INVOKABLE bool load(const QUrl &url);

Q_SIGNALS:
    void changed();

private:
    std::unique_ptr< pof::model::model_t > m_model;
    pof_geometry_t *m_geometry = nullptr;
    QString m_status = QStringLiteral("No model loaded");
    float m_radius = 100.0f;
};

} // namespace pof::viewer
