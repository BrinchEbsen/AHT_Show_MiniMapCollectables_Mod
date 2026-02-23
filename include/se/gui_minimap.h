#ifndef GUI_MINIMAP_H
#define GUI_MINIMAP_H
#include <gui_base.h>
#include <color.h>

// temp header file

extern void GUI_MiniMap__DrawRestarts(GUI_Base* self, void* pWnd);
extern void GUI_MiniMap__DrawIcon(GUI_Base* self, float X, float Z, RGBA Col, float HalfSize, void* pWnd);

#define MINIMAP_CURRENT_FILEHASH *((EXHashCode*)0x80459af4)
#define MINIMAP_CURRENT_MAPHASH *((EXHashCode*)0x80459af8)

#endif /* GUI_MINIMAP_H */