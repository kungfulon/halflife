#ifndef VGUI_IIMAGE_H
#define VGUI_IIMAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "color.h"

namespace vgui2
{
	class IImage
	{
	public:
		virtual void Paint(  ) = 0;
		virtual void SetPos( int, int ) = 0;
		virtual void GetContentSize( int &, int & ) = 0;
		virtual void GetSize( int &, int & ) = 0;
		virtual void SetSize( int, int ) = 0;
		virtual void SetColor( Color ) = 0;
		virtual ~IImage() {}
		virtual void SetAdditive( bool ) = 0;
	};

}

#endif // VGUI_IIMAGE_H
