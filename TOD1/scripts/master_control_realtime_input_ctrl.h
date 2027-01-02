// master_control_realtime_input_ctrl script class.
//
// Native ctor 0x75DB40 in TOD-GOG.exe (objdump: the
// "master_control_realtime_input_ctrl" string at 0x9C6E2C is pushed
// at 0x75DB6B and Scriptbaked ctor 0x48A530 is called at 0x75DB72
// with ("master_control_realtime_input_ctrl" @0x9C6E2C, "Node"
// @0x9BDE64, 0, 1)); field_60 is stored at 0x75DB88:
// movl $0x7552C0,0x60(%esi)). Then 52 AddMember calls (0x48AF10;
// order/defaults unchanged below), 35 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 44 AddLocal calls
// (0x48A700; push order is type, proc). Local types are the
// DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity,
// [0xA3CE98]=tQUATERNION; an immediate 0 is passed null.
//
// Registration shape: 35 methods (0x13B, 0x13C, 0x13D, 0x36B,
// 0x3A1 x2, 0x3A4 x2, 0x3D1, 0x3E0, 0x3ED, 0x3EE, 0x3EF x11,
// 0x3F0, 0x3F1 x2, 0x3F2 x3, 0x3F3, 0x3F4, 0x3F5 x2, 0x3F6, 0x3F7).
// Unique thread handlers (12): 0x7552C0 (field_60; methods
// 0x13B/0x13C/0x36B/0x3ED/0x3EE), 0x7563F0 (the mode-switch thread;
// 0x3A1/0x3A4/0x3D1/0x3E0/0x3EF/0x3F0/0x3F1/0x3F2/0x3F3/0x3F4/
// 0x3F5/0x3F6/0x3F7), 0x759DC0 (0x13D/0x3EF), 0x758D60
// (0x3A1/0x3A4/0x3EF), 0x75B6D0 (0x3EF), 0x755550 (0x3EF),
// 0x756FF0 (0x3EF), 0x758350 (0x3EF/0x3F2), 0x756640 (0x3EF),
// 0x758890 (0x3EF/0x3F2), 0x75BD00 (0x3EF/0x3F1/0x3F5), 0x7553F0
// (0x3EF); local-only proc (3 locals, installed by State_75D7E0
// via StoreMethodInformation): 0x75D760. The 7563F0-mode states
// (0x3A1..0x3F5) are mode switches: each zeroes Cache254
// params[0xA8] and StoreMethodInformation(-1)-installs a
// sub-handler thread (758350/758890/756640/756FF0/758D60/75B6D0/
// 75BD00/759DC0/755550/7553F0) on this script (GlobalScriptsArray
// [376] @[0xA3BD84]), whose 0x3EF state then polls its input
// device and restores 7563F0.
//
// Ported below (2026-12-15): Proc_7552C0 (field_60) with
// State_755330 (0x13C), State_755390 (0x3EE, GetVibration),
// State_7553C0 (0x36B, SetVibration), State_7563D0 (0x3ED) via
// Helper_7559B0 (the control-name->id table fill) and
// State_75D7E0 (0x13B) via Helper_755F10 + Proc_75D760;
// Proc_7563F0 (the mode-switch thread) with State_7564E0
// (0x3EF local0 clear), State_756500 (0x3F0), State_756550
// (0x3F2), State_7565A0 (0x3F6), State_7565F0 (0x3F7) and the
// mode-installer states State_75D820 (0x3A1), State_75D880
// (0x3A4), State_75D940 (0x3F3) and State_75DA00 (0x3D1) via
// InstallMode_7563F0; Proc_755550 with State_75D5F0 (0x3EF)
// and Proc_7553F0 with State_759D00 (0x3EF); Proc_758350 /
// Proc_758890 (the menu-poll threads, shared
// Proc_MenuPollCore) with State_7587D0/State_758C50 (0x3EF
// teardowns) and State_758780/State_758D10 (0x3F2 handovers
// to Proc_7553F0); Proc_75B6D0 (the aim thread) with
// State_75BBA0 (0x3EF) via Helper_756090 (the analog-axis
// accumulator); Proc_756640 (the tutorial-skip thread) with
// State_756BA0 (0x3EF); Proc_758D60 (the hybrid menu/rewind
// thread) with State_759C50 (0x3EF teardown), State_759BF0
// (0x3A4) and State_759CA0 (0x3A1) handovers;
// Proc_759DC0 (the rewind thread) with State_75B190 (0x3EF
// teardown) and State_75B630 (0x13D reset); Proc_756FF0
// (the quaternion-camera thread) with State_758120 (0x3EF
// teardown); Proc_75BD00 (the timed-filter thread) with
// State_75D510 (0x3EF teardown) and State_75D430 (0x3F1
// handover); and the remaining 7563F0-mode installers
// State_75DA60 (0x3E0), State_75D8E0 (0x3F1),
// State_75D9A0 (0x3F4) and the conditional State_75DAC0 /
// State_75D490 (0x3F5) pair. All 35 methods and 44 locals
// are registered in Create() in native ctor order.
// Native code dereferences the current node and params
// unchecked; null guards in this file are port-side.
#include <cstddef>
#include <cstring>

class master_control_realtime_input_ctrl : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}

	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	// Convert a cached integer binding ID for the numeric ControlSetup queries.
	static float ControlIdAsNumber(Node* node, int byteOffset)
	{
		return static_cast<float>(static_cast<int32_t>(ParamWord(node, byteOffset)));
	}

	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Native 0x869E60 thunk: node->m_ScriptEntity->Script->_48A7E0(
	// node, scriptId, args) -- direct send (master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static Node* SceneNode(Node* node)
	{
		if (!node)
			return nullptr;
		Entity* const sceneEnt = node->GetScene();
		return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
	}

	// Native 0x869E80 thunk: m_ScriptEntity->Script
	// GetEntityPropertyValue(entity, propertyindex, out) (0x489E50).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself;
	// character_action_ctrl PollWord_86A6A0 precedent).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	// Purpose: float/word access at a raw node-object offset (the
	// 759DC0 thread reads the Cache260 camera FOV at node+0xB4 and
	// the Cache29C noise intensity at node+0x90 directly off the
	// node objects, not through their params arrays).
	static float NodeFloatAt(Node* node, const int byteOffset)
	{
		return node ? *reinterpret_cast<const float*>((const char*)node + byteOffset) : 0.0f;
	}
	static uint32_t NodeWordAt(Node* node, const int byteOffset)
	{
		return node ? *reinterpret_cast<const uint32_t*>((const char*)node + byteOffset) : 0;
	}

	// Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	// bird_aictrl / character_action_ctrl Helper_465AA0 copy) and
	// its cosine partner @0x4659A0 (sin(x + pi/2)), used by the
	// 756FF0 thread's quaternion axis-angle construction.
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	// Purpose: store one script property of a camera node then
	// assign its FOV (@0x4ADB10; camera_basic_ai Helper_4ADB10
	// copy): journals property 0xB via StoreProperty (tNUMBER),
	// then writes the node's +0xB4 float (Camera::m_Fov). Used by
	// the 759DC0 rewind thread to interpolate the Cache260
	// camera's FOV.
	static void Helper_4ADB10(Node* cameraNode, float value)
	{
		if (!cameraNode)
			return;
		cameraNode->StoreProperty(0xB, &reinterpret_cast<Camera*>(cameraNode)->m_Fov, tNUMBER);
		reinterpret_cast<Camera*>(cameraNode)->m_Fov = value;
	}

	// Purpose: raw list(entity) element word at the fixed offset
	// the 759DC0/State_75B190 bodies compute inline: element
	// buffer = *(*(listWord+4)+4), word = *(buffer +
	// *(GlobalScriptsArray[65] type +0x24) * 0x188). Null guards
	// are port-side (native dereferences unchecked).
	static uint32_t RawListElem188(const uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !listWord || listType->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(listType)->ReadElementWord(listWord, 0x188);
	}

	// ControlSetup queries (thiscall asm shims, master_control /
	// IntroInputCtrl precedent): the receiver is the node word the
	// native body loads into ecx (the params[0x10] node, or the
	// Cache params[0x304] node cached into params[0x10]), cast to
	// this class. Purpose: resolve control names to ids, test
	// whether a control is pressed, and read/write controller
	// vibration -- the input primitives the realtime-input thread
	// handlers poll every frame.
	int GetControlId_Impl_9250E0(const char* controlname)
		asm("_ZNK12ControlSetup17GetControlId_ImplEPKc");
	bool IsControlPressed_Impl_925370(float control)
		asm("_ZNK12ControlSetup21IsControlPressed_ImplEf");
	float GetVibration_Impl_924F80(int controller)
		asm("_ZNK12ControlSetup17GetVibration_ImplEi");
	void SetVibration_Impl_924F40(int controller, float force)
		asm("_ZNK12ControlSetup17SetVibration_ImplEif");
	bool IsControlDown_Impl_925880(float controlid)
		asm("_ZNK12ControlSetup18IsControlDown_ImplEf");
	float GetControlPressure_Impl_925410(float control)
		asm("_ZNK12ControlSetup23GetControlPressure_ImplEf");
	bool IsControlReleased_Impl_9253C0(float control)
		asm("_ZNK12ControlSetup22IsControlReleased_ImplEf");
	// Native 0x610000 wrapper: IsControlDown_Impl(args[1]) with the
	// result written back to args[0].
	void IsControlDown_610000(int* args)
		asm("_ZNK12ControlSetup13IsControlDownEPi");
	// Native 0x7231F0 wrapper: IsControlPressed_Impl(args[1]) with
	// the result written back to args[0] (master_control /
	// master_control_input_ctrl precedent).
	void IsControlPressed_7231F0(int* args)
		asm("_ZNK12ControlSetup16IsControlPressedEPi");

	// GFXEffect setters/getter on the Cache params[0x29C] node
	// (asm shims to the repo GFXEffect methods, mangled names from
	// GFXEffect.cpp.o; GFXEffect.h is not included in this TU).
	// Purpose: the rewind visual-effects state the 759DC0 thread
	// drives -- vignette/noise texture names, noise intensity and
	// noise blend mode of the fullscreen effect node.
	const char* GetVignetteTexture_8E2C30()
		asm("_ZNK9GFXEffect18GetVignetteTextureEv");
	void SetVignetteTexture_8E3070(const char* texturepath)
		asm("_ZN9GFXEffect18SetVignetteTextureEPKc");
	void SetNoiseTexture_8E3140(const char* texturepath)
		asm("_ZN9GFXEffect15SetNoiseTextureEPKc");
	void SetNoiseIntensity_659EF0(float intensity)
		asm("_ZN9GFXEffect17SetNoiseIntensityEf");
	void SetNoiseBlendMode_755290(int blendmode)
		asm("_ZN9GFXEffect17SetNoiseBlendModeEN19GFXEffectProperties10eBlendModeE");

	// Native 0x7559B0-0x755F09 ret, int3 pad to 0x755F10
	// (script-local helper called from State_7563D0 with
	// (thread, 0) and from Helper_755F10; second arg unread).
	// Purpose: the realtime-input control-binding table fill --
	// cache the Cache params[0x304] ControlSetup node into this
	// node's params[0x10], then resolve each named control
	// (aim/look axes, menu actions, r3/l3, rewind, pause, ...)
	// to its ControlSetup id via GetControlId_Impl (0x9250E0),
	// journal _86B4B0(0xC..0x2B in table order) and store the id
	// into params[0x40..0xC4] at the slot below; bail to ret
	// whenever the thread gains a saved callstack ([thread+0x3C]).
	// Slot/marker order read from the native stores (note the
	// 0x90 slot is interleaved between 0x7C and 0x80, and the
	// 0xC0/0xC4 r3/l3 pair between 0xA4 and 0xA8).
	static void Helper_7559B0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] helper 0x7559B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0);
		SetParamWord(node, 0x10, ParamWord(CacheScriptNode, 0x304));
		struct Binding { int slot; uint32_t marker; const char* name; };
		static const Binding bindings[] = {
			{ 0x40, 0x0c, "aim_up" }, { 0x44, 0x0d, "aim_down" },
			{ 0x48, 0x0e, "aim_left" }, { 0x4c, 0x0f, "aim_right" },
			{ 0x50, 0x10, "look_up" }, { 0x54, 0x11, "look_down" },
			{ 0x58, 0x12, "look_left" }, { 0x5c, 0x13, "look_right" },
			{ 0x60, 0x14, "change_up" }, { 0x64, 0x15, "change_down" },
			{ 0x68, 0x16, "use" }, { 0x6c, 0x17, "shoot" },
			{ 0x70, 0x18, "menu_up" }, { 0x74, 0x19, "menu_down" },
			{ 0x78, 0x1a, "menu_left" }, { 0x7c, 0x1b, "menu_right" },
			{ 0x90, 0x20, "menu_back" }, { 0x80, 0x1c, "menu_analog_up" },
			{ 0x84, 0x1d, "menu_analog_down" }, { 0x88, 0x1e, "menu_analog_left" },
			{ 0x8c, 0x1f, "menu_analog_right" }, { 0x94, 0x21, "menu_select" },
			{ 0x98, 0x22, "menu_mouse_select" }, { 0x9c, 0x23, "menu_cancel" },
			{ 0xa0, 0x24, "menu_show" }, { 0xa4, 0x25, "menu_delete" },
			{ 0xc0, 0x2c, "r3" }, { 0xc4, 0x2d, "l3" },
			{ 0xa8, 0x26, "rewind" }, { 0xac, 0x27, "cutscene_fast_fwd" },
			{ 0xb0, 0x28, "skip_camera_flight" }, { 0xb4, 0x29, "tutorial_skip" },
			{ 0xb8, 0x2a, "pause" }, { 0xbc, 0x2b, "alt_skip" },
		};
		for (const Binding& b : bindings)
		{
			int id = 0;
			if (Node* const ctrl = ParamNode(node, 0x10))
				id = ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetControlId_Impl_9250E0(b.name);
			node->_86B4B0(b.marker);
			SetParamWord(node, b.slot, (uint32_t)id);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x755F10-0x756080 ret, int3 pad to 0x756090
	// (script-local helper called only from State_75D7E0 with
	// (thread, &out)). Purpose: seed this node's input params
	// from the shared input nodes before the 7559B0 binding
	// fill -- params[0x18] = own property 0x8D2, params[0x20] =
	// Cache params[0x258], params[0x24]/[0x28]/[0x1C]/[0x2C]/
	// [0x30]/[0x34] = Common params[0x84] node's
	// [0x48]/[0x64]/[0x6C]/[0x68]/[0x8C]/[0x88] (markers
	// 2,4,5,6,3,7,8,9 in that native order) -- then run
	// Helper_7559B0 and, when no saved callstack was gained,
	// set *out = 1. Called when the realtime-input node is
	// (re)initialised via method 0x13B.
	static void Helper_755F10(ScriptThread* t, uint32_t* out)
	{
		Trace("[master_control_realtime_input_ctrl] helper 0x755F10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto common84Word = [&](const int off) -> uint32_t {
			return ParamWord(ParamNode(CommonScriptNode, 0x84), off);
		};
		uint32_t word = 0;
		if (node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(0x8d2, (uint8_t*)&word);
		node->_86B4B0(2);
		SetParamWord(node, 0x18, word);
		word = ParamWord(CacheScriptNode, 0x258);
		node->_86B4B0(4);
		SetParamWord(node, 0x20, word);
		word = common84Word(0x48);
		node->_86B4B0(5);
		SetParamWord(node, 0x24, word);
		word = common84Word(0x64);
		node->_86B4B0(6);
		SetParamWord(node, 0x28, word);
		word = common84Word(0x6c);
		node->_86B4B0(3);
		SetParamWord(node, 0x1c, word);
		word = common84Word(0x68);
		node->_86B4B0(7);
		SetParamWord(node, 0x2c, word);
		word = common84Word(0x8c);
		node->_86B4B0(8);
		SetParamWord(node, 0x30, word);
		word = common84Word(0x88);
		node->_86B4B0(9);
		SetParamWord(node, 0x34, word);
		Helper_7559B0(t);
		if (t && !t->HasSavedCallStack() && out)
			*out = 1;
	}

	// Purpose: disable-flag helper @0x62E140 (HUD_mission
	// Helper_62E140 copy): bail when target equals
	// CurrentScriptNode params[0x84], params[0x88] != 0, or target
	// null; else SetFlags((flags & 0xFFE) | 1) on the target node.
	// Callers set CurrentScriptNode = CommonScriptNode first.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	// Purpose: enable-flag helper @0x62E110 (character_combat_ctrl
	// Helper_62E110 copy): bail when Common params[0x88] set or
	// target null; else SetFlags(flags & 0xFFE) on the target.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	// Purpose: three-word property poll via the 0x869E80 thunk
	// (bird_aictrl PollVec3_869E80 precedent): zero-fill out3,
	// then GetEntityPropertyValue(node, propertyIndex, out3).
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, uint32_t* out3)
	{
		out3[0] = out3[1] = out3[2] = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out3);
	}

	// Purpose: AddScriptProperty (@0x869EA0) with port-side null
	// guards (camera_basic_ai AddProp869EA0 precedent).
	static void AddProp_869EA0(Node* node, int propertyIndex, const uint32_t* value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, value);
	}

	// Native 0x756090-0x7563C4 ret, int3 pad to 0x7563D0
	// (script-local helper called from Proc_75B6D0 and Proc_756FF0
	// with (thread, 0) and CurrentScriptNode preset to the frame
	// node). Purpose: accumulate the two realtime analog axes
	// from the frame node's aim/look control pairs and store
	// them into components 0/1 of property 2 on the frame node's
	// params[0x18] node. Axis pair 1 (controls params[0x50]/
	// params[0x40], pressure * pi * -0.2, negated when Cache
	// params[0x398] property 5 is nonzero) and pair 2 (params
	// [0x54]/[0x44], pressure * pi * 0.2 added or subtracted by
	// the same property-5 poll) accumulate into the first axis;
	// pair 3 (params[0x58]/[0x48], * pi * -0.25, property-6
	// negate) and pair 4 (params[0x5C]/[0x4C], * pi * 0.25,
	// property-6 sign) into the second. Bails to ret whenever
	// the thread gains a saved callstack after a pressure store.
	// The final property-2 stores poll the current vector and
	// replace one component at a time (0x869EA0).
	static void Helper_756090(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] helper 0x756090\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const ctrl = ParamNode(node, 0x10);
		auto down = [&](const int slot) -> bool {
			return ctrl && ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_Impl_925880(ControlIdAsNumber(node, slot));
		};
		auto pressure = [&](const int slot) -> float {
			return ctrl ? ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, slot)) : 0.0f;
		};
		auto saved = [&]() -> bool { return t && t->HasSavedCallStack(); };
		const float pi = 3.1415927410125732f;
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		float acc0 = 0.0f;
		{
			int slot = 0;
			bool have = false;
			if (down(0x50)) { slot = 0x50; have = true; }
			else if (down(0x40)) { slot = 0x40; have = true; }
			if (have)
			{
				acc0 = pressure(slot) * pi * -0.2f;
				if (saved())
					return;
			}
			uint32_t poll = 0;
			PollEntityProp(cache398, 5, poll);
			if (poll != 0)
				acc0 = -acc0;
		}
		{
			int slot = 0;
			bool have = false;
			if (down(0x54)) { slot = 0x54; have = true; }
			else if (down(0x44)) { slot = 0x44; have = true; }
			if (have)
			{
				uint32_t poll = 0;
				PollEntityProp(cache398, 5, poll);
				const float scaled = pressure(slot) * pi * 0.2f;
				acc0 = (poll != 0) ? (acc0 - scaled) : (acc0 + scaled);
				if (saved())
					return;
			}
		}
		float acc1 = 0.0f;
		{
			int slot = 0;
			bool have = false;
			if (down(0x58)) { slot = 0x58; have = true; }
			else if (down(0x48)) { slot = 0x48; have = true; }
			if (have)
			{
				acc1 = pressure(slot) * pi * -0.25f;
				if (saved())
					return;
			}
			uint32_t poll = 0;
			PollEntityProp(cache398, 6, poll);
			if (poll != 0)
				acc1 = -acc1;
		}
		{
			int slot = 0;
			bool have = false;
			if (down(0x5c)) { slot = 0x5c; have = true; }
			else if (down(0x4c)) { slot = 0x4c; have = true; }
			if (have)
			{
				uint32_t poll = 0;
				PollEntityProp(cache398, 6, poll);
				const float scaled = pressure(slot) * pi * 0.25f;
				acc1 = (poll != 0) ? (acc1 - scaled) : (acc1 + scaled);
				if (saved())
					return;
			}
		}
		Node* const target = ParamNode(node, 0x18);
		uint32_t vec[3] = { 0, 0, 0 };
		PollVec3_869E80(target, 2, vec);
		vec[0] = *reinterpret_cast<const uint32_t*>(&acc0);
		AddProp_869EA0(target, 2, vec);
		PollVec3_869E80(target, 2, vec);
		vec[1] = *reinterpret_cast<const uint32_t*>(&acc1);
		AddProp_869EA0(target, 2, vec);
	}

	// Native 0x7552C0 (field_60; thread handler for methods
	// 0x13B/0x13C/0x36B/0x3ED/0x3EE, AddLocal x1 null),
	// 0x7552C0-0x755320 ret, int3 pad to 0x755330; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state).
	// state 0: park (below). states 1/2: saved-callstack gate
	// index 2 (0x48E8F0); -1 -> pop tail (PopFromCallstack
	// 0x48E470, no stack-size decrement for the null local),
	// 1 -> plain ret, else park. state >2: pop tail.
	// Park @0x7552F0: state=1, clear SleepRealTime/set Sleeping
	// (the native GetSceneTime 0x48CD00 call on this path is on
	// the dead bit-25-tested branch and its result discarded;
	// MarkSleepingNoFrameWait precedent), deadline -1.
	// Purpose: the idle park for the realtime-input node
	// between input-binding fills (0x13B/0x13C/0x3ED) and
	// vibration queries (0x36B/0x3EE).
	static void Proc_7552C0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x7552C0\n");
		const int state = t->CurrentStackState();
		if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					t->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else if (state != 0)
		{
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x75D760 (local-only proc, installed by
	// State_75D7E0's StoreMethodInformation; AddLocal x3:
	// tNUMBER, tINTEGER, tTRUTH), 0x75D760-0x75D7D0 ret, int3
	// pad to 0x75D7E0; no jump table (cmp/dec chain).
	// state 0: AdjustStackSize(3) (0x48E6A0), then park.
	// states 1/2: gate 2; -1 -> pop tail (StackSize -= 3,
	// PopFromCallstack), 1 -> plain ret, else park.
	// state >2: pop tail. Park @0x75D7AE: state=1,
	// PushToCallStack(Proc_7563F0, 0, frame node,
	// GlobalScriptsArray[376]) (0x48E700) and ret -- i.e. this
	// one-shot proc hands the frame straight to the 7563F0
	// mode-switch thread after the 0x13B binding fill.
	static void Proc_75D760(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x75D760\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(3);
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_7563F0, 0, node, (void*)GlobalScriptsArray[376]);
	}

	// Native 0x7563F0 (thread handler for 13 methods,
	// AddLocal x1 tINTEGER), 0x7563F0-0x7564B4 ret, jump table
	// @0x7564C4 states 0..4 -> 75640B, 75643E x2, 756481 x2
	// (read from the table dwords); int3 pad to 0x7564E0.
	// state 0: AdjustStackSize(1), state=1, frame-wait park
	// ([thread+0x30] = (SceneTimeSynced ? TotalFrames :
	// NewFrameNumber) + 1). states 1/2: gate 2; else
	// Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8]=1, fall to the sleep tail. states 3/4:
	// gate 4; else sleep tail. Sleep tail @0x75649B: state=3,
	// SetSleepTime(-1.0f, false) (0x48F2E0). Pop tail
	// @0x7564B5 (state>4 or gate -1): StackSize -= 1,
	// PopFromCallstack. Purpose: the realtime-input mode
	// switch park -- while it sleeps, Cache254's params[0xA8]
	// flag (set here, cleared by the mode states) marks input
	// handling active for the installed sub-handler.
	static void Proc_7563F0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x7563F0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&]() {
			t->SetCurrentStackState(1);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto sleepTail = [&]() {
			t->SetCurrentStackState(3);
			t->SetSleepTime(-1.0f, false);
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(1);
			framePark();
			return;
		}
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
			{
				cache254->_86B4B0(0x25);
				SetParamWord(cache254, 0xa8, 1);
			}
			sleepTail();
			return;
		}
		// states 3/4
		if (!gate(4))
			return;
		sleepTail();
	}

	// Native 0x7553F0 (thread handler for method 0x3EF,
	// AddLocal x1 null), 0x7553F0-0x755520 ret, jump table
	// @0x75552C states 0..5 -> 755411, 75543A x2, 7554D7,
	// 75545B x2 (read from the table dwords); int3 pad to
	// 0x755550. edi = frame node params throughout.
	// Purpose: one input sub-handler (installed by State_756550,
	// the 0x3F2 mode switch): when the frame node's params[0xC8]
	// is set and either control params[0xAC] or params[0xBC] is
	// pressed on the params[0x10] ControlSetup node
	// (IsControlPressed_Impl 0x925370), and Cache254's
	// params[0x120] is clear, fire TriggerGlobalScript(0x3D9)
	// on the params[0xCC] node, then frame-park at state 4.
	// state 0: state=1, frame-wait (+1). states 1/2: gate 2.
	// state 3: gate 3 (entered at the post-trigger check
	// @0x7554D7). states 4/5: gate 5. Gate -1 -> pop tail
	// (PopFromCallstack, no decrement for the null local),
	// gate 1 -> plain ret. Common tail @0x7554F5: state=4,
	// frame-wait (+1) and ret.
	static void Proc_7553F0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x7553F0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				t->PopFromCallstack();
				return false;
			}
			return result != 1;
		};
		auto frameWait = [&](const int parkState) {
			t->SetCurrentStackState(parkState);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 5)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			frameWait(1);
			return;
		}
		auto gate3Tail = [&]() {
			if (gate(3))
				frameWait(4);
		};
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
		}
		else if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
		}
		else
		{
			// state 3 enters at the post-trigger gate-3 check
			// @0x7554D7.
			gate3Tail();
			return;
		}
		// Common block @0x755479 (states 1/2 and 4/5 fallthrough).
		if (ParamWord(node, 0xc8) != 0)
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
			{
				const float ac = ControlIdAsNumber(node, 0xac);
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ac);
				if (!pressed)
					pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xbc));
			}
			if (pressed && ParamWord(ParamNode(CacheScriptNode, 0x254), 0x120) == 0)
			{
				if (Node* const target = ParamNode(node, 0xcc))
					target->TriggerGlobalScript(0x3d9, nullptr);
				gate3Tail();
				return;
			}
		}
		frameWait(4);
	}

	// Native 0x755550 (thread handler for method 0x3EF,
	// AddLocal x1 null), 0x755550-0x75596D ret, jump table
	// @0x755970 states 0..15 -> 755575, 7555A3, 7555F9 x2,
	// 7556A5, 7556E2, 755735, 755769, 7557E9, 755831, 75588C,
	// 7558D8, 75561E x2, 755927 x2 (read from the table
	// dwords); int3 pad to 0x755980. ebx = frame node,
	// edi = its params, esi = thread. No AdjustStackSize
	// (null local); pop tail @0x755960 is PopFromCallstack
	// only, plain ret @0x755967.
	// Purpose: one input sub-handler (installed by State_756500,
	// the 0x3F0 mode switch): state 0 marks params[0xD4]=1 and
	// sends -31 to Cache params[0x258], then frame-parks at
	// state 2. When resumed and either control
	// params[0xB0]/params[0xBC] is pressed (IsControlPressed_Impl
	// on the params[0x10] node) with params[0xC8] set, it drives
	// the input chain (send -7 {1.0f} to Cache280; send -9 null
	// to Cache280; send -9 {0,0} to Cache254 params[0x40];
	// TriggerGlobalScript 0x2A6 on params[0xD0]; poll property
	// 0x6C2 on the frame node's parent then property 0x4C on
	// the result and send -9 {poll,0} to Cache260
	// params[0x14]; send -10 null there; poll property 5 on
	// Cache264 params[0x10] and TriggerGlobalScript 0x28D on
	// the result; send -17 {frameNode,0} to Cache254), with a
	// saved-callstack gate (gate index = the state) between
	// every step. Neither control pressed (or params[0xC8]==0)
	// skips to the state-12 frame park @0x7558F2; states 12/13
	// re-enter at gate 13 into the poll block, states 14/15 at
	// gate 15 into the sleep tail @0x755941 (state=14,
	// SetSleepTime(-1.0f,false)). Buffers the native leaves
	// partially unwritten are modelled zero-filled, per the
	// master_control_load_ctrl send-buffer precedent.
	static void Proc_755550(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x755550\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				t->PopFromCallstack();
				return false;
			}
			return result != 1;
		};
		auto framePark12 = [&]() {
			t->SetCurrentStackState(12);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 15)
		{
			t->PopFromCallstack();
			return;
		}
		switch (state)
		{
		case 0: goto block755575;
		case 1: goto blockGate1;
		case 2:
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12:
		case 13: goto blockGate13;
		case 14:
		case 15: goto blockGate15;
		}
	block755575:
		if (node)
			node->_86B4B0(0x31);
		SetParamWord(node, 0xd4, 1);
		SendScript(ParamNode(CacheScriptNode, 0x258), -31, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		t->SetCurrentStackState(2);
		t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	blockGate3:
		if (!gate(3))
			return;
	blockPoll:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
			{
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xb0));
				if (!pressed)
					pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xbc));
			}
			if (!pressed || ParamWord(node, 0xc8) == 0)
			{
				framePark12();
				return;
			}
		}
		{
			uint32_t buf[1] = { 0x3f800000u };
			SendScript(ParamNode(CacheScriptNode, 0x280), -7, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x280), -9, nullptr);
	blockGate5:
		if (!gate(5))
			return;
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -9, buf);
		}
	blockGate6:
		if (!gate(6))
			return;
		if (Node* const target = ParamNode(node, 0xd0))
			target->TriggerGlobalScript(0x2a6, nullptr);
	blockGate7:
		if (!gate(7))
			return;
		{
			uint32_t outWord = 0;
			Node* const parent = (node && IsRegisteredNode(node->m_Parent)) ? node->m_Parent : nullptr;
			if (parent && parent->m_ScriptEntity)
				parent->GetScriptEntityPropertyValue(0x6c2, (uint8_t*)&outWord);
			Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)outWord) ? (Node*)(uintptr_t)outWord : nullptr;
			uint32_t word = 0;
			PollEntityProp(pollNode, 0x4c, word);
			uint32_t buf[2] = { word, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
		}
	blockGate8:
		if (!gate(8))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -10, nullptr);
	blockGate9:
		if (!gate(9))
			return;
		{
			uint32_t word = 0;
			PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 5, word);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)word) ? (Node*)(uintptr_t)word : nullptr;
			if (target)
				target->TriggerGlobalScript(0x28d, nullptr);
		}
	blockGate10:
		if (!gate(10))
			return;
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x254), -17, buf);
		}
	blockGate11:
		if (!gate(11))
			return;
		framePark12();
		return;
	blockGate13:
		if (!gate(13))
			return;
		goto blockPoll;
	blockGate15:
		if (!gate(15))
			return;
		t->SetCurrentStackState(14);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x758350 (thread handler for methods 0x3EF/0x3F2,
	// AddLocal x1 tEntity) and 0x758890 (methods 0x3EF/0x3F2,
	// AddLocal x1 tEntity) share one body shape (objdump-verified
	// instruction-for-instruction except as noted): state 0
	// polls property 0x12 on the frame node's parent
	// (node+0x40) into local0, markers 0x32, sets
	// params[0xD8]=1 and frame-parks at state 1. The common
	// block polls IsDisabled (@0x88C8D0) on Cache params[0x314];
	// while disabled it checks the menu controls params
	// [0x70]/[0x80] and [0x74]/[0x84] (IsControlDown_Impl
	// 0x925880, else GetControlPressure_Impl 0x925410 > 0.3f
	// @0x9B74EC) and pressed controls params[0x90]/[0x94]/
	// [0x98] (IsControlPressed_Impl 0x925370) on the params
	// [0x10] ControlSetup node, firing TriggerGlobalScript
	// 0x3C2 on the local0 node with {control word} after each
	// hit (gates 5..9). The 758350 body additionally checks
	// params[0xA4] (gate 10) and parks at state 11 (re-entry
	// gate 12); the 758890 body parks at state 10 (re-entry
	// gate 11). Not-disabled parks at state 3. Pop tail
	// decrements the single local. Purpose: menu-input
	// sub-handlers installed by the 0x3A1/0x3A4 mode switches
	// (75D820/75D880) that forward menu control presses to the
	// parent-polled entity as script 0x3C2.
	static void Proc_MenuPollCore(ScriptThread* t, const int parkState, const int reentryGate, const bool hasMenuDelete)
	{
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto ctrlNode = [&]() -> Node* { return ParamNode(node, 0x10); };
		auto fireTrigger = [&](const int slot) {
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0))
				? (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0) : nullptr;
			uint32_t buf[1] = { ParamWord(node, slot) };
			if (target)
				target->TriggerGlobalScript(0x3c2, buf);
		};
		if (state < 0 || state > (hasMenuDelete ? 12 : 11))
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1:
		case 2: goto blockGate2;
		case 3:
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10:
			if (hasMenuDelete)
				goto blockGate10;
			goto blockReentry;
		case 11:
		case 12: goto blockReentry;
		}
	blockInit:
		t->AdjustStackSize(1);
		{
			uint32_t out = 0;
			PollEntityProp(node ? node->m_Parent : nullptr, 0x12, out);
			t->CurrentLocalSlot(0) = (int)out;
		}
		if (node)
			node->_86B4B0(0x32);
		SetParamWord(node, 0xd8, 1);
		framePark(1);
		return;
	blockGate2:
		if (!gate(2))
			return;
		goto blockCommon;
	blockGate4:
		if (!gate(4))
			return;
		goto blockCommon;
	blockReentry:
		if (!gate(reentryGate))
			return;
		goto blockCommon;
	blockGate5:
		if (!gate(5))
			return;
		goto blockCheck74;
	blockGate6:
		if (!gate(6))
			return;
		goto blockCheck90;
	blockGate7:
		if (!gate(7))
			return;
		goto blockCheck94;
	blockGate8:
		if (!gate(8))
			return;
		goto blockCheck98;
	blockGate9:
		if (!gate(9))
			return;
		goto blockCheckA4;
	blockGate10:
		if (!gate(10))
			return;
		goto blockPark;
	blockCommon:
		{
			uint32_t disabled = 0;
			if (Node* const n314 = ParamNode(CacheScriptNode, 0x314))
				n314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			if (disabled == 0)
			{
				framePark(3);
				return;
			}
		}
		{
			bool fire = false;
			if (Node* const ctrl = ctrlNode())
			{
				fire = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x70));
				if (!fire)
					fire = ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x80)) > 0.3f;
			}
			if (fire)
			{
				fireTrigger(0x70);
				if (!gate(5))
					return;
			}
		}
	blockCheck74:
		{
			bool fire = false;
			if (Node* const ctrl = ctrlNode())
			{
				fire = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x74));
				if (!fire)
					fire = ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x84)) > 0.3f;
			}
			if (fire)
			{
				fireTrigger(0x74);
				if (!gate(6))
					return;
			}
		}
	blockCheck90:
		{
			bool pressed = false;
			if (Node* const ctrl = ctrlNode())
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x90));
			if (pressed)
			{
				fireTrigger(0x90);
				if (!gate(7))
					return;
			}
		}
	blockCheck94:
		{
			bool pressed = false;
			if (Node* const ctrl = ctrlNode())
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x94));
			if (pressed)
			{
				fireTrigger(0x94);
				if (!gate(8))
					return;
			}
		}
	blockCheck98:
		{
			bool pressed = false;
			if (Node* const ctrl = ctrlNode())
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x98));
			if (pressed)
			{
				fireTrigger(0x98);
				if (!gate(9))
					return;
			}
		}
	blockCheckA4:
		if (hasMenuDelete)
		{
			bool pressed = false;
			if (Node* const ctrl = ctrlNode())
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xa4));
			if (pressed)
			{
				fireTrigger(0xa4);
				if (!gate(10))
					return;
			}
		}
	blockPark:
		framePark(parkState);
	}

	// Native 0x758350 (thread handler for methods 0x3EF/0x3F2,
	// AddLocal x1 tEntity), 0x758350-0x758730 ret, jump table
	// @0x758740 states 0..12. Purpose: see Proc_MenuPollCore;
	// this is the variant with the extra params[0xA4] check,
	// parking at state 11.
	static void Proc_758350(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x758350\n");
		Proc_MenuPollCore(t, 11, 12, true);
	}

	// Native 0x758890 (thread handler for methods 0x3EF/0x3F2,
	// AddLocal x1 tEntity), 0x758890-0x758C0F ret, jump table
	// @0x758C20 states 0..11. Purpose: see Proc_MenuPollCore;
	// this is the variant without the params[0xA4] check,
	// parking at state 10.
	static void Proc_758890(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x758890\n");
		Proc_MenuPollCore(t, 10, 11, false);
	}

	// Native 0x75B6D0 (thread handler for method 0x3EF,
	// AddLocal x1 tTRUTH), 0x75B6D0-0x75BB41 ret, jump table
	// @0x75BB54 states 0..16 -> 75B703, 75B745, 75B7AF, 75B801,
	// 75B832, 75B865, 75B8BD x2, 75B916, 75B990, 75B9DB,
	// 75BA20, 75BA75, 75BACB, 75BAF1, 75B8E3 x2. Purpose: the
	// aim sub-handler (installed by State_75D940, the 0x3F3
	// mode switch): state 0 clears local0, triggers 0x3E4 on
	// Cache264 params[0x10], AddScriptProperty(0,{1}) on
	// params[0x18], triggers 0x399 on the Cache264-0x10
	// property-4 poll result, 0x260 on Cache264 params[0x44]
	// and 0x39C on params[0x18], then runs Helper_756090 and
	// sleeps (state 6). Re-entry runs Helper_756090 again;
	// once local0 is clear and the scene m_TimeMultiplier
	// (+0x114) is 0.0f it fires scene TriggerScript
	// (0x45,0x4A,{1}) and sets local0. change_down/change_up
	// presses (params[0x60]/[0x64]) send -21/-22 to
	// params[0x30]; a released params[0x6C] sends -2 to
	// params[0x1C], or (when params[0x24] params[0x6C]==0x2B)
	// triggers 0x267 on Cache254 params[0x2C] params[0x168]
	// and sends -33 to params[0x24]. Parks at state 15.
	static void Proc_75B6D0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x75B6D0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		if (state < 0 || state > 16)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6:
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		case 13: goto blockGate13;
		case 14: goto blockGate14;
		case 15:
		case 16: goto blockGate16;
		}
	blockInit:
		t->AdjustStackSize(1);
		t->CurrentLocalSlot(0) = 0;
		{
			uint32_t buf[1] = { ParamWord(cache264, 0x10) };
			if (Node* const target = ParamNode(cache264, 0x10))
				target->TriggerGlobalScript(0x3e4, buf);
		}
	blockGate1:
		if (!gate(1))
			return;
		{
			uint32_t buf[1] = { 1 };
			AddProp_869EA0(ParamNode(node, 0x18), 0, buf);
		}
		{
			uint32_t out = 0;
			PollEntityProp(ParamNode(cache264, 0x10), 4, out);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)out) ? (Node*)(uintptr_t)out : nullptr;
			if (target)
				target->TriggerGlobalScript(0x399, nullptr);
		}
	blockGate2:
		if (!gate(2))
			return;
		{
			uint32_t buf[2] = { ParamWord(cache264, 0x44), 0 };
			if (Node* const target = ParamNode(cache264, 0x44))
				target->TriggerGlobalScript(0x260, buf);
		}
	blockGate3:
		if (!gate(3))
			return;
		if (Node* const target = ParamNode(node, 0x18))
			target->TriggerGlobalScript(0x39c, nullptr);
	blockGate4:
		if (!gate(4))
			return;
	blockHelper1:
		ScriptThread::CurrentScriptNode = node;
		Helper_756090(t, nullptr);
	blockGate5:
		if (!gate(5))
			return;
		framePark(6);
		return;
	blockGate7:
		if (!gate(7))
			return;
		goto blockHelper2;
	blockGate16:
		if (!gate(16))
			return;
	blockHelper2:
		ScriptThread::CurrentScriptNode = node;
		Helper_756090(t, nullptr);
	blockGate8:
		if (!gate(8))
			return;
	blockSceneCheck:
		{
			bool fire = false;
			if (t->CurrentLocalSlot(0) == 0)
			{
				if (Node* const scene = SceneNode(node))
					fire = ((Scene*)scene)->m_TimeMultiplier == 0.0f;
			}
			if (!fire)
				goto blockCheck60;
			uint32_t buf[1] = { 1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
	blockGate9:
		if (!gate(9))
			return;
		t->CurrentLocalSlot(0) = 1;
	blockCheck60:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x60));
			if (!pressed)
				goto blockCheck64;
			SendScript(ParamNode(node, 0x30), -21, nullptr);
		}
	blockGate10:
		if (!gate(10))
			return;
	blockCheck64:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x64));
			if (!pressed)
				goto blockCheck6C;
			SendScript(ParamNode(node, 0x30), -22, nullptr);
		}
	blockGate11:
		if (!gate(11))
			return;
	blockCheck6C:
		{
			bool released = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
				released = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x6c));
			if (!released)
			{
				framePark(15);
				return;
			}
			if (ParamWord(ParamNode(node, 0x24), 0x6c) != 0x2b)
			{
				SendScript(ParamNode(node, 0x1c), -2, nullptr);
				goto blockGate12;
			}
			Node* const c254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
			uint32_t buf[1] = { ParamWord(c254_2c, 0x168) };
			if (Node* const target = ParamNode(c254_2c, 0x168))
				target->TriggerGlobalScript(0x267, buf);
		}
	blockGate13:
		if (!gate(13))
			return;
		SendScript(ParamNode(node, 0x24), -33, nullptr);
	blockGate14:
		if (!gate(14))
			return;
		framePark(15);
		return;
	blockGate12:
		if (!gate(12))
			return;
		framePark(15);
	}

	// Native 0x756640 (thread handler for method 0x3EF,
	// AddLocal x2: tNUMBER local0, tTRUTH local1),
	// 0x756640-0x756B4B ret, jump table @0x756B60 states 0..15
	// -> 756673, 75669B, 7566DB, 756714, 756769, 7567BD,
	// 7567FF x2, 756B4B x2 (pop tail), 7569A4, 7569E5,
	// 756A65, 756AD0, 75684D x2. Purpose: the tutorial-skip
	// sub-handler (installed by State_75DA00, the 0x3D1 mode
	// switch): state 0 fires scene TriggerScript
	// (0x46,0x4B,{1}), sends -50 to Cache254 params[0x3C] and
	// -5 to Cache264, disables Cache264 params[0x14] and
	// enables params[0x48] (62E140/62E110 under Common), then
	// sleeps 0.2s real-time at state 6. On wake it polls
	// Cache264 params[0x48] property 0x10 into local0; while
	// tutorial_skip (params[0xB4]) is pressed it computes
	// local1 = any of Cache254 params[0x2C] controls
	// params[0x64] (IsControlDown_Impl) / [0x68]/[0x5C]/[0x60]
	// (610000 wrapper) down, and sends -15 to Cache254 when
	// none are down. When Cache314 is not disabled it
	// disables it (62E140 under Common). local0 -=
	// Scene::TimePassed; while positive it frame-parks at
	// state 14, otherwise it triggers 0x3D2 on Cache264
	// params[0x48] and re-polls property 0x10 into local0.
	// Pop tail decrements both locals.
	static void Proc_756640(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x756640\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		if (state < 0 || state > 15)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6:
		case 7: goto blockGate7;
		case 8:
		case 9:
			popTail();
			return;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		case 13: goto blockGate13;
		case 14:
		case 15: goto blockGate15;
		}
	blockInit:
		t->AdjustStackSize(2);
		{
			uint32_t buf[1] = { 1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
	blockGate1:
		if (!gate(1))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -50, nullptr);
	blockGate2:
		if (!gate(2))
			return;
		SendScript(cache264, -5, nullptr);
	blockGate3:
		if (!gate(3))
			return;
		{
			int slot = (int)ParamWord(cache264, 0x14);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate4:
		if (!gate(4))
			return;
		{
			int slot = (int)ParamWord(cache264, 0x48);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	blockGate5:
		if (!gate(5))
			return;
		t->SetCurrentStackState(6);
		t->SetSleepTime(0.2f, true);
		return;
	blockGate7:
		if (!gate(7))
			return;
		goto blockPoll10;
	blockGate15:
		if (!gate(15))
			return;
	blockPoll10:
		{
			uint32_t out = 0;
			PollEntityProp(ParamNode(cache264, 0x48), 0x10, out);
			t->CurrentLocalSlot(0) = (int)out;
		}
	blockCheckB4:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xb4));
			if (!pressed)
				goto blockCheckDisabled;
			Node* const c254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
			Node* const ctrl = ParamNode(node, 0x10);
			bool any = false;
			if (ctrl && c254_2c)
				any = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_Impl_925880(ParamFloat(c254_2c, 0x64));
			if (!any && ctrl && c254_2c)
			{
				int buf[2] = { 0, (int)ParamWord(c254_2c, 0x68) };
				((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_610000(buf);
				any = buf[0] != 0;
			}
			if (!any && ctrl && c254_2c)
			{
				int buf[2] = { 0, (int)ParamWord(c254_2c, 0x5c) };
				((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_610000(buf);
				any = buf[0] != 0;
			}
			if (!any && ctrl && c254_2c)
			{
				int buf[2] = { 0, (int)ParamWord(c254_2c, 0x60) };
				((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_610000(buf);
				any = buf[0] != 0;
			}
			t->CurrentLocalSlot(1) = any ? 1 : 0;
		}
	blockGate10:
		if (!gate(10))
			return;
	blockCheckLocal:
		if (t->CurrentLocalSlot(1) != 0)
			goto blockCheckDisabled;
		SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
	blockGate11:
		if (!gate(11))
			return;
	blockCheckDisabled:
		{
			uint32_t disabled = 0;
			if (Node* const n314 = ParamNode(CacheScriptNode, 0x314))
				n314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			if (disabled != 0)
				goto blockFloatOp;
			int slot = (int)ParamWord(CacheScriptNode, 0x314);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate12:
		if (!gate(12))
			return;
	blockFloatOp:
		{
			float& local0 = *reinterpret_cast<float*>(&t->CurrentLocalSlot(0));
			const float f = local0 - Scene::TimePassed;
			local0 = f;
			if (!(f <= 0.0f))
			{
				framePark(14);
				return;
			}
		}
		if (Node* const target = ParamNode(cache264, 0x48))
			target->TriggerGlobalScript(0x3d2, nullptr);
	blockGate13:
		if (!gate(13))
			return;
		{
			uint32_t out = 0;
			PollEntityProp(ParamNode(cache264, 0x48), 0x10, out);
			t->CurrentLocalSlot(0) = (int)out;
		}
		framePark(14);
	}

	// Native 0x755330 (method id 0x13C, thread Proc_7552C0),
	// 0x755330-0x755387 ret, int3 pad to 0x755390: pair =
	// {uninit, params[0xCC]}; CurrentScriptNode =
	// CommonScriptNode ([0xA3B590]); ClearNodePairIfTaggedForUnload
	// (0x629490) on the pair (pair[0] = the params[0xCC] node, or
	// null when it is tagged for unload); node _86B4B0(0x2F);
	// params[0xCC] = pair[0]; DecreaseStateMessageCount tail on
	// the thread. Purpose: prune a stale (tagged-for-unload)
	// input target node from this node's params[0xCC] slot when
	// the binding state is refreshed.
	static void State_755330(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x755330\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = { 0, ParamWord(node, 0xcc) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, pair[0]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x755390 (method id 0x3EE, thread Proc_7552C0),
	// 0x755390-0x7553B1 (tail jmp), int3 pad to 0x7553C0:
	// args[0] (float out) = GetVibration_Impl (0x924F80) on the
	// CurrentScriptNode params[0x10] node with controller =
	// args[1]; DecreaseStateMessageCount tail jmp. Purpose:
	// report the current vibration force of one controller to
	// the caller through the args buffer.
	static void State_755390(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x755390\n");
		if (args)
		{
			uint32_t* const buf = (uint32_t*)args;
			if (Node* const ctrl = ParamNode(ScriptThread::CurrentScriptNode, 0x10))
			{
				const float v = ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetVibration_Impl_924F80((int)buf[1]);
				buf[0] = *reinterpret_cast<const uint32_t*>(&v);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7553C0 (method id 0x36B, thread Proc_7552C0),
	// 0x7553C0-0x7553EB (tail jmp), int3 pad to 0x7553F0:
	// SetVibration_Impl (0x924F40) on the CurrentScriptNode
	// params[0x10] node with controller = args[0], force =
	// float bits args[1]; DecreaseStateMessageCount tail jmp.
	// Purpose: set one controller's vibration force from the
	// caller-supplied args.
	static void State_7553C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7553C0\n");
		if (args)
		{
			const uint32_t* const buf = (const uint32_t*)args;
			if (Node* const ctrl = ParamNode(ScriptThread::CurrentScriptNode, 0x10))
				((master_control_realtime_input_ctrl*)(void*)ctrl)->SetVibration_Impl_924F40(
					(int)buf[0], *reinterpret_cast<const float*>(&buf[1]));
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D7E0 (method id 0x13B, thread Proc_7552C0),
	// 0x75D7E0-0x75D81E ret, int3 pad to 0x75D820: calls
	// Helper_755F10(thread, &slot) (the input-param seed +
	// binding fill; slot is scratch and never tested), then
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper
	// (Proc_7552C0, 0, Proc_75D760, CurrentScriptNode,
	// GlobalScriptsArray[376]) and DecreaseStateMessageCount.
	// Purpose: (re)initialise the realtime-input bindings and
	// install the one-shot 75D760 proc, which hands the frame
	// to the 7563F0 mode-switch thread.
	static void State_75D7E0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D7E0\n");
		uint32_t out = 0;
		Helper_755F10(t, &out);
		t->StoreMethodInformation(&Proc_7552C0, 0, &Proc_75D760,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7563D0 (method id 0x3ED, thread Proc_7552C0),
	// 0x7563D0-0x7563E3 (tail jmp), int3 pad to 0x7563F0:
	// Helper_7559B0(thread, 0) (the control-name->id binding
	// fill on the current node), then DecreaseStateMessageCount
	// tail jmp. Purpose: refresh the control bindings without
	// reseeding the shared input params (cf. State_75D7E0).
	static void State_7563D0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7563D0\n");
		Helper_7559B0(t);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7564E0 (method id 0x3EF, thread Proc_7563F0),
	// 0x7564E0-0x7564F6 (tail jmp), int3 pad to 0x756500:
	// local0 = 0 (written through the flat stack at
	// [thread+8]+CurrentLocalOffset), DecreaseStateMessageCount
	// tail jmp. Purpose: clear the mode-switch thread's
	// integer local when the 0x3EF mode poll is re-entered.
	static void State_7564E0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7564E0\n");
		t->CurrentLocalSlot(0) = 0;
		t->DecreaseStateMessageCount();
	}

	// Native 0x756500 (method id 0x3F0, thread Proc_7563F0),
	// 0x756500-0x756541 (tail jmp), int3 pad to 0x756550:
	// node _86B4B0(0x30); params[0xD0] = args[0]; then
	// StoreMethodInformation via the 0x48CDF0 phase-(-1)
	// wrapper (Proc_7563F0, -1, Proc_755550, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: select the 755550 input sub-handler,
	// handing it the caller's target node word in
	// params[0xD0] (its TriggerGlobalScript 0x2A6 target).
	static void State_756500(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x756500\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x30);
		SetParamWord(node, 0xd0, ArgWord(args));
		t->StoreMethodInformation(&Proc_7563F0, -1, &Proc_755550,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x756550 (method id 0x3F2, thread Proc_7563F0),
	// 0x756550-0x756591 (tail jmp), int3 pad to 0x7565A0:
	// node _86B4B0(0x2F); params[0xCC] = args[0]; then
	// StoreMethodInformation via the 0x48CDF0 phase-(-1)
	// wrapper (Proc_7563F0, -1, Proc_7553F0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: select the 7553F0 input sub-handler,
	// handing it the caller's target node word in
	// params[0xCC] (its TriggerGlobalScript 0x3D9 target).
	static void State_756550(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x756550\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, ArgWord(args));
		t->StoreMethodInformation(&Proc_7563F0, -1, &Proc_7553F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7565A0 (method id 0x3F6, thread Proc_7563F0),
	// 0x7565A0-0x7565E1 (tail jmp), int3 pad to 0x7565F0:
	// Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8] = 0; send -23 (0x869E60) to the Cache254
	// node with null args; DecreaseStateMessageCount tail jmp.
	// Purpose: clear the input-active flag the 7563F0 park sets
	// and notify the Cache254 handler that realtime input
	// mode has been exited.
	static void State_7565A0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7565A0\n");
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (cache254)
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
		}
		SendScript(cache254, -23, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7565F0 (method id 0x3F7, thread Proc_7563F0),
	// 0x7565F0-0x75662E (tail jmp), int3 pad to 0x756640:
	// Cache264 params[0x264] node _86B4B0(0x12), its
	// params[0x50] = 7; send -13 (0x869E60) to the Cache254
	// node with null args; DecreaseStateMessageCount tail jmp.
	// Purpose: set the Cache264 input-mode slot to 7 and notify
	// the Cache254 handler (-13) of the mode change.
	static void State_7565F0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7565F0\n");
		if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
		{
			cache264->_86B4B0(0x12);
			SetParamWord(cache264, 0x50, 7);
		}
		SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D5F0 (method id 0x3EF, thread Proc_755550),
	// 0x75D5F0-0x75D757 ret, int3 pad to 0x75D760. Purpose:
	// teardown of the 755550 input sub-handler: clear
	// params[0xCC], send -7 {1} to Cache264, fire
	// TriggerGlobalScript 0x293 on Cache params[0x2F8] and
	// [0x2FC], clear params[0xD4], send -30 null to
	// Cache258, scene TriggerScript(0x47,0x4C,null) and
	// (0x45,0x4A,{0}), send -16 {4.0f} to Cache254 -- bailing
	// to the Decrease tail whenever the thread gains a saved
	// callstack -- then StoreMethodInformation via 0x48CDF0
	// (Proc_755550, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread, and DecreaseStateMessageCount.
	static void State_75D5F0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D5F0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto saved = [&]() -> bool { return t->HasSavedCallStack(); };
		auto bail = [&]() -> bool {
			if (!saved())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, 0);
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2f8))
			target->TriggerGlobalScript(0x293, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2fc))
			target->TriggerGlobalScript(0x293, nullptr);
		if (bail())
			return;
		if (node)
			node->_86B4B0(0x31);
		SetParamWord(node, 0xd4, 0);
		SendScript(ParamNode(CacheScriptNode, 0x258), -30, nullptr);
		if (bail())
			return;
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (bail())
			return;
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { 0x40800000u };
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, buf);
		}
		if (bail())
			return;
		t->StoreMethodInformation(&Proc_755550, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x759D00 (method id 0x3EF, thread Proc_7553F0),
	// 0x759D00-0x759DB4 (tail jmp), int3 pad to 0x759DC0.
	// Purpose: teardown of the 7553F0 input sub-handler:
	// marker 0x2F, params[0xCC]=0, scene
	// TriggerScript(0x47,0x4C,null), scene
	// TriggerScript(0x45,0x4A,{0}), send -16 {4.0f} to
	// Cache254 (bailing to the Decrease tail on a gained saved
	// callstack after each), then StoreMethodInformation via
	// 0x48CDF0 (Proc_7553F0, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread; DecreaseStateMessageCount tail jmp. Both native
	// TriggerScript sends re-fetch the scene via GetScene
	// (0x88C570); modelled by the two SceneNode calls.
	static void State_759D00(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x759D00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, 0);
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0x40800000u };
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		t->StoreMethodInformation(&Proc_7553F0, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x756BA0 (method id 0x3EF, thread Proc_756640),
	// 0x756BA0-0x756FDC ret. Purpose: teardown of the 756640
	// tutorial-skip sub-handler: scene TriggerScript
	// (0x46,0x4B,{0}), send -7 {Cache264node,1} to Cache264,
	// enable Cache264 params[0x14] (62E110 under Common), send
	// -45 null to Cache254 params[0x3C], then disable (62E140
	// under Common) the property 0/2/3/4/5/6/7/8/9/0xA/0xB poll
	// results on Cache264 params[0x48] -- bailing to the
	// Decrease tail on a gained saved callstack after each --
	// then StoreMethodInformation via 0x48CDF0 (Proc_756640,
	// -1, Proc_7563F0, node, GlobalScriptsArray[376])
	// restoring the mode-switch thread.
	static void State_756BA0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x756BA0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() -> bool {
			if (!t->HasSavedCallStack())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
			uint32_t buf[2] = { (uint32_t)(uintptr_t)cache264, 1 };
			SendScript(cache264, -7, buf);
		}
		if (bail())
			return;
		{
			int slot = (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x14);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		if (bail())
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (bail())
			return;
		Node* const target48 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48);
		static const uint32_t props[] = { 0, 2, 3, 4, 5, 6, 7, 8, 9, 0xa, 0xb };
		for (const uint32_t prop : props)
		{
			uint32_t out = 0;
			PollEntityProp(target48, prop, out);
			int slot = (int)out;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (bail())
				return;
		}
		t->StoreMethodInformation(&Proc_756640, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x758780 (method id 0x3F2, thread Proc_758350),
	// 0x758780-0x7587C1 (tail jmp), int3 pad to 0x7587D0:
	// node _86B4B0(0x2F); params[0xCC] = args[0]; then
	// StoreMethodInformation via the 0x48CDF0 phase-(-1)
	// wrapper (Proc_758350, -1, Proc_7553F0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: hand the 758350 menu-poll thread
	// over to the 7553F0 cutscene-skip sub-handler, giving
	// it the caller's target node word in params[0xCC].
	static void State_758780(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x758780\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, ArgWord(args));
		t->StoreMethodInformation(&Proc_758350, -1, &Proc_7553F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Purpose: shared teardown body of the 758350/758890
	// menu-poll sub-handlers (native 0x7587D0 / 0x758C50,
	// method 0x3EF on each thread): marker 0x32,
	// params[0xD8]=0, scene TriggerScript(0x47,0x4C,null),
	// scene TriggerScript(0x45,0x4A,{0}), send -16 {4.0f} to
	// Cache254 (bailing to the Decrease tail on a gained
	// saved callstack after each), then
	// StoreMethodInformation via 0x48CDF0 (oldThread, -1,
	// Proc_7563F0, node, GlobalScriptsArray[376]) restoring
	// the mode-switch thread.
	static void Teardown_MenuPoll(ScriptThread* t, void (*oldThread)(ScriptThread*))
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x32);
		SetParamWord(node, 0xd8, 0);
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0x40800000u };
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		t->StoreMethodInformation(oldThread, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7587D0 (method id 0x3EF, thread Proc_758350),
	// 0x7587D0-0x75887F (tail jmp), int3 pad to 0x758890.
	// Purpose: teardown of the 758350 menu-poll sub-handler
	// (see Teardown_MenuPoll).
	static void State_7587D0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7587D0\n");
		Teardown_MenuPoll(t, &Proc_758350);
	}

	// Native 0x758C50 (method id 0x3EF, thread Proc_758890),
	// 0x758C50-0x758CFF (tail jmp), int3 pad to 0x758D10.
	// Purpose: teardown of the 758890 menu-poll sub-handler
	// (see Teardown_MenuPoll).
	static void State_758C50(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x758C50\n");
		Teardown_MenuPoll(t, &Proc_758890);
	}

	// Native 0x758D10 (method id 0x3F2, thread Proc_758890),
	// 0x758D10-0x758D51 (tail jmp), int3 pad to 0x758D60:
	// node _86B4B0(0x2F); params[0xCC] = args[0]; then
	// StoreMethodInformation via the 0x48CDF0 phase-(-1)
	// wrapper (Proc_758890, -1, Proc_7553F0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: hand the 758890 menu-poll thread
	// over to the 7553F0 cutscene-skip sub-handler (cf.
	// State_758780).
	static void State_758D10(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x758D10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, ArgWord(args));
		t->StoreMethodInformation(&Proc_758890, -1, &Proc_7553F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75BBA0 (method id 0x3EF, thread Proc_75B6D0),
	// 0x75BBA0-0x75BCF4 ret, int3 pad to 0x75BD00. Purpose:
	// teardown of the 75B6D0 aim sub-handler: trigger 0x3E2
	// on the Cache264 params[0x10] property-3 poll result,
	// trigger 0x260 {word,0} on Cache264 params[0x44],
	// trigger 0x3D3 {word} on Cache264 params[0x24], and
	// (when Cache254 params[0x2C] params[0x3C] != 0) trigger
	// 0x3E3 on the Cache264 params[0x10] property-4 poll
	// result, then scene TriggerScript(0x45,0x4A,{0}) --
	// bailing to the Decrease tail on a gained saved
	// callstack after each -- then StoreMethodInformation
	// via 0x48CDF0 (Proc_75B6D0, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread.
	static void State_75BBA0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75BBA0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() -> bool {
			if (!t->HasSavedCallStack())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		{
			uint32_t out = 0;
			PollEntityProp(ParamNode(cache264, 0x10), 3, out);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)out) ? (Node*)(uintptr_t)out : nullptr;
			if (target)
				target->TriggerGlobalScript(0x3e2, nullptr);
		}
		if (bail())
			return;
		{
			uint32_t buf[2] = { ParamWord(cache264, 0x44), 0 };
			if (Node* const target = ParamNode(cache264, 0x44))
				target->TriggerGlobalScript(0x260, buf);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { ParamWord(cache264, 0x24) };
			if (Node* const target = ParamNode(cache264, 0x24))
				target->TriggerGlobalScript(0x3d3, buf);
		}
		if (bail())
			return;
		if (ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x3c) != 0)
		{
			uint32_t out = 0;
			PollEntityProp(ParamNode(cache264, 0x10), 4, out);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)out) ? (Node*)(uintptr_t)out : nullptr;
			if (target)
				target->TriggerGlobalScript(0x3e3, nullptr);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (bail())
			return;
		t->StoreMethodInformation(&Proc_75B6D0, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Purpose: shared body of the 7563F0 mode-switch states
	// that install an input sub-handler (native 0x75D820,
	// 0x75D880, 0x75D8E0, 0x75D940, 0x75D9A0, 0x75DA00,
	// 0x75DA60): Cache254 params[0x254] node _86B4B0(0x25),
	// its params[0xA8] = 0 (clearing the input-active flag
	// the 7563F0 park sets), then StoreMethodInformation
	// via the 0x48CDF0 phase-(-1) wrapper (Proc_7563F0, -1,
	// newThread, CurrentScriptNode,
	// GlobalScriptsArray[376]) and DecreaseStateMessageCount.
	static void InstallMode_7563F0(ScriptThread* t, void (*newThread)(ScriptThread*))
	{
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
		}
		t->StoreMethodInformation(&Proc_7563F0, -1, newThread,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D820 (method id 0x3A1, thread Proc_7563F0),
	// 0x75D820-0x75D86C (tail jmp), int3 pad to 0x75D880.
	// Purpose: select the 758350 menu-poll sub-handler
	// (see InstallMode_7563F0).
	static void State_75D820(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D820\n");
		InstallMode_7563F0(t, &Proc_758350);
	}

	// Native 0x75D880 (method id 0x3A4, thread Proc_7563F0),
	// 0x75D880-0x75D8CC (tail jmp), int3 pad to 0x75D8E0.
	// Purpose: select the 758890 menu-poll sub-handler
	// (see InstallMode_7563F0).
	static void State_75D880(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D880\n");
		InstallMode_7563F0(t, &Proc_758890);
	}

	// Native 0x75D940 (method id 0x3F3, thread Proc_7563F0),
	// 0x75D940-0x75D98C (tail jmp), int3 pad to 0x75D9A0.
	// Purpose: select the 75B6D0 aim sub-handler (see
	// InstallMode_7563F0).
	static void State_75D940(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D940\n");
		InstallMode_7563F0(t, &Proc_75B6D0);
	}

	// Native 0x75DA00 (method id 0x3D1, thread Proc_7563F0),
	// 0x75DA00-0x75DA4C (tail jmp), int3 pad to 0x75DA60.
	// Purpose: select the 756640 tutorial-skip sub-handler
	// (see InstallMode_7563F0).
	static void State_75DA00(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75DA00\n");
		InstallMode_7563F0(t, &Proc_756640);
	}

	// Native 0x758D60 (thread handler for methods
	// 0x3A1/0x3A4/0x3EF, AddLocal x3: tTRUTH local0, tNUMBER
	// local1, tTRUTH local2), 0x758D60-0x759B31 ret, jump table
	// @0x759B34 states 0..46 -> 758D93, 758DC9, 758E06, 758E47,
	// 758EFA, 758F80, 758FC2 x2, 758FF0 x2, 759049 x2, 759082,
	// 7590B3 x2, 7590E2 x2, 759427, 7594F2, 759548, 759B1D (pop),
	// 7595EF, 759645, 759B1D, 7596DB, 759763, 75980B, 75987F,
	// 759913, 759B1D x6, 7599F8, 759A7D, 759110 x2, 759141 x2,
	// 75918C x2, 7591FA, 7592C5, 7592FA x2. Purpose: the
	// menu/rewind hybrid input sub-handler installed by
	// State_75D8E0 (0x3F1) and the 0x3A1/0x3A4 handovers from
	// this thread (759CA0/759BF0): state 0 marks params[0xD8]=1
	// and triggers 0x293 on the Cache2F8/2FC nodes, fires scene
	// TriggerScript(0x46,0x4B,{1}), then (when Cache314 is
	// disabled or its property 0x28 is nonzero) enables
	// Cache314, sets property 0x28=1.0 and sends -4
	// {Cache314,0.3f} to Cache254 params[0x60], sleeping 0.3s.
	// The poll loop forwards menu controls
	// params[0x70]/[0x80], [0x74]/[0x84] (610000 wrapper, else
	// pressure > 0.3), [0x78]/[0x88], [0x7C]/[0x8C] (7231F0 into
	// local0, else pressure) and [0x90]/[0x94]/[0x98]/[0xA4]
	// (7231F0) to Cache264 params[0x30] as TriggerGlobalScript
	// 0x3C2 with index buffers {0,1,2,3,6,4,8,7}, setting
	// local2 on any hit. A params[0xA0] press with local2 clear,
	// local1 > 0.11, Cache264 params[0x50]==7 and the
	// Cache254-params[0x4C] property-0x12 poll != 1 re-runs the
	// Cache314 enable sequence and sleeps (state 0x25). The
	// r3+pause pair (params[0xC0] down, params[0xB8] pressed)
	// triggers 0x3D8 there; local1 then accumulates
	// Scene::TimePassed (reset to 10.0f above 100, or 0 when
	// local2 is set) and frame-parks at state 0x2D. Pop tail
	// decrements all three locals.
	static void Proc_758D60(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x758D60\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto fire3C2 = [&](const uint32_t index) {
			t->CurrentLocalSlot(2) = 1;
			uint32_t buf[1] = { index };
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30);
			if (std::getenv("TOD_RT_TRACE"))
			{
				//  Port-only diagnostic (TOD_RT_TRACE), capped: records each
				//  menu/rewind command the interactive section emits, so a
				//  press that is seen on the binding but produces no game
				//  reaction can be told apart from a press that never polls.
				static int logged = 0;
				if (logged < 60)
				{
					++logged;
					LogDump::LogA((char*)"RTFIRE index=%u target=%p(%s) local1=%.3f\n",
					              index, (void*)target,
					              (target && target->m_Name) ? target->m_Name : "",
					              *reinterpret_cast<float*>(&t->CurrentLocalSlot(1)));
				}
			}
			if (target)
				target->TriggerGlobalScript(0x3c2, buf);
		};
		auto setter314Send60 = [&]() {
			Node* const cache314 = ParamNode(CacheScriptNode, 0x314);
			if (cache314)
			{
				uint32_t buf[1] = { 0x3f800000u };
				cache314->CallPropertySetter(0x28, buf);
			}
			uint32_t sendBuf[2] = { ParamWord(CacheScriptNode, 0x314), 0x3e99999au };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, sendBuf);
		};
		auto press610 = [&](const int slot) -> bool {
			Node* const ctrl = ParamNode(node, 0x10);
			if (!ctrl)
				return false;
			int buf[2] = { 0, (int)ParamWord(node, slot) };
			((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_610000(buf);
			return buf[0] != 0;
		};
		auto press7231 = [&](const int slot) -> int {
			Node* const ctrl = ParamNode(node, 0x10);
			if (!ctrl)
				return 0;
			int buf[2] = { 0, (int)ParamWord(node, slot) };
			((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_7231F0(buf);
			return buf[0];
		};
		auto pressure = [&](const int slot) -> float {
			Node* const ctrl = ParamNode(node, 0x10);
			return ctrl ? ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, slot)) : 0.0f;
		};
		//  Port-only diagnostic (TOD_RT_TRACE): why the menu/rewind mode stays
		//  parked. Park 8 means the Cache pp.0x314 menu node is missing or its
		//  property 0x28 still polls 0; park 15 means the node exists but never
		//  reports disabled. Either park freezes the scene's whole script pump
		//  (the pause stays latched), so print the handle, the resolved node and
		//  the two answers that decide the branch. Capped, read-only.
		auto trace314 = [&](const char* where, const Node* cache314, const uint32_t disabled, const float poll28) {
			if (!std::getenv("TOD_RT_TRACE"))
				return;
			static int logged = 0;
			if (logged >= 200)
				return;
			++logged;
			LogDump::LogA((char*)"RT314 %s handle=%p node=%p(%s) disabled=%u poll28=%.3f\n",
			              where, (const void*)(uintptr_t)ParamWord(CacheScriptNode, 0x314),
			              (const void*)cache314,
			              (cache314 && cache314->m_Name) ? cache314->m_Name : "",
			              disabled, poll28);
		};
		if (state < 0 || state > 46)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6:
		case 7: goto blockGate7;
		case 8:
		case 9: goto blockGate9;
		case 10:
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		case 13:
		case 14: goto blockGate14;
		case 15:
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20: popTail(); return;
		case 21: goto blockGate21;
		case 22: goto blockGate22;
		case 23: popTail(); return;
		case 24: goto blockGate24;
		case 25: goto blockGate25;
		case 26: goto blockGate26;
		case 27: goto blockGate27;
		case 28: goto blockGate28;
		case 29:
		case 30:
		case 31:
		case 32:
		case 33:
		case 34: popTail(); return;
		case 35: goto blockGate35;
		case 36: goto blockGate36;
		case 37:
		case 38: goto blockGate37;
		case 39:
		case 40: goto blockGate39;
		case 41:
		case 42: goto blockGate41;
		case 43: goto blockGate43;
		case 44: goto blockGate44;
		case 45:
		case 46: goto blockGate45;
		}
	blockInit:
		t->AdjustStackSize(3);
		if (node)
			node->_86B4B0(0x32);
		{
			//  Port-only diagnostic (TOD_RT_TRACE), capped: the menu/rewind
			//  mode is entered fresh from here, so the timestamp of this line
			//  names when (and therefore which game event) opened the pause.
			if (std::getenv("TOD_RT_TRACE"))
			{
				static int logged = 0;
				if (logged < 20)
				{
					++logged;
					LogDump::LogA((char*)"RTMODEINIT node=%p(%s) frame=%d\n",
					              (void*)node, (node && node->m_Name) ? node->m_Name : "",
					              (int)Scene::TotalFrames);
				}
			}
		}
		SetParamWord(node, 0xd8, 1);
		if (Node* const target = ParamNode(CacheScriptNode, 0x2f8))
			target->TriggerGlobalScript(0x293, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2fc))
			target->TriggerGlobalScript(0x293, nullptr);
	blockGate2:
		if (!gate(2))
			return;
		{
			uint32_t buf[1] = { 1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
	blockGate3:
		if (!gate(3))
			return;
		{
			Node* const cache314 = ParamNode(CacheScriptNode, 0x314);
			if (!cache314)
			{
				trace314("park8-null", nullptr, 0, 0.0f);
				framePark(8);
				return;
			}
			uint32_t disabled = 0;
			cache314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			if (disabled == 0)
			{
				float poll28 = 0.0f;
				PollWord_86A6A0(cache314, 0x28, *reinterpret_cast<uint32_t*>(&poll28));
				//  Native @0x758ea5-0x758ec2 polls property 0x28 and compares it
				//  with 0.0f through ucomiss/lahf/test $0x44,%ah/jp, whose
				//  parity branch is taken when the two operands differ. It lands
				//  on the park-8 store at 0x758fe4, so the mode waits while the
				//  black screen still has any opacity and only continues once
				//  the registered fade-out has driven it to exactly 0.0f.
				if (poll28 != 0.0f)
				{
					trace314("park8-prop28", cache314, disabled, poll28);
					framePark(8);
					return;
				}
			}
			int slot = (int)ParamWord(CacheScriptNode, 0x314);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	blockGate4:
		if (!gate(4))
			return;
		setter314Send60();
	blockGate5:
		if (!gate(5))
			return;
		t->SetCurrentStackState(6);
		t->SetSleepTime(0.3f, true);
		return;
	blockGate7:
		if (!gate(7))
			return;
		framePark(8);
		return;
	blockGate9:
		if (!gate(9))
			return;
		framePark(10);
		return;
	blockGate11:
		if (!gate(11))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
	blockGate12:
		if (!gate(12))
			return;
		framePark(13);
		return;
	blockGate14:
		if (!gate(14))
			return;
		t->CurrentLocalSlot(1) = 0;
		goto blockCommon314;
	blockGate16:
		if (!gate(16))
			return;
		goto blockIsDisabled;
	blockCommon314:
		if (ParamWord(CacheScriptNode, 0x314) != 0)
			goto blockIsDisabled;
		goto blockChecksInit;
	blockIsDisabled:
		{
			uint32_t disabled = 0;
			Node* const cache314 = ParamNode(CacheScriptNode, 0x314);
			if (cache314)
				cache314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			//  Only report a park when the mode really parks here; the
			//  interactive section loops back through this check every frame,
			//  so a "park15" label on a passing check reads as a stall.
			trace314(disabled != 0 ? "pass15" : "park15", cache314, disabled, 0.0f);
			if (disabled != 0)
				goto blockChecksInit;
		}
		framePark(15);
		return;
	blockChecksInit:
		t->CurrentLocalSlot(2) = 0;
	{
		//  Port-only diagnostic (TOD_RT_TRACE), capped: the ids the input
		//  section polls come from the control-binding table that
		//  Helper_7559B0 fills, so a -1/0 id here means the section runs
		//  with unbound controls and no key press can ever be seen.
		if (std::getenv("TOD_RT_TRACE"))
		{
			static int logged = 0;
			if (logged < 6)
			{
				++logged;
				LogDump::LogA((char*)"RTINPUTIDS 70=%u 74=%u 78=%u 7c=%u 80=%u 84=%u 88=%u 8c=%u 90=%u\n",
				              ParamWord(node, 0x70), ParamWord(node, 0x74),
				              ParamWord(node, 0x78), ParamWord(node, 0x7c),
				              ParamWord(node, 0x80), ParamWord(node, 0x84),
				              ParamWord(node, 0x88), ParamWord(node, 0x8c),
				              ParamWord(node, 0x90));
			}
		}
	}
	blockCheck70:
		{
			bool fire = press610(0x70);
			if (!fire)
				fire = pressure(0x80) > 0.3f;
			if (fire)
			{
				fire3C2(0);
				if (!gate(0x11))
					return;
			}
		}
		goto blockCheck74;
	blockGate17:
		if (!gate(0x11))
			return;
	{
		//  Port-only diagnostic (TOD_RT_TRACE), capped: proves the mode left
		//  the park-15/Disable wait and now polls the interactive inputs
		//  every frame. It stays silent before the first dispatch into the
		//  section, so a missing line means the mode never got past the
		//  black-screen gate rather than that the presses went unheard.
		if (std::getenv("TOD_RT_TRACE"))
		{
			static int logged = 0;
			if (logged < 40)
			{
				++logged;
				LogDump::LogA((char*)"RTINPUTREADY local1=%.3f local2=%d\n",
				              *reinterpret_cast<float*>(&t->CurrentLocalSlot(1)),
				              t->CurrentLocalSlot(2));
			}
		}
	}
	blockCheck74:
		{
			bool fire = press610(0x74);
			if (!fire)
				fire = pressure(0x84) > 0.3f;
			if (fire)
			{
				fire3C2(1);
				if (!gate(0x12))
					return;
			}
		}
		goto blockCheck78Init;
	blockGate18:
		if (!gate(0x12))
			return;
	blockCheck78Init:
		t->CurrentLocalSlot(0) = 0;
		t->CurrentLocalSlot(0) = press7231(0x78);
	blockGate19:
		if (!gate(0x13))
			return;
	blockCheck78Mid:
		{
			bool fire = t->CurrentLocalSlot(0) == 1;
			if (!fire)
				fire = pressure(0x88) > 0.3f;
			if (fire)
			{
				fire3C2(2);
				if (!gate(0x15))
					return;
			}
		}
		goto blockCheck7CInit;
	blockGate21:
		if (!gate(0x15))
			return;
	blockCheck7CInit:
		t->CurrentLocalSlot(0) = 0;
		t->CurrentLocalSlot(0) = press7231(0x7c);
	blockGate22:
		if (!gate(0x16))
			return;
	blockCheck7Cmid:
		{
			bool fire = t->CurrentLocalSlot(0) == 1;
			if (!fire)
				fire = pressure(0x8c) > 0.3f;
			if (fire)
			{
				fire3C2(3);
				if (!gate(0x18))
					return;
			}
		}
		goto blockCheck90;
	blockGate24:
		if (!gate(0x18))
			return;
	blockCheck90:
		if (press7231(0x90) != 0)
		{
			fire3C2(6);
			if (!gate(0x19))
				return;
			goto blockA0;
		}
		goto blockCheck94;
	blockGate25:
		if (!gate(0x19))
			return;
		goto blockA0;
	blockCheck94:
		if (press7231(0x94) != 0)
		{
			fire3C2(4);
			if (!gate(0x1a))
				return;
			goto blockA0;
		}
		goto blockCheck98;
	blockGate26:
		if (!gate(0x1a))
			return;
		goto blockA0;
	blockCheck98:
		if (press7231(0x98) != 0)
		{
			fire3C2(8);
			if (!gate(0x1b))
				return;
			goto blockA0;
		}
		goto blockCheckA4;
	blockGate27:
		if (!gate(0x1b))
			return;
		goto blockA0;
	blockCheckA4:
		if (press7231(0xa4) != 0)
		{
			fire3C2(7);
			if (!gate(0x1c))
				return;
		}
		goto blockA0;
	blockGate28:
		if (!gate(0x1c))
			return;
	blockA0:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xa0));
			if (std::getenv("TOD_RT_TRACE"))
			{
				//  Port-only diagnostic (TOD_RT_TRACE), capped: the confirm
				//  branch is the only exit from the interactive park, and each
				//  of its four conditions is a separate game-state gate, so
				//  print them together to see which one keeps the mode parked.
				static int logged = 0;
				if (logged < 40)
				{
					++logged;
					Node* const c264 = ParamNode(CacheScriptNode, 0x264);
					uint32_t poll12 = 0;
					PollEntityProp(ParamNode(ParamNode(c264, 0x254), 0x4c), 0x12, poll12);
					LogDump::LogA((char*)"RTCONFIRM press0xa0=%d local2=%d local1=%.3f c264_50=%d poll12=%u\n",
					              pressed ? 1 : 0, t->CurrentLocalSlot(2),
					              *reinterpret_cast<float*>(&t->CurrentLocalSlot(1)),
					              (int)ParamWord(c264, 0x50), poll12);
				}
			}
			if (!pressed)
				goto blockLAB249;
			if (t->CurrentLocalSlot(2) != 0)
				goto blockLAB249;
			float& local1 = *reinterpret_cast<float*>(&t->CurrentLocalSlot(1));
			if (!(local1 > 0.11f))
				goto blockLAB249;
			t->CurrentLocalSlot(2) = 1;
			Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
			if (ParamWord(cache264, 0x50) != 7)
				goto blockLAB249;
			uint32_t poll = 0;
			PollEntityProp(ParamNode(ParamNode(cache264, 0x254), 0x4c), 0x12, poll);
			if (poll == 1)
				goto blockLAB249;
			int slot = (int)ParamWord(CacheScriptNode, 0x314);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	blockGate35:
		if (!gate(0x23))
			return;
		setter314Send60();
	blockGate36:
		if (!gate(0x24))
			return;
		t->SetCurrentStackState(0x25);
		t->SetSleepTime(0.3f, true);
		return;
	blockGate37:
		if (!gate(0x26))
			return;
		framePark(0x27);
		return;
	blockGate39:
		if (!gate(0x28))
			return;
		framePark(0x29);
		return;
	blockGate41:
		if (!gate(0x2a))
			return;
		{
			uint32_t buf[1] = { 1 };
			AddProp_869EA0(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30), 0xac, buf);
			uint32_t sendBuf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, sendBuf);
		}
	blockGate43:
		if (!gate(0x2b))
			return;
		{
			Node* const cache25c = ParamNode(CacheScriptNode, 0x25c);
			if (cache25c)
			{
				cache25c->_86B4B0(0x1d);
				SetParamWord(cache25c, 0x80, 1);
			}
		}
		goto blockLAB249;
	blockGate44:
		if (!gate(0x2c))
			return;
		goto blockFloatOp;
	blockLAB249:
		{
			Node* const ctrl = ParamNode(node, 0x10);
			bool down = false;
			bool pressed = false;
			if (ctrl)
			{
				down = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xc0));
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xb8));
			}
			if (down && pressed)
			{
				t->CurrentLocalSlot(2) = 1;
				if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30))
					target->TriggerGlobalScript(0x3d8, nullptr);
				if (!gate(0x2c))
					return;
			}
		}
	blockFloatOp:
		if (t->CurrentLocalSlot(2) == 0)
		{
			float& local1 = *reinterpret_cast<float*>(&t->CurrentLocalSlot(1));
			//  Native @0x759abf adds RealTimePassed (0xA3DCC0), not
			//  Scene::TimePassed: this mode runs while the scene is paused, so
			//  a TimePassed-based accumulator would stay frozen at zero and the
			//  idle timeout that ends the park could never expire.
			const float f = local1 + Scene::RealTimePassed;
			local1 = f;
			if (!(f <= 100.0f) && f == f)
				local1 = 10.0f;
		}
		else
			t->CurrentLocalSlot(1) = 0;
		framePark(0x2d);
		return;
	blockGate45:
		if (!gate(0x2e))
			return;
		goto blockCommon314;
	}

	// Native 0x759DC0 (thread handler for methods 0x13D/0x3EF,
	// AddLocal x14: tNUMBER slots 0-7, tTRUTH slot 8, tTRUTH
	// slot 9, tNUMBER slot 10, tNUMBER slot 11, tINTEGER slot
	// 12, tNUMBER slot 13), 0x759DC0-0x75B0E4 ret, jump table
	// @0x75B0E8 states 0..39 (targets in the switch below).
	// Purpose: the rewind input sub-handler (installed by
	// State_75DAC0/State_75D490 when the params[0x30] query
	// returns nonzero): state 0 seeds the locals (slot0=0,
	// slot1=1, slot3=110, slot4=0.03, slot5=64, slot8=1,
	// slot9=0) and frame-parks. The gate-2 poll of property 0x12 on
	// Cache254 params[0x4C] restores 7563F0 from inside when
	// nonzero. The common start clamps the scene wind size
	// (GetWindSize @896110) to [0,8] into slot10, caps it by
	// Cache274 params[0xC]-1, derives slot11 = max(slot10-1,0),
	// and (slot10 < 3 with property 0xA7A != 0x1C on the
	// Common84 params[0x58] node) restores 7563F0. It then
	// marks Cache254 params[0x128]=1, triggers 0x1EE on
	// Cache264 params[0x24], sends -15 {raw list word,0} to
	// Cache254 params[0x3C] (after marker 0xD6 there), -19
	// {115,1.0f} to the same node, -5 to Cache264, disables
	// Cache264 params[0x8] and the property-0xB3D/4 chain
	// (62E140 under Common), triggers 0x293 on Cache2F8/2FC,
	// sends scene script -22 {0.1f} (@86A620 direct dispatch,
	// modelled via TriggerGlobalScript), stores the Cache260
	// FOV (node+0xB4) in slot6 and triggers 0x3C6 on the
	// frame-parent property-8 poll. The vignette/noise setup
	// polls property 0x46 on Cache29C params[0xD4]/[0xDC],
	// journals it back (@86BB80), runs the tSTRING
	// PerformOperation(2) gate against the current vignette
	// texture (@8E2C30) and sets the texture (@8E3070), sets
	// the noise texture (@8E3140), blend mode 0 (@755290) and
	// slot7 = Cache29C node+0x90 (noise intensity), then
	// sends the GFX parameter sets -6/-10/-9/-11/-12/-8 to
	// Cache29C. The interpolation blocks drive noise
	// intensity (@659EF0) and camera FOV (@4ADB10 between
	// slot3/slot4 and slot6/slot7) by slot2 = slot0/slot1,
	// advance slot0 by clamped RealTimePassed (or by
	// GetRewindTimeMultiplier @755240 * RealTimePassed) and
	// mirror slot0*4 (clamped) to the scene via script -22.
	// The final block re-seeds slot0/slot1 from
	// clamp(GameTimeMs - GetRewindResumeTimeMs @917880,
	// 10, 2000) ms and re-sends the GFX sets with 1.0f
	// amplitudes, then interpolates slot5 toward the Cache260
	// FOV when it changed (ordered != only) and sleeps with
	// state 0x26 when slot0 <= 0. Pop tail decrements 14.
	static void Proc_759DC0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x759DC0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 14; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto lf = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(idx));
		};
		auto press7231 = [&](const int slot) -> int {
			Node* const ctrl = ParamNode(node, 0x10);
			if (!ctrl)
				return 0;
			int buf[2] = { 0, (int)ParamWord(node, slot) };
			((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_7231F0(buf);
			return buf[0];
		};
		auto sceneSend22 = [&](const float value) {
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&value) };
			if (Node* const scene = SceneNode(node))
				scene->TriggerGlobalScript(-22, buf);
		};
		auto pollParent8Trigger = [&](const int scriptId) {
			Node* const parent = (node && IsRegisteredNode(node->m_Parent)) ? node->m_Parent : nullptr;
			uint32_t out = 0;
			PollEntityProp(parent, 8, out);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)out) ? (Node*)(uintptr_t)out : nullptr;
			if (target)
				target->TriggerGlobalScript(scriptId, nullptr);
		};
		auto rewindMult = [&]() -> float {
			Node* const scene = SceneNode(node);
			return scene ? static_cast<Scene*>(scene)->GetRewindTimeMultiplier() : 0.0f;
		};
		auto clampRTP01 = [&]() -> float {
			float step = Scene::RealTimePassed;
			if (step < 0.0f)
				step = 0.0f;
			else if (step > 0.1f)
				step = 0.1f;
			return step;
		};
		float cmpA = 0.0f;
		float cmpB = 0.0f;
		if (state < 0 || state > 39)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1:
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		case 13: popTail(); return;
		case 14: goto blockGate14;
		case 15: goto blockGate15;
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20: goto blockGate20;
		case 21: goto blockGate21;
		case 22:
		case 23: goto blockGate23;
		case 24:
		case 25: goto blockGate25;
		case 26:
		case 27: goto blockGate27;
		case 28: goto blockGate28;
		case 29: goto blockGate29;
		case 30: goto blockGate30;
		case 31: goto blockGate31;
		case 32: goto blockGate32;
		case 33: goto blockGate33;
		case 34: goto blockGate34;
		case 35: goto blockGate35;
		case 36:
		case 37: goto blockGate37;
		case 38:
		case 39: goto blockGate39;
		}
	blockInit:
		t->AdjustStackSize(14);
		t->CurrentLocalSlot(0) = 0;
		lf(1) = 1.0f;
		lf(3) = 110.0f;
		t->CurrentLocalSlot(4) = (int)0x3cf5c28f;
		lf(5) = 64.0f;
		t->CurrentLocalSlot(8) = 1;
		t->CurrentLocalSlot(9) = 0;
		framePark(1);
		return;
	blockGate2:
		if (!gate(2))
			return;
		{
			uint32_t poll = 0;
			PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, poll);
			if (poll != 0)
			{
				t->StoreMethodInformation(&Proc_759DC0, -1, &Proc_7563F0,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[376]);
				if (!gate(3))
					return;
			}
		}
		goto blockCommonStart;
	blockGate3:
		if (!gate(3))
			return;
	blockCommonStart:
		{
			Node* const scene = SceneNode(node);
			float v = scene ? static_cast<Scene*>(scene)->GetWindSize() : 0.0f;
			lf(10) = v;
			if (v < 0.0f)
				v = 0.0f;
			else if (v > 8.0f)
				v = 8.0f;
			const float lim = ParamFloat(ParamNode(CacheScriptNode, 0x274), 0xc) - 1.0f;
			if (v > lim)
				v = lim;
			lf(10) = v;
			const float w = v - 1.0f;
			lf(11) = (w < 0.0f) ? 0.0f : w;
			uint32_t pollA7A = 0;
			PollWord_86A6A0(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58), 0xa7a, pollA7A);
			if (lf(10) < 3.0f && pollA7A != 0x1c)
			{
				t->StoreMethodInformation(&Proc_759DC0, -1, &Proc_7563F0,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[376]);
				if (!gate(4))
					return;
			}
		}
	blockCache254Mark:
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			if (cache254)
			{
				cache254->_86B4B0(0x45);
				SetParamWord(cache254, 0x128, 1);
			}
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1ee, nullptr);
		}
	blockGate5:
		if (!gate(5))
			return;
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target3c = ParamNode(cache254, 0x3c);
			if (Node* const target3d8 = ParamNode(CacheScriptNode, 0x3d8))
				target3d8->_86B4B0(0xd6);
			uint32_t buf[2] = { RawListElem188(ParamWord(CacheScriptNode, 0x3d8)), 0 };
			SendScript(target3c, -15, buf);
		}
	blockGate6:
		if (!gate(6))
			return;
		{
			const float one = 1.0f;
			uint32_t buf[2] = { 0x73, *reinterpret_cast<const uint32_t*>(&one) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -19, buf);
		}
	blockGate7:
		if (!gate(7))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
	blockGate8:
		if (!gate(8))
			return;
		{
			int slot = (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x8);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate9:
		if (!gate(9))
			return;
		{
			uint32_t pollB3D = 0;
			PollWord_86A6A0(ParamNode(ParamNode(CacheScriptNode, 0x264), 0xc), 0xb3d, pollB3D);
			uint32_t poll4 = 0;
			PollEntityProp((Node*)(uintptr_t)pollB3D, 4, poll4);
			int slot = (int)poll4;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate10:
		if (!gate(10))
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2f8))
			target->TriggerGlobalScript(0x293, nullptr);
	blockGate11:
		if (!gate(11))
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2fc))
			target->TriggerGlobalScript(0x293, nullptr);
	blockGate12:
		if (!gate(12))
			return;
		sceneSend22(0.1f);
		lf(6) = NodeFloatAt(ParamNode(CacheScriptNode, 0x260), 0xb4);
		pollParent8Trigger(0x3c6);
	blockGate14:
		if (!gate(14))
			return;
		{
			Node* const cache29c = ParamNode(CacheScriptNode, 0x29c);
			const char* vig = cache29c
				? ((master_control_realtime_input_ctrl*)(void*)cache29c)->GetVignetteTexture_8E2C30() : nullptr;
			uint32_t word46 = 0;
			PollWord_86A6A0(ParamNode(cache29c, 0xd4), 0x46, word46);
			if (cache29c)
				cache29c->_86BB80(0x46, &word46);
			int strBuf[3] = { 0, (int)word46, (int)(uintptr_t)vig };
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				uint32_t word46b = 0;
				PollWord_86A6A0(ParamNode(cache29c, 0xd4), 0x46, word46b);
				if (cache29c)
					cache29c->_86BB80(0x46, &word46b);
				if (cache29c)
					((master_control_realtime_input_ctrl*)(void*)cache29c)->SetVignetteTexture_8E3070(
						(const char*)(uintptr_t)word46b);
			}
			uint32_t poll5 = 0;
			PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 5, poll5);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)poll5) ? (Node*)(uintptr_t)poll5 : nullptr;
			if (target)
				target->TriggerGlobalScript(0x22f, nullptr);
		}
	blockGate15:
		if (!gate(15))
			return;
		{
			Node* const cache29c = ParamNode(CacheScriptNode, 0x29c);
			lf(7) = NodeFloatAt(cache29c, 0x90);
			uint32_t word46 = 0;
			PollWord_86A6A0(ParamNode(cache29c, 0xdc), 0x46, word46);
			if (cache29c)
				cache29c->_86BB80(0x46, &word46);
			if (cache29c)
			{
				((master_control_realtime_input_ctrl*)(void*)cache29c)->SetNoiseTexture_8E3140(
					(const char*)(uintptr_t)word46);
				((master_control_realtime_input_ctrl*)(void*)cache29c)->SetNoiseBlendMode_755290(0);
			}
			const float a = 0.5f, b = -1.0f, c = 2.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&a),
			                    *reinterpret_cast<const uint32_t*>(&b),
			                    *reinterpret_cast<const uint32_t*>(&c), 0 };
			SendScript(cache29c, -6, buf);
		}
	blockGate16:
		if (!gate(16))
			return;
		{
			uint32_t buf[3] = { 0, 0, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -10, buf);
		}
	blockGate17:
		if (!gate(17))
			return;
		{
			const float a = 0.5f, b = -1.0f, c = 0.8f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&a),
			                    *reinterpret_cast<const uint32_t*>(&b),
			                    *reinterpret_cast<const uint32_t*>(&c), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -9, buf);
		}
	blockGate18:
		if (!gate(18))
			return;
		{
			const float a = 6.0f, b = -1.0f, c = 2.5f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&a),
			                    *reinterpret_cast<const uint32_t*>(&b),
			                    *reinterpret_cast<const uint32_t*>(&c), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -11, buf);
		}
	blockGate19:
		if (!gate(19))
			return;
		{
			const float a = 6.0f, b = -1.0f, c = 0.5f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&a),
			                    *reinterpret_cast<const uint32_t*>(&b),
			                    *reinterpret_cast<const uint32_t*>(&c), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -12, buf);
		}
	blockGate20:
		if (!gate(20))
			return;
		{
			const float a = 0.5f, b = -1.0f, c = 1.2f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&a),
			                    *reinterpret_cast<const uint32_t*>(&b),
			                    *reinterpret_cast<const uint32_t*>(&c), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -8, buf);
		}
	blockGate21:
		if (!gate(21))
			return;
		goto blockA86A;
	blockGate23:
		if (!gate(0x17))
			return;
	blockA86A:
		if (!(lf(1) > lf(0)))
			goto blockA9D0;
		{
			if (press7231(0xa8) != 0)
				t->CurrentLocalSlot(9) = 1;
			lf(2) = (lf(0) + Scene::RealTimePassed < lf(1)) ? (lf(0) / lf(1)) : 1.0f;
			Node* const cache29c = ParamNode(CacheScriptNode, 0x29c);
			if (cache29c)
				((master_control_realtime_input_ctrl*)(void*)cache29c)->SetNoiseIntensity_659EF0(
					lf(4) * lf(2) + (1.0f - lf(2)) * lf(7));
			Helper_4ADB10(ParamNode(CacheScriptNode, 0x260),
			              lf(3) * lf(2) + (1.0f - lf(2)) * lf(6));
			lf(0) = lf(0) + clampRTP01();
			sceneSend22(lf(0) * 4.0f);
		}
		framePark(0x16);
		return;
	blockGate25:
		if (!gate(0x19))
			return;
	blockA9D0:
		if (lf(10) > lf(0) && 1.5f > lf(0))
		{
			if (press7231(0xa8) != 0)
				t->CurrentLocalSlot(9) = 1;
			lf(0) = rewindMult() * Scene::RealTimePassed + lf(0);
			framePark(0x18);
			return;
		}
		goto blockAA78;
	blockGate27:
		if (!gate(0x1b))
			return;
	blockAA78:
		if (lf(10) > lf(0))
		{
			if (t->CurrentLocalSlot(9) == 0)
			{
				if (press7231(0xa8) == 0)
				{
					lf(0) = rewindMult() * Scene::RealTimePassed + lf(0);
					framePark(0x1a);
					return;
				}
			}
		}
		if (node)
			node->TriggerGlobalScript(0x3e0, nullptr);
	blockGate28:
		if (!gate(0x1c))
			return;
		pollParent8Trigger(0x3c7);
	blockGate29:
		if (!gate(0x1d))
			return;
		{
			Node* const scene = SceneNode(node);
			const int resume = scene ? static_cast<Scene*>(scene)->GetRewindResumeTimeMs() : 0;
			int slot12 = Scene::GameTimeMs - resume;
			if (slot12 < 10)
				slot12 = 10;
			if (slot12 > 2000)
				slot12 = 2000;
			t->CurrentLocalSlot(12) = slot12;
			const float tt = (float)slot12 * 0.001f;
			lf(0) = tt;
			lf(1) = tt;
			const float neg1 = -1.0f;
			uint32_t buf[4] = { 0x3f800000u, *reinterpret_cast<const uint32_t*>(&neg1),
			                    ParamWord(ParamNode(CacheScriptNode, 0x280), 0x4),
			                    *reinterpret_cast<const uint32_t*>(&neg1) };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -6, buf);
		}
	blockGate30:
		if (!gate(0x1e))
			return;
		{
			uint32_t buf[3] = { 0, 0, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -10, buf);
		}
	blockGate31:
		if (!gate(0x1f))
			return;
		{
			const float one = 1.0f, neg1 = -1.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&one),
			                    *reinterpret_cast<const uint32_t*>(&neg1), 0, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -9, buf);
		}
	blockGate32:
		if (!gate(0x20))
			return;
		{
			const float one = 1.0f, neg1 = -1.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&one),
			                    *reinterpret_cast<const uint32_t*>(&neg1), 0, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -11, buf);
		}
	blockGate33:
		if (!gate(0x21))
			return;
		{
			const float one = 1.0f, neg1 = -1.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&one),
			                    *reinterpret_cast<const uint32_t*>(&neg1), 0, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -12, buf);
		}
	blockGate34:
		if (!gate(0x22))
			return;
		{
			const float one = 1.0f, neg1 = -1.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&one),
			                    *reinterpret_cast<const uint32_t*>(&neg1),
			                    *reinterpret_cast<const uint32_t*>(&one), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -8, buf);
		}
	blockGate35:
		if (!gate(0x23))
			return;
		cmpA = NodeFloatAt(ParamNode(CacheScriptNode, 0x260), 0xb4);
		cmpB = lf(3);
		goto blockAEFD;
	blockGate37:
		if (!gate(0x25))
			return;
		cmpA = lf(13);
		cmpB = NodeFloatAt(ParamNode(CacheScriptNode, 0x260), 0xb4);
	blockAEFD:
		if (cmpA != cmpB && cmpA == cmpA && cmpB == cmpB)
			lf(5) = NodeFloatAt(ParamNode(CacheScriptNode, 0x260), 0xb4);
		if (!(lf(0) > 0.0f))
		{
			t->SetCurrentStackState(0x26);
			t->SetSleepTime(-1.0f, false);
			return;
		}
		lf(2) = lf(0) / lf(1);
		{
			Node* const cache29c = ParamNode(CacheScriptNode, 0x29c);
			if (cache29c)
				((master_control_realtime_input_ctrl*)(void*)cache29c)->SetNoiseIntensity_659EF0(
					lf(4) * lf(2) + (1.0f - lf(2)) * lf(7));
			Helper_4ADB10(ParamNode(CacheScriptNode, 0x260),
			              lf(3) * lf(2) + (1.0f - lf(2)) * lf(5));
			lf(0) = lf(0) - clampRTP01() * rewindMult();
			float sendVal = lf(2) * 4.0f;
			if (sendVal < 0.5f)
				sendVal = 0.5f;
			else if (sendVal > 4.0f)
				sendVal = 4.0f;
			sceneSend22(sendVal);
			lf(13) = NodeFloatAt(ParamNode(CacheScriptNode, 0x260), 0xb4);
		}
		framePark(0x24);
		return;
	blockGate39:
		if (!gate(0x27))
			return;
		popTail();
		return;
	blockGate4:
		if (!gate(4))
			return;
		goto blockCache254Mark;
	}

	// Native 0x759BF0 (method id 0x3A4, thread Proc_758D60),
	// 0x759BF0-0x759C3C (tail jmp), int3 pad to 0x759C50:
	// Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8] = 0, then StoreMethodInformation via the
	// 0x48CDF0 phase-(-1) wrapper (Proc_758D60, -1,
	// Proc_758890, CurrentScriptNode,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: hand the 758D60 thread over to the
	// 758890 menu-poll sub-handler (cf. InstallMode_7563F0,
	// which this parallels with Proc_758D60 as the old thread).
	static void State_759BF0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x759BF0\n");
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
		}
		t->StoreMethodInformation(&Proc_758D60, -1, &Proc_758890,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x759CA0 (method id 0x3A1, thread Proc_758D60),
	// 0x759CA0-0x759CEC (tail jmp), int3 pad to 0x759D00:
	// identical shape to State_759BF0 via the 0x48CDF0 wrapper
	// (Proc_758D60, -1, Proc_758350, ...). Purpose: hand the
	// 758D60 thread over to the 758350 menu-poll sub-handler.
	static void State_759CA0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x759CA0\n");
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
		}
		t->StoreMethodInformation(&Proc_758D60, -1, &Proc_758350,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x759C50 (method id 0x3EF, thread Proc_758D60),
	// 0x759C50-0x759C8E (tail jmp), int3 pad to 0x759CA0:
	// node _86B4B0(0x32), params[0xD8] = 0, then
	// StoreMethodInformation via the 0x48CDF0 wrapper
	// (Proc_758D60, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: teardown of the 758D60 sub-handler,
	// restoring the 7563F0 mode-switch thread (cf.
	// Teardown_MenuPoll, its 758350/758890 analogue).
	static void State_759C50(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x759C50\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x32);
		SetParamWord(node, 0xd8, 0);
		t->StoreMethodInformation(&Proc_758D60, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D8E0 (method id 0x3F1, thread Proc_7563F0),
	// 0x75D8E0-0x75D92C (tail jmp). Purpose: select the
	// 758D60 hybrid menu/rewind sub-handler (see
	// InstallMode_7563F0).
	static void State_75D8E0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D8E0\n");
		InstallMode_7563F0(t, &Proc_758D60);
	}

	// Native 0x75DA60 (method id 0x3E0, thread Proc_7563F0),
	// 0x75DA60-0x75DAAC (tail jmp). Purpose: select the
	// 756FF0 quaternion-camera sub-handler (see
	// InstallMode_7563F0).
	static void State_75DA60(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75DA60\n");
		InstallMode_7563F0(t, &Proc_756FF0);
	}

	// Native 0x75D9A0 (method id 0x3F4, thread Proc_7563F0),
	// 0x75D9A0-0x75D9EC (tail jmp). Purpose: select the
	// 75BD00 timed-filter sub-handler (see
	// InstallMode_7563F0).
	static void State_75D9A0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D9A0\n");
		InstallMode_7563F0(t, &Proc_75BD00);
	}

	// Native 0x75DAC0 (method id 0x3F5, thread Proc_7563F0),
	// 0x75DAC0-0x75DB3D ret: send -19 {out,1} to this node's
	// params[0x30] node (@0x869E60 with the buffer's second
	// word preset to 1); when the returned first word is
	// nonzero, Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8] = 0, then StoreMethodInformation via the
	// 0x48CDF0 wrapper (Proc_7563F0, -1, Proc_759DC0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail in both paths. Purpose: conditionally select the
	// 759DC0 rewind sub-handler, gated on the params[0x30]
	// node's answer to script -19.
	static void State_75DAC0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75DAC0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 0, 1 };
		SendScript(ParamNode(node, 0x30), -19, buf);
		if (buf[0] != 0)
		{
			if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
			{
				cache254->_86B4B0(0x25);
				SetParamWord(cache254, 0xa8, 0);
			}
			t->StoreMethodInformation(&Proc_7563F0, -1, &Proc_759DC0,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[376]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D490 (method id 0x3F5, thread Proc_75BD00),
	// 0x75D490-0x75D50C ret: Cache254 params[0x254] node
	// _86B4B0(0x25), its params[0xA8] = 0; send -19 {out,1}
	// to this node's params[0x30] node; when the returned
	// first word is nonzero, StoreMethodInformation via the
	// 0x48CDF0 wrapper (Proc_75BD00, -1, Proc_759DC0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// in both paths. Purpose: hand the 75BD00 thread over to
	// the 759DC0 rewind sub-handler when params[0x30] answers
	// nonzero (cf. State_75DAC0 from the 7563F0 thread).
	static void State_75D490(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D490\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 0, 1 };
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
			SendScript(ParamNode(node, 0x30), -19, buf);
			if (buf[0] != 0)
				t->StoreMethodInformation(&Proc_75BD00, -1, &Proc_759DC0,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[376]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75B630 (method id 0x13D, thread Proc_759DC0),
	// 0x75B630-0x75B6C0 (tail jmp), int3 pad to 0x75B6D0:
	// scene TriggerScript(0x47,0x4C,null); send -16 {4.0f}
	// (@0x9B355C) to Cache254 (bailing to the Decrease tail on
	// a gained saved callstack after each); Cache254 node
	// _86B4B0(0x45), its params[0x128] = 0; TriggerGlobalScript
	// 0x3E1 on this node's parent; DecreaseStateMessageCount
	// tail jmp. Purpose: reset the rewind state the 759DC0
	// thread set up (Cache254 params[0x128] cleared, scene and
	// parent notified) when method 0x13D is invoked.
	static void State_75B630(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75B630\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0x40800000u };
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x45);
			SetParamWord(cache254, 0x128, 0);
		}
		Node* const parent = (node && IsRegisteredNode(node->m_Parent)) ? node->m_Parent : nullptr;
		if (parent)
			parent->TriggerGlobalScript(0x3e1, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75B190 (method id 0x3EF, thread Proc_759DC0),
	// 0x75B190-0x75B623 ret, int3 pad to 0x75B630. Purpose:
	// teardown of the 759DC0 rewind sub-handler: when local8
	// (slot 8, the first tTRUTH) is set, decrement the
	// list216 element at index 1 of this node's
	// params[0x30] node's params[0x14] list (marker 4 x3 on
	// that node, PerformOperation(11) assign-at on
	// GlobalScriptsArray[216]) when it is positive, then send
	// -20 {1} to that params[0x30] node (bail on saved
	// callstack). Then: when Cache314 is not disabled,
	// disable it (62E140 under Common); send -7 {1} to
	// Cache264; trigger 0x1EE on Cache264 params
	// [0x24]/[0x48]/[0x28]; enable Cache264 params[0x8] and
	// the property-0xB3D/4 chain (62E110 under Common); send
	// -16 {raw list188 word} to Cache254 params[0x3C] (after
	// marker 0xD6 on Cache params[0x3D8]); send -19 {115,1.0f}
	// there; apply slot5 as the Cache260 camera FOV
	// (@4ADB10); set Cache29C noise blend mode 1 (@755290),
	// marker 0x1F there and params[0x94]=0; send -9
	// {1.0f,-1.0f,0,-1.0f} to Cache29C; marker 0x26 on
	// Cache254 and params[0xAC]=0; trigger 0x28D on the
	// Cache264 params[0x10] property-5 poll result -- bailing
	// to the Decrease tail on a gained saved callstack after
	// each step -- then StoreMethodInformation via the
	// 0x48CDF0 wrapper (Proc_759DC0, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread.
	static void State_75B190(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75B190\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() -> bool {
			if (!t->HasSavedCallStack())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		if (t->CurrentLocalSlot(8) != 0)
		{
			Node* const p30 = ParamNode(node, 0x30);
			if (p30)
				p30->_86B4B0(4);
			const uint32_t listWord = ParamWord(p30, 0x14);
			int32_t elem = 0;
			DataType* const list216 = (DataType*)GlobalScriptsArray[216];
			if (list216 && list216->TypeId == DataType::TYPE_LIST && listWord)
				elem = (int32_t)static_cast<ListType*>(list216)->ReadElementWord(listWord, 1);
			if (elem > 0)
			{
				if (p30)
				{
					p30->_86B4B0(4);
					p30->_86B4B0(4);
				}
				if (list216 && listWord)
				{
					int idx = 1;
					int32_t val = elem - 1;
					uint32_t word = listWord;
					int* pp[3] = { &idx, reinterpret_cast<int*>(&val), reinterpret_cast<int*>(&word) };
					list216->PerformOperation(11, pp);
				}
			}
			{
				uint32_t buf[1] = { 1 };
				SendScript(p30, -20, buf);
			}
			if (bail())
				return;
		}
		{
			Node* const cache314 = ParamNode(CacheScriptNode, 0x314);
			uint32_t disabled = 0;
			if (cache314)
				cache314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			if (disabled == 0 && cache314)
			{
				int slot = (int)ParamWord(CacheScriptNode, 0x314);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				if (bail())
					return;
			}
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
			return;
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		if (Node* const target = ParamNode(cache264, 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(cache264, 0x48))
			target->TriggerGlobalScript(0x1ee, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(cache264, 0x28))
			target->TriggerGlobalScript(0x1ee, nullptr);
		if (bail())
			return;
		{
			int slot = (int)ParamWord(cache264, 0x8);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		if (bail())
			return;
		{
			uint32_t pollB3D = 0;
			PollWord_86A6A0(ParamNode(cache264, 0xc), 0xb3d, pollB3D);
			uint32_t poll4 = 0;
			PollEntityProp((Node*)(uintptr_t)pollB3D, 4, poll4);
			int slot = (int)poll4;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		if (bail())
			return;
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target3d8 = ParamNode(CacheScriptNode, 0x3d8);
			if (target3d8)
				target3d8->_86B4B0(0xd6);
			uint32_t buf[1] = { RawListElem188(ParamWord(CacheScriptNode, 0x3d8)) };
			SendScript(ParamNode(cache254, 0x3c), -16, buf);
		}
		if (bail())
			return;
		{
			const float one = 1.0f;
			uint32_t buf[2] = { 0x73, *reinterpret_cast<const uint32_t*>(&one) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -19, buf);
		}
		if (bail())
			return;
		Helper_4ADB10(ParamNode(CacheScriptNode, 0x260),
		              *reinterpret_cast<float*>(&t->CurrentLocalSlot(5)));
		if (Node* const cache29c = ParamNode(CacheScriptNode, 0x29c))
			((master_control_realtime_input_ctrl*)(void*)cache29c)->SetNoiseBlendMode_755290(1);
		if (Node* const cache29c = ParamNode(CacheScriptNode, 0x29c))
		{
			cache29c->_86B4B0(0x1f);
			SetParamWord(cache29c, 0x94, 0);
		}
		{
			const float one = 1.0f, neg1 = -1.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&one),
			                    *reinterpret_cast<const uint32_t*>(&neg1), 0,
			                    *reinterpret_cast<const uint32_t*>(&neg1) };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -9, buf);
		}
		if (bail())
			return;
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x26);
			SetParamWord(cache254, 0xac, 0);
		}
		{
			uint32_t poll5 = 0;
			PollEntityProp(ParamNode(cache264, 0x10), 5, poll5);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)poll5) ? (Node*)(uintptr_t)poll5 : nullptr;
			if (target)
				target->TriggerGlobalScript(0x28d, nullptr);
		}
		if (bail())
			return;
		t->StoreMethodInformation(&Proc_759DC0, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D430 (method id 0x3F1, thread Proc_75BD00),
	// 0x75D430-0x75D47C (tail jmp), int3 pad to 0x75D490:
	// Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8] = 0, then StoreMethodInformation via the
	// 0x48CDF0 wrapper (Proc_75BD00, -1, Proc_758D60, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: hand the 75BD00 thread over to the
	// 758D60 hybrid sub-handler (cf. State_75DAC0's sibling
	// State_75D490, which hands it to 759DC0 instead).
	static void State_75D430(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D430\n");
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
		}
		t->StoreMethodInformation(&Proc_75BD00, -1, &Proc_758D60,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D510 (method id 0x3EF, thread Proc_75BD00),
	// 0x75D510-0x75D5E0 ret, int3 pad to 0x75D5F0. Purpose:
	// teardown of the 75BD00 timed-filter sub-handler:
	// trigger 0x3E7 on Cache264 params[0x48], trigger 0x1EE
	// on Cache264 params[0x24], send -8 {0.0f,-1.0f,0.0f,-1.0f}
	// to the Cache29C node (bailing to the Decrease tail on a
	// gained saved callstack after each), then
	// StoreMethodInformation via the 0x48CDF0 wrapper
	// (Proc_75BD00, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread.
	static void State_75D510(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D510\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() -> bool {
			if (!t->HasSavedCallStack())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		if (Node* const target = ParamNode(cache264, 0x48))
			target->TriggerGlobalScript(0x3e7, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(cache264, 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
		if (bail())
			return;
		{
			const float zero = 0.0f, neg1 = -1.0f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&zero),
			                    *reinterpret_cast<const uint32_t*>(&neg1),
			                    *reinterpret_cast<const uint32_t*>(&zero),
			                    *reinterpret_cast<const uint32_t*>(&neg1) };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -8, buf);
		}
		if (bail())
			return;
		t->StoreMethodInformation(&Proc_75BD00, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x758120 (method id 0x3EF, thread Proc_756FF0),
	// 0x758120-0x758346 ret, int3 pad to 0x758350. Purpose:
	// teardown of the 756FF0 quaternion-camera sub-handler:
	// send -45 to Cache254 params[0x3C], trigger 0x3D3 on
	// Cache264 params[0x24] and 0x3D4 on params[0x28], send
	// -7 {0,1} to Cache264 (first word modelled zero-filled;
	// the native leaves it unwritten), trigger 0x3BA on
	// Cache264 params[0x18] and 0x3BB on params[0x14], enable
	// params[0x14] (62E110 under Common), send -7 {local0}
	// to Cache29C, scene TriggerScript(0x46,0x4B,{0}), and
	// trigger 0x1C1 {quat1 slots 3-6, 2} on the local1 entity
	// node -- bailing to the Decrease tail on a gained saved
	// callstack after each -- then StoreMethodInformation
	// via the 0x48CDF0 wrapper (Proc_756FF0, -1, Proc_7563F0,
	// node, GlobalScriptsArray[376]) restoring the
	// mode-switch thread.
	static void State_758120(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x758120\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() -> bool {
			if (!t->HasSavedCallStack())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (bail())
			return;
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		if (Node* const target = ParamNode(cache264, 0x24))
			target->TriggerGlobalScript(0x3d3, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(cache264, 0x28))
			target->TriggerGlobalScript(0x3d4, nullptr);
		if (bail())
			return;
		{
			uint32_t buf[2] = { 0, 1 };
			SendScript(cache264, -7, buf);
		}
		if (bail())
			return;
		if (Node* const target = ParamNode(cache264, 0x18))
			target->TriggerGlobalScript(0x3ba, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(cache264, 0x14))
			target->TriggerGlobalScript(0x3bb, nullptr);
		if (bail())
			return;
		{
			int slot = (int)ParamWord(cache264, 0x14);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(0) };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -7, buf);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			uint32_t buf[5] = { (uint32_t)t->CurrentLocalSlot(3),
			                    (uint32_t)t->CurrentLocalSlot(4),
			                    (uint32_t)t->CurrentLocalSlot(5),
			                    (uint32_t)t->CurrentLocalSlot(6), 2 };
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(1))
				? (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(1) : nullptr;
			if (target)
				target->TriggerGlobalScript(0x1c1, buf);
		}
		if (bail())
			return;
		t->StoreMethodInformation(&Proc_756FF0, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Purpose: truth-property store leaf @0x50B410 (objdump;
	// character_action_ctrl_monitor Helper_50B410 copy): the
	// stack argument is dead (the callee overwrites its slot
	// with obj+0x64 bit 15 before the call), so this copy
	// stores property 0xB (tTRUTH) on obj with buf =
	// {bit15(obj+0x64), 0}, then writes buf[1]'s low byte back
	// into obj+0x64 bit 15. Used by Proc_756FF0 on the
	// Common84 params[0x50] node.
	static void Helper_50B410(char* obj, uint32_t)
	{
		if (!obj)
			return;
		uint32_t bits = *(uint32_t*)(obj + 0x64);
		uint32_t buf[2] = { (bits >> 15) & 1u, 0 };
		((Node*)(void*)obj)->StoreProperty(0xB, buf, tTRUTH);
		const uint32_t resultBit = ((const uint8_t*)buf)[4] & 1u;
		bits = (bits & ~0x8000u) | ((resultBit << 15) & 0x8000u);
		*(uint32_t*)(obj + 0x64) = bits;
	}

	// Native 0x756FF0 (thread handler for method 0x3EF,
	// AddLocal x11: tNUMBER slot0, tEntity slot1, tEntity
	// slot2, tQUATERNION slots 3-6, tQUATERNION slots 7-10,
	// tNUMBER slot11, tNUMBER slot12, tTRUTH slot13, tNUMBER
	// slot14, tNUMBER slot15, tTRUTH slot16; 17 stack words),
	// 0x756FF0-0x75809E ret, jump table @0x7580B8 states
	// 0..24 -> 757029, 757176, 7571BD, 757202, 757276,
	// 7572B3, 7572FE, 757349, 7573B2, 75740F, 757469,
	// 757510, 75756B, 7575DD x2, 757691, 7577B7, 757843,
	// 757876, 757F67, 757F98, 757FF1, 758049, 757705 x2.
	// Purpose: the quaternion-camera input sub-handler
	// (installed by State_75DA60, the 0x3E0 mode switch):
	// state 0 seeds both quaternion locals to identity,
	// slot0 = Cache29C node+0x60 word, slot12 = 0, slot1 /
	// slot2 = Cache260 params[0x14] node's params[0xC] /
	// [0x10]; when slot1 is zero it restores 7563F0 from
	// inside. Setup sends -14 to Cache254 params[0x3C],
	// fires scene TriggerScript(0x46,0x4B,{1}), sends
	// -8 {0.5,4.0,0.9,0} to Cache29C, -5 to Cache264,
	// triggers 0x3BC/0x171 on Cache264 params[0x14]/[0x18],
	// disables the params[0x40] property-0 and params[0x14]
	// nodes (62E140 under Common), enables params[0x24]
	// (62E110), triggers 0x1C9 {Cache390 property-0x22 poll,
	// -1, Cache params[0x2D4], 1, 0} on Cache264 params[0x24]
	// and 0x3D7 on params[0x28]; slot16 is then loaded with
	// bit 15 of the Common84 params[0x50] node's +0x64 word
	// and the thread sleeps 0.2s. Each wake polls property 2
	// on the slot1 node into quaternion local 1, sets
	// slot14 = 0.35 and slot13 = 0; a params[0xB8] press with
	// Cache254 params[0x120] clear runs Helper_50B410 on the
	// Common84 params[0x50] node (truth = slot16 != 0,
	// argument dead) and sends -15 to Cache254. When Cache314
	// is not disabled it disables it (62E140), then runs
	// Helper_756090 (the analog-axis accumulator). The
	// property-2 poll on params[0x18] then drives slots
	// 11/12/15/13: nonzero X with nonzero Y accumulates
	// slot15 by RealTimePassed (slot13 set once slot15 > 4,
	// after which slot11 drifts by slot14 * RealTimePassed);
	// X == 0 falls to the Cache params[0xA4] != 2 check, then
	// slot11 += Y * RTP * 1.5 and slot12 += X * RTP * 1.5
	// clamped to [-1.4, 1.4] with slot15/slot13 cleared. The
	// rotated quaternion (quat1 premultiplied by the
	// slot11/slot12 axis-angle quaternions cos/sin of
	// -0.5*slot via @4659A0/@465AA0) is sent as
	// TriggerGlobalScript 0x1C1 {quat, 2} on the slot1 node,
	// followed by trigger 0x395 there, send -15 {RTP} to
	// Cache260 params[0x14] and send -10 {RTP} to params[0xC],
	// parking at state 0x17. Pop tail decrements 17 words.
	static void Proc_756FF0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x756FF0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 17; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto lf = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(idx));
		};
		auto slotNode = [&](const int idx) -> Node* {
			return IsRegisteredNode((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(idx))
				? (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(idx) : nullptr;
		};
		auto poll2Quat = [&](float (&out3)[3]) {
			uint32_t out4[4] = { 0, 0, 0, 0 };
			PollVec3_869E80(ParamNode(node, 0x18), 2, out4);
			out3[0] = *reinterpret_cast<float*>(&out4[0]);
			out3[1] = *reinterpret_cast<float*>(&out4[1]);
			out3[2] = *reinterpret_cast<float*>(&out4[2]);
		};
		if (state < 0 || state > 24)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		case 13:
		case 14: goto blockGate14;
		case 15: goto blockGate15;
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20: goto blockGate20;
		case 21: goto blockGate21;
		case 22: goto blockGate22;
		case 23:
		case 24: goto blockGate24;
		}
	blockInit:
		t->AdjustStackSize(17);
		t->CurrentLocalSlot(3) = 0;
		t->CurrentLocalSlot(4) = 0;
		t->CurrentLocalSlot(5) = 0;
		lf(6) = 1.0f;
		t->CurrentLocalSlot(7) = 0;
		t->CurrentLocalSlot(8) = 0;
		t->CurrentLocalSlot(9) = 0;
		lf(10) = 1.0f;
		t->CurrentLocalSlot(0) = (int)NodeWordAt(ParamNode(CacheScriptNode, 0x29c), 0x60);
		lf(12) = 0.0f;
		{
			Node* const c260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			t->CurrentLocalSlot(1) = (int)ParamWord(c260_14, 0xc);
			lf(2) = ParamFloat(c260_14, 0x10);
			if (t->CurrentLocalSlot(1) == 0)
			{
				t->StoreMethodInformation(&Proc_756FF0, -1, &Proc_7563F0,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[376]);
				if (!gate(1))
					return;
			}
		}
		goto blockSend14;
	blockGate1:
		if (!gate(1))
			return;
	blockSend14:
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -14, nullptr);
	blockGate2:
		if (!gate(2))
			return;
		{
			uint32_t buf[1] = { 1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
	blockGate3:
		if (!gate(3))
			return;
		{
			const float a = 0.5f, b = 4.0f, c = 0.8999999761581421f;
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&a),
			                    *reinterpret_cast<const uint32_t*>(&b),
			                    *reinterpret_cast<const uint32_t*>(&c), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -8, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
	blockGate5:
		if (!gate(5))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x14))
			target->TriggerGlobalScript(0x3bc, nullptr);
	blockGate6:
		if (!gate(6))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x18))
			target->TriggerGlobalScript(0x171, nullptr);
	blockGate7:
		if (!gate(7))
			return;
		{
			uint32_t poll0 = 0;
			PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x40), 0, poll0);
			int slot = (int)poll0;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate8:
		if (!gate(8))
			return;
		{
			int slot = (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x14);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate9:
		if (!gate(9))
			return;
		{
			int slot = (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x24);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	blockGate10:
		if (!gate(10))
			return;
		{
			uint32_t poll22 = 0;
			PollEntityProp(ParamNode(CacheScriptNode, 0x390), 0x22, poll22);
			const float neg1 = -1.0f;
			uint32_t buf[5] = { poll22,
			                    *reinterpret_cast<const uint32_t*>(&neg1),
			                    ParamWord(CacheScriptNode, 0x2d4), 1, 0 };
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1c9, buf);
		}
	blockGate11:
		if (!gate(11))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x28))
			target->TriggerGlobalScript(0x3d7, nullptr);
	blockGate12:
		if (!gate(12))
			return;
		{
			Node* const node50 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50);
			const uint32_t bit = node50 ? ((NodeWordAt(node50, 0x64) >> 15) & 1u) : 0;
			t->CurrentLocalSlot(16) = (int)bit;
		}
		t->SetCurrentStackState(0xd);
		t->SetSleepTime(0.2f, true);
		return;
	blockGate14:
		if (!gate(14))
			return;
		{
			Node* const c260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			const uint32_t orig = ParamWord(c260_14, 0x8);
			uint32_t poll1B = orig;
			uint32_t tmp = 0;
			PollEntityProp(slotNode(1), 0x1b, tmp);
			poll1B = tmp;
			const float step = 0.2f, step2 = 0.4f;
			uint32_t buf[5] = { orig, poll1B,
			                    *reinterpret_cast<const uint32_t*>(&step),
			                    *reinterpret_cast<const uint32_t*>(&step),
			                    *reinterpret_cast<const uint32_t*>(&step2) };
			SendScript(c260_14, -8, buf);
		}
	blockGate15:
		if (!gate(15))
			return;
		{
			uint32_t out4[4] = { 0, 0, 0, 0 };
			PollVec3_869E80(slotNode(1), 2, out4);
			t->CurrentLocalSlot(3) = (int)out4[0];
			t->CurrentLocalSlot(4) = (int)out4[1];
			t->CurrentLocalSlot(5) = (int)out4[2];
			t->CurrentLocalSlot(6) = (int)out4[3];
			lf(14) = 0.35f;
			t->CurrentLocalSlot(13) = 0;
		}
		goto blockLAB727;
	blockGate24:
		if (!gate(0x18))
			return;
	blockLAB727:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xb8));
			if (pressed && ParamWord(ParamNode(CacheScriptNode, 0x254), 0x120) == 0)
			{
				Node* const node50 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50);
				Helper_50B410(node50 ? (char*)node50 : nullptr,
				              (t->CurrentLocalSlot(16) != 0) ? 1u : 0u);
				SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
				if (!gate(0x10))
					return;
			}
		}
		goto blockIsDisabled314;
	blockGate16:
		if (!gate(0x10))
			return;
	blockIsDisabled314:
		{
			uint32_t disabled = 0;
			if (Node* const cache314 = ParamNode(CacheScriptNode, 0x314))
				cache314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			if (disabled == 0)
			{
				int slot = (int)ParamWord(CacheScriptNode, 0x314);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				if (!gate(0x11))
					return;
			}
		}
		goto blockHelper756090;
	blockGate17:
		if (!gate(0x11))
			return;
	blockHelper756090:
		ScriptThread::CurrentScriptNode = node;
		Helper_756090(t, nullptr);
	blockGate18:
		if (!gate(0x12))
			return;
		{
			float vec[3] = { 0.0f, 0.0f, 0.0f };
			poll2Quat(vec);
			if (vec[0] == 0.0f)
				goto blockQuat975;
			poll2Quat(vec);
			if (vec[1] == 0.0f)
				goto blockQuat975;
			goto blockQuatAAF;
		}
	blockQuat975:
		if (ParamWord(CacheScriptNode, 0xa4) == 2)
			goto blockQuatAAF;
		t->CurrentLocalSlot(13) = 0;
		{
			float vec[3] = { 0.0f, 0.0f, 0.0f };
			poll2Quat(vec);
			lf(11) = lf(11) + vec[1] * Scene::RealTimePassed * 1.5f;
			poll2Quat(vec);
			float v12 = vec[0] * Scene::RealTimePassed * 1.5f + lf(12);
			if (v12 < -1.4f)
				v12 = -1.4f;
			else if (v12 > 1.4f)
				v12 = 1.4f;
			lf(12) = v12;
			lf(15) = 0.0f;
		}
		goto blockQuatAD8;
	blockQuatAAF:
		lf(15) = lf(15) + Scene::RealTimePassed;
		if (lf(15) > 4.0f && t->CurrentLocalSlot(13) == 0)
			t->CurrentLocalSlot(13) = 1;
	blockQuatAD8:
		if (t->CurrentLocalSlot(13) != 0)
			lf(11) = lf(11) + lf(14) * Scene::RealTimePassed;
		{
			const float q1x = lf(3), q1y = lf(4), q1z = lf(5), q1w = lf(6);
			const float angA = lf(11) * -0.5f;
			const float cA = Helper_4659A0(angA);
			const float sA = Helper_465AA0(angA);
			const float angB = lf(12) * -0.5f;
			const float cB = Helper_4659A0(angB);
			const float sB = Helper_465AA0(angB);
			const float p0 = sB * cA;
			const float p1 = cB * sA;
			const float p2 = sA * sB;
			const float p3 = cB * cA;
			const float r0 = p3 * q1x + q1w * p0 + (q1z * p1 - p2 * q1y);
			const float r1 = q1y * p3 + p1 * q1w + (p2 * q1x - q1z * p0);
			const float r2 = q1z * p3 + p2 * q1w + (q1y * p0 - p1 * q1x);
			const float r3 = q1w * p3 - (q1x * p0 + q1z * p2 + q1y * p1);
			uint32_t buf[5] = { *reinterpret_cast<const uint32_t*>(&r0),
			                    *reinterpret_cast<const uint32_t*>(&r1),
			                    *reinterpret_cast<const uint32_t*>(&r2),
			                    *reinterpret_cast<const uint32_t*>(&r3), 2 };
			if (Node* const target = slotNode(1))
				target->TriggerGlobalScript(0x1c1, buf);
		}
	blockGate19:
		if (!gate(0x13))
			return;
		if (Node* const target = slotNode(1))
			target->TriggerGlobalScript(0x395, nullptr);
	blockGate20:
		if (!gate(0x14))
			return;
		{
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -15, buf);
		}
	blockGate21:
		if (!gate(0x15))
			return;
		{
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf);
		}
	blockGate22:
		if (!gate(0x16))
			return;
		framePark(0x17);
	}

	// Native 0x75BD00 (thread handler for methods
	// 0x3EF/0x3F1/0x3F5, AddLocal x4: tTRUTH slot0, tTRUTH
	// slot1, tNUMBER slot2, tINTEGER slot3), 0x75BD00-
	// 0x75D326 ret, jump table @0x75D328 states 0..64 (entry
	// targets per the switch below). Purpose: the timed
	// filter sub-handler (installed by State_75D9A0, the 0x3F4
	// mode switch): state 0 clears slot0 and triggers 0x3E4
	// on Cache264 params[0x10]; slot1 is then loaded from the
	// Common84 params[0x8C] node's answer to send -19 {1}.
	// Four near-identical cycles follow, each sending a
	// Cache280 parameter set (-8), counting slot2 down by
	// Scene::RealTimePassed while reporting -27 {RTP,slot1}
	// to Cache258, and firing -28 there (then sleeping) when
	// params[0xC0] is down (610000), params[0xB8] is pressed
	// (7231F0) and Cache254 params[0x12C] is set. On timer
	// expiry (or via the params[0xA0] check setting slot0)
	// each cycle either sends -15 to Cache258 and sleeps
	// (when slot0 is set) or falls into the next cycle; the
	// params[0xA8] check (only while slot1 is set) sends -7
	// {1.0f} to Cache29C, triggers 0x1EE on Cache264
	// params[0x24], sends -23 to this node's params[0x30]
	// and frame-parks. Cycle A: timer 0.3s, Cache280 sets
	// {0.6 or 0.3, 0.5, 1}, sleep state 0xF, park state 0xC.
	// Cycle B: timer 1.0s, {0.45 or 0.3, 4.5, 1}, sleep 0x1D,
	// park 0x1A. Cycle C: timer 1.0s, {0, 1, 1} unconditional,
	// sleep 0x2A, park 0x27; its slot0-clear tail sends
	// -9 {0} to Cache280 and parks at 0x2D. Cycle D2 loads
	// slot3 via Helper_62DAB0 case 5/14 property polls (0x15
	// on Cache398 for slot1==0 via the TriggerScript(0x47,
	// 0xD2) property-0/1 chain with list50 element +
	// Global216 PerformOperation(7) index-of, markers
	// 0xCD/0xCE on Cache3B4/3B8), triggers 0x1C9
	// {property-0x33/0x34 poll on Cache390, -1, Cache
	// params[0x2E0], 1, 1} on Cache264 params[0x24], sets
	// slot2 = 15.0 (decremented only while slot1 == 0),
	// sleeps at 0x37/0x3F or parks at 0x3C. Pop tail
	// decrements all four locals; states 63/64 pop via
	// gate 0x40.
	static void Proc_75BD00(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x75BD00\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto framePark = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto sleepTail = [&](const int park) {
			t->SetCurrentStackState(park);
			t->SetSleepTime(-1.0f, false);
		};
		auto lf = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(idx));
		};
		auto press610 = [&](const int slot) -> int {
			Node* const ctrl = ParamNode(node, 0x10);
			if (!ctrl)
				return 0;
			int buf[2] = { 0, (int)ParamWord(node, slot) };
			((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlDown_610000(buf);
			return buf[0];
		};
		auto press7231 = [&](const int slot) -> int {
			Node* const ctrl = ParamNode(node, 0x10);
			if (!ctrl)
				return 0;
			int buf[2] = { 0, (int)ParamWord(node, slot) };
			((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_7231F0(buf);
			return buf[0];
		};
		auto timerChecks = [&]() -> bool {
			const int down610 = press610(0xc0);
			const int pressed7231 = press7231(0xb8);
			return down610 != 0 && pressed7231 != 0 &&
				ParamWord(ParamNode(CacheScriptNode, 0x254), 0x12c) != 0;
		};
		auto send280 = [&](const float f0, const float f1) {
			uint32_t buf[3] = { *reinterpret_cast<const uint32_t*>(&f0),
			                    *reinterpret_cast<const uint32_t*>(&f1), 1 };
			SendScript(ParamNode(CacheScriptNode, 0x280), -8, buf);
		};
		auto send27 = [&]() {
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed),
			                    (uint32_t)t->CurrentLocalSlot(1) };
			SendScript(ParamNode(CacheScriptNode, 0x258), -27, buf);
		};
		auto d2ScenePropTrigger = [&](const uint32_t propertyIndex) {
			uint32_t pollWord = 0;
			PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24), propertyIndex, pollWord);
			if (Node* const n3b4 = ParamNode(CacheScriptNode, 0x3b4))
				n3b4->_86B4B0(0xcd);
			if (Node* const n3b8 = ParamNode(CacheScriptNode, 0x3b8))
				n3b8->_86B4B0(0xce);
			DataType* const list50 = (DataType*)GlobalScriptsArray[50];
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			int32_t elem = 0;
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3b8);
			if (list50 && list50->TypeId == DataType::TYPE_LIST && listWord)
				elem = (int32_t)static_cast<ListType*>(list50)->ReadElementWord(listWord, t->CurrentLocalSlot(3));
			int buf7[2] = { (int)ParamWord(CacheScriptNode, 0x3b4), (int)elem };
			if (type216)
				type216->PerformOperation(7, buf7);
			uint32_t sceneBuf[3] = { 0, ParamWord(CacheScriptNode, 0x2d8),
			                         (uint32_t)buf7[0] };
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)pollWord)
				? (Node*)(uintptr_t)pollWord : nullptr;
			if (target)
				target->TriggerScript(0x47, 0xd2, (const uint8_t*)sceneBuf);
		};
		if (state < 0 || state > 64)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7:
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12:
		case 13: goto blockGate13;
		case 14: goto blockGate14;
		case 15:
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20: goto blockGate20;
		case 21:
		case 22: goto blockGate22;
		case 23: goto blockGate23;
		case 24: goto blockGate24;
		case 25: goto blockGate25;
		case 26:
		case 27: goto blockGate27;
		case 28: goto blockGate28;
		case 29:
		case 30: goto blockGate30;
		case 31: goto blockGate31;
		case 32: goto blockGate32;
		case 33: goto blockGate33;
		case 34:
		case 35: goto blockGate35;
		case 36: goto blockGate36;
		case 37: goto blockGate37;
		case 38: goto blockGate38;
		case 39:
		case 40: goto blockGate40;
		case 41: goto blockGate41;
		case 42:
		case 43: goto blockGate43;
		case 44: goto blockGate44;
		case 45:
		case 46: goto blockGate46;
		case 47: goto blockGate47;
		case 48: goto blockGate48;
		case 49: goto blockGate49;
		case 50: goto blockGate50;
		case 51: goto blockGate51;
		case 52: goto blockGate52;
		case 53: goto blockGate53;
		case 54: goto blockGate54;
		case 55:
		case 56: goto blockGate56;
		case 57: goto blockGate57;
		case 58: goto blockGate58;
		case 59: goto blockGate59;
		case 60:
		case 61: goto blockGate61;
		case 62: goto blockGate62;
		case 63:
		case 64: goto blockGate64;
		}
	blockInit:
		t->AdjustStackSize(4);
		t->CurrentLocalSlot(0) = 0;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		{
			uint32_t buf[2] = { 0, 1 };
			SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8c), -19, buf);
			t->CurrentLocalSlot(1) = (int)buf[0];
		}
	blockGate2:
		if (!gate(2))
			return;
		if (t->CurrentLocalSlot(1) == 0)
		{
			send280(0.6f, 0.5f);
			if (!gate(4))
				return;
		}
		else
		{
			send280(0.3f, 0.5f);
			if (!gate(3))
				return;
		}
		lf(2) = 0.3f;
		goto blockTimerA;
	blockGate3:
		if (!gate(3))
			return;
		lf(2) = 0.3f;
		goto blockTimerA;
	blockGate4:
		if (!gate(4))
			return;
		lf(2) = 0.3f;
	blockTimerA:
		if (lf(2) > 0.0f)
		{
			lf(2) = lf(2) - Scene::RealTimePassed;
			send27();
		}
		else
			goto blockBF7D;
	blockGate5:
		if (!gate(5))
			return;
		if (timerChecks())
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -28, nullptr);
			if (!gate(6))
				return;
			sleepTail(7);
			return;
		}
		goto blockTimerAExp;
	blockTimerAExp:
		goto blockChecksA;
	blockGate6:
		if (!gate(6))
			return;
		sleepTail(7);
		return;
	blockGate13:
		if (!gate(0xd))
			return;
		goto blockTimerA;
	blockChecksA:
		goto blockChecksAStart;
	blockGate8:
		if (!gate(8))
			return;
	blockChecksAStart:
		if (t->CurrentLocalSlot(1) == 0)
		{
			if (press7231(0xa0) != 0)
			{
				t->CurrentLocalSlot(0) = 1;
				goto blockBF7D;
			}
		}
		if (press7231(0xa8) != 0 && t->CurrentLocalSlot(1) != 0)
		{
			{
				const float one = 1.0f;
				uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
				SendScript(ParamNode(CacheScriptNode, 0x29c), -7, buf);
			}
			if (!gate(9))
				return;
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1ee, nullptr);
			if (!gate(10))
				return;
			SendScript(ParamNode(node, 0x30), -23, nullptr);
			if (!gate(11))
				return;
		}
		framePark(0xc);
		return;
	blockGate9:
		if (!gate(9))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
	blockGate10:
		if (!gate(10))
			return;
		SendScript(ParamNode(node, 0x30), -23, nullptr);
	blockGate11:
		if (!gate(11))
			return;
		framePark(0xc);
		return;
	blockBF7D:
		if (t->CurrentLocalSlot(0) != 0)
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -15, nullptr);
			if (!gate(14))
				return;
			sleepTail(15);
			return;
		}
		goto blockCycleB;
	blockGate14:
		if (!gate(14))
			return;
		sleepTail(15);
		return;
	blockGate16:
		if (!gate(0x10))
			return;
	blockCycleB:
		if (t->CurrentLocalSlot(1) == 0)
		{
			send280(0.45f, 4.5f);
			if (!gate(0x12))
				return;
		}
		else
		{
			send280(0.3f, 4.5f);
			if (!gate(0x11))
				return;
		}
		lf(2) = 1.0f;
		goto blockTimerB;
	blockGate17:
		if (!gate(0x11))
			return;
		lf(2) = 1.0f;
		goto blockTimerB;
	blockGate18:
		if (!gate(0x12))
			return;
		lf(2) = 1.0f;
	blockTimerB:
		if (lf(2) > 0.0f)
		{
			lf(2) = lf(2) - Scene::RealTimePassed;
			send27();
		}
		else
			goto blockChecksB;
	blockGate19:
		if (!gate(0x13))
			return;
		if (timerChecks())
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -28, nullptr);
			if (!gate(0x14))
				return;
			sleepTail(0x15);
			return;
		}
		goto blockChecksB;
	blockGate20:
		if (!gate(0x14))
			return;
		sleepTail(0x15);
		return;
	blockGate22:
		if (!gate(0x16))
			return;
	blockChecksB:
		if (t->CurrentLocalSlot(1) == 0)
		{
			if (press7231(0xa0) != 0)
			{
				t->CurrentLocalSlot(0) = 1;
				goto blockC3F7;
			}
		}
		if (press7231(0xa8) != 0 && t->CurrentLocalSlot(1) != 0)
		{
			{
				const float one = 1.0f;
				uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
				SendScript(ParamNode(CacheScriptNode, 0x29c), -7, buf);
			}
			if (!gate(0x17))
				return;
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1ee, nullptr);
			if (!gate(0x18))
				return;
			SendScript(ParamNode(node, 0x30), -23, nullptr);
			if (!gate(0x19))
				return;
		}
		framePark(0x1a);
		return;
	blockGate23:
		if (!gate(0x17))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
	blockGate24:
		if (!gate(0x18))
			return;
		SendScript(ParamNode(node, 0x30), -23, nullptr);
	blockGate25:
		if (!gate(0x19))
			return;
		framePark(0x1a);
		return;
	blockC3F7:
		if (t->CurrentLocalSlot(0) != 0)
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -15, nullptr);
			if (!gate(0x1c))
				return;
			sleepTail(0x1d);
			return;
		}
		goto blockCycleC;
	blockGate28:
		if (!gate(0x1c))
			return;
		sleepTail(0x1d);
		return;
	blockGate27:
		if (!gate(0x1b))
			return;
		goto blockTimerB;
	blockGate30:
		if (!gate(0x1e))
			return;
	blockCycleC:
		send280(0.0f, 1.0f);
		if (!gate(0x1f))
			return;
		lf(2) = 1.0f;
		goto blockTimerC;
	blockGate31:
		if (!gate(0x1f))
			return;
		lf(2) = 1.0f;
	blockTimerC:
		if (lf(2) > 0.0f)
		{
			lf(2) = lf(2) - Scene::RealTimePassed;
			send27();
		}
		else
			goto blockChecksC;
	blockGate32:
		if (!gate(0x20))
			return;
		if (timerChecks())
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -28, nullptr);
			if (!gate(0x21))
				return;
			sleepTail(0x22);
			return;
		}
		goto blockChecksC;
	blockGate33:
		if (!gate(0x21))
			return;
		sleepTail(0x22);
		return;
	blockGate35:
		if (!gate(0x23))
			return;
	blockChecksC:
		if (t->CurrentLocalSlot(1) == 0)
		{
			if (press7231(0xa0) != 0)
			{
				t->CurrentLocalSlot(0) = 1;
				goto blockC80F;
			}
		}
		if (press7231(0xa8) != 0 && t->CurrentLocalSlot(1) != 0)
		{
			{
				const float one = 1.0f;
				uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
				SendScript(ParamNode(CacheScriptNode, 0x29c), -7, buf);
			}
			if (!gate(0x24))
				return;
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1ee, nullptr);
			if (!gate(0x25))
				return;
			SendScript(ParamNode(node, 0x30), -23, nullptr);
			if (!gate(0x26))
				return;
		}
		framePark(0x27);
		return;
	blockGate36:
		if (!gate(0x24))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
	blockGate37:
		if (!gate(0x25))
			return;
		SendScript(ParamNode(node, 0x30), -23, nullptr);
	blockGate38:
		if (!gate(0x26))
			return;
		framePark(0x27);
		return;
	blockC80F:
		if (t->CurrentLocalSlot(0) != 0)
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -15, nullptr);
			if (!gate(0x29))
				return;
			sleepTail(0x2a);
			return;
		}
		goto blockCB13;
	blockGate41:
		if (!gate(0x29))
			return;
		sleepTail(0x2a);
		return;
	blockGate40:
		if (!gate(0x28))
			return;
		goto blockTimerC;
	blockGate43:
		if (!gate(0x2b))
			return;
	blockCB13:
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(CacheScriptNode, 0x280), -9, buf);
		}
	blockGate44:
		if (!gate(0x2c))
			return;
		framePark(0x2d);
		return;
	blockGate46:
		if (!gate(0x2e))
			return;
		{
			uint32_t buf[1] = { 1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
	blockGate47:
		if (!gate(0x2f))
			return;
		if (t->CurrentLocalSlot(1) == 0)
		{
			uint32_t poll34 = 0;
			PollEntityProp(ParamNode(CacheScriptNode, 0x390), 0x34, poll34);
			const float neg1 = -1.0f;
			uint32_t buf[5] = { poll34,
			                    *reinterpret_cast<const uint32_t*>(&neg1),
			                    ParamWord(CacheScriptNode, 0x2e0), 1, 1 };
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1c9, buf);
			if (!gate(0x34))
				return;
		}
		else
		{
			{
				uint32_t poll1E = 0;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				PollEntityProp(ParamNode(CacheScriptNode, 0x398), 0x1e, poll1E);
				t->CurrentLocalSlot(3) = (int)poll1E;
			}
			if (!gate(0x30))
				return;
			goto blockD2Poll0;
		}
		lf(2) = 15.0f;
		goto blockTimerD;
	blockGate48:
		if (!gate(0x30))
			return;
		goto blockD2Poll0;
	blockGate49:
		if (!gate(0x31))
			return;
		goto blockD2Poll0Second;
	blockGate50:
		if (!gate(0x32))
			return;
		goto blockD2Poll33;
	blockGate51:
		if (!gate(0x33))
			return;
		lf(2) = 15.0f;
		goto blockTimerD;
	blockGate52:
		if (!gate(0x34))
			return;
		lf(2) = 15.0f;
	blockTimerD:
		if (lf(2) > 0.0f)
		{
			if (t->CurrentLocalSlot(1) == 0)
				lf(2) = lf(2) - Scene::RealTimePassed;
			send27();
		}
		else
			goto blockChecksD;
	blockGate53:
		if (!gate(0x35))
			return;
		if (timerChecks())
		{
			SendScript(ParamNode(CacheScriptNode, 0x258), -28, nullptr);
			if (!gate(0x36))
				return;
			sleepTail(0x37);
			return;
		}
		goto blockChecksD;
	blockGate54:
		if (!gate(0x36))
			return;
		sleepTail(0x37);
		return;
	blockGate56:
		if (!gate(0x38))
			return;
	blockChecksD:
		if (t->CurrentLocalSlot(1) == 0)
		{
			if (press7231(0xa0) != 0)
				goto blockCFE;
		}
		if (press7231(0xa8) != 0 && t->CurrentLocalSlot(1) != 0)
		{
			{
				const float one = 1.0f;
				uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
				SendScript(ParamNode(CacheScriptNode, 0x29c), -7, buf);
			}
			if (!gate(0x39))
				return;
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1ee, nullptr);
			if (!gate(0x3a))
				return;
			SendScript(ParamNode(node, 0x30), -23, nullptr);
			if (!gate(0x3b))
				return;
		}
		framePark(0x3c);
		return;
	blockGate57:
		if (!gate(0x39))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
	blockGate58:
		if (!gate(0x3a))
			return;
		SendScript(ParamNode(node, 0x30), -23, nullptr);
	blockGate59:
		if (!gate(0x3b))
			return;
		framePark(0x3c);
		return;
	blockCFE:
		SendScript(ParamNode(CacheScriptNode, 0x258), -15, nullptr);
	blockGate62:
		if (!gate(0x3e))
			return;
		sleepTail(0x3f);
		return;
	blockGate61:
		if (!gate(0x3d))
			return;
		goto blockTimerD;
	blockGate64:
		if (!gate(0x40))
			return;
		popTail();
		return;
	blockD2Poll0:
		d2ScenePropTrigger(0);
		if (!gate(0x31))
			return;
		goto blockD2Poll0Second;
	blockD2Poll0Second:
		d2ScenePropTrigger(1);
		if (!gate(0x32))
			return;
		goto blockD2Poll33;
	blockD2Poll33:
	{
		uint32_t poll33 = 0;
		PollEntityProp(ParamNode(CacheScriptNode, 0x390), 0x33, poll33);
		const float neg1 = -1.0f;
		uint32_t buf[5] = { poll33,
		                    *reinterpret_cast<const uint32_t*>(&neg1),
		                    ParamWord(CacheScriptNode, 0x2e0), 1, 1 };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1c9, buf);
	}
		if (!gate(0x33))
			return;
		lf(2) = 15.0f;
		goto blockTimerD;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_realtime_input_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x7552C0 at 0x75DB88 in native ctor 0x75DB40.
		inst->SetField60(&Proc_7552C0);

		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0x8be, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xc81, nullptr, 0);
		inst->AddMember(0xc82, nullptr, 0);
		inst->AddMember(0xc83, nullptr, 0);
		inst->AddMember(0xc84, nullptr, 0);
		inst->AddMember(0xc85, nullptr, 0);
		inst->AddMember(0xc86, nullptr, 0);
		inst->AddMember(0xc87, nullptr, 0);
		inst->AddMember(0xc88, nullptr, 0);
		inst->AddMember(0xc89, nullptr, 0);
		inst->AddMember(0xc8a, nullptr, 0);
		inst->AddMember(0xc8b, nullptr, 0);
		inst->AddMember(0xc8c, nullptr, 0);
		inst->AddMember(0xc8d, nullptr, 0);
		inst->AddMember(0xc8e, nullptr, 0);
		inst->AddMember(0xc8f, nullptr, 0);
		inst->AddMember(0xc90, nullptr, 0);
		inst->AddMember(0xc91, nullptr, 0);
		inst->AddMember(0xc92, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xc94, nullptr, 0);
		inst->AddMember(0x947, nullptr, 0);
		inst->AddMember(0xc55, nullptr, 0);
		inst->AddMember(0xc56, nullptr, 0);
		inst->AddMember(0xc95, nullptr, 0);
		inst->AddMember(0xc96, nullptr, 0);
		inst->AddMember(0xc97, nullptr, 0);
		inst->AddMember(0xc98, nullptr, 0);
		inst->AddMember(0xc99, nullptr, 0);
		inst->AddMember(0xc9a, nullptr, 0);
		inst->AddMember(0xc59, nullptr, 0);
		inst->AddMember(0xc57, nullptr, 0);
		inst->AddMember(0xc58, nullptr, 0);
		inst->AddMember(0xc9b, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xc5d, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xc9e, nullptr, 0);
		inst->AddMember(0xc9f, nullptr, 0);
		inst->AddMember(0xca0, nullptr, 0);
		inst->AddMember(0xca1, nullptr, 0);
		inst->AddMember(0xca2, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0x915, (char*)"true", 0);
		inst->AddMember(0xca5, nullptr, 0);
		inst->AddMember(0xca6, nullptr, 0);
		inst->AddMember(0x6c7, (char*)"false", 0);
		inst->AddMember(0xca7, (char*)"false", 0);
		inst->AddMember(0x944, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x75DB40
		//	(field_60 0x7552C0 above): all 35 methods and all
		//	44 locals, in native order.
		inst->AddMethod(0x13b, &Proc_7552C0, &State_75D7E0);
		inst->AddMethod(0x13c, &Proc_7552C0, &State_755330);
		inst->AddMethod(0x13d, &Proc_759DC0, &State_75B630);
		inst->AddMethod(0x36b, &Proc_7552C0, &State_7553C0);
		inst->AddMethod(0x3a1, &Proc_7563F0, &State_75D820);
		inst->AddMethod(0x3a1, &Proc_758D60, &State_759CA0);
		inst->AddMethod(0x3a4, &Proc_7563F0, &State_75D880);
		inst->AddMethod(0x3a4, &Proc_758D60, &State_759BF0);
		inst->AddMethod(0x3d1, &Proc_7563F0, &State_75DA00);
		inst->AddMethod(0x3e0, &Proc_7563F0, &State_75DA60);
		inst->AddMethod(0x3ed, &Proc_7552C0, &State_7563D0);
		inst->AddMethod(0x3ee, &Proc_7552C0, &State_755390);
		inst->AddMethod(0x3ef, &Proc_75B6D0, &State_75BBA0);
		inst->AddMethod(0x3ef, &Proc_755550, &State_75D5F0);
		inst->AddMethod(0x3ef, &Proc_756FF0, &State_758120);
		inst->AddMethod(0x3ef, &Proc_758350, &State_7587D0);
		inst->AddMethod(0x3ef, &Proc_756640, &State_756BA0);
		inst->AddMethod(0x3ef, &Proc_758890, &State_758C50);
		inst->AddMethod(0x3ef, &Proc_75BD00, &State_75D510);
		inst->AddMethod(0x3ef, &Proc_7563F0, &State_7564E0);
		inst->AddMethod(0x3ef, &Proc_758D60, &State_759C50);
		inst->AddMethod(0x3ef, &Proc_7553F0, &State_759D00);
		inst->AddMethod(0x3ef, &Proc_759DC0, &State_75B190);
		inst->AddMethod(0x3f0, &Proc_7563F0, &State_756500);
		inst->AddMethod(0x3f1, &Proc_75BD00, &State_75D430);
		inst->AddMethod(0x3f1, &Proc_7563F0, &State_75D8E0);
		inst->AddMethod(0x3f2, &Proc_758350, &State_758780);
		inst->AddMethod(0x3f2, &Proc_758890, &State_758D10);
		inst->AddMethod(0x3f2, &Proc_7563F0, &State_756550);
		inst->AddMethod(0x3f3, &Proc_7563F0, &State_75D940);
		inst->AddMethod(0x3f4, &Proc_7563F0, &State_75D9A0);
		inst->AddMethod(0x3f5, &Proc_75BD00, &State_75D490);
		inst->AddMethod(0x3f5, &Proc_7563F0, &State_75DAC0);
		inst->AddMethod(0x3f6, &Proc_7563F0, &State_7565A0);
		inst->AddMethod(0x3f7, &Proc_7563F0, &State_7565F0);

		inst->AddLocal(&Proc_7552C0, nullptr);
		inst->AddLocal(&Proc_7563F0, tINTEGER);
		inst->AddLocal(&Proc_756640, tNUMBER);
		inst->AddLocal(&Proc_756640, tTRUTH);
		inst->AddLocal(&Proc_756FF0, tNUMBER);
		inst->AddLocal(&Proc_756FF0, tEntity);
		inst->AddLocal(&Proc_756FF0, tEntity);
		inst->AddLocal(&Proc_756FF0, tQUATERNION);
		inst->AddLocal(&Proc_756FF0, tQUATERNION);
		inst->AddLocal(&Proc_756FF0, tNUMBER);
		inst->AddLocal(&Proc_756FF0, tNUMBER);
		inst->AddLocal(&Proc_756FF0, tTRUTH);
		inst->AddLocal(&Proc_756FF0, tNUMBER);
		inst->AddLocal(&Proc_756FF0, tNUMBER);
		inst->AddLocal(&Proc_756FF0, tTRUTH);
		inst->AddLocal(&Proc_758350, tEntity);
		inst->AddLocal(&Proc_758890, tEntity);
		inst->AddLocal(&Proc_758D60, tTRUTH);
		inst->AddLocal(&Proc_758D60, tNUMBER);
		inst->AddLocal(&Proc_758D60, tTRUTH);
		inst->AddLocal(&Proc_7553F0, nullptr);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tTRUTH);
		inst->AddLocal(&Proc_759DC0, tTRUTH);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_759DC0, tINTEGER);
		inst->AddLocal(&Proc_759DC0, tNUMBER);
		inst->AddLocal(&Proc_75B6D0, tTRUTH);
		inst->AddLocal(&Proc_75BD00, tTRUTH);
		inst->AddLocal(&Proc_75BD00, tTRUTH);
		inst->AddLocal(&Proc_75BD00, tNUMBER);
		inst->AddLocal(&Proc_75BD00, tINTEGER);
		inst->AddLocal(&Proc_755550, nullptr);
		inst->AddLocal(&Proc_75D760, tNUMBER);
		inst->AddLocal(&Proc_75D760, tINTEGER);
		inst->AddLocal(&Proc_75D760, tTRUTH);

		inst->CalculateSize();

		return inst;
	};
};

master_control_realtime_input_ctrl::Create();
