// -*- mode: c++; -*-
#pragma once

#include <QQuick3DGeometry>

namespace pof::model {
class model_t;
}

namespace pof::viewer {

// A Quick3D geometry built from a loaded POF model: every subobject's
// polygons, fan-triangulated and baked to model space, interleaved as
// position / normal / uv. One geometry holds the whole model.
class pof_geometry_t : public QQuick3DGeometry
{
    Q_OBJECT

public:
    explicit pof_geometry_t(QQuick3DObject *parent = nullptr);

    // Replace the vertex data with the model's triangles. Safe to re-call.
    void rebuild(pof::model::model_t &model);
};

} // namespace pof::viewer
