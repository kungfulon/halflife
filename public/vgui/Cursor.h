#ifndef VGUI_CURSOR_H
#define VGUI_CURSOR_H
#ifdef _WIN32
#pragma once
#endif

namespace vgui2
{
	enum CursorCode
	{
		dc_user = 0,
		dc_none = 1,
		dc_arrow = 2,
		dc_ibeam = 3,
		dc_hourglass = 4,
		dc_waitarrow = 5,
		dc_crosshair = 6,
		dc_up = 7,
		dc_sizenwse = 8,
		dc_sizenesw = 9,
		dc_sizewe = 10,
		dc_sizens = 11,
		dc_sizeall = 12,
		dc_no = 13,
		dc_hand = 14,
		dc_blank = 15,
		dc_last = 16,
	};
}

#endif // VGUI_CURSOR_H
