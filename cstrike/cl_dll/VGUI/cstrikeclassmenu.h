#ifndef CSTRIKECLASSMENU_H
#define CSTRIKECLASSMENU_H

#include "game_controls/classmenu.h"

class CCSClassMenu : public CClassMenu
{
	int m_iFirst;

public:
	CCSClassMenu(vgui2::Panel *);
	virtual ~CCSClassMenu( void );
	virtual void Update(int *, int);
	virtual vgui2::Panel *CreateControlByName(const char *);

private:
	void SetVisibleButton(const char *, bool);

	class ClassHelperPanel : public vgui2::EditablePanel
	{
		vgui2::Panel *m_pAssociatedButton;

	public:
		ClassHelperPanel( vgui2::Panel *parent, const char *name ) : vgui2::EditablePanel( parent, name )
		{
			m_pAssociatedButton = NULL;
		}
		virtual void SetAssociatedButton( vgui2::Panel *button ) { m_pAssociatedButton = button; }
		virtual vgui2::Panel *GetAssociatedButton( void ) { return m_pAssociatedButton; }

	private:
		virtual void ApplySchemeSettings(vgui2::IScheme *);
		const char *GetClassPage(const char *);
	};
};

#endif // CSTRIKECLASSMENU_H
