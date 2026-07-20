// -*- mode: c++; -*-
#include <viewer/pcx.hh>

#include <QByteArray>

namespace pof::viewer {

namespace {

// Little-endian u16 read at a byte offset.
inline int
u16(const unsigned char *p, int off)
{
    return int(p[off]) | (int(p[off + 1]) << 8);
}

// Expand one PCX RLE run into `out` (a full row, all planes). Advances `pos`.
// Returns false if the source runs dry mid-row.
bool
decode_row(const unsigned char *src, int size, int &pos, unsigned char *out,
           int row_bytes)
{
    int i = 0;
    while (i < row_bytes) {
        if (pos >= size)
            return false;
        unsigned char b = src[pos++];
        if ((b & 0xC0) == 0xC0) {
            int count = b & 0x3F;
            if (pos >= size)
                return false;
            unsigned char val = src[pos++];
            while (count-- && i < row_bytes)
                out[i++] = val;
        } else {
            out[i++] = b;
        }
    }
    return true;
}

} // namespace

QImage
decode_pcx(const QByteArray &bytes)
{
    const int size = bytes.size();
    if (size < 128)
        return {};
    const unsigned char *d = reinterpret_cast< const unsigned char * >(
        bytes.constData());

    if (d[0] != 0x0A || d[2] != 1) // manufacturer 0x0A, RLE encoding
        return {};

    const int bpp = d[3];
    const int xmin = u16(d, 4), ymin = u16(d, 6);
    const int xmax = u16(d, 8), ymax = u16(d, 10);
    const int planes = d[65];
    const int bpl = u16(d, 66); // bytes per line, per plane
    const int w = xmax - xmin + 1;
    const int h = ymax - ymin + 1;
    if (w <= 0 || h <= 0 || bpl <= 0)
        return {};

    const int row_bytes = planes * bpl;
    QByteArray row(row_bytes, Qt::Uninitialized);
    int pos = 128;

    QImage img(w, h, QImage::Format_RGBA8888);
    if (img.isNull())
        return {};

    if (bpp == 8 && planes == 1) {
        // 8-bit palettized: 256 RGB triples sit at the tail behind a 0x0C mark.
        const int pal_off = size - 769;
        if (pal_off < 128 || d[pal_off] != 0x0C)
            return {};
        const unsigned char *pal = d + pal_off + 1;

        auto *rp = reinterpret_cast< unsigned char * >(row.data());
        for (int y = 0; y < h; y++) {
            if (!decode_row(d, size, pos, rp, row_bytes))
                return {};
            uchar *line = img.scanLine(y);
            for (int x = 0; x < w; x++) {
                const unsigned char idx = rp[x];
                line[x * 4 + 0] = pal[idx * 3 + 0];
                line[x * 4 + 1] = pal[idx * 3 + 1];
                line[x * 4 + 2] = pal[idx * 3 + 2];
                line[x * 4 + 3] = 0xFF;
            }
        }
        return img;
    }

    if (bpp == 8 && planes == 3) {
        // 24-bit planar: R row, then G row, then B row, each `bpl` wide.
        auto *rp = reinterpret_cast< unsigned char * >(row.data());
        for (int y = 0; y < h; y++) {
            if (!decode_row(d, size, pos, rp, row_bytes))
                return {};
            uchar *line = img.scanLine(y);
            for (int x = 0; x < w; x++) {
                line[x * 4 + 0] = rp[x];
                line[x * 4 + 1] = rp[bpl + x];
                line[x * 4 + 2] = rp[2 * bpl + x];
                line[x * 4 + 3] = 0xFF;
            }
        }
        return img;
    }

    return {}; // unsupported bit/plane combination
}

} // namespace pof::viewer
