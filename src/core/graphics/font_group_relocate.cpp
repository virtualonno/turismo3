#include "core/graphics/font_file.h"
#include "core/graphics/model_resource.h"

// Embedded addresses are relative to the file's former address. Null entries stay null.
#define REBASE(ptr) do { (ptr) = (__typeof__(ptr))((char *)(ptr) + delta); } while (0)
#define REBASE_OPTIONAL(ptr) do { if (ptr) REBASE(ptr); } while (0)

/* Relocates a loaded font file, then gives each font its own texture table. */
FontGroup *relocateFontGroup(FontGroup *group) {
    int delta = (unsigned)group - group->address;
    if (delta == 0) return group;
    group->address = (unsigned)group;
    REBASE_OPTIONAL(group->names);
    REBASE_OPTIONAL(group->textures);
    int i;
    for (i = 0; i < group->count; ++i) {
        REBASE(group->textures[i]);
        relocateTexture(group->textures[i]);
    }
    REBASE_OPTIONAL(group->entries);
    for (i = 0; i < group->count; ++i) {
        if (group->entries[i]) {
            REBASE(group->entries[i]);
            FontRecord *font = group->entries[i];
            REBASE_OPTIONAL(font->name);
            if (font->glyphs) {
                REBASE(font->glyphs);
                for (int j = 0, c = font->first; c <= font->last; ++j, ++c) {
                    REBASE_OPTIONAL(font->glyphs[j].leftProfile);
                    REBASE_OPTIONAL(font->glyphs[j].rightProfile);
                }
            }
            group->entries[i]->textures = group->textures[i];
        }
    }
    return group;
}

#undef REBASE
#undef REBASE_OPTIONAL
