#ifndef VGUI_MESSAGEMAP_H
#define VGUI_MESSAGEMAP_H
#ifdef _WIN32
#pragma once
#endif

#include "UtlVector.h"

namespace vgui2
{
	class Panel;

	enum DataType_t
	{
		DATATYPE_VOID = 0,
		DATATYPE_CONSTCHARPTR = 1,
		DATATYPE_INT = 2,
		DATATYPE_FLOAT = 3,
		DATATYPE_PTR = 4,
		DATATYPE_BOOL = 5,
		DATATYPE_KEYVALUES = 6,
		DATATYPE_CONSTWCHARPTR = 7,
		DATATYPE_UINT64 = 8,
	};

	typedef void (Panel::*MessageFunc_t)();

	struct MessageMapItem_t
	{
		const char * name;
		MessageFunc_t func __attribute__((aligned(16)));
		int numParams;
		DataType_t firstParamType;
		const char * firstParamName;
		DataType_t secondParamType;
		const char * secondParamName;
		int nameSymbol;
		int firstParamSymbol;
		int secondParamSymbol;
	};

	struct PanelMessageMap
	{
		PanelMessageMap()
		{
			baseMap = NULL;
			pfnClassName = NULL;
			processed = false;
		}
		CUtlVector<vgui2::MessageMapItem_t> entries;
		bool processed;
		PanelMessageMap * baseMap;
		const char *(*pfnClassName)();
	};

	struct PanelMap_t
	{
		MessageMapItem_t * dataDesc;
		int dataNumFields;
		const char * dataClassName;
		PanelMap_t * baseMap;
		int processed;
	};

	PanelMessageMap *FindPanelMessageMap( const char *className );
	PanelMessageMap *FindOrAddPanelMessageMap( const char *className );
}

#endif // VGUI_MESSAGEMAP_H
