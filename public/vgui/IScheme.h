#ifndef VGUI_ISCHEME_H
#define VGUI_ISCHEME_H
#ifdef _WIN32
#pragma once
#endif

#include "interface.h"
#include "ISurface.h"
namespace vgui2 { typedef unsigned long HScheme; class IImage; class IBorder; }

namespace vgui2
{
	class IScheme : public IBaseInterface
	{
	public:
		virtual const char * GetResourceString( const char * ) = 0;
		virtual IBorder * GetBorder( const char * ) = 0;
		virtual HFont GetFont( const char *, bool ) = 0;
		virtual Color GetColor( const char *, Color ) = 0;
		virtual HFont GetFontEx( const char *, bool, bool ) = 0;
		virtual ~IScheme() {}
	};

	class ISchemeManager : public IBaseInterface
	{
	public:
		virtual HScheme LoadSchemeFromFile( const char *, const char * ) = 0;
		virtual void ReloadSchemes(  ) = 0;
		virtual HScheme GetDefaultScheme(  ) = 0;
		virtual HScheme GetScheme( const char * ) = 0;
		virtual IImage * GetImage( const char *, bool ) = 0;
		virtual HTexture GetImageID( const char *, bool ) = 0;
		virtual IScheme * GetIScheme( HScheme ) = 0;
		virtual void Shutdown( bool ) = 0;
		virtual int GetProportionalScaledValue( int ) = 0;
		virtual int GetProportionalNormalizedValue( int ) = 0;
		virtual float GetProportionalScale(  ) = 0;
		virtual int GetHDProportionalScaledValue( int ) = 0;
		virtual int GetHDProportionalNormalizedValue( int ) = 0;
		virtual ~ISchemeManager() {}
	};

}

#define VGUI_SCHEME_INTERFACE_VERSION "VGUI_Scheme009"

#endif // VGUI_ISCHEME_H
