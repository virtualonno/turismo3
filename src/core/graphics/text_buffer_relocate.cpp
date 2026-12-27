#include "core/graphics/font_display.h"
#include "core/graphics/rebase.h"

TextBuffer *relocateTextBuffer(TextBuffer *buffer) {
    int delta = (unsigned)buffer - buffer->address;
    if (delta == 0) return buffer;
    buffer->address = (unsigned)buffer;
    REBASE_BYTES(buffer->names);
    if (buffer->fonts) {
        REBASE(WideFont **, buffer->fonts);
        for (int i = 0; i < buffer->count; ++i) {
            if (buffer->fonts[i]) {
                REBASE(WideFont *, buffer->fonts[i]);
                REBASE_BYTES(buffer->fonts[i]->images);
                REBASE_OPTIONAL(const unsigned short *, buffer->fonts[i]->imageIndex);
                REBASE_BYTES(buffer->fonts[i]->secondaryTable);
            }
        }
    }
    REBASE_BYTES(buffer->palettes);
    return buffer;
}
