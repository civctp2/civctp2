#ifndef __AUI_GAMESPECIFIC_H__
#define __AUI_GAMESPECIFIC_H__

class aui_Window;
class aui_Control;

BOOL HandleGameSpecificLeftClick( void *control );
BOOL HandleGameSpecificRightClick( void *control );

aui_Control * FindGameSpecificWindowCloseControl( aui_Window *window );

#endif
