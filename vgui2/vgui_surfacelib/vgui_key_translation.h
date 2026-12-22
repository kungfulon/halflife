#ifndef HL_VGUI_KEY_TRANSLATION_H
#define HL_VGUI_KEY_TRANSLATION_H

#include "vgui/KeyCode.h"

#ifdef __cplusplus
extern "C" {
#endif

vgui2::KeyCode KeyCode_VirtualKeyToVGUI( int keyCode );

#ifdef __cplusplus
}

int KeyCode_VGUIToVirtualKey( vgui2::KeyCode keyCode );
#endif

#endif // HL_VGUI_KEY_TRANSLATION_H
