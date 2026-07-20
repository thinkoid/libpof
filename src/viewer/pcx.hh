// -*- mode: c++; -*-

#pragma once

#include <QImage>

class QByteArray;

namespace pof::viewer {

// Decode a ZSoft PCX image (the FS2 retail texture format: 8-bit palettized,
// RLE-encoded, with a 256-colour palette at the tail). 24-bit planar PCX is
// handled too, for completeness. Returns a null QImage on malformed input.
//
// Qt6 ships no PCX handler, so we decode it ourselves; PNG/TGA and the rest
// still go through Qt's own loaders.
QImage decode_pcx(const QByteArray &bytes);

} // namespace pof::viewer
