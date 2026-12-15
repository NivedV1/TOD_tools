// master_control_Bleed_Ctrl script class.
//
// Native ctor 0x72FBA0 in TOD-GOG.exe (the
// "master_control_Bleed_Ctrl" string at 0x9C65A0 is pushed at
// 0x72FCB and Scriptbaked ctor 0x48A530 is called at 0x72FD2 with
// ("master_control_Bleed_Ctrl" @0x9C65A0, "Fog" @0x9C2520, 0, 1));
// field_60 is stored at 0x72FBE8: movl $0x72F800,0x60(%esi). Then
// 4 AddMember calls (0x48AF10; order/defaults unchanged below),
// 1 AddMethod call (0x48A690; push order per triple is state,
// thread, id) and 8 AddLocal calls (0x48A700; push order is type,
// proc). Local types are the DataType* globals the ctor loads:
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH.
//
// Registration shape: 1 method (0x43A, thread 0x72F800 = field_60,
// state 0x72FA80); local-only proc 0x72F880 (installed by the state
// via StoreMethodInformation @0x48CE10, a2=0). This is the screen
// bleed/fog ramp controller: the state loads the bleed targets
// into the current node's params; Proc_72F880 then eases the
// param values toward them at the params+0xC/+0x10 rates.
//
// Ported below: Proc_72F800 (field_60), Proc_72F880 and
// State_72FA80 (all of them; 1/1 methods, 8/8 locals). Native code
// dereferences the current node and params unchecked; null guards
// in this file are port-side. StoreMethodInformation wrapper
// verified in GOG: 0x48CE10 forwards with a2=0 into 0x48CD70,
// modelled with the repo StoreMethodInformation convention.
#include <cstddef>
#include <cstring>

class master_control_Bleed_Ctrl : public Scriptbaked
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

	// Purpose: registered-node test for raw param words (native
	// dereferences them unchecked; port-side guard copied from
	// master_control_load_ctrl).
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

	// Purpose: node-pointer param word by byte offset, or null
	// when the word is not a registered node.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	// Purpose: raw param word by byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	// Purpose: float param word by byte offset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	// Purpose: raw param word store by byte offset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Purpose: float param word store by byte offset.
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		SetParamWord(node, byteOffset, *reinterpret_cast<const uint32_t*>(&value));
	}
	// Purpose: float64 view of a thread local slot (the NUMBER
	// locals of Proc_72F800/Proc_72F880 read/written as floats).
	static float& LocalFloat(ScriptThread* t, const int index)
	{
		return *reinterpret_cast<float*>(&t->CurrentLocalSlot(index));
	}
	// Purpose: float arg word by word index of the raw args
	// buffer (args[0]/args[1]/args[2] float reads in State_72FA80).
	static float ArgFloat(void* args, const int wordIndex)
	{
		if (!args)
			return 0.0f;
		const uint32_t bits = reinterpret_cast<const uint32_t*>(args)[wordIndex];
		return *reinterpret_cast<const float*>(&bits);
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void Marker(Node* node, const uint32_t marker)
	{
		if (node)
			node->_86B4B0(marker);
	}

	// Native 0x72F800 (field_60; thread handler for method 0x43A,
	// AddLocal x3: tNUMBER local0..2), 0x72F800-0x72F879 ret, int3
	// pad to 0x72F880; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state).
	// Purpose: the bleed controller's idle park between 0x43A
	// installs: state 0 adjusts the stack by 3 and parks (state 1,
	// Sleeping set / SleepRealTime clear, scene-time read,
	// deadline -1); states 1/2 gate pop(2) (-1 pops with the
	// stack-size decrement x3, 1 returns, else parks); other
	// states pop the same way.
	static void Proc_72F800(ScriptThread* t)
	{
		Trace("[master_control_Bleed_Ctrl] thread 0x72f800\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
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
		t->SetSleepFlags(true, false);
		t->GetSceneTime();
		t->SetSleepUntil(-1);
	}

	// Native 0x72F880 (local-only proc installed by State_72FA80
	// via StoreMethodInformation @0x48CE10; AddLocal x5:
	// local0 tTRUTH, local1..4 tNUMBER), 0x72F880-0x72FA5E ret
	// (tail jmp PopFromCallstack), jump table @0x72FA64 states
	// 0..4 -> 72F8B0, 72F952, 72F9E0, 72F8D1 x2 (read from the
	// table dwords); int3 pad to 0x72FA80. edi = locals base
	// (slot0), ebx = frame-node params, ebp = frame node.
	// Purpose: the bleed easing thread: state 0 adjusts by 5 and
	// sets local0=1, then (like the state 3/4 gate(4) entry)
	// requires local0 nonzero, clears it and locals 1/2, and
	// computes local3 as one TimePassed*params+0xC step toward
	// params+0x4 (snapping to the target when the rate exceeds
	// 100.0f @0x9B39C0 or the target is <= 0; the comiss branch
	// chain at 0x72F8FC). Gate(1), then local3 == params+0x4
	// zeroes local4, else local0=1. local2 then takes one
	// TimePassed*params+0x10 step from itself toward params+0x8
	// (same >100 snap; clamp chain at 0x72F996). Gate(2), then
	// local2 == params+0x8 journals 3 on the frame node and
	// clears params+0x10, else local0=1. Parks at state 3
	// frame-wait (+1). Pop tail decrements the stack by 5. The
	// equality tests are the native ucomiss/lahf/test 0x44/jnp
	// parity idiom (ordered-equal only). NaN targets/rates take
	// the snap/out branches in the native comiss chains; the
	// negated comparisons below collapse the unordered sub-cases
	// onto the same snap results.
	static void Proc_72F880(ScriptThread* t)
	{
		Trace("[master_control_Bleed_Ctrl] thread 0x72f880\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		float easeResult;
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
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
		// Purpose (lambda): one comiss-chained easing step of
		// Proc_72F880 -- step from `from` toward `target` by
		// TimePassed*rate, snapping to target when rate > 100
		// (or unordered) and clamping at the target/origin as
		// in the native branch chains.
		auto easeStep = [&](const float from, const float rate, const float target) -> float {
			float result = target;
			if (!(rate <= 100.0f))
				return result;
			const float stepped = from + Scene::TimePassed * rate;
			if (target < stepped)
			{
				if (stepped < target)
					result = stepped;
				else if (target < from)
					result = stepped;
			}
			else if (!(from < target))
			{
				result = target;
			}
			else if (stepped < target)
			{
				result = stepped;
			}
			else if (target < from)
			{
				result = stepped;
			}
			return result;
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3:
		case 4: goto blockGate4;
		}
	blockInit:
		t->AdjustStackSize(5);
		t->CurrentLocalSlot(0) = 1;
		goto blockCommon;
	blockGate4:
		if (!gate(4))
			return;
	blockCommon:
		if (t->CurrentLocalSlot(0) == 0)
		{
			popTail();
			return;
		}
		t->CurrentLocalSlot(0) = 0;
		LocalFloat(t, 1) = 0.0f;
		LocalFloat(t, 2) = 0.0f;
		ScriptThread::CurrentScriptNode = node;
		//  First ease (local3 from 0 toward params+0x4 at the
		//  params+0xC rate) has from=0 and the origin clamp
		//  folded into easeStep's generic chain.
		easeResult = easeStep(0.0f, ParamFloat(node, 0xc), ParamFloat(node, 0x4));
		LocalFloat(t, 3) = easeResult;
	blockGate1:
		if (!gate(1))
			return;
		if (LocalFloat(t, 3) == ParamFloat(node, 0x4))
			LocalFloat(t, 4) = 0.0f;
		else
			t->CurrentLocalSlot(0) = 1;
		ScriptThread::CurrentScriptNode = node;
		easeResult = easeStep(LocalFloat(t, 2), ParamFloat(node, 0x10), ParamFloat(node, 0x8));
		LocalFloat(t, 2) = easeResult;
	blockGate2:
		if (!gate(2))
			return;
		if (LocalFloat(t, 2) == ParamFloat(node, 0x8))
		{
			Marker(node, 3);
			SetParamFloat(node, 0x10, 0.0f);
		}
		else
		{
			t->CurrentLocalSlot(0) = 1;
		}
		t->SetCurrentStackState(3);
		t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	// Native 0x72FA80 (method id 0x43A, thread Proc_72F800).
	// Purpose: load a bleed ramp into the current node's params
	// and install the easing proc over the park: local0 =
	// 1.0f/args[2] when args[2] > 0 (@0x9B33EC), else 10000.0f
	// (@0x9B4C64); locals 1/2 = 0. args[0] >= 0 journals 0,
	// stores it in params+0x4, journals 2 and sets params+0xC =
	// (params+0x4 - local1)*local0, else journals 0, stores
	// local1 (0) there, journals 2 and params+0xC = 0; args[1]
	// likewise through journals 1/3 into params+0x8/+0x10 with
	// local2. Then StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, GlobalScriptsArray[340] @0xA3BCF8)
	// installs Proc_72F880 over Proc_72F800; Decrease tail jmp.
	static void State_72FA80(ScriptThread* t, void* args)
	{
		Trace("[master_control_Bleed_Ctrl] state 0x72fa80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const float a0 = ArgFloat(args, 0);
		const float a1 = ArgFloat(args, 1);
		const float a2 = ArgFloat(args, 2);
		const float rate = (a2 > 0.0f) ? 1.0f / a2 : 10000.0f;
		LocalFloat(t, 0) = rate;
		LocalFloat(t, 1) = 0.0f;
		LocalFloat(t, 2) = 0.0f;
		if (!(a0 < 0.0f))
		{
			Marker(node, 0);
			SetParamFloat(node, 0x4, a0);
			Marker(node, 2);
			SetParamFloat(node, 0xc, (ParamFloat(node, 0x4) - LocalFloat(t, 1)) * LocalFloat(t, 0));
		}
		else
		{
			Marker(node, 0);
			SetParamWord(node, 0x4, (uint32_t)t->CurrentLocalSlot(1));
			Marker(node, 2);
			SetParamFloat(node, 0xc, 0.0f);
		}
		if (!(a1 < 0.0f))
		{
			Marker(node, 1);
			SetParamFloat(node, 0x8, a1);
			Marker(node, 3);
			SetParamFloat(node, 0x10, (ParamFloat(node, 0x8) - LocalFloat(t, 2)) * LocalFloat(t, 0));
		}
		else
		{
			Marker(node, 1);
			SetParamWord(node, 0x8, (uint32_t)t->CurrentLocalSlot(2));
			Marker(node, 3);
			SetParamFloat(node, 0x10, 0.0f);
		}
		if (t)
			t->StoreMethodInformation(&Proc_72F800, 0, &Proc_72F880, node,
			                          (Scriptbaked*)GlobalScriptsArray[340]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_Bleed_Ctrl", "Fog", false, true);

		//  *(inst+0x60) = 0x72F800 at 0x72FBE8 in native ctor 0x72FBA0.
		inst->SetField60(&Proc_72F800);

		inst->AddMember(0xdcb, nullptr, 0);
		inst->AddMember(0xdcc, nullptr, 0);
		inst->AddMember(0xdcd, nullptr, 0);
		inst->AddMember(0xdce, nullptr, 0);

		inst->AddMethod(0x43a, &Proc_72F800, &State_72FA80);

		inst->AddLocal(&Proc_72F800, tNUMBER);
		inst->AddLocal(&Proc_72F800, tNUMBER);
		inst->AddLocal(&Proc_72F800, tNUMBER);
		inst->AddLocal(&Proc_72F880, tTRUTH);
		inst->AddLocal(&Proc_72F880, tNUMBER);
		inst->AddLocal(&Proc_72F880, tNUMBER);
		inst->AddLocal(&Proc_72F880, tNUMBER);
		inst->AddLocal(&Proc_72F880, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_Bleed_Ctrl::Create();
