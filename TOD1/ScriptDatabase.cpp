#include <algorithm>
#include <cstring>
#include <functional>
#include "ScriptDatabase.h"
#include "ScriptExecutionContext.h"
#include "VirtualHud.h"
#include "Platform.h"
#include "GfxInternal.h"
#include "MemoryCards.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#ifdef PLATFORM_LINUX
#include <SDL2/SDL.h>
#endif
#include <string>
#include <unordered_set>
#include <cstdio>
#include <cstdlib>
#include <map>
#include "LogDump.h"
#include "Timer.h"
#include "Globals.h"
#include "EntityType.h"
#include "AssetManager.h"
#include "NothingType.h"
#include "StructType.h"
#include "ListType.h"
#include "Entity.h"
#include "Scene.h"
#include "ScriptThread.h"
#include "TruthType.h" // complete TruthType for IntroMain's AddLocal(tTRUTH) registration
#include "BuiltinType.h" // tBuiltin for IntroMain MenuBuilder_723E70 GetSystemLanguage
#include "Sprite.h" // Sprite::SetSpriteSize for IntroMain MenuBuilder_723E70
#include "LoadScreenNode.h"
#include "LoadScreenInfo.h" // LoadScreenInfo::WaitingForStartupMenu for HUD_SettingsMenu (Linux)
#include "TextBox.h" // TextBox::SetText for IntroMain MenuBuilder_723E70
#include "TextSlot.h" // tTextSlot and TextSlot::GetNumberOfTextIndicies for the startup menu pages
#include "Control.h" // Control::GetKeyStr/SetKeyStr for HUD_SettingsMenu 0x477/0x478
#include "IntegerType.h" // complete IntegerType for IntroMain AddLocal(tINTEGER)
#include "StringType.h" // complete StringType for IntroMain AddLocal(tSTRING)
#include "NumberType.h" // complete NumberType for IntroMain AddLocal(tNUMBER)
#include "SoundSlot.h" // SoundSlot statics for IntroMain @725980 FadeCheck sound fade
#include "StreamedSoundBuffers.h" // StreamedSoundBuffers::RememberSoundRenderer for HUD_intermission @484FE0
#include "InputKeyboard.h" // g_InputKeyboard for IntroMain @725980 menu input poll
#include "InputMouse.h" // g_InputMouse for IntroMain @725980 menu input poll
#include "VectorType.h" // complete VectorType for character_sentry_ai AddLocal(tVECTOR)
#include "QuaternionType.h" // complete QuaternionType for character_sentry_ai AddLocal(tQUATERNION)
#include "Character.h" // complete Character for bird_root opacity timer (@4A5BA0 SetOpacity)
#include "AnimLayer.h" // complete AnimLayer for character_root Helper_5C7E50 SetIsFrozen (@5010E0)
#include "Navigator.h" // complete Navigator for character_navigator/powerup_ctrl ports
#include "Model.h" // complete Model for character_deathpose_placeholder SetModelRes cast
#include "MotionLayer.h" // complete MotionLayer for character_root State_5C53B0 track calls (@543B40 et al.)
#include "AnimSlot.h" // complete AnimSlot/tAnimSlot for the slide-wire hang animation fallback
#include "MotionAnimSlot.h" // complete MotionAnimSlot for the animslot data-script VmCalls
#include "CollisionProbe.h" // complete CollisionProbe for character_physic_ctrl probe setters (@571A00/@571A20)
#include "Shadow.h"
#include "SoundEmitter.h" // complete Shadow for database_mission_specific SetComplexity (@543B00) // complete CollisionProbe for character_physic_ctrl probe setters (@571A00/@571A20)

bool g_P0MissionCascadeParked = false;
bool g_P0MissionStartParked = false;
bool g_LoadCtrlBlockLoadFinished = false;

//  NOTE: actual source path "/data_baked/tnt/production/_c++_/scriptresource.cpp".
std::vector<GlobalProperty>  GlobalPropertiesList;
std::map<String, unsigned int> GlobalPropertiesMap;
std::vector<GlobalCommand>  GlobalCommandsList;
std::map<String, unsigned int> GlobalCommandsMap;
std::vector<Scriptbaked*> Scriptbaked::ScriptsList;
std::vector<Node*> Scriptbaked::SceneScriptEntitiesList;

unsigned int GlobalPropertyListChecksum;
bool   GlobalPropertyListChecksumObtained;
unsigned int GlobalCommandListChecksum;
bool   GlobalCommandListChecksumObtained;
void* GlobalScriptsArray[410];
Node* CacheScriptNode;
Node* CommonScriptNode;
Node* CommonAnimSlotScriptNode;
Node* CommonTriggerScriptNode;
Node* IntroCommonScriptNode;

//  Native checksum format (@873445 properties / @871DD5 commands, observed
//  on the unpacked EXE): for each entry, append the entry index as a
//  little-endian int32 followed by its name+type (properties) or
//  return-type (commands) string, with no separators; the CRC covers the
//  whole buffer. The previous in-tree version omitted the index prefix
//  and stopped at 10000 accumulated bytes - both artefacts of the
//  decompilation (native grows a 0x19000-byte buffer instead). That is
//  why the computed builtin checksum never matched SCRIPT_PROPERTIES_BUILTIN_CRC.
static unsigned int CalcIndexedListChecksum(const std::vector<String>& texts)
{
    std::string buffer;
    for (size_t i = 0; i < texts.size(); ++i)
    {
        const uint32_t index = (uint32_t)i;
        buffer.append((const char*)&index, sizeof(index));
        buffer.append(texts[i].m_Str, texts[i].m_Length);
    }

    //  Diagnostic aid for checksum-delta investigation: with
    //  TOD_CHECKSUM_DUMP set, append the entry strings (one per line,
    //  index first) to that path so CRC variants can be searched
    //  offline against SCRIPT_PROPERTIES_BUILTIN_CRC.
    if (const char* dumpPath = std::getenv("TOD_CHECKSUM_DUMP"))
    {
        if (FILE* dump = std::fopen(dumpPath, "a"))
        {
            std::fprintf(dump, "-- count=%zu --\n", texts.size());
            for (size_t i = 0; i < texts.size(); ++i)
                std::fprintf(dump, "%zu\t%.*s\n", i, (int)texts[i].m_Length, texts[i].m_Str);
            std::fclose(dump);
        }
    }

    return (unsigned int)Utils::CalcCRC32(buffer.data(), buffer.size());
}

unsigned int GetGlobalPropertyListChecksum()
{
    if (GlobalPropertyListChecksumObtained)
        return GlobalPropertyListChecksum;

    std::vector<String> texts;
    texts.reserve(GlobalPropertiesList.size());
    for (std::vector<GlobalProperty>::const_iterator it = GlobalPropertiesList.cbegin(); it != GlobalPropertiesList.cend(); ++it)
    {
        String tempstr;
        it->GetNameAndType(tempstr);
        texts.push_back(tempstr);
    }

    GlobalPropertyListChecksum = CalcIndexedListChecksum(texts);
    GlobalPropertyListChecksumObtained = true;
    return GlobalPropertyListChecksum;
}

unsigned int GetGlobalCommandListChecksum()
{
    if (GlobalCommandListChecksumObtained)
        return GlobalCommandListChecksum;

    std::vector<String> texts;
    texts.reserve(GlobalCommandsList.size());
    for (std::vector<GlobalCommand>::iterator it = GlobalCommandsList.begin(); it != GlobalCommandsList.end(); ++it)
    {
        String tempstr;
        it->GetReturnTypeString(tempstr);
        texts.push_back(tempstr);
    }

    GlobalCommandListChecksum = CalcIndexedListChecksum(texts);
    GlobalCommandListChecksumObtained = true;
    return GlobalCommandListChecksum;
}

extern unsigned int GetGlobalPropertyListSize()
{
    return GlobalPropertiesList.size();
}

extern unsigned int GetGlobalCommandListSize()
{
    return GlobalCommandsList.size();
}

// ---------------------------------------------------------------------------
// Canonical built-in property table.
//
// Recovered from the reference binary (unpacked_no_dvd/TOD.exe). The order of
// this table defines the global built-in property ids, so it must not be
// reordered or edited without new binary evidence. It is pre-registered before
// the per-type X::Register() calls run; those calls then only attach getters/
// setters to the already-allocated ids (GetProperty(...) de-dups by name).
//
// Validated anchors (global ids): id=0, script_priority=1, block_id=2,
// pos=12, orient=13, name=15, key=268, sprite_size=419, movie=528,
// gamename=706, imagefile=710; total entries=711.
// ---------------------------------------------------------------------------
static const char* const kCanonicalBuiltinProperties[] =
{
    "id:integer", // 0 Entity
    "script_priority:integer", // 1 Entity
    "block_id:integer", // 2 Entity
    "typename:string", // 3 Node
    "script:string", // 4 Node
    "order:integer", // 5 Node
    "renderordergroup:integer", // 6 Node
    "parent:Entity", // 7 Node
    "disable_on_cutscene:truth", // 8 Node
    "fragment:string", // 9 Node
    "flags:integer", // 10 Node
    "representation:integer", // 11 Node
    "pos:vector", // 12 Node
    "orient:quaternion", // 13 Node
    "use_aux_quadtree:truth", // 14 Node
    "name:string", // 15 Node
    "lod_threshold:number", // 16 Node
    "fade_threshold:number", // 17 Node
    "slow_fade:truth", // 18 Node
    "traverse_distance:number", // 19 Node
    "scene:Entity", // 20 Node
    "firstchild:Entity", // 21 Node
    "nextsibling:Entity", // 22 Node
    "lod_distance:number", // 23 Node
    "lod_fade:number", // 24 Node
    "lod:integer", // 25 Node
    "is_tagged_for_unload:truth", // 26 Node
    "unique_id0:integer", // 27 Node
    "unique_id1:integer", // 28 Node
    "UserType:integer", // 29 Node
    "IgnoreList:string", // 30 Node
    "boundradius:number", // 31 NodeSpatial
    "offset:number", // 32 Camera
    "nearclip:number", // 33 Camera
    "farclip:number", // 34 Camera
    "fov:number", // 35 Camera
    "dynlightcullrange:number", // 36 Camera
    "msep1:truth", // 37 Model
    "modelres:string", // 38 Model
    "msep2:truth", // 39 Model
    "opacity:number", // 40 Model
    "addblend:truth", // 41 Model
    "disablezwrite:truth", // 42 Model
    "use_hard_alpha_factor:truth", // 43 Model
    "hard_alpha_factor:number", // 44 Model
    "active_texture_set:integer", // 45 Model
    "number_of_textures_sets:integer", // 46 Model
    "solo_pivot:integer", // 47 Model
    "place_in_hud:truth", // 48 Model
    "use_virtual_hud:truth", // 49 Model
    "msep3:truth", // 50 Model
    "dynamically_lit:truth", // 51 Model
    "statically_lit:truth", // 52 Model
    "backside_transparent:truth", // 53 Model
    "single_color_mode:truth", // 54 Model
    "blocks_static_light:truth", // 55 Model
    "pivot_hide_list:list(integer)", // 56 Model
    "depth_sorted:truth", // 57 Model
    "timemultiplier:number", // 58 Scene
    "rewindtimemultiplier:number", // 59 Scene
    "initmode:truth", // 60 Scene
    "windsize:number", // 61 Scene
    "playmode:integer", // 62 Scene
    "rewindresumetime:number", // 63 Scene
    "rewindresumetime_ms:integer", // 64 Scene
    "left:number", // 65 MockupBox
    "right:number", // 66 MockupBox
    "front:number", // 67 MockupBox
    "back:number", // 68 MockupBox
    "height:number", // 69 MockupBox
    "texture:string", // 70 MockupBox
    "CollisionFlags:integer", // 71 MockupBox
    "metrictexturemode:truth", // 72 MockupBox
    "metrictexturemultiplier:number", // 73 MockupBox
    "freeze:truth", // 74 Character
    "bonecontrol:truth", // 75 Character
    "draw_phys_data:truth", // 76 Character
    "attachment:string", // 77 Character
    "is_player_character:truth", // 78 Character
    "physics_on:truth", // 79 Character
    "phys_world_gravity_vec:vector", // 80 Character
    "character_sep1:truth", // 81 Character
    "phys_Pony_damping:number", // 82 Character
    "phys_Pony_weight:number", // 83 Character
    "phys_Pony_restlength:number", // 84 Character
    "phys_Pony_num_iterations:integer", // 85 Character
    "phys_Pony_z_axislimit_on:truth", // 86 Character
    "phys_Pony_z_axis_end:number", // 87 Character
    "character_sep2:truth", // 88 Character
    "phys_BreastL_damping:number", // 89 Character
    "phys_BreastL_weight:number", // 90 Character
    "phys_BreastL_restlength:number", // 91 Character
    "phys_BreastL_num_iterations:integer", // 92 Character
    "character_sep3:truth", // 93 Character
    "phys_BreastR_damping:number", // 94 Character
    "phys_BreastR_weight:number", // 95 Character
    "phys_BreastR_restlength:number", // 96 Character
    "phys_BreastR_num_iterations:integer", // 97 Character
    "character_sep4:truth", // 98 Character
    "phys_Belly_damping:number", // 99 Character
    "phys_Belly_weight:number", // 100 Character
    "phys_Belly_restlength:number", // 101 Character
    "phys_Belly_num_iterations:integer", // 102 Character
    "character_sep5:truth", // 103 Character
    "phys_TrouserL_damping:number", // 104 Character
    "phys_TrouserL_weight:number", // 105 Character
    "phys_TrouserL_restlength:number", // 106 Character
    "phys_TrouserL_XLimit:number", // 107 Character
    "phys_TrouserL_num_iterations:integer", // 108 Character
    "character_sep6:truth", // 109 Character
    "phys_TrouserR_damping:number", // 110 Character
    "phys_TrouserR_weight:number", // 111 Character
    "phys_TrouserR_restlength:number", // 112 Character
    "phys_TrouserR_XLimit:number", // 113 Character
    "phys_TrouserR_num_iterations:integer", // 114 Character
    "character_sep7:truth", // 115 Character
    "phys_TrouserSideWayTolerance:number", // 116 Character
    "phys_TrouserWideness:number", // 117 Character
    "target1:string", // 118 AnimSlot
    "loopmode1:integer", // 119 AnimSlot
    "speed:number", // 120 AnimSlot
    "crossblendspeed:number", // 121 AnimSlot
    "crossblendframes:integer", // 122 AnimSlot
    "stallfirstframe:truth", // 123 AnimSlot
    "override_average_x:number", // 124 AnimSlot
    "override_average_y:number", // 125 AnimSlot
    "override_average_z:number", // 126 AnimSlot
    "override_escape_x:number", // 127 AnimSlot
    "override_escape_y:number", // 128 AnimSlot
    "override_escape_z:number", // 129 AnimSlot
    "anim_flags:integer", // 130 AnimSlot
    "dummy0:truth", // 131 MotionAnimSlot
    "M_PassiveAnimType:integer", // 132 MotionAnimSlot
    "M_AimAnimType:integer", // 133 MotionAnimSlot
    "M_ShootAnimType:integer", // 134 MotionAnimSlot
    "M_DefaultAnimDict:integer", // 135 MotionAnimSlot
    "M_ShootAndAimDict:integer", // 136 MotionAnimSlot
    "M_AimAllowed:truth", // 137 MotionAnimSlot
    "M_AimHighLow:truth", // 138 MotionAnimSlot
    "dummy1:truth", // 139 MotionAnimSlot
    "G_PassiveAnimType:integer", // 140 MotionAnimSlot
    "G_AimAnimType:integer", // 141 MotionAnimSlot
    "G_ShootAnimType:integer", // 142 MotionAnimSlot
    "G_DefaultAnimDict:integer", // 143 MotionAnimSlot
    "G_ShootAndAimDict:integer", // 144 MotionAnimSlot
    "G_AimAllowed:truth", // 145 MotionAnimSlot
    "G_AimHighLow:truth", // 146 MotionAnimSlot
    "dummy2:truth", // 147 MotionAnimSlot
    "AL_PassiveAnimType:integer", // 148 MotionAnimSlot
    "AL_AimAnimType:integer", // 149 MotionAnimSlot
    "AL_ShootAnimType:integer", // 150 MotionAnimSlot
    "AL_DefaultAnimDict:integer", // 151 MotionAnimSlot
    "AL_ShootAndAimDict:integer", // 152 MotionAnimSlot
    "AL_AimAllowed:truth", // 153 MotionAnimSlot
    "AL_AimHighLow:truth", // 154 MotionAnimSlot
    "dummy3:truth", // 155 MotionAnimSlot
    "D_PassiveAnimType:integer", // 156 MotionAnimSlot
    "D_AimAnimType:integer", // 157 MotionAnimSlot
    "D_ShootAnimType:integer", // 158 MotionAnimSlot
    "D_DefaultAnimDict:integer", // 159 MotionAnimSlot
    "D_ShootAndAimDict:integer", // 160 MotionAnimSlot
    "D_AimAllowed:truth", // 161 MotionAnimSlot
    "D_AimHighLow:truth", // 162 MotionAnimSlot
    "dummy4:truth", // 163 MotionAnimSlot
    "HG_PassiveAnimType:integer", // 164 MotionAnimSlot
    "HG_AimAnimType:integer", // 165 MotionAnimSlot
    "HG_ShootAnimType:integer", // 166 MotionAnimSlot
    "HG_DefaultAnimDict:integer", // 167 MotionAnimSlot
    "HG_ShootAndAimDict:integer", // 168 MotionAnimSlot
    "HG_AimAllowed:truth", // 169 MotionAnimSlot
    "HG_AimHighLow:truth", // 170 MotionAnimSlot
    "dummy5:truth", // 171 MotionAnimSlot
    "SH_PassiveAnimType:integer", // 172 MotionAnimSlot
    "SH_AimAnimType:integer", // 173 MotionAnimSlot
    "SH_ShootAnimType:integer", // 174 MotionAnimSlot
    "SH_DefaultAnimDict:integer", // 175 MotionAnimSlot
    "SH_ShootAndAimDict:integer", // 176 MotionAnimSlot
    "SH_AimAllowed:truth", // 177 MotionAnimSlot
    "SH_AimHighLow:truth", // 178 MotionAnimSlot
    "dummy6:truth", // 179 MotionAnimSlot
    "MG_PassiveAnimType:integer", // 180 MotionAnimSlot
    "MG_AimAnimType:integer", // 181 MotionAnimSlot
    "MG_ShootAnimType:integer", // 182 MotionAnimSlot
    "MG_DefaultAnimDict:integer", // 183 MotionAnimSlot
    "MG_ShootAndAimDict:integer", // 184 MotionAnimSlot
    "MG_AimAllowed:truth", // 185 MotionAnimSlot
    "MG_AimHighLow:truth", // 186 MotionAnimSlot
    "CurrAnimInfoListIndex:integer", // 187 MotionAnimSlot
    "CurrAnimListIndex:integer", // 188 MotionAnimSlot
    "ActionAnimInfoList_PassiveAnimType:integer", // 189 MotionAnimSlot
    "ActionAnimInfoList_AimAnimType:integer", // 190 MotionAnimSlot
    "ActionAnimInfoList_ShootAnimType:integer", // 191 MotionAnimSlot
    "ActionAnimInfoList_DefaultAnimDict:integer", // 192 MotionAnimSlot
    "ActionAnimInfoList_ShootAndAimDict:integer", // 193 MotionAnimSlot
    "ActionAnimInfoList_AimAllowed:truth", // 194 MotionAnimSlot
    "ActionAnimInfoList_AimHighLow:truth", // 195 MotionAnimSlot
    "ActionAnimList_WeaponClass:string", // 196 MotionAnimSlot
    "ActionAnimList_Passive:Entity", // 197 MotionAnimSlot
    "ActionAnimList_AimLow:Entity", // 198 MotionAnimSlot
    "ActionAnimList_AimHigh:Entity", // 199 MotionAnimSlot
    "ActionAnimList_ShootLow:Entity", // 200 MotionAnimSlot
    "ActionAnimList_ShootHigh:Entity", // 201 MotionAnimSlot
    "playing:truth", // 202 AnimLayer
    "looping:truth", // 203 AnimLayer
    "target_anim:integer", // 204 AnimLayer
    "weight:number", // 205 AnimLayer
    "crosstarget1:Entity", // 206 AnimLayer
    "crosstarget2:Entity", // 207 AnimLayer
    "playpos1:number", // 208 AnimLayer
    "playpos2:number", // 209 AnimLayer
    "crossblendfactor:number", // 210 AnimLayer
    "targetcrossblendfactor:number", // 211 AnimLayer
    "event:integer", // 212 AnimLayer
    "blendfinishedevent:integer", // 213 AnimLayer
    "targetanim:Entity", // 214 AnimLayer
    "blendinanim:Entity", // 215 AnimLayer
    "blendoutanim:Entity", // 216 AnimLayer
    "motionlayer:Entity", // 217 AnimLayer
    "overridetarget1:truth", // 218 AnimLayer
    "overridetarget2:truth", // 219 AnimLayer
    "overridegamepivotpos1:vector", // 220 AnimLayer
    "overridegamepivotpos2:vector", // 221 AnimLayer
    "getclearoverridetarget1onblendfinished:truth", // 222 AnimLayer
    "getclearoverridetarget2onblendfinished:truth", // 223 AnimLayer
    "speedmultiplier:number", // 224 AnimLayer
    "cutscene:string", // 225 CutscenePlayer
    "looped:truth", // 226 CutscenePlayer
    "timepos:number", // 227 CutscenePlayer
    "framepos:integer", // 228 CutscenePlayer
    "cam_nearclip:number", // 229 CutscenePlayer
    "cam_dynlights_cullrange:number", // 230 CutscenePlayer
    "override_current_camera:truth", // 231 CutscenePlayer
    "active_camera_anim:string", // 232 CutscenePlayer
    "before_start_event:string", // 233 CutscenePlayer
    "after_stop_event:string", // 234 CutscenePlayer
    "default_inherit:truth", // 235 CutscenePlayer
    "worldstartpos:vector", // 236 MotionLayer
    "worldstartorient:quaternion", // 237 MotionLayer
    "worldendpos:vector", // 238 MotionLayer
    "worldendorient:quaternion", // 239 MotionLayer
    "updateabsolute:truth", // 240 MotionLayer
    "width:number", // 241 CollisionBox
    "length:number", // 242 CollisionBox
    "radius:number", // 243 CollisionSphere
    "extrusion:number", // 244 CollisionSphere
    "movectrl:Entity", // 245 Navigator
    "active:truth", // 246 Navigator
    "maxlookahead:number", // 247 Navigator
    "movectrlcommand:integer", // 248 Navigator
    "obstaclecheckinterval:number", // 249 Navigator
    "TargetPoint:vector", // 250 Navigator
    "NextTargetPoint:vector", // 251 Navigator
    "Path2:list(vector)", // 252 Navigator
    "PathPoint:integer", // 253 Navigator
    "PathFraction:number", // 254 Navigator
    "PathFinishedEvent:integer", // 255 Navigator
    "NextObstacleCheckTime:integer", // 256 Navigator
    "ObstacleFound:truth", // 257 Navigator
    "ObstacleNormal:vector", // 258 Navigator
    "ObstacleDist:number", // 259 Navigator
    "connections:list(Entity)", // 260 SignPost
    "framerate:number", // 261 Track
    "pingpong:truth", // 262 Track
    "reverse:truth", // 263 Track
    "connectends:truth", // 264 Track
    "spline:truth", // 265 Track
    "customspeed:truth", // 266 Track
    "showexample:truth", // 267 Track
    "key:integer", // 268 Control
    "keystr:string", // 269 Control
    "angle:number", // 270 CollisionProbe
    "dynamicmask:integer", // 271 CollisionProbe
    "usermask:integer", // 272 CollisionProbe
    "nodes:list(Entity)", // 273 CollisionProbe
    "touchingnodes:list(Entity)", // 274 CollisionProbe
    "ClosestNode:Entity", // 275 CollisionProbe
    "ClosestCollisionVolume:integer", // 276 CollisionProbe
    "RealNode:Entity", // 277 CollisionProbe
    "ClosestNormal:vector", // 278 CollisionProbe
    "ResolvedPos:vector", // 279 CollisionProbe
    "ContactPos:vector", // 280 CollisionProbe
    "MinDistance:number", // 281 CollisionProbe
    "SurfaceID:integer", // 282 CollisionProbe
    "MaterialID:integer", // 283 CollisionProbe
    "HintNode:Entity", // 284 CollisionProbe
    "HintCollisionVolume:integer", // 285 CollisionProbe
    "OptimisticMode:truth", // 286 CollisionProbe
    "coll_mass:number", // 287 RigidBody
    "Elasticity:number", // 288 RigidBody
    "Grounded:truth", // 289 RigidBody
    "angularmomentum:vector", // 290 RigidBody
    "coll_linear_speed:vector", // 291 RigidBody
    "coll_angular_speed:vector", // 292 RigidBody
    "Orientation_t:quaternion", // 293 RigidBody
    "Position_t:vector", // 294 RigidBody
    "current_velocity:vector", // 295 OverdoseVehicle
    "spring_k:number", // 296 OverdoseVehicle
    "spring_damping:number", // 297 OverdoseVehicle
    "stiffness:number", // 298 OverdoseVehicle
    "realmainbody_default_y:number", // 299 OverdoseVehicle
    "LF_spring:number", // 300 OverdoseVehicle
    "RF_spring:number", // 301 OverdoseVehicle
    "RR_spring:number", // 302 OverdoseVehicle
    "LR_spring:number", // 303 OverdoseVehicle
    "LeftRearWheelMaterial:integer", // 304 OverdoseVehicle
    "RightRearWheelMaterial:integer", // 305 OverdoseVehicle
    "front_point_velocity:vector", // 306 OverdoseVehicle
    "rear_point_velocity:vector", // 307 OverdoseVehicle
    "bike:truth", // 308 OverdoseVehicle
    "RealWheel_LF:Entity", // 309 OverdoseVehicle
    "RealWheel_RF:Entity", // 310 OverdoseVehicle
    "RealWheel_RR:Entity", // 311 OverdoseVehicle
    "RealWheel_LR:Entity", // 312 OverdoseVehicle
    "realmainbody:Entity", // 313 OverdoseVehicle
    "damagectrl:Entity", // 314 OverdoseVehicle
    "car_contact_list:list(truth)", // 315 OverdoseVehicle
    "CV_List:list(integer)", // 316 OverdoseVehicle
    "dist_List:list(number)", // 317 OverdoseVehicle
    "normal_List:list(vector)", // 318 OverdoseVehicle
    "LastNormal_list:list(vector)", // 319 OverdoseVehicle
    "Hintnode_list:list(Entity)", // 320 OverdoseVehicle
    "Groundprobe:Entity", // 321 OverdoseVehicle
    "wheel_radius:number", // 322 OverdoseVehicle
    "tilt:number", // 323 OverdoseVehicle
    "is_out_of_bounds:truth", // 324 OverdoseVehicle
    "driveable_ground:truth", // 325 OverdoseVehicle
    "front_point_t:vector", // 326 OverdoseVehicle
    "rear_point_t:vector", // 327 OverdoseVehicle
    "roll_angle_t:number", // 328 OverdoseVehicle
    "tilt_angle_speed:number", // 329 OverdoseVehicle
    "axle_height:number", // 330 OverdoseVehicle
    "cpppropertiesinited:truth", // 331 OverdoseVehicle
    "scale:vector", // 332 StretchModel
    "fog_type:integer", // 333 Fog
    "start:number", // 334 Fog
    "end:number", // 335 Fog
    "density:number", // 336 Fog
    "color_rgb:vector", // 337 Fog
    "WindSpeed:number", // 338 Wind
    "WindFlux:number", // 339 Wind
    "WindFrenzy:number", // 340 Wind
    "FrenzyAngle:number", // 341 Wind
    "VariationSpeed:number", // 342 Wind
    "WindInfluence:number", // 343 Cloth
    "Damping:number", // 344 Cloth
    "Iterations:integer", // 345 Cloth
    "BoundingRadius:number", // 346 Cloth
    "AllwaysUpdate:truth", // 347 Cloth
    "MotionBlur:number", // 348 GFXEffect
    "Brightness:number", // 349 GFXEffect
    "Saturation:number", // 350 GFXEffect
    "LightBleeding:number", // 351 GFXEffect
    "VignetteIntensity:number", // 352 GFXEffect
    "VignetteColor:vector", // 353 GFXEffect
    "VignetteShape:number", // 354 GFXEffect
    "VignetteSize:number", // 355 GFXEffect
    "VignetteTexture:string", // 356 GFXEffect
    "NoiseIntensity:number", // 357 GFXEffect
    "NoiseBlendMode:integer", // 358 GFXEffect
    "NoiseTexture:string", // 359 GFXEffect
    "Shadowradius:number", // 360 Shadow
    "ShadowradiusX:number", // 361 Shadow
    "ShadowradiusY:number", // 362 Shadow
    "Bonename:string", // 363 Shadow
    "Complexity:integer", // 364 Shadow
    "AlignRotation:truth", // 365 Shadow
    "BlendMode:integer", // 366 LensFlare
    "Size:number", // 367 LensFlare
    "FadeCameraAngle1:number", // 368 LensFlare
    "FadeCameraAngle2:number", // 369 LensFlare
    "FadeCamBlindDiming:number", // 370 LensFlare
    "FadeFlareAngle:number", // 371 LensFlare
    "InverseFlareAngle:truth", // 372 LensFlare
    "SizeReduction:number", // 373 LensFlareManager
    "FadeDistance:number", // 374 LensFlareManager
    "EmitterSize:number", // 375 LensFlareManager
    "OcclusionFactor:number", // 376 LensFlareManager
    "LineCheckLength:number", // 377 LensFlareManager
    "BufferSize:integer", // 378 DecalManager
    "PerFrameFillSize:integer", // 379 DecalManager
    "Category:integer", // 380 SurroundGeometry
    "FarDistance:number", // 381 SurroundGeometry
    "CloseDistance:number", // 382 SurroundGeometry
    "MaxCount:integer", // 383 SurroundGeometry
    "Variation:number", // 384 SurroundGeometry
    "Model1:string", // 385 SurroundGeometry
    "Properbility1:number", // 386 SurroundGeometry
    "Model2:string", // 387 SurroundGeometry
    "Properbility2:number", // 388 SurroundGeometry
    "Model3:string", // 389 SurroundGeometry
    "Properbility3:number", // 390 SurroundGeometry
    "Model4:string", // 391 SurroundGeometry
    "Properbility4:number", // 392 SurroundGeometry
    "RandomSeed:number", // 393 SurroundGeometry
    "ObjectDensity:number", // 394 DynamicSurroundGeometry
    "SpawnRate:number", // 395 DynamicSurroundGeometry
    "Texture1:string", // 396 DynamicSurroundGeometry
    "Texture2:string", // 397 DynamicSurroundGeometry
    "Texture3:string", // 398 DynamicSurroundGeometry
    "Texture4:string", // 399 DynamicSurroundGeometry
    "InitialHeight:number", // 400 DynamicSurroundGeometry
    "Mass:number", // 401 DynamicSurroundGeometry
    "MassSize:number", // 402 DynamicSurroundGeometry
    "WindFactor:number", // 403 DynamicSurroundGeometry
    "WindLift:number", // 404 DynamicSurroundGeometry
    "WindLiftHeight:number", // 405 DynamicSurroundGeometry
    "AirResistanceY:number", // 406 DynamicSurroundGeometry
    "AirResistanceXZ:number", // 407 DynamicSurroundGeometry
    "RotResistanceY:number", // 408 DynamicSurroundGeometry
    "RotResistanceXZ:number", // 409 DynamicSurroundGeometry
    "ForceOffset:number", // 410 DynamicSurroundGeometry
    "ForceRotate:number", // 411 DynamicSurroundGeometry
    "dynamic_emission:truth", // 412 Light
    "static_emission:truth", // 413 Light
    "light_type:integer", // 414 Light
    "light_color_rgb:vector", // 415 Light
    "static_color_rgb:vector", // 416 Light
    "range:number", // 417 Light
    "is_negative_light:truth", // 418 Light
    "sprite_size:vector", // 419 Sprite
    "is_3d:truth", // 420 Sprite
    "is_screen_relative:truth", // 421 Sprite
    "cullmode:integer", // 422 Sprite
    "prioritylayer:integer", // 423 Sprite
    "infinite_distance:truth", // 424 Sprite
    "constant_size_mode:integer", // 425 Sprite
    "const_size_near:number", // 426 Sprite
    "const_size_far:number", // 427 Sprite
    "const_size_far_shrink:number", // 428 Sprite
    "AxisAlign3d:integer", // 429 Sprite
    "v1u:number", // 430 Sprite
    "v1v:number", // 431 Sprite
    "v2u:number", // 432 Sprite
    "v2v:number", // 433 Sprite
    "v3u:number", // 434 Sprite
    "v3v:number", // 435 Sprite
    "v4u:number", // 436 Sprite
    "v4v:number", // 437 Sprite
    "color_rgb1:vector", // 438 Sprite
    "color_a1:number", // 439 Sprite
    "color_rgb2:vector", // 440 Sprite
    "color_a2:number", // 441 Sprite
    "color_rgb3:vector", // 442 Sprite
    "color_a3:number", // 443 Sprite
    "color_rgb4:vector", // 444 Sprite
    "color_a4:number", // 445 Sprite
    "enable_mouse_input:truth", // 446 Sprite
    "textres_mode:truth", // 447 TextBox
    "font:string", // 448 TextBox
    "text:string", // 449 TextBox
    "textslot_by_name:string", // 450 TextBox
    "use_slot_index:truth", // 451 TextBox
    "view_all_slot_indices:truth", // 452 TextBox
    "textslot_index:integer", // 453 TextBox
    "text_color:vector", // 454 TextBox
    "text_color2:vector", // 455 TextBox
    "use_glyph_ignore_color:truth", // 456 TextBox
    "scale_if_widescreen:truth", // 457 TextBox
    "text_scale:vector", // 458 TextBox
    "horizontal_spacing:number", // 459 TextBox
    "vertical_spacing:number", // 460 TextBox
    "asciioffset:integer", // 461 TextBox
    "horizontal_alignment:integer", // 462 TextBox
    "vertical_alignment:integer", // 463 TextBox
    "actualboxsize:vector", // 464 TextBox
    "stringwidth:integer", // 465 TextBox
    "vertical_scroll:number", // 466 TextBox
    "vertical_clip:truth", // 467 TextBox
    "textres:string", // 468 TextSlot
    "current_index:integer", // 469 TextSlot
    "text_string_identifier:string", // 470 TextSlot
    "number_of_text_indices:integer", // 471 TextSlot
    "current_text_content:string", // 472 TextSlot
    "damage_type:integer", // 473 Bullet
    "impulse_multiplier:number", // 474 Bullet
    "sound:string", // 475 SoundSlot
    "minrange:number", // 476 SoundSlot
    "maxrange:number", // 477 SoundSlot
    "rolloff:number", // 478 SoundSlot
    "doppler_effect_on:truth", // 479 SoundSlot
    "doppler_factor:number", // 480 SoundSlot
    "cut_at_maxrange:truth", // 481 SoundSlot
    "volume:number", // 482 SoundSlot
    "lfe_level:number", // 483 SoundSlot
    "center_channel_only:truth", // 484 SoundSlot
    "back_channels:truth", // 485 SoundSlot
    "pitch:number", // 486 SoundSlot
    "hard_pause:truth", // 487 SoundSlot
    "follow_camera:truth", // 488 SoundSlot
    "randompitch_mode:truth", // 489 SoundSlot
    "randompitch_length:number", // 490 SoundSlot
    "randomvolume_mode:truth", // 491 SoundSlot
    "randomvolume_length:number", // 492 SoundSlot
    "static_mode:truth", // 493 SoundSlot
    "streaming_sound:string", // 494 SoundSlot
    "enable3d:truth", // 495 SoundSlot
    "priority:integer", // 496 SoundSlot
    "solomode:truth", // 497 SoundSlot
    "isplaying:truth", // 498 SoundSlot
    "streaming_sound_fullpath_direct:string", // 499 SoundSlot
    "group:integer", // 500 SoundSlot
    "global_time_pitchfactor:number", // 501 SoundSlot
    "stopmessage:integer", // 502 SoundEmitter
    "lfe_channel:truth", // 503 SoundEmitter
    "no_update_pos:truth", // 504 SoundEmitter
    "send_message_to_parent:truth", // 505 SoundEmitter
    "follow_cam_offset:vector", // 506 SoundEmitter
    "end_block_delay_time:number", // 507 SoundEmitter
    "current_soundslot:Entity", // 508 SoundEmitter
    "next_play_as_2d:truth", // 509 SoundEmitter
    "is_curr_soundslot_streamed_and_alloc:truth", // 510 SoundEmitter
    "lsep1:truth", // 511 StaticLighting
    "lightingfile:string", // 512 StaticLighting
    "target_block_id:integer", // 513 StaticLighting
    "lighting_method:integer", // 514 StaticLighting
    "lsep2:truth", // 515 StaticLighting
    "num_photons:integer", // 516 StaticLighting
    "chance_of_reflection:number", // 517 StaticLighting
    "gamma_correction:number", // 518 StaticLighting
    "singlecolormultiplier:number", // 519 StaticLighting
    "lsep3:truth", // 520 StaticLighting
    "max_sample_radius:number", // 521 StaticLighting
    "samples_per_vert:integer", // 522 StaticLighting
    "min_sample_photons:integer", // 523 StaticLighting
    "max_lod_sample_radius:number", // 524 StaticLighting
    "lsep4:truth", // 525 StaticLighting
    "cutoff_area:number", // 526 StaticLighting
    "lsep5:truth", // 527 StaticLighting
    "movie:string", // 528 MoviePlayer
    "scaleX:number", // 529 MoviePlayer
    "scaleY:number", // 530 MoviePlayer
    "displacementX:integer", // 531 MoviePlayer
    "displacementY:integer", // 532 MoviePlayer
    "EmitterFadeThreshold:number", // 533 ParticleSystem
    "EmitterRadius:number", // 534 ParticleSystem
    "UseRealTime:truth", // 535 ParticleSystem
    "sep6:truth", // 536 ParticleSystem
    "MaxParticles:integer", // 537 ParticleSystem
    "EmitterLifeTime:number", // 538 ParticleSystem
    "EmitterDelay:number", // 539 ParticleSystem
    "LinkNext:truth", // 540 ParticleSystem
    "InitialTrigger:truth", // 541 ParticleSystem
    "sep1:truth", // 542 ParticleSystem
    "OpacityVariation:number", // 543 ParticleSystem
    "ColorVector:vector", // 544 ParticleSystem
    "sep2:truth", // 545 ParticleSystem
    "LifeTime:number", // 546 ParticleSystem
    "LifeTimeVariation:number", // 547 ParticleSystem
    "ExplicitBirthOnly:truth", // 548 ParticleSystem
    "BirthRate:number", // 549 ParticleSystem
    "BirthRateVariation:number", // 550 ParticleSystem
    "BirthDistance:number", // 551 ParticleSystem
    "BirthDistFade:number", // 552 ParticleSystem
    "FadeInTime:number", // 553 ParticleSystem
    "FadeOutTime:number", // 554 ParticleSystem
    "sep5:truth", // 555 ParticleSystem
    "SizeVariation:number", // 556 ParticleSystem
    "GrowthFactor:number", // 557 ParticleSystem
    "GrowthFade:truth", // 558 ParticleSystem
    "sep4:truth", // 559 ParticleSystem
    "RandomOffsetX:number", // 560 ParticleSystem
    "RandomOffsetY:number", // 561 ParticleSystem
    "RandomOffsetZ:number", // 562 ParticleSystem
    "DirVariation:number", // 563 ParticleSystem
    "DirScaleX:number", // 564 ParticleSystem
    "DirScaleY:number", // 565 ParticleSystem
    "DirScaleZ:number", // 566 ParticleSystem
    "DirScaleZRing:truth", // 567 ParticleSystem
    "SpeedVariation:number", // 568 ParticleSystem
    "InheritEmitterSpeed:number", // 569 ParticleSystem
    "RotationX:number", // 570 ParticleSystem
    "RotationY:number", // 571 ParticleSystem
    "RotationZ:number", // 572 ParticleSystem
    "RotationVariation:number", // 573 ParticleSystem
    "Has2DEmitter:truth", // 574 ParticleSystem
    "AxisAlign:integer", // 575 ParticleSystem
    "TumbleSpeed:number", // 576 ParticleSystem
    "TumbleAmp:number", // 577 ParticleSystem
    "Turbulence:number", // 578 ParticleSystem
    "sep3:truth", // 579 ParticleSystem
    "ParticleGravity:number", // 580 ParticleSystem
    "GlobalWindFactor:number", // 581 ParticleSystem
    "Friction:number", // 582 ParticleSystem
    "KeyTime:number", // 583 GEKeyFrame
    "KeyTranslationX:number", // 584 GEKeyFrame
    "KeyTranslationY:number", // 585 GEKeyFrame
    "KeyTranslationZ:number", // 586 GEKeyFrame
    "KeyScaleX:number", // 587 GEKeyFrame
    "KeyScaleY:number", // 588 GEKeyFrame
    "KeyScaleZ:number", // 589 GEKeyFrame
    "KeyRotationX:number", // 590 GEKeyFrame
    "KeyRotationY:number", // 591 GEKeyFrame
    "KeyRotationZ:number", // 592 GEKeyFrame
    "KeyOpacity:number", // 593 GEKeyFrame
    "KeyTextureScroll:number", // 594 GEKeyFrame
    "EffectFadeThreshold:number", // 595 GeometryEffect
    "EffectRadius:number", // 596 GeometryEffect
    "gesep0:truth", // 597 GeometryEffect
    "EffectLifeTime:number", // 598 GeometryEffect
    "TriggerAtStart:truth", // 599 GeometryEffect
    "is_target_bracket:truth", // 600 GeometryEffect
    "psep1:truth", // 601 ProfilerInput
    "profiletype:integer", // 602 ProfilerInput
    "currentpage:integer", // 603 ProfilerInput
    "linesperpage:integer", // 604 ProfilerInput
    "sortbycolumn:integer", // 605 ProfilerInput
    "sortascending:truth", // 606 ProfilerInput
    "psep6:truth", // 607 ProfilerInput
    "enableoutput:truth", // 608 ProfilerInput
    "profopacity:number", // 609 ProfilerInput
    "psep2:truth", // 610 ProfilerInput
    "codeprofilemode:integer", // 611 ProfilerInput
    "psep3:truth", // 612 ProfilerInput
    "traverseprofilemode:integer", // 613 ProfilerInput
    "psep4:truth", // 614 ProfilerInput
    "scriptprofilemode:integer", // 615 ProfilerInput
    "profilescript:string", // 616 ProfilerInput
    "psep5:truth", // 617 ProfilerInput
    "command:string", // 618 ProfilerInput
    "gametime_ms:integer", // 619 BuiltinType
    "realtime_ms:integer", // 620 BuiltinType
    "gametime:number", // 621 BuiltinType
    "realtime:number", // 622 BuiltinType
    "timepassed:number", // 623 BuiltinType
    "gametimepassed:number", // 624 BuiltinType
    "realtimepassed:number", // 625 BuiltinType
    "pi:number", // 626 BuiltinType
    "in_vector:vector", // 627 BuiltinType
    "out_vector:vector", // 628 BuiltinType
    "right_vector:vector", // 629 BuiltinType
    "left_vector:vector", // 630 BuiltinType
    "up_vector:vector", // 631 BuiltinType
    "down_vector:vector", // 632 BuiltinType
    "zero_vector:vector", // 633 BuiltinType
    "WarnDelayedException:truth", // 634 BuiltinType
    "selected_soundrenderer:integer", // 635 BuiltinType
    "usemodelbound:truth", // 636 PlaceHolder
    "createcollisionnode:truth", // 637 PlaceHolder
    "collisionpivot:integer", // 638 PlaceHolder
    "ResourceType:integer", // 639 CharacterPlaceHolder
    "Status:integer", // 640 CharacterPlaceHolder
    "PopSensitiveType:integer", // 641 CharacterPlaceHolder
    "Locked:truth", // 642 CharacterPlaceHolder
    "IsVIP:truth", // 643 CharacterPlaceHolder
    "VIPTimer:number", // 644 CharacterPlaceHolder
    "Model:integer", // 645 CharacterPlaceHolder
    "Real_Active_Texture_Set:integer", // 646 CharacterPlaceHolder
    "StoredDamage:number", // 647 CharacterPlaceHolder
    "OrgHealth:number", // 648 CharacterPlaceHolder
    "CallBackNode:integer", // 649 CharacterPlaceHolder
    "PhysicModel:integer", // 650 CharacterPlaceHolder
    "ForceDynamicNodeName:string", // 651 CharacterPlaceHolder
    "MissionObjectiveKill:truth", // 652 CharacterPlaceHolder
    "Use_AISubType_Data:truth", // 653 CharacterPlaceHolder
    "AISubType:integer", // 654 CharacterPlaceHolder
    "Morale:integer", // 655 CharacterPlaceHolder
    "Wait_until_Aggressive:number", // 656 CharacterPlaceHolder
    "DesiredRange:integer", // 657 CharacterPlaceHolder
    "CustomDesiredRange:number", // 658 CharacterPlaceHolder
    "DontHunt:truth", // 659 CharacterPlaceHolder
    "When_Shot:integer", // 660 CharacterPlaceHolder
    "IgnoreActionBreaks:truth", // 661 CharacterPlaceHolder
    "IgnoreWeaponDrop:truth", // 662 CharacterPlaceHolder
    "IgnoreMagnet:truth", // 663 CharacterPlaceHolder
    "Ignore_Hit_Anim:integer", // 664 CharacterPlaceHolder
    "Goto_Movement:integer", // 665 CharacterPlaceHolder
    "Always_Complete_Goto:truth", // 666 CharacterPlaceHolder
    "Ignore_5M_rule:truth", // 667 CharacterPlaceHolder
    "BackUpWeapon:integer", // 668 CharacterPlaceHolder
    "Is_ConeHead:truth", // 669 CharacterPlaceHolder
    "Is_Buddy:truth", // 670 CharacterPlaceHolder
    "GotopointDamage_mod:number", // 671 CharacterPlaceHolder
    "Health_modify:integer", // 672 CharacterPlaceHolder
    "Damage_modify:integer", // 673 CharacterPlaceHolder
    "HeadShot_Damage:integer", // 674 CharacterPlaceHolder
    "Health_mod:number", // 675 CharacterPlaceHolder
    "Damage_mod:number", // 676 CharacterPlaceHolder
    "Marco_sqr_dist:number", // 677 CharacterPlaceHolder
    "PointValue_mod:integer", // 678 CharacterPlaceHolder
    "InflictorValue_mod:integer", // 679 CharacterPlaceHolder
    "FactionID:integer", // 680 CharacterPlaceHolder
    "UsingModifiedFaction:truth", // 681 CharacterPlaceHolder
    "UsingSecretFaction:truth", // 682 CharacterPlaceHolder
    "SecretFaction:integer", // 683 CharacterPlaceHolder
    "PedestrianGroup:integer", // 684 CharacterPlaceHolder
    "LockedType:truth", // 685 CharacterPlaceHolder
    "FallbackModel:integer", // 686 CharacterPlaceHolder
    "CurrentModel:integer", // 687 CharacterPlaceHolder
    "PreviousModel:integer", // 688 CharacterPlaceHolder
    "StoreTrig:truth", // 689 CharacterPlaceHolder
    "StoreAlarm:truth", // 690 CharacterPlaceHolder
    "StorePriority:truth", // 691 CharacterPlaceHolder
    "StoreTrigType:integer", // 692 CharacterPlaceHolder
    "passenger_seat:integer", // 693 CharacterPlaceHolder
    "was_passenger:truth", // 694 CharacterPlaceHolder
    "ObjectSubType:integer", // 695 HavocPlaceHolder
    "Default_particle_effect:integer", // 696 HavocPlaceHolder
    "Replace_pivot_ID:integer", // 697 HavocPlaceHolder
    "com_ID:integer", // 698 HavocPlaceHolder
    "Broken:truth", // 699 HavocPlaceHolder
    "GoodieSubType:integer", // 700 GoodiePlaceHolder
    "Respawnable:truth", // 701 GoodiePlaceHolder
    "RespawnTime:number", // 702 GoodiePlaceHolder
    "WeaponSubType:integer", // 703 WeaponPlaceHolder
    "MeleeWeaponSubType:integer", // 704 WeaponPlaceHolder
    "BulletDrop:integer", // 705 WeaponPlaceHolder
    "gamename:string", // 706 MemoryCards
    "ps2sleslicense:string", // 707 MemoryCards
    "ps2sluslicense:string", // 708 MemoryCards
    "savefilesize:integer", // 709 MemoryCards
    "imagefile:string", // 710 LoadScreenNode
};

void RegisterCanonicalBuiltinProperties()
{
    const size_t count = sizeof(kCanonicalBuiltinProperties) / sizeof(kCanonicalBuiltinProperties[0]);
    for (size_t i = 0; i < count; ++i)
        GetProperty(kCanonicalBuiltinProperties[i], true);
}

int GetPropertyIdByName(const char* const propertyname)
{
    char propname[256] = {};
    const char* const colon = strchr(propertyname, ':');
    const size_t namelen = colon ? (size_t)(colon - propertyname) : strlen(propertyname);
    strncpy_s(propname, sizeof(propname), propertyname, namelen);
    // NOTE: GlobalPropertiesMap is keyed by lower-case names (see GetProperty),
    // so the lookup key must be lower-cased too. Without this, registrations
    // with upper-case characters (e.g. "CV_List") bypass the global de-dup.
    String::ToLowerCase(propname);

    const std::map<String, unsigned int>::const_iterator& it = GlobalPropertiesMap.find(propname);
    if (it == GlobalPropertiesMap.cend())
        return -1;
    else
        return it->second;
}

int GetCommandByName_Impl(const char* const commandname)
{
    String cmdname = commandname;
    cmdname.ToLowerCase();

    const std::map<String, unsigned int>::const_iterator& it = GlobalCommandsMap.find(cmdname);
    if (it == GlobalCommandsMap.cend())
        return -1;
    else
        return it->second;
}

int GetCommandByName(const char* const commandname)
{
    const char* const ddotpos = strchr(commandname, ':');
    if (ddotpos)
    {
        char cmdname[256] = {};
        strncpy(cmdname, commandname, ddotpos - commandname);

        return GetCommandByName_Impl(cmdname);
    }
    else
        return GetCommandByName_Impl(commandname);
}

short GetProperty(const char* const propertyname, bool existing)
{
    if (!GlobalPropertiesList.size())
        GlobalPropertiesList.reserve(6100);

    const char* ddotpos = strchr(propertyname, ':');
    if (!ddotpos)
    {
        LogDump::LogA("unable to register property '%s' - it does not specify a type", propertyname);
        return -1;
    }

    int propid = GetPropertyIdByName(propertyname);
    const char* proptype = ddotpos + 1;
    if (existing && propid >= 0)
    {
        if (strncmp(GlobalPropertiesList[propid].m_PropertyType->TypeName.m_Str, proptype, strlen(proptype)) == NULL)
        {
#if defined INCLUDE_FIXES && defined VERBOSELOG
            LogDump::LogA("Property \"%s\" was already registered with id=%d!\n", propertyname, propid);
#endif
            return propid;
        }
        else
            return -1;
    }
    else
    {
        DataType::LoadScript(proptype);

        unsigned int propind = GlobalPropertiesList.size();
        GlobalPropertiesList.emplace_back(propertyname, propind);

        char propname[256] = {};
        strncpy(propname, propertyname, ddotpos - propertyname);
        String::ToLowerCase(propname);

        GlobalPropertiesMap[propname] = propind;
        GlobalPropertyListChecksumObtained = false;

#if defined INCLUDE_FIXES && defined VERBOSELOG
        LogDump::LogA("Property \"%s\" has been registered with id=%d\n", propertyname, propind);
#endif

        return propind;
    }
}

int32_t GetCommand(const char* const commandname, bool existing)
{
    if (!GlobalCommandsList.size())
        GlobalCommandsList.reserve(3000);

    int cmdid = GetCommandByName(commandname);
    const char* const ddotpos = strchr(commandname, ':');
    if (existing && cmdid >= 0)
    {
        if (ddotpos)
            DataType::GetTypeByName(ddotpos + 1);

#if defined INCLUDE_FIXES && defined VERBOSELOG
        LogDump::LogA("Command \"%s\" already exists with id=%d!\n", commandname, cmdid);
#endif

        return cmdid;
    }
    else
    {
        int commandind = GlobalCommandsList.size();
        GlobalCommandsList.emplace_back(commandname, commandind);
        //  Mirror GetProperty above: a new registration invalidates the
        //  cached checksum. Without this the engine kept returning the
        //  builtin-only (294-entry) commands checksum after ReadDatabaseFile
        //  appended the full command list, so it could never match the
        //  asset-side full-list checksum (0xE5AE7722).
        GlobalCommandListChecksumObtained = false;

        if (ddotpos)
        {
            char cmdname[256] = {};
            strncpy(cmdname, commandname, ddotpos - commandname);
            String::ToLowerCase(cmdname);
            GlobalCommandsMap[cmdname] = commandind;
        }
        else
        {
            String cmdkey = commandname;
            cmdkey.ToLowerCase();
            GlobalCommandsMap[cmdkey] = commandind;
        }

#if defined INCLUDE_FIXES && defined VERBOSELOG
        LogDump::LogA("Command \"%s\" has been registered with id=%d!\n", commandname, commandind);
#endif

        return commandind;
    }
}

void ReadDatabaseFile(const char* path)
{
    LogDump::LogA("Loading script database\n");
    FileBuffer dbfile(path, 0x21, true);

    if (!dbfile.IsFileOpen())
    {
        LogDump::LogA("Script database '%s' could not be opened\n", path);
        return;
    }

    DWORD timeStart = Timer::GetMilliseconds();
    unsigned int totalProperties = NULL;
    unsigned int totalMessages = NULL;

    dbfile.Read(&totalProperties, sizeof(totalProperties));
    GlobalPropertiesList.reserve(totalProperties);

    for (unsigned int i = 0; i < totalProperties; i++)
    {
        char propertyName[128] = {};
        unsigned int propertyNameLen = NULL;

        dbfile.Read(&propertyNameLen, sizeof(propertyNameLen));
        dbfile.Read(propertyName, propertyNameLen);

        GetProperty(propertyName, false);
    }

    dbfile.Read(&totalMessages, sizeof(totalMessages));
    GlobalCommandsList.reserve(totalMessages);

    for (uint32_t i = 0; i < totalMessages; i++)
    {
        char messageName[128] = {};
        size_t messageNameLen = NULL;

        dbfile.Read(&messageNameLen, sizeof(messageNameLen));
        dbfile.Read(messageName, messageNameLen);

        GetCommand(messageName, false);
    }

    LogDump::LogA("Done loading script database (%dms)\n", Timer::GetMilliseconds() - timeStart);
#ifdef INCLUDE_FIXES
    LogDump::LogA("Read %d properties and %d commands\n", totalProperties, totalMessages);
#endif
}

bool FindScript(const char* const scriptname, String& zipname)
{
    if (Script::ScriptsPath.m_Length == NULL)
        return false;

    char scriptnamefull[256] = {};
    sprintf(scriptnamefull, "%s.script", scriptname);

    if (FileBuffer::SearchScriptFile(Script::ScriptsPath.m_Str, scriptnamefull, zipname))
        return true;

    LogDump::LogA("Script '%s.script' not found (search path is '%s')\n", scriptname, Script::ScriptsPath.m_Str);
    return false;
}

void LoadScripts()
{
    // NOTE: register built-in scripts.
    StructType::ScriptFieldsList fields;
    fields.Add("RecievingEntity", DataType::LoadScript("Entity"), 0);
    fields.Add("Damage", DataType::LoadScript("number"), 0);
    fields.Add("Owner", DataType::LoadScript("Entity"), 0);
    fields.Add("inflictor_node", DataType::LoadScript("Entity"), 0);
    fields.Add("RecievingCollVolume", DataType::LoadScript("Entity"), 0);
    fields.Add("CollisionImpulse", DataType::LoadScript("vector"), 0);
    fields.Add("Peercontactpoint", DataType::LoadScript("vector"), 0);
    fields.Add("Damage_type", DataType::LoadScript("integer"), 0);

    new StructType("Take_a_hit_info", fields);
    fields.Clear();

    fields.Add("pBlock", DataType::LoadScript("Entity"), 0);
    fields.Add("sTeleportName", DataType::LoadScript("string"), 0);

    new StructType("s_BlockLoad", fields);
    fields.Clear();

    fields.Add("pResource", DataType::LoadScript("Entity"), 0);
    fields.Add("pPlaceholder", DataType::LoadScript("Entity"), 0);

    new StructType("s_GenericRes", fields);
    fields.Clear();

    fields.Add("pPlaceholder", DataType::LoadScript("Entity"), 0);
    fields.Add("RangeSqr", DataType::LoadScript("number"), 0);
    fields.Add("bInView", DataType::LoadScript("truth"), 0);
    fields.Add("bIsVisible", DataType::LoadScript("truth"), 0);

    new StructType("s_PlaceholderPriority", fields);
    fields.Clear();

    fields.Add("RightHandGunList", DataType::LoadScript("list(truth)"), 0);
    fields.Add("LeftHandGunList", DataType::LoadScript("list(truth)"), 0);
    fields.Add("AmmoList", DataType::LoadScript("list(integer)"), 0);
    fields.Add("MaxAmmoList", DataType::LoadScript("list(integer)"), 0);
    fields.Add("AmmoInPrimWeapon", DataType::LoadScript("list(integer)"), 0);
    fields.Add("AmmoInSecWeapon", DataType::LoadScript("list(integer)"), 0);

    new StructType("s_Inventory", fields);
    fields.Clear();

    fields.Add("pPlaceHolder", DataType::LoadScript("Entity"), 0);
    fields.Add("vLocalPosition", DataType::LoadScript("vector"), 0);

    new StructType("s_AIPassenger", fields);
    fields.Clear();

    fields.Add("PowerUpList", DataType::LoadScript("list(integer)"), 0);
    fields.Add("MaxPowerUpList", DataType::LoadScript("list(integer)"), 0);

    new StructType("s_PowerUpInventory", fields);
    fields.Clear();

    fields.Add("Type", DataType::LoadScript("integer"), 0);
    fields.Add("Sprite", DataType::LoadScript("Entity"), 0);
    fields.Add("BGSprite", DataType::LoadScript("Entity"), 0);
    fields.Add("OrgSize", DataType::LoadScript("vector"), 0);
    fields.Add("NormalSize", DataType::LoadScript("vector"), 0);
    fields.Add("NormalPos", DataType::LoadScript("vector"), 0);
    fields.Add("SelectedSize", DataType::LoadScript("vector"), 0);
    fields.Add("SelectedPos", DataType::LoadScript("vector"), 0);
    fields.Add("AmountTB", DataType::LoadScript("Entity"), 0);
    fields.Add("AmountTB_BG", DataType::LoadScript("Entity"), 0);

    new StructType("s_PowerUpSprite", fields);
    fields.Clear();

    fields.Add("BlipSprite", DataType::LoadScript("Entity"), 0);
    fields.Add("LocationSprite", DataType::LoadScript("Entity"), 0);
    fields.Add("atchedEntity", DataType::LoadScript("Entity"), 0);
    fields.Add("EntityType", DataType::LoadScript("integer"), 0);
    fields.Add("SubMapIndex", DataType::LoadScript("integer"), 0);

    new StructType("s_RadarBlip", fields);
    fields.Clear();

    fields.Add("OptionName", DataType::LoadScript("integer"), 0);
    fields.Add("TextField", DataType::LoadScript("Entity"), 0);
    fields.Add("TextFieldBG", DataType::LoadScript("Entity"), 0);
    fields.Add("OptionAction", DataType::LoadScript("integer"), 0);

    new StructType("s_MenuOption", fields);
    fields.Clear();

    fields.Add("TaxiZapEntry", DataType::LoadScript("Entity"), 0);
    fields.Add("EntryIcon", DataType::LoadScript("Entity"), 0);
    fields.Add("ShowIcon", DataType::LoadScript("truth"), 0);
    fields.Add("EntryText", DataType::LoadScript("integer"), 0);
    fields.Add("EntryType", DataType::LoadScript("integer"), 0);
    fields.Add("EntryDetailTextType", DataType::LoadScript("integer"), 0);
    fields.Add("EntryDetailTextIndex", DataType::LoadScript("integer"), 0);
    fields.Add("EntrySpacing", DataType::LoadScript("truth"), 0);
    fields.Add("IsActiveEntry", DataType::LoadScript("truth"), 0);

    new StructType("s_TaxiZapOptions", fields);
    fields.Clear();

    fields.Add("IsAchieved", DataType::LoadScript("truth"), 0);
    fields.Add("NameTextField", DataType::LoadScript("Entity"), 0);
    fields.Add("NameTextFieldBG", DataType::LoadScript("Entity"), 0);
    fields.Add("ScoreTextField", DataType::LoadScript("Entity"), 0);
    fields.Add("Stroke3", DataType::LoadScript("Entity"), 0);
    fields.Add("Stroke4", DataType::LoadScript("Entity"), 0);
    fields.Add("FlashEffect", DataType::LoadScript("Entity"), 0);
    fields.Add("AwardType", DataType::LoadScript("integer"), 0);
    fields.Add("AwardAP", DataType::LoadScript("integer"), 0);
    fields.Add("AwardModelList", DataType::LoadScript("list(Entity)"), 0);
    fields.Add("AwardModelListBg", DataType::LoadScript("list(Entity)"), 0);
    fields.Add("NumOfAwards", DataType::LoadScript("integer"), 0);

    new StructType("s_ScoreBar", fields);
    fields.Clear();

    fields.Add("TextBox", DataType::LoadScript("Entity"), 0);
    fields.Add("TextBoxBG", DataType::LoadScript("Entity"), 0);
    fields.Add("BounceSpeed", DataType::LoadScript("number"), 0);
    fields.Add("OrgScale", DataType::LoadScript("number"), 0);
    fields.Add("MaxScale", DataType::LoadScript("number"), 0);
    fields.Add("Expand", DataType::LoadScript("truth"), 0);

    new StructType("s_BounceText", fields);
    fields.Clear();

    fields.Add("Placeholder", DataType::LoadScript("Entity"), 0);
    fields.Add("StartPoint", DataType::LoadScript("vector"), 0);
    fields.Add("NewPoint", DataType::LoadScript("Entity"), 0);
    fields.Add("LastPoint", DataType::LoadScript("Entity"), 0);
    fields.Add("currenttime", DataType::LoadScript("number"), 0);
    fields.Add("at_pos", DataType::LoadScript("truth"), 0);

    new StructType("s_ped_resource", fields);
    fields.Clear();

    fields.Add("pBone", DataType::LoadScript("Entity"), 0);
    fields.Add("vCurrentAngle", DataType::LoadScript("vector"), 0);
    fields.Add("vTargetAngle", DataType::LoadScript("vector"), 0);
    fields.Add("Speed", DataType::LoadScript("number"), 0);
    fields.Add("eRotateSpace", DataType::LoadScript("integer"), 0);
    fields.Add("bActive", DataType::LoadScript("truth"), 0);

    new StructType("s_CtrlBone", fields);
    fields.Clear();

    fields.Add("Objective", DataType::LoadScript("Entity"), 0);
    fields.Add("Show", DataType::LoadScript("truth"), 0);
    fields.Add("Status", DataType::LoadScript("integer"), 0);

    new StructType("s_Mission_Objective", fields);
    fields.Clear();

    fields.Add("Mission_Valid", DataType::LoadScript("truth"), 0);
    fields.Add("Mission", DataType::LoadScript("integer"), 0);
    fields.Add("Mission_type", DataType::LoadScript("integer"), 0);
    fields.Add("Award_achived", DataType::LoadScript("integer"), 0);
    fields.Add("Mission_Entity", DataType::LoadScript("Entity"), 0);
    fields.Add("Mission_complete", DataType::LoadScript("truth"), 0);
    fields.Add("Mission_open", DataType::LoadScript("truth"), 0);
    fields.Add("Mission_name", DataType::LoadScript("integer"), 0);
    fields.Add("Mission_start_submap", DataType::LoadScript("integer"), 0);
    fields.Add("Highest_Score", DataType::LoadScript("integer"), 0);
    fields.Add("Current_Score", DataType::LoadScript("integer"), 0);
    fields.Add("L_Combo", DataType::LoadScript("number"), 0);
    fields.Add("Best_Move_string", DataType::LoadScript("string"), 0);
    fields.Add("Best_Move", DataType::LoadScript("integer"), 0);
    fields.Add("FollowUpMission", DataType::LoadScript("integer"), 0);
    fields.Add("MissionConditions", DataType::LoadScript("list(Entity)"), 0);
    fields.Add("ObjectiveList", DataType::LoadScript("list(Entity)"), 0);

    new StructType("s_Mission_data", fields);
    fields.Clear();

    fields.Add("TextBox", DataType::LoadScript("Entity"), 0);
    fields.Add("TextBox_BG", DataType::LoadScript("Entity"), 0);
    fields.Add("SlideUpTime", DataType::LoadScript("number"), 0);
    fields.Add("StartSlideTime", DataType::LoadScript("number"), 0);
    fields.Add("SlideX", DataType::LoadScript("number"), 0);
    fields.Add("SlideY", DataType::LoadScript("number"), 0);
    fields.Add("FromPos", DataType::LoadScript("vector"), 0);
    fields.Add("TargetPos", DataType::LoadScript("vector"), 0);
    fields.Add("FromOpacity", DataType::LoadScript("number"), 0);
    fields.Add("TargetOpacity", DataType::LoadScript("number"), 0);
    fields.Add("StayTime", DataType::LoadScript("number"), 0);
    fields.Add("InUse", DataType::LoadScript("truth"), 0);

    new StructType("s_ComboAwardString", fields);
    fields.Clear();

    fields.Add("MoveName", DataType::LoadScript("integer"), 0);
    fields.Add("Bonus", DataType::LoadScript("integer"), 0);
    fields.Add("GoodieAward", DataType::LoadScript("integer"), 0);
    fields.Add("MoveBitName", DataType::LoadScript("integer"), 0);
    fields.Add("SoundIndex", DataType::LoadScript("integer"), 0);
    fields.Add("SoundFrequency", DataType::LoadScript("number"), 0);
    fields.Add("CCmove", DataType::LoadScript("integer"), 0);

    new StructType("s_UniqueComboMove", fields);
    fields.Clear();

    fields.Add("KillsNeeded", DataType::LoadScript("integer"), 0);
    fields.Add("ComboBonus", DataType::LoadScript("integer"), 0);
    fields.Add("GoodieAwards", DataType::LoadScript("list(integer)"), 0);
    fields.Add("AwardString", DataType::LoadScript("integer"), 0);

    new StructType("s_ComboAward", fields);
    fields.Clear();

    fields.Add("Position", DataType::LoadScript("vector"), 0);
    fields.Add("CurrentHealth", DataType::LoadScript("number"), 0);
    fields.Add("CurrentWeapons", DataType::LoadScript("list(string)"), 0);
    fields.Add("AmmoActiveWeapon", DataType::LoadScript("number"), 0);

    new StructType("s_StatusPoint", fields);
    fields.Clear();

    fields.Add("ActionsPoints", DataType::LoadScript("integer"), 0);
    fields.Add("EnemyKills", DataType::LoadScript("integer"), 0);
    fields.Add("NeutralKills", DataType::LoadScript("integer"), 0);
    fields.Add("BarrelsKilled", DataType::LoadScript("integer"), 0);
    fields.Add("AvarageHealth", DataType::LoadScript("number"), 0);
    fields.Add("UsedKillTypes", DataType::LoadScript("list(string)"), 0);
    fields.Add("MostOftenKill", DataType::LoadScript("list(integer)"), 0);
    fields.Add("LargestCombo", DataType::LoadScript("string"), 0);
    fields.Add("DrivingCar", DataType::LoadScript("integer"), 0);
    fields.Add("MenuOpened", DataType::LoadScript("integer"), 0);
    fields.Add("MaxNumOfWeapon", DataType::LoadScript("integer"), 0);
    fields.Add("MostUsedWeapon", DataType::LoadScript("integer"), 0);
    fields.Add("Medals", DataType::LoadScript("integer"), 0);

    new StructType("s_Statistics", fields);
    fields.Clear();

    fields.Add("pCallBack", DataType::LoadScript("Entity"), 0);
    fields.Add("eMessage", DataType::LoadScript("integer"), 0);
    fields.Add("nTimer", DataType::LoadScript("number"), 0);
    fields.Add("bRealTime", DataType::LoadScript("truth"), 0);

    new StructType("s_DelayedMessage", fields);
    fields.Clear();

    fields.Add("HasCollided", DataType::LoadScript("truth"), 0);
    fields.Add("ColEntity", DataType::LoadScript("Entity"), 0);
    fields.Add("ColVolume", DataType::LoadScript("Entity"), 0);
    fields.Add("ColMaterial", DataType::LoadScript("integer"), 0);
    fields.Add("ColFaceProperty", DataType::LoadScript("integer"), 0);
    fields.Add("ColNormal", DataType::LoadScript("vector"), 0);
    fields.Add("ColPos", DataType::LoadScript("vector"), 0);
    fields.Add("SetDecal", DataType::LoadScript("truth"), 0);

    new StructType("s_CollisionInfo", fields);
    fields.Clear();

    fields.Add("CollisionEntity", DataType::LoadScript("Entity"), 0);
    fields.Add("RealNode", DataType::LoadScript("Entity"), 0);
    fields.Add("CollisionPos", DataType::LoadScript("vector"), 0);
    fields.Add("ColliderEntity", DataType::LoadScript("Entity"), 0);

    new StructType("s_VehicleCollision", fields);
    fields.Clear();

    fields.Add("Sound", DataType::LoadScript("list(Entity)"), 0);
    fields.Add("Volume", DataType::LoadScript("list(number)"), 0);
    fields.Add("Min_Pause", DataType::LoadScript("list(number)"), 0);
    fields.Add("Max_Pause", DataType::LoadScript("list(number)"), 0);
    fields.Add("Position_Type", DataType::LoadScript("list(integer)"), 0);
    fields.Add("Position_Entity", DataType::LoadScript("list(Entity)"), 0);

    new StructType("Random_sound", fields);
    fields.Clear();

    fields.Add("ent_1", DataType::LoadScript("Entity"), 0);
    fields.Add("ent_2", DataType::LoadScript("Entity"), 0);

    new StructType("s_Entity_pair", fields);
    fields.Clear();

    fields.Add("Watched", DataType::LoadScript("Entity"), 0);
    fields.Add("WatchedName", DataType::LoadScript("integer"), 0);
    fields.Add("HealthPercentage", DataType::LoadScript("number"), 0);
    fields.Add("InFocus", DataType::LoadScript("truth"), 0);
    fields.Add("LocalShowTime", DataType::LoadScript("number"), 0);

    new StructType("s_HealthWatchedEntity", fields);
    fields.Clear();

    fields.Add("GamePulse", DataType::LoadScript("integer"), 0);
    fields.Add("UnderPulse", DataType::LoadScript("integer"), 0);
    fields.Add("UberPulse", DataType::LoadScript("integer"), 0);
    fields.Add("StayTime", DataType::LoadScript("number"), 0);
    fields.Add("toHighPulses", DataType::LoadScript("integer"), 0);

    new StructType("s_pulse", fields);
    fields.Clear();

    fields.Add("at_entity", DataType::LoadScript("Entity"), 0);
    fields.Add("pos_offset", DataType::LoadScript("vector"), 0);
    fields.Add("ParticleOwner", DataType::LoadScript("Entity"), 0);
    fields.Add("ParticleSys", DataType::LoadScript("Entity"), 0);
    fields.Add("at_pos", DataType::LoadScript("vector"), 0);
    fields.Add("LifeTime", DataType::LoadScript("number"), 0);

    new StructType("s_particel_dam", fields);
    fields.Clear();

    fields.Add("list_index", DataType::LoadScript("integer"), 0);
    fields.Add("dist", DataType::LoadScript("number"), 0);

    new StructType("s_list_dist", fields);
    fields.Clear();

    fields.Add("PedestrianGroup", DataType::LoadScript("integer"), 0);
    fields.Add("Minimum", DataType::LoadScript("integer"), 0);
    fields.Add("Maximum", DataType::LoadScript("integer"), 0);

    new StructType("s_neighborhood_config", fields);
    fields.Clear();

    fields.Add("PathPoint", DataType::LoadScript("Entity"), 0);
    fields.Add("Neighborhood", DataType::LoadScript("Entity"), 0);

    new StructType("s_pedestrian_points", fields);
    fields.Clear();

    fields.Add("Object", DataType::LoadScript("Entity"), 0);
    fields.Add("StartOpacity", DataType::LoadScript("number"), 0);
    fields.Add("paPerSec", DataType::LoadScript("number"), 0);
    fields.Add("DelayTimer", DataType::LoadScript("number"), 0);

    new StructType("s_fadeEntity", fields);
    fields.Clear();

    fields.Add("Valid", DataType::LoadScript("truth"), 0);
    fields.Add("Type", DataType::LoadScript("integer"), 0);
    fields.Add("Relation", DataType::LoadScript("integer"), 0);

    new StructType("s_target_cache_info", fields);
    fields.Clear();

    fields.Add("TargetScore", DataType::LoadScript("integer"), 0);
    fields.Add("OverallAwardType", DataType::LoadScript("integer"), 0);
    fields.Add("AwardString", DataType::LoadScript("integer"), 0);
    fields.Add("TutAwardString", DataType::LoadScript("integer"), 0);

    new StructType("s_Overall_Award", fields);
    fields.Clear();

    fields.Add("NotifyThis", DataType::LoadScript("Entity"), 0);
    fields.Add("RequiredScore", DataType::LoadScript("integer"), 0);

    new StructType("s_ScoreNotification", fields);
    fields.Clear();

    fields.Add("position", DataType::LoadScript("vector"), 0);
    fields.Add("normal", DataType::LoadScript("vector"), 0);
    fields.Add("type", DataType::LoadScript("integer"), 0);

    new StructType("s_waiting_decal", fields);
    fields.Clear();

    fields.Add("particle", DataType::LoadScript("Entity"), 0);
    fields.Add("target", DataType::LoadScript("Entity"), 0);
    fields.Add("impact_pos", DataType::LoadScript("vector"), 0);
    fields.Add("impact_orient", DataType::LoadScript("quaternion"), 0);

    new StructType("s_waiting_particle", fields);
    fields.Clear();

    fields.Add("position", DataType::LoadScript("vector"), 0);
    fields.Add("normal", DataType::LoadScript("vector"), 0);
    fields.Add("impact_dir", DataType::LoadScript("vector"), 0);
    fields.Add("size", DataType::LoadScript("number"), 0);
    fields.Add("type", DataType::LoadScript("integer"), 0);
    fields.Add("probe", DataType::LoadScript("Entity"), 0);
    fields.Add("ignore", DataType::LoadScript("Entity"), 0);

    new StructType("s_waiting_blood_decal", fields);
    fields.Clear();

    fields.Add("dist", DataType::LoadScript("number"), 0);
    fields.Add("FromPoint", DataType::LoadScript("Entity"), 0);
    fields.Add("ToPoint", DataType::LoadScript("Entity"), 0);
    fields.Add("OneOverLength", DataType::LoadScript("number"), 0);
    fields.Add("Status", DataType::LoadScript("integer"), 0);
    fields.Add("EndStatus", DataType::LoadScript("integer"), 0);
    fields.Add("Type", DataType::LoadScript("integer"), 0);
    fields.Add("Queue", DataType::LoadScript("list(Entity)"), 0);

    new StructType("s_traffic_section", fields);
    fields.Clear();

    fields.Add("CaptionIndex", DataType::LoadScript("integer"), 0);
    fields.Add("Tutorials", DataType::LoadScript("list(Entity)"), 0);

    new StructType("s_TutorialMenu", fields);
    fields.Clear();

    fields.Add("obj_text", DataType::LoadScript("integer"), 0);
    fields.Add("obj_text_alt", DataType::LoadScript("integer"), 0);
    fields.Add("use_pause_mode", DataType::LoadScript("truth"), 0);
    fields.Add("delay", DataType::LoadScript("number"), 0);
    fields.Add("justify", DataType::LoadScript("truth"), 0);

    new StructType("s_TutorialPopUp", fields);
    fields.Clear();

    fields.Add("logic_condition", DataType::LoadScript("integer"), 0);
    fields.Add("actor", DataType::LoadScript("Entity"), 0);

    new StructType("s_PendingLogicCondition", fields);
    fields.Clear();

    fields.Add("TutorialText", DataType::LoadScript("integer"), 0);
    fields.Add("index_list", DataType::LoadScript("list(integer)"), 0);

    new StructType("s_TutorialIndex", fields);
    fields.Clear();

    fields.Add("LanguageName", DataType::LoadScript("string"), 0);
    fields.Add("Language", DataType::LoadScript("integer"), 0);
    fields.Add("Flag", DataType::LoadScript("Entity"), 0);
    fields.Add("TextB", DataType::LoadScript("Entity"), 0);
    fields.Add("LanguageCode", DataType::LoadScript("string"), 0);

    new StructType("s_Language", fields);
    fields.Clear();

    fields.Add("unit", DataType::LoadScript("Entity"), 0);
    fields.Add("unit_pos", DataType::LoadScript("vector"), 0);
    fields.Add("unit_orient", DataType::LoadScript("quaternion"), 0);
    fields.Add("unit_velocity", DataType::LoadScript("vector"), 0);

    new StructType("element", fields);
    fields.Clear();

    fields.Add("unit", DataType::LoadScript("Entity"), 0);
    fields.Add("hinge", DataType::LoadScript("vector"), 0);
    fields.Add("unit_orient", DataType::LoadScript("quaternion"), 0);
    fields.Add("unit_angle_velocity", DataType::LoadScript("number"), 0);
    fields.Add("unit_angle", DataType::LoadScript("number"), 0);
    fields.Add("unit_max_angle", DataType::LoadScript("number"), 0);
    fields.Add("unit_zones", DataType::LoadScript("integer"), 0);
    fields.Add("unit_in_use", DataType::LoadScript("integer"), 0);
    fields.Add("unit_rotation_inverse", DataType::LoadScript("number"), 0);
    fields.Add("unit_bent_step", DataType::LoadScript("integer"), 0);
    fields.Add("unit_grav_direction", DataType::LoadScript("number"), 0);

    new StructType("hinge_element", fields);
    fields.Clear();

    fields.Add("parameter_name", DataType::LoadScript("string"), 0);
    fields.Add("parameter_value", DataType::LoadScript("number"), 0);

    new StructType("parameter", fields);
    fields.Clear();

    fields.Add("crossblend_speed", DataType::LoadScript("number"), 0);
    fields.Add("anim_slot", DataType::LoadScript("Entity"), 0);

    new StructType("crossblend_override", fields);
    fields.Clear();

    if (GlobalPropertiesList.size() == SCRIPT_PROPERTIES_BUILTIN_TOTAL)
#ifdef INCLUDE_FIXES
        LogDump::LogA("%zu built-in properties initialized.\n", GlobalCommandsList.size());
#else
        GlobalCommandsList.size(); // NOTE: why?
#endif

    //  Diagnostic (permanent): makes checksum drift visible in engine logs.
    LogDump::LogA("property checksum (builtin): computed=%08X expected=%08X count=%zu\n",
                  GetGlobalPropertyListChecksum(), (unsigned int)SCRIPT_PROPERTIES_BUILTIN_CRC,
                  GlobalPropertiesList.size());

    if (GetGlobalPropertyListChecksum() == SCRIPT_PROPERTIES_BUILTIN_CRC)
        GetGlobalCommandListChecksum();

#ifdef INCLUDE_FIXES
    char path[1024] = {};
    g_AssetManager->GetPlatformSpecificPath(path, "/data/scripts/stable/Database.bin", "bin", AssetManager::PlatformId::PC);
    ReadDatabaseFile(path);
#else
    String tmpstr;
    g_AssetManager->GetPlatformSpecificPath(tmpstr, "/data/scripts/stable/Database.bin", "bin", AssetManager::PlatformId::PC);
    ReadDatabaseFile(tmpstr.m_Str);
#endif

    if (GlobalPropertiesList.size() == SCRIPT_PROPERTIES_TOTAL)
#ifdef INCLUDE_FIXES
        LogDump::LogA("%zu more properties loaded.\n", GlobalCommandsList.size());
#else
        GlobalCommandsList.size(); // NOTE: why?
#endif

    LogDump::LogA("property checksum (loaded): computed=%08X expected=%08X count=%zu\n",
                  GetGlobalPropertyListChecksum(), (unsigned int)SCRIPT_PROPERTIES_LOADED_CRC,
                  GlobalPropertiesList.size());

    if (GetGlobalPropertyListChecksum() == SCRIPT_PROPERTIES_LOADED_CRC)
        GetGlobalCommandListChecksum();

    // NOTE: global variables?
    GlobalScriptsArray[65] = DataType::LoadScript("list(entity)");
    GlobalScriptsArray[50] = DataType::LoadScript("list(string)");
    GlobalScriptsArray[334] = DataType::LoadScript("list(truth)");
    GlobalScriptsArray[203] = DataType::LoadScript("list(list(entity))");
    GlobalScriptsArray[18] = DataType::LoadScript("list(number)");
    GlobalScriptsArray[380] = DataType::LoadScript("list(vector)");
    GlobalScriptsArray[25] = DataType::LoadScript("list(quaternion)");
    GlobalScriptsArray[372] = DataType::LoadScript("list(s_aipassenger)");
    GlobalScriptsArray[251] = DataType::LoadScript("s_aipassenger");
    GlobalScriptsArray[58] = DataType::LoadScript("list(list(integer))");
    GlobalScriptsArray[216] = DataType::LoadScript("list(integer)");
    GlobalScriptsArray[159] = DataType::LoadScript("list(s_traffic_section)");
    GlobalScriptsArray[152] = DataType::LoadScript("s_traffic_section");
    GlobalScriptsArray[28] = DataType::LoadScript("list(element)");
    GlobalScriptsArray[253] = DataType::LoadScript("list(hinge_element)");
    GlobalScriptsArray[273] = DataType::LoadScript("element");
    GlobalScriptsArray[279] = DataType::LoadScript("hinge_element");
    GlobalScriptsArray[49] = DataType::LoadScript("list(parameter)");
    GlobalScriptsArray[369] = DataType::LoadScript("list(take_a_hit_info)");
    GlobalScriptsArray[381] = DataType::LoadScript("parameter");
    GlobalScriptsArray[365] = DataType::LoadScript("list(s_tutorialmenu)");
    GlobalScriptsArray[290] = DataType::LoadScript("list(s_mission_data)");
    GlobalScriptsArray[92] = DataType::LoadScript("s_tutorialmenu");
    GlobalScriptsArray[218] = DataType::LoadScript("dict(integer)");
    GlobalScriptsArray[277] = DataType::LoadScript("s_mission_data");
    GlobalScriptsArray[336] = DataType::LoadScript("list(s_genericres)");
    GlobalScriptsArray[255] = DataType::LoadScript("s_genericres");
    GlobalScriptsArray[403] = DataType::LoadScript("list(list(s_genericres))");
    GlobalScriptsArray[148] = DataType::LoadScript("list(s_vehiclecollision)");
    GlobalScriptsArray[187] = DataType::LoadScript("s_vehiclecollision");
    GlobalScriptsArray[345] = DataType::LoadScript("list(s_target_cache_info)");
    GlobalScriptsArray[107] = DataType::LoadScript("s_target_cache_info");
    GlobalScriptsArray[179] = DataType::LoadScript("list(s_ctrlbone)");
    GlobalScriptsArray[370] = DataType::LoadScript("list(s_entity_pair)");
    GlobalScriptsArray[296] = DataType::LoadScript("s_entity_pair");
    GlobalScriptsArray[248] = DataType::LoadScript("list(list(truth))");
    GlobalScriptsArray[52] = DataType::LoadScript("list(s_neighborhood_config)");
    GlobalScriptsArray[134] = DataType::LoadScript("s_neighborhood_config");
    GlobalScriptsArray[69] = DataType::LoadScript("list(s_pendinglogiccondition)");
    GlobalScriptsArray[136] = DataType::LoadScript("s_pendinglogiccondition");
    GlobalScriptsArray[243] = DataType::LoadScript("list(s_pedestrian_points)");
    GlobalScriptsArray[43] = DataType::LoadScript("s_pedestrian_points");
    GlobalScriptsArray[306] = DataType::LoadScript("list(s_particel_dam)");
    GlobalScriptsArray[326] = DataType::LoadScript("s_particel_dam");
    GlobalScriptsArray[356] = DataType::LoadScript("list(s_list_dist)");
    GlobalScriptsArray[401] = DataType::LoadScript("s_list_dist");
    GlobalScriptsArray[182] = DataType::LoadScript("list(s_fadeentity)");
    GlobalScriptsArray[20] = DataType::LoadScript("s_fadeentity");
    GlobalScriptsArray[83] = DataType::LoadScript("list(s_blockload)");
    GlobalScriptsArray[95] = DataType::LoadScript("s_blockload");
    GlobalScriptsArray[119] = DataType::LoadScript("list(s_delayedmessage)");
    GlobalScriptsArray[165] = DataType::LoadScript("s_delayedmessage");
    GlobalScriptsArray[5] = DataType::LoadScript("list(s_waiting_blood_decal)");
    GlobalScriptsArray[294] = DataType::LoadScript("s_waiting_blood_decal");
    GlobalScriptsArray[147] = DataType::LoadScript("take_a_hit_info");
    GlobalScriptsArray[368] = DataType::LoadScript("list(s_overall_award)");
    GlobalScriptsArray[146] = DataType::LoadScript("list(s_waiting_decal)");
    GlobalScriptsArray[242] = DataType::LoadScript("list(s_waiting_particle)");
    GlobalScriptsArray[56] = DataType::LoadScript("s_waiting_decal");
    GlobalScriptsArray[68] = DataType::LoadScript("s_waiting_particle");
    GlobalScriptsArray[81] = DataType::LoadScript("list(s_language)");
    GlobalScriptsArray[247] = DataType::LoadScript("s_language");
    GlobalScriptsArray[105] = DataType::LoadScript("list(s_tutorialindex)");
    GlobalScriptsArray[104] = DataType::LoadScript("s_tutorialpopup");
    GlobalScriptsArray[94] = DataType::LoadScript("s_tutorialindex");
    GlobalScriptsArray[36] = DataType::LoadScript("list(s_tutorialpopup)");
    GlobalScriptsArray[158] = DataType::LoadScript("list(s_bouncetext)");
    GlobalScriptsArray[131] = DataType::LoadScript("s_bouncetext");
    GlobalScriptsArray[47] = DataType::LoadScript("list(s_taxizapoptions)");
    GlobalScriptsArray[265] = DataType::LoadScript("s_taxizapoptions");
    GlobalScriptsArray[231] = DataType::LoadScript("list(s_radarblip)");
    GlobalScriptsArray[169] = DataType::LoadScript("s_radarblip");
    GlobalScriptsArray[118] = DataType::LoadScript("list(s_powerupsprite)");
    GlobalScriptsArray[406] = DataType::LoadScript("s_powerupsprite");
    GlobalScriptsArray[72] = DataType::LoadScript("s_overall_award");
    GlobalScriptsArray[180] = DataType::LoadScript("list(s_scorebar)");
    GlobalScriptsArray[8] = DataType::LoadScript("list(s_menuoption)");
    GlobalScriptsArray[177] = DataType::LoadScript("s_scorebar");
    GlobalScriptsArray[343] = DataType::LoadScript("s_menuoption");
    GlobalScriptsArray[93] = DataType::LoadScript("list(s_healthwatchedentity)");
    GlobalScriptsArray[188] = DataType::LoadScript("s_healthwatchedentity");
    GlobalScriptsArray[108] = DataType::LoadScript("s_comboawardstring");
    GlobalScriptsArray[363] = DataType::LoadScript("list(s_comboaward)");
    GlobalScriptsArray[207] = DataType::LoadScript("s_comboaward");
    GlobalScriptsArray[292] = DataType::LoadScript("s_collisioninfo");
    GlobalScriptsArray[91] = DataType::LoadScript("list(s_scorenotification)");
    GlobalScriptsArray[314] = DataType::LoadScript("s_scorenotification");
    GlobalScriptsArray[138] = DataType::LoadScript("list(crossblend_override)");
    GlobalScriptsArray[1] = DataType::LoadScript("crossblend_override");
    GlobalScriptsArray[407] = DataType::LoadScript("list(s_uniquecombomove)");
    GlobalScriptsArray[15] = DataType::LoadScript("s_uniquecombomove");
    GlobalScriptsArray[221] = DataType::LoadScript("s_ctrlbone");
    GlobalScriptsArray[400] = DataType::LoadScript("random_sound");

    // NOTE: register game scripts. The includes stay inside this
    // function on purpose: the generated headers under scripts/ end
    // with bare `ClassName::Create();` statements (e.g. Character_ctrl.h)
    // that are only valid -- and only ordered correctly -- as function
    // body statements. Moving them to file scope would not compile.
    #include "scripts/common.h"
    #include "scripts/cache.h"
    #include "scripts/common_trigger.h"
    #include "scripts/common_animslot.h"
    #include "scripts/IntroCommon.h"
    #include "scripts/vehicle_sub_part_descriptor.h"
    #include "scripts/Vehicle_sound_ctrl.h"
    #include "scripts/vehicle_root.h"
    #include "scripts/vehicle_navigator.h"
    #include "scripts/vehicle_ai.h"
    #include "scripts/VehicleRepulsor.h"
    #include "scripts/trailer_ctrl.h"
    #include "scripts/pallet.h"
    #include "scripts/damage_ctrl.h"
    #include "scripts/car_move_ctrl.h"
    #include "scripts/car_collide.h"
    #include "scripts/AI_track_point.h"
    #include "scripts/AI_track.h"
    #include "scripts/tutorial_root.h"
    #include "scripts/tutorial_menu_root.h"
    #include "scripts/tutorial_ctrl.h"
    #include "scripts/target_trig_forwarder.h"
    #include "scripts/target_dummy_root.h"
    #include "scripts/target_dummy_physic_ctrl.h"
    #include "scripts/target_dummy_movectrl.h"
    #include "scripts/target_dummy_body_part.h"
    #include "scripts/target_dummy_aictrl.h"
    #include "scripts/vehicle_teleport_safe_point.h"
    #include "scripts/Trig_disabler.h"
    #include "scripts/Trigger_Root_ZAP.h"
    #include "scripts/Trigger_Root_Mission.h"
    #include "scripts/Trigger_Root_Menu.h"
    #include "scripts/Trigger_Root.h"
    #include "scripts/Trigger_Lock_To_Mounted_Weapon.h"
    #include "scripts/Trigger_direct.h"
    #include "scripts/Trigger_Condition_Vehicle.h"
    #include "scripts/Trigger_Condition_UserType.h"
    #include "scripts/Trigger_Condition_Mission_More.h"
    #include "scripts/Trigger_Condition_Mission.h"
    #include "scripts/Trigger_Condition_Logical.h"
    #include "scripts/Trigger_Condition_Counter.h"
    #include "scripts/Trigger_Condition_Base_Type.h"
    #include "scripts/Trigger_Condition.h"
    #include "scripts/Trigger_Activate_Weapons.h"
    #include "scripts/Trigger_Activate_Vignette.h"
    #include "scripts/Trigger_Activate_Tutorial_Ctrl.h"
    #include "scripts/Trigger_Activate_Tutorial.h"
    #include "scripts/Trigger_Activate_Trig_Noaction_Reactivate.h"
    #include "scripts/Trigger_Activate_Text_Effect.h"
    #include "scripts/Trigger_Activate_Sound.h"
    #include "scripts/Trigger_Activate_Reset_Character.h"
    #include "scripts/Trigger_Activate_Radar.h"
    #include "scripts/Trigger_Activate_Racing_Countdown.h"
    #include "scripts/Trigger_Activate_Prop.h"
    #include "scripts/Trigger_Activate_PlayerModel.h"
    #include "scripts/Trigger_Activate_Player.h"
    #include "scripts/Trigger_Activate_Particle.h"
    #include "scripts/Trigger_Activate_Overall_Score.h"
    #include "scripts/Trigger_Activate_Objective.h"
    #include "scripts/Trigger_Activate_Mounted_Gun.h"
    #include "scripts/Trigger_Activate_Mission.h"
    #include "scripts/Trigger_Activate_MiscEffect.h"
    #include "scripts/Trigger_Activate_Loco_Move.h"
    #include "scripts/Trigger_Activate_Load_Unload_Save.h"
    #include "scripts/Trigger_Activate_Lever.h"
    #include "scripts/Trigger_Activate_Fog.h"
    #include "scripts/Trigger_Activate_Faction.h"
    #include "scripts/Trigger_Activate_Enable_Disable.h"
    #include "scripts/Trigger_Activate_Dummy.h"
    #include "scripts/Trigger_Activate_Door.h"
    #include "scripts/Trigger_Activate_Cutscene.h"
    #include "scripts/Trigger_Activate_Countdown.h"
    #include "scripts/Trigger_Activate_Combo.h"
    #include "scripts/Trigger_Activate_Color.h"
    #include "scripts/Trigger_Activate_Camera.h"
    #include "scripts/Trigger_Activate_Area_Damage.h"
    #include "scripts/Soundtrigger_advanced.h"
    #include "scripts/Soundtrigger.h"
    #include "scripts/trafficsystem_vehicledata.h"
    #include "scripts/trafficsystem_admin.h"
    #include "scripts/trackMoveCtrl.h"
    #include "scripts/Tracking_Ctrl.h"
    #include "scripts/Gate_AICtrl.h"
    #include "scripts/GateRoot.h"
    #include "scripts/Fake_Elevator_Root.h"
    #include "scripts/Door_AICtrl.h"
    #include "scripts/DoorRoot.h"
    #include "scripts/AirVent_AICtrl.h"
    #include "scripts/AirVentRoot.h"
    #include "scripts/target_system_root.h"
    #include "scripts/target_system_probe.h"
    #include "scripts/target_system_factiontable.h"
    #include "scripts/target_system_database.h"
    #include "scripts/target_ctrl.h"
    #include "scripts/TargetVisibilityCtrl.h"
    #include "scripts/database_subtarget.h"
    #include "scripts/database_faction_relation.h"
    #include "scripts/civilian_enemies_parent.h"
    #include "scripts/prop_root.h"
    #include "scripts/prop_move_ctrl.h"
    #include "scripts/prop_ai_ctrl.h"
    #include "scripts/wear_placeholder.h"
    #include "scripts/weapon_placeholder.h"
    #include "scripts/vehicle_placeholder.h"
    #include "scripts/vaporize_object_placeholder.h"
    #include "scripts/traffic_vehicle_placeholder.h"
    #include "scripts/LoopSoundPlaceholder.h"
    #include "scripts/LightFlashPlaceholder.h"
    #include "scripts/goodie_placeholder.h"
    #include "scripts/destructable_object_placeholder.h"
    #include "scripts/character_placeholder.h"
    #include "scripts/character_deathpose_placeholder.h"
    #include "scripts/animal_placeholder.h"
    #include "scripts/Pedestriansystem.h"
    #include "scripts/Neighborhood.h"
    #include "scripts/interest_point.h"
    #include "scripts/master_mission_ctrl.h"
    #include "scripts/master_game_time_ctrl.h"
    #include "scripts/master_game_pulse_ctrl.h"
    #include "scripts/Master_DelType.h"
    #include "scripts/master_delivery_control.h"
    #include "scripts/master_ctrl_rumble_ctrl.h"
    #include "scripts/master_ctrl_on_movable_object_ctrl.h"
    #include "scripts/master_control_user_properties.h"
    #include "scripts/master_control_trigger_ctrl.h"
    #include "scripts/master_control_time_ctrl.h"
    #include "scripts/master_control_taxi_ctrl.h"
    #include "scripts/master_control_streamed_sound_Emitter.h"
    #include "scripts/master_control_simul_save.h"
    #include "scripts/master_control_select_powerup_ctrl.h"
    #include "scripts/master_control_save_ctrl_XBOX.h"
    #include "scripts/master_control_save_ctrl_PS2.h"
    #include "scripts/master_control_save_ctrl_PC.h"
    #include "scripts/master_control_save_ctrl.h"
    #include "scripts/master_control_rewind_ctrl.h"
    #include "scripts/master_control_resource_sub_ctrl.h"
    #include "scripts/master_control_resource_ctrl.h"
    #include "scripts/master_control_realtime_input_ctrl.h"
    #include "scripts/master_control_Probe_updater.h"
    #include "scripts/master_control_pedestrian_path_ctrl.h"
    #include "scripts/master_control_particle_damage_ctrl.h"
    #include "scripts/master_control_object_fade_ctrl.h"
    #include "scripts/master_control_mouse_input_ctrl.h"
    #include "scripts/master_control_LOD_ctrl.h"
    #include "scripts/master_control_load_ctrl.h"
    #include "scripts/master_control_input_ctrl.h"
    #include "scripts/master_control_gamelog_ctrl.h"
    #include "scripts/master_control_delayed_message_ctrl.h"
    #include "scripts/master_control_decal_ctrl.h"
    #include "scripts/master_control_collision_ctrl.h"
    #include "scripts/master_control_cheat_ctrl.h"
    #include "scripts/master_control_Bleed_Ctrl.h"
    #include "scripts/master_control.h"
    #include "scripts/IntroStringDB.h"
    #include "scripts/IntroMain.h"
    #include "scripts/IntroInputCtrl.h"
    #include "scripts/Introcutscene_ctrl.h"
    #include "scripts/init_IntroCommon.h"
    #include "scripts/HUD_tutorial.h"
    #include "scripts/HUD_text_enlarger.h"
    #include "scripts/HUD_text_bouncer.h"
    #include "scripts/HUD_skill_counter.h"
    #include "scripts/HUD_SimpleCountdown.h"
    #include "scripts/HUD_SettingsMenu.h"
    #include "scripts/HUD_root.h"
    #include "scripts/HUD_reward_power_up.h"
    #include "scripts/HUD_reward_message.h"
    #include "scripts/HUD_radar.h"
    #include "scripts/HUD_power_up_rewind_icon_ctrl.h"
    #include "scripts/HUD_power_up_effects_ctrl.h"
    #include "scripts/HUD_power_up.h"
    #include "scripts/HUD_pickup_effect.h"
    #include "scripts/HUD_Pause_Statistics.h"
    #include "scripts/HUD_overall_score.h"
    #include "scripts/HUD_on_foot_root.h"
    #include "scripts/HUD_objective.h"
    #include "scripts/HUD_mission.h"
    #include "scripts/HUD_menues.h"
    #include "scripts/HUD_intermission.h"
    #include "scripts/HUD_health_trigger_watch.h"
    #include "scripts/HUD_health_effects_bar.h"
    #include "scripts/HUD_health_bar.h"
    #include "scripts/HUD_fade.h"
    #include "scripts/HUD_DPad_selector_ctrl.h"
    #include "scripts/HUD_debug.h"
    #include "scripts/HUD_countdown.h"
    #include "scripts/HUD_combo_total_score_bar.h"
    #include "scripts/HUD_combo_root.h"
    #include "scripts/HUD_combo_reaction_sign.h"
    #include "scripts/HUD_combo_meter.h"
    #include "scripts/HUD_bracket_sub_ctrl.h"
    #include "scripts/HUD_bracket_ctrl.h"
    #include "scripts/HUD_ammo_bar.h"
    #include "scripts/weapon_shell_move_ctrl.h"
    #include "scripts/weapon_shell.h"
    #include "scripts/weapon_effects_ctrl.h"
    #include "scripts/Tutorial_pc_index_root.h"
    #include "scripts/Tutorial_pc_index.h"
    #include "scripts/TraficLight_ctrl.h"
    #include "scripts/TraficLight_Blocker.h"
    #include "scripts/test_fade_forwarder.h"
    #include "scripts/Take_a_hit_forwarder.h"
    #include "scripts/Subtitle.h"
    #include "scripts/SpriteFader.h"
    #include "scripts/SessionLog.h"
    #include "scripts/Rotater.h"
    #include "scripts/reverse_sprite_fader.h"
    #include "scripts/Pathtype.h"
    #include "scripts/particle_loop.h"
    #include "scripts/Material_interaction.h"
    #include "scripts/MarcoDist.h"
    #include "scripts/light_ctrl.h"
    #include "scripts/Lever_Root.h"
    #include "scripts/init_cache.h"
    #include "scripts/Gotopath_point.h"
    #include "scripts/Goodie_Default.h"
    #include "scripts/global_weapon_list.h"
    #include "scripts/global_shell_list.h"
    #include "scripts/global_prop_list.h"
    #include "scripts/GFX_controller.h"
    #include "scripts/generic_particle_emitter.h"
    #include "scripts/generic_object_effect.h"
    #include "scripts/FOG_Controller.h"
    #include "scripts/default_weapon.h"
    #include "scripts/Default_Shutter.h"
    #include "scripts/default_prop.h"
    #include "scripts/default_mounted_weapon.h"
    #include "scripts/default_loopSoundEmitters.h"
    #include "scripts/default_lightEmitters.h"
    #include "scripts/default_Lever.h"
    #include "scripts/default_grenade.h"
    #include "scripts/default_deathPosePlaceholders.h"
    #include "scripts/Controller_input.h"
    #include "scripts/ClothTextureAnimate.h"
    #include "scripts/Bullet_Manager.h"
    #include "scripts/AA_chain_gun_AICtrl.h"
    #include "scripts/AA_chain_gun.h"
    #include "scripts/node_trigger_activator.h"
    #include "scripts/node_collision_damage.h"
    #include "scripts/Model_Animator.h"
    #include "scripts/MemorySummary.h"
    #include "scripts/MemoryCard.h"
    #include "scripts/Magnet.h"
    #include "scripts/Ladder_Root.h"
    #include "scripts/gotopoint.h"
    #include "scripts/Conveyor_root.h"
    #include "scripts/CollisionWarning.h"
    #include "scripts/wind_mill.h"
    #include "scripts/virgilio_sign.h"
    #include "scripts/Particle_on_Hit.h"
    #include "scripts/Hydrant_Root.h"
    #include "scripts/Destroyable_Object_Sensor.h"
    #include "scripts/Destroyable_Object_Move_Ctrl.h"
    #include "scripts/Destroyable_Object_Healthbar_Ctrl.h"
    #include "scripts/Destroyable_Objects_Sound_Ctrl.h"
    #include "scripts/Destroyable_Objects_AI_Ctrl.h"
    #include "scripts/Destroyable_Object.h"
    #include "scripts/barrel_respawn_manager.h"
    #include "scripts/barrel_catapult.h"
    #include "scripts/Demo_Node.h"
    #include "scripts/default_mission_sounds.h"
    #include "scripts/default_global_light.h"
    #include "scripts/default_GFX.h"
    #include "scripts/database_zap_type.h"
    #include "scripts/database_weapon_type.h"
    #include "scripts/database_weapon_subtype.h"
    #include "scripts/database_weapon_ID.h"
    #include "scripts/database_weapon_ammo_ID.h"
    #include "scripts/database_vehicle_type.h"
    #include "scripts/database_vehicle_subtype.h"
    #include "scripts/database_vehicle_sound_folder.h"
    #include "scripts/database_unique_combo_sub_move.h"
    #include "scripts/database_unique_combo_move.h"
    #include "scripts/database_traffic_point.h"
    #include "scripts/database_trafficPlaceholderResources.h"
    #include "scripts/database_timeCtrl_Stamp.h"
    #include "scripts/database_timeCtrl_root.h"
    #include "scripts/database_taxipoint.h"
    #include "scripts/database_SubMap_LoadScreen.h"
    #include "scripts/database_SubMap_ID.h"
    #include "scripts/database_structure_type.h"
    #include "scripts/database_Structure_ID.h"
    #include "scripts/database_string_dict.h"
    #include "scripts/Database_Sound_Weapon_Specific_ID.h"
    #include "scripts/Database_Sound_Vehicle_Specific_ID.h"
    #include "scripts/Database_Sound_Vehicle_ID.h"
    #include "scripts/Database_Sound_Unique_Combo_ID.h"
    #include "scripts/Database_Sound_SubMission_Taunt_ID.h"
    #include "scripts/Database_Sound_Mission_Taunt_ID.h"
    #include "scripts/Database_Sound_Misc_ID.h"
    #include "scripts/Database_Sound_ID.h"
    #include "scripts/Database_Sound_Goodie_ID.h"
    #include "scripts/Database_Sound_DestObj_Specific_ID.h"
    #include "scripts/Database_Sound_Combo_ID.h"
    #include "scripts/Database_Sound_CharacterMovement_ID.h"
    #include "scripts/Database_Sound_Bullet_ID.h"
    #include "scripts/database_settings_dict.h"
    #include "scripts/database_road_folder.h"
    #include "scripts/database_ram_taunts.h"
    #include "scripts/database_player_status.h"
    #include "scripts/database_Player_Block_ID.h"
    #include "scripts/database_physic_type.h"
    #include "scripts/database_pedestrian_type.h"
    #include "scripts/database_pedestrian_speaks.h"
    #include "scripts/database_pedestrian_group.h"
    #include "scripts/Database_Particle_ID.h"
    #include "scripts/database_overall_award.h"
    #include "scripts/database_number_ID.h"
    #include "scripts/database_mounted_weapon_type.h"
    #include "scripts/database_Model_Wear_ID.h"
    #include "scripts/database_model_stats.h"
    #include "scripts/database_model_resource.h"
    #include "scripts/database_mod.h"
    #include "scripts/database_mission_specific.h"
    #include "scripts/database_mission_objective.h"
    #include "scripts/database_Mission_loadscreen.h"
    #include "scripts/database_Mission_ID.h"
    #include "scripts/database_Mission_condition_ID.h"
    #include "scripts/database_mission_award_info.h"
    #include "scripts/database_mission_award.h"
    #include "scripts/database_menu_gfx_index.h"
    #include "scripts/database_melee_weapon_ID.h"
    #include "scripts/database_master_bullet_drop.h"
    #include "scripts/database_map_specific.h"
    #include "scripts/database_Map_ID.h"
    #include "scripts/database_LoadSprite_ID.h"
    #include "scripts/database_loadscreen.h"
    #include "scripts/database_junction_point.h"
    #include "scripts/database_input_ID.h"
    #include "scripts/database_havoc_type.h"
    #include "scripts/database_goodie_type.h"
    #include "scripts/database_goodie_ID.h"
    #include "scripts/database_facial_ID.h"
    #include "scripts/database_enemy_speaks.h"
    #include "scripts/database_dual_skill_index.h"
    #include "scripts/database_destroyble_dict_ID.h"
    #include "scripts/database_decal.h"
    #include "scripts/database_damage_modifier.h"
    #include "scripts/database_cutscene.h"
    #include "scripts/database_combo_type.h"
    #include "scripts/database_combo_string_ID.h"
    #include "scripts/database_combo_enemy_state.h"
    #include "scripts/database_combo_chain.h"
    #include "scripts/database_combo_award.h"
    #include "scripts/database_character_type.h"
    #include "scripts/database_camera_type.h"
    #include "scripts/database_animslot_crossblend.h"
    #include "scripts/database_animslot_actioninfo_for_motions.h"
    #include "scripts/database_animslot.h"
    #include "scripts/database_aim_bracket_ID.h"
    #include "scripts/database_action_animslot.h"
    #include "scripts/default_cutscene.h"
    #include "scripts/cutscene_particle.h"
    #include "scripts/cutscene_map_change.h"
    #include "scripts/cutscene_load_ctrl.h"
    #include "scripts/cutscene_default_weapon.h"
    #include "scripts/cutscene_ctrl.h"
    #include "scripts/cutscene_camera.h"
    #include "scripts/Combo_Score_Field_Ctrl.h"
    #include "scripts/Combo_Score_Field.h"
    #include "scripts/Combo_Input_Ctrl.h"
    #include "scripts/Combo_Ctrl.h"
    #include "scripts/character_weapon_ctrl.h"
    #include "scripts/character_Victim_Move_ctrl.h"
    #include "scripts/character_trigger_ctrl.h"
    #include "scripts/character_Take_A_Hit_Move_ctrl.h"
    #include "scripts/character_sync_ctrl.h"
    #include "scripts/character_special_Move_ctrl.h"
    #include "scripts/character_sound_ctrl.h"
    #include "scripts/character_sentry_draw.h"
    #include "scripts/character_sentry_ai.h"
    #include "scripts/character_root.h"
    #include "scripts/character_powerup_ctrl.h"
    #include "scripts/character_player_ai.h"
    #include "scripts/character_physic_ctrl.h"
    #include "scripts/character_Normal_Move_ctrl.h"
    #include "scripts/character_navigator.h"
    #include "scripts/character_Misc_Move_ctrl.h"
    #include "scripts/character_Inside_vehicle_Move_ctrl.h"
    #include "scripts/character_health_bar.h"
    #include "scripts/character_goodie_ctrl.h"
    #include "scripts/character_face_ctrl.h"
    #include "scripts/character_deathpose.h"
    #include "scripts/Character_ctrl.h"
    #include "scripts/character_Combat_Move_ctrl.h"
    #include "scripts/character_combat_ctrl.h"
    #include "scripts/character_bone_ctrl.h"
    #include "scripts/character_animation_ctrl.h"
    #include "scripts/character_action_ctrl_monitor.h"
    #include "scripts/character_action_ctrl.h"
    #include "scripts/camera_system.h"
    #include "scripts/camera_sound_ctrl.h"
    #include "scripts/camera_root.h"
    #include "scripts/camera_move_ctrl.h"
    #include "scripts/camera_gfx_ctrl.h"
    #include "scripts/camera_basic_ai.h"
    #include "scripts/bird_root.h"
    #include "scripts/bird_movectrl.h"
    #include "scripts/bird_aictrl.h"

    if (GetGlobalPropertyListChecksum() == SCRIPT_PROPERTIES_LOADED_CRC)
        GetGlobalCommandListChecksum();

    GlobalScriptsArray[350] = Scriptbaked::GetGlobalScriptById(0);
    GlobalScriptsArray[240] = Scriptbaked::GetGlobalScriptById(1);
    GlobalScriptsArray[310] = Scriptbaked::GetGlobalScriptById(213);
    GlobalScriptsArray[226] = Scriptbaked::GetGlobalScriptById(2);
    GlobalScriptsArray[409] = (void*)Scriptbaked::GetScriptIdByName("common");
    GlobalScriptsArray[274] = (void*)Scriptbaked::GetScriptIdByName("cache");
    GlobalScriptsArray[357] = Scriptbaked::GetGlobalScriptById(152);
    GlobalScriptsArray[303] = Scriptbaked::GetGlobalScriptById(361);
    GlobalScriptsArray[235] = Scriptbaked::GetGlobalScriptById(3);
    GlobalScriptsArray[313] = Scriptbaked::GetGlobalScriptById(4);
    GlobalScriptsArray[285] = Scriptbaked::GetGlobalScriptById(6);
    GlobalScriptsArray[278] = Scriptbaked::GetGlobalScriptById(371);
    GlobalScriptsArray[21] = Scriptbaked::GetGlobalScriptById(387);
    GlobalScriptsArray[59] = Scriptbaked::GetGlobalScriptById(373);
    GlobalScriptsArray[239] = Scriptbaked::GetGlobalScriptById(7);
    GlobalScriptsArray[311] = Scriptbaked::GetGlobalScriptById(390);
    GlobalScriptsArray[286] = Scriptbaked::GetGlobalScriptById(13);
    GlobalScriptsArray[190] = Scriptbaked::GetGlobalScriptById(9);
    GlobalScriptsArray[74] = Scriptbaked::GetGlobalScriptById(78);
    GlobalScriptsArray[215] = Scriptbaked::GetGlobalScriptById(8);
    GlobalScriptsArray[237] = Scriptbaked::GetGlobalScriptById(14);
    GlobalScriptsArray[382] = Scriptbaked::GetGlobalScriptById(79);
    GlobalScriptsArray[234] = Scriptbaked::GetGlobalScriptById(89);
    GlobalScriptsArray[238] = Scriptbaked::GetGlobalScriptById(380);
    GlobalScriptsArray[30] = Scriptbaked::GetGlobalScriptById(273);
    GlobalScriptsArray[170] = Scriptbaked::GetGlobalScriptById(392);
    GlobalScriptsArray[194] = Scriptbaked::GetGlobalScriptById(116);
    GlobalScriptsArray[376] = Scriptbaked::GetGlobalScriptById(137);
    GlobalScriptsArray[399] = Scriptbaked::GetGlobalScriptById(374);
    GlobalScriptsArray[291] = Scriptbaked::GetGlobalScriptById(10);
    GlobalScriptsArray[404] = Scriptbaked::GetGlobalScriptById(11);
    GlobalScriptsArray[287] = Scriptbaked::GetGlobalScriptById(12);
    GlobalScriptsArray[383] = Scriptbaked::GetGlobalScriptById(164);
    GlobalScriptsArray[300] = Scriptbaked::GetGlobalScriptById(395);
    GlobalScriptsArray[86] = Scriptbaked::GetGlobalScriptById(16);
    GlobalScriptsArray[322] = Scriptbaked::GetGlobalScriptById(17);
    GlobalScriptsArray[122] = Scriptbaked::GetGlobalScriptById(19);
    GlobalScriptsArray[335] = Scriptbaked::GetGlobalScriptById(20);
    GlobalScriptsArray[364] = Scriptbaked::GetGlobalScriptById(21);
    GlobalScriptsArray[318] = Scriptbaked::GetGlobalScriptById(22);
    GlobalScriptsArray[13] = Scriptbaked::GetGlobalScriptById(23);
    GlobalScriptsArray[305] = Scriptbaked::GetGlobalScriptById(25);
    GlobalScriptsArray[61] = Scriptbaked::GetGlobalScriptById(26);
    GlobalScriptsArray[57] = Scriptbaked::GetGlobalScriptById(27);
    GlobalScriptsArray[155] = Scriptbaked::GetGlobalScriptById(28);
    GlobalScriptsArray[320] = Scriptbaked::GetGlobalScriptById(29);
    GlobalScriptsArray[339] = Scriptbaked::GetGlobalScriptById(30);
    GlobalScriptsArray[139] = Scriptbaked::GetGlobalScriptById(31);
    GlobalScriptsArray[284] = Scriptbaked::GetGlobalScriptById(32);
    GlobalScriptsArray[327] = Scriptbaked::GetGlobalScriptById(33);
    GlobalScriptsArray[340] = (void*)Scriptbaked::GetScriptIdByName("common_trigger");
    GlobalScriptsArray[378] = Scriptbaked::GetGlobalScriptById(34);
    GlobalScriptsArray[250] = Scriptbaked::GetGlobalScriptById(35);
    GlobalScriptsArray[110] = Scriptbaked::GetGlobalScriptById(36);
    GlobalScriptsArray[244] = Scriptbaked::GetGlobalScriptById(37);
    GlobalScriptsArray[167] = Scriptbaked::GetGlobalScriptById(38);
    GlobalScriptsArray[183] = Scriptbaked::GetGlobalScriptById(39);
    GlobalScriptsArray[220] = Scriptbaked::GetGlobalScriptById(40);
    GlobalScriptsArray[144] = Scriptbaked::GetGlobalScriptById(41);
    GlobalScriptsArray[0] = Scriptbaked::GetGlobalScriptById(42);
    GlobalScriptsArray[228] = Scriptbaked::GetGlobalScriptById(43);
    GlobalScriptsArray[256] = Scriptbaked::GetGlobalScriptById(91);
    GlobalScriptsArray[353] = Scriptbaked::GetGlobalScriptById(299);
    GlobalScriptsArray[408] = Scriptbaked::GetGlobalScriptById(362);
    GlobalScriptsArray[319] = Scriptbaked::GetGlobalScriptById(223);
    GlobalScriptsArray[166] = Scriptbaked::GetGlobalScriptById(44);
    GlobalScriptsArray[323] = Scriptbaked::GetGlobalScriptById(45);
    GlobalScriptsArray[308] = Scriptbaked::GetGlobalScriptById(46);
    GlobalScriptsArray[161] = Scriptbaked::GetGlobalScriptById(47);
    GlobalScriptsArray[209] = Scriptbaked::GetGlobalScriptById(48);
    GlobalScriptsArray[63] = Scriptbaked::GetGlobalScriptById(49);
    GlobalScriptsArray[99] = Scriptbaked::GetGlobalScriptById(50);
    GlobalScriptsArray[387] = Scriptbaked::GetGlobalScriptById(51);
    GlobalScriptsArray[268] = Scriptbaked::GetGlobalScriptById(52);
    GlobalScriptsArray[393] = Scriptbaked::GetGlobalScriptById(53);
    GlobalScriptsArray[349] = Scriptbaked::GetGlobalScriptById(54);
    GlobalScriptsArray[392] = Scriptbaked::GetGlobalScriptById(55);
    GlobalScriptsArray[29] = Scriptbaked::GetGlobalScriptById(145);
    GlobalScriptsArray[276] = Scriptbaked::GetGlobalScriptById(56);
    GlobalScriptsArray[184] = Scriptbaked::GetGlobalScriptById(57);
    GlobalScriptsArray[232] = Scriptbaked::GetGlobalScriptById(58);
    GlobalScriptsArray[31] = Scriptbaked::GetGlobalScriptById(59);
    GlobalScriptsArray[267] = Scriptbaked::GetGlobalScriptById(60);
    GlobalScriptsArray[289] = Scriptbaked::GetGlobalScriptById(61);
    GlobalScriptsArray[173] = Scriptbaked::GetGlobalScriptById(62);
    GlobalScriptsArray[270] = Scriptbaked::GetGlobalScriptById(372);
    GlobalScriptsArray[384] = Scriptbaked::GetGlobalScriptById(63);
    GlobalScriptsArray[175] = Scriptbaked::GetGlobalScriptById(133);
    GlobalScriptsArray[115] = Scriptbaked::GetGlobalScriptById(64);
    GlobalScriptsArray[338] = Scriptbaked::GetGlobalScriptById(65);
    GlobalScriptsArray[391] = Scriptbaked::GetGlobalScriptById(136);
    GlobalScriptsArray[157] = Scriptbaked::GetGlobalScriptById(66);
    GlobalScriptsArray[151] = Scriptbaked::GetGlobalScriptById(92);
    GlobalScriptsArray[395] = Scriptbaked::GetGlobalScriptById(67);
    GlobalScriptsArray[211] = Scriptbaked::GetGlobalScriptById(68);
    GlobalScriptsArray[219] = Scriptbaked::GetGlobalScriptById(69);
    GlobalScriptsArray[362] = Scriptbaked::GetGlobalScriptById(70);
    GlobalScriptsArray[100] = Scriptbaked::GetGlobalScriptById(71);
    GlobalScriptsArray[347] = Scriptbaked::GetGlobalScriptById(72);
    GlobalScriptsArray[272] = Scriptbaked::GetGlobalScriptById(73);
    GlobalScriptsArray[297] = Scriptbaked::GetGlobalScriptById(74);
    GlobalScriptsArray[236] = Scriptbaked::GetGlobalScriptById(75);
    GlobalScriptsArray[197] = Scriptbaked::GetGlobalScriptById(76);
    GlobalScriptsArray[64] = Scriptbaked::GetGlobalScriptById(77);
    GlobalScriptsArray[55] = Scriptbaked::GetGlobalScriptById(391);
    GlobalScriptsArray[168] = Scriptbaked::GetGlobalScriptById(105);
    GlobalScriptsArray[283] = Scriptbaked::GetGlobalScriptById(80);
    GlobalScriptsArray[301] = Scriptbaked::GetGlobalScriptById(81);
    GlobalScriptsArray[143] = Scriptbaked::GetGlobalScriptById(82);
    GlobalScriptsArray[154] = Scriptbaked::GetGlobalScriptById(83);
    GlobalScriptsArray[133] = Scriptbaked::GetGlobalScriptById(84);
    GlobalScriptsArray[48] = Scriptbaked::GetGlobalScriptById(85);
    GlobalScriptsArray[172] = Scriptbaked::GetGlobalScriptById(86);
    GlobalScriptsArray[181] = Scriptbaked::GetGlobalScriptById(87);
    GlobalScriptsArray[405] = Scriptbaked::GetGlobalScriptById(90);
    GlobalScriptsArray[90] = Scriptbaked::GetGlobalScriptById(93);
    GlobalScriptsArray[229] = Scriptbaked::GetGlobalScriptById(94);
    GlobalScriptsArray[337] = Scriptbaked::GetGlobalScriptById(386);
    GlobalScriptsArray[45] = Scriptbaked::GetGlobalScriptById(95);
    GlobalScriptsArray[97] = Scriptbaked::GetGlobalScriptById(97);
    GlobalScriptsArray[117] = Scriptbaked::GetGlobalScriptById(98);
    GlobalScriptsArray[198] = Scriptbaked::GetGlobalScriptById(99);
    GlobalScriptsArray[360] = Scriptbaked::GetGlobalScriptById(100);
    GlobalScriptsArray[114] = Scriptbaked::GetGlobalScriptById(101);
    GlobalScriptsArray[163] = Scriptbaked::GetGlobalScriptById(102);
    GlobalScriptsArray[271] = Scriptbaked::GetGlobalScriptById(103);
    GlobalScriptsArray[354] = Scriptbaked::GetGlobalScriptById(104);
    GlobalScriptsArray[302] = Scriptbaked::GetGlobalScriptById(106);
    GlobalScriptsArray[73] = Scriptbaked::GetGlobalScriptById(107);
    GlobalScriptsArray[295] = Scriptbaked::GetGlobalScriptById(108);
    GlobalScriptsArray[375] = Scriptbaked::GetGlobalScriptById(109);
    GlobalScriptsArray[71] = Scriptbaked::GetGlobalScriptById(256);
    GlobalScriptsArray[196] = Scriptbaked::GetGlobalScriptById(110);
    GlobalScriptsArray[126] = Scriptbaked::GetGlobalScriptById(383);
    GlobalScriptsArray[389] = Scriptbaked::GetGlobalScriptById(139);
    GlobalScriptsArray[142] = Scriptbaked::GetGlobalScriptById(389);
    GlobalScriptsArray[396] = Scriptbaked::GetGlobalScriptById(111);
    GlobalScriptsArray[53] = Scriptbaked::GetGlobalScriptById(112);
    GlobalScriptsArray[275] = Scriptbaked::GetGlobalScriptById(396);
    GlobalScriptsArray[386] = Scriptbaked::GetGlobalScriptById(113);
    GlobalScriptsArray[205] = Scriptbaked::GetGlobalScriptById(114);
    GlobalScriptsArray[124] = Scriptbaked::GetGlobalScriptById(115);
    GlobalScriptsArray[123] = Scriptbaked::GetGlobalScriptById(117);
    GlobalScriptsArray[245] = Scriptbaked::GetGlobalScriptById(150);
    GlobalScriptsArray[84] = Scriptbaked::GetGlobalScriptById(120);
    GlobalScriptsArray[200] = Scriptbaked::GetGlobalScriptById(121);
    GlobalScriptsArray[266] = Scriptbaked::GetGlobalScriptById(122);
    GlobalScriptsArray[252] = Scriptbaked::GetGlobalScriptById(124);
    GlobalScriptsArray[171] = Scriptbaked::GetGlobalScriptById(125);
    GlobalScriptsArray[132] = Scriptbaked::GetGlobalScriptById(385);
    GlobalScriptsArray[185] = Scriptbaked::GetGlobalScriptById(126);
    GlobalScriptsArray[397] = Scriptbaked::GetGlobalScriptById(127);
    GlobalScriptsArray[217] = Scriptbaked::GetGlobalScriptById(129);
    GlobalScriptsArray[254] = Scriptbaked::GetGlobalScriptById(130);
    GlobalScriptsArray[164] = Scriptbaked::GetGlobalScriptById(131);
    GlobalScriptsArray[371] = Scriptbaked::GetGlobalScriptById(132);
    GlobalScriptsArray[309] = Scriptbaked::GetGlobalScriptById(134);
    GlobalScriptsArray[202] = Scriptbaked::GetGlobalScriptById(135);
    GlobalScriptsArray[34] = Scriptbaked::GetGlobalScriptById(219);
    GlobalScriptsArray[17] = Scriptbaked::GetGlobalScriptById(138);
    GlobalScriptsArray[233] = Scriptbaked::GetGlobalScriptById(397);
    GlobalScriptsArray[269] = Scriptbaked::GetGlobalScriptById(140);
    GlobalScriptsArray[153] = Scriptbaked::GetGlobalScriptById(141);
    GlobalScriptsArray[128] = Scriptbaked::GetGlobalScriptById(142);
    GlobalScriptsArray[342] = Scriptbaked::GetGlobalScriptById(143);
    GlobalScriptsArray[402] = Scriptbaked::GetGlobalScriptById(144);
    GlobalScriptsArray[137] = Scriptbaked::GetGlobalScriptById(147);
    GlobalScriptsArray[112] = Scriptbaked::GetGlobalScriptById(148);
    GlobalScriptsArray[76] = Scriptbaked::GetGlobalScriptById(149);
    GlobalScriptsArray[341] = Scriptbaked::GetGlobalScriptById(151);
    GlobalScriptsArray[377] = Scriptbaked::GetGlobalScriptById(154);
    GlobalScriptsArray[355] = (void*)Scriptbaked::GetScriptIdByName("introcommon");
    GlobalScriptsArray[330] = Scriptbaked::GetGlobalScriptById(155);
    GlobalScriptsArray[374] = Scriptbaked::GetGlobalScriptById(156);
    GlobalScriptsArray[79] = Scriptbaked::GetGlobalScriptById(157);
    GlobalScriptsArray[150] = Scriptbaked::GetGlobalScriptById(158);
    GlobalScriptsArray[293] = Scriptbaked::GetGlobalScriptById(159);
    GlobalScriptsArray[37] = Scriptbaked::GetGlobalScriptById(160);
    GlobalScriptsArray[352] = Scriptbaked::GetGlobalScriptById(161);
    GlobalScriptsArray[9] = Scriptbaked::GetGlobalScriptById(162);
    GlobalScriptsArray[80] = Scriptbaked::GetGlobalScriptById(163);
    GlobalScriptsArray[11] = Scriptbaked::GetGlobalScriptById(165);
    GlobalScriptsArray[40] = Scriptbaked::GetGlobalScriptById(166);
    GlobalScriptsArray[22] = Scriptbaked::GetGlobalScriptById(167);
    GlobalScriptsArray[149] = Scriptbaked::GetGlobalScriptById(168);
    GlobalScriptsArray[379] = Scriptbaked::GetGlobalScriptById(169);
    GlobalScriptsArray[264] = Scriptbaked::GetGlobalScriptById(170);
    GlobalScriptsArray[262] = Scriptbaked::GetGlobalScriptById(171);
    GlobalScriptsArray[10] = Scriptbaked::GetGlobalScriptById(172);
    GlobalScriptsArray[141] = Scriptbaked::GetGlobalScriptById(173);
    GlobalScriptsArray[257] = Scriptbaked::GetGlobalScriptById(174);
    GlobalScriptsArray[333] = Scriptbaked::GetGlobalScriptById(175);
    GlobalScriptsArray[331] = Scriptbaked::GetGlobalScriptById(176);
    GlobalScriptsArray[227] = Scriptbaked::GetGlobalScriptById(177);
    GlobalScriptsArray[263] = Scriptbaked::GetGlobalScriptById(178);
    GlobalScriptsArray[191] = Scriptbaked::GetGlobalScriptById(179);
    GlobalScriptsArray[315] = Scriptbaked::GetGlobalScriptById(180);
    GlobalScriptsArray[121] = Scriptbaked::GetGlobalScriptById(181);
    GlobalScriptsArray[298] = Scriptbaked::GetGlobalScriptById(182);
    GlobalScriptsArray[60] = Scriptbaked::GetGlobalScriptById(183);
    GlobalScriptsArray[116] = Scriptbaked::GetGlobalScriptById(184);
    GlobalScriptsArray[62] = Scriptbaked::GetGlobalScriptById(185);
    GlobalScriptsArray[317] = Scriptbaked::GetGlobalScriptById(186);
    GlobalScriptsArray[103] = Scriptbaked::GetGlobalScriptById(187);
    GlobalScriptsArray[160] = Scriptbaked::GetGlobalScriptById(188);
    GlobalScriptsArray[174] = Scriptbaked::GetGlobalScriptById(189);
    GlobalScriptsArray[312] = Scriptbaked::GetGlobalScriptById(190);
    GlobalScriptsArray[348] = Scriptbaked::GetGlobalScriptById(191);
    GlobalScriptsArray[44] = Scriptbaked::GetGlobalScriptById(192);
    GlobalScriptsArray[3] = Scriptbaked::GetGlobalScriptById(193);
    GlobalScriptsArray[24] = Scriptbaked::GetGlobalScriptById(194);
    GlobalScriptsArray[41] = Scriptbaked::GetGlobalScriptById(195);
    GlobalScriptsArray[258] = Scriptbaked::GetGlobalScriptById(196);
    GlobalScriptsArray[102] = Scriptbaked::GetGlobalScriptById(199);
    GlobalScriptsArray[70] = Scriptbaked::GetGlobalScriptById(200);
    GlobalScriptsArray[280] = Scriptbaked::GetGlobalScriptById(201);
    GlobalScriptsArray[101] = Scriptbaked::GetGlobalScriptById(202);
    GlobalScriptsArray[304] = Scriptbaked::GetGlobalScriptById(203);
    GlobalScriptsArray[87] = Scriptbaked::GetGlobalScriptById(204);
    GlobalScriptsArray[35] = Scriptbaked::GetGlobalScriptById(206);
    GlobalScriptsArray[156] = Scriptbaked::GetGlobalScriptById(208);
    GlobalScriptsArray[33] = Scriptbaked::GetGlobalScriptById(209);
    GlobalScriptsArray[26] = Scriptbaked::GetGlobalScriptById(211);
    GlobalScriptsArray[109] = Scriptbaked::GetGlobalScriptById(212);
    GlobalScriptsArray[316] = Scriptbaked::GetGlobalScriptById(215);
    GlobalScriptsArray[77] = Scriptbaked::GetGlobalScriptById(216);
    GlobalScriptsArray[178] = Scriptbaked::GetGlobalScriptById(217);
    GlobalScriptsArray[208] = Scriptbaked::GetGlobalScriptById(218);
    GlobalScriptsArray[14] = Scriptbaked::GetGlobalScriptById(220);
    GlobalScriptsArray[241] = Scriptbaked::GetGlobalScriptById(221);
    GlobalScriptsArray[145] = Scriptbaked::GetGlobalScriptById(222);
    GlobalScriptsArray[113] = Scriptbaked::GetGlobalScriptById(322);
    GlobalScriptsArray[189] = Scriptbaked::GetGlobalScriptById(224);
    GlobalScriptsArray[4] = Scriptbaked::GetGlobalScriptById(225);
    GlobalScriptsArray[195] = Scriptbaked::GetGlobalScriptById(226);
    GlobalScriptsArray[390] = Scriptbaked::GetGlobalScriptById(227);
    GlobalScriptsArray[32] = Scriptbaked::GetGlobalScriptById(228);
    GlobalScriptsArray[367] = Scriptbaked::GetGlobalScriptById(229);
    GlobalScriptsArray[224] = Scriptbaked::GetGlobalScriptById(231);
    GlobalScriptsArray[388] = Scriptbaked::GetGlobalScriptById(232);
    GlobalScriptsArray[206] = Scriptbaked::GetGlobalScriptById(234);
    GlobalScriptsArray[127] = Scriptbaked::GetGlobalScriptById(235);
    GlobalScriptsArray[88] = Scriptbaked::GetGlobalScriptById(236);
    GlobalScriptsArray[246] = Scriptbaked::GetGlobalScriptById(237);
    GlobalScriptsArray[16] = Scriptbaked::GetGlobalScriptById(241);
    GlobalScriptsArray[176] = Scriptbaked::GetGlobalScriptById(243);
    GlobalScriptsArray[186] = Scriptbaked::GetGlobalScriptById(244);
    GlobalScriptsArray[261] = Scriptbaked::GetGlobalScriptById(245);
    GlobalScriptsArray[2] = Scriptbaked::GetGlobalScriptById(246);
    GlobalScriptsArray[366] = Scriptbaked::GetGlobalScriptById(247);
    GlobalScriptsArray[130] = Scriptbaked::GetGlobalScriptById(248);
    GlobalScriptsArray[106] = Scriptbaked::GetGlobalScriptById(249);
    GlobalScriptsArray[78] = Scriptbaked::GetGlobalScriptById(252);
    GlobalScriptsArray[96] = Scriptbaked::GetGlobalScriptById(254);
    GlobalScriptsArray[89] = Scriptbaked::GetGlobalScriptById(255);
    GlobalScriptsArray[120] = Scriptbaked::GetGlobalScriptById(257);
    GlobalScriptsArray[212] = Scriptbaked::GetGlobalScriptById(259);
    GlobalScriptsArray[344] = Scriptbaked::GetGlobalScriptById(261);
    GlobalScriptsArray[329] = Scriptbaked::GetGlobalScriptById(262);
    GlobalScriptsArray[213] = Scriptbaked::GetGlobalScriptById(265);
    GlobalScriptsArray[328] = Scriptbaked::GetGlobalScriptById(268);
    GlobalScriptsArray[82] = Scriptbaked::GetGlobalScriptById(269);
    GlobalScriptsArray[249] = Scriptbaked::GetGlobalScriptById(272);
    GlobalScriptsArray[27] = Scriptbaked::GetGlobalScriptById(274);
    GlobalScriptsArray[192] = Scriptbaked::GetGlobalScriptById(275);
    GlobalScriptsArray[321] = Scriptbaked::GetGlobalScriptById(276);
    GlobalScriptsArray[12] = Scriptbaked::GetGlobalScriptById(277);
    GlobalScriptsArray[325] = Scriptbaked::GetGlobalScriptById(282);
    GlobalScriptsArray[225] = Scriptbaked::GetGlobalScriptById(296);
    GlobalScriptsArray[140] = Scriptbaked::GetGlobalScriptById(297);
    GlobalScriptsArray[332] = Scriptbaked::GetGlobalScriptById(298);
    GlobalScriptsArray[299] = Scriptbaked::GetGlobalScriptById(302);
    GlobalScriptsArray[359] = Scriptbaked::GetGlobalScriptById(303);
    GlobalScriptsArray[222] = Scriptbaked::GetGlobalScriptById(304);
    GlobalScriptsArray[38] = Scriptbaked::GetGlobalScriptById(308);
    GlobalScriptsArray[39] = Scriptbaked::GetGlobalScriptById(310);
    GlobalScriptsArray[135] = Scriptbaked::GetGlobalScriptById(312);
    GlobalScriptsArray[230] = Scriptbaked::GetGlobalScriptById(313);
    GlobalScriptsArray[46] = Scriptbaked::GetGlobalScriptById(314);
    GlobalScriptsArray[259] = Scriptbaked::GetGlobalScriptById(319);
    GlobalScriptsArray[162] = Scriptbaked::GetGlobalScriptById(323);
    GlobalScriptsArray[7] = Scriptbaked::GetGlobalScriptById(327);
    GlobalScriptsArray[307] = Scriptbaked::GetGlobalScriptById(333);
    GlobalScriptsArray[324] = Scriptbaked::GetGlobalScriptById(336);
    GlobalScriptsArray[385] = Scriptbaked::GetGlobalScriptById(339);
    GlobalScriptsArray[98] = Scriptbaked::GetGlobalScriptById(346);
    GlobalScriptsArray[19] = (void*)Scriptbaked::GetScriptIdByName("common_animslot");
    GlobalScriptsArray[85] = Scriptbaked::GetGlobalScriptById(347);
    GlobalScriptsArray[373] = Scriptbaked::GetGlobalScriptById(348);
    GlobalScriptsArray[54] = Scriptbaked::GetGlobalScriptById(351);
    GlobalScriptsArray[51] = Scriptbaked::GetGlobalScriptById(352);
    GlobalScriptsArray[67] = Scriptbaked::GetGlobalScriptById(353);
    GlobalScriptsArray[281] = Scriptbaked::GetGlobalScriptById(354);
    GlobalScriptsArray[223] = Scriptbaked::GetGlobalScriptById(355);
    GlobalScriptsArray[288] = Scriptbaked::GetGlobalScriptById(356);
    GlobalScriptsArray[23] = Scriptbaked::GetGlobalScriptById(357);
    GlobalScriptsArray[42] = Scriptbaked::GetGlobalScriptById(358);
    GlobalScriptsArray[398] = Scriptbaked::GetGlobalScriptById(360);
    GlobalScriptsArray[210] = Scriptbaked::GetGlobalScriptById(363);
    GlobalScriptsArray[358] = Scriptbaked::GetGlobalScriptById(364);
    GlobalScriptsArray[260] = Scriptbaked::GetGlobalScriptById(365);
    GlobalScriptsArray[361] = Scriptbaked::GetGlobalScriptById(366);
    GlobalScriptsArray[6] = Scriptbaked::GetGlobalScriptById(370);
    GlobalScriptsArray[214] = Scriptbaked::GetGlobalScriptById(367);
    GlobalScriptsArray[201] = Scriptbaked::GetGlobalScriptById(368);
    GlobalScriptsArray[204] = Scriptbaked::GetGlobalScriptById(369);
    GlobalScriptsArray[66] = Scriptbaked::GetGlobalScriptById(375);
    GlobalScriptsArray[282] = Scriptbaked::GetGlobalScriptById(388);
    GlobalScriptsArray[351] = Scriptbaked::GetGlobalScriptById(376);
    GlobalScriptsArray[346] = Scriptbaked::GetGlobalScriptById(377);
    GlobalScriptsArray[199] = Scriptbaked::GetGlobalScriptById(378);
    GlobalScriptsArray[394] = Scriptbaked::GetGlobalScriptById(393);
    GlobalScriptsArray[129] = Scriptbaked::GetGlobalScriptById(381);
    GlobalScriptsArray[75] = Scriptbaked::GetGlobalScriptById(382);
    GlobalScriptsArray[111] = Scriptbaked::GetGlobalScriptById(384);
    GlobalScriptsArray[193] = Scriptbaked::GetGlobalScriptById(394);
    GlobalScriptsArray[125] = Scriptbaked::GetGlobalScriptById(398);
}

void GlobalProperty::GetNameAndType(String& outStr) const
{
    if (m_PropertyType != tNOTHING)
    {
        char buf[256] = {};
        strncpy(buf, m_PropertyName, strlen(m_PropertyName));
        buf[strlen(m_PropertyName)] = ':';
        strcat(buf, m_PropertyType->TypeName.m_Str);

        outStr = buf;
        return;
    }
    else
        outStr = m_PropertyName;
}

void GlobalProperty::ClearGlobalProperties()
{
    GlobalPropertiesList.clear();
    GlobalPropertiesMap.clear();

    GlobalPropertyListChecksumObtained = false;
}

//  Purpose: returns the GlobalProperty at `id` (native @872FC0, unchecked
//  by design: in the shipped binary ReadDatabaseFile has always populated
//  the full id space before any script registration). The INCLUDE_FIXES
//  bound returns nullptr instead of indexing out of range when the
//  database failed to load (e.g. archive open failure), which libstdc++
//  debug assertions turn into an abort. Callers must null-check.
GlobalProperty* GlobalProperty::GetById(unsigned int id)
{
#ifdef INCLUDE_FIXES
    if (id >= GlobalPropertiesList.size())
    {
        LogDump::LogA("GlobalProperty::GetById: id=%u out of range (total=%zu)!\n",
                      id, GlobalPropertiesList.size());
        return nullptr;
    }
#endif
    return &GlobalPropertiesList[id];
}

GlobalProperty::GlobalProperty(const char* const propertyname, unsigned int ind)
{
    m_PropertyId = ind;

    size_t propnamestrlen = strchr(propertyname, ':') - propertyname;
    m_PropertyName = new char[propnamestrlen + 1];
    strncpy(m_PropertyName, propertyname, propnamestrlen);
    m_PropertyName[propnamestrlen] = NULL;

    m_PropertyType = DataType::GetTypeByName(propertyname + propnamestrlen + 1);
}

GlobalProperty::~GlobalProperty()
{
    if (m_PropertyName)
        delete[] m_PropertyName;
}

void GlobalCommand::AddArgumentType(DataType* argtype)
{
#ifdef INCLUDE_FIXES
    if (!argtype)
    {
        LogDump::LogA("GlobalCommand::AddArgumentType(\"%s\") empty DataType argument passed!\n", m_CommandName);
        return;
    }
#endif
    String emptystr;
    m_Arguments.m_ArgumentsList.emplace_back(emptystr, argtype, m_Arguments.m_TotalSizeBytes);
    m_Arguments.m_TotalSizeBytes += argtype->Size;
    m_Arguments.m_TotalSize += argtype->GetTypeSize();
}

void GlobalCommand::GetReturnTypeString(String& outStr)
{
    //  Derived non-mutating form: the previous body returned the
    //  pre-append m_ArgumentsString while rewriting the member to the
    //  appended form, making the result depend on how many times it had
    //  been called before (dump diffs: first call 'getpropertyid',
    //  second 'getpropertyid:integer'). Return the appended form
    //  directly and leave the member untouched.
    outStr = m_ArgumentsString;

    if (m_Arguments.m_ArgumentsList[0].m_ScriptType->Size)
    {
        char buf[256] = {};

        strcpy(buf, m_ArgumentsString);
        strcat(buf, ":");
        strcat(buf, m_Arguments.m_ArgumentsList[0].m_ScriptType->TypeName.m_Str);

        outStr = buf;
    }
}

void GlobalCommand::ClearGlobalCommands()
{
    GlobalCommandsList.clear();
    GlobalCommandsMap.clear();

    GlobalCommandListChecksumObtained = false;
}

GlobalCommand::GlobalCommand(const char* const commandname, const unsigned int commandind)
{
    MESSAGE_CLASS_CREATED(GlobalCommand);

    char cmdname[256] = {};
    strcpy(cmdname, commandname);

    m_Arguments.m_TotalSize = NULL;
    m_Arguments.m_TotalSizeBytes = NULL;
    m_GlobalIndex = commandind;

    if (!commandname || !*commandname || !strchr(commandname, ':'))
    {
        AddArgumentType(tNOTHING);
    }
    else
    {
        AddArgumentType(DataType::GetTypeByName(strchr(commandname, ':') + 1));
        *strchr(cmdname, ':') = NULL;
    }

    //  m_ArgumentsString is documented as "full name with arguments"
    //  (ScriptDatabase.h): capture it here, after the ':return' strip but
    //  before the '(' truncation below that produces m_CommandName.
    //  Assigning it after the truncation (previous body) lost the
    //  argument list from every command's checksum entry.
    m_ArgumentsString = _strdup(cmdname);

    char* const brcktopenpos = strchr(cmdname, '(');
    const char* const brcktclospos = strrchr(cmdname, ')');

    if (!brcktopenpos || !brcktclospos)
    {
        m_CommandName = _strdup(cmdname);
    }
    else
    {
        if (brcktopenpos + 1 <= brcktclospos)
        {
            char args[256] = {};
            strcpy(args, brcktopenpos + 1);
            *strrchr(args, ')') = NULL;

            char* tok = strtok(args, ",");
            while (tok)
            {
                DataType* argscripttype = DataType::LoadScript(tok);
#ifdef INCLUDE_FIXES
                // NOTE: this should NOT happen!
                if (!argscripttype)
                {
                    LogDump::LogA("*** Failed to load script \"%s\" ( command: \"%s\" ) ***\n", tok, commandname);
                    AddArgumentType(tNOTHING);
                }
                else
#endif     
                    AddArgumentType(argscripttype);
                tok = strtok(NULL, ",");
            }
        }

        *brcktopenpos = NULL;
        m_CommandName = _strdup(cmdname);
    }
}

GlobalCommand::~GlobalCommand()
{
    MESSAGE_CLASS_DESTROYED(GlobalCommand);

    //  Both strings are _strdup (malloc) allocations in the ctor;
    //  release with free(), not operator delete (ASan
    //  alloc-dealloc-mismatch at teardown clear).
    free(m_ArgumentsString);
    free(m_CommandName);
}

Scriptbaked::Scriptbaked(const char* const scriptName, const char* const parentName, bool a3, bool a4)
{
    m_ScriptSize = 0;
    m_Flags.IsCompiled = a3;
    m_Flags._1 = a4 != 0;

    ScriptsList.push_back(this);

    m_Name = scriptName;
    m_PropertiesBlocksTotal = 0;
    m_BaseEntity = DataType::GetScriptEntityByName(parentName);
    field_60 = 0;
}

void Scriptbaked::AddMember(const int fieldId, char* defaultValue, const int a3)
{
#ifdef INCLUDE_FIXES
    if (fieldId == -1 || fieldId < 0 || (unsigned int)fieldId >= GlobalPropertiesList.size())
    {
        LogDump::LogA("Scriptbaked::AddMember(%d, \"%s\", %d) FAILED!\n", fieldId, defaultValue, a3);
        return;
    }
#endif
    GlobalProperty* propertyRef = GlobalProperty::GetById(fieldId);

#ifdef INCLUDE_FIXES
    assert(propertyRef != nullptr);
#endif

    m_PropertiesValues[fieldId] = m_PropertiesList.size();

    Scriptbaked::Property prop;
    prop.m_Info = propertyRef;
    prop.m_Offset = m_PropertiesValues.size();
    prop.m_DefaultValue = defaultValue;
    prop.field_C = a3;

    m_PropertiesList.push_back(prop);
}

void Scriptbaked::AddMethod(short id, void (*methodHandler)(ScriptThread*), void (*stateHandler)(ScriptThread*, void*))
{
    m_MethodsList.push_back({ id, 0, methodHandler, stateHandler });
}

void Scriptbaked::CalculateSize()
{
    m_PropertiesBlocksTotal = ((2 * m_PropertiesList.size() + 31) / 32);
    m_ScriptSize = m_ScriptSize + m_PropertiesBlocksTotal;

    if (m_PropertiesList.size() > 0)
    {
        unsigned int j = 0;
        for (unsigned int i = m_PropertiesList.size(); i > 0; --i)
        {
            m_PropertiesList[j].m_Offset = m_ScriptSize;
            m_ScriptSize += m_PropertiesList[j++].m_Info->m_PropertyType->Size;
        }
    }

    AssignScriptToEntity(m_BaseEntity);

    //  Native @48AA60 (observed): for each run of consecutive methods with
    //  the same id, store the run length in the head entry's
    //  m_PropertyBlockId. The previous loop wrote the count into the NEXT
    //  group head and read m_MethodsList[size] out of bounds.
    for (size_t i = 0; i < m_MethodsList.size();)
    {
        size_t j = i + 1;
        while (j < m_MethodsList.size() && m_MethodsList[j].m_Id == m_MethodsList[i].m_Id)
            ++j;
        m_MethodsList[i].m_PropertyBlockId = (short)(j - i);
        i = j;
    }
}

bool Scriptbaked::_48A1B0(Node* a2, const int32_t scriptId, uint8_t* args)
{
    const ScriptExecutionContext callerContext;
    //  Port guard: a serialized id can occupy a Script slot (observed
    //  this=0x80009 from the 0x1D7 broadcast target's m_ScriptEntity);
    //  never dereference a non-heap Scriptbaked*.
    if (!this || (uintptr_t)this < 0x1000000 || ((uintptr_t)this & 3) != 0)
        return false;
    //m_Elements = this->m_MethodsList.m_Elements;
    //m_PropertyBlockId = m_Elements[scriptId].m_PropertyBlockId;
    //v7 = &m_Elements[scriptId];
    //v8 = 0;
    //v33 = v7;
    //v32 = m_PropertyBlockId;
    //  Port-side bounds guard: native reads m_MethodsList[scriptId]
    //  unchecked, but several scripts dispatch to indices whose
    //  methods are not registered yet in this tree (e.g. init_cache
    //  dispatch -30 -> 28 on master_control, which currently has no
    //  AddMethod registrations at all).
    if (scriptId < 0 || scriptId >= (int32_t)m_MethodsList.size())
        return false;

    if (!m_MethodsList[scriptId].m_PropertyBlockId)
        return false;

    //  Creation-path probe (2026-12-13): HUD 0x482 Open recreation.
    {
        static bool creationProbed = false;
        if (!creationProbed && m_MethodsList[scriptId].m_Id == 0x482)
        {
            creationProbed = true;
            LogDump::LogA((char*)"DISPATCH create probe: idx=%d blockId=%d handler0=%p field60=%p method0=%p\n",
                          (int)scriptId, (int)m_MethodsList[scriptId].m_PropertyBlockId,
                          (void*)m_MethodsList[scriptId].m_ThreadHandler, (void*)field_60,
                          (void*)m_MethodsList[scriptId].m_MethodPtr);
        }
    }

    auto propertyRef = &m_MethodsList[scriptId];
    const auto propertyBlockId = propertyRef->m_PropertyBlockId;
    if (propertyBlockId <= 0 || propertyBlockId > m_MethodsList.size() - scriptId)
        return false;
    const auto end = propertyRef + propertyBlockId;
    while (propertyRef != end && propertyRef->m_ThreadHandler != field_60)
        ++propertyRef;
    if (propertyRef == end)
        return false;

    //scriptIda = v7->m_MethodPtr;
    if (!propertyRef->m_MethodPtr)
        return false;

    //v10 = a2;
    //  Port-only diagnostic (TOD_RT_TRACE): name the command that starts a
    //  script thread on the realtime input controller. Its @758D60 thread pauses
    //  the scene the moment its state 0 runs, so an unexpected starter here is
    //  what parks the whole game.
    //  Script entity type names carry the base node type in parentheses
    //  ("master_control_realtime_input_ctrl(NodeLogical)", see
    //  Scriptbaked::GetAttachedScript), so match on the name prefix.
    if (a2 && a2->m_ScriptEntity && a2->m_ScriptEntity->TypeName.m_Str &&
        std::strncmp(a2->m_ScriptEntity->TypeName.m_Str,
                     "master_control_realtime_input_ctrl",
                     sizeof("master_control_realtime_input_ctrl") - 1) == 0 &&
        std::getenv("TOD_RT_TRACE"))
    {
        Node* const sender = ScriptThread::CurrentScriptNode;
        LogDump::LogA((char*)"RTSTART id=0x%X node=%p(%s) sender=%p(%s)\n",
                      (unsigned)(m_MethodsList[scriptId].m_Id & 0xFFFF), (const void*)a2,
                      a2->GetName() ? a2->GetName() : "",
                      (const void*)sender,
                      (sender && sender->GetName()) ? sender->GetName() : "");
    }
    a2->StoreScriptData();  //  Make node properties available to this script thread (copy).

    Defragmentator* defragAllocatorPtr = (Defragmentator*)MemoryManager::GetDefragmentator(AllocatorIndex::DEFRAGMENTING);
    EntityScriptData* scriptDataPtr = nullptr;
    if (ScriptThread::LatestScriptDataCacheIndex)
    {
        //scriptDataPtr = ScriptThread::ScriptDataCache._f0[ScriptThread::LatestScriptDataCacheIndex].m_ScriptData;
        //defragAllocatorPtr = ScriptThread::ScriptCacheInstance._f0[ScriptThread::LatestScriptDataCacheIndex--].Defragmentator;
        //ScriptThread::SetScriptNode(scriptDataPtr->m_ScriptThread, a2);
        //  Cache is a stack: RunRestAndReset pushes at [idx++] (top =
        //  idx-1), so pop must pre-decrement. The previous [idx--]
        //  read the empty slot above the top (null m_ScriptData ->
        //  crash on first cache reuse), and scriptDataPtr was never
        //  assigned from the entry (native assigns it here).
        auto scriptCacheRef = ScriptThread::ScriptDataCache[--ScriptThread::LatestScriptDataCacheIndex];
        scriptDataPtr = scriptCacheRef.m_ScriptData;

        scriptCacheRef.m_ScriptData->m_ScriptThread->SetScriptNode(a2);
        defragAllocatorPtr = scriptCacheRef.m_Defragmentator;
    }
    else
    {
        //  This below is an overloaded 'new' for defragmentator.
        /*v13 = MemoryManager::GetDefragmentator(ALLOCATOR_DEFRAGMENTING);
        v14 = v13->lpVtbl->Allocate(v13, 68, 48, (int)Empty, 792, 0, 0);
        DataPtr = (ScriptThread*)MemoryManager::GetDefragmentator(ALLOCATOR_DEFRAGMENTING)->m_AllocatedSpace[v14].DataPtr;
        if (DataPtr)
            v16 = ScriptThread::ScriptThread(DataPtr, a2);
        else
            v16 = 0;

        v28 = v16;
        v17 = MemoryManager::GetDefragmentator(ALLOCATOR_DEFRAGMENTING);
        ScriptThreadSpaceIndex = Defragmentator::FindScriptThreadSpaceIndex(v17, v28);
        v19 = MemoryManager::GetDefragmentator(ALLOCATOR_DEFRAGMENTING);
        scriptDataPtr = (EntityScriptData*)&v19->m_AllocatedSpace[ScriptThreadSpaceIndex];
        defragAllocatorPtr = v19;*/

        auto newScriptThread = new ScriptThread(a2);
        scriptDataPtr = (EntityScriptData*)&defragAllocatorPtr->m_AllocatedSpace[defragAllocatorPtr->FindScriptThreadSpaceIndex(newScriptThread)];
    }

    a2->SetScriptData(defragAllocatorPtr, scriptDataPtr);

    //m_ScriptThread = scriptDataPtr->m_ScriptThread;
    auto scriptThread = scriptDataPtr->m_ScriptThread;

    scriptThread->PushToCallStack(field_60, 0, a2, this);
    scriptThread->RunActiveThreadFunction();

    //v29 = 0;
    //m_ParameterOffset = 0;
    //m_LocalOffset = 0;
    uint32_t paramOffset = 0;
    uint32_t localOffset = 0;
    uint32_t i = 0;
    while (true)
    {
        ScriptThread::CurrentParameterOffset = paramOffset;
        ScriptThread::CurrentLocalOffset = localOffset;
        ScriptThread::CurrentScriptNode = a2;
        //++BYTE2(scriptThread->m_ThreadFlags);
        scriptThread->m_StateMessageCount++;

        ScriptThread::Threads[ScriptThread::CurrentThread++] = scriptThread;
        propertyRef->m_MethodPtr(scriptThread, args);
        --ScriptThread::CurrentThread;

        if (scriptThread->m_CallStackRef)
        {
            scriptThread->RunRestAndReset();
            return true;
        }

        // A state can push a child thread handler. Dispatch only matching
        // entries, and stop at the end of the stack if the child merely
        // waits for a later event (e.g. HUD initial_frame).
        propertyRef = nullptr;
        while (++i < scriptThread->m_CallStack.size())
        {
            const auto& frame = scriptThread->m_CallStack[i];
            for (int j = 0; j < propertyBlockId; ++j)
            {
                auto& method = m_MethodsList[scriptId + j];
                if (method.m_ThreadHandler == frame.m_FuncPtr && method.m_MethodPtr)
                {
                    propertyRef = &method;
                    paramOffset = frame.m_ParameterOffset;
                    localOffset = frame.m_LocalOffset;
                    break;
                }
            }
            if (propertyRef)
                break;
        }
        if (!propertyRef)
            break;
    }

    if (scriptThread->m_CallStackRef || scriptThread->m_ThreadFlags.SceneTimeSynced || scriptThread->m_CallStack.size() <= 1)
        scriptThread->RunRestAndReset();

    return true;
}

bool Scriptbaked::GetMappedPropertyValue(const uint32_t* const nodeParameters, const uint32_t propertyIndex, uint8_t* outPropertyValue) const
{
    const auto it = m_PropertiesValues.find(propertyIndex);
    if (it == m_PropertiesValues.end())
        return false;

    const Property& scriptPropertyRef = m_PropertiesList[it->second];
    const size_t size = scriptPropertyRef.m_Info->m_PropertyType->Size;
    // CalculateSize stores both the offset and the type size in VM words.
    // Byte-wise assignment truncated entity pointers and float bit patterns.
    std::memcpy(outPropertyValue, nodeParameters + scriptPropertyRef.m_Offset,
                size * sizeof(*nodeParameters));

    return true;
}

//  Port-only dispatch tallies (TOD_SCRIPT_CENSUS). Node::TriggerGlobalScript
//  calls Scriptbaked::_48A7E0 first; if that returns false the send is handed
//  to the entity's ScriptsList, which is what starts a script that was not
//  already running. These counters record which of those paths a send took, so
//  a silently swallowed send ("the script never fires") is visible as a count
//  instead of requiring a breakpoint per message.
unsigned int g_DispatchSends = 0;
unsigned int g_DispatchNoThread = 0;
unsigned int g_DispatchEmptyStack = 0;
unsigned int g_DispatchHandled = 0;
unsigned int g_DispatchUnmatched = 0;
std::map<short, unsigned int> g_UnmatchedById;

bool Scriptbaked::_48A7E0(Node* node, int scriptId, void* args)
{
    const ScriptExecutionContext callerContext;
    //  Recovered from @48A7E0: resolves the baked method for 'scriptId' and
    //  dispatches every call stack entry of the node's script thread whose
    //  handler matches one of the method's thread handlers.
    //  Port guard: see _48A1B0. A serialized id in the Script slot
    //  (observed this=0x80009) must not be dereferenced as a Scriptbaked*.
    if (!this || (uintptr_t)this < 0x1000000 || ((uintptr_t)this & 3) != 0)
        return false;
    // Scene replacement can leave a stale script word on an unloading node.
    // Registered scripts are process-lived; reject other addresses before reading method vectors.
    if (std::find(ScriptsList.begin(), ScriptsList.end(), this) == ScriptsList.end())
        return false;
    if (scriptId == -1)
        return false;

    ScriptThread* scriptThread = nullptr;
    if (node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
        scriptThread = node->m_ScriptData->m_ScriptThread;

    if (scriptThread && scriptThread->m_ThreadFlags.Suspended)
        return false;

    //  Original command id, kept for the port-only dispatch tally below: the
    //  search loop rewrites scriptId into a MethodsList index.
    const short commandId = (short)scriptId;

    //  Port-only diagnostic (TOD_RT_TRACE). The realtime input controller owns
    //  the scene pause: its menu/rewind thread @758D60 pauses the scene on entry
    //  and then walks gates to its interactive input section, so whatever starts
    //  that thread decides whether the game ever leaves the pause. Scripts send
    //  to it through both Node::TriggerGlobalScript and direct _48A7E0 calls
    //  (master_control::SendScript), so the send trace has to sit here, at the
    //  one dispatcher both paths funnel through, to name the mode installer and
    //  the sender. Read-only, capped.
    if (node && node->m_ScriptEntity && node->m_ScriptEntity->TypeName.m_Str &&
        std::strncmp(node->m_ScriptEntity->TypeName.m_Str,
                     "master_control_realtime_input_ctrl",
                     sizeof("master_control_realtime_input_ctrl") - 1) == 0 &&
        std::getenv("TOD_RT_TRACE"))
    {
        static int logged = 0;
        if (logged < 4000)
        {
            ++logged;
            Node* const sender = ScriptThread::CurrentScriptNode;
            LogDump::LogA((char*)"RTDISP id=0x%X target=%p(%s) sender=%p(%s) stack=%d state=%d "
                          "sleep=%d susp=%d saved=%d\n",
                          (unsigned)(commandId & 0xFFFF), (const void*)node,
                          node->GetName() ? node->GetName() : "",
                          (const void*)sender,
                          (sender && sender->GetName()) ? sender->GetName() : "",
                          scriptThread ? scriptThread->CallStackSize() : -1,
                          scriptThread ? scriptThread->CurrentStackState() : -1,
                          scriptThread ? (int)scriptThread->IsSleeping() : -1,
                          scriptThread ? (int)scriptThread->IsSuspended() : -1,
                          scriptThread ? (int)scriptThread->HasSavedCallStack() : -1);
        }
    }

    //  Purpose: diagnostic (TOD_TRACE_INIT, shared with Node::TriggerGlobalScript)
    //  that names why a send did not run its state. A false return here makes the
    //  caller fall back to the entity type's ScriptsList, which has no entry for
    //  most command ids, so the send disappears ("noScriptInfo"). Printing the
    //  reason and the thread state separates "the target never had a thread"
    //  (start path failed) from "the thread exists but its call stack no longer
    //  holds the method's thread handler" -- the two very different fixes.
    static const bool traceDispatch = std::getenv("TOD_TRACE_INIT") != nullptr;
    const bool traceThis = traceDispatch &&
        ((commandId == 0x13A) || (commandId == 0x13B) || (commandId == 0x161) ||
         (commandId == 0x1DA) || (commandId == 0x1D7) || (commandId == 0x2BE));
    const auto debugDispatch = [&](const char* reason) {
        if (!traceThis)
            return;
        LogDump::LogA((char*)"DISPATCHFAIL id=0x%X node=%p(%s,%s) reason=%s frame=%zu "
                            "susp=%d sleep=%d\n",
                      (unsigned)(commandId & 0xFFFF), (const void*)node,
                      (node && node->GetName()) ? node->GetName() : "",
                      (node && node->m_ScriptEntity && node->m_ScriptEntity->TypeName.m_Str)
                          ? node->m_ScriptEntity->TypeName.m_Str : "",
                      reason,
                      scriptThread ? scriptThread->m_CallStack.size() : (size_t)0,
                      scriptThread ? (int)scriptThread->m_ThreadFlags.Suspended : -1,
                      scriptThread ? (int)scriptThread->m_ThreadFlags.Sleeping : -1);
    };

    if (scriptId < 0)
    {
        scriptId = -2 - scriptId;
    }
    else
    {
        int i = 0;
        while (i < (int)m_MethodsList.size())
        {
            if (m_MethodsList[i].m_Id == scriptId)
                break;

            if (m_MethodsList[i].m_Id > scriptId)
            {
                debugDispatch("noMethod");
                return false;
            }

            i += m_MethodsList[i].m_PropertyBlockId;
        }

        if (i >= (int)m_MethodsList.size())
        {
            debugDispatch("methodPastEnd");
            return false;
        }

        scriptId = i;
    }

    //  Port-side guard: the negative-id path indexes MethodsList
    //  directly (native targets always have the entry). Cascade
    //  sends reaching scripts without that index (observed live:
    //  operator[] assertion abort after the 0x208 select cascade)
    //  must no-op like a missing method, not read out of bounds.
    if (scriptId < 0 || scriptId >= (int)m_MethodsList.size())
    {
        debugDispatch("indexRange");
        return false;
    }

    if (!scriptThread)
    {
        const bool started = _48A1B0(node, scriptId, (uint8_t*)args);
        if (traceThis)
            LogDump::LogA((char*)"DISPATCHSTART id=0x%X node=%p(%s,%s) started=%d\n",
                          (unsigned)(commandId & 0xFFFF), (const void*)node,
                          (node && node->GetName()) ? node->GetName() : "",
                          (node && node->m_ScriptEntity && node->m_ScriptEntity->TypeName.m_Str)
                              ? node->m_ScriptEntity->TypeName.m_Str : "",
                          (int)started);
        return started;
    }

    if (!scriptThread->m_CallStack.size())
    {
        debugDispatch("emptyCallStack");
        return false;
    }

    const short propertyBlockId = m_MethodsList[scriptId].m_PropertyBlockId;
    bool scriptDataStored = false;
    bool invoked = false;
    //  Native-parity dispatch (see the return at the end): off by default
    //  until the TriggerGlobalScript fallback handles every send.
    static const bool nativeDispatch = std::getenv("TOD_NATIVE_DISPATCH") != nullptr;

    //  Native @48A7E0 frame scan, read from TOD-GOG.exe:
    //    @0x48A8C7  the frame index starts at 0 and advances by
    //               sizeof(CallStackElement) (0x14) while below the thread's
    //               stack count (+0x20), so the scan runs oldest frame first
    //               (ScriptThread::PushToCallStack appends; the newest frame is
    //               the last one, which is also m_CurrentStackElement);
    //    @0x48A918  a frame that holds none of the method's thread handlers
    //               falls through to 0x48A91C and the scan moves on to the NEXT
    //               frame; only a matching frame goes to the invoke at
    //               0x48A937 (then continues at matched+1 for the chain).
    //  The port used to scan in reverse (newest first) and, with
    //  TOD_NATIVE_DISPATCH, stop at the first non-matching frame. Both differ
    //  from the reference, and the second one loses a send whenever a
    //  continuation handler (pushed by StoreMethodInformation) sits above the
    //  method's own handler. That is what left the vehicle AICtrl without its
    //  0x13B init send. The order is gated on the same switch so the two
    //  effects stay measurable separately.
    for (size_t n = 0; n < scriptThread->m_CallStack.size(); ++n)
    {
        const size_t i = nativeDispatch ? n : scriptThread->m_CallStack.size() - 1 - n;
        Scriptbaked::Method::ScriptMethodType foundMethodPtr = nullptr;
        uint32_t parameterOffset = 0;
        uint32_t localOffset = 0;

        for (short j = 0; j < propertyBlockId; ++j)
        {
            if (m_MethodsList[scriptId + j].m_ThreadHandler != scriptThread->m_CallStack[i].m_FuncPtr)
                continue;

            foundMethodPtr = m_MethodsList[scriptId + j].m_MethodPtr;
            parameterOffset = scriptThread->m_CallStack[i].m_ParameterOffset;
            localOffset = scriptThread->m_CallStack[i].m_LocalOffset;
            break;
        }

        if (!foundMethodPtr)
        {
            //  Native moves on to the next frame (0x48A91C).
            continue;
        }

        if (!scriptDataStored)
        {
            node->StoreScriptData();    //  Make node properties available to this script thread (copy).
            scriptDataStored = true;
        }

        ScriptThread::CurrentParameterOffset = parameterOffset;
        ScriptThread::CurrentLocalOffset = localOffset;
        ScriptThread::CurrentScriptNode = node;
        scriptThread->m_StateMessageCount++;

        ScriptThread::Threads[ScriptThread::CurrentThread++] = scriptThread;
        //  Native call-stack ref modelling: a script call issued from a running
        //  handler creates a MethodStruct ref that the caller observes (its
        //  gatedQ() loops bail on it) and the thread pump later consumes. The
        //  port dispatches nested scripts synchronously, so create the ref for
        //  the nested call and leave it set afterwards, marked as already run.
        ScriptThread::MethodStruct* callMarker = nullptr;
        if (ScriptThread::CurrentThread > 1 && !scriptThread->m_CallStackRef)
        {
            scriptThread->StoreMethodInformation(foundMethodPtr, 0, nullptr, node, this);
            callMarker = scriptThread->m_CallStackRef;
            //  Callee starts with a clean ref, as after EnqueueScriptMethod.
            scriptThread->m_CallStackRef = nullptr;
        }
        foundMethodPtr(scriptThread, args);
        invoked = true;
        if (callMarker && !scriptThread->m_CallStackRef)
        {
            //  The nested call already executed: mark it consumed so the
            //  caller's next gatedQ() check bails exactly like the native
            //  cooperative yield, without a synthetic continuation frame.
            //  The post-dispatch pump (RunRestAndReset) then consumes it.
            callMarker->field_4 = 1;
            callMarker->m_Synthetic = true;
            scriptThread->m_CallStackRef = callMarker;
        }
        --ScriptThread::CurrentThread;

        if (scriptThread->m_CallStackRef)
            break;
    }

    //  Native-parity diagnostic: when a send finds no matching call-stack
    //  frame, dump the frames the thread does hold and the handlers the method
    //  expects. A missing continuation frame shows up here as an expected
    //  handler with no frame.
    if (traceThis && !invoked)
    {
        debugDispatch("noFrameMatch");
        LogDump::LogA((char*)"DISPATCHFRAMES id=0x%X want=",
                      (unsigned)(commandId & 0xFFFF));
        for (short j = 0; j < propertyBlockId; ++j)
            LogDump::LogA((char*)"%p/", (void*)m_MethodsList[scriptId + j].m_ThreadHandler);
        LogDump::LogA((char*)" have=");
        for (const auto& frame : scriptThread->m_CallStack)
            LogDump::LogA((char*)"%p(cur=%u)/", (void*)frame.m_FuncPtr, (unsigned)frame.m_Current);
        LogDump::LogA((char*)"\n");
    }

    if (nativeDispatch && !invoked && scriptThread)
    {
        static int loggedStacks = 0;
        if (loggedStacks < 5)
        {
            ++loggedStacks;
            LogDump::LogA((char*)"DISPATCHSTACK id=%d depth=%zu",
                          m_MethodsList[scriptId].m_Id, scriptThread->m_CallStack.size());
            for (const auto& frame : scriptThread->m_CallStack)
                LogDump::LogA((char*)" frame=%p state=%u", (void*)frame.m_FuncPtr,
                              (unsigned)frame.m_Current);
            LogDump::LogA((char*)"\n");
            for (short j = 0; j < propertyBlockId; ++j)
                LogDump::LogA((char*)"DISPATCHMETHOD id=%d handler=%p state=%p\n",
                              m_MethodsList[scriptId + j].m_Id,
                              (void*)m_MethodsList[scriptId + j].m_ThreadHandler,
                              (void*)m_MethodsList[scriptId + j].m_MethodPtr);
        }
    }

    //  Native @48A7E0 returns 0 when no call-stack frame matched, so
    //  Node::TriggerGlobalScript falls back to the entity type's ScriptsList
    //  invocation. Enabling that exact behaviour (TOD_NATIVE_DISPATCH=1)
    //  stopped the mission-entry chain: the port's fallback path is not ready
    //  for every send. The default keeps reporting the send handled until the
    //  fallback is fixed.
    //
    //  Port-only tally (TOD_SCRIPT_CENSUS) of what a send actually did. The
    //  distinction matters for "why do loaded scripts never fire?": a send that
    //  matches no frame on the target's call stack is dropped here, so the
    //  target neither runs nor reports the miss. If unhandled dominates the
    //  counts, the missing piece is the ScriptsList/`_48A1B0` start path, not
    //  the thread pump.
    if (std::getenv("TOD_SCRIPT_CENSUS"))
    {
        ++g_DispatchSends;
        if (!scriptThread)
            ++g_DispatchNoThread;
        else if (!scriptThread->m_CallStack.size())
            ++g_DispatchEmptyStack;
        else if (invoked)
            ++g_DispatchHandled;
        else
        {
            ++g_DispatchUnmatched;
            //  Which command ids are dropped. A send that matches no frame
            //  on the target's call stack is only recoverable through the
            //  ScriptsList start path, so the ids that dominate this tally
            //  are exactly the state machines that never begin.
            ++g_UnmatchedById[commandId];
        }
    }

    if (invoked && !ScriptThread::IsThreadExists(scriptThread) &&
        (scriptThread->m_CallStackRef || scriptThread->m_ThreadFlags.MarkedForSuspend || scriptThread->m_CallStack.size() <= 1))
        scriptThread->RunRestAndReset();

    return nativeDispatch ? invoked : true;
}

//  Purpose: ownership registry for entity parameter blocks allocated by
//  CopyScriptParameters. Teardown needs it because a node can be destroyed
//  twice (fragment apply + scene destroy), and the second pass would
//  otherwise walk a block the game allocator has already handed on. Only
//  pointers are stored, never dereferenced while their entity is gone.
static std::unordered_set<uint32_t*> g_OwnedParameterBlocks;

//  Purpose: the struct records CopyScriptParameters allocates for struct-typed
//  property slots (native handle-in-slot form). Same reason as the block
//  registry: a slot word can be overwritten by a script or hold a pointer the
//  game allocator reused, and only a record this file allocated may be freed.
static std::unordered_set<const uint32_t*> g_StructParamRecords;

void Scriptbaked::ClearEntityProperties(Entity* ent)
{
    if (m_PropertiesList.size())
    {
        //  Port-side ownership record: only a block allocated by
        //  CopyScriptParameters belongs to this entity. A second Destroy on
        //  the same entity (observed: nodes given to a fragment's
        //  ApplyFragmentResource and then destroyed again by Scene::Destroy)
        //  reaches here with the already-freed block, whose slots now hold
        //  whatever the game allocator handed out afterwards (freed nodes
        //  above all), and freeing those corrupts the heap.
        if (!ent || !ent->m_Parameters ||
            g_OwnedParameterBlocks.erase(ent->m_Parameters) == 0)
        {
            if (std::getenv("TOD_TEARDOWN_TRACE") && ent)
                LogDump::LogA("CLEARPROPS skip ent=%p params=%p (block not owned)\n",
                              (void*)ent, (void*)ent->m_Parameters);
            return;
        }
        //  Port-side alias guard: a string property slot (the "name"
        //  slot) can share a node's m_Name buffer (shallow copies in
        //  script-data storage; the slot may live on an ancestor
        //  entity), and Node::Destroy frees m_Name independently —
        //  freeing it again here double-frees (observed teardown
        //  malloc_consolidate abort). Skip slots aliasing any live
        //  node's m_Name (cached set, rebuilt when the entity count
        //  changes; pointer comparison only, no deref).
        static thread_local std::unordered_set<const char*> liveNodeNames;
        static thread_local size_t liveNodeCount = (size_t)-1;
        size_t totalNodes = 0;
        for (int b = 0; b < 6; ++b)
            totalNodes += g_AssetManager->m_NodesList[b].size();
        if (totalNodes != liveNodeCount)
        {
            liveNodeNames.clear();
            for (int b = 0; b < 6; ++b)
                for (Entity* e : g_AssetManager->m_NodesList[b])
                    if (e)
                        if (Node* const n = (Node*)EntityType::IsParentOf(tNode, e))
                            if (n->m_Name)
                                liveNodeNames.insert(n->m_Name);
            liveNodeCount = totalNodes;
        }

        for (unsigned int i = 0; i < m_PropertiesList.size(); ++i)
        {
            char** const slot = (char**)&ent->m_Parameters[m_PropertiesList[i].m_Offset];
            DataType* const propType = m_PropertiesList[i].m_Info->m_PropertyType;

            //  Struct parameter slots hold a heap record (see the
            //  CopyScriptParameters representation note): Delete the fields
            //  through the type, then release the record block itself. Only
            //  a record this file allocated is owned; any other word in the
            //  slot came from elsewhere and is left alone.
            if (propType && propType->TypeId == DataType::TYPE_STRUCT)
            {
                const uint32_t* const record = (const uint32_t*)*slot;
                if (record && g_StructParamRecords.erase(record))
                {
                    if (!liveNodeNames.count((const char*)record))
                    {
                        propType->Delete((char*)record);
                        delete[] record;
                    }
                }
                *slot = nullptr;
                continue;
            }

            if (liveNodeNames.count(*slot))
            {
                *slot = nullptr;
                continue;
            }

            propType->Delete((char*)slot);
        }

        //  m_Parameters is allocated with new uint32_t[m_ScriptSize]
        //  (CopyScriptParameters), so it must be released with
        //  delete[]; the scalar delete corrupted the chunk and the
        //  dangling pointer double-freed on re-destroy (trace50
        //  teardown crash in Scene::Reset).
        delete[] ent->m_Parameters;
        ent->m_Parameters = nullptr;
    }
}

class EntityType* Scriptbaked::GetAttachedScript() const
{
    char buf[256] = {};
    sprintf(buf, "%s(%s)", m_Name.m_Str, m_BaseEntity->TypeName.m_Str);

    return DataType::GetScriptEntityByName(buf);
}

const int Scriptbaked::GetPropertiesListSize() const
{
    return m_PropertiesList.size();
}

void Scriptbaked::GetEntityPropertyValue(Entity* ent, const unsigned int propertyindex, int* outPropValue)
{
    //  Native @489E50 indexes the property list unchecked; release
    //  builds read adjacent heap slack for out-of-range indices.
    //  Guard here instead: callers such as PollEntityProp_869E80
    //  zero the out word first, so a missing property reads as 0
    //  (observed abort: Helper_78C720 Loop-B polling index 12 on
    //  6-property MissionDict award nodes tripped libstdc++
    //  vector assertions in debug builds).
    if (propertyindex >= m_PropertiesList.size())
        return;
    unsigned int propertyvaluesize = m_PropertiesList[propertyindex].m_Info->m_PropertyType->Size;
    uint32_t* entpropertyvalue = &ent->m_Parameters[m_PropertiesList[propertyindex].m_Offset];

    if (propertyvaluesize > 0)
        for (; propertyvaluesize; --propertyvaluesize)
            *outPropValue++ = *entpropertyvalue++;
}

//  Purpose: single-word property poll backend for the scripts' @0x869E80
//  stand-ins. See the declaration in ScriptDatabase.h: route the copy
//  through a scratch block whenever the property is wider than one word so
//  the caller's own slot is never overrun, then report word 0.
void Scriptbaked::PollPropertyWord_869E80(Entity* ent, const unsigned int propertyindex, int* outWord)
{
    if (!outWord)
        return;
    *outWord = 0;

    int words = 0;
    if (propertyindex < m_PropertiesList.size())
    {
        const GlobalProperty* const info = m_PropertiesList[propertyindex].m_Info;
        if (info && info->m_PropertyType)
            words = info->m_PropertyType->Size;
    }
    if (words > 1)
    {
        static std::vector<int> scratch;
        if ((int)scratch.size() < words)
            scratch.resize(words, 0);
        GetEntityPropertyValue(ent, propertyindex, &scratch[0]);
        *outWord = scratch[0];
        return;
    }
    GetEntityPropertyValue(ent, propertyindex, outWord);
}

bool Scriptbaked::HasPropertyId(const unsigned int propertyid) const
{
    return m_PropertiesValues.find(propertyid) != m_PropertiesValues.end();
}

void Scriptbaked::CopyScriptParameters(Entity* entity)
{
    //  Native @48AA60 sizes this block to m_ScriptSize words exactly, but the
    //  baked scripts also poke parameter words by hard-coded byte offset taken
    //  from the authoring VM, and some of those offsets land past the end of
    //  the type's own property list (observed: character_placeholder state
    //  0x5AA910 reads params+0x68 on a 25-word/100-byte block, 4 bytes past
    //  the allocation). Native then simply reads whatever the heap chunk's
    //  slack holds; here the neighbouring bytes are another allocation's object
    //  header (ASan: heap-buffer-overflow in ParamWord) and writes there
    //  corrupt that object, which is what put a vtable pointer into a script
    //  parameter slot and crashed the 0x62E1B0 flag helpers.
    //  Model the same slack deterministically: zero-filled words right after
    //  the property block, so an out-of-layout access reads 0 (the guards in
    //  the script ports treat that as "no value") instead of foreign memory.
    static const unsigned int parameterSlackWords = 32;
    uint32_t* parameters = new uint32_t[m_ScriptSize + parameterSlackWords]();

    for (unsigned int i = 0; i < m_PropertiesList.size(); ++i)
    {
        DataType* const propType = m_PropertiesList[i].m_Info->m_PropertyType;
        char* const slotPtr = (char*)&parameters[m_PropertiesList[i].m_Offset];

        //  Struct properties keep the NATIVE slot representation: the slot
        //  word holds a pointer to a separately allocated record block, not
        //  the inline record (native StructType::ReturnNew @0x87AE70
        //  allocates the block and stores the handle in *outdataptr). The
        //  script ports index those records through the pointer
        //  (StructWord(params[0x14], 4) and friends), so an inline record
        //  here would make params[0x14] hold its first field instead of a
        //  record address. List elements are the opposite case and stay
        //  inline -- see the StructType class comment.
        if (propType && propType->TypeId == DataType::TYPE_STRUCT)
        {
            const unsigned int recordWords = propType->Size ? propType->Size : 1;
            uint32_t* const record = new uint32_t[recordWords]();
            propType->ReturnNew(record);   //  zeroes the record, builds fields
            *(uint32_t**)slotPtr = record;
            g_StructParamRecords.insert(record);
            continue;
        }

        if (m_PropertiesList[i].m_DefaultValue)
        {
            //  Types without a MakeFromString override (color/entity/
            //  vector) return -1 writing nothing; fall back
            //  to ReturnNew so the slot is initialized instead of
            //  stale heap words (later delete[]'d by AddProperty).
            if (propType->MakeFromString(m_PropertiesList[i].m_DefaultValue, slotPtr) < 0)
                propType->ReturnNew(slotPtr);
        }
        else
            propType->ReturnNew(slotPtr);
    }

    if (m_PropertiesBlocksTotal)
        memset(parameters, NULL, m_PropertiesBlocksTotal * sizeof(*parameters));

    g_OwnedParameterBlocks.insert(parameters);
    entity->m_Parameters = parameters;
}

void Scriptbaked::GetMethodParams(void(*methodPtr)(ScriptThread*), std::vector<DataType*>& outParams) const
{
    if (!m_ParametersList.size())
        return;

    unsigned int paramOffset = 0;
    for (unsigned int i = 0; i < m_ParametersList.size(); ++i, paramOffset++)
        if (m_ParametersList[i].m_ProcPtr == methodPtr)
            break;

    if (paramOffset >= m_ParametersList.size())
        return;

    for (; paramOffset < m_ParametersList.size(); ++paramOffset)
    {
        if (m_ParametersList[paramOffset].m_ProcPtr != methodPtr || !m_ParametersList[paramOffset].m_ParamType)
            break;

        outParams.push_back(m_ParametersList[paramOffset].m_ParamType);
    }
}

int Scriptbaked::GetParameterProcedureIndex(void(*procedure)(ScriptThread*)) const
{
    if (!m_ParametersList.size())
        return -1;

    size_t index = 0;
    for (std::vector<Parameter>::const_iterator it = m_ParametersList.cbegin(); it->m_ProcPtr != procedure; it++, ++index);

    return index >= m_ParametersList.size() ? -1 : index;
}

const int Scriptbaked::GetPropertyValueByIndex(const int index) const
{
    const auto it = m_PropertiesValues.find(index);
    if (it != m_PropertiesValues.end())
        return it->second;
    else
        return -1;
}

void Scriptbaked::AddLocal(void(*procPtr)(ScriptThread*), DataType* localType)
{
    m_ParametersList.push_back({ procPtr, localType });
}

void Scriptbaked::AddProperty(Node* scriptNode, const unsigned int propertyIndex, const int* const propertyValue)
{
    //  Port-side bounds guard: native indexes m_PropertiesList
    //  unchecked; callers such as camera_sound_ctrl State_4BE0A0's
    //  AddProperty tail (Global[184] AddProperty(Cache, 0x151, ""))
    //  pass indices past this script's registered members in the
    //  port (member registration incomplete vs native), which
    //  aborts on libstdc++ bounds assertions. Skip the store.
    if (propertyIndex >= m_PropertiesList.size())
        return;

    DataType* propertyType = m_PropertiesList[propertyIndex].m_Info->m_PropertyType;
    uint32_t* nodePropertyPtr = &scriptNode->m_Parameters[m_PropertiesList[propertyIndex].m_Offset];
    //  Diagnostic (TOD_PROP_TRACE): name the property and its data type before a
    //  multi-word write reaches it. AddScriptProperty callers that hold the value
    //  in one stack word (the AddProp869EA0 helpers) write a property whose type
    //  is wider than the word they pass; this prints which property and type that
    //  is, so a widened type that comes from the port's global-property table
    //  shows up as a wrong name/type pair instead of only as a stack overflow.
    if (propertyType->Size > 1 && std::getenv("TOD_PROP_TRACE"))
        LogDump::LogA((char*)"PROPWRITE node=%p(%s,%s) index=%u name=%s type=%s words=%u\n",
                      (const void*)scriptNode,
                      (scriptNode && scriptNode->GetName()) ? scriptNode->GetName() : "",
                      (scriptNode && scriptNode->m_ScriptEntity && scriptNode->m_ScriptEntity->TypeName.m_Str)
                          ? scriptNode->m_ScriptEntity->TypeName.m_Str : "",
                      propertyIndex,
                      m_PropertiesList[propertyIndex].m_Info->m_PropertyName
                          ? m_PropertiesList[propertyIndex].m_Info->m_PropertyName : "",
                      propertyType->TypeName.m_Str ? propertyType->TypeName.m_Str : "",
                      (unsigned)propertyType->Size);
    const uint32_t slot = scriptNode->m_Parameters[propertyIndex / 16];
    const uint32_t index = 1 << (2 * (propertyIndex & 15));

    if (((slot & index) == 0 || ((2 * index) & slot) == 0) && !propertyType->AreEqual(nodePropertyPtr, propertyValue))
        scriptNode->_86B560(propertyIndex, nodePropertyPtr);

    //  REA evidence: ev_df719c665d492bcc65c092a10765abd15b8788f3c7e059677c1f6391edc91fda
    //  (@4893C0, observed). CopyValue is a dword-wise, overlap-aware byte copy; the
    //  signedness of the pointer cast is irrelevant, so the uint32_t property slot is fine.
    if (DataType::IsSimpleType(propertyType))
    {
        DataType::CopyValue((int32_t*)nodePropertyPtr, propertyValue, propertyType->Size);
    }
    else
    {
        propertyType->Delete((char*)nodePropertyPtr);
        propertyType->Clone(propertyValue, (int32_t*)nodePropertyPtr);
    }
}

void Scriptbaked::ClearEntityPropertyFlags(Entity* entity)
{
    //  @489880: this = Scriptbaked, arg = Entity. Native reads
    //  [entity+0x18] (m_Parameters) once and ANDs m_PropertiesBlocksTotal
    //  dwords with 0x55555555, clearing the odd ("value present") bit of
    //  every 2-bit property flag.
    if (!entity || !entity->m_Parameters)
        return;

    for (int i = 0; i < m_PropertiesBlocksTotal; ++i)
        entity->m_Parameters[i] &= 0x55555555u;
}

void Scriptbaked::AddPropertyByReference(Node* callerNode, const int propertyInd, const void* data)
{
    //  Native FUN_00489d40 (observed): the map lookup yields the LOCAL
    //  property index (map value), which is what the add-property body
    //  uses to index m_PropertiesList and to key _86B560. A lookup miss
    //  (null node in native) takes the log path below. The previous code
    //  dereferenced the iterator unchecked and passed the GLOBAL id
    //  (e.g. 3594) as the local index, crashing in AddProperty.
    std::map<int, int>::const_iterator propval = m_PropertiesValues.find(propertyInd);
    if (propval != m_PropertiesValues.end())
    {
        AddProperty(callerNode, propval->second, (const int*)data);
    }
    else
    {
        String buf;
        //  GetById can return nullptr under INCLUDE_FIXES when id is out
        //  of range (database not loaded); only name the property when valid.
        if (GlobalProperty* prop = GlobalProperty::GetById(propertyInd))
            prop->GetNameAndType(buf);
#if defined(INCLUDE_FIXES) && defined(VERBOSE_LOGGING)
        //  NOTE: editor/debug leftover?
        debug("AddPropertyByReference: script does not have this propety! id=%d, type=%s", propertyInd, buf.m_Str);
#endif
    }
    }

void Scriptbaked::SaveNodeProperties(Node* node)
{
    node->SaveScriptData();

    if (m_PropertiesList.size())
    {
        for (uint32_t i = 0; i < m_PropertiesList.size(); i++)
            node->SaveScriptPropertyData(i, &node->m_Parameters[m_PropertiesList[i].m_Offset]);
    }
}

Scriptbaked::ScriptProcedureType Scriptbaked::GetParameterProcedure(const uint32_t parameterIndex)
{
    return m_ParametersList[parameterIndex].m_ProcPtr;
}

EntityType* Scriptbaked::AssignScriptToEntity(EntityType* parent)
{
    if (!m_BaseEntity)
        return nullptr;

    if (!parent)
    {
        LogDump::LogA("'%s' do not descent from '%s', script '%s' cannot be used on a '%s'\n",
#ifdef INCLUDE_FIXES
            "(null)",
#else
            parent->TypeName.m_Str,
#endif
            m_BaseEntity->TypeName.m_Str,
            m_Name.m_Str,
#ifdef INCLUDE_FIXES
            "(null)");
#else
            parent->TypeName.m_Str);
#endif

        return nullptr;
    }

    EntityType* parentent = parent;
    while (m_BaseEntity != parentent)
    {
        //  Walk the ancestor chain (port previously re-assigned
        //  parent->Parent every iteration, spinning forever whenever
        //  the script base was a non-immediate ancestor, e.g.
        //  master_control_mouse_input_ctrl(TextBox) during HUD apply).
        parentent = parentent->Parent;
        if (!parentent)
        {
            LogDump::LogA("'%s' do not descent from '%s', script '%s' cannot be used on a '%s'\n",
                parent->TypeName.m_Str,
                m_BaseEntity->TypeName.m_Str,
                m_Name.m_Str,
                parent->TypeName.m_Str);

            return nullptr;
        }
    }

    char entname[128] = {};
    sprintf(entname, "%s(%s)", m_Name.m_Str, parent->TypeName.m_Str);

    EntityType* ent = new EntityType(entname);
    ent->InheritFrom(parent);
    ent->Script = this;
    ent->PropagateProperties();

    return ent;
}

Scriptbaked* Scriptbaked::GetGlobalScriptByName(const char* name)
{
    if (!name || !*name)
        return nullptr;

    if (!ScriptsList.size())
        return nullptr;

    // Fragment script names are complete. A prefix can bind a different
    // property layout (database_mission_award_info precedes database_mission_award).
    for (unsigned int i = 0; i < ScriptsList.size(); ++i)
        if (strcmp(ScriptsList[i]->m_Name.m_Str, name) == 0)
            return ScriptsList[i];

    return nullptr;
}

Scriptbaked* Scriptbaked::GetGlobalScriptById(const unsigned int id)
{
#ifdef INCLUDE_FIXES
    if (id >= ScriptsList.size())
    {
        LogDump::LogA("GetGlobalScriptById: id=%d out of range!\n", id);
        return nullptr;
    }

    Scriptbaked* script = ScriptsList[id];
    if (!script)
        LogDump::LogA("GetGlobalScriptById: script for id=%d not found!\n", id);

    return script;
#else
    return ScriptsList[id];
#endif
}

int Scriptbaked::GetScriptIdByName(const char* const name)
{
    if (ScriptsList.size() <= 0)
        return -1;

    for (unsigned int i = 0; i < ScriptsList.size(); ++i)
        if (ScriptsList[i]->m_Flags.IsCompiled && strcmp(ScriptsList[i]->m_Name.m_Str, name) == 0)
            return i;

    return -1;
}

void Scriptbaked::InstantiateGlobalScripts()
{
    if (!Scene::SceneInstance)
        return;

    for (unsigned int i = 0; i < ScriptsList.size(); ++i)
    {
        auto script = ScriptsList[i];
        if (!script->m_Flags.IsCompiled)
            continue;

        Node* child = Scene::SceneInstance->m_FirstChild;
        if (child)
        {
            bool foundScript = false;
            while (!foundScript)
            {
                if (script->GetAttachedScript() == child->m_ScriptEntity &&
                    String::EqualIgnoreCase(script->GetAttachedScript()->TypeName.m_Str, child->m_Name, strlen(child->m_Name)))
                    foundScript = true;

                child = child->m_NextSibling;
                if (!child)
                {
                    if (foundScript)
                        break;

                    Node* newNode = (Node*)(script->GetAttachedScript()->CreateNode());
                    if (newNode)
                    {
                        EntityType* nnEnt = newNode->m_ScriptEntity;
                        if (nnEnt)
                        {
                            while (tNode != nnEnt)
                            {
                                nnEnt = nnEnt->Parent;
                                if (!nnEnt)
                                {
                                    newNode = nullptr;
                                    break;
                                }
                            }
                        }

                        newNode->SetName(script->GetAttachedScript()->TypeName.m_Str);
                        newNode->SetParent(Scene::SceneInstance);
                    }
                }
            }
        }
        else
        {
            Node* newNode = (Node*)(script->GetAttachedScript()->CreateNode());
            if (newNode)
            {
                EntityType* nnEnt = newNode->m_ScriptEntity;
                if (nnEnt)
                {
                    while (tNode != nnEnt)
                    {
                        nnEnt = nnEnt->Parent;
                        if (!nnEnt)
                        {
                            newNode = nullptr;
                            break;
                        }
                    }
                }

                newNode->SetName(script->GetAttachedScript()->TypeName.m_Str);
                newNode->SetParent(Scene::SceneInstance);
            }
        }
    }

    AssignCommonNodes();
}

void Scriptbaked::AssignCommonNodes()
{
    if (ScriptsList.size() > 0 && ScriptsList.size() > SceneScriptEntitiesList.size())
        SceneScriptEntitiesList.resize(ScriptsList.size());

    if (ScriptsList.size() <= 0)
        return;

    for (unsigned int i = 0; i < ScriptsList.size(); ++i)
    {
        auto sc = ScriptsList[i];
        if (!sc->m_Flags.IsCompiled)
            continue;

        Node* scriptnode = (Node*)Scene::SceneInstance->FindNode(sc->GetAttachedScript()->TypeName.m_Str);
        SceneScriptEntitiesList[i] = scriptnode;

        //  Port diagnostic (TOD_SCRIPT_CENSUS): the common-node globals are
        //  looked up by node name, so a lookup that fails leaves a global null
        //  and the first script state that uses it (e.g. IntroCommonParamInit)
        //  dereferences null. Report every common name and what the lookup
        //  found, so a null global can be traced to the name/tree mismatch.
        if (std::getenv("TOD_SCRIPT_CENSUS"))
        {
            const char* const nm = sc->m_Name.m_Str;
            if (_stricmp(nm, "cache") == 0 || _stricmp(nm, "common") == 0 ||
                _stricmp(nm, "common_animslot") == 0 || _stricmp(nm, "common_trigger") == 0 ||
                _stricmp(nm, "IntroCommon") == 0)
            {
                const char* const typeName = sc->GetAttachedScript()->TypeName.m_Str;
                LogDump::LogA((char*)"SCRIPTCENSUSCOMMON name=%s type=%s node=%p\n",
                              nm, typeName, (void*)scriptnode);
                //  A null result means no node in the tree answers to the
                //  attached script's type name, so the script that needs the
                //  node (e.g. IntroCommonParamInit) faults on it later. Walk
                //  the scene tree directly -- FindNode's fast path filters on
                //  an append-only name index -- and report the first few names
                //  that do contain the requested text, plus the child count, so
                //  a missing/misnamed node is distinguishable from a broken
                //  lookup. Print each name once (ScriptsList is scanned twice
                //  per Start).
                static std::unordered_set<std::string> reported;
                if (!scriptnode && reported.insert(std::string(nm)).second)
                {
                    Node* const root = Scene::SceneInstance;
                    int visited = 0, hits = 0;
                    std::vector<Node*> stack;
                    if (root)
                        stack.push_back(root);
                    while (!stack.empty() && visited < 200000)
                    {
                        Node* const node = stack.back();
                        stack.pop_back();
                        if (!node || !Node::IsIntactNode(node))
                            continue;
                        ++visited;
                        if (node->m_Name && hits < 6 &&
                            String::EqualIgnoreCase(node->m_Name, typeName, strlen(typeName)))
                        {
                            ++hits;
                            LogDump::LogA((char*)"SCRIPTCENSUSCOMMONFOUND want=%s name=%s node=%p\n",
                                          typeName, node->m_Name, (void*)node);
                        }
                        for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
                            stack.push_back(child);
                    }
                    LogDump::LogA((char*)"SCRIPTCENSUSCOMMONSCAN want=%s root=%p rootLive=%d visited=%d prefixHits=%d rootChildren=%d\n",
                                  typeName, (void*)root,
                                  root ? (Node::IsIntactNode(root) ? 1 : 0) : -1,
                                  visited, hits,
                                  (root && Node::IsIntactNode(root)) ? ([root] {
                                      int count = 0;
                                      for (Node* child = root->m_FirstChild; child; child = child->m_NextSibling)
                                          ++count;
                                      return count;
                                  }()) : -1);
                }
            }
        }

        if (_stricmp(sc->m_Name.m_Str, "cache") == NULL)
            CacheScriptNode = scriptnode;
        else if (_stricmp(sc->m_Name.m_Str, "common") == NULL)
            CommonScriptNode = scriptnode;
        else if (_stricmp(sc->m_Name.m_Str, "common_animslot") == NULL)
            CommonAnimSlotScriptNode = scriptnode;
        else if (_stricmp(sc->m_Name.m_Str, "common_trigger") == NULL)
            CommonTriggerScriptNode = scriptnode;
        else if (_stricmp(sc->m_Name.m_Str, "IntroCommon") == NULL)
            IntroCommonScriptNode = scriptnode;
    }
}

unsigned int Scriptbaked::GetScriptIdByFullName(const char* const name)
{
    const char* ddpos = strchr(name, ':');
    char scriptname[256] = {};
    size_t scriptnamelen = 0;
    if (ddpos)
    {
        strncpy(scriptname, name, ddpos - name);
        scriptname[ddpos - name] = NULL;
        scriptnamelen = ddpos - name;

        for (auto it = GlobalPropertiesList.cbegin(); it != GlobalPropertiesList.cend(); it++)
            if (strncmp(it->m_PropertyName, scriptname, scriptnamelen) == NULL)
                return it->m_PropertyId;
    }
    else
    {
        scriptnamelen = strlen(name);
        for (auto it = GlobalPropertiesList.cbegin(); it != GlobalPropertiesList.cend(); it++)
            if (strncmp(it->m_PropertyName, name, scriptnamelen) == NULL)
                return it->m_PropertyId;
    }

    debug("GetScriptIdByFullName(\"%s\") FAILED!\n", name);
    return -1;
}

GlobalCommand::Argument::Argument(String& argname, const DataType* argtype, unsigned int argsize)
{
    m_PropertyName = argname;
    m_ScriptType = (DataType*)argtype;
    m_TotalSizeBytes = argsize;
}
