#ifndef CORE_GRAPHICS_SURFACE_H
#define CORE_GRAPHICS_SURFACE_H

struct PglTexture;
struct TexTable;

/* A GS local-memory surface. A copy shares the address, but not ownership
   of the allocation. A viewport can override the full buffer dimensions. */
class Surface {
public:
    int base;
    int format;
    int width, height;
    int fieldMode; /* a PglFieldMode */
    int state;     /* a PglLineMask */
    int x, y, viewportWidth, viewportHeight;
    int displayEnabled;
    int ownsMemory;
    int hasViewport;
    int doubleHeight;

    Surface();
    ~Surface();
    Surface(const Surface &other) { operator=(other); }
    Surface &operator=(const Surface &other);
    Surface(int format, int width, int height);
    Surface(const Surface &other, int format);
    Surface &copyFrom(Surface *source, int magFilter, int minFilter);
    void deflickerFrom(Surface *source, int singlePass, float weight);
    void setBase(int address);
    void setFormat(int value) { format = value; }
    void setSize(int w, int h) { width = w; height = h; }
    void setState(int value) { state = value; }
    void setFieldMode(int mode);
    void setViewport(int x, int y, int width, int height);
    int getSize() const;
    int getDisplayHeight() const;
    void bindRead() const;
    void bindDraw() const;
    void bindDepth() const;
    void bindTexture() const;
    void getTexture(PglTexture *texture) const;
    void bindDisplay() const;
    void captureDrawBuffer();
    int allocate();
    int allocate(int size);
    void release();
    void readPixels(void *pixels, int format) const;
    void writePixels(const void *pixels, int format) const;
    void loadTextures(TexTable *table);
};

struct ViewBounds {
    float left, top, width, height, depth;
    void set(float zoom, float x, float y, float w, float h) {
        left = x;
        top = y;
        width = w;
        height = h;
        depth = zoom;
    }
};

#endif
