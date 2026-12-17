//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x68AED0, Handler_689890 @0x689890 (field_60; methods
//    0x13A/0x13C/0x13E/0x144/0x164/0x2F8), State_689970 @0x689970
//    (0x13A), State_689910 @0x689910 (0x13C), State_68AE90 @0x68AE90
//    (0x13E), State_68AEB0 @0x68AEB0 (0x144), State_689AE0 @0x689AE0
//    (0x164), State_689B40 @0x689B40 (0x2F8), Helper_68AD80 @0x68AD80
//    and Helper_68ADF0 @0x68ADF0, and the shared goodie dispatcher
//    Local_689F50 @0x689F50 (called from Helper_68AD80).
//
//  Default goodie: a pickup model whose params+0x0C selects a goodie
//  reaction id. The dispatcher fills the effect fields (params+0x34..
//  +0x5C) and resolves the per-reaction entries from the Cache lists at
//  +0x3D8/+0x3F0; the 0x2F8 state drives the picked-up animation, the
//  0x164 state configures the particle emitter. Null guards are
//  port-side (native dereferences directly).

class Goodie_Default : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk).
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: element scale (word count) of a list type at +0x24.
	static int ListElemScale(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: ParticleSystem emitter setters on the Cache+0x3F0 list
	//  entry: fade threshold (@0x8E6DB0) and radius (@0x8E6E50). Asm
	//  shims to the repo methods (mangled names from ParticleSystem.cpp.o;
	//  ParticleSystem.h is not included in this TU; default_GFX precedent),
	//  called with the emitter node as this.
	static void SetEmitterFadeThreshold_8E6DB0(Node* target, const float value)
	{
		((Goodie_Default*)(void*)target)->SetEmitterFadeThreshold_8E6DB0(value);
	}
	void SetEmitterFadeThreshold_8E6DB0(const float threshold)
		asm("_ZN14ParticleSystem23SetEmitterFadeThresholdEf");

	static void SetEmitterRadius_8E6E50(Node* target, const float value)
	{
		((Goodie_Default*)(void*)target)->SetEmitterRadius_8E6E50(value);
	}
	void SetEmitterRadius_8E6E50(const float radius)
		asm("_ZN14ParticleSystem16SetEmitterRadiusEf");

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words. Null guards are port-side.
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (listHandle < 0x1000000 || (listHandle & 3))
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (mid < 0x1000000 || (mid & 3))
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (base < 0x1000000 || (base & 3))
			return 0;
		//  Port guard: count bytes at [mid+8]; an out-of-range index or a
		//  non-list word read garbage (observed: a vtable word as a node).
		const int scale = ListElemScale(type);
		const uint32_t countBytes = *(const uint32_t*)(uintptr_t)(mid + 8);
		if (scale <= 0 || countBytes > 0x4000000 || index < 0 ||
			(uint32_t)(index * scale) * 4 >= countBytes)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
	}

	//  Purpose: element word by byte offset (the dispatcher's second list
	//  read uses the element size as a byte offset directly):
	//  [[list+4]+4] + byteOffset.
	static uint32_t ListWordAtByte(const uint32_t listHandle, const int byteOffset)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + byteOffset);
	}

	//  Purpose: shared goodie dispatcher @0x689F50 (called by
	//  Helper_68AD80): configure the current node for the reaction id in
	//  params+0x0C. It enables the aux quad tree, bumps the user type by
	//  0x800 once, sets property 0x1E2 = 1.0f on params+0x04 when set,
	//  triggers script 0x46 on the params+0x430 list entry, then stores
	//  the per-reaction poll word (params+0x30), the reaction id
	//  (params+0x20) and two table words (params+0x14 from Cache+0x3D8,
	//  params+0x18 from Cache+0x3F0). Finally it seeds the effect fields
	//  from the node position: 0x38..0x40 = pos, 0x44 = 0.5f, 0x48 =
   //  pi*1.5, 0x4C = 0, 0x50 = 2*pi, 0x54 = 0, 0x58 = 0.05f,
	//  0x5C = 0, 0x34 = 30.0f.
	static void Local_689F50(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->SetShouldUseAuxQuadTree(true);

		if (params[0x24 / sizeof(uint32_t)] == 0)
		{
			node->SetUserType(node->GetUserType() + 0x800);

			//  Native reads the thread flags word at +0x28 and, when bit 1 is
			//  clear, ORs (word + 2) into the node's low flag bits
			//  (@0x500BE0 = SetFlags((flags & 0xFFF) | arg)). The repo thread
			//  has no +0x28 word (m_ThreadFlags holds the priority bits), so
			//  the read is modelled as 0 (bit 1 clear).
			const uint32_t threadFlagsWord = 0;
			if (((threadFlagsWord >> 1) & 1) == 0)
				node->SetFlags((int)((node->m_Flags.m_Flags & 0xFFF) |
				                     (threadFlagsWord + 2)));
		}

		if (params[0x10 / sizeof(uint32_t)] != 0)
		{
			const float one = 1.0f;
			if (Node* const setter = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)])
				setter->CallPropertySetter(0x1E2, &one);
		}

		Node* const list430 = ParamNode(CacheScriptNode, 0x430);
		node->_86B4B0(0xEC);

		Node* const entry = (Node*)(uintptr_t)ListElemWord((uint32_t)(uintptr_t)list430, list65,
		                                                   (int)params[0x0C / sizeof(uint32_t)]);
		if (entry != nullptr)
		{
			int arg = (int)(uintptr_t)entry;
			entry->TriggerGlobalScript(0x46, &arg);
			if (thread->HasCallStackRef())
				return;
		}

		//  Per-reaction table: {reaction id, poll property, params+0x20
		//  word (-1 = leave), Cache+0x3D8 index, Cache+0x3F0 byte index,
		//  true = read property 0xB50 instead of polling}.
		struct ReactionRow
		{
			int id;
			int pollId;
			int param20;
			int indexA;
			int byteB;
			bool readB50;
		};
		static const ReactionRow rows[] = {
			{0x00, 0x00, 0xB2, 0x104, 0x7C, false},
			{0x01, 0x01, 0xB2, 0x104, 0x90, false},
			{0x02, 0x11, 0xB4, 0x10C, 0x88, false},
			{0x03, 0x02, 0xB3, 0x100, 0x78, false},
			{0x04, 0xB50, 0xB2, 0x108, 0x78, true},
			{0x05, 0x04, 0xB5, 0x110, 0x90, false},
			{0x06, 0x05, 0xB5, 0x110, 0x90, false},
			{0x07, 0x06, 0xB6, 0x124, 0x7C, false},
			{0x08, 0x07, 0xB6, 0x0FC, 0x7C, false},
			{0x09, 0x08, 0xB6, 0x128, 0x7C, false},
			{0x0A, 0x09, 0xB6, 0x12C, 0x7C, false},
			{0x0B, 0x0A, 0xB6, 0x138, 0x7C, false},
			{0x0C, 0x0B, 0xB6, 0x134, 0x7C, false},
			{0x0D, 0x0C, 0xB3, 0x138, 0x78, false},
			{0x0E, 0x0D, -1,   0x13C, 0x78, false},
			{0x0F, 0x0E, 0xB6, 0x140, 0x7C, false},
			{0x10, 0x0F, 0xB6, 0x144, 0x7C, false},
			{0x11, 0x10, 0xB6, 0x148, 0x7C, false},
			{0x12, 0x12, 0xB4, 0x10C, 0x88, false},
			{0x13, 0x13, 0xB4, 0x10C, 0x88, false},
			{0x14, 0x14, 0xB7, 0x10C, 0x80, false},
			{0x15, 0x15, 0xB7, 0x10C, 0x80, false},
		};

		const ReactionRow* row = nullptr;
		for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
		{
			if (rows[i].id == (int)params[0x0C / sizeof(uint32_t)])
			{
				row = &rows[i];
				break;
			}
		}

		if (!row)
		{
			node->_86B4B0(10);
			params[0x30 / sizeof(uint32_t)] = 0;
		}
		else
		{
			int polled = 0;
			if (row->readB50)
				node->GetScriptEntityPropertyValue(0xB50, (uint8_t*)&polled);
			else
				PollWord_869E80(node, row->pollId, &polled);
			node->_86B4B0(10);
			params[0x30 / sizeof(uint32_t)] = (uint32_t)polled;

			if (row->param20 != -1)
			{
				node->_86B4B0(6);
				params[0x20 / sizeof(uint32_t)] = (uint32_t)row->param20;
			}

			{
				Node* const listA = ParamNode(CacheScriptNode, 0x3D8);
				Node* const listB = ParamNode(CacheScriptNode, 0x3F0);
				node->_86B4B0(0xD6);
				node->_86B4B0(3);
				params[0x14 / sizeof(uint32_t)] =
					ListElemWord((uint32_t)(uintptr_t)listA, list65, row->indexA);
				node->_86B4B0(0xDC);
				node->_86B4B0(4);
				params[0x18 / sizeof(uint32_t)] =
					ListWordAtByte((uint32_t)(uintptr_t)listB,
					               ListElemScale(list65) * row->byteB);
			}
		}

		Vector4f pos;
		node->GetPos(pos);
		node->_86B4B0(0x0C);
		*(float*)&params[0x38 / sizeof(uint32_t)] = pos.x;
		*(float*)&params[0x3C / sizeof(uint32_t)] = pos.y;
		*(float*)&params[0x40 / sizeof(uint32_t)] = pos.z;
		node->_86B4B0(0x0D);
		*(float*)&params[0x44 / sizeof(uint32_t)] = 0.5f;
		node->_86B4B0(0x0E);
		*(float*)&params[0x48 / sizeof(uint32_t)] = 4.712389f;
		node->_86B4B0(0x0F);
		params[0x4C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x10);
		*(float*)&params[0x50 / sizeof(uint32_t)] = 6.2831855f;
		node->_86B4B0(0x11);
		params[0x54 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x12);
		*(float*)&params[0x58 / sizeof(uint32_t)] = 0.05f;
		node->_86B4B0(0x13);
		params[0x5C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x0B);
		*(float*)&params[0x34 / sizeof(uint32_t)] = 30.0f;
	}

	//  Purpose: helper @0x68AD80 (called by State_68AE90): run the shared
	//  dispatcher Local_689F50, then, when no saved callstack ref exists,
	//  journal 0xDC and trigger script 0xF7 on the current node with
	//  {node}.
	static void Helper_68AD80(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Local_689F50(thread);
		if (!thread->HasCallStackRef())
		{
			if (node)
				node->_86B4B0(0xDC);
			int arg = (int)(uintptr_t)node;
			if (node)
				node->TriggerGlobalScript(0xF7, &arg);
		}
	}

	//  Purpose: helper @0x68ADF0 (called by State_68AEB0): when params+0x10
	//  is set, trigger script 0x67 (bail on callstack ref); when
	//  params+0x18 is set, journal 0xDC and TriggerScript(0x48, 0xFA,
	//  {node}); finally journal 0xDC and TriggerScript(0x48, 0xFA, {node}).
	static void Helper_68ADF0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		if (params[0x10 / sizeof(uint32_t)] != 0)
		{
			node->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				return;
		}
		if (params[0x18 / sizeof(uint32_t)] != 0)
		{
			int arg = (int)(uintptr_t)node;
			node->TriggerScript(0x48, 0xFA, (const uint8_t*)&arg);
			if (thread->HasCallStackRef())
				return;
		}
		node->_86B4B0(0xDC);
		int arg = (int)(uintptr_t)node;
		node->TriggerScript(0x48, 0xFA, (const uint8_t*)&arg);
	}

	//  Purpose: park handler @0x689890 (field_60; thread handler for all
	//  six methods): state 0 adjusts by 5 locals; states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref exists
	//  (-1 releases, 1 returns); any other state releases. Release drops
	//  five stack words then pops. Park epilogue: state 1, Sleeping set /
	//  SleepRealTime cleared, scene time read, sleep until -1.
	static void Handler_689890(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto release = [&]()
		{
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x689970, objdump):
	//  when params+0x24 is clear, journal 1 and params+0x0C =
	//  params+0x1C; zero local 3; set the parent's fade threshold twice
	//  (0.03f); property 0x1F = 0.5f on the parent; resolve
	//  "CameraSoundEmitter" under Cache+0x260 into params+0x10
	//  (journal 2); then, if no callstack ref, tune the particle system
	//  from Cache+0x3F0 at index params+0x08 (journal 0xDC, fade 0.02f,
	//  radius 0.4f). Decrease tail.
	static void State_689970(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const parent = node->m_Parent;

		if (params[0x24 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = params[0x1C / sizeof(uint32_t)];
		}

		thread->CurrentLocalSlot(3) = 0;
		if (parent)
		{
			parent->SetFadeThreshold(0.03f);
			parent->SetFadeThreshold(0.03f);
			const float half = 0.5f;
			parent->CallPropertySetter(0x1F, &half);

			int findArgs[2] = {0, (int)(uintptr_t)"CameraSoundEmitter"};
			Node* const cached = ParamNode(CacheScriptNode, 0x260);
			if (cached)
				cached->FindNode_Impl(findArgs);
			node->_86B4B0(2);
			params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

			if (!thread->HasCallStackRef())
			{
				Node* const list = ParamNode(CacheScriptNode, 0x3F0);
				node->_86B4B0(0xDC);
				Node* const emitter = (Node*)(uintptr_t)ListElemWord(
					(uint32_t)(uintptr_t)list, (DataType*)GlobalScriptsArray[65],
					(int)params[0x20 / sizeof(uint32_t)]);
				if (emitter && Node::IsLiveRegisteredNode(emitter))
				{
					SetEmitterFadeThreshold_8E6DB0(emitter, 0.02f);
					SetEmitterRadius_8E6E50(emitter, 0.4f);
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x689910, objdump):
	//  clear the params+0x28 node pair when its node is tagged for unload
	//  (CurrentScriptNode = CommonScriptNode, @0x629490), journal 8 and
	//  store the cleared word back; Decrease tail.
	static void State_689910(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x28 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = pair[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x164 (@0x689AE0, objdump):
	//  journal 0xDC on the current node and trigger script 0x48 with
	//  selector 0xFA plus {node} on the Cache+0x3F0 list entry at index
	//  params+0x08; Decrease tail.
	static void State_689AE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const list = ParamNode(CacheScriptNode, 0x3F0);
		node->_86B4B0(0xDC);
		Node* const element = (Node*)(uintptr_t)ListElemWord(
			(uint32_t)(uintptr_t)list, (DataType*)GlobalScriptsArray[65],
			node->m_Parameters ? (int)node->m_Parameters[0x20 / sizeof(uint32_t)] : 0);
		if (element)
		{
			int arg = (int)(uintptr_t)node;
			element->TriggerScript(0x48, 0xFA, (const uint8_t*)&arg);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2F8 (@0x689B40, objdump): the
	//  goodie pickup animation driver. Journal 9, clear params+0x2C,
	//  poll the params+0x28 node's property 0x1E and trigger 0x4CC with
	//  {params+0x0C, params+0x30} on it; when the polled node's property
	//  0x5BE is set, run the mode-specific 0x246 vector scripts (modes
	//  5/6 and 0x14/0x15), fire 0xE6 on params+0x10, then advance the
	//  animation and, for modes 0x14/0x15 or 2/0x12/0x13, push a pair
	//  through GlobalScriptsArray[334] op 0xB.
	static void State_689B40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		node->_86B4B0(9);
		params[0x2C / sizeof(uint32_t)] = 0;
		local(4) = (int)params[0x28 / sizeof(uint32_t)];

		int polled = 0;
		Node* const pollOwner = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
		PollWord_869E80(pollOwner, 0x1E, &polled);
		local(0) = polled;

		if (polled != 0)
		{
			Node* const polledNode = (Node*)(uintptr_t)polled;
			int buf[2] = {(int)params[0x0C / sizeof(uint32_t)],
			              (int)params[0x30 / sizeof(uint32_t)]};
			polledNode->TriggerGlobalScript(0x4CC, buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			int prop5BE = 0;
			polledNode->GetScriptEntityPropertyValue(0x5BE, (uint8_t*)&prop5BE);
			if (prop5BE == 0)
				goto tail8;

			if (params[0x10 / sizeof(uint32_t)] != 0)
			{
				int buf2[2] = {(int)params[0x14 / sizeof(uint32_t)], -1};
				((Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)])->TriggerGlobalScript(0xE6, buf2);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}

			if (params[0x18 / sizeof(uint32_t)] != 0)
			{
				Node* const c268 = ParamNode(CacheScriptNode, 0x268);
				const int targetNode = c268 ? (int)ParamWord(c268, 0x1C) : 0;
				const int mode = (int)params[0x0C / sizeof(uint32_t)];
				Vector4f pos;
				node->GetWorldPos(pos);

				if (mode == 5 || mode == 6)
				{
					const int value = (int)(float)params[0x30 / sizeof(uint32_t)];
					uint32_t vec[5] = {(uint32_t)value, *(uint32_t*)&pos.x,
					                   *(uint32_t*)&pos.y, *(uint32_t*)&pos.z, 4};
					if (targetNode)
						((Node*)(uintptr_t)targetNode)->TriggerGlobalScript(0x246, vec);
				}
				else if (mode == 0x14 || mode == 0x15)
				{
					const int value = (int)(float)params[0x30 / sizeof(uint32_t)];
					const float posYMinusHalf = pos.y - 0.5f;
					uint32_t vec[5] = {(uint32_t)value, *(uint32_t*)&pos.x,
					                   *(uint32_t*)&posYMinusHalf,
					                   *(uint32_t*)&pos.z, 6};
					if (targetNode)
						((Node*)(uintptr_t)targetNode)->TriggerGlobalScript(0x246, vec);
				}
			}

			{
				node->_86B4B0(9);
				params[0x2C / sizeof(uint32_t)] = 1;
				Node* const list = ParamNode(CacheScriptNode, 0x3F0);
				node->_86B4B0(0xDC);
				Node* const element = (Node*)(uintptr_t)ListElemWord(
					(uint32_t)(uintptr_t)list, list65, (int)params[0x20 / sizeof(uint32_t)]);
				if (element)
				{
					int arg = (int)(uintptr_t)node;
					element->TriggerScript(0x48, 0xFA, (const uint8_t*)&arg);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}

			{
				const int mode = (int)params[0x0C / sizeof(uint32_t)];
				int branch = 0;
				if (mode == 0x14 || mode == 0x15)
					branch = 0x34;
				else if (mode == 2 || mode == 0x12 || mode == 0x13)
					branch = 0x38;

				if (branch != 0)
				{
					Node* const list = ParamNode(CacheScriptNode, 0x2B0);
					const int target = list ? (int)ParamWord(list, branch) : 0;
					node->_86B4B0((branch == 0x34) ? 5 : 6);

					int prop5 = 0;
					PollWord_869E80(node->m_Parent, 5, &prop5);
					int prop6 = 0;
					PollWord_869E80((Node*)(uintptr_t)prop5, 6, &prop6);

					DataType* const type334 = (DataType*)GlobalScriptsArray[334];
					int buf[3] = {prop6, 1, target};
					if (type334)
						type334->PerformOperation(0xB, buf);
				}
			}
		}

	tail8:
		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x68AE90, objdump):
	//  Helper_68AD80(thread); Decrease tail.
	static void State_68AE90(ScriptThread* thread, void*)
	{
		Helper_68AD80(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x68AEB0, objdump):
	//  Helper_68ADF0(thread); Decrease tail.
	static void State_68AEB0(ScriptThread* thread, void*)
	{
		Helper_68ADF0(thread);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Goodie_Default", "Model", false, false);
		inst->AddMember(0x68a, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x11bc, nullptr, 0);
		inst->AddMember(0x11bd, nullptr, 0);
		inst->AddMember(0x11be, nullptr, 0);
		inst->AddMember(0x11bf, nullptr, 0);
		inst->AddMember(0x11c0, (char*)"false", 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0xa13, nullptr, 0);
		inst->AddMember(0x11c1, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0xa5d, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0xa5e, nullptr, 0);
		inst->AddMember(0xa5f, nullptr, 0);
		inst->AddMember(0xa60, nullptr, 0);
		inst->AddMember(0xa61, nullptr, 0);
		inst->AddMember(0xa62, nullptr, 0);
		inst->SetField60(&Handler_689890);
		inst->AddMethod(0x13a, &Handler_689890, &State_689970);
		inst->AddMethod(0x13c, &Handler_689890, &State_689910);
		inst->AddMethod(0x13e, &Handler_689890, &State_68AE90);
		inst->AddMethod(0x144, &Handler_689890, &State_68AEB0);
		inst->AddMethod(0x164, &Handler_689890, &State_689AE0);
		inst->AddMethod(0x2f8, &Handler_689890, &State_689B40);
		inst->AddLocal(&Handler_689890, tEntity);
		inst->AddLocal(&Handler_689890, tNUMBER);
		inst->AddLocal(&Handler_689890, tNUMBER);
		inst->AddLocal(&Handler_689890, tTRUTH);
		inst->AddLocal(&Handler_689890, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

Goodie_Default::Create();
