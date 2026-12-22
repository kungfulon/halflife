#ifndef VGUI_FOCUSNAVGROUP_H
#define VGUI_FOCUSNAVGROUP_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/PHandle.h"
#include "vgui/VGUI.h"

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

	class FocusNavGroup
	{
	private:
		VPanelHandle _defaultButton;
		VPanelHandle _currentDefaultButton;
		VPanelHandle _currentFocus;
		Panel * _mainPanel;
		bool _topLevelFocus;
	public:
		FocusNavGroup( Panel * arg1 );
		~FocusNavGroup(  );
		virtual Panel * GetDefaultPanel(  );
		virtual void SetDefaultButton( Panel * arg1 );
		virtual VPANEL GetDefaultButton(  );
		virtual VPANEL GetCurrentDefaultButton(  );
		virtual Panel * FindPanelByHotkey( wchar_t arg1 );
		virtual bool RequestFocusPrev( VPANEL arg1 );
		virtual bool RequestFocusNext( VPANEL arg1 );
		virtual Panel * GetCurrentFocus(  );
		virtual VPANEL SetCurrentFocus( VPANEL arg1, VPANEL arg2 );
		virtual void SetFocusTopLevel( bool arg1 );
		virtual void SetCurrentDefaultButton( VPANEL arg1, bool arg2 );
	private:
		bool CanButtonBeDefault( VPANEL arg1 );
	};
}

#endif // VGUI_FOCUSNAVGROUP_H
