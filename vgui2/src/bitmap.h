#ifndef VGUI_BITMAP_H
#define VGUI_BITMAP_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/IImage.h"
#include "vgui/ISurface.h"

namespace vgui2
{
	class Bitmap : public IImage
	{
	public:
		Bitmap( const char *filename, bool hardwareFiltered );
		virtual ~Bitmap();

		virtual void Paint();
		virtual void GetSize( int &wide, int &tall );
		virtual void GetContentSize( int &wide, int &tall );
		virtual void SetSize( int x, int y );
		virtual void SetPos( int x, int y );
		virtual void SetColor( Color col );
		virtual void SetAdditive( bool bAdditive ) { _additive = bAdditive; }

		void ForceUpload();
		HCursor GetID();
		const char *GetName();
		bool IsValid() { return _valid; }

	private:
		HTexture _id;
		bool _uploaded;
		bool _valid;
		char *_filename;
		int _pos[2];
		Color _color;
		bool _filtered;
		bool _additive;
		int wide, tall;
	};
}

#endif // VGUI_BITMAP_H
