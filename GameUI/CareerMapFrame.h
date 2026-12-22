#ifndef CAREERMAPFRAME_H
#define CAREERMAPFRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "CareerBaseFrame.h"
class CMapButton;
class CCareerMap;
namespace vgui2 { class RichText; class ScrollBar; class CBitmapImagePanel; }

class CCareerMapFrame : public CCareerBaseFrame
{
private:
	enum 
	{
		NUM_TRIPLETS = 3,
	};
public:
	static vgui2::PanelMap_t m_PanelMap;
	static vgui2::MessageMapItem_t m_MessageMap[1];
private:
	CMapButton * m_pMapButton[3][3];
	vgui2::Button * m_pNextButton;
	vgui2::Button * m_pPlayButton;
	vgui2::Button * m_pCancelButton;
	vgui2::RichText * m_pMapDesc;
	vgui2::Label * m_pMapName;
	vgui2::Label * m_pTripletBorder[3];
	vgui2::Label * m_pTripletStatus[3];
	vgui2::ScrollBar * m_pMapScroll;
	vgui2::Label * m_pMapSelectionBackground;
	vgui2::Label * m_pMapDescriptionBackground;
	vgui2::CBitmapImagePanel * m_pMapImage;
	vgui2::CBitmapImagePanel * m_pMedalImage[4];
	int m_lastTripletActive;
	int m_numTriplets;
	int m_activeMapOffset;
	bool m_doPostActivate;
	Color m_mapDescriptionColor;
	Color m_friendlyFireColor;
public:
	CCareerMapFrame( vgui2::Panel * arg1 );
	virtual ~CCareerMapFrame(  );
	virtual void Activate(  );
	void ShowMapDescription( CCareerMap * arg1 );
	virtual void OnCommand( const char * arg1 );
	virtual void OnKeyCodeTyped( vgui2::KeyCode arg1 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	vgui2::Button * GetNextButton(  );
	virtual void OnThink(  );
	virtual void OnSliderMoved( int arg1 );
	virtual vgui2::PanelMap_t * GetPanelMap(  );
private:
	void ChangeActiveMap( int arg1, int arg2 );
};

#endif // CAREERMAPFRAME_H
