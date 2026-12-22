#ifndef VGUI_IMESSAGELISTENER_H
#define VGUI_IMESSAGELISTENER_H

class KeyValues;

namespace vgui2
{
	class VPanel;
	enum MessageSendType_t
	{
		MESSAGE_SENT,
		MESSAGE_POSTED,
		MESSAGE_RECEIVED
	};

	class IMessageListener
	{
	public:
		virtual void Message( VPanel *pSender, VPanel *pReceiver, KeyValues *pKeyValues, MessageSendType_t type ) = 0;
	};

	IMessageListener *MessageListener();
}

#endif // VGUI_IMESSAGELISTENER_H
