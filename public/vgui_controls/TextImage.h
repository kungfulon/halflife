#ifndef VGUI_TEXTIMAGE_H
#define VGUI_TEXTIMAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Image.h"
#include "vgui/ILocalize.h"
#include "UtlVector.h"

namespace vgui2
{
	class TextImage : public Image
	{
	private:
		wchar_t * _utext;
		short int _textBufferLen;
		short int _textLen;
		HFont _font;
		HFont _fallbackFont;
		int _drawWidth;
		StringIndex_t _unlocalizedTextSymbol;
		wchar_t * m_pwszEllipsesPosition;
		bool m_bRecalculateTruncation : 1;
		bool m_bWrap : 1;
		bool m_bUseFallbackFont : 1;
		bool m_bRenderUsingFallbackFont : 1;
		CUtlVector<wchar_t*> m_LineBreaks;
	public:
		TextImage( const char * arg1 );
		TextImage( const wchar_t * arg1 );
		virtual ~TextImage(  );
		virtual void SetText( const char * arg1 );
		virtual void SetText( const wchar_t * arg1 );
		virtual void GetText( char * arg1, int arg2 );
		virtual void GetText( wchar_t * arg1, int arg2 );
		virtual void GetUnlocalizedText( char * arg1, int arg2 );
		virtual StringIndex_t GetUnlocalizedTextSymbol(  );
		virtual void SetFont( HFont arg1 );
		virtual HFont GetFont(  );
		void SetDrawWidth( int arg1 );
		void GetDrawWidth( int & arg1 );
		void ResizeImageToContent(  );
		void ResizeImageToContentMaxWidth( int arg1 );
		virtual void SetSize( int arg1, int arg2 );
		virtual void GetContentSize( int & arg1, int & arg2 );
		virtual void Paint(  );
		void SetWrap( bool arg1 );
		void RecalculateNewLinePositions(  );
		void SetUseFallbackFont( bool arg1, HFont arg2 );
		static void DrawTruncatedText( HFont arg1, wchar_t * arg2, int arg3 );
	protected:
		void SizeText( wchar_t * arg1, int arg2 );
		virtual void GetTextSize( int & arg1, int & arg2 );
	private:
		void RecalculateEllipsesPosition(  );
	};
}

#endif // VGUI_TEXTIMAGE_H
