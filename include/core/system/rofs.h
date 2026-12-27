#ifndef CORE_SYSTEM_ROFS_H
#define CORE_SYSTEM_ROFS_H

struct RofsHeader;

/* The mounted directory of an archive file. */
struct RofsArchive {
    RofsHeader *header;
    void decrypt();
};

struct RofsMount : RofsArchive {
    unsigned currentDirectory;

    RofsMount() { header = 0; currentDirectory = 0; }

    /* What a failed path lookup returns. With no header, callers see it as unmounted. */
    static RofsMount unmounted;
};

/* A record in the directory. It starts with its name offset and type, then its
   sector and its sizes; a packed file has two sizes. */
struct RofsDirRef {
    RofsArchive *archive;
    unsigned offset;

    RofsDirRef(RofsArchive *arc);
    RofsDirRef(RofsArchive *arc, unsigned pos) : archive(arc), offset(pos) {}
    int type() const { return ((const unsigned char *)archive->header + offset)[3]; }
    unsigned word(int index) const { return *(const unsigned *)(4 * index + offset + (unsigned)archive->header); }
    bool isDirectory() const { return type() == 1; }
    bool isPacked() const { return type() == 2; }
    unsigned sector() const { return word(1); }
    unsigned storedSize() const { return isPacked() ? word(3) : word(2); }
    unsigned unpackedSize() const { return word(2); }
};

RofsDirRef lookupRofsPath(RofsMount *mount, const char *path);

#endif
