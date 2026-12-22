#ifndef VGUI_PROPERTYDIALOG_H
#define VGUI_PROPERTYDIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"

namespace vgui2
{
	class PropertySheet;
	class Button;

	class PropertyDialog : public Frame
	{
	public:
		class PropertyDialog_RegisterMap
		{
		public:
			PropertyDialog_RegisterMap(  ) { PropertyDialog::ChainToMap(); }
		};
	protected:
		class PanelMessageFunc_OnApplyButtonEnable
		{
		public:
			static void InitVar(  );
			PanelMessageFunc_OnApplyButtonEnable(  );
		};
	public:
		PropertyDialog_RegisterMap m_RegisterClass;
	protected:
		PanelMessageFunc_OnApplyButtonEnable m_OnApplyButtonEnable_register;
	private:
		PropertySheet * _propertySheet;
		Button * _okButton;
		Button * _cancelButton;
		Button * _applyButton;
	public:
		static void AddToMap( const char * arg1, MessageFunc_t arg2, int arg3, int arg4, const char * arg5, int arg6, const char * arg7 );
		static void ChainToMap(  )
		{
			static bool chained = false;
			if ( !chained )
			{
				chained = true;
				PanelMessageMap *map = FindOrAddPanelMessageMap( "PropertyDialog" );
				map->pfnClassName = GetPanelClassName;
				if ( map ) map->baseMap = FindOrAddPanelMessageMap( "Frame" );
			}
		}
		virtual PanelMessageMap *GetMessageMap()
		{
			static PanelMessageMap *s_pMap = FindOrAddPanelMessageMap( "PropertyDialog" );
			return s_pMap;
		}
		static const char * GetPanelClassName(  );
		static const char * GetPanelBaseClassName(  );
		PropertyDialog( Panel * arg1, const char * arg2 );
		virtual ~PropertyDialog(  );
		virtual PropertySheet * GetPropertySheet(  );
		virtual void AddPage( Panel * arg1, const char * arg2 );
		virtual Panel * GetActivePage(  );
		virtual void ApplyChanges(  );
		virtual void ResetAllData(  );
		void SetOKButtonText( const char * arg1 );
		void SetCancelButtonText( const char * arg1 );
		void SetApplyButtonText( const char * arg1 );
		void SetOKButtonVisible( bool arg1 );
		void SetCancelButtonVisible( bool arg1 );
		void SetApplyButtonVisible( bool arg1 );
		bool IsApplyButtonEnabled(  );
	protected:
		virtual void OnOK(  );
		virtual void PerformLayout(  );
		virtual void OnCommand( const char * arg1 );
		virtual void ActivateBuildMode(  );
		virtual void OnKeyCodeTyped( KeyCode arg1 );
		virtual void RequestFocus( int arg1 );
		virtual void OnApplyButtonEnable(  );
		void EnableApplyButton( bool arg1 );
	};
	
	
	inline void PropertyDialog::PanelMessageFunc_OnApplyButtonEnable::InitVar()
	{
		static bool bAdded = false;
		if ( !bAdded )
		{
			bAdded = true;
			PropertyDialog::AddToMap( "ApplyButtonEnable", (MessageFunc_t)&PropertyDialog::OnApplyButtonEnable,
				0, DATATYPE_VOID, NULL, DATATYPE_VOID, NULL );
		}
	}
	inline PropertyDialog::PanelMessageFunc_OnApplyButtonEnable::PanelMessageFunc_OnApplyButtonEnable() { InitVar(); }
	
	inline void PropertyDialog::AddToMap( const char *scriptname, MessageFunc_t function, int paramCount,
		int p1type, const char *p1name, int p2type, const char *p2name )
	{
		PanelMessageMap *map = FindOrAddPanelMessageMap( "PropertyDialog" );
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
	inline const char *PropertyDialog::GetPanelClassName() { return "PropertyDialog"; }
	inline const char *PropertyDialog::GetPanelBaseClassName() { return "Frame"; }
}

#endif // VGUI_PROPERTYDIALOG_H
