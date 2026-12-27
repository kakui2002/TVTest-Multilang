#ifndef TVTEST_LAYOUT_METRICS_H
#define TVTEST_LAYOUT_METRICS_H

namespace TVTest
{

// Golden ratio used only for default splits and spacing steps.
// Video stays 16:9. A saved panel width or window size wins.
inline constexpr double GoldenRatio = 1.6180339887;

inline int GoldenPanelWidth(int WindowWidth)
{
	if (WindowWidth <= 0)
		return 0;
	return static_cast<int>(WindowWidth * (1.0 - 1.0 / GoldenRatio) + 0.5);
}

inline int GoldenSpace(int Step, int DPI)
{
	double Value = 8.0;
	for (int i = 0; i < Step; i++)
		Value *= GoldenRatio;
	const int Logical = static_cast<int>(Value + 0.5);
	if (DPI <= 0)
		DPI = 96;
	return (Logical * DPI + 48) / 96;
}

}

#endif
