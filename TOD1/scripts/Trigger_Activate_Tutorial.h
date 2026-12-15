// Trigger_Activate_Tutorial script class. Native ctor @0x7F1D00: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Tutorial", "Node", 0, 1),
// field_60 = 0x7F1AB0, 17 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F1AB0, state 0x7F1B70
//   method 0x13c: thread 0x7F1AB0, state 0x7F1C10
//   method 0x1a0: thread 0x7F1AB0, state 0x7F1CC0
//   method 0x1d7: thread 0x7F1AB0, state 0x7F1C80
//   method 0x1ea: thread 0x7F16B0, state 0x7F1840
//   method 0x1fb: thread 0x7F1AB0, state 0x7F1B30
class Trigger_Activate_Tutorial : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F1AB0
	//  (field_60; thread handler for methods
	//  0x13A/0x13C/0x1A0/0x1D7/0x1FB, objdump): states 1/2
	//  pop-wait via @0x48E8F0(2) when a saved callstack ref
	//  exists (-1 and the default state decrement the stack
	//  size word and pop the callstack, 1 returns); state 0
	//  adjusts the stack by 1 (@0x48E6A0) into the park
	//  epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1).
	static void Handler_7F1AB0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result != -1)
					break;
			}
			else
			{
				break;
			}
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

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

	//  Purpose: tutorial thread handler @0x7F16B0 (thread
	//  handler for method 0x1EA; transition target of
	//  State_7F1840): 6-state machine on the current stack
	//  element's m_Current (jump table @0x7F1828). State 0:
	//  scene+0x5C != 1 journals 0xB and sets params+0x34 = 1;
	//  float params+0x30 > 0 sends script -6 (@0x869E60) to the
	//  CacheScriptNode params+0x254 node's params+0x50 object
	//  with {this node, 0x13, timer}, gates pop(1), then sets
	//  state 2 and SetSleepTime(-1.0f, false) (@0x48F2E0).
	//  Timer <= 0 falls into states 2/3's pop(3) gate. The
	//  shared body polls IsDisabled (@0x88C8D0): disabled pops
	//  the callstack; otherwise sets state 4 and
	//  PushToCallStack (@0x48E700) Handler_7F1580 with this node
	//  and GlobalScriptsArray[308] dummy. States 4/5 gate
	//  pop(5), poll script-entity property 0x5B9 (@0x86A6A0) on
	//  the node+0x40 object: zero pops; nonzero journals 0xB,
	//  zeroes params+0x34 and pops. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 pops, 1 returns).
	static void Handler_7F16B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			Entity* const scene = node->GetScene();
			const uint32_t sceneWord = scene
				? *(const uint32_t*)((const char*)scene + 0x5C) : 0;
			if (sceneWord != 1)
			{
				node->_86B4B0(0xB);
				params[0x34 / sizeof(uint32_t)] = 1;
			}
			const float timer = *reinterpret_cast<const float*>(&params[0x30 / sizeof(uint32_t)]);
			if (timer > 0.0f)
			{
				int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
				*(float*)&buf[2] = timer;
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
				                 -6, buf);
				const int r = gate(1);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
				thread->GetCurrentStackElement()->m_Current = 2;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			goto DISABLED_BLOCK;
		}

		case 1:
		{
			const int r = gate(1);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 2:
		case 3:
			goto GATE3;

		case 4:
		case 5:
			goto GATE5;

		default:
			thread->PopFromCallstack();
			return;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	DISABLED_BLOCK:
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (disabled)
			{
				thread->PopFromCallstack();
				return;
			}
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->PushToCallStack(&Handler_7F1580, 0, node,
		                        (void*)GlobalScriptsArray[308]);
		return;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out5B9 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
			if (out5B9 == 0)
			{
				thread->PopFromCallstack();
				return;
			}
			node->_86B4B0(0xB);
			params[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: tutorial push local proc @0x7F1580 (AddLocal;
	//  PushToCallStack target of Handler_7F16B0): 3-state
	//  machine. State 0 (params+0x08 == 0x5B only): base =
	//  CacheScriptNode params+0x5A8 + params+0x10; when
	//  params+0x18 is nonzero, second word = Cache5A8 +
	//  params+0x14 and it triggers global script 0x232 on the
	//  Cache params+0x264 node's params+0x48 object with
	//  {base, second, params+0x1C, float params+0x20, 0};
	//  otherwise triggers 0x231 with {base, params+0x1C, float
	//  params+0x20, 0}. Then the pop(1) gate (state 1 enters
	//  there). State 2 enters at the pop(2) gate. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (1 returns cleanly); every other
	//  path pops the callstack (@0x48E470). Null guards are
	//  port-side.
	static void Handler_7F1580(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			if (params[0x08 / sizeof(uint32_t)] != 0x5B)
			{
				thread->PopFromCallstack();
				return;
			}
			const float timer = *reinterpret_cast<const float*>(&params[0x20 / sizeof(uint32_t)]);
			const uint32_t cache5A8 = ParamWord(CacheScriptNode, 0x5A8);
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48);
			if (params[0x18 / sizeof(uint32_t)] != 0)
			{
				int buf[5] = {
					(int)(cache5A8 + params[0x10 / sizeof(uint32_t)]),
					(int)(cache5A8 + params[0x14 / sizeof(uint32_t)]),
					(int)params[0x1C / sizeof(uint32_t)], 0, 0
				};
				*(float*)&buf[3] = timer;
				Trig86A340(target, 0x232, buf);
			}
			else
			{
				int buf[4] = {
					(int)(cache5A8 + params[0x10 / sizeof(uint32_t)]),
					(int)params[0x1C / sizeof(uint32_t)], 0, 0
				};
				*(float*)&buf[2] = timer;
				Trig86A340(target, 0x231, buf);
			}
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		default:
			thread->PopFromCallstack();
			return;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
		return;

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7F1B70,
	//  objdump): runs Helper_7F1880 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise,
	//  when the CacheScriptNode params+0x254 node's
	//  params+0x90 word is nonzero (or the node is disabled,
	//  @0x88C8D0), zeroes thread local slot 0; journals 0xC,
	//  zeroes params+0x38; tail decrease (@0x48CD50).
	static void State_7F1B70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F1880(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			bool zeroSlot = true;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				zeroSlot = !disabled;
			}
			if (zeroSlot)
				thread->CurrentLocalSlot(0) = 0;
			node->_86B4B0(0xC);
			node->m_Parameters[0x38 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F1C10,
	//  objdump): clears params+0x3C through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (journal 0xD); a saved callstack ref
	//  bails to the tail decrease; a zeroed slot journals 0xC
	//  and zeroes params+0x38; tail decrease (@0x48CD50).
	static void State_7F1C10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t pair[2] = {0, params[0x3C / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0xD);
		params[0x3C / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (pair[0] == 0)
		{
			node->_86B4B0(0xC);
			params[0x38 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F1CC0,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, clears the
	//  Sleeping bit and sets the frame-wait deadline to -1
	//  ([thread+0x34] &= ~0x1000000, [thread+0x30] = -1);
	//  tail decrease (@0x48CD50).
	static void State_7F1CC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F1C80,
	//  objdump): when params+0x38 is zero, runs Helper_7F1880
	//  into a temp, journals 0xC and stores the result into
	//  params+0x38; tail decrease (@0x48CD50).
	static void State_7F1C80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x38 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7F1880(thread, &tmp);
			node->_86B4B0(0xC);
			node->m_Parameters[0x38 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1EA (@0x7F1840,
	//  objdump): journals 0xB on this node, zeroes
	//  params+0x34, stores method information pairing
	//  Handler_7F16B0 -> null on this node with a null baked
	//  dummy (field_4 = -1, @0x48CDF0); tail decrease
	//  (@0x48CD50).
	static void State_7F1840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xB);
			node->m_Parameters[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F16B0, -1, nullptr,
		                               node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F1B30,
	//  objdump): when params+0x34 is zero and params+0x38 is
	//  nonzero, stores method information pairing
	//  Handler_7F1AB0 -> Handler_7F16B0 on this node with
	//  GlobalScriptsArray[308] (@0xA3BC74) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F1B30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (params && params[0x34 / sizeof(uint32_t)] == 0 &&
		    params[0x38 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7F1AB0, 0, &Handler_7F16B0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[308]);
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

	//  Purpose: first args word of a method call (zero for null
	//  args; native dereferences directly).
	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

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

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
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

	//  Purpose: tutorial-resolve helper @0x7F1880 (cdecl
	//  (thread, &out); called by states 0x7F1B70/0x7F1C80):
	//  walks the node+0x44 link chain ([next+0x34] links); per
	//  link, HasPropertyId (@0x86A130) with CacheScriptNode
	//  params+0x1D0 gates the rest (zero advances). Polls
	//  property 0 (@0x869E80) on the link: -1 advances. Property
	//  1 == 1 journals 0x10, re-polls property 0 and list216
	//  op9-pushes {poll0 result, params+0x48}; otherwise
	//  journals 0xF, re-polls property 0 and list216
	//  op9-pushes {poll0 result, params+0x44} (GlobalScriptsArray
	//  [216] list(integer) ops via vtable+0x44). Tail: journal
	//  0xF; count = [params+0x44 object +8] / elemSize216:
	//  positive triggers 0x230 on the Cache params+0x264 node's
	//  params+0x48 object with {this node}; a saved callstack
	//  ref returns without writing *out; params+0x18 == 1 then
	//  journals 2, copies params+0x14 into params+0x10 (journal
	//  0x10), Clones params+0x48 through list216 (@0x8717D0)
	//  into a temp, journals 0xF, Deletes &params+0x44
	//  (@0x8718D0), stores the temp word into params+0x44,
	//  triggers 0x230 again (saved-ref bail), journals 2 and
	//  restores params+0x10. Final: journal 0xF, list216 op3
	//  over {params+0x44 word}, journal 0x10, list216 op3 over
	//  {params+0x48}, writes *out = 1. Null guards are port-side
	//  (elemSize 0 yields count 0).
	static void Helper_7F1880(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];

		uint32_t link = *(const uint32_t*)((const char*)node + 0x44);
		while (link != 0)
		{
			Node* const linkNode = (Node*)(uintptr_t)link;
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0x1D0)};
			if (linkNode)
				((Entity*)linkNode)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(linkNode, 0, poll0);
				if (poll0 != 0xFFFFFFFFu)
				{
					uint32_t poll1 = 0;
					PollWord_869E80(linkNode, 1, poll1);
					if (poll1 == 1)
					{
						node->_86B4B0(0x10);
						PollWord_869E80(linkNode, 0, poll0);
						int buf9[2] = { (int)poll0,
						                (int)(uintptr_t)&params[0x48 / sizeof(uint32_t)] };
						if (list216)
							list216->PerformOperation(9, buf9);
					}
					else
					{
						node->_86B4B0(0xF);
						PollWord_869E80(linkNode, 0, poll0);
						int buf9[2] = { (int)poll0,
						                (int)(uintptr_t)&params[0x44 / sizeof(uint32_t)] };
						if (list216)
							list216->PerformOperation(9, buf9);
					}
				}
			}
			link = *(const uint32_t*)(uintptr_t)(link + 0x34);
		}

		node->_86B4B0(0xF);
		bool entered = false;
		{
			const int32_t elemSize = ListElemSize(list216);
			uint32_t count = 0;
			const uint32_t listObj = params[0x44 / sizeof(uint32_t)];
			if (listObj && elemSize != 0)
				count = *(const uint32_t*)(uintptr_t)(listObj + 8) / (uint32_t)elemSize;
			if ((int32_t)count > 0)
			{
				int buf[1] = { (int)(uintptr_t)node };
				Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48),
				           0x230, buf);
				if (thread->HasCallStackRef())
					return;
				if (params[0x18 / sizeof(uint32_t)] == 1)
				{
					entered = true;
					const uint32_t saved10 = params[0x10 / sizeof(uint32_t)];
					node->_86B4B0(2);
					params[0x10 / sizeof(uint32_t)] = params[0x14 / sizeof(uint32_t)];
					node->_86B4B0(0x10);
					int cloneBuf[2] = {0, (int)params[0x48 / sizeof(uint32_t)]};
					if (list216)
						list216->Clone((const int*)cloneBuf, cloneBuf);
					node->_86B4B0(0xF);
					if (list216)
						list216->Delete((char*)&params[0x44 / sizeof(uint32_t)]);
					params[0x44 / sizeof(uint32_t)] = (uint32_t)cloneBuf[0];
					int buf2[1] = { (int)(uintptr_t)node };
					Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48),
					           0x230, buf2);
					if (thread->HasCallStackRef())
						return;
					node->_86B4B0(2);
					params[0x10 / sizeof(uint32_t)] = saved10;
				}
			}
		}
		(void)entered;

		node->_86B4B0(0xF);
		{
			int* pp[1] = {(int*)&params[0x44 / sizeof(uint32_t)]};
			if (list216)
				list216->PerformOperation(3, pp);
		}
		node->_86B4B0(0x10);
		{
			int* pp[1] = {(int*)&params[0x48 / sizeof(uint32_t)]};
			if (list216)
				list216->PerformOperation(3, pp);
		}
		*out = 1;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Tutorial", "Node", false, true);

		//  *(inst+0x60) = 0x7F1AB0 (native ctor).
		inst->SetField60(&Handler_7F1AB0);

		inst->AddMember(0x5b7, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x87e, (char*)"1", 0);
		inst->AddMember(0x87f, (char*)"1", 0);
		inst->AddMember(0x880, (char*)"false", 0);
		inst->AddMember(0x881, (char*)"true", 0);
		inst->AddMember(0x882, (char*)"3.000000", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x883, (char*)"1", 0);
		inst->AddMember(0x884, nullptr, 0);
		inst->AddMember(0x885, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F1AB0, &State_7F1B70);
		inst->AddMethod(0x13c, &Handler_7F1AB0, &State_7F1C10);
		inst->AddMethod(0x1a0, &Handler_7F1AB0, &State_7F1CC0);
		inst->AddMethod(0x1d7, &Handler_7F1AB0, &State_7F1C80);
		inst->AddMethod(0x1ea, &Handler_7F16B0, &State_7F1840);
		inst->AddMethod(0x1fb, &Handler_7F1AB0, &State_7F1B30);

		inst->AddLocal(&Handler_7F1AB0, tINTEGER);
		inst->AddLocal(&Handler_7F16B0, nullptr);
		inst->AddLocal(&Handler_7F1580, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Tutorial::Create();
