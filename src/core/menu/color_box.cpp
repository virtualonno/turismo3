#define GT3_EMIT_SMART_INDEX_VTABLE
#include "core/menu/operator_base.h"
#include "core/menu/smart_index.h"

namespace gt2k_menu {
typedef char SmartIndexIntComplete[sizeof(SmartIndexT<int>)];
}
#include "core/menu/operator_list.h"
#include "core/graphics/pgl.h"
#include "core/hud/hud_texture.h"
#include "core/menu/menu_color.h"
#include "core/menu/object.h"
#include "core/menu/page_resources.h"
#include "core/system/video_mode.h"

extern void playMenuSe(int soundId);
extern "C" {
const void *findPageItemResourceTexture__FUiUi(const void *res, const void *def);
}

namespace gt2k_menu {

struct ColorBoxPad {
    unsigned char pad00[0xc8];
    int prev;
    int next;
};

struct ColorBoxInput {
    unsigned char pad00[0xa14];
    ColorBoxPad *pad;
    unsigned char padA18[0xae4 - 0xa18];
    int locked;
};

struct ColorBoxHost {
    unsigned char pad00[0x284];
    ColorBoxInput *input;
};

class ColorBox : public Item {
    void *m_owner;
    const unsigned int *m_palette;
    int m_count;
    SmartIndexT<int> m_index;
    ColorBoxInput *m_input;
    void (*m_onChange)(void *, int);
    float m_pulse;

public:
    ColorBox(void *owner, const unsigned int *colors, int count,
             ColorBoxInput *input, void (*onChange)(void *, int),
             int data, int arg);
    virtual void onUpdate();
    virtual void onDraw();
};

static inline void setColorBoxCorner(ColorBox *box, int idx, unsigned int rgba) {
    MenuColor c(rgba);
    reinterpret_cast<MenuColor *>(&box->m_colors[idx])->copyFrom(&c);
}

ColorBox::ColorBox(void *owner, const unsigned int *colors, int count,
                   ColorBoxInput *input, void (*onChange)(void *, int),
                   int data, int arg)
    : Item(data, arg), m_owner(owner), m_palette(colors), m_count(count),
      m_input(input), m_onChange(onChange), m_pulse(1.0f) {
    m_index.setRange(0, m_count);
    m_index.setValue(0);
    m_index.setClamp(ClampIndex);
}

static inline int moveIndex(SmartIndexT<int> *idx, int delta) {
    return idx->move(delta);
}

void ColorBox::onUpdate() {
    if (m_input->locked > 0) {
        return;
    }
    Transitive::onUpdate();
    const float step = 2.0f / VideoFrameRate;
    m_pulse -= step;
    if (m_pulse < 0.0f) {
        m_pulse = 1.0f;
    }
    ColorBoxPad *pad = m_input->pad;
    int moved = 0;
    if (pad->prev) {
        moved = moveIndex(&m_index, -1);
    } else if (pad->next) {
        moved = moveIndex(&m_index, 1);
    }
    if (moved) {
        playMenuSe(3);
        m_pulse = 1.0f;
    }
    m_onChange(m_owner, m_index.rawValue());
}

void ColorBox::onDraw() {
    if (*reinterpret_cast<const int *>(reinterpret_cast<const unsigned char *>(this) + 0xe4) == 0) {
        return;
    }
    MenuSpring &sy = m_posY;
    float oldY = sy.position;
    sy.setPosition(oldY - (m_scaleY + 2.5f) * static_cast<float>(m_count));
    for (int i = 0; i < m_count; i++) {
        pglEnable(6);
        pglAlphaFunc(68, 1.0f);
        unsigned int col = m_palette[i];
        setColorBoxCorner(this, 0, col);
        setColorBoxCorner(this, 1, col);
        setColorBoxCorner(this, 2, col);
        setColorBoxCorner(this, 3, col);
        Item::onDraw();
        if (i == m_index.rawValue()) {
            pglEnable(6);
            pglAlphaFunc(72, 1.0f);
            float *v = allocateHudVertices(3);
            MenuSpring &sx = m_posX;
            float w = m_scaleX * 0.5f;
            float cx = sx.position - m_scaleX;
            v[1] = sy.position - m_scaleY * 0.5f;
            v[0] = cx - w * 0.5f;
            v[2] = 0.0f;
            v[4] = sy.position - m_scaleY * 0.5f;
            v[3] = cx + w * 0.5f;
            v[5] = 0.0f;
            v[7] = sy.position + m_scaleY * 0.5f;
            v[6] = cx - w * 0.5f;
            v[8] = 0.0f;
            v[10] = sy.position + m_scaleY * 0.5f;
            v[9] = cx + w * 0.5f;
            v[11] = 0.0f;
            pglColor4f(m_pulse, m_pulse, m_pulse, 1.0f);
            submitHudStrip(v, 0, 0, 0, 4);
        }
        sy.position += m_scaleY + 2.5f;
    }
    m_posY.setPosition(oldY);
}

Item *createColorBox(ColorBoxHost *owner, PageResources *res, int,
                     const void *def,
                     const unsigned int *(*getColors)(int *outCount),
                     void (*onChange)(void *, int)) {
    const void *tex = findPageItemResourceTexture__FUiUi(res, def);
    int count;
    const unsigned int *colors = getColors(&count);
    ColorBoxInput *input = owner->input;
    ColorBox *box = new ColorBox(owner, colors, count, input, onChange,
                                 reinterpret_cast<int>(def),
                                 reinterpret_cast<int>(tex));
    reinterpret_cast<float *>(box)[6] =
        reinterpret_cast<const float *>(def)[0x4c / 4];
    return box;
}

} // namespace gt2k_menu
