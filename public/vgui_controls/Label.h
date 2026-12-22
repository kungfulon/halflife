#ifndef VGUI_LABEL_H
#define VGUI_LABEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "vgui/IImage.h"
#include "UtlVector.h"

namespace vgui2
{
	class Panel;
	class BuildGroup;
	class TextImage;
	class IImage;
	class Menu;
	class Button;
	class Label;
	class FrameButton;
	class FrameSystemButton;

	class Label : public Panel
	{
	public:
		class Label_RegisterMap
		{
		public:
			Label_RegisterMap() { Label::ChainToMap(); }
		};
		enum Alignment
		{
			a_northwest = 0,
			a_north = 1,
			a_northeast = 2,
			a_west = 3,
			a_center = 4,
			a_east = 5,
			a_southwest = 6,
			a_south = 7,
			a_southeast = 8,
		};
		enum Padding
		{
			Content = 8
		};
		enum EColorState
		{
			CS_NORMAL = 0,
			CS_DULL = 1,
			CS_BRIGHT = 2,
			CS_LIGHT = 3,
		};
	protected:
		class PanelMessageFunc_OnSetText
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnSetText() { InitVar(); }
		};
		class PanelMessageFunc_OnHotkeyPressed
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnHotkeyPressed() { InitVar(); }
		};
		class PanelMessageFunc_OnDialogVariablesChanged
		{
		public:
			static void InitVar();
			PanelMessageFunc_OnDialogVariablesChanged() { InitVar(); }
		};
	private:
		struct TImageInfo
		{
		public:
			IImage * image;
			short int offset;
			short int xpos;
			short int width;
		};
	public:
		Label_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnSetText m_OnSetText_register;
		PanelMessageFunc_OnHotkeyPressed m_OnHotkeyPressed_register;
		PanelMessageFunc_OnDialogVariablesChanged m_OnDialogVariablesChanged_register;
	private:
		Alignment _contentAlignment;
		TextImage * _textImage;
		CUtlVector<vgui2::Label::TImageInfo> _imageDar;
		int _textInset[2];
		Color _disabledFgColor1;
		Color _disabledFgColor2;
		Color _associateColor;
		int _textImageIndex;
		EColorState _textColorState;
		Panel * _associate;
		char * _associateName;
		char * _fontOverrideName;
		wchar_t _hotkey;
		bool m_bWrap;
		bool m_bProportionalScaleImages;
	public:
		static void AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
			int p1type, const char *p1name, int p2type, const char *p2name )
		{
			PanelMessageMap *map = FindOrAddPanelMessageMap( "Label" );
			MessageMapItem_t entry;
			entry.name = scriptname;
			entry.func = function;
			entry.numParams = paramCount;
			entry.firstParamType = (DataType_t)p1type;
			entry.firstParamName = p1name;
			entry.secondParamType = (DataType_t)p2type;
			entry.secondParamName = p2name;
			entry.nameSymbol = 0;
			entry.firstParamSymbol = 0;
			entry.secondParamSymbol = 0;
			map->entries.AddToTail( entry );
		}
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "Label" );
				map->pfnClassName = GetPanelClassName;
				if ( map )
				{
					map->baseMap = FindOrAddPanelMessageMap( "Panel" );
				}
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char *GetPanelClassName() { return "Label"; }
		static const char *GetPanelBaseClassName() { return "Panel"; }
		Label( Panel * arg1, const char * arg2, const char * arg3 );
		Label( Panel * arg1, const char * arg2, const wchar_t * arg3 );
		virtual ~Label(  );
		virtual void SetText( const char * arg1 );
		virtual void SetText( const wchar_t * arg1 );
		virtual void GetText( char * arg1, int arg2 );
		virtual void GetText( wchar_t * arg1, int arg2 );
		virtual void GetContentSize( int & arg1, int & arg2 );
		virtual void SetContentAlignment( Alignment arg1 );
		virtual void SetEnabled( bool arg1 );
		virtual void SetTextInset( int arg1, int arg2 );
		virtual void SetFgColor( Color arg1 );
		virtual Color GetFgColor(  );
		virtual void SetDisabledFgColor1( Color arg1 );
		virtual void SetDisabledFgColor2( Color arg1 );
		virtual Color GetDisabledFgColor1(  );
		virtual Color GetDisabledFgColor2(  );
		virtual void SetTextColorState( EColorState arg1 );
		virtual void SetFont( HFont arg1 );
		virtual HFont GetFont(  );
		virtual Panel * HasHotkey( wchar_t arg1 );
		virtual void SetHotkey( wchar_t arg1 );
		virtual void SetAssociatedControl( Panel * arg1 );
		virtual int AddImage( IImage * arg1, int arg2 );
		virtual void SetImageAtIndex( int arg1, IImage * arg2, int arg3 );
		virtual void SetImagePreOffset( int arg1, int arg2 );
		virtual IImage * GetImageAtIndex( int arg1 );
		virtual int GetImageCount(  );
		virtual void ClearImages(  );
		virtual void SetImageBounds( int arg1, int arg2, int arg3 );
		void SetProportionalScaleImages( bool arg1 );
		virtual TextImage * GetTextImage(  );
		virtual int SetTextImageIndex( int arg1 );
		virtual bool RequestInfo( KeyValues * arg1 );
		virtual void SizeToContents(  );
	protected:
		virtual void PerformLayout(  );
		virtual wchar_t CalculateHotkey( const char * arg1 );
		virtual wchar_t CalculateHotkey( const wchar_t * arg1 );
		virtual void ComputeAlignment( int & arg1, int & arg2, int & arg3, int & arg4 );
		virtual void Paint(  );
		virtual void OnSetText( KeyValues * arg1 );
		virtual void DrawDashedLine( int arg1, int arg2, int arg3, int arg4, int arg5, int arg6 );
		virtual void OnRequestFocus( VPANEL arg1, VPANEL arg2 );
		virtual void OnHotkeyPressed(  );
		virtual void OnMousePressed( MouseCode arg1 );
		virtual void OnSizeChanged( int arg1, int arg2 );
		virtual void EnsureImageCapacity( int arg1 );
		virtual void ApplySchemeSettings( IScheme * arg1 );
		virtual void GetSettings( KeyValues * arg1 );
		virtual void ApplySettings( KeyValues * arg1 );
		virtual const char * GetDescription(  );
		virtual void OnDialogVariablesChanged( KeyValues * arg1 );
	private:
		void Init(  );
		void SetWrap( bool arg1 );
	};
	inline void Label::PanelMessageFunc_OnSetText::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Label::AddToMap( "SetText", (MessageFunc_t)&Label::OnSetText, 1,
				DATATYPE_KEYVALUES, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Label::PanelMessageFunc_OnHotkeyPressed::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Label::AddToMap( "Hotkey", (MessageFunc_t)&Label::OnHotkeyPressed, 0,
				DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}

	}
	inline void Label::PanelMessageFunc_OnDialogVariablesChanged::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			Label::AddToMap( "DialogVariables", (MessageFunc_t)&Label::OnDialogVariablesChanged, 1,
				DATATYPE_KEYVALUES, NULL, DATATYPE_VOID, NULL );
		}

	}

}

#endif // VGUI_LABEL_H
