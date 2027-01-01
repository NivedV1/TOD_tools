// master_control_select_powerup_ctrl script class.
//
// Native ctor 0x782420 in TOD-GOG.exe (objdump: the
// "master_control_select_powerup_ctrl" string at 0x9C7130 is
// pushed at 0x78244B and Scriptbaked ctor 0x48A530 is called at
// 0x782452 with ("master_control_select_powerup_ctrl" @0x9C7130,
// "Node" @0x9BDE64, 0, 1)); field_60 is stored at 0x78246B:
// movl $0x77EC90,0x60(%esi)). Then 9 AddMember calls (0x48AF10;
// order/defaults unchanged below), 9 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 28 AddLocal
// calls (0x48A700; push order is type, proc). Local types are
// the DataType* globals the ctor loads: [0xA3CEC0]=tNUMBER,
// [0xA3CEB8]=tINTEGER, [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity,
// [0xA3CE98]=tQUATERNION; an immediate 0 is passed null.
//
// Registration shape: 9 methods (0x11e, 0x11f, 0x13a, 0x13c,
// 0x13d, 0x1d7, 0x39c, 0x39d, 0x39e). Unique thread handlers
// (4): 0x77EC90 (field_60; methods 0x13a/0x13c/0x13d/0x1d7),
// 0x77EE20 (0x11e), 0x77EE70 (0x11f/0x39c/0x39d), 0x780280
// (0x39e); local-only procs: 0x781750 (x3 locals, installed by
// the 0x39c state), 0x77EFB0 (x12), 0x781F50 (x1, 0x39d state),
// 0x7814B0 (x1, 0x39e state's fallback install). The 0x11e/
// 0x11f states swap the 77EE20/77EE70 park threads via
// StoreMethodInformation phase -1 (@0x48CDF0, script
// GlobalScriptsArray[217] @[0xA3BB08]); 0x13a installs 77EE20
// on the 77EC90 thread via phase 0 (@0x48CE10).
//
// Ported below (2026-12-15): Proc_77EC90 (field_60) with
// State_77EF10 (0x13a), State_77ED00 (0x13c), State_77EDB0
// (0x13d) and State_77ED60 (0x1d7); Proc_77EE20 with
// State_77EF80 (0x11e); Proc_77EE70 with State_77EEE0 (0x11f)
// and State_7823B0 (0x39c) / State_7823E0 (0x39d); Proc_780280
// (the 0x39e thread) with State_7822D0; and the local procs
// Proc_7814B0, Proc_781F50, Proc_781750 and Proc_77EFB0. All 9
// methods and 28 locals are registered in Create() in native
// ctor order. Purpose of the script: the powerup-select
// camera hook on a Node -- it resolves the scene's
// "SubMapCamPos" node into params[0x28], clears it on unload,
// and runs the quaternion-camera select machines
// (Proc_781750/Proc_77EFB0/Proc_780280/Proc_781F50) that
// accumulate yaw/pitch angles from the frame node's
// params[0xC]/[0x10] input vector and fire the resulting
// rotation quaternion at the Cache260 camera node while
// ramping SoundSlot::TimePitchFactor. Native code
// dereferences the current node and params unchecked; null
// guards here are port-side.
#include <cstddef>
#include <cstdint>
#include <cstring>

class master_control_select_powerup_ctrl : public Scriptbaked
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
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Purpose: native 0x869E60 thunk -- direct script send
	// node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args)
	// (master_control idiom).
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
	// Purpose: AddScriptProperty (@0x869EA0) with port-side null
	// guards (master_control_realtime_input_ctrl precedent).
	static void AddProp_869EA0(Node* node, int propertyIndex, const uint32_t* value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, value);
	}
	// Purpose: FindNode_Impl (@0x88EB60) "SubMapCamPos" on the
	// node's scene (GetScene @0x88C570); returns the raw found
	// word (0 when the scene lookup fails port-side).
	static uint32_t FindSubMapCamPos(Node* node)
	{
		Node* const scene = SceneNode(node);
		if (!scene)
			return 0;
		int fa[2] = { 0, (int)(uintptr_t)"SubMapCamPos" };
		scene->FindNode_Impl(fa);
		return (uint32_t)fa[0];
	}
	// Purpose: the Cache params[0x260] node's params[0x14]
	// camera node (Proc_7814B0's send/trigger target).
	static Node* Cache260Node14()
	{
		return ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
	}
	// Purpose: a raw local-slot word as a live node pointer
	// (port-side registration guard; native dereferences
	// unchecked).
	static Node* LocalNode(ScriptThread* t, const int index)
	{
		Node* const node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(index);
		return IsRegisteredNode(node) ? node : nullptr;
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		SetParamWord(node, byteOffset, *reinterpret_cast<const uint32_t*>(&value));
	}
	// Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	// master_control_realtime_input_ctrl Helper_465AA0 copy) and
	// its cosine partner @0x4659A0 (sin(x + pi/2)), used by the
	// quaternion axis-angle constructions in Proc_77EFB0 and
	// Proc_780280 below.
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
	// Purpose: the [0.01f, 1.0f] clamp the pitch-ramp loops
	// apply to the frame node's params[0x24] pitch factor
	// (constants @0x9B342C/@0x9B33EC; native comiss pattern:
	// v < 0.01f -> 0.01f, v > 1.0f -> 1.0f, else v).
	static float ClampPitch01(const float v)
	{
		if (!(0.01f <= v))
			return 0.01f;
		if (v > 1.0f)
			return 1.0f;
		return v;
	}
	// Purpose: native 0x869E80 thunk -- one-word property poll
	// m_ScriptEntity->Script->GetEntityPropertyValue (the
	// realtime-input PollEntityProp precedent).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	// Purpose: four-word property poll via @0x869E80 (zero-fill
	// out4, then poll) -- the quaternion/vector property reads
	// (property 2 on the camera node) in Proc_77EFB0/780280.
	static void PollVec4_869E80(Node* node, uint32_t propertyIndex, uint32_t* out4)
	{
		out4[0] = out4[1] = out4[2] = out4[3] = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out4);
	}
	// Purpose: the Cache254 params[0x3C] node's params[0x58]
	// node and its current SoundEmitter sound slot
	// ([node58+0x60] = SoundEmitter::m_SoundSlot, read raw by
	// the native chains @0x77F554/@0x77F6F3). Used by
	// Proc_77EFB0's 0x397/0x398 and 0x171/0x394 triggers.
	static Node* Cache254Node3C58()
	{
		return ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0x58);
	}
	static Node* Cache254Node58Slot()
	{
		Node* const emitter = Cache254Node3C58();
		if (!emitter)
			return nullptr;
		Node* const slot = (Node*)static_cast<SoundEmitter*>(emitter)->m_SoundSlot;
		return IsRegisteredNode(slot) ? slot : nullptr;
	}
	// Purpose: the quaternion product the select machines
	// fire at the camera node, transcribed from the native
	// SSE blocks (@0x77F974 in Proc_77EFB0, @0x7806C6 and
	// @0x780C47 in Proc_780280 -- same codegen shape as the
	// realtime-input Proc_756FF0 block): with
	// p0=sB*cA, p1=cB*sA, p2=sA*sB, p3=cB*cA from the
	// half-angles (angA=-0.5*angleA, angB=-0.5*angleB), the
	// result is q1 (the polled property quaternion)
	// premultiplied by the axis-angle quaternion, i.e.
	// r = q1 * p componentwise as written out below.
	static void QuatProduct(const float q1x, const float q1y, const float q1z, const float q1w,
	                        const float angA, const float angB, float out4[4])
	{
		const float cA = Helper_4659A0(angA);
		const float sA = Helper_465AA0(angA);
		const float cB = Helper_4659A0(angB);
		const float sB = Helper_465AA0(angB);
		const float p0 = sB * cA;
		const float p1 = cB * sA;
		const float p2 = sA * sB;
		const float p3 = cB * cA;
		out4[0] = p3 * q1x + q1w * p0 + (q1z * p1 - p2 * q1y);
		out4[1] = q1y * p3 + p1 * q1w + (p2 * q1x - q1z * p0);
		out4[2] = q1z * p3 + p2 * q1w + (q1y * p0 - p1 * q1x);
		out4[3] = q1w * p3 - (q1x * p0 + q1z * p2 + q1y * p1);
	}

	// Native 0x77EC90 (field_60; thread handler for methods
	// 0x13a/0x13c/0x13d/0x1d7, AddLocal x1 null),
	// 0x77EC90-0x77ECF0 ret (tail jmp 0x48E470 on pop), int3
	// pad to 0x77ED00; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state), no AdjustStackSize (null local).
	// Purpose: the idle park for the select-powerup node
	// between SubMapCamPos resolves. state 0: park. states
	// 1/2: saved-callstack gate index 2 (0x48E8F0); -1 -> pop
	// tail, 1 -> plain ret, else park. state >2: pop tail.
	// Park @0x77ECC0: state=1, clear SleepRealTime/set
	// Sleeping, deadline -1 at [thread+0x2C] (the dead
	// bit-25 GetSceneTime call is discarded;
	// MarkSleepingNoFrameWait precedent).
	static void Proc_77EC90(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x77EC90\n");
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

	// Native 0x77EE70 (thread handler for methods
	// 0x11f/0x39c/0x39d, AddLocal x1 null), 0x77EE70-0x77EED0
	// ret (tail jmp 0x48E470 on pop), int3 pad to 0x77EEE0.
	// Purpose: the sibling park thread to 0x77EC90 (identical
	// shape: no AdjustStackSize, gate 2 on states 1/2, park
	// tail at 0x77EEA0) -- the 0x11e state installs it and
	// Proc_7814B0 hands the frame back to it.
	static void Proc_77EE70(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x77EE70\n");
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

	// Native 0x77EE20 (thread handler for method 0x11e,
	// AddLocal x1 null; also installed by the 0x13a state),
	// 0x77EE20-0x77EE6E ret (tail jmp 0x48E470 on pop), int3
	// pad to 0x77EE70. Purpose: the sleep-then-finish park --
	// state 0 sets state=1 and SetSleepTime(-1.0f,false)
	// (@0x48F2E0) then returns; states 1/2 pop the thread
	// unless gate 2 (0x48E8F0) returns 1 (plain ret), and pop
	// immediately when no callstack is saved.
	static void Proc_77EE20(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x77EE20\n");
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->SetCurrentStackState(1);
			t->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
		}
		t->PopFromCallstack();
	}

	// Native 0x7814B0 (local-only proc installed by the 0x39e
	// state's fallback Store; AddLocal x1 tEntity),
	// 0x7814B0-0x78172A ret, jump table @0x78172C states 0..6
	// -> 7814E3, 781560, 7815A0, 7815EF, 78162E, 7816CB,
	// 7816FE (read from the table dwords); int3 pad to
	// 0x781750. ebp = frame node, ebx = its params,
	// edi = &local0. Purpose: the short powerup-select camera
	// driver -- state 0 loads local0 from the Cache260
	// params[0x14] node's params[0xC]; when set it sends -9
	// {frame params[0x20], frame params[0x1C]} to that camera
	// node, triggers 0x1BB on local0, polls its property
	// 0xBEE (@0x86A6A0), writes it back as property 2
	// (@0x869EA0), triggers 0x164, sends -18 (nullptr), then
	// (the word==0 path joins here) journals the Cache node
	// 0x1F9/0x1FA, clears Cache params[0x864], sets
	// params[0x868]=1, sends -15 {1.0f,0.1f} to the Cache
	// params[0x280] node, and reinstalls this proc on the
	// Proc_77EE70 park thread via StoreMethodInformation
	// phase -1 (@0x48CDF0, GlobalScriptsArray[217]). Gates
	// 1..6 interleave (-1 -> pop dec1, 1 -> plain ret).
	static void Proc_7814B0(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x7814B0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t pollWord = 0;
		uint32_t sendBuf[2] = { 0, 0 };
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
		if (state < 0 || state > 6)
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
		}
	blockInit:
		t->AdjustStackSize(1);
		t->CurrentLocalSlot(0) = (int)ParamWord(Cache260Node14(), 0xc);
		if (t->CurrentLocalSlot(0) == 0)
			goto blockCommon;
		sendBuf[0] = ParamWord(node, 0x20);
		sendBuf[1] = ParamWord(node, 0x1c);
		SendScript(Cache260Node14(), -9, sendBuf);
	blockGate1:
		if (!gate(1))
			return;
		if (Node* const local0 = LocalNode(t, 0))
			local0->TriggerGlobalScript(0x1bb, nullptr);
	blockGate2:
		if (!gate(2))
			return;
		if (Node* const local0 = LocalNode(t, 0))
		{
			local0->GetScriptEntityPropertyValue(0xbee, (uint8_t*)&pollWord);
			AddProp_869EA0(local0, 2, &pollWord);
			local0->TriggerGlobalScript(0x164, nullptr);
		}
	blockGate3:
		if (!gate(3))
			return;
		SendScript(Cache260Node14(), -18, nullptr);
	blockGate4:
		if (!gate(4))
			return;
	blockCommon:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		sendBuf[0] = 0x3f800000u; // 1.0f (@0x9B33EC)
		sendBuf[1] = 0x3dcccccdu; // 0.1f (@0x9B38F4)
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, sendBuf);
	blockGate5:
		if (!gate(5))
			return;
		t->StoreMethodInformation(&Proc_7814B0, -1, &Proc_77EE70, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
	blockGate6:
		if (!gate(6))
			return;
		popTail();
	}

	// Native 0x77EFB0 (local-only proc installed by
	// Proc_781750's Store; AddLocal x12: NUMBER, TRUTH, Entity,
	// QUATERNION x2, NUMBER, TRUTH, NUMBER, NUMBER, NUMBER,
	// TRUTH, INTEGER -- 18 stack words), 0x77EFB0-0x780214
	// ret, jump table @0x780218 states 0..0x19 (25) ->
	// 77EFE9, 77F1A0, 77F25C, 77F6D1, 77F75A, 77FDE3, 77FE14,
	// 77FE6D, 77FEC5, 77FF1C, 77FF72, 77F285 x2, 77F330,
	// 77F371, 77F3F5, 77F456, 77F4D2, 77F532, 77F5BB, 77FFD1
	// x2, 780029, 7800A0, 7800F7, 780129 (read from the table
	// dwords); exits through @0x78015B delay / @0x780143 pop.
	// Stack-word locals: W0 NUMBER (init 0), W1 TRUTH (init
	// 0), W2 Entity camera node, W3..W6 quaternion A,
	// W7..W10 quaternion B (both identity-init), W11 NUMBER
	// rate 1.5, W12 TRUTH active flag, W13 NUMBER angleA,
	// W14 NUMBER angleB, W15 NUMBER idle timer (init 2.5),
	// W16 TRUTH timer-started flag, W17 INTEGER deadline.
	// Purpose: the main powerup-select rotation driver --
	// state 0 Adjust(18), seeds both quaternions identity,
	// W2 = Cache260 params[0x14] node's params[0xC] node,
	// polls its property 0x1B and sends -8 {node14
	// params[0x8], poll, 0.2, 0.2, 0.4} to that camera node;
	// polls property 2 into quaternion A, sets rate/idle,
	// sends -44 to the Cache254 params[0x3C] node. Each
	// re-entry (park state 11, gate 12) dispatches on frame
	// params[0x4]: clear -> the 77F2B2 branch (send -8 again
	// with params[0x1C], trigger 0x1BB, write quaternion A
	// back as property 2, send -18, Cache 1F9/1FA + sends
	// -10/-15, trigger 0x397 on the Cache254-58 emitter and
	// 0x398 on its m_SoundSlot, arm W17 = sceneTime+100);
	// set -> the 77F5EF timer branch (params[0x24] pitch
	// decay by RealTimePassed, TimePitchFactor update,
	// triggers 0x171/0x394). Both join the quaternion block:
	// nonzero params[0xC]/[0x10] input accumulates angleA
	// (y*1.5*dt) and angleB (clamped +-1.4, x*1.5*dt), idle
	// accumulates W15 (after 4s the active flag auto-rotates
	// angleA by rate*dt); the product quaternion is fired
	// via TriggerGlobalScript 0x1C1 {r0..r3,2}, then 0x395,
	// sends -15/-10 {RealTimePassed} to the Cache260 nodes,
	// polls property 4/0 -> 0x396 x2, and frame-parks at
	// state 11. The wait tail (W17 > scene time) parks at
	// state 20 with params[0x24] eased toward 1; on expiry
	// it sends -45, resets TimePitchFactor to 1.0f, fires
	// 0x399 (property 4) / 0x392 (property 0), reinstalls
	// this proc on Proc_77EE70, and pops (StackSize -= 18).
	static void Proc_77EFB0(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x77EFB0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t buf5[5] = { 0, 0, 0, 0, 0 };
		uint32_t buf2_[2] = { 0, 0 };
		uint32_t buf1_[1] = { 0 };
		uint32_t pollWords[4] = { 0, 0, 0, 0 };
		uint32_t pollWord = 0;
		float quatOut[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float axisX = 0.0f;
		float axisY = 0.0f;
		float pitchV = 0.0f;
		Node* slot58 = nullptr;
		auto popTail = [&]() {
			for (int i = 0; i < 18; ++i)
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
		auto cacheJournal = [&](const uint32_t marker) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(marker);
		};
		if (state < 0 || state > 25)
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
		case 4: goto blockGate4Check;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11:
		case 12: goto blockGate12;
		case 13: goto blockGate13;
		case 14: goto blockGate14;
		case 15: goto blockGate15;
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20:
		case 21: goto blockGate21;
		case 22: goto blockGate22;
		case 23: goto blockGate23;
		case 24: goto blockGate24;
		case 25: goto blockGate25;
		}
	blockInit:
		t->AdjustStackSize(18);
		lf(3) = 0.0f; lf(4) = 0.0f; lf(5) = 0.0f; lf(6) = 1.0f;
		lf(7) = 0.0f; lf(8) = 0.0f; lf(9) = 0.0f; lf(10) = 1.0f;
		lf(0) = 0.0f;
		t->CurrentLocalSlot(1) = 0;
		t->CurrentLocalSlot(2) = (int)ParamWord(Cache260Node14(), 0xc);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, ParamWord(Cache260Node14(), 0x10));
		PollEntityProp(LocalNode(t, 2), 0x1b, pollWord);
		{
			const float s02 = 0.2f;
			const float s04 = 0.4f;
			buf5[0] = ParamWord(Cache260Node14(), 0x8);
			buf5[1] = pollWord;
			buf5[2] = *reinterpret_cast<const uint32_t*>(&s02);
			buf5[3] = buf5[2];
			buf5[4] = *reinterpret_cast<const uint32_t*>(&s04);
		}
		SendScript(Cache260Node14(), -8, buf5);
	blockGate1:
		if (!gate(1))
			return;
		PollVec4_869E80(LocalNode(t, 2), 2, pollWords);
		lf(3) = *reinterpret_cast<const float*>(&pollWords[0]);
		lf(4) = *reinterpret_cast<const float*>(&pollWords[1]);
		lf(5) = *reinterpret_cast<const float*>(&pollWords[2]);
		lf(6) = *reinterpret_cast<const float*>(&pollWords[3]);
		lf(11) = 1.5f;
		lf(14) = 0.0f;
		lf(15) = 2.5f;
		t->CurrentLocalSlot(12) = 0;
		t->CurrentLocalSlot(16) = 0;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -44, nullptr);
	blockGate2:
		if (!gate(2))
			return;
		goto blockDispatch;
	blockGate12:
		if (!gate(12))
			return;
	blockDispatch:
		if (ParamWord(node, 0x4) != 0)
			goto blockTimerBranch;
		{
			const float s02 = 0.2f;
			const float s04 = 0.4f;
			buf5[0] = ParamWord(Cache260Node14(), 0x8);
			buf5[1] = ParamWord(node, 0x1c);
			buf5[2] = *reinterpret_cast<const uint32_t*>(&s02);
			buf5[3] = buf5[2];
			buf5[4] = *reinterpret_cast<const uint32_t*>(&s04);
		}
		SendScript(Cache260Node14(), -8, buf5);
	blockGate13:
		if (!gate(13))
			return;
		if (Node* const local2 = LocalNode(t, 2))
			local2->TriggerGlobalScript(0x1bb, nullptr);
	blockGate14:
		if (!gate(14))
			return;
		buf2_[0] = (uint32_t)t->CurrentLocalSlot(3);
		buf2_[1] = (uint32_t)t->CurrentLocalSlot(4);
		{
			uint32_t addBuf[4] = { buf2_[0], buf2_[1],
			                       (uint32_t)t->CurrentLocalSlot(5),
			                       (uint32_t)t->CurrentLocalSlot(6) };
			AddProp_869EA0(LocalNode(t, 2), 2, addBuf);
		}
		SendScript(Cache260Node14(), -18, nullptr);
	blockGate15:
		if (!gate(15))
			return;
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
	blockGate16:
		if (!gate(16))
			return;
		cacheJournal(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		buf2_[0] = ParamWord(node, 0x18);
		{
			const float s01 = 0.1f;
			buf2_[1] = *reinterpret_cast<const uint32_t*>(&s01);
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf2_);
	blockGate17:
		if (!gate(17))
			return;
		if (Node* const node58 = Cache254Node3C58())
			node58->TriggerGlobalScript(0x397, nullptr);
	blockGate18:
		if (!gate(18))
			return;
		slot58 = Cache254Node58Slot();
		if (slot58)
		{
			slot58->TriggerGlobalScript(0x398, nullptr);
			goto blockGate19;
		}
		goto blockWaitSet;
	blockGate19:
		if (!gate(19))
			return;
	blockWaitSet:
		t->CurrentLocalSlot(17) = t->GetSceneTime() + 100;
		goto blockWaitCmp;
	blockTimerBranch:
		if (t->CurrentLocalSlot(16) != 0)
			goto blockTimerStarted;
		if (node)
			node->_86B4B0(6);
		pitchV = ParamFloat(node, 0x24) - Scene::RealTimePassed;
		SetParamFloat(node, 0x24, pitchV);
		if (0.2f > pitchV)
			t->CurrentLocalSlot(16) = 1;
		pitchV = ClampPitch01(pitchV);
		if (node)
			node->_86B4B0(6);
		SetParamFloat(node, 0x24, pitchV);
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = pitchV;
		goto blockQuat;
	blockTimerStarted:
		if (Node* const node58 = Cache254Node3C58())
			node58->TriggerGlobalScript(0x171, nullptr);
	blockGate3:
		if (!gate(3))
			return;
		slot58 = Cache254Node58Slot();
		if (slot58)
		{
			slot58->TriggerGlobalScript(0x394, nullptr);
			goto blockGate4Check;
		}
		goto blockQuat;
	blockGate4Check:
		if (!gate(4))
			return;
	blockQuat:
		axisX = ParamFloat(node, 0xc);
		axisY = ParamFloat(node, 0x10);
		if (axisX != 0.0f || axisY != 0.0f)
		{
			t->CurrentLocalSlot(12) = 0;
			lf(13) = lf(13) + axisY * Scene::RealTimePassed * 1.5f;
			{
				float nb = axisX * Scene::RealTimePassed * 1.5f + lf(14);
				if (nb < -1.4f)
					nb = -1.4f;
				else if (nb > 1.4f)
					nb = 1.4f;
				lf(14) = nb;
			}
			lf(15) = 0.0f;
		}
		else
		{
			lf(15) = lf(15) + Scene::RealTimePassed;
			if (lf(15) > 4.0f && t->CurrentLocalSlot(12) == 0)
				t->CurrentLocalSlot(12) = 1;
		}
		if (t->CurrentLocalSlot(12) != 0)
			lf(13) = lf(13) + lf(11) * Scene::RealTimePassed;
		QuatProduct(lf(3), lf(4), lf(5), lf(6), lf(13) * -0.5f, lf(14) * -0.5f, quatOut);
		{
			uint32_t buf[5] = { *reinterpret_cast<const uint32_t*>(&quatOut[0]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[1]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[2]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[3]), 2 };
			if (Node* const local2 = LocalNode(t, 2))
				local2->TriggerGlobalScript(0x1c1, buf);
		}
	blockGate5:
		if (!gate(5))
			return;
		if (Node* const local2 = LocalNode(t, 2))
			local2->TriggerGlobalScript(0x395, nullptr);
	blockGate6:
		if (!gate(6))
			return;
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		SendScript(Cache260Node14(), -15, buf1_);
	blockGate7:
		if (!gate(7))
			return;
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf1_);
	blockGate8:
		if (!gate(8))
			return;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x396, nullptr);
	blockGate9:
		if (!gate(9))
			return;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 0, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x396, nullptr);
	blockGate10:
		if (!gate(10))
			return;
		framePark(11);
		return;
	blockGate21:
		if (!gate(21))
			return;
	blockWaitCmp:
		if ((uint32_t)t->CurrentLocalSlot(17) > (uint32_t)t->GetSceneTime())
			goto blockDelay;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
	blockGate22:
		if (!gate(22))
			return;
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = 1.0f;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x399, nullptr);
	blockGate23:
		if (!gate(23))
			return;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 0, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x392, nullptr);
	blockGate24:
		if (!gate(24))
			return;
		t->StoreMethodInformation(&Proc_77EFB0, -1, &Proc_77EE70, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
	blockGate25:
		if (!gate(25))
			return;
		popTail();
		return;
	blockDelay:
		if (node)
			node->_86B4B0(6);
		pitchV = (ParamFloat(node, 0x24) + 1.0f) * 0.5f;
		SetParamFloat(node, 0x24, pitchV);
		if (node)
			node->_86B4B0(6);
		pitchV = ClampPitch01(pitchV);
		SetParamFloat(node, 0x24, pitchV);
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = pitchV;
		framePark(20);
	}

	// Native 0x780280 (thread handler for method 0x39e,
	// AddLocal x8: NUMBER, Entity, QUATERNION, NUMBER x4,
	// QUATERNION -- 14 stack words), 0x780280-0x781437 ret,
	// jump table @0x781450 states 0..0x16 (22) -> 7802B9,
	// 7804B1, 7806A4 x2, 780B72, 7810B6, 7810E7, 781140,
	// 781198, 7811EF, 780BDB x2, 7805E5, 78062C, 780673,
	// 781220 x2, 781262, 7812BB, 781313, 78136A, 7813B8 x2
	// (read from the table dwords). Stack-word locals:
	// W0 NUMBER (init 0), W1 Entity camera node (Cache260
	// params[0x14] node's params[0xC]), W2..W5 quaternion A
	// (identity-init, unused by the triggers), W6 NUMBER
	// angle rate (init 0.1), W7 NUMBER angleA, W8 NUMBER
	// angleB (init -0.6, or 0.2 when the params[0x8] node
	// passes the Cache params[0xCC] HasPropertyId check and
	// polls property 0 == 1), W9 NUMBER (init 2.5), W10..W13
	// quaternion B (re-polled from property 0xBEE each entry).
	// Purpose: the 0x39e powerup-select rotation variant --
	// state 0 Adjust(14), seeds quaternions, caches the
	// Cache260 camera node's params[0x8] word into frame
	// params[0x1C]/[0x20] when it differs from params[0x28]
	// (journals 4/5). When params[0x28]==0 and W1 is set:
	// poll W1 property 0x1B, send -9 {params[0x8], poll} to
	// the camera node, seed the angle locals, run the
	// HasPropertyId check, then poll property 0xBEE into
	// quaternion B and fire the product via trigger 0x39A
	// (4 words); advance angleA by rate*dt, and unless
	// Cache254 params[0xB0] is set or W1 is clear, fire the
	// product again via 0x1C1 {r0..r3,2} + 0x395, sends
	// -15/-10 {RealTimePassed}, poll 4 -> 0x396, park state
	// 10. The params[0x28]!=0 (or W1==0) path sends -9
	// {params[0x28],0}, -10, -11, then the common loop:
	// Cache254 params[0xB0] set -> park state 21; else
	// params[0x28] set -> trigger 0x39B {RealTimePassed} on
	// it plus the -15/-10/0x396 tail and park 21; else sleep
	// at state 15. Pop tail decrements all 14 words.
	static void Proc_780280(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x780280\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t buf2_[2] = { 0, 0 };
		uint32_t buf1_[1] = { 0 };
		uint32_t pollWords[4] = { 0, 0, 0, 0 };
		uint32_t pollWord = 0;
		uint32_t tmpWord = 0;
		float quatOut[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		Node* node8 = nullptr;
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
		if (state < 0 || state > 22)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2:
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10:
		case 11: goto blockGate11;
		case 12: goto blockGate12;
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
		}
	blockInit:
		t->AdjustStackSize(14);
		lf(2) = 0.0f; lf(3) = 0.0f; lf(4) = 0.0f; lf(5) = 1.0f;
		lf(10) = 0.0f; lf(11) = 0.0f; lf(12) = 0.0f; lf(13) = 1.0f;
		lf(0) = 0.0f;
		t->CurrentLocalSlot(1) = (int)ParamWord(Cache260Node14(), 0xc);
		tmpWord = ParamWord(Cache260Node14(), 0x8);
		if (tmpWord != ParamWord(node, 0x28))
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, tmpWord);
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x20, ParamWord(Cache260Node14(), 0x8));
		}
		if (ParamWord(node, 0x28) != 0)
			goto blockB;
		if (t->CurrentLocalSlot(1) == 0)
			goto blockB;
		PollEntityProp(LocalNode(t, 1), 0x1b, pollWord);
		buf2_[0] = tmpWord;
		buf2_[1] = pollWord;
		SendScript(Cache260Node14(), -9, buf2_);
	blockGate1:
		if (!gate(1))
			return;
		lf(6) = 0.1f;
		lf(7) = 0.0f;
		lf(8) = -0.6f;
		lf(9) = 2.5f;
		node8 = IsRegisteredNode((Node*)(uintptr_t)ParamWord(Cache260Node14(), 0x8))
			? (Node*)(uintptr_t)ParamWord(Cache260Node14(), 0x8) : nullptr;
		if (node8 && node8->m_ScriptEntity)
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			node8->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				PollEntityProp(node8, 0, pollWord);
				if (pollWord == 1)
					lf(8) = 0.2f;
			}
		}
		goto blockQuat1;
	blockGate3:
		if (!gate(3))
			return;
	blockQuat1:
		if (t->CurrentLocalSlot(1) == 0)
		{
			framePark(2);
			return;
		}
		if (Node* const local1 = LocalNode(t, 1))
			local1->GetScriptEntityPropertyValue(0xbee, (uint8_t*)pollWords);
		lf(10) = *reinterpret_cast<const float*>(&pollWords[0]);
		lf(11) = *reinterpret_cast<const float*>(&pollWords[1]);
		lf(12) = *reinterpret_cast<const float*>(&pollWords[2]);
		lf(13) = *reinterpret_cast<const float*>(&pollWords[3]);
		QuatProduct(lf(10), lf(11), lf(12), lf(13), lf(7) * -0.5f, lf(8) * -0.5f, quatOut);
		{
			uint32_t buf[4] = { *reinterpret_cast<const uint32_t*>(&quatOut[0]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[1]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[2]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[3]) };
			if (Node* const local1 = LocalNode(t, 1))
				local1->TriggerGlobalScript(0x39a, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
	blockAdvance:
		lf(7) = lf(7) + lf(6) * Scene::RealTimePassed;
		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xb0) != 0)
			goto blockPark10;
		if (t->CurrentLocalSlot(1) == 0)
			goto blockSendTail;
		QuatProduct(lf(10), lf(11), lf(12), lf(13), lf(7) * -0.5f, lf(8) * -0.5f, quatOut);
		{
			uint32_t buf[5] = { *reinterpret_cast<const uint32_t*>(&quatOut[0]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[1]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[2]),
			                    *reinterpret_cast<const uint32_t*>(&quatOut[3]), 2 };
			if (Node* const local1 = LocalNode(t, 1))
				local1->TriggerGlobalScript(0x1c1, buf);
		}
	blockGate5:
		if (!gate(5))
			return;
		if (Node* const local1 = LocalNode(t, 1))
			local1->TriggerGlobalScript(0x395, nullptr);
	blockGate6:
		if (!gate(6))
			return;
	blockSendTail:
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		SendScript(Cache260Node14(), -15, buf1_);
	blockGate7:
		if (!gate(7))
			return;
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf1_);
	blockGate8:
		if (!gate(8))
			return;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x396, nullptr);
	blockGate9:
		if (!gate(9))
			return;
	blockPark10:
		framePark(10);
		return;
	blockGate11:
		if (!gate(11))
			return;
		goto blockAdvance;
	blockB:
		buf2_[0] = ParamWord(node, 0x28);
		buf2_[1] = 0;
		SendScript(Cache260Node14(), -9, buf2_);
	blockGate12:
		if (!gate(12))
			return;
		SendScript(Cache260Node14(), -10, nullptr);
	blockGate13:
		if (!gate(13))
			return;
		SendScript(Cache260Node14(), -11, nullptr);
	blockGate14:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(14);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		goto blockCommonLoop;
	blockGate22:
		if (!gate(22))
			return;
	blockCommonLoop:
		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xb0) != 0)
			goto blockPark21;
		if (ParamWord(node, 0x28) != 0)
			goto blockGate16Body;
		t->SetCurrentStackState(15);
		t->SetSleepTime(-1.0f, false);
		return;
	blockGate16:
		if (!gate(16))
			return;
	blockGate16Body:
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		if (Node* const p28 = ParamNode(node, 0x28))
			p28->TriggerGlobalScript(0x39b, buf1_);
	blockGate17:
		if (!gate(17))
			return;
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		SendScript(Cache260Node14(), -15, buf1_);
	blockGate18:
		if (!gate(18))
			return;
		buf1_[0] = *reinterpret_cast<const uint32_t*>(&Scene::RealTimePassed);
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf1_);
	blockGate19:
		if (!gate(19))
			return;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x396, nullptr);
	blockGate20:
		if (!gate(20))
			return;
	blockPark21:
		framePark(21);
	}

	// Native 0x781F50 (local-only proc installed by the 0x39d
	// state's Store; AddLocal x1 tNUMBER),
	// 0x781F50-0x7822A4 ret, jump table @0x7822A8 states 0..8
	// -> 781F83, 781FEB, 782060, 7820D3, 7820FE, 7821B7,
	// 78220D, 782245, 782278 (read from the table dwords).
	// Purpose: the powerup-select exit timer -- state 0
	// Adjust(1), journal 8, clears frame params[0x2C], zeroes
	// the local, journals Cache 0xD6 and resets
	// SoundSlot::TimePitchFactor to 1.0f, sends -10 to
	// Cache280, then the Cache 1FA/-15 {0,0.001} and
	// 1F9/-17 sets. The loop then busy-accumulates
	// RealTimePassed into the local while frame params[0x8]
	// is set (looping only while the sum stays negative --
	// the native comiss/jb at 0x782133), and on threshold
	// the first exit installs Proc_780280 on this thread
	// (phase -1) and re-enters via gate 4. params[0x8]==0
	// runs the exit tail: Cache 1F9 (params[0x864]=0) / 1FA
	// (params[0x868]=1), send -10, send -15
	// {params[0x18],0.1f}, send -18 to the Cache260 camera
	// node, reinstall this proc on Proc_77EE70, pop (dec 1).
	static void Proc_781F50(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x781F50\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t buf2_[2] = { 0, 0 };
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
		auto lf = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(idx));
		};
		auto cacheJournal = [&](const uint32_t marker) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(marker);
		};
		if (state < 0 || state > 8)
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
		}
	blockInit:
		t->AdjustStackSize(1);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x2c, 0);
		lf(0) = 0.0f;
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = 1.0f;
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		cacheJournal(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		{
			const float zero = 0.0f;
			const float tiny = 0.001f;
			buf2_[0] = *reinterpret_cast<const uint32_t*>(&zero);
			buf2_[1] = *reinterpret_cast<const uint32_t*>(&tiny);
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf2_);
	blockGate2:
		if (!gate(2))
			return;
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 1);
		SendScript(Cache260Node14(), -17, nullptr);
	blockGate3:
		if (!gate(3))
			return;
		lf(0) = 0.0f;
		goto blockLoop;
	blockGate4:
		if (!gate(4))
			return;
	blockLoop:
		if (ParamWord(node, 0x8) == 0)
			goto blockExitReady;
		lf(0) = lf(0) + Scene::RealTimePassed;
		if (lf(0) < 0.0f)
			goto blockLoop;
		t->StoreMethodInformation(&Proc_781F50, -1, &Proc_780280, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		goto blockGate4;
	blockExitReady:
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		cacheJournal(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
	blockGate5:
		if (!gate(5))
			return;
		buf2_[0] = ParamWord(node, 0x18);
		{
			const float s01 = 0.1f;
			buf2_[1] = *reinterpret_cast<const uint32_t*>(&s01);
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf2_);
	blockGate6:
		if (!gate(6))
			return;
		SendScript(Cache260Node14(), -18, nullptr);
	blockGate7:
		if (!gate(7))
			return;
		t->StoreMethodInformation(&Proc_781F50, -1, &Proc_77EE70, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
	blockGate8:
		if (!gate(8))
			return;
		popTail();
	}

	// Native 0x781750 (local-only proc installed by the 0x39c
	// state's Store; AddLocal x3: NUMBER, NUMBER, INTEGER),
	// 0x781750-0x781F0A ret, jump table @0x781F0C states
	// 0..0xF (15) -> 781783, 7817CE, 781890, 781906, 781940
	// x2, 781A55, 781AE0, 781B3E, 781C72, 781CFE, 781D2F x2,
	// 781DA3, 781DF5, 781E28 (read from the table dwords).
	// Purpose: the pitch-ramp entry machine -- state 0
	// Adjust(3), zeroes local1, sends -10 to Cache280,
	// captures the scene m_TimeMultiplier into frame
	// params[0x18] (journal 3) and seeds local0 = 0.2f when
	// it is >= 0.2f else 0.0f, then the Cache 1FA/-15
	// {local0,0.3f} and 1F9/-17 sets, journal 6, params[0x24]
	// = 1.0f. Loop 1 (frame params[0x4] set): accumulate
	// local1 by RealTimePassed, ramp params[0x24] down by
	// dt*1.3 (clamped [0.01,1]) into TimePitchFactor; under
	// 0.3s frame-parks at state 4, else falls into decline A
	// (Cache 1F9/-10, 1FA/-15 {0,0.2}, 1F9, local1=0). Loop 2
	// (params[0x4] set): same ramp at dt*1.2, looping while
	// local1 < 0.2s, then installs Proc_77EFB0 (phase -1)
	// and re-enters via gate 8. params[0x4] clear in either
	// loop runs its decline tail (A above shared so far;
	// loop 2's decline B: Cache 1F9/-10, 1FA/-15
	// {params[0x18],0.1f}, arm local2 = sceneTime+100). The
	// wait tail parks at state 11 easing params[0x24]
	// toward 1 while local2 is in the future; on expiry it
	// resets TimePitchFactor, sends -18, fires 0x392 on the
	// Cache264 params[0x10] property-0 poll, reinstalls this
	// proc on Proc_77EE70, and pops (StackSize -= 3).
	static void Proc_781750(ScriptThread* t)
	{
		Trace("[master_control_select_powerup_ctrl] thread 0x781750\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t buf2_[2] = { 0, 0 };
		uint32_t pollWord = 0;
		float pitchV = 0.0f;
		float rampV = 0.0f;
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
		auto lf = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(idx));
		};
		auto cacheJournal = [&](const uint32_t marker) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(marker);
		};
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
		case 4:
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11:
		case 12: goto blockGate12;
		case 13: goto blockGate13;
		case 14: goto blockGate14;
		case 15: goto blockGate15;
		}
	blockInit:
		t->AdjustStackSize(3);
		lf(1) = 0.0f;
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		{
			Node* const scene = SceneNode(node);
			const float timeMult = scene ? static_cast<Scene*>(scene)->m_TimeMultiplier : 0.0f;
			if (node)
				node->_86B4B0(3);
			SetParamFloat(node, 0x18, timeMult);
			lf(0) = (timeMult < 0.2f) ? 0.0f : 0.2f;
		}
		cacheJournal(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		buf2_[0] = (uint32_t)t->CurrentLocalSlot(0);
		{
			const float s03 = 0.3f;
			buf2_[1] = *reinterpret_cast<const uint32_t*>(&s03);
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf2_);
	blockGate2:
		if (!gate(2))
			return;
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 1);
		SendScript(Cache260Node14(), -17, nullptr);
	blockGate3:
		if (!gate(3))
			return;
		if (node)
			node->_86B4B0(6);
		SetParamFloat(node, 0x24, 1.0f);
		goto blockLoop1;
	blockGate5:
		if (!gate(5))
			return;
	blockLoop1:
		if (ParamWord(node, 0x4) == 0)
			goto blockDeclineA;
		lf(1) = lf(1) + Scene::RealTimePassed;
		if (node)
			node->_86B4B0(6);
		rampV = ParamFloat(node, 0x24) - Scene::RealTimePassed * 1.3f;
		SetParamFloat(node, 0x24, rampV);
		if (node)
			node->_86B4B0(6);
		rampV = ClampPitch01(rampV);
		SetParamFloat(node, 0x24, rampV);
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = rampV;
		if (lf(1) < 0.3f)
		{
			framePark(4);
			return;
		}
	blockDeclineA:
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
	blockGate6:
		if (!gate(6))
			return;
		cacheJournal(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		{
			const float zero = 0.0f;
			const float s02 = 0.2f;
			buf2_[0] = *reinterpret_cast<const uint32_t*>(&zero);
			buf2_[1] = *reinterpret_cast<const uint32_t*>(&s02);
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf2_);
	blockGate7:
		if (!gate(7))
			return;
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 1);
		lf(1) = 0.0f;
		goto blockLoop2;
	blockGate8:
		if (!gate(8))
			return;
	blockLoop2:
		if (ParamWord(node, 0x4) == 0)
			goto blockDeclineB;
		lf(1) = lf(1) + Scene::RealTimePassed;
		if (node)
			node->_86B4B0(6);
		rampV = ParamFloat(node, 0x24) - Scene::RealTimePassed * 1.2f;
		SetParamFloat(node, 0x24, rampV);
		if (node)
			node->_86B4B0(6);
		rampV = ClampPitch01(rampV);
		SetParamFloat(node, 0x24, rampV);
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = rampV;
		if (lf(1) < 0.2f)
			goto blockLoop2;
		t->StoreMethodInformation(&Proc_781750, -1, &Proc_77EFB0, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		goto blockGate8;
	blockDeclineB:
		cacheJournal(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
	blockGate9:
		if (!gate(9))
			return;
		cacheJournal(0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		buf2_[0] = ParamWord(node, 0x18);
		{
			const float s01 = 0.1f;
			buf2_[1] = *reinterpret_cast<const uint32_t*>(&s01);
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf2_);
	blockGate10:
		if (!gate(10))
			return;
		t->CurrentLocalSlot(2) = t->GetSceneTime() + 100;
		goto blockWaitCmp;
	blockGate12:
		if (!gate(12))
			return;
	blockWaitCmp:
		if ((uint32_t)t->CurrentLocalSlot(2) > (uint32_t)t->GetSceneTime())
			goto blockDelay;
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = 1.0f;
		SendScript(Cache260Node14(), -18, nullptr);
	blockGate13:
		if (!gate(13))
			return;
		PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 0, pollWord);
		if (Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)pollWord) ? (Node*)(uintptr_t)pollWord : nullptr)
			pollNode->TriggerGlobalScript(0x392, nullptr);
	blockGate14:
		if (!gate(14))
			return;
		t->StoreMethodInformation(&Proc_781750, -1, &Proc_77EE70, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
	blockGate15:
		if (!gate(15))
			return;
		popTail();
		return;
	blockDelay:
		if (node)
			node->_86B4B0(6);
		pitchV = (ParamFloat(node, 0x24) + 1.0f) * 0.5f;
		SetParamFloat(node, 0x24, pitchV);
		if (node)
			node->_86B4B0(6);
		pitchV = ClampPitch01(pitchV);
		SetParamFloat(node, 0x24, pitchV);
		cacheJournal(0xd6);
		SoundSlot::TimePitchFactor = pitchV;
		framePark(11);
	}

	// Native 0x77EF10 (method 0x13a state, thread Proc_77EC90),
	// 0x77EF10-0x77EF78 ret, int3 pad to 0x77EF80. Purpose:
	// scene-init resolve -- FindNode "SubMapCamPos" on the
	// scene (GetScene @0x88C570, FindNode_Impl @0x88EB60),
	// journal 7 on this node, store the raw found word into
	// params[0x28]; when no callstack is saved, install
	// Proc_77EE20 on this thread via StoreMethodInformation
	// phase 0 (@0x48CE10, GlobalScriptsArray[217]); Decrease
	// tail (@0x48CD50).
	static void State_77EF10(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x77EF10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		const uint32_t found = FindSubMapCamPos(node);
		node->_86B4B0(7);
		SetParamWord(node, 0x28, found);
		if (!t->HasSavedCallStack())
			t->StoreMethodInformation(&Proc_77EC90, 0, &Proc_77EE20, node,
			                          (Scriptbaked*)GlobalScriptsArray[217]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x77ED00 (method 0x13c state, thread Proc_77EC90),
	// 0x77ED00-0x77ED51 ret, int3 pad to 0x77ED60. Purpose:
	// unload clear -- run ClearNodePairIfTaggedForUnload
	// (@0x629490) under CommonScriptNode (left set as native)
	// on {0, params[0x28]}, journal 7 on this node, store the
	// cleared word back into params[0x28]; Decrease tail. The
	// state argument word is never read.
	static void State_77ED00(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x77ED00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		uint32_t pair[2] = { 0, ParamWord(node, 0x28) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
		node->_86B4B0(7);
		SetParamWord(node, 0x28, pair[0]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x77EDB0 (method 0x13d state, thread Proc_77EC90),
	// 0x77EDB0-0x77EE10 ret, int3 pad to 0x77EE20. Purpose:
	// mode-set resolve -- journal 8, set params[0x2C]=1; when
	// the first argument word is zero, FindNode
	// "SubMapCamPos" on the scene, journal 7 and store the
	// found word into params[0x28]; Decrease tail.
	static void State_77EDB0(ScriptThread* t, void* args)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x77EDB0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		node->_86B4B0(8);
		SetParamWord(node, 0x2c, 1);
		if (ArgWord(args) == 0)
		{
			const uint32_t found = FindSubMapCamPos(node);
			node->_86B4B0(7);
			SetParamWord(node, 0x28, found);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x77ED60 (method 0x1d7 state, thread Proc_77EC90),
	// 0x77ED60-0x77EDA7 ret, int3 pad to 0x77EDB0. Purpose:
	// plain resolve -- FindNode "SubMapCamPos" on the scene,
	// journal 7 on this node, store the found word into
	// params[0x28]; Decrease tail.
	static void State_77ED60(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x77ED60\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		const uint32_t found = FindSubMapCamPos(node);
		node->_86B4B0(7);
		SetParamWord(node, 0x28, found);
		t->DecreaseStateMessageCount();
	}

	// Native 0x77EF80 (method 0x11e state, thread Proc_77EE20),
	// 0x77EF80-0x77EFA6 ret (tail jmp 0x48CD50), int3 pad to
	// 0x77EFB0. Purpose: mode switch -- install the
	// Proc_77EE70 park thread on this thread via
	// StoreMethodInformation phase -1 (@0x48CDF0,
	// GlobalScriptsArray[217], this node), then Decrease.
	static void State_77EF80(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x77EF80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		t->StoreMethodInformation(&Proc_77EE20, -1, &Proc_77EE70, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x77EEE0 (method 0x11f state, thread Proc_77EE70),
	// 0x77EEE0-0x77EF06 ret (tail jmp 0x48CD50), int3 pad to
	// 0x77EF10. Purpose: mode switch (inverse of 0x11e) --
	// install the Proc_77EE20 sleep thread on this thread via
	// StoreMethodInformation phase -1 (@0x48CDF0,
	// GlobalScriptsArray[217], this node), then Decrease.
	static void State_77EEE0(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x77EEE0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		t->StoreMethodInformation(&Proc_77EE70, -1, &Proc_77EE20, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7823B0 (method 0x39c state, thread Proc_77EE70),
	// 0x7823B0-0x7823D6 ret (tail jmp 0x48CD50), int3 pad to
	// 0x7823E0. Purpose: mode switch -- install the
	// Proc_781750 pitch-ramp proc on this thread via
	// StoreMethodInformation phase -1 (@0x48CDF0,
	// GlobalScriptsArray[217], this node), then Decrease.
	static void State_7823B0(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x7823B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		t->StoreMethodInformation(&Proc_77EE70, -1, &Proc_781750, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7823E0 (method 0x39d state, thread Proc_77EE70),
	// 0x7823E0-0x78241B ret (tail jmp 0x48CD50), int3 pad to
	// the ctor at 0x782420. Purpose: mode switch -- journal
	// 1 on this node, set params[0x8]=1 (the exit-timer loop
	// condition Proc_781F50 polls), install Proc_781F50 via
	// StoreMethodInformation phase -1 (@0x48CDF0,
	// GlobalScriptsArray[217], this node), then Decrease.
	static void State_7823E0(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x7823E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		node->_86B4B0(1);
		SetParamWord(node, 0x8, 1);
		t->StoreMethodInformation(&Proc_77EE70, -1, &Proc_781F50, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7822D0 (method 0x39e state, thread Proc_780280),
	// 0x7822D0-0x7823A6 ret, int3 pad to 0x7823B0. Purpose:
	// mode switch with the Cache pitch reset -- when frame
	// params[0x2C] is set: journal Cache 0x1F9, clear Cache
	// params[0x864], journal 0x1FA, set params[0x868]=1,
	// send -15 {1.0f,0.1f} to the Cache params[0x280] node;
	// a gained saved callstack then bails to Decrease
	// without installing. Installs Proc_77EE70 when
	// params[0x2C] was set (and no bail), else the short
	// Proc_7814B0 camera proc, via StoreMethodInformation
	// phase -1 (@0x48CDF0, GlobalScriptsArray[217]).
	static void State_7822D0(ScriptThread* t, void*)
	{
		Trace("[master_control_select_powerup_ctrl] state 0x7822D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		void (*nextProc)(ScriptThread*) = &Proc_7814B0;
		if (ParamWord(node, 0x2c) != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x1f9);
			SetParamWord(CacheScriptNode, 0x864, 0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x1fa);
			SetParamWord(CacheScriptNode, 0x868, 1);
			uint32_t buf[2] = { 0x3f800000u, 0x3dcccccdu }; // 1.0f, 0.1f
			SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			nextProc = &Proc_77EE70;
		}
		t->StoreMethodInformation(&Proc_780280, -1, nextProc, node,
		                          (Scriptbaked*)GlobalScriptsArray[217]);
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_select_powerup_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x77EC90 at 0x78246B in native ctor 0x782420.
		inst->SetField60(&Proc_77EC90);

		inst->AddMember(0xbdf, (char*)"false", 0);
		inst->AddMember(0xbe0, (char*)"false", 0);
		inst->AddMember(0xbe1, nullptr, 0);
		inst->AddMember(0xbe2, nullptr, 0);
		inst->AddMember(0xbe3, nullptr, 0);
		inst->AddMember(0xbe4, nullptr, 0);
		inst->AddMember(0xbe5, nullptr, 0);
		inst->AddMember(0xbe6, nullptr, 0);
		inst->AddMember(0xbe7, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x782420
		//	(field_60 0x77EC90 above): all 9 methods and all
		//	28 locals, in native order.
		inst->AddMethod(0x11e, &Proc_77EE20, &State_77EF80);
		inst->AddMethod(0x11f, &Proc_77EE70, &State_77EEE0);
		inst->AddMethod(0x13a, &Proc_77EC90, &State_77EF10);
		inst->AddMethod(0x13c, &Proc_77EC90, &State_77ED00);
		inst->AddMethod(0x13d, &Proc_77EC90, &State_77EDB0);
		inst->AddMethod(0x1d7, &Proc_77EC90, &State_77ED60);
		inst->AddMethod(0x39c, &Proc_77EE70, &State_7823B0);
		inst->AddMethod(0x39d, &Proc_77EE70, &State_7823E0);
		inst->AddMethod(0x39e, &Proc_780280, &State_7822D0);
		inst->AddLocal(&Proc_77EC90, nullptr);
		inst->AddLocal(&Proc_77EE20, nullptr);
		inst->AddLocal(&Proc_77EE70, nullptr);
		inst->AddLocal(&Proc_781750, tNUMBER);
		inst->AddLocal(&Proc_781750, tNUMBER);
		inst->AddLocal(&Proc_781750, tINTEGER);
		inst->AddLocal(&Proc_77EFB0, tNUMBER);
		inst->AddLocal(&Proc_77EFB0, tTRUTH);
		inst->AddLocal(&Proc_77EFB0, tEntity);
		inst->AddLocal(&Proc_77EFB0, tQUATERNION);
		inst->AddLocal(&Proc_77EFB0, tQUATERNION);
		inst->AddLocal(&Proc_77EFB0, tNUMBER);
		inst->AddLocal(&Proc_77EFB0, tTRUTH);
		inst->AddLocal(&Proc_77EFB0, tNUMBER);
		inst->AddLocal(&Proc_77EFB0, tNUMBER);
		inst->AddLocal(&Proc_77EFB0, tNUMBER);
		inst->AddLocal(&Proc_77EFB0, tTRUTH);
		inst->AddLocal(&Proc_77EFB0, tINTEGER);
		inst->AddLocal(&Proc_781F50, tNUMBER);
		inst->AddLocal(&Proc_780280, tNUMBER);
		inst->AddLocal(&Proc_780280, tEntity);
		inst->AddLocal(&Proc_780280, tQUATERNION);
		inst->AddLocal(&Proc_780280, tNUMBER);
		inst->AddLocal(&Proc_780280, tNUMBER);
		inst->AddLocal(&Proc_780280, tNUMBER);
		inst->AddLocal(&Proc_780280, tNUMBER);
		inst->AddLocal(&Proc_780280, tQUATERNION);
		inst->AddLocal(&Proc_7814B0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

master_control_select_powerup_ctrl::Create();
