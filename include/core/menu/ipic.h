#ifndef GT3_CORE_MENU_IPIC_H
#define GT3_CORE_MENU_IPIC_H

namespace gt2k_menu {

struct IpicHeader {
    unsigned char magic[4];
    int compressedSize;
    short width;
    short height;
    unsigned char reserved[4];
    unsigned char format;
} __attribute__((packed));

struct IpicArchiveEntry {
    int offset;
    char name[28];
};

struct IpicArchiveHeader {
    unsigned int magic;
    int count;
    IpicArchiveEntry entries[1];
};

class Ipic {
protected:
    const void *m_data;
    int m_compressedSize;
    int m_uncompressedSize;
    int m_width;
    int m_height;
    int m_format;

public:
    Ipic();
    virtual ~Ipic();

    void set(const void *data);
    void decode(void *dest);

    int getUncompressedSize() const { return m_uncompressedSize; }
    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
};

class IpicArchive {
protected:
    const unsigned char *m_base;
    int m_count;
    const IpicArchiveEntry *m_entries;

public:
    explicit IpicArchive(const void *archiveData);
    virtual ~IpicArchive();

    bool find(Ipic *out, const char *name);
    bool getAt(Ipic *out, int index);
    const char *getName(int index);
};

} // namespace gt2k_menu

#endif
