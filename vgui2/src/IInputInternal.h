#ifndef VGUI_IINPUTINTERNAL_H
#define VGUI_IINPUTINTERNAL_H

#include "vgui/IInput.h"

namespace vgui2
{
	typedef int HInputContext;
#ifdef VGUI2_LIB
	const HInputContext DEFAULT_INPUT_CONTEXT = -1;
#endif

	class IInputInternal : public IInput
	{
	public:
		virtual void RunFrame() = 0;
		virtual void UpdateMouseFocus( int x, int y ) = 0;
		virtual void PanelDeleted( VPANEL panel ) = 0;
		virtual void InternalCursorMoved( int x, int y ) = 0;
		virtual void InternalMousePressed( MouseCode code ) = 0;
		virtual void InternalMouseDoublePressed( MouseCode code ) = 0;
		virtual void InternalMouseReleased( MouseCode code ) = 0;
		virtual void InternalMouseWheeled( int delta ) = 0;
		virtual void InternalKeyCodePressed( KeyCode code ) = 0;
		virtual void InternalKeyCodeTyped( KeyCode code ) = 0;
		virtual void InternalKeyTyped( wchar_t ch ) = 0;
		virtual void InternalKeyCodeReleased( KeyCode code ) = 0;
		virtual HInputContext CreateInputContext() = 0;
		virtual void DestroyInputContext( HInputContext context ) = 0;
		virtual void AssociatePanelWithInputContext( HInputContext context, VPANEL panel ) = 0;
		virtual void ActivateInputContext( HInputContext context ) = 0;
	};
}

#endif // VGUI_IINPUTINTERNAL_H
