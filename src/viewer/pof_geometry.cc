// -*- mode: c++; -*-
#include "viewer/pof_geometry.hh"

#include "model/file.hh"

#include <QByteArray>
#include <QVector3D>

#include <limits>

namespace pof::viewer {

namespace {

// One interleaved vertex: position(3) + normal(3) + uv(2), tightly packed.
constexpr int floats_per_vertex = 8;
constexpr int vertex_stride = floats_per_vertex * int(sizeof(float));

void
push_vertex(QByteArray &out, const pof::model::vertex_t &v,
            const geom::vec3_t< float > &offset)
{
    const float data[floats_per_vertex] = {
        v.point[0] + offset[0], v.point[1] + offset[1], v.point[2] + offset[2],
        v.norm[0],              v.norm[1],              v.norm[2],
        v.u,                    v.v,
    };
    out.append(reinterpret_cast< const char * >(data), sizeof(data));
}

} // namespace

pof_geometry_t::pof_geometry_t(QQuick3DObject *parent)
    : QQuick3DGeometry(parent)
{
}

void
pof_geometry_t::rebuild(pof::model::model_t &model)
{
    clear();

    QByteArray vertices;
    QVector3D lo(std::numeric_limits< float >::max(),
                 std::numeric_limits< float >::max(),
                 std::numeric_limits< float >::max());
    QVector3D hi(std::numeric_limits< float >::lowest(),
                 std::numeric_limits< float >::lowest(),
                 std::numeric_limits< float >::lowest());

    const int nobj = model.GetSOBJCount();
    for (int s = 0; s < nobj; s++) {
        const geom::vec3_t< float > offset = model.get_model_offset(s);
        const auto &polys = model.SOBJ(s).polygons;

        for (const auto &poly : polys) {
            const size_t n = poly.verts.size();
            if (n < 3)
                continue;

            // fan-triangulate: (0, k, k+1)
            for (size_t k = 1; k + 1 < n; k++) {
                for (size_t idx : { size_t(0), k, k + 1 }) {
                    const auto &v = poly.verts[idx];
                    push_vertex(vertices, v, offset);
                    const QVector3D p(v.point[0] + offset[0],
                                      v.point[1] + offset[1],
                                      v.point[2] + offset[2]);
                    lo = QVector3D(qMin(lo.x(), p.x()), qMin(lo.y(), p.y()),
                                   qMin(lo.z(), p.z()));
                    hi = QVector3D(qMax(hi.x(), p.x()), qMax(hi.y(), p.y()),
                                   qMax(hi.z(), p.z()));
                }
            }
        }
    }

    setStride(vertex_stride);
    addAttribute(Attribute::PositionSemantic, 0, Attribute::F32Type);
    addAttribute(Attribute::NormalSemantic, 3 * sizeof(float),
                 Attribute::F32Type);
    addAttribute(Attribute::TexCoordSemantic, 6 * sizeof(float),
                 Attribute::F32Type);
    setPrimitiveType(PrimitiveType::Triangles);
    setVertexData(vertices);
    if (!vertices.isEmpty())
        setBounds(lo, hi);

    update();
}

} // namespace pof::viewer
