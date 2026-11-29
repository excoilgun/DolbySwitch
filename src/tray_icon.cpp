#include "tray_icon.h"

#include <objidl.h>
#include <gdiplus.h>

using namespace Gdiplus;

namespace {

// Segoe Fluent Icons (Windows 11) / Segoe MDL2 Assets (Windows 10) code points.
const wchar_t* Glyph(Profile p) {
    switch (p) {
        case Profile::Game: return L"\xE7FC";   // Game controller
        case Profile::Movie: return L"\xE714";  // Video
        case Profile::Music: return L"\xE8D6";  // Audio
        case Profile::Voice: return L"\xE720";  // Microphone
        case Profile::Custom1: return L"1";
        case Profile::Custom2: return L"2";
        case Profile::Custom3: return L"3";
        default: return L"\xE995";  // Volume
    }
}

void RoundedRect(GraphicsPath& path, REAL x, REAL y, REAL w, REAL h, REAL r) {
    REAL d = r * 2;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
}

}  // namespace

HICON MakeTrayIcon(Profile p, bool autoMode, UINT dpi) {
    int size = GetSystemMetricsForDpi(SM_CXSMICON, dpi);
    Bitmap bmp(size, size, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.Clear(Color(0, 0, 0, 0));

    const ProfileInfo* info = InfoOf(p);
    COLORREF c = info ? info->color : RGB(90, 90, 90);
    REAL s = static_cast<REAL>(size);

    GraphicsPath tile;
    RoundedRect(tile, 0.5f, 0.5f, s - 1, s - 1, s * 0.22f);
    SolidBrush fill(Color(255, GetRValue(c), GetGValue(c), GetBValue(c)));
    g.FillPath(&fill, &tile);

    bool digit = p >= Profile::Custom1 && p <= Profile::Custom3;
    FontFamily fluent(L"Segoe Fluent Icons");
    FontFamily mdl2(L"Segoe MDL2 Assets");
    FontFamily ui(L"Segoe UI");
    const FontFamily* family = digit ? &ui : (fluent.GetLastStatus() == Ok ? &fluent : &mdl2);
    Font font(family, s * (digit ? 0.62f : 0.56f), digit ? FontStyleBold : FontStyleRegular, UnitPixel);
    StringFormat fmt;
    fmt.SetAlignment(StringAlignmentCenter);
    fmt.SetLineAlignment(StringAlignmentCenter);
    SolidBrush white(Color(255, 255, 255, 255));
    RectF box(0, digit ? 0 : s * 0.02f, s, s);
    g.DrawString(Glyph(p), -1, &font, box, &fmt, &white);

    if (autoMode) {
        // Small "A" badge in the bottom-right corner.
        REAL b = s * 0.5f;
        SolidBrush badge(Color(255, 255, 255, 255));
        g.FillEllipse(&badge, s - b, s - b, b, b);
        Font badgeFont(&ui, b * 0.78f, FontStyleBold, UnitPixel);
        SolidBrush text(Color(255, GetRValue(c), GetGValue(c), GetBValue(c)));
        RectF bbox(s - b, s - b + b * 0.02f, b, b);
        g.DrawString(L"A", -1, &badgeFont, bbox, &fmt, &text);
    }

    HICON icon = nullptr;
    bmp.GetHICON(&icon);
    return icon;
}
