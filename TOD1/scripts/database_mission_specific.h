class database_mission_specific : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset (native
	//  dereferences the current node's params unchecked; null
	//  guards here are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset, or
	//  null when the word is not a plausible heap node pointer.
	static Node* ParamNode(Node* node, unsigned byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		Node* const candidate = (Node*)(uintptr_t)word;
		return Node::IsLiveRegisteredNode(candidate) ? candidate : nullptr;
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is
	//  zeroed first (HUD_SettingsMenu PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out). Out is
	//  zeroed first (character_sound_ctrl PollWord_86A6A0
	//  precedent).
	static void PollWord_86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: direct script send (@869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (Trigger_Activate_Color SendScript precedent).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: repo ListType op5 (size) on a list word held in
	//  a parameter/local word (enemy_speaks Helper_644DE0
	//  precedent for type Global[65]; used here for [65]/[216]).
	static int ListCountOf(DataType* type, const uint32_t listWord)
	{
		int count = 0;
		if (type && listWord)
		{
			int* pp[2] = {&count, (int*)&listWord};
			type->PerformOperation(5, pp);
		}
		return count;
	}

	//  Purpose: repo ListType op10 ([] integer) element word of
	//  a list word at an index (enemy_speaks precedent).
	static uint32_t ListElemOf(DataType* type, const uint32_t listWord, const int index)
	{
		uint32_t out = 0;
		int idx = index;
		if (type && listWord)
		{
			int* pp[3] = {(int*)&out, &idx, (int*)&listWord};
			type->PerformOperation(10, pp);
		}
		return out;
	}

	//  Purpose: repo ListType op11 ([] integer, x) element
	//  assignment at an index (native stores via
	//  (*type)[0x44] with {&idx, &x, &list}).
	static void ListAssignOf(DataType* type, const uint32_t listWord, const int index, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		int idx = index;
		uint32_t word = value;
		uint32_t list = listWord;
		int* pp[3] = {&idx, (int*)&word, (int*)&list};
		type->PerformOperation(11, pp);
	}

	//  Purpose: repo ListType op9 (push_back x) with the repo
	//  pointer-slot convention {x, &list} (enemy_speaks
	//  Helper_644EF0 precedent).
	static void ListPushBackOf(DataType* type, const uint32_t listWord, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[2] = {(int*)(uintptr_t)value, (int*)&list};
		type->PerformOperation(9, pp);
	}

	//  Purpose: s_genericres slot (GlobalScriptsArray[255],
	//  fields {pResource, pPlaceholder}) operations for local
	//  slot 7: ReturnNew (@87AE70) allocates a zeroed 2-word
	//  buffer, Delete (@87AE10) frees it, Clone (@87AD80)
	//  copies the 2 words (character_sound_ctrl
	//  GenericResReturnNew/Delete/CloneInto precedent; the
	//  port zeroes the slot after Delete, native does not).
	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResCloneInto(int& slot, const uint32_t* srcWords)
	{
		if (!srcWords)
			return;
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
		{
			buf = new uint32_t[2]();
			slot = (int)(uintptr_t)buf;
		}
		buf[0] = srcWords[0];
		buf[1] = srcWords[1];
	}

	//  Purpose: first word of the s_genericres buffer in a
	//  local slot (native reads [*slotPtr]), or 0 when the
	//  slot buffer is absent (port-side guard).
	static uint32_t GenericResFirstWord(const int& slot)
	{
		const uint32_t* buf = (const uint32_t*)(uintptr_t)(uint32_t)slot;
		return buf ? buf[0] : 0;
	}

	//  Purpose: element count and element base of the nested
	//  GlobalScriptsArray[403] list(list(s_genericres)) word
	//  at a Cache params+0x254 -> +0x40 node's params+0x14,
	//  transliterating the native raw addressing
	//  (character_sound_ctrl State_5EACD0 / character_
	//  animation_ctrl State_50D8F0 precedent): the inner list
	//  word is read at [[listWord+4]+4+scale403*strideMul]
	//  (strideMul 4 in the first walk of each state, 0x18 in
	//  the second), its byte size at +8 divided by the [336]
	//  element size gives the count, and +4 is the inner
	//  element buffer. Pointer guards are port-side.
	static bool List403Elems(const uint32_t listWord, const uint32_t strideMul,
	                         int& count, uint32_t& elemBase, int& scale336)
	{
		count = 0;
		elemBase = 0;
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		const int32_t scale403 = type403 ? *(const int32_t*)((const char*)type403 + 0x24) : 0;
		scale336 = type336 ? *(const int32_t*)((const char*)type336 + 0x24) : 0;
		if (!listWord || listWord < 0x1000000 || scale336 == 0)
			return false;
		const uint32_t midWord = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (midWord < 0x1000000)
			return false;
		const uint32_t strideWord = *(const uint32_t*)(uintptr_t)(midWord + 4 + (uint32_t)scale403 * strideMul);
		if (strideWord < 0x1000000)
			return false;
		count = (int)(*(const uint32_t*)(uintptr_t)(strideWord + 8)) / scale336;
		elemBase = *(const uint32_t*)(uintptr_t)(strideWord + 4);
		return elemBase != 0;
	}

	//  Purpose: park thread handler for the
	//  database_mission_specific data script (Folder record of
	//  mission-specific resource lists; its two states rebuild
	//  the Cache category lists and scan the Cache254
	//  genericres lists). Handler @0x6487A0 (field_60; thread
	//  handler for methods 0x13B/0x144 and all 16 locals;
	//  objdump/REA): state 0 AdjustStackSize(16) @48E6A0 then
	//  ReturnNew (@87AE70 on GlobalScriptsArray[255]) the
	//  s_genericres local at slot 7 and parks; states 1/2 gate
	//  pop(2) @48E8F0 when [thread+0x3C] is set (-1 -> cleanup,
	//  1 -> plain return, otherwise park); any other state goes
	//  straight to cleanup. Cleanup @0x6487E1 Deletes slot 7
	//  (@87AE10), subtracts 16 from the stack size word, and
	//  tail-calls PopFromCallstack @48E470. Park epilogue:
	//  state=1, Sleeping set / SleepRealTime cleared, scene
	//  time read, sleep until -1 (database_enemy_speaks
	//  Handler_644CE0 shape, sized 16 with the genericres slot).
	static void Handler_6487A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(16);
			GenericResReturnNew(thread->CurrentLocalSlot(7));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto CLEANUP;
				if (result == 1)
					return;
			}
			break;

		default:
			goto CLEANUP;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
		return;

	CLEANUP:
		GenericResDelete(thread->CurrentLocalSlot(7));
		for (int i = 0; i < 16; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: documented no-op stub for the native
	//  Purpose: call Shadow::SetComplexity(1) (@543B00) on a
	//  genericres element node in State_648860's second walk,
	//  when the polled word names a live Shadow node.
	static void SetShadowComplexityMeshPrecise(uint32_t nodeWord)
	{
		if (nodeWord < 0x1000000)
			return;
		Node* const node = (Node*)(uintptr_t)nodeWord;
		if (EntityType::IsParentOf(tShadow, node))
			((Shadow*)node)->SetComplexity(MESHPRECIE);
	}

	//  Purpose: shared helper @0x62F5D0 (cdecl (thread, buf),
	//  called by State_648860's second genericres walk under
	//  CommonScriptNode). Builds the Global[334] list(truth)
	//  "truth list": sized to CurrentScriptNode params+0x1B0 + 1
	//  (all true), then entries are cleared to false according to
	//  the probe node buf[1]'s properties (0x2AF state cascade,
	//  0x36D/0x2D sub-state, 0x287/0x288 range pair under
	//  property 1 == 2), and 0xC..0xF also when buf[2] != 0.
	//  Finally the list is cloned into buf[0] (the old buf[0] list
	//  is deleted) and the working list is freed. Global[334] list
	//  ops used: 3 clear, 9 push_back, 0xB assign(index, x).
	//  buf[2] is the send result seeded by the caller.
	static void Helper_62F5D0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		if (!type334)
			return;

		Node* const probe = (Node*)(uintptr_t)buf[1];
		uint32_t list = 0;
		uint32_t tmp = 0;

		type334->ReturnNew(&list);   //  @4C8A50
		tmp = list;
		{
			int* pp[1] = {(int*)&tmp};
			type334->PerformOperation(3, pp);
		}

		const uint32_t* const params =
			ScriptThread::CurrentScriptNode ? ScriptThread::CurrentScriptNode->m_Parameters : nullptr;
		const int bound = params ? (int)params[0x1b0 / sizeof(uint32_t)] : -1;
		for (int i = 0; i <= bound; ++i)
			ListPushBackOf(type334, list, 1);

		auto set = [&](const int index, const int value)
		{
			ListAssignOf(type334, list, index, (uint32_t)value);
		};
		auto poll2AF = [&]() -> uint32_t
		{
			uint32_t v = 0;
			PollWord_86A6A0(probe, 0x2AF, v);
			return v;
		};
		auto poll36D = [&]() -> uint32_t
		{
			uint32_t v = 0;
			PollWord_86A6A0(probe, 0x36D, v);
			return v;
		};
		auto poll2D = [&]() -> uint32_t
		{
			uint32_t v = 0;
			PollWord_86A6A0(probe, 0x2D, v);
			return v;
		};

		const uint32_t v2af = poll2AF();
		if (v2af == 0)                  //  @0x6301A0
		{
			int v = 0;
			if (poll2D() == 7)
				v = 1;
			else if (poll2D() == 8)
				v = 2;
			if (probe && probe->m_ScriptEntity)
				probe->CallPropertySetter(0x36D, &v);   //  @86A6C0
			if (poll36D() == 1)
				set(0, 0);
			else if (poll36D() == 2)
				set(0xb, 0);
			else
			{
				set(0xb, 0);
				set(0, 0);
			}
		}
		else if (v2af == 8)             //  @0x630130
		{
			if (poll36D() == 1)
				set(0, 0);
			else if (poll36D() == 2)
				set(2, 0);
			else
			{
				set(0, 0);
				set(2, 0);
			}
		}
		else if (v2af == 0xa)           //  @0x62FB92
		{
			const uint32_t v = poll2D();
			if (v == 3 || v == 4)
			{
				set(0, 0); set(1, 0); set(2, 0);
			}
			else if (v == 5)
			{
				set(0xb, 0); set(0, 0); set(1, 0); set(2, 0);
			}
			else if (v == 6)
			{
				set(0xb, 0); set(0, 0);
			}
			else if (v == 7)
			{
				set(0xb, 0); set(0, 0); set(2, 0); set(3, 0); set(1, 0);
				set(0xc, 0); set(0xd, 0); set(0xe, 0); set(0xf, 0); set(0, 0);
			}
			else if (poll36D() == 2)
			{
				set(0xb, 0); set(1, 0); set(2, 0);
			}
			else
			{
				set(0xb, 0); set(0, 0); set(1, 0); set(2, 0);
			}
		}
		else if (v2af == 0xb)           //  @0x62FB17
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(4, 0); set(5, 0); set(8, 0);
			}
		}
		else if (v2af == 0xc)           //  @0x62FAF5
		{
			if (poll36D() == 1)
				set(2, 0);
		}
		else if (v2af == 0xe)           //  @0x62FA3D
		{
			const uint32_t v = poll2D();
			if (v == 5)
			{
				set(0xc, 0); set(0xd, 0); set(0xe, 0); set(0xf, 0); set(0, 0);
			}
			else if (v != 7)
			{
				set(0, 0);
			}
		}
		else if (v2af == 0x12)          //  @0x62F9BC
		{
			const uint32_t v = poll2D();
			if (v == 1)
				set(0, 0);
			else if (v == 6)
				set(0xb, 0);
			else
			{
				set(0xb, 0);
				set(0, 0);
			}
		}
		else if (v2af == 0x1a)          //  @0x62F941
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(6, 0); set(0xd, 0);
			}
		}
		else if (v2af == 0x1e)          //  @0x62F834
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(3, 0); set(9, 0);
			}
			else if (poll36D() == 2)
			{
				set(2, 0); set(3, 0); set(0xa, 0); set(7, 0);
			}
			else
			{
				set(0, 0); set(9, 0);
			}
		}
		else if (v2af == 9)            //  @0x62F796
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(2, 0); set(0xa, 0); set(7, 0);
			}
			else if (poll36D() == 2)
			{
				set(2, 0); set(1, 0); set(0xa, 0); set(7, 0);
			}
			else
			{
				set(1, 0); set(2, 0);
			}
		}

		//  @0x62FE2A: property-1 gate and 0x287/0x288 range pair.
		uint32_t prop1 = 0;
		PollWord_869E80(probe, 1, prop1);
		if (prop1 == 2)
		{
			uint32_t wordA = 0;
			uint32_t wordB = 0;
			PollWord_86A6A0(probe, 0x287, wordA);
			PollWord_86A6A0(probe, 0x288, wordB);
			float rangeA = 0.0f;
			float rangeB = 0.0f;
			std::memcpy(&rangeA, &wordA, sizeof(rangeA));
			std::memcpy(&rangeB, &wordB, sizeof(rangeB));
			if (rangeA >= rangeB)     //  comiss / jb: skip when A < B
			{
				set(0x12, 0); set(0x13, 0); set(0x14, 0); set(0x15, 0);
				set(9, 0); set(0xa, 0); set(0x16, 0); set(0x17, 0); set(0x18, 0);
			}
		}

		//  @0x62FFCF: buf[2] (send result) gate.
		if (buf[2] == 0)
		{
			set(0xe, 0); set(0xf, 0); set(0xc, 0); set(0xd, 0);
		}

		//  @0x630070: hand the truth list to the caller.
		uint32_t clone = list;
		type334->Clone((const int*)&clone, (int*)&clone);    //  @8717D0
		type334->Delete((char*)buf);                        //  @8718D0
		buf[0] = clone;
		type334->Delete((char*)&list);
	}

	//  Purpose: recursive child-chain categorizer @0x649140
	//  (cdecl (thread, Node**); called by Helper_6493F0 on the
	//  current node): walks the first-child chain of *nodePtr
	//  (node+0x44), and for each child passing HasPropertyId
	//  (@86A130, Cache params+0xCC word) with property 0 ==
	//  0x11: property 1 == 1 and property 2 != 0x17 records the
	//  child by poll-2 index into the Cache params+0x420 list
	//  (journal 0xE8 on Cache, journal 0 on the entry node,
	//  then push_back poll-2 onto the entry node's params+0x04
	//  Global[216] list); property 1 == 6 categorizes the
	//  child by poll-3 index into the Cache params+0x438 list
	//  when that slot is still 0 (journal 0xEE) or the
	//  params+0x43C list otherwise (journal 0xEF), journals 1
	//  on the entry node, push_backs the child onto its
	//  params+0x08 Global[65] list, journals 0xDB on Cache,
	//  and TriggerGlobalScript(0x53A, null) on the Cache
	//  params+0x3EC list element at the poll-3 index. Recurses
	//  into each child (bailing on a set thread callstack ref)
	//  then advances over next siblings (node+0x34).
	//  CurrentScriptNode is restored to the entry node before
	//  recursing, as native. Element reads use repo ops 10/11
	//  (enemy_speaks precedent).
	static void Helper_649140(ScriptThread* thread, Node** nodePtr)
	{
		if (!thread || !nodePtr || !*nodePtr)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		Node* const context = ScriptThread::CurrentScriptNode;

		for (Node* child = (*nodePtr)->m_FirstChild; child; child = child->m_NextSibling)
		{
			int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			child->HasPropertyId(hasArgs);
			if (hasArgs[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(child, 0, poll0);
				if (poll0 == 0x11)
				{
					uint32_t poll1 = 0;
					PollWord_869E80(child, 1, poll1);
					if (poll1 == 1)
					{
						uint32_t poll2 = 0;
						PollWord_869E80(child, 2, poll2);
						if (poll2 != 0x17)
						{
							const uint32_t list420 = ParamWord(CacheScriptNode, 0x420);
							if (CacheScriptNode)
								CacheScriptNode->_86B4B0(0xE8);
							PollWord_869E80(child, 2, poll2);
							ListAssignOf(list65, list420, (int)poll2, (uint32_t)(uintptr_t)child);
							if (context)
								context->_86B4B0(0);
							PollWord_869E80(child, 2, poll2);
							ListPushBackOf(list216, ParamWord(context, 0x04), poll2);
						}
					}
					else
					{
						PollWord_869E80(child, 1, poll1);
						if (poll1 == 6)
						{
							uint32_t poll3 = 0;
							PollWord_869E80(child, 3, poll3);
							const uint32_t list438 = ParamWord(CacheScriptNode, 0x438);
							if (CacheScriptNode)
								CacheScriptNode->_86B4B0(0xEE);
							if (ListElemOf(list65, list438, (int)poll3) == 0)
							{
								if (CacheScriptNode)
									CacheScriptNode->_86B4B0(0xEE);
								ListAssignOf(list65, list438, (int)poll3, (uint32_t)(uintptr_t)child);
							}
							else
							{
								if (CacheScriptNode)
									CacheScriptNode->_86B4B0(0xEF);
								ListAssignOf(list65, ParamWord(CacheScriptNode, 0x43C),
								             (int)poll3, (uint32_t)(uintptr_t)child);
							}
							if (context)
								context->_86B4B0(1);
							ListPushBackOf(list65, ParamWord(context, 0x08), (uint32_t)(uintptr_t)child);
							if (CacheScriptNode)
								CacheScriptNode->_86B4B0(0xDB);
							if (Node* const elem3ec = (Node*)(uintptr_t)ListElemOf(list65, ParamWord(CacheScriptNode, 0x3EC), (int)poll3))
								elem3ec->TriggerGlobalScript(0x53A, nullptr);
							if (thread->HasCallStackRef())
								return;
						}
					}
				}
			}

			ScriptThread::CurrentScriptNode = context;
			Node* childSlot = child;
			Helper_649140(thread, &childSlot);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: list-reset wrapper @0x6493F0 (cdecl (thread,
	//  arg); sole caller State_649470 with arg 0): journals 1
	//  on the current node, clears its params+0x08 Global[65]
	//  list (op3 on a local copy of the word, in place),
	//  journals 0, clears its params+0x04 Global[216] list the
	//  same way, then runs the categorizer Helper_649140 on
	//  the current node (CurrentScriptNode left set to it, as
	//  native).
	static void Helper_6493F0(ScriptThread* thread, void*)
	{
		Node* const context = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		if (!context || !context->m_Parameters)
			return;

		context->_86B4B0(1);
		{
			uint32_t listWord = context->m_Parameters[0x08 / sizeof(uint32_t)];
			if (list65 && listWord)
			{
				int* pp[1] = {(int*)&listWord};
				list65->PerformOperation(3, pp);
			}
		}
		context->_86B4B0(0);
		{
			uint32_t listWord = context->m_Parameters[0x04 / sizeof(uint32_t)];
			if (list216 && listWord)
			{
				int* pp[1] = {(int*)&listWord};
				list216->PerformOperation(3, pp);
			}
		}

		ScriptThread::CurrentScriptNode = context;
		Node* slotNode = context;
		Helper_649140(thread, &slotNode);
	}

	//  Purpose: active genericres-list walk shared by the two
	//  nested-list loops of State_648860/State_649470
	//  (character_sound_ctrl State_5EACD0 shape): journals 4
	//  on the Cache params+0x254 -> +0x40 node, pre-increments
	//  the cursor slot, and while it is below the [403]/[336]
	//  inner count Delete+Clones the cursor element into the
	//  s_genericres slot 7. The caller supplies the per-element
	//  body; returns false when the thread bailed (saved
	//  callstack ref) and the caller must go to its Decrease
	//  tail. The cursor slot is left at the count on exit.
	static bool WalkGenericResList403(ScriptThread* thread, const int cursorSlot,
	                                  const uint32_t strideMul, const std::function<bool(Node*)>& body)
	{
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		(void)type336;
		for (;;)
		{
			Node* const listNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
			if (listNode)
				listNode->_86B4B0(4);
			if (!thread)
				return false;
			thread->CurrentLocalSlot(cursorSlot) += 1;
			int count = 0;
			uint32_t elemBase = 0;
			int scale336 = 0;
			List403Elems(ParamWord(listNode, 0x14), strideMul, count, elemBase, scale336);
			if (!(thread->CurrentLocalSlot(cursorSlot) < count))
				return true;
			GenericResDelete(thread->CurrentLocalSlot(7));
			const uint32_t* srcWords = nullptr;
			if (elemBase)
			{
				const int cursor = thread->CurrentLocalSlot(cursorSlot);
				srcWords = (const uint32_t*)(uintptr_t)(elemBase + (uint32_t)(scale336 * cursor) * 4);
			}
			GenericResCloneInto(thread->CurrentLocalSlot(7), srcWords);
			if (!body(listNode))
				return false;
		}
	}

	//  Purpose: paired state for method 0x144 (@0x648860,
	//  objdump/REA): rebuilds the Cache mission-category
	//  lists from this Folder record and scans the Cache254
	//  genericres lists. Locals: slot0 = params+0x04 [216]
	//  element, slot1 = params+0x08 [65] element, slot2 =
	//  first loop cursor, slot3 = found flag, slot4 = poll-3
	//  index, slot5 = poll-4 node word, slot6 = second loop
	//  cursor, slot7 = s_genericres, slot8 = first [403] walk
	//  cursor, slot9 = second-walk success flag, slot10 =
	//  second-walk mismatch flag, slot11 = second [403] walk
	//  cursor.
	//  (1) slot2=-1; journal 0 on this node; walk the
	//  params+0x04 list (type [216]): every element != 0x17 is
	//  assigned (op11, value 0) into the Cache params+0x420
	//  list at its own index (journal 0xE8 on Cache first).
	//  (2) slot3=0, slot6=-1; journal 1; walk the params+0x08
	//  list (type [65]): slot1 = element, slot4 = poll 3 on
	//  it; when the Cache params+0x438 element at slot4 equals
	//  slot1, slot3=1 and the params+0x43C element at slot4 is
	//  assigned into the 0x438 list at slot4 (journals
	//  0xEE/0xEF on Cache); when the 0x43C element at slot4
	//  equals slot1, 0 is assigned into the 0x43C list at
	//  slot4 (journals 0xEF x2). With slot3 set: journal 6 on
	//  the Common84->+0x48 node, poll 4 on element 4 of its
	//  params+0x28 list into slot5; when slot5 != 0 and poll 5
	//  on slot5 != 0 and poll 0x2AF on that word equals slot4,
	//  SendScript(-33, {slot5}) to the Cache params+0x254 node
	//  (saved-ref bail to the Decrease tail).
	//  (3) When the Common84->+0x50 node's active texture set
	//  (@908190) is 0xD, SendScript(-17, null) to its +0x6C
	//  node (saved-ref bail).
	//  (4) _86A250(0x44, {elem20}) on the +0x50 node, elem20 =
	//  element 20 of the Cache params+0x420 list (journal 0xE8
	//  on Cache; saved-ref bail).
	//  (5) First [403] walk (slot8, stride x4): nonzero first
	//  words poll 0x69F (discarded) and
	//  TriggerGlobalScript(0x46, {elem25}) on the poll word,
	//  elem25 = element 25 of params+0x420 (saved-ref bail).
	//  (6) When slot3 != 0, second [403] walk (slot11,
	//  stride x0x18): journal 6 on the +0x48 node; poll 4 on
	//  its params+0x28 list element 4; on match with the
	//  genericres first word: poll 5 (nonzero gate), poll
	//  0xF5 (discarded), poll 5 again, SendScript(-2, {word})
	//  to the Cache params+0x290 node, run the @62F5D0 helper
	//  under CommonScriptNode, TriggerGlobalScript(0x1D9,
	//  {buf[0]}) on the first poll-5 word, Delete
	//  (Global[334]) the truth-list word, poll 0x21 on the
	//  genericres first word -> SetComplexity(1) @543B00 on
	//  that word (SetShadowComplexityMeshPrecise), poll
	//  0x21 again -> TriggerScript(0x41,0x41)
	//  on it (saved-ref bails), then slot9=1; on mismatch
	//  slot10=2. The poll-5-zero path also sets slot9=1.
	//  (7) Journal 1 on this node, clear its params+0x08
	//  [65] list (op3), DecreaseStateMessageCount. Null guards
	//  on the Cache/Common chains are port-side.
	static void State_648860(ScriptThread* thread, void*)
	{
		Node* const context = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto slot = [&](int index) -> int& { return thread->CurrentLocalSlot(index); };
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* const node48 = ParamNode(common84, 0x48);
		Node* const node50 = ParamNode(common84, 0x50);

		if (context && context->m_Parameters)
		{
			//  (1) params+0x04 [216] walk into Cache+0x420.
			slot(2) = -1;
			context->_86B4B0(0);
			slot(2) += 1;
			while (slot(2) < ListCountOf(list216, ParamWord(context, 0x04)))
			{
				const uint32_t elem = ListElemOf(list216, ParamWord(context, 0x04), slot(2));
				slot(0) = (int)elem;
				if (elem != 0x17)
				{
					const uint32_t list420 = ParamWord(CacheScriptNode, 0x420);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xE8);
					ListAssignOf(list65, list420, (int)elem, 0);
				}
				context->_86B4B0(0);
				slot(2) += 1;
			}

			//  (2) params+0x08 [65] walk over 0x438/0x43C.
			slot(3) = 0;
			slot(6) = -1;
			context->_86B4B0(1);
			slot(6) += 1;
			while (slot(6) < ListCountOf(list65, ParamWord(context, 0x08)))
			{
				const uint32_t elem1 = ListElemOf(list65, ParamWord(context, 0x08), slot(6));
				slot(1) = (int)elem1;
				uint32_t poll3 = 0;
				PollWord_869E80((Node*)(uintptr_t)elem1, 3, poll3);
				slot(4) = (int)poll3;
				const uint32_t list438 = ParamWord(CacheScriptNode, 0x438);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xEE);
				if (ListElemOf(list65, list438, slot(4)) == elem1)
				{
					slot(3) = 1;
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xEE);
					const uint32_t elem43c = ListElemOf(list65, ParamWord(CacheScriptNode, 0x43C), slot(4));
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xEF);
					ListAssignOf(list65, list438, slot(4), elem43c);
				}
				const uint32_t list43c2 = ParamWord(CacheScriptNode, 0x43C);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xEF);
				if (ListElemOf(list65, list43c2, slot(4)) == elem1)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xEF);
					ListAssignOf(list65, list43c2, slot(4), 0);
				}
				if (slot(3) != 0)
				{
					if (node48)
						node48->_86B4B0(6);
					uint32_t poll4 = 0;
					PollWord_869E80((Node*)(uintptr_t)ListElemOf(list65, ParamWord(node48, 0x28), 4), 4, poll4);
					slot(5) = (int)poll4;
					if (poll4 != 0)
					{
						uint32_t poll5word = 0;
						PollWord_869E80((Node*)(uintptr_t)poll4, 5, poll5word);
						if (poll5word != 0)
						{
							uint32_t poll2af = 0;
							PollWord_86A6A0((Node*)(uintptr_t)poll5word, 0x2AF, poll2af);
							if (poll2af == (uint32_t)slot(4))
							{
								uint32_t sendWord = poll4;
								SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -33, &sendWord);
								if (thread && thread->HasCallStackRef())
								{
									thread->DecreaseStateMessageCount();
									return;
								}
							}
						}
					}
				}
				context->_86B4B0(1);
				slot(6) += 1;
			}
		}

		//  (3) texture-set gate send -17.
		if (node50 && ((Character*)node50)->GetActiveTextureSet() == 0xD)
		{
			SendScript_869E60(ParamNode(common84, 0x6C), -17, nullptr);
			if (thread && thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		//  (4) dispatch 0x44 with element 20 of Cache+0x420.
		{
			const uint32_t list420 = ParamWord(CacheScriptNode, 0x420);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE8);
			uint32_t elem20 = ListElemOf(list65, list420, 20);
			if (node50)
				node50->_86A250(0x44, &elem20);
			if (thread && thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		//  (5) first [403] walk: trigger 0x46 per element.
		slot(8) = -1;
		GenericResDelete(slot(7));
		GenericResReturnNew(slot(7));
		const bool walked5 = WalkGenericResList403(thread, 8, 4, [&](Node*) -> bool {
			if (GenericResFirstWord(slot(7)) != 0)
			{
				uint32_t poll69f = 0;
				PollWord_86A6A0((Node*)(uintptr_t)GenericResFirstWord(slot(7)), 0x69F, poll69f);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xE8);
				uint32_t elem25 = ListElemOf(list65, ParamWord(CacheScriptNode, 0x420), 25);
				if (poll69f >= 0x1000000)
					((Node*)(uintptr_t)poll69f)->TriggerGlobalScript(0x46, &elem25);
				if (thread && thread->HasCallStackRef())
					return false;
			}
			return true;
		});
		if (!walked5)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		//  (6) second [403] walk when a category was found.
		if (slot(3) != 0)
		{
			slot(11) = -1;
			GenericResDelete(slot(7));
			GenericResReturnNew(slot(7));
			const bool walked6 = WalkGenericResList403(thread, 11, 0x18, [&](Node*) -> bool {
				const uint32_t firstWord = GenericResFirstWord(slot(7));
				if (firstWord != 0)
				{
					if (node48)
						node48->_86B4B0(6);
					uint32_t poll4 = 0;
					PollWord_869E80((Node*)(uintptr_t)ListElemOf(list65, ParamWord(node48, 0x28), 4), 4, poll4);
					if (firstWord == poll4)
					{
						uint32_t poll5first = 0;
						PollWord_869E80((Node*)(uintptr_t)firstWord, 5, poll5first);
						if (poll5first != 0)
						{
							uint32_t pollF5 = 0;
							PollWord_86A6A0((Node*)(uintptr_t)firstWord, 0xF5, pollF5);
							uint32_t poll5second = 0;
							PollWord_869E80((Node*)(uintptr_t)firstWord, 5, poll5second);
							//  Native buffer is 3 words: {0, poll-5 word,
							//  send result}; @62F5D0 reads buf[1] as the
							//  probe node, buf[2] as the send-result gate
							//  and writes the truth list into buf[0].
							uint32_t sendWord = 0;
							SendScript_869E60(ParamNode(CacheScriptNode, 0x290), -2, &sendWord);
							uint32_t buf62[3] = {0, poll5second, sendWord};
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_62F5D0(thread, buf62);
							uint32_t trigWord = buf62[0];
							if (poll5first >= 0x1000000)
								((Node*)(uintptr_t)poll5first)->TriggerGlobalScript(0x1D9, &trigWord);
							if (type334)
								type334->Delete((char*)&trigWord);
							if (thread && thread->HasCallStackRef())
								return false;
							uint32_t poll21 = 0;
							PollWord_869E80((Node*)(uintptr_t)firstWord, 0x21, poll21);
							if (poll21 >= 0x1000000)
								SetShadowComplexityMeshPrecise(poll21);
							PollWord_869E80((Node*)(uintptr_t)firstWord, 0x21, poll21);
							if (poll21 >= 0x1000000)
								((Node*)(uintptr_t)poll21)->TriggerScript(0x41, 0x41, nullptr);
							if (thread && thread->HasCallStackRef())
								return false;
						}
						slot(9) = 1;
					}
					else
					{
						slot(10) = 2;
					}
				}
				return true;
			});
			if (!walked6)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		//  (7) tail clear + decrease.
		if (context)
		{
			context->_86B4B0(1);
			uint32_t listWord = ParamWord(context, 0x08);
			if (list65 && listWord)
			{
				int* pp[1] = {(int*)&listWord};
				list65->PerformOperation(3, pp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x649470,
	//  objdump/REA): runs the categorizer setup Helper_6493F0,
	//  then two walks (slot14 cursor first at stride x4,
	//  slot15 second at stride x0x18) over the Cache254 -> +0x40
	//  node's params+0x14 [403]/[336] nested list with the
	//  s_genericres slot 7: per element, slot12 = first word
	//  of the cloned element; a zero first word sets slot10
	//  (+0x28) = 2 in the first walk only; a nonzero one polls
	//  property 5 into slot13 and, when nonzero,
	//  TriggerGlobalScript(0x30F, {slot12}) on the poll word
	//  (saved-ref bail to the Decrease tail). Ends with
	//  DecreaseStateMessageCount.
	static void State_649470(ScriptThread* thread, void*)
	{
		Helper_6493F0(thread, nullptr);
		if (thread && thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto slot = [&](int index) -> int& { return thread->CurrentLocalSlot(index); };

		slot(14) = -1;
		GenericResDelete(slot(7));
		GenericResReturnNew(slot(7));
		const bool walked1 = WalkGenericResList403(thread, 14, 4, [&](Node*) -> bool {
			const uint32_t firstWord = GenericResFirstWord(slot(7));
			slot(12) = (int)firstWord;
			if (firstWord == 0)
			{
				slot(10) = 2;
			}
			else
			{
				uint32_t poll5 = 0;
				PollWord_869E80((Node*)(uintptr_t)firstWord, 5, poll5);
				slot(13) = (int)poll5;
				if (poll5 != 0)
				{
					uint32_t trigWord = firstWord;
					if (poll5 >= 0x1000000)
						((Node*)(uintptr_t)poll5)->TriggerGlobalScript(0x30F, &trigWord);
					if (thread && thread->HasCallStackRef())
						return false;
				}
			}
			return true;
		});
		if (!walked1)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		slot(15) = -1;
		GenericResDelete(slot(7));
		GenericResReturnNew(slot(7));
		const bool walked2 = WalkGenericResList403(thread, 15, 0x18, [&](Node*) -> bool {
			const uint32_t firstWord = GenericResFirstWord(slot(7));
			slot(12) = (int)firstWord;
			if (firstWord != 0)
			{
				uint32_t poll5 = 0;
				PollWord_869E80((Node*)(uintptr_t)firstWord, 5, poll5);
				slot(13) = (int)poll5;
				if (poll5 != 0)
				{
					uint32_t trigWord = firstWord;
					if (poll5 >= 0x1000000)
						((Node*)(uintptr_t)poll5)->TriggerGlobalScript(0x30F, &trigWord);
					if (thread && thread->HasCallStackRef())
						return false;
				}
			}
			return true;
		});
		if (!walked2)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_mission_specific", "Folder", false, false);
		
		inst->AddMember(0x1462, nullptr, 0);
		inst->AddMember(0x1463, nullptr, 0);

		//  Native ctor @0x6497A0 (objdump): field_60 =
		//  0x6487A0 ([esi+0x60] store at 0x6497E8); AddMethod
		//  @48A690 (state, thread, id): 0x13B state 0x649470,
		//  0x144 state 0x648860, thread 0x6487A0 for both;
		//  AddLocal @48A700 x16 all with proc 0x6487A0 and types
		//  (in order) tINTEGER [0xA3CEB8], tEntity [0xA3CEE0],
		//  tINTEGER, tTRUTH [0xA3CEC4], tINTEGER, tEntity,
		//  tINTEGER, GlobalScriptsArray[255] s_genericres
		//  [0xA3BBA0], tINTEGER x4, tEntity x2, tINTEGER x2.
		inst->SetField60(&Handler_6487A0);
		inst->AddMethod(0x13b, &Handler_6487A0, &State_649470);
		inst->AddMethod(0x144, &Handler_6487A0, &State_648860);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tEntity);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tTRUTH);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tEntity);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tEntity);
		inst->AddLocal(&Handler_6487A0, tEntity);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		inst->AddLocal(&Handler_6487A0, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_specific::Create();
