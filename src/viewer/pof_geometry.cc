// -*- mode: c++; -*-
#include <viewer/pof_geometry.hh>

#include <model/file.hh>

#include <QString>

#include <functional>
#include <limits>
#include <map>
#include <set>
#include <tuple>

namespace pof::viewer {

namespace {

// One interleaved vertex: position(3) + normal(3) + uv(2), tightly packed.
constexpr int floats_per_vertex = 8;
constexpr int vertex_stride = floats_per_vertex * int(sizeof(float));

// A group under construction: its vertex bytes and running bounds.
struct bucket_t
{
    QByteArray vertices;
    QVector3D lo{ std::numeric_limits< float >::max(),
                  std::numeric_limits< float >::max(),
                  std::numeric_limits< float >::max() };
    QVector3D hi{ std::numeric_limits< float >::lowest(),
                  std::numeric_limits< float >::lowest(),
                  std::numeric_limits< float >::lowest() };
};

void
push_vertex(bucket_t &b, const pof::model::vertex_t &v,
            const geom::vec_t &offset)
{
    const float px = v.point[0] + offset[0];
    const float py = v.point[1] + offset[1];
    const float pz = v.point[2] + offset[2];
    const float data[floats_per_vertex] = {
        px,        py,        pz,
        v.norm[0], v.norm[1], v.norm[2],
        v.u,       v.v,
    };
    b.vertices.append(reinterpret_cast< const char * >(data), sizeof(data));
    b.lo = QVector3D(qMin(b.lo.x(), px), qMin(b.lo.y(), py), qMin(b.lo.z(), pz));
    b.hi = QVector3D(qMax(b.hi.x(), px), qMax(b.hi.y(), py), qMax(b.hi.z(), pz));
}

} // namespace

std::vector< group_t >
build_groups(pof::model::model_t &model, model_stats_t *stats)
{
    // Keyed by texture_id, insertion into std::map keeps a stable order.
    std::map< int, bucket_t > buckets;

    const geom::vec_t autocenter = model.GetAutoCenter();
    const int nobj = model.GetSOBJCount();
    std::vector< bool > visited(nobj < 0 ? 0 : nobj, false);

    int tri_total = 0;
    int vert_total = 0;

    std::function< void(int, geom::vec_t) > emit =
        [&](int sobj, geom::vec_t parent_offset) {
            if (sobj < 0 || sobj >= nobj || visited[sobj])
                return;
            visited[sobj] = true;

            const pof::model::sobj_t &obj = model.SOBJ(sobj);
            const geom::vec_t accum = parent_offset + obj.offset;
            const geom::vec_t world = accum - autocenter;

            // Unique POF points in this subobject (raw, pre-offset positions).
            std::set< std::tuple< float, float, float > > points;

            for (const auto &poly : obj.polygons) {
                const size_t n = poly.verts.size();
                if (n < 3)
                    continue;
                tri_total += int(n - 2);
                for (const auto &v : poly.verts)
                    points.insert({ v.point[0], v.point[1], v.point[2] });
                bucket_t &b = buckets[poly.texture_id];
                // fan-triangulate the (convex) polygon: (0, k, k+1)
                for (size_t k = 1; k + 1 < n; k++) {
                    push_vertex(b, poly.verts[0], world);
                    push_vertex(b, poly.verts[k], world);
                    push_vertex(b, poly.verts[k + 1], world);
                }
            }
            vert_total += int(points.size());

            // Recurse into children, skipping "-destroyed" damage variants.
            for (int i = 0; i < nobj; i++) {
                if (model.SOBJ(i).parent_sobj != sobj)
                    continue;
                if (QString::fromStdString(model.SOBJ(i).name)
                        .contains(QStringLiteral("-destroyed"),
                                  Qt::CaseInsensitive))
                    continue;
                emit(i, accum);
            }
        };

    // LOD(0) is the highest-detail level's root subobject (detail_levels are
    // ordered high->low). Note: NOT find_LOD_root(0) -- that takes a subobject
    // index and walks up, so it lands on whatever LOD owns subobject 0.
    if (model.GetLODCount() >= 1)
        emit(model.LOD(0), geom::vec_t{ 0, 0, 0 });

    if (stats) {
        stats->triangles = tri_total;
        stats->vertices = vert_total;
    }

    std::vector< group_t > groups;
    groups.reserve(buckets.size());
    for (auto &[tex_id, b] : buckets) {
        if (b.vertices.isEmpty())
            continue;
        groups.push_back(
            group_t{ tex_id, std::move(b.vertices), b.lo, b.hi });
    }
    return groups;
}

pof_geometry_t::pof_geometry_t(QQuick3DObject *parent)
    : QQuick3DGeometry(parent)
{
}

void
pof_geometry_t::set_data(const QByteArray &vertices, const QVector3D &lo,
                         const QVector3D &hi)
{
    clear();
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
