#ifndef CREATECOMMANDMENU_H
#define CREATECOMMANDMENU_H
#pragma once

namespace vgui2 { class Panel; class Menu; class ComboBox; }
vgui2::Menu *CreateCommandMenu( char *menuFile, int player_team, vgui2::Panel *parent );
void CreateCommandComboMenu( char *menuFile, vgui2::ComboBox *parent, int player_team );

#endif // CREATECOMMANDMENU_H
