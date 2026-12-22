#ifndef VGUI_QUERYBOX_H
#define VGUI_QUERYBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/MessageBox.h"

namespace vgui2
{
	class QueryBox : public MessageBox
	{
	public:
		class QueryBox_RegisterMap
		{
		public:
			QueryBox_RegisterMap(  );
		};
		QueryBox_RegisterMap m_RegisterClass;
	protected:
		Button * m_pCancelButton;
	private:
		KeyValues * m_pCancelCommand;
		KeyValues * m_pOkCommand;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  );
		virtual inline PanelMessageMap *GetMessageMap();
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		QueryBox( const char * arg1, const char * arg2, Panel * arg3 );
		QueryBox( const wchar_t * arg1, const wchar_t * arg2, Panel * arg3 );
		virtual ~QueryBox(  );
		virtual void PerformLayout(  );
		void SetOKCommand( KeyValues * arg1 );
		void SetCancelCommand( KeyValues * arg1 );
		void SetCancelButtonText( const char * arg1 );
		void SetCancelButtonText( const wchar_t * arg1 );
		void SetOKCommandValue( const char * arg1, int arg2 );
		void SetKeyFocusOnCancelButton(  );
	protected:
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void OnCommand( const char * arg1 );
	};
}

#ifndef VGUI_QUERYBOX_DEFER_MESSAGE_MAP
#include "vgui_controls/QueryBoxMessageMapInline.h"
#endif

namespace vgui2
{
inline QueryBox::QueryBox_RegisterMap::QueryBox_RegisterMap() { QueryBox::ChainToMap(); }

inline void QueryBox::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
	int p1type, const char *p1name, int p2type, const char *p2name )
{
	PanelMessageMap *map = FindOrAddPanelMessageMap( "QueryBox" );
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
inline void QueryBox::ChainToMap()
{
	static bool chained = false;
	PanelMessageMap *map;
	if ( !chained )
	{
		chained = true;
		map = FindOrAddPanelMessageMap( "QueryBox" );
		map->pfnClassName = GetPanelClassName;
		if ( map ) map->baseMap = FindOrAddPanelMessageMap( GetPanelBaseClassName() );
	}
}
inline const char *QueryBox::GetPanelClassName() { return "QueryBox"; }
inline const char *QueryBox::GetPanelBaseClassName() { return "MessageBox"; }

}

#endif // VGUI_QUERYBOX_H
