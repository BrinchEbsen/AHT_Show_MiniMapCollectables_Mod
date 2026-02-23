#include <minimapcollectables.h>
#include <types.h>
#include <gui_minimap.h>
#include <extexture.h>
#include <filemanager.h>
#include <hashcodes.h>
#include <exgeoheader.h>
#include <wnd.h>
#include <color.h>
#include <map.h>
#include <os.h>
#include <gamestate.h>
#include <bitheap.h>
#include <paneldraw.h>
#include <pad.h>

bool g_dbg_show_all = false;

#define SE_TRIGGER_BITHEAPADDRESS_NOT_SET 0x7FFFFFFF

void GUI_MiniMap__DrawRestarts__PreCallHOOK(GUI_Base *self, void *pWnd)
{
    SE_Map* map = find_current_map();

    if (map != NULL) {
        draw_collectibles(self, pWnd, map);
    }

    GUI_MiniMap__DrawRestarts(self, pWnd);

    if (g_pad_button_edge_down(PAD_BUTTON_DPAD_DOWN)) {
        g_dbg_show_all = !g_dbg_show_all;
    }
}

SE_Map* find_current_map()
{
    SE_Map* current_map = GetSpyroMap(0);

    if (current_map == NULL) return NULL;

    if (current_map->m_State != Running) {
        return NULL;
    }

    EXHashCode fh = MINIMAP_CURRENT_FILEHASH;
    EXHashCode mh = MINIMAP_CURRENT_MAPHASH;

    if ((current_map->m_MapHashCode == 0) || (current_map->m_MapHashCode == 0xFFFFFFFF))
    {
        if (current_map->m_MapGeoHashCode == fh) {
            return current_map;
        }
    } else {
        if ((current_map->m_MapGeoHashCode == fh) && (current_map->m_MapHashCode == mh)) {
            return current_map;
        }
    }

    return NULL;
}

void draw_collectibles(GUI_Base* gui, void* pWnd, SE_Map* pMap) {
    if (pMap->m_TriggerList.m_pTriggers == NULL) {
        return;
    }

    for (int i = 0; i < pMap->m_TriggerList.m_NumTriggers; i++) {
        SE_Trigger* trigger = pMap->m_TriggerList.m_pTriggers[i].m_pSE_Trigger;

        EXHashCode texture = 0;
        bool draw_key = false;

        EXHashCode type = trigger->m_TypeHashCode;
        EXHashCode sub_type = trigger->m_TypeSubHashCode;

        // SPECIAL ITEM (REGULAR COLLECTIBLE)
        if ((type == HT_TriggerType_LightXtal) ||
            (type == HT_TriggerType_DragonEgg) ||
            (type == HT_TriggerType_LightXtal))
        {
            if (check_special_item_collected(trigger)) {
                continue;
            }

            switch (type) {
                case HT_TriggerType_LightXtal:
                    texture = HT_Texture_HUD_Status_LightGem; break;
                case HT_TriggerType_DragonEgg:
                    texture = HT_Texture_HUD_Status_DragonEgg; break;
                case HT_TriggerType_DarkXtal:
                    texture = HT_Texture_HUD_Status_DarkGem; break;
            }
        }
        // LOCKED CHEST
        else if (type == HT_TriggerType_Chest_Locked)
        {
            if (check_locked_chest_collected(trigger)) {
                continue;
            }

            draw_key = true;
            switch (trigger->m_EXTrigger.m_Data[0].h) {
                case HT_ChestCreate_LightGem:
                    texture = HT_Texture_HUD_Status_LightGem; break;
                case HT_ChestCreate_DragonEgg2:
                case HT_ChestCreate_DragonEgg3:
                case HT_ChestCreate_DragonEgg4:
                case HT_ChestCreate_DragonEgg5:
                case HT_ChestCreate_DragonEgg6:
                case HT_ChestCreate_DragonEgg7:
                case HT_ChestCreate_DragonEgg8:
                    texture = HT_Texture_HUD_Status_DragonEgg; break;
            }
        }
        // EGG THIEF
        else if (type == HT_TriggerType_EggThief)
        {
            if (check_egg_thief_collected(trigger)) {
                continue;
            }

            texture = HT_Texture_HUD_Status_DragonEgg;
        }
        // NPC
        else if (type == HT_TriggerType_NPC_Talker)
        {
            bool res;
            if (check_npc_objective_complete(pMap, trigger, &res)) {
                if (res) {
                    texture = HT_Texture_CheckBox_Ticked;
                } else {
                    texture = HT_Texture_CheckBox_Empty;
                }
            }
        }
        // ICE CITADEL BOILER
        else if (type == HT_TriggerType_Boiler3C)
        {
            if (check_3C_boiler_objective_set(trigger)) {
                texture = HT_Texture_CheckBox_Ticked;
            } else {
                texture = HT_Texture_CheckBox_Empty;
            }
        }
        

        if (texture != 0) {
            draw_collectable_icon(gui, pWnd, texture,
                trigger->m_Position.x, trigger->m_Position.z, 16, false);
        }
        if (draw_key) {
            draw_collectable_icon(gui, pWnd, HT_Texture_HUD_LockPick,
                trigger->m_Position.x, trigger->m_Position.z, 6, false);
        }
    }
}

void draw_collectable_icon(GUI_Base* gui, void* pWnd, EXHashCode texture_hash, float X, float Z, u16 half_size, bool greyed)
{
    void* pHeader = SE_FileManager__GetGeoHeader(&gSEFileManager, HT_File_Panel);
    void* pTexture = EXGeoHeader__Texture(pHeader, texture_hash);

    EXWnd__SelectSprite2DTexture(pWnd, pTexture, false, false);

    RGBA col;
    if (greyed) {
        col = COLOR_RGB(0x20, 0x20, 0x20);
    } else {
        col = COLOR_WHITE;
    }

    GUI_MiniMap__DrawIcon(gui, X, Z, col, half_size, pWnd);
}

bool check_special_item_collected(SE_Trigger* pTrigger)
{
    return check_trigger_data_set(pTrigger, 1, 0b1, 0);
}

bool check_locked_chest_collected(SE_Trigger* pTrigger)
{
    return check_trigger_data_set(pTrigger, 2, 0b11, 0);
}

bool check_egg_thief_collected(SE_Trigger* pTrigger)
{
    return check_trigger_data_set(pTrigger, 3, 0b111, 0);
}

bool check_trigger_data_set(SE_Trigger* pTrigger, s32 num_bits, u8 mask, s32 offset)
{
    if (g_dbg_show_all) {
        return false;
    }

    s32 addr = pTrigger->m_BitHeapAddress;

    if (addr == SE_TRIGGER_BITHEAPADDRESS_NOT_SET) {
        return false;
    }

    u8 dat = 0;
    SE_BitHeap__ReadBits(&gGameState.m_BitHeap, num_bits+1, &dat, addr + offset, 0);

    if ((dat & 1) == 0) {
        return false;
    }

    mask <<= 1;

    return (dat & mask) == mask;
}

bool check_npc_objective_complete(SE_Map* pMap, SE_Trigger* pTrigger, bool* res)
{
    bool is_the_npc = false;
    bool is_done = false;
    
    switch ((u32)pMap) {
        // Dragon Village
        case 0x8045aa38:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_SgtBirdNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR1_HalfDone, HT_Objective_MR1_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Crocovile Swamp
        case 0x8045a910:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_FredTheFrog) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR1_Spy_HalfDone, HT_Objective_MiniGame1A_Complete)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_BlinkyNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR1_Blk_Hard, HT_Objective_1B_RescueBlinkGates)) {
                    is_done = true;
                }
            }
        } break;

        // Dragonfly Falls
        case 0x8045a7e8:
        {
            // Sparx sign
            if (pTrigger->m_EXTrigger.m_GfxHashRef == 0x82000061) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR1_Spx_Egg, HT_Objective_MR1_Spx_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Coastal Remains
        case 0x8045c2d0:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_BlinkyNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR2_Blk_HalfDone, HT_Objective_MR2_Blk_AllDone)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_TurtleMum) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR2_Spy_HalfDone, HT_Objective_MR2_Spy_AllDone)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_Otto) {
                is_the_npc = true;
                if (check_objectives_set(1, HT_Objective_OtterNPC_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Sunken Ruins
        case 0x8045a470:
        {
            // Sparx sign
            if (pTrigger->m_EXTrigger.m_GfxHashRef == 0x8200002c) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR2_Spx_HalfDone, HT_Objective_MR2_Spx_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Cloudy Domain
        case 0x8045a598:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_SgtBirdNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR2_Sgt_HalfDone, HT_Objective_MR2_Sgt_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Frostbite Village
        case 0x8045b250:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_BlinkyNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR3_Blk_HalfDone, HT_Objective_MR3_Blk_AllDone)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_PeggyNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR3_Spy_HalfDone, HT_Objective_MR3_Spy_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Gloomy Glacier
        case 0x8045b728:
        {
            // Sparx sign
            if (pTrigger->m_EXTrigger.m_GfxHashRef == 0x82000023) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR3_Spx_HalfDone, HT_Objective_MR3_Spx_AllDone)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_BentleyNPC) {
                is_the_npc = true;
                if (check_objectives_set(1, HT_Objective_3B_BentleyHasRewarded)) {
                    is_done = true;
                }
            }
        } break;
        
        // Ice Citadel
        case 0x8045b4b0:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_SgtBirdNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR3_Sgt_HalfDone, HT_Objective_MR3_Sgt_AllDone)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_IcePrin) {
                is_the_npc = true;
                if (check_objectives_set(1, HT_Objective_3C_IcePrincessHasRewarded)) {
                    is_done = true;
                }
            }
        } break;

        // Stormy Beach
        case 0x8045c1a8:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_WallyWalrus) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR4_Spy_HalfDone, HT_Objective_MR4_Spy_AllDone)) {
                    is_done = true;
                }
            }
        } break;

        // Molten Mount
        case 0x8045e230:
        {
            if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_SgtBirdNPC) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR4_Sgt_HalfDone, HT_Objective_MR4_Sgt_AllDone)) {
                    is_done = true;
                }
            } else if (pTrigger->m_EXTrigger.m_GeoFileHashRef == HT_File_Teena) {
                is_the_npc = true;
                if (check_objectives_set(1, HT_Objective_TeenaHasRewarded)) {
                    is_done = true;
                }
            }
        } break;

        // Magma Falls Bottom
        case 0x8045e5a8:
        {
            // Sparx sign
            if (pTrigger->m_EXTrigger.m_GfxHashRef == 0x82000018) {
                is_the_npc = true;
                if (check_objectives_set(2, HT_Objective_MR4_Spx_HalfDone, HT_Objective_MR4_Spx_AllDone)) {
                    is_done = true;
                }
            }
        } break;
    }

    *res = is_done;
    return is_the_npc;
}

bool check_3C_boiler_objective_set(SE_Trigger* pTrigger)
{
    EXHashCode obj = pTrigger->m_EXTrigger.m_Data[1].h;

    s32 res;
    PlayerObjectives__GetObjective(&gGameState.m_PlayerObjectives, obj, &res);

    return res != 0;
}

bool check_objectives_set(int count, ...)
{
    va_list args;
    va_start(args, count);

    for (int i = 0; i < count; i++) {
        EXHashCode obj = va_arg(args, EXHashCode);
        
        s32 res;
        PlayerObjectives__GetObjective(&gGameState.m_PlayerObjectives, obj, &res);
        
        if (res == 0) {
            va_end(args);
            return false;
        }
    }

    va_end(args);
    return true;
}

void debug_hud(void* pWnd)
{
    TEXT_PRINT_F(pWnd, 10, 100, "F: %x", MINIMAP_CURRENT_FILEHASH);
    TEXT_PRINT_F(pWnd, 10, 120, "M: %x", MINIMAP_CURRENT_MAPHASH);

    EXDList* list = *((EXDList**)0x8046f670);

    if (list == NULL) return;

    for (EXDListItem* curr = list->m_pHead; curr != NULL; curr = curr->m_pNext)
    {
        void* handler = OFFSET_VAL(void*, curr, 0x14C);
        void* vtable = OFFSET_VAL(void*, handler, 0x4);
        if (vtable != (void*)0x80422510) {
            continue;
        }

        u32 flags = OFFSET_VAL(u32, handler, 0x3DC);
        TEXT_PRINT_F(pWnd, 10, 140, "%x", flags);

        break;
    }
}

