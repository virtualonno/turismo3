#ifndef GT3_CORE_MENU_MPEG_IMAGE_OPS_H
#define GT3_CORE_MENU_MPEG_IMAGE_OPS_H

namespace gt2k_menu {

class Ipic;

class MpegImageOps {
public:
    unsigned char itemHeader[0x28];
    float m_posX;
    unsigned char posXTail[0x34 - 0x2c];
    float m_posY;
    float m_scaleX;
    float m_scaleY;
    unsigned char drawableState[0x100 - 0x40];
    float m_u;
    float m_v;
    float m_w;
    float m_h;
    int m_flags;
    void *m_imageBuffer;
    int m_width;
    int m_height;

    void setIpic(Ipic *ipic);
    void buildMpegUv(float *out) const;
    void buildPow2Uv(float *out, int w, int h) const;
    void onUpdate();
    void drawIpic();
    void onDraw();
    void setUv(float u, float v, float w, float h);
};

} // namespace gt2k_menu

#endif
