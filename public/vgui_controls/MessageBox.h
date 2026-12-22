#ifndef VGUI_MESSAGEBOX_H
#define VGUI_MESSAGEBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"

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

	class MessageBox : public Frame
	{
	public:
		class MessageBox_RegisterMap
		{
		public:
			MessageBox_RegisterMap(  );
		};
	private:
		class PanelMessageFunc_OnShutdownRequest
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnShutdownRequest(  );
		};
	public:
		MessageBox_RegisterMap m_RegisterClass;
	protected:
		Button * m_pOkButton;
		Label * m_pMessageLabel;
	private:
		PanelMessageFunc_OnShutdownRequest m_OnShutdownRequest_register;
		KeyValues * m_OkCommand;
		Frame * m_pFrameOver;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap()
		{
			static bool chained = false;
			PanelMessageMap *map;
			if ( !chained )
			{
				chained = true;
				map = FindOrAddPanelMessageMap( "MessageBox" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( GetPanelClassName() );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		MessageBox( const char * arg1, const char * arg2, Panel * arg3 );
		MessageBox( const wchar_t * arg1, const wchar_t * arg2, Panel * arg3 );
		virtual ~MessageBox(  );
		virtual void DoModal( Frame * arg1 );
		virtual void ShowWindow( Frame * arg1 );
		virtual void SetCommand( const char * arg1 );
		virtual void SetCommand( KeyValues * arg1 );
		virtual void SetOKButtonVisible( bool arg1 );
		virtual void SetOKButtonText( const char * arg1 );
		virtual void SetOKButtonText( const wchar_t * arg1 );
		virtual void DisableCloseButton( bool arg1 );
	protected:
		virtual void PerformLayout(  );
		virtual void OnClose(  );
		virtual void ApplySchemeSettings( IScheme * arg1 );
	private:
		virtual void OnShutdownRequest(  );
		void Init(  );
	};
inline MessageBox::MessageBox_RegisterMap::MessageBox_RegisterMap() { MessageBox::ChainToMap(); }

inline void MessageBox::PanelMessageFunc_OnShutdownRequest::InitVar()
{
	static bool bAdded = false;
	if ( !bAdded )
	{
		bAdded = true;
		MessageBox::AddToMap( "ShutdownRequest", (MessageFunc_t)&MessageBox::OnShutdownRequest,
			0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
	}
}
inline MessageBox::PanelMessageFunc_OnShutdownRequest::PanelMessageFunc_OnShutdownRequest() { InitVar(); }

inline void MessageBox::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "MessageBox" );
	MessageMapItem_t entry;
	entry.name = scriptname;
	entry.func = function;
	entry.numParams = paramCount;
	entry.firstParamType = (DataType_t)p1type;
	entry.firstParamName = p1name;
	entry.secondParamType = (DataType_t)p2type;
	entry.secondParamName = p2name;
	entry.nameSymbol = entry.firstParamSymbol = entry.secondParamSymbol = 0;
	map->entries.AddToTail( entry );
}
inline const char *MessageBox::GetPanelClassName() { return "MessageBox"; }
inline const char *MessageBox::GetPanelBaseClassName() { return "Frame"; }

}

#endif // VGUI_MESSAGEBOX_H
