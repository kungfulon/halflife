#ifndef VGUI_TESTSCRIPTCONTROLLER_H
#define VGUI_TESTSCRIPTCONTROLLER_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "UtlVector.h"
#include "utlsymbol.h"

namespace vgui2
{
	class TestScriptController : public Panel
	{
	public:
		class TestScriptController_RegisterMap
		{
		public:
			TestScriptController_RegisterMap(  ) { TestScriptController::ChainToMap(); }
		};
	private:
		class PanelMessageFunc_OnDelay
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnDelay(  );
		};
		class PanelMessageFunc_OnSetScriptRunRate
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnSetScriptRunRate(  );
		};
		enum ScriptCommandType_e
		{
			SCRIPTCOMMAND_MESSAGE = 0,
			SCRIPTCOMMAND_WAITUNTILVISIBLE = 1,
			SCRIPTCOMMAND_WAITUNTILENABLED = 2,
			SCRIPTCOMMAND_REGISTRYSET = 3,
			SCRIPTCOMMAND_EXEC = 4,
		};
		struct ScriptCommand_t
		{
		public:
			ScriptCommandType_e cmd;
			UtlSymId_t target;
			KeyValues * msg;
			char * originalLine;
		};
		struct ScriptFunction_t
		{
		public:
			UtlSymId_t name;
			CUtlVector<vgui2::TestScriptController::ScriptCommand_t> scriptCommands;
		};
		struct ScriptProgramCounter_t
		{
		public:
			int currentScriptFunctionIndex;
			int currentScriptCommandIndex;
		};
	public:
		TestScriptController_RegisterMap m_RegisterClass;
	private:
		PanelMessageFunc_OnDelay m_OnDelay_register;
		PanelMessageFunc_OnSetScriptRunRate m_OnSetScriptRunRate_register;
		CUtlSymbolTable m_TargetSymbols;
		CUtlVector<vgui2::TestScriptController::ScriptFunction_t> m_ScriptFunctions;
		CUtlVector<vgui2::TestScriptController::ScriptProgramCounter_t> m_CurrentScriptCommandIndex;
		float m_flNextScriptCommandExecTime;
		float m_flTimeBetweenRunningEachScriptLine;
		char m_szUniqueTestString[256];
		bool m_bParsingErrorOccured;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  )
		{
			static bool chained = false;
			if ( !chained )
			{
				chained = true;
				PanelMessageMap *map = FindOrAddPanelMessageMap( "TestScriptController" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( "vgui::Panel" );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "TestScriptController" );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		TestScriptController(  );
		virtual ~TestScriptController(  );
		bool ExecuteScript( const char * arg1 );
	protected:
		virtual void OnTick(  );
	private:
		void ClearScriptCommandBuffer(  );
		void ExecuteNextScriptCommand(  );
		void AbortOnAnyErrorLogsPresent(  );
		VPANEL FindMessageTarget( const char * arg1 );
		VPANEL FindMessageTargetInSubPanel( VPANEL arg1, const char * arg2 );
		void MakeValueString( const char * arg1, char * arg2, int arg3 );
		void CreateNewUniqueTestString(  );
		void OnPanelNotFoundError( const char * arg1 );
		int PrintMatchingPanels( VPANEL arg1, const char * arg2 );
		void CalculateFullNameForPanel( VPANEL arg1, char * arg2, int arg3 );
		virtual void OnDelay( float arg1 );
		virtual void OnSetScriptRunRate( float arg1 );
		bool LoadScriptFile( const char * arg1 );
		bool ParseScriptFile( const char * arg1, int arg2 );
		const char * ParseFunction( ScriptFunction_t & arg1, const char * arg2 );
	};
}

namespace vgui2
{
inline void TestScriptController::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
    int p1type, const char *p1name, int p2type, const char *p2name )
{
    PanelMessageMap *map = FindOrAddPanelMessageMap( "TestScriptController" );
    MessageMapItem_t item;
    item.name = scriptname;
    item.func = function;
    item.numParams = paramCount;
    item.firstParamType = (DataType_t)p1type;
    item.firstParamName = p1name;
    item.secondParamType = (DataType_t)p2type;
    item.secondParamName = p2name;
    item.nameSymbol = 0;
    item.firstParamSymbol = 0;
    item.secondParamSymbol = 0;
    map->entries.AddToTail( item );
}
inline const char *TestScriptController::GetPanelClassName() { return "TestScriptController"; }
inline const char *TestScriptController::GetPanelBaseClassName() { return "vgui::Panel"; }
inline void TestScriptController::PanelMessageFunc_OnDelay::InitVar()
{
    static bool bAdded = false;
    if ( !bAdded )
    {
        bAdded = true;
        TestScriptController::AddToMap( "Delay", (MessageFunc_t)&TestScriptController::OnDelay, 1, DATATYPE_FLOAT, "time", 0, NULL );
    }
}
inline TestScriptController::PanelMessageFunc_OnDelay::PanelMessageFunc_OnDelay() { InitVar(); }
inline void TestScriptController::PanelMessageFunc_OnSetScriptRunRate::InitVar()
{
    static bool bAdded = false;
    if ( !bAdded )
    {
        bAdded = true;
        TestScriptController::AddToMap( "SetScriptRunRate", (MessageFunc_t)&TestScriptController::OnSetScriptRunRate, 1, DATATYPE_FLOAT, "time", 0, NULL );
    }
}
inline TestScriptController::PanelMessageFunc_OnSetScriptRunRate::PanelMessageFunc_OnSetScriptRunRate() { InitVar(); }
}

#endif // VGUI_TESTSCRIPTCONTROLLER_H
