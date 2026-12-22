#include "vgui/IVGui.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IPanel.h"
#include "vgui/KeyValues.h"
#include "IInputInternal.h"
#include "VPanel.h"
#include "vgui_internal.h"
#include "utllinkedlist.h"
#include "utlpriorityqueue.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

using namespace vgui2;

static const int WARN_PANEL_NUMBER = 4096;
static const int INITIAL_PANEL_NUMBER = 1024;
static const int GROW_PANEL_NUMBER = 1024;

namespace vgui2
{
	struct SerialPanel_t
	{
		unsigned short m_iSerialNumber;
		VPANEL m_pPanel;
	};
}

struct MessageItem_t
{
	KeyValues *_params;
	HPanel _messageTo;
	HPanel _from;
	float _arrivalTime;
	int _messageID;
};

bool PriorityQueueComp( const MessageItem_t &x, const MessageItem_t &y )
{
	if ( x._arrivalTime > y._arrivalTime )
		return true;
	if ( x._arrivalTime < y._arrivalTime )
		return false;
	return x._messageID > y._messageID;
}

class CVGui : public IVGui
{
public:
	CVGui();
	virtual ~CVGui();
	virtual bool Init( CreateInterfaceFn *factoryList, int numFactories );
	virtual void RunFrame();
	virtual void Start() { m_bRunning = true; }
	virtual void Stop() { m_bRunning = false; }
	virtual bool IsRunning() { return m_bRunning; }
	virtual void Shutdown();
	virtual void ShutdownMessage( unsigned int shutdownID );
	virtual VPANEL AllocPanel();
	virtual void FreePanel( VPANEL ipanel );
	virtual HPanel PanelToHandle( VPANEL panel );
	virtual VPANEL HandleToPanel( HPanel index );
	virtual void MarkPanelForDeletion( VPANEL panel );
	virtual void AddTickSignal( VPANEL panel, int intervalMilliseconds );
	virtual void RemoveTickSignal( VPANEL panel );
	virtual void PostMessage( VPANEL target, KeyValues *params, VPANEL from, float delay );
	virtual void SetSleep( bool state ) { m_bDoSleep = state; }
	virtual bool GetShouldVGuiControlSleep() { return m_bDoSleep; }
	virtual void DPrintf( const char *format, ... );
	virtual void DPrintf2( const char *format, ... );
	virtual void SpewAllActivePanelNames();
	virtual HContext CreateContext();
	virtual void DestroyContext( HContext context );
	virtual void AssociatePanelWithContext( HContext context, VPANEL pRoot );
	virtual void ActivateContext( HContext context );

private:
	struct Context_t
	{
		HInputContext m_hInputContext;
	};

	struct Tick_t
	{
		VPANEL panel;
		int interval;
		int nexttick;
		char panelname[64];
	};

	void ClearMessageQueues();
	Context_t *GetContext( HContext context );
	void PanelCreated( VPanel *panel );
	void PanelDeleted( VPanel *focus );
	bool DispatchMessages();
	void DestroyAllContexts();

	bool m_bRunning;
	CUtlLinkedList<SerialPanel_t, unsigned short> m_PanelList;
	unsigned short m_iNextSerialNumber;
	bool m_bInitialized;
	int m_iCurrentMessageID;
	bool m_bDoSleep;

	CUtlVector<Tick_t *> m_TickSignalVec;
	CUtlLinkedList<Context_t> m_Contexts;
	bool m_InDispatcher;
	HContext m_hContext;
	Context_t m_DefaultContext;

	CUtlLinkedList<MessageItem_t, short> m_MessageQueue;
	CUtlLinkedList<MessageItem_t, short> m_SecondaryQueue;
	CUtlPriorityQueue<MessageItem_t> m_DelayedMessageQueue;
};

CVGui g_VGui;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CVGui, IVGui, VGUI_IVGUI_INTERFACE_VERSION, g_VGui );

namespace vgui2
{
	IVGui *g_pIVgui = &g_VGui;
}

CVGui::CVGui()
	: m_PanelList( GROW_PANEL_NUMBER, INITIAL_PANEL_NUMBER ),
	  m_DelayedMessageQueue( 0, 4, PriorityQueueComp )
{
	m_bInitialized = false;
	m_bDoSleep = true;
	m_hContext = -1;
	m_iNextSerialNumber = 0;
	m_DefaultContext.m_hInputContext = DEFAULT_INPUT_CONTEXT;
}

CVGui::~CVGui()
{
}

void CVGui::SpewAllActivePanelNames()
{
	for ( int i = m_PanelList.Head(); i != m_PanelList.InvalidIndex(); i = m_PanelList.Next( i ) )
	{
		g_pIVgui->DPrintf2( "\tpanel '%s' of type '%s' leaked\n", g_pIPanel->GetName( m_PanelList[i].m_pPanel ),
			((VPanel *)m_PanelList[i].m_pPanel)->GetClassName() );
	}
}

bool CVGui::Init( CreateInterfaceFn *factoryList, int numFactories )
{
	if ( m_bInitialized )
		return true;

	m_bInitialized = true;
	return VGui_InternalLoadInterfaces( factoryList, numFactories );
}

HContext CVGui::CreateContext()
{
	HContext i = m_Contexts.AddToTail();
	m_Contexts[i].m_hInputContext = g_pInput->CreateInputContext();
	return i;
}

void CVGui::DestroyContext( HContext context )
{
	if ( m_hContext == context )
		ActivateContext( -1 );

	g_pInput->DestroyInputContext( GetContext( context )->m_hInputContext );
	m_Contexts.Remove( context );
}

void CVGui::DestroyAllContexts()
{
	HContext next;
	for ( HContext i = m_Contexts.Head(); i != m_Contexts.InvalidIndex(); i = next )
	{
		next = m_Contexts.Next( i );
		DestroyContext( i );
	}
}

CVGui::Context_t *CVGui::GetContext( HContext context )
{
	if ( context == -1 )
		return &m_DefaultContext;
	return &m_Contexts[context];
}

void CVGui::AssociatePanelWithContext( HContext context, VPANEL pRoot )
{
	g_pInput->AssociatePanelWithInputContext( GetContext( context )->m_hInputContext, pRoot );
}

void CVGui::ActivateContext( HContext context )
{
	if ( m_hContext != context )
	{
		DispatchMessages();
		m_hContext = context;
		g_pInput->ActivateInputContext( GetContext( context )->m_hInputContext );
		if ( context != -1 )
			g_pInput->RunFrame();
	}
}

void CVGui::RunFrame()
{
	g_pSurface->RunFrame();
	g_pSystem->RunFrame();

	int cursorX, cursorY;
	g_pInput->GetCursorPos( cursorX, cursorY );
	g_pInput->UpdateMouseFocus( cursorX, cursorY );
	g_pInput->RunFrame();
	DispatchMessages();

	int time = g_pSystem->GetTimeMillis();
	int count = m_TickSignalVec.Count();
	for ( int i = count - 1; i >= 0; i-- )
	{
		Tick_t *t = m_TickSignalVec[i];
		VPANEL tickTarget = t->panel;
		if ( !tickTarget )
		{
			m_TickSignalVec.Remove( i );
			delete t;
			continue;
		}

		if ( t->interval )
		{
			if ( time < t->nexttick )
				continue;
			t->nexttick = time + t->interval;
		}
		PostMessage( tickTarget, new KeyValues( "Tick" ), 0, 0.0f );
	}

	g_pSurface->SolveTraverse( g_pSurface->GetEmbeddedPanel(), false );
	g_pSurface->ApplyChanges();
}

VPANEL CVGui::AllocPanel()
{
	VPanel *panel = new VPanel;
	PanelCreated( panel );
	return (VPANEL)panel;
}

void CVGui::FreePanel( VPANEL ipanel )
{
	PanelDeleted( (VPanel *)ipanel );
	delete (VPanel *)ipanel;
}

HPanel CVGui::PanelToHandle( VPANEL panel )
{
	if ( !panel )
		return INVALID_PANEL;

	HPanelList baseIndex = ((VPanel *)panel)->GetListEntry();
	return ( baseIndex << 16 ) + m_PanelList[baseIndex].m_iSerialNumber;
}

VPANEL CVGui::HandleToPanel( HPanel index )
{
	HPanelList baseIndex = index >> 16;
	int serial = index - ( baseIndex << 16 );
	if ( index == INVALID_PANEL || !m_PanelList.IsValidIndex( baseIndex ) )
		return 0;

	if ( m_PanelList[baseIndex].m_iSerialNumber != serial )
		return 0;
	return m_PanelList[baseIndex].m_pPanel;
}

void CVGui::PanelCreated( VPanel *panel )
{
	SerialPanel_t slot;
	slot.m_pPanel = (VPANEL)panel;
	slot.m_iSerialNumber = m_iNextSerialNumber++;
	HPanelList index = m_PanelList.AddToTail();
	m_PanelList[index] = slot;
	panel->SetListEntry( index );
	g_pSurface->AddPanel( (VPANEL)panel );
}

void CVGui::PanelDeleted( VPanel *focus )
{
	g_pSurface->ReleasePanel( (VPANEL)focus );
	g_pInput->PanelDeleted( (VPANEL)focus );

	int index = focus->GetListEntry();
	if ( m_PanelList.IsValidIndex( index ) )
		m_PanelList.Remove( index );
	focus->SetListEntry( INVALID_PANELLIST );
	RemoveTickSignal( (VPANEL)focus );
}

void CVGui::AddTickSignal( VPANEL panel, int intervalMilliseconds )
{
	Tick_t *t;
	int count = m_TickSignalVec.Count();
	for ( int i = 0; i < count; i++ )
	{
		Tick_t *t = m_TickSignalVec[i];
		if ( t->panel == panel )
		{
			t->interval = intervalMilliseconds;
			t->nexttick = g_pSystem->GetTimeMillis() + t->interval;
			return;
		}
	}

	t = new Tick_t;
	t->panel = panel;
	t->interval = intervalMilliseconds;
	t->nexttick = g_pSystem->GetTimeMillis() + t->interval;

	if ( ((VPanel *)panel)->Client()->GetName()[0] )
		strncpy( t->panelname, ((VPanel *)panel)->Client()->GetName(), sizeof( t->panelname ) );
	else
		strncpy( t->panelname, ((VPanel *)panel)->Client()->GetClassName(), sizeof( t->panelname ) );

	m_TickSignalVec.AddToTail( t );
}

void CVGui::RemoveTickSignal( VPANEL panel )
{
	int count = m_TickSignalVec.Count();
	for ( int i = 0; i < count; i++ )
	{
		Tick_t *tick = m_TickSignalVec[i];
		if ( tick->panel == panel )
		{
			m_TickSignalVec.Remove( i );
			delete tick;
			return;
		}
	}
}

bool CVGui::DispatchMessages()
{
	int time = g_pSystem->GetTimeMillis();

	m_InDispatcher = true;
	bool doneWork = m_MessageQueue.Count() > 12;
	bool bUsingDelayedQueue = m_DelayedMessageQueue.Count() > 0;

	while ( m_MessageQueue.Count() > 0 || m_SecondaryQueue.Count() > 0 || bUsingDelayedQueue )
	{
		MessageItem_t *messageItem = NULL;
		int messageIndex = 0;

		// Messages generated by a callback go ahead of the pending batch.
		bool bUsingSecondaryQueue = m_SecondaryQueue.Count() > 0;
		if ( bUsingSecondaryQueue )
		{
			doneWork = true;
			messageIndex = m_SecondaryQueue.Head();
			messageItem = &m_SecondaryQueue[messageIndex];
		}
		else if ( bUsingDelayedQueue )
		{
			if ( m_DelayedMessageQueue.Count() > 0 )
				messageItem = (MessageItem_t *)&m_DelayedMessageQueue.ElementAtHead();

			if ( !messageItem || messageItem->_arrivalTime > time )
			{
				bUsingDelayedQueue = false;
				continue;
			}
		}
		else
		{
			messageIndex = m_MessageQueue.Head();
			messageItem = &m_MessageQueue[messageIndex];
		}

		KeyValues *params = messageItem->_params;
		VPanel *vto = (VPanel *)g_pIVgui->HandleToPanel( messageItem->_messageTo );
		if ( vto )
		{
			vto->SendMessage( params, g_pIVgui->HandleToPanel( messageItem->_from ) );
		}

		if ( params )
			params->deleteThis();
		if ( bUsingSecondaryQueue )
			m_SecondaryQueue.Remove( messageIndex );
		else if ( bUsingDelayedQueue )
			m_DelayedMessageQueue.RemoveAtHead();
		else
			m_MessageQueue.Remove( messageIndex );
	}

	m_InDispatcher = false;
	return doneWork;
}

void CVGui::MarkPanelForDeletion( VPANEL panel )
{
	PostMessage( panel, new KeyValues( "Delete" ), 0, 0.0f );
}

void CVGui::PostMessage( VPANEL target, KeyValues *params, VPANEL from, float delay )
{
	if ( !target )
	{
		if ( params )
			params->deleteThis();
		return;
	}

	MessageItem_t messageItem;
	messageItem._messageTo = g_pIVgui->PanelToHandle( target );
	messageItem._params = params;
	messageItem._from = g_pIVgui->PanelToHandle( from );
	messageItem._arrivalTime = 0;
	messageItem._messageID = m_iCurrentMessageID++;

	if ( delay > 0 )
	{
		messageItem._arrivalTime = g_pSystem->GetTimeMillis() + delay * 1000.0f;
		m_DelayedMessageQueue.Insert( messageItem );
	}
	else if ( m_InDispatcher )
	{
		m_SecondaryQueue.AddToTail( messageItem );
	}
	else
	{
		m_MessageQueue.AddToTail( messageItem );
	}
}

void CVGui::ShutdownMessage( unsigned int shutdownID )
{
	VPANEL panel = g_pSurface->GetEmbeddedPanel();
	for ( int i = 0; i < ((VPanel *)panel)->GetChildCount(); i++ )
	{
		g_pIVgui->PostMessage( (VPANEL)((VPanel *)panel)->GetChild( i ), new KeyValues( "ShutdownRequest", "id", (int)shutdownID ), 0, 0.0f );
	}
	g_pIVgui->PostMessage( panel, new KeyValues( "ShutdownRequest", "id", (int)shutdownID ), 0, 0.0f );
}

void CVGui::ClearMessageQueues()
{
	for ( int i = m_MessageQueue.Head(); i != m_MessageQueue.InvalidIndex(); i = m_MessageQueue.Next( i ) )
	{
		if ( m_MessageQueue[i]._params )
			m_MessageQueue[i]._params->deleteThis();
	}
	m_MessageQueue.RemoveAll();

	for ( int i = m_SecondaryQueue.Head(); i != m_SecondaryQueue.InvalidIndex(); i = m_SecondaryQueue.Next( i ) )
	{
		if ( m_SecondaryQueue[i]._params )
			m_SecondaryQueue[i]._params->deleteThis();
	}
	m_SecondaryQueue.RemoveAll();

	while ( m_DelayedMessageQueue.Count() > 0 )
	{
		if ( m_DelayedMessageQueue.ElementAtHead()._params )
			m_DelayedMessageQueue.ElementAtHead()._params->deleteThis();
		m_DelayedMessageQueue.RemoveAtHead();
	}
}

void CVGui::Shutdown()
{
	DestroyAllContexts();
	ClearMessageQueues();
}

void CVGui::DPrintf( const char *format, ... )
{
	char buf[2048];
	va_list argList;
	va_start( argList, format );
	vsprintf( buf, format, argList );
	va_end( argList );
	fputs( buf, stderr );
}

void CVGui::DPrintf2( const char *format, ... )
{
	char buf[2048];
	va_list argList;
	static int ctr = 0;
	sprintf( buf, "%d:", ctr++ );
	va_start( argList, format );
	vsprintf( buf + strlen( buf ), format, argList );
	va_end( argList );
	fputs( buf, stderr );
}

namespace vgui2
{
	void vgui_strcpy( char *dst, int dstLen, const char *src )
	{
		int srcLen = strlen( src ) + 1;
		if ( srcLen > dstLen )
			srcLen = dstLen;
		memcpy( dst, src, srcLen - 1 );
		dst[srcLen - 1] = 0;
	}
}
