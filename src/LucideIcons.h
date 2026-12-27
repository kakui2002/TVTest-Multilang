#ifndef TVTEST_LUCIDE_ICONS_H
#define TVTEST_LUCIDE_ICONS_H

namespace TVTest
{

bool DrawLucideCommandIcon(HDC hdc, const RECT &Rect, int Command, COLORREF Color, BYTE Opacity);
bool DrawLucideCaptionIcon(HDC hdc, const RECT &Rect, int Kind, COLORREF Color);
bool DrawLucideSettingsIcon(HDC hdc, const RECT &Rect, int Page, COLORREF Color);

}

#endif
