#ifndef MINIMAP_COLLECTABLES_H
#define MINIMAP_COLLECTABLES_H
#include <gui_base.h>
#include <map.h>

void GUI_MiniMap__DrawRestarts__PreCallHOOK(GUI_Base* self, void* pWnd);
SE_Map* find_current_map();
void draw_collectibles(GUI_Base* gui, void* pWnd, SE_Map* pMap);
void draw_collectable_icon(GUI_Base* gui, void* pWnd, EXHashCode texture, float X, float Z, u16 half_size, bool greyed);
bool check_special_item_collected(SE_Trigger* pTrigger);
bool check_locked_chest_collected(SE_Trigger* pTrigger);
bool check_egg_thief_collected(SE_Trigger* pTrigger);
bool check_trigger_data_set(SE_Trigger* pTrigger, s32 num_bits, u8 mask, s32 offset);
bool check_npc_objective_complete(SE_Map* pMap, SE_Trigger* pTrigger, bool* res);
bool check_3C_boiler_objective_set(SE_Trigger* pTrigger);
bool check_objectives_set(int count, ...);

void debug_hud(void* pWnd);

#endif /* MINIMAP_COLLECTABLES_H */