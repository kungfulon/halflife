#ifndef CAREERPROFILEBUTTON_H
#define CAREERPROFILEBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Button.h"
class CCareerProfileFrame;

class CProfileButton : public vgui2::Button
{
protected:
	bool m_medals[4];
	bool m_active;
	bool m_isCoop;
	vgui2::IImage * m_image[4];
	vgui2::TextImage * m_textImage;
	int m_preTextPad;
	int m_postTextPad;
	int m_interImagePad;
	int m_postImagePad;
	CCareerProfileFrame * m_pParent;
	char m_name[32];
	Color m_bgColor;
	Color m_activeBgColor;
	vgui2::IBorder * m_armedBorder;
	vgui2::IBorder * m_depressedBorder;
public:
	CProfileButton( CCareerProfileFrame * arg1, const char * arg2, const wchar_t * arg3, bool * arg4 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void Paint(  );
	virtual void OnMouseDoublePressed( vgui2::MouseCode arg1 );
	void SetProfileName( const char * arg1 );
	void SetCoop( bool arg1 );
	bool IsCoop(  ) const;
	virtual Color GetBgColor(  );
	void SetActive( bool active ) { m_active = active; }
	bool IsActive(  ) const;
	const char * GetProfileName() { return m_name; }
	virtual vgui2::IBorder * GetBorder( bool arg1, bool arg2, bool arg3, bool arg4 );
};

#endif // CAREERPROFILEBUTTON_H
