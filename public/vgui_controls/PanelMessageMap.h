#ifndef VGUI_PANELMESSAGEMAP_H
#define VGUI_PANELMESSAGEMAP_H

#include "vgui/MessageMap.h"

#define DECLARE_CLASS_SIMPLE( className, baseClassName ) \
typedef className ThisClass; \
	typedef baseClassName BaseClass; \
	static void AddToMap( const char *scriptname, vgui2::MessageFunc_t function, int paramCount, \
		int p1type, const char *p1name, int p2type, const char *p2name ) \
	{ \
		vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( #className ); \
		vgui2::MessageMapItem_t entry; \
		entry.name = scriptname; \
		entry.func = function; \
		entry.numParams = paramCount; \
		entry.firstParamType = (vgui2::DataType_t)p1type; \
		entry.firstParamName = p1name; \
		entry.secondParamType = (vgui2::DataType_t)p2type; \
		entry.secondParamName = p2name; \
		entry.nameSymbol = 0; \
		entry.firstParamSymbol = 0; \
		entry.secondParamSymbol = 0; \
		map->entries.AddToTail( entry ); \
	} \
	static void ChainToMap() \
	{ \
		static bool chained = false; \
		if ( chained ) \
			return; \
		chained = true; \
		vgui2::PanelMessageMap *map = vgui2::FindOrAddPanelMessageMap( #className ); \
		map->pfnClassName = GetPanelClassName; \
		if ( map && GetPanelBaseClassName() ) \
			map->baseMap = vgui2::FindOrAddPanelMessageMap( GetPanelBaseClassName() ); \
	} \
	virtual vgui2::PanelMessageMap *GetMessageMap() \
	{ \
		static vgui2::PanelMessageMap *s_pMap = vgui2::FindOrAddPanelMessageMap( GetPanelClassName() ); \
		return s_pMap; \
	} \
	static const char *GetPanelClassName() { return #className; } \
	static const char *GetPanelBaseClassName() { return #baseClassName; } \
	class className##_RegisterMap \
	{ \
	public: \
		className##_RegisterMap() { ThisClass::ChainToMap(); } \
	} m_RegisterClass

#define DECLARE_PANEL_MESSAGE( method, message, count, type1, param1, type2, param2 ) \
class PanelMessageFunc_##method \
	{ \
	public: \
		static void InitVar() \
		{ \
			static bool bAdded = false; \
			if ( !bAdded ) \
			{ \
				bAdded = true; \
				ThisClass::AddToMap( message, (vgui2::MessageFunc_t)&ThisClass::method, count, \
					vgui2::type1, param1, vgui2::type2, param2 ); \
			} \
		} \
		PanelMessageFunc_##method() { InitVar(); } \
	} m_##method##_register

#endif // VGUI_PANELMESSAGEMAP_H
