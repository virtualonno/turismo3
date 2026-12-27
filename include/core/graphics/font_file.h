#ifndef CORE_GRAPHICS_FONT_FILE_H
#define CORE_GRAPHICS_FONT_FILE_H

#include "core/graphics/text_state.h"

struct TexTable;

/* One named font of a font file. The text writer reads the same record as a
   FontMetrics. */
struct FontRecord {
    const char *name;
    FontGlyph *glyphs;
    unsigned short first, last;
    unsigned char reserved[16];
    TexTable *textures;
};

/* A font file. The address is where its stored pointers are valid. */
struct FontGroup {
    unsigned magic, address;
    char *names;
    unsigned reserved;
    unsigned short count;
    FontRecord **entries;
    TexTable **textures;
};

/* The font file of the two-byte characters, with a palette of 16 colors for every font. */
struct TextBuffer {
    unsigned magic, address;
    char *names;
    unsigned reserved;
    unsigned short count, flags;
    WideFont **fonts;
    unsigned char *palettes;
};

/* Both move the stored pointers from the file's previous address to its new one. */
FontGroup *relocateFontGroup(FontGroup *group);
TextBuffer *relocateTextBuffer(TextBuffer *buffer);

#endif
