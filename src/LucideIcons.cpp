#include "stdafx.h"
#include "LucideIcons.h"
#include "resource.h"
#include "Util.h"

namespace TVTest
{

namespace
{

void StrokeLine(HDC hdc, int x1, int y1, int x2, int y2)
{
	::MoveToEx(hdc, x1, y1, nullptr);
	::LineTo(hdc, x2, y2);
}

void DrawGlyph(HDC hdc, const RECT &Rect, int Command)
{
	const int L = Rect.left;
	const int T = Rect.top;
	const int W = Rect.right - Rect.left;
	const int H = Rect.bottom - Rect.top;
	const int CX = L + W / 2;
	const int CY = T + H / 2;
	const int S = std::max(2, std::min(W, H) / 6);

	switch (Command) {
	case CM_FULLSCREEN:
		StrokeLine(hdc, L + S, T + S * 2, L + S, T + S);
		StrokeLine(hdc, L + S, T + S, L + S * 2, T + S);
		StrokeLine(hdc, Rect.right - S, T + S * 2, Rect.right - S, T + S);
		StrokeLine(hdc, Rect.right - S, T + S, Rect.right - S * 2, T + S);
		StrokeLine(hdc, L + S, Rect.bottom - S * 2, L + S, Rect.bottom - S);
		StrokeLine(hdc, L + S, Rect.bottom - S, L + S * 2, Rect.bottom - S);
		StrokeLine(hdc, Rect.right - S, Rect.bottom - S * 2, Rect.right - S, Rect.bottom - S);
		StrokeLine(hdc, Rect.right - S, Rect.bottom - S, Rect.right - S * 2, Rect.bottom - S);
		break;
	case CM_ALWAYSONTOP:
		::RoundRect(hdc, L + S, T + S * 2, Rect.right - S, Rect.bottom - S, S, S);
		StrokeLine(hdc, CX, T + S, CX, CY);
		StrokeLine(hdc, CX - S, T + S * 2, CX, T + S);
		StrokeLine(hdc, CX + S, T + S * 2, CX, T + S);
		break;
	case CM_DISABLEVIEWER:
		::RoundRect(hdc, L + S, T + S, Rect.right - S, Rect.bottom - S * 2, S, S);
		StrokeLine(hdc, CX - S, Rect.bottom - S, CX + S, Rect.bottom - S);
		StrokeLine(hdc, L + S, T + S, Rect.right - S, Rect.bottom - S * 2);
		break;
	case CM_PANEL:
		::RoundRect(hdc, L + S, T + S, Rect.right - S, Rect.bottom - S, S, S);
		StrokeLine(hdc, L + S * 3, T + S, L + S * 3, Rect.bottom - S);
		break;
	case CM_PROGRAMGUIDE:
		::RoundRect(hdc, L + S, T + S, Rect.right - S, Rect.bottom - S, S, S);
		StrokeLine(hdc, L + S, T + S * 2, Rect.right - S, T + S * 2);
		StrokeLine(hdc, L + S * 2, T + S, L + S * 2, T + S * 2);
		StrokeLine(hdc, Rect.right - S * 2, T + S, Rect.right - S * 2, T + S * 2);
		break;
	case CM_CHANNELDISPLAY:
		::RoundRect(hdc, L + S, T + S * 2, Rect.right - S, Rect.bottom - S, S, S);
		StrokeLine(hdc, CX - S, T + S, CX, T + S * 2);
		StrokeLine(hdc, CX + S, T + S, CX, T + S * 2);
		break;
	case CM_OPTIONS:
		::Ellipse(hdc, CX - S, CY - S, CX + S, CY + S);
		::Ellipse(hdc, CX - S * 2, CY - S * 2, CX + S * 2, CY + S * 2);
		break;
	default:
		if (Command >= CM_ZOOM_FIRST && Command <= CM_ZOOM_LAST) {
			::Ellipse(hdc, L + S, T + S, Rect.right - S * 2, Rect.bottom - S * 2);
			StrokeLine(hdc, Rect.right - S * 2, Rect.bottom - S * 2, Rect.right - S, Rect.bottom - S);
		} else {
			::RoundRect(hdc, L + S, T + S, Rect.right - S, Rect.bottom - S, S, S);
		}
		break;
	}
}

}

bool DrawLucideCommandIcon(HDC hdc, const RECT &Rect, int Command, COLORREF Color, BYTE Opacity)
{
	if (hdc == nullptr || Opacity == 0)
		return false;

	const int Width = Rect.right - Rect.left;
	const int Height = Rect.bottom - Rect.top;
	if (Width < 8 || Height < 8)
		return false;

	const COLORREF DrawColor = Opacity == 255 ? Color : MixColor(Color, RGB(0, 0, 0), Opacity);
	const HPEN hPen = ::CreatePen(PS_SOLID, std::max(1, Width / 14), DrawColor);
	const HGDIOBJ hOldPen = ::SelectObject(hdc, hPen);
	const HGDIOBJ hOldBrush = ::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));
	const int OldBk = ::SetBkMode(hdc, TRANSPARENT);
	DrawGlyph(hdc, Rect, Command);
	::SetBkMode(hdc, OldBk);
	::SelectObject(hdc, hOldBrush);
	::SelectObject(hdc, hOldPen);
	::DeleteObject(hPen);
	return true;
}

}
