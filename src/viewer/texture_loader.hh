// -*- mode: c++; -*-

#pragma once

#include <QHash>
#include <QStringList>

class QImage;

namespace pof::viewer {

// Resolves and decodes model textures from disk. POF stores bare texture names
// (no path, no extension, inconsistent case); we index the model's search dirs
// once and match names case-insensitively, trying the usual extensions. PCX is
// decoded here (Qt has no handler); other formats go through Qt's own loaders.
class texture_loader_t
{
public:
    // Re-scan these directories and build the case-insensitive name index.
    void set_search_paths(const QStringList &dirs);

    // Decode the texture named `name` (no extension). Null image if not found.
    QImage load(const QString &name) const;

private:
    // lowercased "name.ext" -> absolute path
    QHash< QString, QString > m_index;
};

} // namespace pof::viewer
