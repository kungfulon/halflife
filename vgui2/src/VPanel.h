#ifndef VGUI_VPANEL_H
#define VGUI_VPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui/Dar.h"
#include "vgui/IClientPanel.h"

namespace vgui2
{
	typedef unsigned short HPanelList;
	const HPanelList INVALID_PANELLIST = (HPanelList)-1;

	struct SurfacePlat;

	class VPanel
	{
	public:
		VPanel();
		virtual ~VPanel();
		virtual void Init( IClientPanel *attachedClientPanel );
		virtual SurfacePlat *Plat();
		virtual void SetPlat( SurfacePlat *Plat );
		virtual HPanelList GetListEntry() { return _listEntry; }
		virtual void SetListEntry( HPanelList listEntry ) { _listEntry = listEntry; }
		virtual bool IsPopup();
		virtual void SetPopup( bool state );
		virtual bool Render_IsPopupPanelVisible();
		virtual void Render_SetPopupVisible( bool state );
		virtual void SetPos( int x, int y );
		virtual void GetPos( int &x, int &y );
		virtual void SetSize( int wide, int tall );
		virtual void GetSize( int &wide, int &tall );
		virtual void SetMinimumSize( int wide, int tall );
		virtual void GetMinimumSize( int &wide, int &tall );
		virtual void SetZPos( int z );
		virtual int GetZPos();
		virtual void GetAbsPos( int &x, int &y );
		virtual void GetClipRect( int &x0, int &y0, int &x1, int &y1 );
		virtual void SetInset( int left, int top, int right, int bottom );
		virtual void GetInset( int &left, int &top, int &right, int &bottom );
		virtual void Solve();
		virtual void SetVisible( bool state );
		virtual void SetEnabled( bool state );
		virtual bool IsVisible();
		virtual bool IsEnabled();
		virtual void SetParent( VPanel *newParent );
		virtual int GetChildCount();
		virtual VPanel *GetChild( int index );
		virtual VPanel *GetParent();
		virtual void MoveToFront();
		virtual void MoveToBack();
		virtual bool HasParent( VPanel *potentialParent );
		virtual const char *GetName();
		virtual const char *GetClassName();
		virtual HScheme GetScheme();
		virtual void SendMessage( KeyValues *params, VPANEL ifrompanel );
		virtual IClientPanel *Client() { return _clientPanel; }
		virtual void SetKeyBoardInputEnabled( bool state );
		virtual void SetMouseInputEnabled( bool state );
		virtual bool IsKeyBoardInputEnabled();
		virtual bool IsMouseInputEnabled();

	private:
		Dar<VPanel*> _childDar;
		VPanel *_parent;
		SurfacePlat *_plat;
		HPanelList _listEntry;
		IClientPanel *_clientPanel;
		short _pos[2];
		short _size[2];
		short _minimumSize[2];
		short _inset[4];
		short _clipRect[4];
		short _absPos[2];
		short _zpos;
		bool _visible;
		bool _enabled;
		bool _popup;
		bool _popupVisible;
		bool _mouseInput;
		bool _kbInput;
	};
}

#endif // VGUI_VPANEL_H
