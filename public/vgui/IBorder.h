#ifndef VGUI_IBORDER_H
#define VGUI_IBORDER_H
#ifdef _WIN32
#pragma once
#endif

#include "VGUI.h"
class KeyValues;
namespace vgui2 { class IScheme; }

namespace vgui2
{
	class IBorder
	{
	public:
		enum sides_e
		{
			SIDE_LEFT = 0,
			SIDE_TOP = 1,
			SIDE_RIGHT = 2,
			SIDE_BOTTOM = 3,
		};

		virtual void Paint( VPANEL ) = 0;
		virtual void Paint( int, int, int, int ) = 0;
		virtual void Paint( int, int, int, int, int, int, int ) = 0;
		virtual void SetInset( int, int, int, int ) = 0;
		virtual void GetInset( int &, int &, int &, int & ) = 0;
		virtual void ApplySchemeSettings( IScheme *, KeyValues * ) = 0;
		virtual const char * GetName(  ) = 0;
		virtual void SetName( const char * ) = 0;
	};

}

#endif // VGUI_IBORDER_H
