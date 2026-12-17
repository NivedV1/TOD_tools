// vaporize_object_placeholder script class. Native ctor @0x802820: Scriptbaked
// ctor 0x48A530 ("vaporize_object_placeholder", "PlaceHolder", 0, 1),
// field_60 = 0x802070, 14 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x802070, state 0x8025C0
//   method 0x13c: thread 0x802070, state 0x8020E0
//   method 0x144: thread 0x802070, state 0x802600
//   method 0x184: thread 0x802620, state 0x802740
//   method 0x2ab: thread 0x802620, state 0x802700
//   method 0x300: thread 0x802180, state 0x8027E0
//   method 0x302: thread 0x802620, state 0x802780
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x802070.
class vaporize_object_placeholder : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x802070 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park field_60 and thread handler and local proc @0x802070 (methods 0x13a, 0x13c, 0x144). Native body is the shared park shape; body in ParkHandler.
	static void Handler_802070(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park-variant thread handler @802620
	//  (thread handler for method(s) 0x184/0x2AB/0x302, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 1 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_802620(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
					thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park-variant thread handler @802180
	//  (thread handler for method(s) 0x300, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_802180(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x8025C0,
	//  objdump): runs Helper_802420; when no saved callstack ref,
	//  stores method information pairing Handler_802070 ->
	//  Handler_802180 with GlobalScriptsArray[354] (@0xA3BD2C)
	//  via @0x48CE10 (field_4 = 0); tail decrease (@0x48CD50).
	static void State_8025C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_802420(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_802070, 0, &Handler_802180,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[354]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x8020E0,
	//  objdump): when params+0x10 is tagged for unload
	//  (@0x88D490): journal 3, zero params+0x10, then with Current
	//  switched to Common run @0x62E140 on {this}; bail to the tail
	//  on a saved ref. Otherwise (or when no ref): with Current
	//  switched to Common run ClearNodePairIfTaggedForUnload
	//  (@0x629490) on {params+0x30}, journal 0xB and store pair[0]
	//  back. Tail decrease (@0x48CD50).
	static void State_8020E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool bailed = false;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const node10 = ParamNode(node, 0x10);
			if (node10 && node10->GetIsTaggedForUnload())
			{
				node->_86B4B0(3);
				params[0x10 / sizeof(uint32_t)] = 0;

				uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)pair);
				bailed = thread->HasCallStackRef();
			}
			if (!bailed)
			{
				uint32_t pair30[2] = {params[0x30 / sizeof(uint32_t)], 0};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair30);
				node->_86B4B0(0xB);
				params[0x30 / sizeof(uint32_t)] = pair30[0];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x802600,
	//  objdump): runs Helper_802530;
	//  tail decrease (@0x48CD50).
	static void State_802600(ScriptThread* thread, void*)
	{
		Helper_802530(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x184 (@802740,
	//  objdump): triggers global script 0x216 (@0x86A340, null args) on this node; tail decrease (@0x48CD50).
	static void State_802740(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0x216, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x802700,
	//  objdump): runs Helper_802360; when no saved callstack ref,
	//  stores method information pairing Handler_802620
	//  -> Handler_802180 with GlobalScriptsArray[354] (@0xA3BD2C)
	//  via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_802700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_802360(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_802620, -1, &Handler_802180,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[354]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x8027E0,
	//  objdump): runs Helper_802250; when no saved callstack ref,
	//  stores method information pairing Handler_802180
	//  -> Handler_802620 with GlobalScriptsArray[354] (@0xA3BD2C)
	//  via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_8027E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_802250(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_802180, -1, &Handler_802620,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[354]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@0x802780,
	//  objdump): runs Helper_802360; when no saved ref, with Current
	//  switched to Common run @0x62E140 on {this}; when still no
	//  ref, store method information (Handler_802620, phase -1,
	//  null state, this node, null script) via @0x48CDF0; tail
	//  decrease (@0x48CD50).
	static void State_802780(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_802360(thread);
		if (!thread->HasCallStackRef())
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)pair);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_802620, -1, nullptr, node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
	}

	//  Purpose: native @0x62E140 disable-flag helper (per-file copy):
	//  bail when target equals the current node's params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: script-local helper @0x802250 (called by
	//  State_8027E0): journal 4; params+0x14 = 1; user type
	//  &= ~0x4000; AddScriptProperty 9 = params+0x28 on
	//  params+0x10; trigger global script 0x13E on params+0x10;
	//  then, gated on no saved ref: copy this node's world position
	//  onto params+0x10 (@0x88CA80 read / @0x88E600 write), force
	//  its LOD (@0x88D0F0), direct-send -6 {params+0x10} to Cache
	//  params+0x26C and -7 {params+0x10, 0} to Cache params+0x27C.
	//  Deviation: the port reads the position with Node::GetWorldPos
	//  (@0x484370, 4 floats) instead of the native 3-word @0x88CA80
	//  reader; SetWorldPos consumes only x/y/z, so the copy matches.
	static void Helper_802250(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 1;
		node->SetUserType(node->GetUserType() & ~0x4000);

		Node* const target10 = ParamNode(node, 0x10);
		AddProp869EA0(target10, 9, (int)params[0x28 / sizeof(uint32_t)]);
		Trig86A340(target10, 0x13E, nullptr);
		if (thread->HasCallStackRef())
			return;

		if (target10)
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			int wpWords[4];
			const float* wf = (const float*)&wp;
			for (int i = 0; i < 4; ++i)
				wpWords[i] = *(const int*)&wf[i];
			target10->SetWorldPos(wpWords);
		}
		if (thread->HasCallStackRef())
			return;

		if (target10)
			target10->ForceLodCalculation();
		if (thread->HasCallStackRef())
			return;

		int args[1] = {(int)params[0x10 / sizeof(uint32_t)]};
		SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -6, args);
		if (thread->HasCallStackRef())
			return;

		int args2[2] = {(int)params[0x10 / sizeof(uint32_t)], 0};
		SendScript869E60(ParamNode(CacheScriptNode, 0x27C), -7, args2);
	}

	//  Purpose: script-local helper @0x802360 (called by Helper_802530
	//  and State_802780): journal 4; params+0x14 = 1; when
	//  params+0x10 is null, journal 0xA and params+0x2C = 0; else
	//  user type |= 0x4000 and direct-send -8 {params+0x10} to
	//  Cache params+0x26C.
	static void Helper_802360(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 1;
		if (params[0x10 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = 0;
			return;
		}
		node->SetUserType(node->GetUserType() | 0x4000);
		int args[1] = {(int)params[0x10 / sizeof(uint32_t)]};
		SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -8, args);
	}

	//  Purpose: script-local helper @0x802420 (called by
	//  State_8025C0): journal 4; params+0x14 = 1; user type
	//  |= 0x1000 then |= 0x4000; with Current switched to Common,
	//  pair-flag {this, 2} (@0x62E180) and, when no saved ref,
	//  pair-flag {this, Common params+0xAC} (@0x62E1B0); when still
	//  no saved ref: journal 0xD, params+0x38 = 1, journal 0xB,
	//  params+0x30 = 0, journal 3, params+0x10 = 0, journal 8,
	//  params+0x24 = 1 (3 when params+0x1C is nonzero, journal 8
	//  again), journal 8 and store the final params+0x24 back.
	static void Helper_802420(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 1;
		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x4000);

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);
		if (thread->HasCallStackRef())
			return;

		pair[0] = (uint32_t)(uintptr_t)node;
		pair[1] = ParamWord(CommonScriptNode, 0xAC);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E1B0(thread, pair);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0xD);
		params[0x38 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = 0;
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = 0;
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = 1;
		if (params[0x1C / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(8);
			params[0x24 / sizeof(uint32_t)] = 3;
		}
		const uint32_t state = params[0x24 / sizeof(uint32_t)];
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = state;
	}

	//  Purpose: script-local helper @0x802530 (called by
	//  State_802600): when params+0x2C is 2 or 3, run Helper_802360
	//  and, when no saved ref, direct-send -0xA {params+0x10} to
	//  Cache params+0x254 -> params+0x40 (bail on saved ref); then
	//  direct-send -0xC {this} to the same target.
	static void Helper_802530(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		const uint32_t mode = params[0x2C / sizeof(uint32_t)];
		if (mode == 2 || mode == 3)
		{
			Helper_802360(thread);
			if (thread->HasCallStackRef())
				return;

			Node* const node254 = ParamNode(CacheScriptNode, 0x254);
			int args[1] = {(int)params[0x10 / sizeof(uint32_t)]};
			SendScript869E60(node254 ? ParamNode(node254, 0x40) : nullptr, -0xA, args);
			if (thread->HasCallStackRef())
				return;
		}

		Node* const node254 = ParamNode(CacheScriptNode, 0x254);
		int args[1] = {(int)(uintptr_t)node};
		SendScript869E60(node254 ? ParamNode(node254, 0x40) : nullptr, -0xC, args);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vaporize_object_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = 0x802070 (native ctor).
		inst->SetField60(&Handler_802070);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"3", 0);
		inst->AddMember(0x27f, (char*)"7", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0xaa1, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_802070, &State_8025C0);
		inst->AddMethod(0x13c, &Handler_802070, &State_8020E0);
		inst->AddMethod(0x144, &Handler_802070, &State_802600);
		inst->AddMethod(0x184, &Handler_802620, &State_802740);
		inst->AddMethod(0x2ab, &Handler_802620, &State_802700);
		inst->AddMethod(0x300, &Handler_802180, &State_8027E0);
		inst->AddMethod(0x302, &Handler_802620, &State_802780);

		inst->AddLocal(&Handler_802070, nullptr);
		inst->AddLocal(&Handler_802180, nullptr);
		inst->AddLocal(&Handler_802620, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

vaporize_object_placeholder::Create();
