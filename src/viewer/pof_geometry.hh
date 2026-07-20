// -*- mode: c++; -*-

#pragma once

#include <QByteArray>
#include <QQuick3DGeometry>
#include <QVector3D>

#include <vector>

namespace pof::model {
class model_t;
}

namespace pof::viewer {

// One draw group: all triangles of the model that share a single texture,
// fan-triangulated and baked to model space, interleaved position/normal/uv.
// `texture_id` indexes the model's TXTR list, or -1 for untextured faces.
struct group_t
{
    int texture_id = -1;
    QByteArray vertices;
    QVector3D lo, hi; // bounds
};

// Split a loaded model into per-texture groups. Walks only the chosen LOD's
// subobject subtree (mirrors the old RenderGeometryRecursive): accumulates
// offsets down the tree, skips "-destroyed" damage variants, shifts by
// -autocenter. The other detail levels and debris are separate roots and are
// never reached, so they don't stack onto the model.
std::vector< group_t > build_groups(pof::model::model_t &model);

// A Quick3D geometry holding one group's triangles. QML binds one Model per
// group (see Main.qml's Repeater3D), each with its own material.
class pof_geometry_t : public QQuick3DGeometry
{
    Q_OBJECT

public:
    explicit pof_geometry_t(QQuick3DObject *parent = nullptr);

    // Upload an interleaved pos/norm/uv vertex buffer and its bounds.
    void set_data(const QByteArray &vertices, const QVector3D &lo,
                  const QVector3D &hi);
};

} // namespace pof::viewer
