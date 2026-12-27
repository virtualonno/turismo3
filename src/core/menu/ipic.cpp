#include "core/menu/ipic.h"
#include "gt3/edition.h"

#include "core/movie/ipu_image.h"

#include <string.h>

namespace gt2k_menu {

// The Japanese release has no picture archive; its previews are ordinary menu items.
#if GT3_DUAL_MPEG_RPC

Ipic::Ipic() {}

Ipic::~Ipic() {}

void Ipic::set(const void *data) {
    const IpicHeader *hdr = (const IpicHeader *)data;
    m_data = data;
    m_width = hdr->width;
    m_height = hdr->height;
    m_compressedSize = hdr->compressedSize;
    m_uncompressedSize = m_width * m_height * 4;
    m_format = hdr->format;
}

void Ipic::decode(void *dest) {
    mpeg::decodeImage(static_cast<unsigned char *>(dest),
                      static_cast<mpeg::IpuImage *>(const_cast<void *>(m_data)));
}

IpicArchive::IpicArchive(const void *archiveData) {
    const IpicArchiveHeader *hdr = (const IpicArchiveHeader *)archiveData;
    m_count = hdr->count;
    m_entries = hdr->entries;
    m_base = (const unsigned char *)archiveData;
}

IpicArchive::~IpicArchive() {}

bool IpicArchive::find(Ipic *out, const char *name) {
    for (int i = 0; i < m_count; ++i) {
        if (strcmp(m_entries[i].name, name) == 0) {
            out->set(m_base + m_entries[i].offset);
            return true;
        }
    }
    return false;
}

bool IpicArchive::getAt(Ipic *out, int index) {
    if (index < m_count) {
        out->set(m_base + m_entries[index].offset);
        return true;
    }
    return false;
}

const char *IpicArchive::getName(int index) {
    if (index < m_count) {
        return m_entries[index].name;
    }
    return 0;
}

#endif

} // namespace gt2k_menu
