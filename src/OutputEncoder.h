// OutputEncoder.h -- the two eyes drawn for a display that is not a Leia SR one:
// anaglyph for coloured glasses, side by side or top and bottom for a 3D TV (or a
// Zondision display or the abxylute 3D One, which weave side by side themselves), and row / column /
// checkerboard interleaving for passive and DLP 3D displays. SRWeaver uses it in
// place of the SR weave, from the same side-by-side picture, into the same back
// buffer: everything before it (capture, conversion, look-around) is unchanged.
#pragma once

#include "Common.h"
#include <d3d11.h>

namespace srw
{
    class OutputEncoder
    {
    public:
        OutputEncoder() = default;
        ~OutputEncoder() { Release(); }

        bool Create(ID3D11DeviceContext* context);
        void Release();
        bool IsReady() const { return m_ps != nullptr; }

        // How: the output (any but SR; Zondision as SetZondisionLayout says), the
        // anaglyph's colours and style (Settings OutputAnaColours / OutputAnaStyle)
        // and the eyes swapped.
        void SetOptions(DisplayOutput output, int anaColours, int anaStyle, bool swapEyes);
        // The picture to draw from: side by side (left | right, each perEyeWidth wide),
        // or with topBottom, left over right (each perEyeWidth wide, height high).
        void SetInput(ID3D11ShaderResourceView* srv, int perEyeWidth, int height, bool topBottom = false);
        // What a Zondision device is sent (ZLayout). For ColourDepth the input is a
        // picture beside its depth map: depthLeft, the depth map is the left half;
        // blackNear, black is near in it (the display wants white near).
        struct ZLayout { enum { SideBySide, TopBottom, Rows, Alternate, ColourDepth }; };
        void SetZondisionLayout(int layout, bool depthLeft = false, bool blackNear = false);
        // The abxylute 3D One: the part of the screen the picture is for (a window's place on
        // it), its corner and size as shares of the screen's; black round it. 0 0 1 1: all.
        void SetPicturePlace(float x, float y, float w, float h) { m_place[0] = x; m_place[1] = y; m_place[2] = w; m_place[3] = h; }
        // The abxylute 3D One: the left eye in both halves, with a pattern too faint to be
        // seen: two halves plainly alike, for as long as AstraDepth3D looks whether the
        // picture is side by side (main.cpp, UpdateAstra3D).
        void SetSameEyes(bool on) { m_same = on; }
        // Black instead of the picture (while a display switches mode).
        void SetBlack(bool on) { m_black = on; }
        int EyeWidth() const { return m_eyeW; }
        int EyeHeight() const { return m_h; }
        // Drawn into the bound render target, over the viewport set (the renderer's).
        // originX / originY: where the render target's pixel (0, 0) is on its
        // display, in pixels from the display's top left -- so the interleaved rows
        // and columns line up with the display's own.
        void Draw(int originX, int originY);

    private:
        void Fill();

        ID3D11DeviceContext*      m_ctx = nullptr;   // not owned
        ID3D11VertexShader*       m_vs  = nullptr;
        ID3D11PixelShader*        m_ps  = nullptr;
        ID3D11Buffer*             m_cb  = nullptr;
        ID3D11SamplerState*       m_smp = nullptr;
        ID3D11ShaderResourceView* m_srv = nullptr;   // not owned (the caller's, as SetInputView)
        int                       m_eyeW = 0, m_h = 0;
        DisplayOutput             m_output = DisplayOutput::Anaglyph;
        int                       m_anaColours = 0, m_anaStyle = 0;
        bool                      m_swap = false;
        bool                      m_dirty = true;
        bool                      m_inTab = false;
        int                       m_zLayout = 0;
        bool                      m_depthLeft = false, m_blackNear = false;
        bool                      m_black = false, m_field = false;
        int                       m_mode = 0;
        float                     m_place[4] = { 0, 0, 1, 1 };
        bool                      m_same = false;
        float                     m_cbData[40] = {};
    };
}
