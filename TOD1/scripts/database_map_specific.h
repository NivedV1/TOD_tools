//  database_map_specific — Scriptbaked for the map-specific folder
//  script (native ctor @0x646F80; name string @0x9C0ED0).
//  Port of TODO item: 1 method handler, 2 methods, 8 locals, field_60.
//
//  Globals/VM facts (TOD-GOG.exe, ImageBase 0x400000):
//    GlobalScriptsArray[255] @A3BBA0 — this script's own s_genericres
//      struct type (fields {pResource, pPlaceholder}); AddLocal slot 2.
//    GlobalScriptsArray[65]  @A3B8A8 — list(entity) register.
//    GlobalScriptsArray[216] @A3BB04 — list(integer) (the params
//      list type this state walks).
//    GlobalScriptsArray[403] @A3BDF0 — list(list(s_genericres)),
//    GlobalScriptsArray[336] @A3BCE4 — list(s_genericres); the outer
//      list word is read from the Cache chain CacheScriptNode ->
//      +0x254 -> +0x40 -> params+0x14 (character_animation_ctrl
//      State_50D8F0 / camera_sound_ctrl precedent).
//    0xA3B760 = ScriptThread::CurrentLocalOffset,
//    0xA3B75C = ScriptThread::CurrentScriptNode (TNT 'this').
//    CacheScriptNode @A3B58C: chains +0x18 -> +0x444 (HUD node) and
//      +0x254 -> +0x18 -> +0x40 -> +0x18 -> +0x14 (map-destination
//      list) are read raw (camera_sound_ctrl precedent).
//    0xA3AFBC = ctor singleton guard.
class database_map_specific : public Scriptbaked
{
public:
	//  field_60 handler and thread proc for both methods
	//  (@0x646A90, objdump 0x646A90-0x646B46).
	//
	//  Purpose: method 0x13B's thread handler. State 0 grows the
	//  frame by 8 (AdjustStackSize(8), native @48E6A0) and pushes 8
	//  element words out of the GlobalScriptsArray[255] list
	//  (native element-copy @87AE70), then parks. States 1/2 test
	//  the callstack ref (thread+0x3C): ref present ->
	//  PopFromStackAndSetCurrent(2) and re-park; -1 -> release
	//  path; 1 -> plain return. Release path (>=3) @0x646AD1:
	//  native @87AE10 releases the Global[255] slot on the stack
	//  frame, stack size -= 8, PopFromCallstack (@48E470). Park
	//  (@0x646B15): [thread+0x40]+8 = 1, flags bit 25 cleared /
	//  bit 24 set, GetSceneTime (@48CD00) when bit 25 was clear,
	//  sleep deadline (thread+0x2C) = -1.
	static void Handler_646A90(ScriptThread* thread)
	{
		switch (thread->CurrentStackState())
		{
		case 0:
		{
			thread->AdjustStackSize(8);
			//  Native pushes 8 element words of the Global[255]
			//  s_genericres list; the repo models each as a zeroed
			//  2-word buffer (GenericResReturnNew precedent,
			//  database_mission_specific).
			for (int i = 0; i < 8; ++i)
				GenericResReturnNew(thread->CurrentLocalSlot(i));
			thread->SetCurrentStackState(1);
			ThreadPark_646B15(thread);
			break;
		}
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				thread->PopFromStackAndSetCurrent(2);
				ThreadPark_646B15(thread);
			}
			break;
		default:
			ThreadRelease_646AD1(thread);
			break;
		}
	}

	//  Purpose: native park tail @0x646B15 (shared): marks the
	//  frame parkable and arms the no-frame sleep deadline.
	static void ThreadPark_646B15(ScriptThread* thread)
	{
		//  native: [thread+0x40]+8 = 1; flags bit 25 clear, bit 24
		//  set; GetSceneTime when bit 25 was clear; +0x2C = -1.
		//  The repo ScriptThread does not expose these raw fields;
		//  MarkSleepingNoFrameWait reproduces the observable effect.
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: native release tail @0x646AD1: release the
	//  Global[255] s_genericres slots on the frame, drop the
	//  8-word frame, pop the callstack.
	static void ThreadRelease_646AD1(ScriptThread* thread)
	{
		for (int i = 0; i < 8; ++i)
			GenericResDelete(thread->CurrentLocalSlot(i));
		thread->AdjustStackSize((unsigned)-8);
		thread->PopFromCallstack();
	}

	//  Method 0x144 state (@0x646B50, objdump 0x646B50-0x646DB7).
	//
	//  Purpose: rebuild the map-destination HUD list from the
	//  script's parameter list. Native flat-frame layout
	//  (CurrentLocalOffset base @0xA3B760):
	//    +0  cursor of loop 1
	//    +4  loop-1 bound (rebuilt each pass)
	//    +8  Global[65] element word (released/repushed)
	//    +0xC loop-2 cursor
	//  Walk:
	//   1. journal 0 on the script node (@86B4B0).
	//   2. for each param element (count = [[ebp+4]+8] /
	//      Global[216]+0x24): read into +0; non-zero -> journal
	//      0xF1 on the HUD node, op 11 (list assign) on Global[65]
	//      with {element, 0, index}; re-journal 0.
	//   3. journal 0; op 3 (clear) on the Global[216] params list
	//      with [[ebp+4]+4].
	//   4. release (@87AE10) + re-push (@87AE70) the Global[65]
	//      element slot on Global[255]; journal 4 on the
	//      map-destination chain CacheScriptNode -> +0x254 -> +0x18
	//      -> +0x40 -> +0x18 -> +0x14.
	//   5. for each inner element of the Cache-chain Global[403]
	//      word (count / Global[336] elemSize): release +0x8, clone
	//      the element into it (@87AD80); non-zero first word ->
	//      journal 0xF1 on the HUD node and TriggerGlobalScript
	//      (0x46, word) on the element node (@86A340); else
	//      re-journal 4 and repeat.
	//   6. DecreaseStateMessageCount (@48CD50); ret.
	static void State_646B50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		if (!node || !node->m_Parameters || !list216)
			return;

		int& cursor1 = thread->CurrentLocalSlot(0);
		int& elem65  = thread->CurrentLocalSlot(2);
		int& cursor2 = thread->CurrentLocalSlot(3);

		thread->CurrentLocalSlot(1) = -1;

		node->_86B4B0(0);

		const int paramElem = ListElemSizeDwords(216);
		const int paramCount = paramElem ? RawListCount(node->m_Parameters, paramElem) : 0;
		cursor1 = -1;
		while (++cursor1 < paramCount)
		{
			const uint32_t element = RawListElemWord(node->m_Parameters, cursor1, paramElem);
			if (element != 0)
			{
				Node* const hudNode = HudNode();
				if (hudNode)
					hudNode->_86B4B0(0xF1);
				ListAssignOf(list65, (uint32_t)(uintptr_t)&elem65, cursor1, element);
				if (node)
					node->_86B4B0(0);
			}
		}

		node->_86B4B0(0);
		//  op 3 (clear) on the params list with the frame's list
		//  word at [[ebp+4]+4] (params+0x04).
		{
			uint32_t listWord = node->m_Parameters[0x04 / sizeof(uint32_t)];
			if (list216 && listWord)
			{
				int* pp[1] = {(int*)&listWord};
				list216->PerformOperation(3, pp);
			}
		}

		//  release (@87AE10) then re-push (@87AE70) the Global[65]
		//  element slot on Global[255].
		GenericResDelete(elem65);
		GenericResReturnNew(elem65);

		if (Node* const destChain = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18), 0x40))
		{
			if (Node* const target = ParamNode(destChain, 0x18))
				target->_86B4B0(4);
		}

		//  Nested Global[403]/Global[336] walk (native indexes the
		//  Cache-chain list word raw; character_animation_ctrl
		//  State_50D8F0 precedent). UNCERTAIN: whether the +0x18
		//  hop before +0x40 matches the mission-specific read;
		//  ported from the objdump chain order.
		{
			DataType* const type403 = (DataType*)GlobalScriptsArray[403];
			DataType* const type336 = (DataType*)GlobalScriptsArray[336];
			const int scale403 = type403 ? *(const int32_t*)((const char*)type403 + 0x24) : 0;
			const int scale336 = type336 ? *(const int32_t*)((const char*)type336 + 0x24) : 0;

			Node* const chain254 = ParamNode(CacheScriptNode, 0x254);
			Node* const chain40 = ParamNode(chain254, 0x40);
			const uint32_t listWord = chain40 && chain40->m_Parameters
				? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;

			int elemCount = 0;
			uint32_t elemBase = 0;
			if (listWord && scale336 != 0)
			{
				const uint32_t midWord = *(const uint32_t*)(uintptr_t)(listWord + 4);
				const uint32_t strideWord = midWord ? *(const uint32_t*)(uintptr_t)(midWord + 4 + (uint32_t)scale403 * 4) : 0;
				if (strideWord)
				{
					elemCount = (int)(*(const uint32_t*)(uintptr_t)(strideWord + 8)) / scale336;
					elemBase = *(const uint32_t*)(uintptr_t)(strideWord + 4);
				}
			}

			cursor2 = -1;
			while (++cursor2 < elemCount)
			{
				GenericResDelete(elem65);
				const uint32_t* elemWords = (const uint32_t*)(uintptr_t)(elemBase + (uint32_t)scale336 * 4 * (uint32_t)cursor2);
				GenericResCloneWords(elemWords, elem65);
				uint32_t* const structBuf = (uint32_t*)(uintptr_t)elem65;
				const uint32_t word0 = structBuf ? structBuf[0] : 0;
				if (word0 != 0)
				{
					Node* const hudNode = HudNode();
					if (hudNode)
						hudNode->_86B4B0(0xF1);
					Node* const elementNode = (Node*)(uintptr_t)word0;
					if (elementNode)
						elementNode->TriggerGlobalScript(0x46, nullptr);
				}
				else
				{
					if (Node* const destChain2 = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18), 0x40))
					{
						if (Node* const target = ParamNode(destChain2, 0x18))
							target->_86B4B0(4);
					}
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Method 0x13B state (@0x646DC0, objdump 0x646DC0-0x646F72).
	//
	//  Purpose: per-frame map-destination poll. Resolves
	//  "Map_Spec_Dest_Obj" (name @0x9C0EBC) under the current
	//  script node via helper 0x646920 (FindNode_Impl @88EB60,
	//  HasPropertyId @86A130, journal 0x32 on a hit), then polls
	//  the found node's property 0x2711 (property poll @0x869E80
	//  thunk, 4-word out buffer), journals 0xF1 on the HUD node
	//  and stores the value into local slot +8. Ends with
	//  DecreaseStateMessageCount (@48CD50).
	static void State_646DC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		//  helper 0x646920: FindNode_Impl "Map_Spec_Dest_Obj" then
		//  HasPropertyId 0x2711 on the hit; journal 0x32 when found.
		int found[2] = {0, (int)"Map_Spec_Dest_Obj"};
		node->FindNode_Impl(found);
		Node* const dest = (Node*)(uintptr_t)(uint32_t)found[0];

		if (dest)
		{
			int ga[2] = {0, 0x2711};
			dest->HasPropertyId(ga);
			if (ga[0])
			{
				node->_86B4B0(0x32);

				//  property poll @0x869E80 (4-word out buffer);
				//  journal 0xF1 on the HUD node, store into slot +8.
				uint32_t out[4] = {0, 0, 0, 0};
				GetEntityPropWord_869E80(dest, 0x2711, out);
				Node* const hudNode = HudNode();
				if (hudNode)
					hudNode->_86B4B0(0xF1);
				thread->CurrentLocalSlot(2) = (int)out[0];
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  ---- port-side helpers (target_system_factiontable /
	//  database_mission_specific precedents; port guards, not
	//  native code) ----

	//  Purpose: element size in dwords of a global list type
	//  (GlobalScriptsArray[i]+0x24); 0 for a null type.
	static int ListElemSizeDwords(int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: element count of a native-layout list storage
	//  pointer (camera_sound_ctrl RawListCount precedent; the
	//  repo ListType storage is a std::vector<char>*).
	static int RawListCount(const void* storage, int elemSizeDwords)
	{
		if (!storage || (uintptr_t)storage < 0x1000000 || elemSizeDwords == 0)
			return 0;
		const auto* list = (const std::vector<char>*)storage;
		return (int)(list->size() / ((size_t)elemSizeDwords * 4));
	}

	//  Purpose: raw element word at an index in a native-layout
	//  list storage pointer (RawListElemWord precedent); 0 when
	//  unavailable.
	static uint32_t RawListElemWord(const void* storage, int index, int elemSizeDwords)
	{
		if (!storage || (uintptr_t)storage < 0x1000000 || elemSizeDwords == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)storage;
		const size_t stride = (size_t)elemSizeDwords * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: repo ListType op11 ([] integer, x) element
	//  assignment (database_mission_specific ListAssignOf
	//  precedent; native stores via (*type)[0x44] with
	//  {&idx, &x, &list}).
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

	//  Purpose: s_genericres slot (GlobalScriptsArray[255],
	//  fields {pResource, pPlaceholder}) operations: ReturnNew
	//  (@87AE70) allocates a zeroed 2-word buffer into the slot,
	//  Delete (@87AE10) frees the buffer, Clone (@87AD80) copies
	//  2 words (database_mission_specific / camera_sound_ctrl
	//  precedent; base StructType has no-op overrides).
	static void GenericResDelete(int& slot)
	{
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		delete[] buf;
		slot = 0;
	}

	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uint32_t)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResCloneWords(const uint32_t* srcWords, int& slot)
	{
		GenericResDelete(slot);
		uint32_t* buf = new uint32_t[2]();
		if (srcWords)
		{
			buf[0] = srcWords[0];
			buf[1] = srcWords[1];
		}
		slot = (int)(uint32_t)(uintptr_t)buf;
	}

	//  Purpose: node chain walker by child param offset
	//  (camera_sound_ctrl ParamNode precedent: node->m_Parameters
	//  word at offset, cast to Node*).
	static Node* ParamNode(Node* node, uint32_t offset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		return (Node*)(uintptr_t)node->m_Parameters[offset / sizeof(uint32_t)];
	}

	//  Purpose: the HUD node at CacheScriptNode+0x18+0x444;
	//  null when the chain is missing (port-side guard).
	static Node* HudNode()
	{
		return ParamNode(CacheScriptNode, 0x444);
	}

	//  Purpose: entity property poll (@0x869E80 thunk;
	//  target_system_database PollWord_869E80 precedent:
	//  Script->GetEntityPropertyValue(node, id, &out), out zeroed
	//  first).
	static void GetEntityPropWord_869E80(Node* node, uint32_t propertyId, uint32_t out[4])
	{
		if (node)
		{
			int buf[4] = {0, 0, 0, 0};
			node->GetScriptEntityPropertyValue((const int)propertyId, (uint8_t*)buf);
			out[0] = (uint32_t)buf[0];
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_map_specific", "Folder", false, false);

		inst->SetField60(&Handler_646A90);
		inst->AddMember(0x1462, nullptr, 0);
		//  AddMethod push order (native): state, thread, id.
		inst->AddMethod(0x13B, &Handler_646A90, &State_646DC0);
		inst->AddMethod(0x144, &Handler_646A90, &State_646B50);
		//  AddLocal x8, proc 0x646A90, types in registration order.
		inst->AddLocal(&Handler_646A90, tINTEGER);                       //  @A3CEB8
		inst->AddLocal(&Handler_646A90, tINTEGER);
		inst->AddLocal(&Handler_646A90, (DataType*)GlobalScriptsArray[255]);  //  @A3BBA0
		inst->AddLocal(&Handler_646A90, tINTEGER);
		inst->AddLocal(&Handler_646A90, tEntity);                        //  @A3CEE0
		inst->AddLocal(&Handler_646A90, tEntity);
		inst->AddLocal(&Handler_646A90, tINTEGER);
		inst->AddLocal(&Handler_646A90, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

database_map_specific::Create();
