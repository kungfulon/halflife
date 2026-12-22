#ifndef VGUI_BORDER_H
#define VGUI_BORDER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/IBorder.h"
#include "color.h"

namespace vgui2
{
	class Border : public IBorder
	{
	public:
		Border();
		~Border();

		virtual void Paint( VPANEL panel );
		virtual void Paint( int x, int y, int wide, int tall );
		virtual void Paint( int x, int y, int wide, int tall, int breakSide, int breakStart, int breakEnd );
		virtual void SetInset( int left, int top, int right, int bottom );
		virtual void GetInset( int &left, int &top, int &right, int &bottom );
		virtual void ApplySchemeSettings( IScheme *pScheme, KeyValues *inResourceData );
		virtual const char *GetName();
		virtual void SetName( const char *name );

	protected:
		int _inset[4];

	private:
		Border( Border & );
		void ParseSideSettings( int side_index, KeyValues *inResourceData, IScheme *pScheme );

		char *_name;
		struct line_t
		{
			Color col;
			int startOffset;
			int endOffset;
		};

		struct side_t
		{
			int count;
			line_t *lines;
		};
		side_t _sides[4];
	};
}

#endif // VGUI_BORDER_H
