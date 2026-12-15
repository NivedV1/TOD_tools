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
			// Only slot 2 owns a resource record. The other locals are
			// integer cursors and borrowed entity references.
			for (int i = 0; i < 8; ++i)
				thread->CurrentLocalSlot(i) = 0;
			GenericResReturnNew(thread->CurrentLocalSlot(2));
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
		GenericResDelete(thread->CurrentLocalSlot(2));
		thread->AdjustStackSize((unsigned)-8);
		thread->PopFromCallstack();
	}

	// On map teardown, clear cached resource IDs and notify resources
	// in the map-specific group (native 0x646B50, message 0x144).
	static void State_646B50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		if (!node || !node->m_Parameters || !list216)
			return;

		// The parameter block contains a list handle at +4. It is
		// not itself a list. Operation 5 returns the element count.
		node->_86B4B0(0);
		uint32_t ids = node->m_Parameters[1];
		int count = 0;
		int* query[] = { &count, (int*)&ids };
		list216->PerformOperation(5, query);
		for (int i = 0; i < count; ++i)
		{
			const int id = (int)((ListType*)list216)->ReadElementWord(ids, i);
			if (id && CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				CacheScriptNode->_86B4B0(0xf1);
				ListAssignOf(list65, CacheScriptNode->m_Parameters[0x444 / 4], id, 0);
				node->_86B4B0(0);
			}
		}
		node->_86B4B0(0);
		int* clear[] = { (int*)&ids };
		list216->PerformOperation(3, clear);

		// At 0x646CA2 the scaled index selects group 2 of the
		// list of resource lists. Read the inline resource's first word.
		Node* const owner = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
		auto* groups = (ListType*)GlobalScriptsArray[403];
		auto* resources = (ListType*)GlobalScriptsArray[336];
		if (owner && owner->m_Parameters && groups && resources)
		{
			owner->_86B4B0(4);
			uint32_t group = groups->ReadElementWord(owner->m_Parameters[0x14 / 4], 2);
			int size = 0;
			int* getSize[] = { &size, (int*)&group };
			resources->PerformOperation(5, getSize);
			for (int i = 0; i < size; ++i)
			{
				Node* const resource = (Node*)(uintptr_t)resources->ReadElementWord(group, i);
				if (resource && Node::IsLiveRegisteredNode(resource))
				{
					CacheScriptNode->_86B4B0(0xf1);
					uint32_t arg = ((ListType*)list65)->ReadElementWord(CacheScriptNode->m_Parameters[0x444 / 4], 0);
					resource->TriggerGlobalScript(0x46, &arg);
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
				thread->CurrentLocalSlot(4) = (int)out[0];
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  ---- port-side helpers (target_system_factiontable /
	//  database_mission_specific precedents; port guards, not
	//  native code) ----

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
