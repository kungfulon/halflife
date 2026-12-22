#ifndef VGUI_MEMORYBITMAP_H
#define VGUI_MEMORYBITMAP_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/IImage.h"
#include "vgui/ISurface.h"

namespace vgui2
{
	class MemoryBitmap : public IImage
	{
	public:
		MemoryBitmap( unsigned char *texture, int wide, int tall );
		virtual ~MemoryBitmap();

		virtual void Paint();
		virtual void GetSize( int &wide, int &tall );
		virtual void GetContentSize( int &wide, int &tall );
		virtual void SetPos( int x, int y );
		virtual void SetSize( int x, int y );
		virtual void SetColor( Color col );

		void ForceUpload( unsigned char *texture, int wide, int tall );
		HCursor GetID();
		const char *GetName();
		bool IsValid() { return _valid; }

	private:
		HTexture _id;
		bool _uploaded;
		bool _valid;
		unsigned char *_texture;
		int _pos[2];
		Color _color;
		int _w, _h;
	};
}

#endif // VGUI_MEMORYBITMAP_H
