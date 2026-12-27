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

int ZoomPercent(int Command)
{
	switch (Command) {
	case CM_ZOOM_20: return 20;
	case CM_ZOOM_25: return 25;
	case CM_ZOOM_33: return 33;
	case CM_ZOOM_50: return 50;
	case CM_ZOOM_66: return 66;
	case CM_ZOOM_75: return 75;
	case CM_ZOOM_100: return 100;
	case CM_ZOOM_150: return 150;
	case CM_ZOOM_200: return 200;
	case CM_ZOOM_250: return 250;
	case CM_ZOOM_300: return 300;
	default: return 0;
	}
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
	const int Percent = ZoomPercent(Command);

	if (Percent > 0) {
		TCHAR szText[8];
		StringFormat(szText, TEXT("{}"), Percent);
		RECT rc = Rect;
		::DrawText(hdc, szText, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		return;
	}

	switch (Command) {
	case CM_ZOOMMENU:
		::Ellipse(hdc, L + S, T + S, Rect.right - S * 2, Rect.bottom - S * 2);
		StrokeLine(hdc, Rect.right - S * 2, Rect.bottom - S * 2, Rect.right - S, Rect.bottom - S);
		break;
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
	case CM_STATUSBAR:
		StrokeLine(hdc, L + S, Rect.bottom - S, Rect.right - S, Rect.bottom - S);
		StrokeLine(hdc, L + S, Rect.bottom - S * 2, Rect.right - S, Rect.bottom - S * 2);
		break;
	case CM_CAPTURE:
	case CM_SAVEIMAGE:
		::RoundRect(hdc, L + S, T + S * 2, Rect.right - S, Rect.bottom - S, S, S);
		::Ellipse(hdc, CX - S, CY - S / 2, CX + S, CY + S);
		break;
	default:
		::RoundRect(hdc, L + S, T + S, Rect.right - S, Rect.bottom - S, S, S);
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

	const COLORREF DrawColor = Opacity == 255 ? Color : MixColor(Color, RGB(128, 128, 128), Opacity);
	const HPEN hPen = ::CreatePen(PS_SOLID, std::max(1, Width / 14), DrawColor);
	const HGDIOBJ hOldPen = ::SelectObject(hdc, hPen);
	const HGDIOBJ hOldBrush = ::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));
	const COLORREF OldText = ::SetTextColor(hdc, DrawColor);
	const int OldBk = ::SetBkMode(hdc, TRANSPARENT);
	DrawGlyph(hdc, Rect, Command);
	::SetBkMode(hdc, OldBk);
	::SetTextColor(hdc, OldText);
	::SelectObject(hdc, hOldBrush);
	::SelectObject(hdc, hOldPen);
	::DeleteObject(hPen);
	return true;
}

bool DrawLucideSettingsIcon(HDC hdc, const RECT &Rect, int Page, COLORREF Color)
{
	static const int PageCommand[] = {
		CM_OPTIONS, CM_FULLSCREEN, CM_DISABLEVIEWER, CM_STATUSBAR,
		CM_STATUSBAR, CM_PANEL, CM_PROGRAMGUIDE, CM_PANEL,
		CM_ALWAYSONTOP, CM_CAPTURE, CM_CHANNELDISPLAY, CM_ZOOMMENU,
		CM_OPTIONS, CM_STATUSBAR, CM_OPTIONS, CM_CAPTURE,
		CM_OPTIONS, CM_CHANNELDISPLAY, CM_PROGRAMGUIDE, CM_OPTIONS,
		CM_PANEL, CM_STATUSBAR
	};
	const int Command = (Page >= 0 && Page < static_cast<int>(sizeof(PageCommand) / sizeof(PageCommand[0]))) ? PageCommand[Page] : CM_OPTIONS;
	return DrawLucideCommandIcon(hdc, Rect, Command, Color, 255);
}

bool DrawLucideCaptionIcon(HDC hdc, const RECT &Rect, int Kind, COLORREF Color)
{
	if (hdc == nullptr)
		return false;

	const int L = Rect.left;
	const int T = Rect.top;
	const int R = Rect.right;
	const int B = Rect.bottom;
	const int S = std::max(2, (R - L) / 5);
	const HPEN hPen = ::CreatePen(PS_SOLID, 1, Color);
	const HGDIOBJ hOldPen = ::SelectObject(hdc, hPen);
	const HGDIOBJ hOldBrush = ::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));

	switch (Kind) {
	case 0:
		StrokeLine(hdc, L + S, (T + B) / 2, R - S, (T + B) / 2);
		break;
	case 1:
		::Rectangle(hdc, L + S, T + S, R - S, B - S);
		break;
	case 2:
		::Rectangle(hdc, L + S + 2, T + S, R - S, B - S - 2);
		::Rectangle(hdc, L + S, T + S + 2, R - S - 2, B - S);
		break;
	case 3:
		StrokeLine(hdc, L + S, T + S * 2, L + S, T + S);
		StrokeLine(hdc, L + S, T + S, L + S * 2, T + S);
		StrokeLine(hdc, R - S, T + S * 2, R - S, T + S);
		StrokeLine(hdc, R - S, T + S, R - S * 2, T + S);
		StrokeLine(hdc, L + S, B - S * 2, L + S, B - S);
		StrokeLine(hdc, L + S, B - S, L + S * 2, B - S);
		StrokeLine(hdc, R - S, B - S * 2, R - S, B - S);
		StrokeLine(hdc, R - S, B - S, R - S * 2, B - S);
		break;
	case 4:
		StrokeLine(hdc, L + S, T + S, R - S, B - S);
		StrokeLine(hdc, R - S, T + S, L + S, B - S);
		break;
	}

	::SelectObject(hdc, hOldBrush);
	::SelectObject(hdc, hOldPen);
	::DeleteObject(hPen);
	return true;
}

}
