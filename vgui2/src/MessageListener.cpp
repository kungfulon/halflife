#include "IMessageListener.h"
#include "VPanel.h"
#include "vgui_internal.h"
#include "vgui/IVGui.h"
#include "vgui/KeyValues.h"
#include <string.h>

namespace vgui2
{
	class CMessageListener : public IMessageListener
	{
	public:
		virtual void Message( VPanel *pSender, VPanel *pReceiver, KeyValues *pKeyValues, MessageSendType_t type );
	};

	void CMessageListener::Message( VPanel *pSender, VPanel *pReceiver, KeyValues *pKeyValues, MessageSendType_t type )
	{
		const char *pSenderName = "NULL";
		if ( pSender )
			pSenderName = pSender->Client()->GetName();

		const char *pSenderClass = "NULL";
		if ( pSender )
			pSenderClass = pSender->Client()->GetClassName();

		const char *pReceiverName = "unknown name";
		if ( pReceiver )
			pReceiverName = pReceiver->Client()->GetName();

		const char *pReceiverClass = "unknown class";
		if ( pReceiver )
			pReceiverClass = pReceiver->Client()->GetClassName();

		if ( !strcmp( pKeyValues->GetName(), "KeyFocusTicked" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "MouseFocusTicked" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "CursorMoved" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "CursorEntered" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "CursorExited" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "MouseCaptureLost" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "MousePressed" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "MouseReleased" ) )
			return;
		if ( !strcmp( pKeyValues->GetName(), "Tick" ) )
			return;

		g_pIVgui->DPrintf2( "%s : (%s (%s) - > %s (%s)) )\n", pKeyValues->GetName(),
			pSenderClass, pSenderName, pReceiverClass, pReceiverName );
	}

	static CMessageListener s_MessageListener;

	IMessageListener *MessageListener()
	{
		return &s_MessageListener;
	}
}
