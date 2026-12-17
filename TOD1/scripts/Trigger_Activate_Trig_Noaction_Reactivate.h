// Trigger_Activate_Trig_Noaction_Reactivate script class. Native ctor @0x7F12F0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Trig_Noaction_Reactivate", "Node", 0, 0),
// field_60 = 0x7F06E0, 22 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F06E0, state 0x7F0770
//   method 0x13c: thread 0x7F06E0, state 0x7F0830
//   method 0x1a0: thread 0x7F06E0, state 0x7F1100
//   method 0x1d7: thread 0x7F06E0, state 0x7F1250
//   method 0x1e7: thread 0x7F06E0, state 0x7F0760
//   method 0x1fb: thread 0x7F06E0, state 0x7F1200
//   method 0x203: thread 0x7F06E0, state 0x7F0940
class Trigger_Activate_Trig_Noaction_Reactivate : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F06E0
	//  (field_60; thread handler for all Reactivate methods,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  decrement the stack size word and pop the callstack, 1
	//  returns); state 0 adjusts the stack by 1 (@0x48E6A0)
	//  into the park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_7F06E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7F0770,
	//  objdump): runs Helper_7F0560 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 0xD, zeroes params+0x3C; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0x11, zeroes
	//  params+0x4C; tail decrease (@0x48CD50).
	static void State_7F0770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F0560(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xD);
			params[0x3C / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0x11);
			params[0x4C / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F0830,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x3C (journal 0xD; a zeroed slot
	//  also journals 0x11 and zeroes params+0x4C), +0x40
	//  (0xE), +0x44 (0xF), +0x28 (8) — writing each pair[0]
	//  back, with a saved-callstack-ref bail to the tail
	//  decrease between slots; tail decrease (@0x48CD50).
	static void State_7F0830(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearSlot = [&](int offset, uint32_t journal) -> uint32_t
		{
			uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};

		const uint32_t cleared3C = clearSlot(0x3C, 0xD);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared3C == 0)
		{
			node->_86B4B0(0x11);
			params[0x4C / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x40, 0xE);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x44, 0xF);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x28, 8);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F1100,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7F1070(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7F1100(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7F1070(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F1250,
	//  objdump): when params+0x4C is zero, runs Helper_7F0560
	//  into a temp, journals 0x11 and stores the result into
	//  params+0x4C; a saved callstack ref or a zero result goes
	//  to the tail decrease. When params+0x48 is nonzero:
	//  journals 0xB, zeroes float params+0x34 (journal 0xC),
	//  zeroes params+0x38 (journal 0xE), zeroes params+0x40,
	//  then runs Helper_7F1150; when params+0x48 is zero but
	//  params+0x2C is nonzero, also runs Helper_7F1150; tail
	//  decrease (@0x48CD50).
	static void State_7F1250(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x4C / sizeof(uint32_t)] == 0)
		{
			uint32_t* const params = node->m_Parameters;
			int tmp = 0;
			Helper_7F0560(thread, &tmp);
			node->_86B4B0(0x11);
			params[0x4C / sizeof(uint32_t)] = (uint32_t)tmp;
			if (!thread->HasCallStackRef() && tmp != 0)
			{
				if (params[0x48 / sizeof(uint32_t)] != 0)
				{
					node->_86B4B0(0xB);
					*reinterpret_cast<float*>(&params[0x34 / sizeof(uint32_t)]) = 0.0f;
					node->_86B4B0(0xC);
					params[0x38 / sizeof(uint32_t)] = 0;
					node->_86B4B0(0xE);
					params[0x40 / sizeof(uint32_t)] = 0;
					ScriptThread::CurrentScriptNode = node;
					Helper_7F1150(thread);
				}
				else if (params[0x2C / sizeof(uint32_t)] != 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_7F1150(thread);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F0760,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f0760 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F0760(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F1200,
	//  objdump): when params+0x48 is zero and params+0x4C is
	//  nonzero, runs Helper_7F1150(thread, 0); when both are
	//  zero, journals 9 and stores 1 into params+0x2C; tail
	//  decrease (@0x48CD50) on every path.
	static void State_7F1200(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x48 / sizeof(uint32_t)] == 0)
		{
			uint32_t* const params = node->m_Parameters;
			if (params[0x4C / sizeof(uint32_t)] != 0)
			{
				Helper_7F1150(thread);
			}
			else
			{
				node->_86B4B0(9);
				params[0x2C / sizeof(uint32_t)] = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x203 (@0x7F0940,
	//  objdump): stores 0 into thread local slot 0 directly
	//  ([[thread+8]+4][CurrentLocalOffset] = 0 via [0xA3B760]);
	//  tail decrease (@0x48CD50).
	static void State_7F0940(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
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

	//  Purpose: poll one script-entity property word (@0x86A6A0):
	//  Node::GetScriptEntityPropertyValue(node, id, &out); out zeroed
	//  first (character_sound_ctrl PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used by
	//  @0x631940: true when the string word is empty (compared
	//  against the empty-string constant @0x9B3356; the repo
	//  StringType has no PerformOperation override,
	//  Trigger_Activate_Mounted_Gun StringIsEmpty_631940
	//  precedent). A null word counts as empty (port-side guard).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so the
	//  port's ListType implementation owns the params layout
	//  (Trigger_Activate_Mounted_Gun ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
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

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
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

	//  Purpose: native @0x488290 pool strdup (master_control_load_ctrl
	//  PoolStrdup_488290 precedent): give a string word its own
	//  owned copy (new char[len+1] + strcpy here, paired with
	//  ReleaseStringWord_4778D0 below).
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory (master_control_load_ctrl
	//  ReleaseStringWord_4778D0 precedent): free an owned string
	//  word before it is replaced; the slot is zeroed here
	//  (native leaves the slot unchanged, freeing only).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node; called by Helper_7F0560 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot thunk), so this
	//  is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; a
	//     non-empty name also needs 0x5B7 == 0xB. Then finds that
	//     name below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the
	//     node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. Null guards are port-side.
	static void Thunk_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t ebx = 1;
		bool tail = false;

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail with ebx = 1.
		auto doPropCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			ebx = 0xB;
			if (!StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != ebx)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* const current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			int findArgs[2] = {0, (int)word};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7a = PollWord_86A6A0(node, 0x5B7);
			const uint32_t v7b = PollWord_86A6A0(node, 0x5B7);
			return (v7a == 0xB || v7b == 0xE) ? 2 : 1;
		};

		int code = -1;
		if (PollWord_86A6A0(node, 0x5B5) == 0)
		{
			Node* const common = CommonScriptNode;
			const uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 1)
		{
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 2)
		{
			Node* parent = node->m_Parent;
			const uint32_t word =
				(uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 4)
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			const uint32_t word =
				(uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 3)
			code = doPropCase(true);
		else if (PollWord_86A6A0(node, 0x5B5) == 5)
			code = doPropCase(false);
		else
			tail = true;

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
		{
			ebx = 1;
			tail = true;
		}
		if (!tail)
			return;

		//  0x631CF2: tail.
		int actionArgs[2] = {0, (int)(uintptr_t)"ActionList"};
		node->HasProperty(actionArgs);
		if (actionArgs[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			uint32_t clearParams[2] = {list, 0};
			ListOp_Entity(3, clearParams);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* const cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, ebx, value);
				if (value != 0)
				{
					PollWord_869E80(child, ebx, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				uint32_t pushParams[2] = {(uint32_t)(uintptr_t)child, itemList};
				ListOp_Entity(9, pushParams);
			}

			Node* const parent = node->m_Parent;
			int reactArgs[2] = {0, (int)(uintptr_t)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = ebx;
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290), runs tSTRING
	//  PerformOperation 8/7 on the name word and, when the index
	//  result exceeds 10, operations 10/1 (the latter against
	//  the "actionsound" literal); when the operation-10 word is
	//  nonzero it calls CallPropertySetter(0x5BA, {0, node+0x44
	//  word}) on pair[1]. Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. Structural port:
	//  tSTRING PerformOperation is the DataType base no-op in the
	//  port, so the buffers stay zero-initialized and the 0x5BA
	//  setter is not reached here (documented deviation;
	//  Trigger_Activate_Camera Helper_632060 precedent).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		Node* pairNode = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		uint32_t nameWord = 0;
		if (pairNode)
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)pairNode + 0x44);
			Node* node44Ptr = (Node*)(uintptr_t)node44;
			if (node44Ptr)
			{
				const char* name = node44Ptr->GetName();
				nameWord = name ? PoolStrdup_488290(name) : 0;

				DataType* const stringType = tSTRING;
				if (stringType)
				{
					int buf8[2] = {0, (int)nameWord};
					stringType->PerformOperation(8, buf8);
					int buf7[2] = {0, (int)nameWord};
					stringType->PerformOperation(7, buf7);
					if (buf7[0] > 10)
					{
						int buf10[3] = {0, 0xB, (int)nameWord};
						stringType->PerformOperation(10, buf10);
						int buf1[2] = {0, (int)(uintptr_t)"actionsound"};
						stringType->PerformOperation(1, buf1);
						uint32_t released = (uint32_t)buf1[0];
						ReleaseStringWord_4778D0(released);
						if (buf10[0] != 0)
						{
							uint32_t setterPair[2] = {0, node44};
							pairNode->CallPropertySetter(0x5BA, setterPair);
						}
					}
				}
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		if (pair)
			pair[0] = 1;
	}

	//  Purpose: name-match pair helper @0x632000 (cdecl
	//  (thread, pair); pair[1] = node word): walks the
	//  pair[1]+0x44 link chain ([next+0x34] links), running
	//  tSTRING PerformOperation 1 over {"AICtrl" (@0x9BDE40),
	//  GetName (@0x48C3E0)} per link (buf {0, "AICtrl", name});
	//  the first nonzero result stores the link word into
	//  pair[0] and returns; chain exhaustion stores pair[0] = 0.
	//  tSTRING PerformOperation is the DataType base no-op in
	//  the port, so the buffer stays zero-initialized and the
	//  walk always exhausts here (documented deviation,
	//  Helper_632060 precedent). Null guards are port-side.
	static void Helper_632000(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		uint32_t link = 0;
		if (pair[1])
			link = *(const uint32_t*)(uintptr_t)(pair[1] + 0x44);
		while (link != 0)
		{
			Node* const linkNode = (Node*)(uintptr_t)link;
			const char* const linkName = linkNode->GetName();
			int buf[3] = {0, (int)(uintptr_t)"AICtrl", (int)(uintptr_t)linkName};
			if (tSTRING)
				tSTRING->PerformOperation(1, buf);
			if (buf[0] != 0)
			{
				pair[0] = link;
				return;
			}
			link = *(const uint32_t*)(uintptr_t)(link + 0x34);
		}
		pair[0] = 0;
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Helper_7F1070 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA. When the node's 0x5BA word is nonzero it sends
	//  script -5 with that word to the CacheScriptNode params+0x254
	//  node's params+0x3C node (gating on a callstack ref). Then,
	//  when the node has "APBonus" (@0x9C04E0) and its 0x5BC word
	//  is positive, it fires TriggerGlobalScript 0x127 with that
	//  word on the CacheScriptNode params+0x268 node's params+0x20
	//  node. pair is not written. Null guards are port-side.
	static void Thunk_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {PollWord_86A6A0(node, 0x5BA)};
			SendScript869E60(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int hasAPBonus[2] = {0, (int)(uintptr_t)"APBonus"};
		node->HasProperty(hasAPBonus);
		if (hasAPBonus[0] == 0)
			return;

		if ((int32_t)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		Trig86A340(target, 0x127, &value);
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7F1150 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's (node->m_Parent) 0x5BF word
	//  into 0x5B4. pair is not written. Null guards are port-side
	//  (native dereferences the parent unchecked; a missing parent
	//  leaves the copied value 0).
	static void Thunk_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		if (PollWord_86A6A0(node, 0x5B5) != 1)
			return;

		uint32_t word = 0;
		Node* const parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: reactivate mode dispatcher @0x7F0960 (cdecl
	//  (thread, 0); called by Helper_7F1070): switches on
	//  params+0x10. Default (and 0xB) returns. Cases 0x78/0x82/
	//  0x6A gate on the CacheScriptNode params+0x258 node's
	//  params+0x24 object (zero returns): 0x78 polls property
	//  0xF5 (@0x86A6A0) twice on it (zero first result returns)
	//  and triggers global script 0x1D8 on the second result
	//  word; 0x82 triggers 0x15F; 0x6A triggers 0x163. Cases
	//  0x56/0x55/0x51/0x81/0x50/0x3C/0x3B/0x3A trigger
	//  0x239/0x203/0x238/0x237/0x236/0x1A2/0x235/0x234 (null
	//  args) on the params+0x3C object. Case 0x39 triggers
	//  0x233 on it with {0, params+0x28}. Case 0x2B triggers
	//  0x19D on it with {0, params+0x50, float params+0x58,
	//  float params+0x5C}. Cases 0x7A/0x2D poll property 0x5BF
	//  on the node+0x40 object (0x2D first requires Cache254
	//  params+0x30 node's params+0xD4 word zero), save the
	//  params+0x20 float, GetWorldPos (@0x88CA80) on the
	//  params+0x3C object, and trigger 0xD7 on it with an
	//  11-word buffer whose loaded words are {saved float20 /
	//  second poll, this node, this node, 0, 0.0f x3, worldPos
	//  xyz, 0} (native buffer slots alias stack/arg slots;
	//  zero-initialized reconstruction). Case 0xA polls 0x5BF
	//  and 0x7FD on the node+0x40 object, triggers 0x19F on the
	//  params+0x3C object with {node+0x40 word, poll5BF,
	//  poll7FD}, bails on a saved callstack ref, repeats the
	//  polls and triggers 0x1A1 the same way, bails again, then
	//  triggers 0x216 with {node+0x40 word, 5, 0}. Case 0x1D:
	//  poll property 0x12 on the params+0x3C object (zero
	//  returns); sweep 1 polls count property 6 and per index
	//  poll 4, journals 4 on the object and triggers 0x13E on
	//  chain elements (params+0x3C list chain, Cache65 scale),
	//  bailing on a saved callstack ref; sweep 2 polls count
	//  property 7 and per index reads/writes property 0x5B8
	//  (@0x86A6A0/@0x86BB80), sets property 0x5BE = 0 on chain
	//  elements (CallPropertySetter @0x86A6C0); tail adds script
	//  property 0x12 = 0 on the object (@0x869EA0). Null guards
	//  are port-side.
	static void Helper_7F0960(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const obj3C = (Node*)(uintptr_t)params[0x3C / sizeof(uint32_t)];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		switch (params[0x10 / sizeof(uint32_t)])
		{
		case 0x78:
		{
			Node* const w258 = ParamNode(CacheScriptNode, 0x258);
			Node* const w24 = w258 ? (Node*)(uintptr_t)ParamWord(w258, 0x24) : nullptr;
			if (!w24)
				return;
			uint32_t out5F5 = 0;
			w24->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&out5F5);
			if (out5F5 == 0)
				return;
			w24->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&out5F5);
			Trig86A340((Node*)(uintptr_t)out5F5, 0x1D8, nullptr);
			return;
		}

		case 0x82:
		{
			Node* const w258 = ParamNode(CacheScriptNode, 0x258);
			Node* const w24 = w258 ? (Node*)(uintptr_t)ParamWord(w258, 0x24) : nullptr;
			if (!w24)
				return;
			Trig86A340(w24, 0x15F, nullptr);
			return;
		}

		case 0x6A:
		{
			Node* const w258 = ParamNode(CacheScriptNode, 0x258);
			Node* const w24 = w258 ? (Node*)(uintptr_t)ParamWord(w258, 0x24) : nullptr;
			if (!w24)
				return;
			Trig86A340(w24, 0x163, nullptr);
			return;
		}

		case 0x56: Trig86A340(obj3C, 0x239, nullptr); return;
		case 0x55: Trig86A340(obj3C, 0x203, nullptr); return;
		case 0x51: Trig86A340(obj3C, 0x238, nullptr); return;
		case 0x81: Trig86A340(obj3C, 0x237, nullptr); return;
		case 0x50: Trig86A340(obj3C, 0x236, nullptr); return;
		case 0x3C: Trig86A340(obj3C, 0x1A2, nullptr); return;
		case 0x3B: Trig86A340(obj3C, 0x235, nullptr); return;
		case 0x3A: Trig86A340(obj3C, 0x234, nullptr); return;

		case 0x39:
		{
			int buf[2] = {0, (int)params[0x28 / sizeof(uint32_t)]};
			Trig86A340(obj3C, 0x233, buf);
			return;
		}

		case 0x2B:
		{
			int buf[4] = {0, (int)params[0x50 / sizeof(uint32_t)], 0, 0};
			*(float*)&buf[2] = *reinterpret_cast<const float*>(&params[0x58 / sizeof(uint32_t)]);
			*(float*)&buf[3] = *reinterpret_cast<const float*>(&params[0x5C / sizeof(uint32_t)]);
			Trig86A340(obj3C, 0x19D, buf);
			return;
		}

		case 0x7A:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out5BF = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&out5BF);
			const int savedFloat20 = (int)params[0x20 / sizeof(uint32_t)];
			Vector4f worldPos;
			if (obj3C)
				obj3C->GetWorldPos(worldPos);
			int buf[11] = {0};
			if (out5BF != 0)
			{
				uint32_t out5BF2 = 0;
				if (node40)
					node40->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&out5BF2);
				buf[0] = savedFloat20;
				buf[2] = (int)(uintptr_t)node;
				buf[3] = (int)(uintptr_t)node;
				*(float*)&buf[7] = worldPos.x;
				*(float*)&buf[8] = worldPos.y;
				*(float*)&buf[9] = worldPos.z;
				(void)out5BF2;
			}
			else
			{
				buf[2] = (int)(uintptr_t)node;
				buf[3] = (int)(uintptr_t)node;
				*(float*)&buf[7] = worldPos.x;
				*(float*)&buf[8] = worldPos.y;
				*(float*)&buf[9] = worldPos.z;
			}
			Trig86A340(obj3C, 0xD7, buf);
			return;
		}

		case 0x2D:
		{
			Node* const w254 = ParamNode(CacheScriptNode, 0x254);
			Node* const w30 = w254 ? (Node*)(uintptr_t)ParamWord(w254, 0x30) : nullptr;
			if (w30 && ParamWord(w30, 0xD4) != 0)
				return;
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out5BF = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&out5BF);
			Vector4f worldPos;
			if (obj3C)
				obj3C->GetWorldPos(worldPos);
			int buf[11] = {0};
			if (out5BF != 0)
			{
				uint32_t out5BF2 = 0;
				if (node40)
					node40->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&out5BF2);
				buf[1] = (int)out5BF2;
				buf[2] = (int)(uintptr_t)node;
				*(float*)&buf[7] = worldPos.x;
				*(float*)&buf[8] = worldPos.y;
				*(float*)&buf[9] = worldPos.z;
			}
			else
			{
				buf[2] = (int)(uintptr_t)node;
				*(float*)&buf[7] = worldPos.x;
				*(float*)&buf[8] = worldPos.y;
				*(float*)&buf[9] = worldPos.z;
			}
			Trig86A340(obj3C, 0xD7, buf);
			return;
		}

		case 0xA:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			auto pollPair = [&](uint32_t& out5BF, uint32_t& out7FD)
			{
				out5BF = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
				if (node40)
					node40->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&out5BF);
				out7FD = 0;
				if (node40)
					node40->GetScriptEntityPropertyValue(0x7FD, (uint8_t*)&out7FD);
			};
			uint32_t out5BF = 0, out7FD = 0;
			pollPair(out5BF, out7FD);
			{
				int buf[3] = { (int)(uintptr_t)node40, (int)out5BF, (int)out7FD };
				Trig86A340(obj3C, 0x19F, buf);
			}
			if (thread && thread->HasCallStackRef())
				return;
			pollPair(out5BF, out7FD);
			{
				int buf[3] = { (int)(uintptr_t)node40, (int)out5BF, (int)out7FD };
				Trig86A340(obj3C, 0x1A1, buf);
			}
			if (thread && thread->HasCallStackRef())
				return;
			{
				int buf[3] = { (int)(uintptr_t)node40, 5, 0 };
				Trig86A340(obj3C, 0x216, buf);
			}
			return;
		}

		case 0x1D:
		{
			uint32_t poll12 = 0;
			PollWord_869E80(obj3C, 0x12, poll12);
			if (poll12 == 0)
				return;
			uint32_t count6 = 0;
			PollWord_869E80(obj3C, 6, count6);
			for (int i = 0; (int32_t)count6 - 1 >= i; ++i)
			{
				uint32_t discarded = 0;
				PollWord_869E80(obj3C, 4, discarded);
				if (obj3C)
					obj3C->_86B4B0(4);
				Node* const elem = ElemAt(params[0x3C / sizeof(uint32_t)], i, list65);
				Trig86A340(elem, 0x13E, nullptr);
				if (thread && thread->HasCallStackRef())
					return;
				PollWord_869E80(obj3C, 6, count6);
			}
			uint32_t count7 = 0;
			PollWord_869E80(obj3C, 7, count7);
			for (int i = 0; (int32_t)count7 - 1 >= i; ++i)
			{
				uint32_t out5B8 = 0;
				if (obj3C)
					obj3C->GetScriptEntityPropertyValue(0x5B8, (uint8_t*)&out5B8);
				if (obj3C)
					obj3C->_86BB80(0x5B8, &out5B8);
				Node* const elem = ElemAt(params[0x3C / sizeof(uint32_t)], i, list65);
				{
					int setterWord = 0;
					if (elem)
						elem->CallPropertySetter(0x5BE, &setterWord);
				}
				PollWord_869E80(obj3C, 7, count7);
			}
			AddProp869EA0(obj3C, 0x12, 0);
			return;
		}

		default:
			return;
		}
	}

	//  Purpose: reactivate settle helper @0x7F1070 (cdecl
	//  (thread, 0); called by Helper_7F1150): runs
	//  Helper_7F0960; a saved callstack ref returns. Runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (pair {node, 0}: native writes the node into pair[0]);
	//  a saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node+0x40 object,
	//  journals 0x10, and zeroes params+0x48 when nonzero.
	static void Helper_7F1070(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7F0960(thread);
		if (thread->HasCallStackRef())
			return;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		node->_86B4B0(0x10);
		if (out5B9 != 0)
			node->m_Parameters[0x48 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: reactivate timer helper @0x7F1150 (cdecl
	//  (thread, 0); called by states 0x7F1200/0x7F1250):
	//  journals 9 on this node, zeroes params+0x2C, runs the
	//  @0x631F90 pair thunk under CommonTriggerScriptNode
	//  (pair {node, 0}: native writes the node into pair[0]);
	//  a saved callstack ref returns. params+0x34 float timer
	//  > 0 sends script -6 (@0x869E60) to the CacheScriptNode
	//  params+0x254 node's params+0x50 object with {this node,
	//  0x13, timer}; otherwise runs Helper_7F1070 under this
	//  node.
	static void Helper_7F1150(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		node->_86B4B0(9);
		params[0x2C / sizeof(uint32_t)] = 0;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		const float timer = *reinterpret_cast<const float*>(&params[0x34 / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7F1070(thread);
	}

	//  Purpose: reactivate resolve helper @0x7F0560 (cdecl
	//  (thread, &out); called by states 0x7F0770/0x7F1250):
	//  probes this node under CommonTriggerScriptNode through
	//  the @0x631940 pair thunk (full port above);
	//  zero pair[0] writes *out = 0. Otherwise Helper_632060
	//  runs (always pair[0] = 1 in the port's structural copy);
	//  a zero there also writes *out = 0. Modes params+0x10 ==
	//  0xB or params+0x14 == 1 skip to the scene phase.
	//  Otherwise Helper_632000 (name-match walk over the
	//  params+0x3C chain) runs under CommonTriggerScriptNode;
	//  a saved callstack ref returns without writing *out.
	//  A zero pair[0] walks the params+0x3C+0x44 chain:
	//  HasPropertyId(Cache params+0xCC) nonzero and poll
	//  property 0 == 9 journals 0xD and stores the link into
	//  params+0x3C, then the scene phase. params+0x10 == 0x2D
	//  or 0x7A skips to the scene phase; otherwise journals
	//  0xD and stores pair[0] into params+0x3C. Scene phase:
	//  GetScene (@0x88C570), journal 7, FindNode_Impl
	//  (@0x88EB60) on the scene with {0, params+0x24}, journal
	//  8, stores the found word into params+0x28; a saved
	//  callstack ref returns without writing *out; otherwise
	//  writes *out = 1. Helper_632000's tSTRING op stays a
	//  no-op in the port, so its pair[0] is always 0 and the
	//  chain-walk path below is taken (documented deviation).
	//  Null guards are port-side.
	static void Helper_7F0560(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		auto scenePhase = [&]()
		{
			Entity* const scene = node->GetScene();
			node->_86B4B0(7);
			int findArgs[2] = {0, (int)params[0x24 / sizeof(uint32_t)]};
			if (scene)
				((Node*)scene)->FindNode_Impl(findArgs);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		};

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}
		uint32_t pair2[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair2);
		if (pair2[0] == 0)
		{
			*out = 0;
			return;
		}

		if (params[0x10 / sizeof(uint32_t)] != 0xB &&
		    params[0x14 / sizeof(uint32_t)] != 1)
		{
			uint32_t pair3[2] = {0, params[0x3C / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Helper_632000(thread, pair3);
			if (thread->HasCallStackRef())
				return;
			if (pair3[0] == 0)
			{
				uint32_t link = 0;
				if (params[0x3C / sizeof(uint32_t)])
					link = *(const uint32_t*)(uintptr_t)(params[0x3C / sizeof(uint32_t)] + 0x44);
				while (link != 0)
				{
					Node* const linkNode = (Node*)(uintptr_t)link;
					int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
					if (linkNode)
						((Entity*)linkNode)->HasPropertyId(hasBuf);
					if (hasBuf[0] != 0)
					{
						uint32_t poll0 = 0;
						PollWord_869E80(linkNode, 0, poll0);
						if (poll0 == 9)
						{
							node->_86B4B0(0xD);
							params[0x3C / sizeof(uint32_t)] = link;
							break;
						}
					}
					link = *(const uint32_t*)(uintptr_t)(link + 0x34);
				}
			}
			else if (params[0x10 / sizeof(uint32_t)] != 0x2D &&
			         params[0x10 / sizeof(uint32_t)] != 0x7A)
			{
				node->_86B4B0(0xD);
				params[0x3C / sizeof(uint32_t)] = pair3[0];
			}
		}

		scenePhase();
		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Trig_Noaction_Reactivate", "Node", false, false);

		//  *(inst+0x60) = 0x7F06E0 (native ctor).
		inst->SetField60(&Handler_7F06E0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b7, (char*)"10", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x888, (char*)"0.000000", 0);
		inst->AddMember(0x889, (char*)"10.000000", 0);
		inst->AddMember(0x88a, nullptr, 0);
		inst->AddMember(0x88b, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x66f, (char*)"false", 0);
		inst->AddMember(0x88d, (char*)"false", 0);
		inst->AddMember(0x668, (char*)"10.000000", 0);
		inst->AddMember(0x669, (char*)"1.000000", 0);

		inst->AddMethod(0x13b, &Handler_7F06E0, &State_7F0770);
		inst->AddMethod(0x13c, &Handler_7F06E0, &State_7F0830);
		inst->AddMethod(0x1a0, &Handler_7F06E0, &State_7F1100);
		inst->AddMethod(0x1d7, &Handler_7F06E0, &State_7F1250);
		inst->AddMethod(0x1e7, &Handler_7F06E0, &State_7F0760);
		inst->AddMethod(0x1fb, &Handler_7F06E0, &State_7F1200);
		inst->AddMethod(0x203, &Handler_7F06E0, &State_7F0940);

		inst->AddLocal(&Handler_7F06E0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Trig_Noaction_Reactivate::Create();
