#include "presentation/card_atlas.hpp"
#include "game/game.hpp"
#include "drawing_session.hpp"

namespace app {
// Rasterize once at startup. Each sprite occupies a 200 x 280 cell.

std::vector<unsigned> make_cards() {
    DrawingSession session;
    using namespace Gdiplus;
    std::vector<unsigned> pixels(atlas_size * atlas_size);
    Bitmap bmp(atlas_size, atlas_size, atlas_size * 4, PixelFormat32bppARGB, reinterpret_cast<BYTE*>(pixels.data()));
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    Font rank(L"Segoe UI", 44, FontStyleBold, UnitPixel), symbol(L"Segoe UI Symbol", 43, FontStyleRegular, UnitPixel),
        large(L"Segoe UI Symbol", 108, FontStyleRegular, UnitPixel);
    StringFormat center;
    center.SetAlignment(StringAlignmentCenter);
    center.SetLineAlignment(StringAlignmentCenter);
    SolidBrush ivory(Gdiplus::Color(255, 252, 246)), navy(Gdiplus::Color(25, 55, 86)),
        gold(Gdiplus::Color(239, 197, 116)), ghost(Gdiplus::Color(105, 236, 245, 222));
    Pen trim(Gdiplus::Color(237, 197, 121), 3.f);
    Pen weave(Gdiplus::Color(54, 96, 129), 2.f);
    GraphicsPath outline;
    outline.AddArc(2, 2, 26, 26, 180, 90);
    outline.AddArc(172, 2, 26, 26, 270, 90);
    outline.AddArc(172, 252, 26, 26, 0, 90);
    outline.AddArc(2, 252, 26, 26, 90, 90);
    outline.CloseFigure();
    for (int i = 0; i <= ace; ++i) {
        g.ResetTransform();
        g.TranslateTransform(float(i % 10 * 200), float(i / 10 * 280));
        if (i >= recycle) {
            g.DrawString(i == ace ? L"A" : L"\u21BB", -1, i == ace ? &rank : &large, PointF(100, 140), &center, &ghost);
            continue;
        }
        g.FillPath(&ivory, &outline);
        if (i == back) {
            g.FillRectangle(&navy, 9, 9, 182, 262);
            g.SetClip(Gdiplus::Rect(16, 16, 168, 248));
            for (int x = -260; x < 460; x += 24) {
                g.DrawLine(&weave, x, 0, x + 280, 280);
                g.DrawLine(&weave, x, 0, x - 280, 280);
            }
            g.ResetClip();
            g.DrawRectangle(&trim, 15, 15, 170, 250);
            for (int r : {54, 42, 14}) {
                Gdiplus::Point pts[] = {{100, 140 - r}, {100 + r * 3 / 4, 140}, {100, 140 + r}, {100 - r * 3 / 4, 140}};
                g.FillPolygon(r == 14 ? &gold : &navy, pts, 4);
                g.DrawPolygon(&trim, pts, 4);
            }
            continue;
        }
        klondike::Card c{i};
        SolidBrush ink(c.red() ? Gdiplus::Color(196, 52, 62) : Gdiplus::Color(26, 43, 56));
        const wchar_t* suits[] = {L"\u2660", L"\u2665", L"\u2663", L"\u2666"};
        const wchar_t* ranks[] = {L"A", L"2", L"3", L"4", L"5", L"6", L"7", L"8", L"9", L"10", L"J", L"Q", L"K"};
        auto pip = suits[c.suit()];
        g.DrawString(pip, -1, &large, PointF(100, 137), &center, &ink);
        for (int j = 0; j < 2; ++j) {
            g.DrawString(ranks[c.rank() - 1], -1, &rank, PointF(c.rank() == 10 ? 37.f : 29.f, 29), &center, &ink);
            g.DrawString(pip, -1, &symbol, PointF(c.rank() == 10 ? 85.f : 67.f, 28), &center, &ink);
            g.TranslateTransform(200, 280);
            g.RotateTransform(180);
        }
    }
    g.Flush(FlushIntentionSync);
    return pixels;
}
}
