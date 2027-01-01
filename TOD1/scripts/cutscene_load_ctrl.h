//  cutscene_load_ctrl script class.
//
//  Native ctor @0x6379E0 (field_60 = Handler_637440, parent
//  "Node", a3/a4 = 0/1): 38 members, 3 methods, 15 locals,
//  9 distinct bodies.
//  Purpose: cutscene block-load staging. Handler_637440 parks
//  with a 1-word s_blockload local (GlobalScriptsArray[95]);
//  Handler_637520 / Local_6378F0 / Local_637970 are the one-shot
//  blockload/list procs registered as locals (ReturnNew/Delete
//  the s_blockload and list(s_blockload) Global[83] locals, then
//  release). State_637580 (method 0x273) builds one s_blockload
//  entry from the argument node (Cache params+0x140/0x10C/0x110
//  property gates, props 0x8D5/0x5B6), duplicate-checks it by
//  Folder block id and op9-pushes it onto the node's
//  params+0x0C list, or sends -5 to the Cache params+0x254
//  params+0x60 companion when no block resolves. The two other
//  states are no-op Decrease tails; Local_637370/Local_637380
//  are bare PopFromCallstack locals.
//
//  Ported members (decoded from TOD-GOG.exe objdump):
//    Handler_637440 @0x637440, Handler_637520 @0x637520,
//    Local_637370 @0x637370, Local_637380 @0x637380,
//    Local_6378F0 @0x6378F0, Local_637970 @0x637970,
//    State_637500 @0x637500, State_637510 @0x637510,
//    State_637580 @0x637580.
class cutscene_load_ctrl : public Scriptbaked
{
public:
	//  Purpose: read one raw parameter word by byte offset
	//  (0 when the node or its parameters are absent).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		return word ? (Node*)(uintptr_t)word : nullptr;
	}

	//  Purpose: direct script send (@869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (database_mission_specific SendScript_869E60 precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native @0x488290 pool strdup model (master_control_
	//  load_ctrl PoolStrdup_488290 precedent): owned new char[]
	//  copy, paired with ReleaseStringWord_4778D0 delete[].
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory model: free an
	//  owned string word with delete[] (slot overwritten by
	//  caller, as native).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: native @0x5145F0 StringType::Clone self-assign
	//  model (master_control_load_ctrl StringCloneSelf_5145F0
	//  precedent): replace the word with its own owned copy.
	static void StringCloneSelf_5145F0(uint32_t& word)
	{
		if (word)
			word = PoolStrdup_488290((const char*)(uintptr_t)word);
	}

	//  Purpose: print a literal warning via the builtin Print
	//  handler @484FB0 (native formatter/Print sequence in
	//  State_637580's warning paths, modelled with the literal
	//  text as the single string argument).
	static void PrintLiteral_484FB0(const char* text)
	{
		if (tBuiltin && text)
		{
			uint32_t word = (uint32_t)(uintptr_t)text;
			tBuiltin->Print((int*)&word);
		}
	}

	//  Purpose: s_blockload ReturnNew @87AE70 model on
	//  GlobalScriptsArray[95] ("s_blockload", @0xA3B920;
	//  master_control_load_ctrl BlockLoadNew precedent): allocate
	//  a zeroed Size-word buffer (pBlock, sTeleportName) and
	//  store its pointer in the slot. The record stays in the
	//  native handle-in-slot form, so the allocation goes through
	//  StructType::NewRecordHandle (StructType.h); the string field
	//  it leaves null is filled in by the callers' PoolStrdup copy.
	static void BlockLoadReturnNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->NewRecordHandle(slot);
			return;
		}
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	//  Purpose: s_blockload Delete @87AE10 model: the word1 string is
	//  an owned new char[] copy (StructType::Delete treats strings as
	//  borrowed), so free it first and let the type release the
	//  record; the slot is cleared port-side (native leaves the freed
	//  pointer, callers pop immediately).
	static void BlockLoadDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			if (buf[1])
				delete[] (char*)(uintptr_t)buf[1];
			buf[1] = 0;
			((StructType*)type)->DeleteRecordHandle(slot);
			return;
		}
		if (buf[1])
			delete[] (char*)(uintptr_t)buf[1];
		delete[] buf;
		slot = 0;
	}

	//  Purpose: deep-copy helper for BlockLoadListPushClone:
	//  StructType::CloneRecordHandle per-field-clones the s_blockload
	//  record, then word1 is replaced by an owned PoolStrdup copy
	//  (StructType copies string fields as borrowed pointers).
	static uint32_t* BlockLoadCloneWords(const uint32_t* src)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			int slot = 0;
			uint32_t* const buf = ((StructType*)type)->CloneRecordHandle(slot, src);
			if (buf && src && src[1])
			{
				if (buf[1])
					delete[] (char*)(uintptr_t)buf[1];
				buf[1] = PoolStrdup_488290((const char*)(uintptr_t)src[1]);
			}
			return buf;
		}
		uint32_t* const buf = new uint32_t[2]();
		if (src)
		{
			buf[0] = src[0];
			if (src[1])
				buf[1] = PoolStrdup_488290((const char*)(uintptr_t)src[1]);
		}
		return buf;
	}

	//  Purpose: list(s_blockload) element count via repo
	//  PerformOperation(5) on GlobalScriptsArray[83] (master_
	//  control_load_ctrl BlockListCount precedent).
	static int BlockListCount83(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return 0;
		int count = 0;
		int* pp[2] = {&count, (int*)&listWord};
		listType->PerformOperation(5, pp);
		return count;
	}

	//  Purpose: op9 push_back of an s_blockload entry onto the
	//  Global[83] list with a deep clone (master_control_load_
	//  ctrl BlockLoadListPushClone model: op9 placeholder, then
	//  op11 assign of the clone; native op9 buf was
	//  {slot0 buffer ptr, listWord} at @0x63777D).
	static void BlockLoadListPushClone83(const uint32_t listWord, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		uint32_t* const clone = BlockLoadCloneWords(srcWords);
		uint32_t word = listWord;
		int* pp[2] = {(int*)(uintptr_t)clone[0], (int*)&word};
		listType->PerformOperation(9, pp);
		const int index = BlockListCount83(listWord) - 1;
		if (index >= 0)
		{
			int idx = index;
			uint32_t w = listWord;
			int* pp11[3] = {&idx, (int*)clone, (int*)&w};
			listType->PerformOperation(11, pp11);
		}
		delete[] clone;
	}

	//  Purpose: Folder block id @87E630 of a block node word
	//  (Folder_::GetBlockId; plausible-pointer guard is
	//  port-side).
	static int BlockIdOfWord(const uint32_t word)
	{
		if (word < 0x1000000)
			return 0;
		return ((Folder_*)(uintptr_t)word)->GetBlockId();
	}

	//  Purpose: bare pop local @0x637370 (objdump): mov thread
	//  to ecx and tail-jmp PopFromCallstack @48E470. Registered
	//  as a null-type local.
	static void Local_637370(ScriptThread* thread)
	{
		thread->PopFromCallstack();
	}

	//  Purpose: bare pop local @0x637380 (objdump): mov thread
	//  to ecx and tail-jmp PopFromCallstack @48E470. Registered
	//  as a null-type local.
	static void Local_637380(ScriptThread* thread)
	{
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 thread handler @0x637440 (thread
	//  handler for methods 0x13A/0x13C and the first local;
	//  objdump): the flat stack slot is addressed as
	//  [[thread+8]+4] + CurrentLocalOffset*4 (edi). State 0:
	//  AdjustStackSize(1) @48E6A0, recompute the slot, ReturnNew
	//  (@87AE70 on Global[95]) the slot-0 s_blockload, then park.
	//  States 1/2: pop via PopFromStackAndSetCurrent(2) @48E8F0
	//  when a saved callstack ref exists (-1 -> cleanup, 1 ->
	//  plain return, otherwise park). Cleanup @0x637481: Delete
	//  (@87AE10 on Global[95]) the slot, StackSize -= 1
	//  ([thread+0x34] decw), PopFromCallstack @48E470. Any other
	//  state goes straight to cleanup. Park: state = 1, Sleeping
	//  set / SleepRealTime cleared, scene time read, deadline -1.
	static void Handler_637440(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			BlockLoadReturnNew(thread->CurrentLocalSlot(0));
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
		BlockLoadDelete(thread->CurrentLocalSlot(0));
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x637500, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637500 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637500(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x637510, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637510 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637510(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: one-shot thread handler @0x637520 (thread handler
	//  for method 0x273; objdump): edi = flat slot base. State 0:
	//  AdjustStackSize(1), recompute edi, ReturnNew (@87AE70 on
	//  Global[95]) slot 0. Then unconditionally (all states):
	//  Delete (@87AE10) slot 0, StackSize -= 1, tail-jmp
	//  PopFromCallstack @48E470.
	static void Handler_637520(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
		{
			thread->AdjustStackSize(1);
			BlockLoadReturnNew(thread->CurrentLocalSlot(0));
		}
		BlockLoadDelete(thread->CurrentLocalSlot(0));
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x273 (@0x637580,
	//  objdump): builds the slot-0 s_blockload entry.
	//  *args == 0 -> Print "WARNING: trying to add pending load
	//  block which is None!" (@0x9C0650 via @484FB0) + Decrease.
	//  Else reset the entry (pBlock = 0, free sTeleportName,
	//  set it to an owned "" via @488290). Gates on the args
	//  node with HasPropertyId @86A130 against the Cache
	//  params+0x140 / +0x10C / +0x110 property words:
	//   - +0x140: pBlock = args word, jump to post.
	//   - +0x10C: get+set prop 0x8D5 (@86A6A0/@86BB80) on the
	//     args node into sTeleportName, StringCloneSelf @5145F0.
	//   - +0x110 (either +0x10C outcome): get+set prop 0x5B6,
	//     FindNode_Impl @88EB60 the name string in the current
	//     node's scene (GetScene @88C570) into pBlock
	//     (saved-ref bail to Decrease).
	//  Post: pBlock != 0 and GetBlockId (@87E630) != 0 ->
	//  _86B4B0(0) on the current node, op9-push the entry onto
	//  its params+0x0C Global[83] list, clear Sleeping/frame
	//  wait ([thread+0x34] &= ~bit24, [thread+0x30] = -1),
	//  Decrease. pBlock != 0 but block id 0 -> Print "MAJOR
	//  ERROR : TRYING TO UNLOAD ENTIRE SCENE" (@0x9C06E0) +
	//  Decrease. pBlock == 0 -> Print the load-block warning
	//  (@0x9C06AC, with the args node's GetName @48C3E0),
	//  SendScript_869E60(-5, {Cache params+0x314, 0.3f
	//  @0x9B74EC}) to the Cache params+0x254 params+0x60 node
	//  (saved-ref bail), Print "INFO: Uberblack Fade Disable 1"
	//  (@0x9C068C), Decrease.
	static void State_637580(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t argWord = args ? *(const uint32_t*)args : 0;

		if (argWord == 0)
		{
			PrintLiteral_484FB0("WARNING: trying to add pending load block which is None!\n");
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (!thread || !node)
			return;

		uint32_t* const buffer = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
		if (!buffer)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		buffer[0] = 0;
		ReleaseStringWord_4778D0(buffer[1]);
		buffer[1] = (uint32_t)(uintptr_t)"";
		if (buffer[1])
			buffer[1] = PoolStrdup_488290((const char*)(uintptr_t)buffer[1]);

		Node* const argNode = (Node*)(uintptr_t)argWord;
		auto hasCacheProp = [&](const int cacheByteOffset) -> bool {
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, cacheByteOffset)};
			argNode->HasPropertyId(ga);
			return ga[0] != 0;
		};

		if (hasCacheProp(0x140))
		{
			buffer[0] = argWord;
		}
		else
		{
			if (hasCacheProp(0x10C))
			{
				uint32_t propWord = 0;
				argNode->GetScriptEntityPropertyValue(0x8D5, (uint8_t*)&propWord);
				argNode->_86BB80(0x8D5, &propWord);
				buffer[1] = propWord;
				StringCloneSelf_5145F0(buffer[1]);
			}
			if (hasCacheProp(0x110))
			{
				uint32_t nameWord = 0;
				argNode->GetScriptEntityPropertyValue(0x5B6, (uint8_t*)&nameWord);
				argNode->_86BB80(0x5B6, &nameWord);
				uint32_t foundWord = 0;
				if (Entity* const sceneEnt = node->GetScene())
				{
					int fa[2] = {0, (int)nameWord};
					((Node*)sceneEnt)->FindNode_Impl(fa);
					foundWord = (uint32_t)fa[0];
				}
				buffer[0] = foundWord;
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}

		//  Post: block-id gate / push / warnings.
		if (buffer[0] != 0)
		{
			if (BlockIdOfWord(buffer[0]) != 0)
			{
				node->_86B4B0(0);
				const uint32_t entry[2] = {buffer[0], buffer[1]};
				BlockLoadListPushClone83(ParamWord(node, 0x0C), entry);
				thread->ClearSleepingAndFrameWait();
				thread->DecreaseStateMessageCount();
				return;
			}
			PrintLiteral_484FB0("MAJOR ERROR : TRYING TO UNLOAD ENTIRE SCENE \n");
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			char tmp[256] = {};
			const char* const name = argNode ? argNode->GetName() : nullptr;
			std::snprintf(tmp, sizeof(tmp), "WARNING: trying to load block on this entity %s\n", name ? name : "");
			PrintLiteral_484FB0(tmp);
		}
		{
			uint32_t buf[2] = {ParamWord(CacheScriptNode, 0x314), 0x3E19999Au};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -5, buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		PrintLiteral_484FB0("INFO: Uberblack Fade Disable 1\n");
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: one-shot local @0x6378F0 (objdump; registered
	//  with locals Global[95], tINTEGER, Global[83], tEntity,
	//  tINTEGER): edi = flat slot base. State 0:
	//  AdjustStackSize(5) @48E6A0, recompute edi, ReturnNew
	//  (@87AE70 on Global[95]) slot 0, then ReturnNew (@4C8A50
	//  ListType) the slot-2 list(s_blockload) (Global[83]
	//  @0xA3B8F0) at edi+8. Then unconditionally: Delete
	//  (@87AE10) slot 0, Delete (@8718D0) slot 2, StackSize -= 5
	//  ([thread+0x34] += -5), tail-jmp PopFromCallstack @48E470.
	static void Local_6378F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
		{
			thread->AdjustStackSize(5);
			BlockLoadReturnNew(thread->CurrentLocalSlot(0));
			DataType* const listType = (DataType*)GlobalScriptsArray[83];
			if (listType)
				listType->ReturnNew(&thread->CurrentLocalSlot(2));
			else
				thread->CurrentLocalSlot(2) = 0;
		}
		BlockLoadDelete(thread->CurrentLocalSlot(0));
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[83];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(2));
		}
		for (int i = 0; i < 5; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: one-shot local @0x637970 (objdump; registered
	//  with locals tINTEGER, Global[95], tEntity, tINTEGER x3):
	//  edi = flat slot base, entry buffer at ed+4 (slot 1).
	//  State 0: AdjustStackSize(6) @48E6A0, recompute edi,
	//  ReturnNew (@87AE70 on Global[95]) at edi+4 (slot 1). Then
	//  unconditionally: Delete (@87AE10) slot 1, StackSize -= 6,
	//  tail-jmp PopFromCallstack @48E470.
	static void Local_637970(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
		{
			thread->AdjustStackSize(6);
			BlockLoadReturnNew(thread->CurrentLocalSlot(1));
		}
		BlockLoadDelete(thread->CurrentLocalSlot(1));
		for (int i = 0; i < 6; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("cutscene_load_ctrl", "Node", false, true);
		inst->AddMember(0xcee, nullptr, 0);
		inst->AddMember(0xcef, nullptr, 0);
		inst->AddMember(0xcf0, nullptr, 0);
		inst->AddMember(0xcf1, nullptr, 0);
		inst->AddMember(0xcf2, nullptr, 0);
		inst->AddMember(0xcf3, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xcf4, nullptr, 0);
		inst->AddMember(0xcf5, nullptr, 0);
		inst->AddMember(0xcf6, nullptr, 0);
		inst->AddMember(0xc0c, nullptr, 0);
		inst->AddMember(0xcf7, nullptr, 0);
		inst->AddMember(0xcf8, nullptr, 0);
		inst->AddMember(0xcf9, nullptr, 0);
		inst->AddMember(0xcfa, nullptr, 0);
		inst->AddMember(0xcfb, nullptr, 0);
		inst->AddMember(0xcfc, (char*)"false", 0);
		inst->AddMember(0xb3c, nullptr, 0);
		inst->AddMember(0x9a7, nullptr, 0);
		inst->AddMember(0xcfd, nullptr, 0);
		inst->AddMember(0xcfe, nullptr, 0);
		inst->AddMember(0xcff, nullptr, 0);
		inst->AddMember(0xd00, nullptr, 0);
		inst->AddMember(0xd01, nullptr, 0);
		inst->AddMember(0xd02, nullptr, 0);
		inst->AddMember(0xc08, nullptr, 0);
		inst->AddMember(0xc09, nullptr, 0);
		inst->AddMember(0xc0b, nullptr, 0);
		inst->AddMember(0xb37, nullptr, 0);
		inst->AddMember(0xb38, nullptr, 0);
		inst->AddMember(0x902, (char*)"false", 0);
		inst->AddMember(0x8fd, nullptr, 0);
		inst->AddMember(0x8fe, nullptr, 0);
		inst->AddMember(0x8ff, nullptr, 0);
		inst->AddMember(0x900, nullptr, 0);
		inst->AddMember(0x901, nullptr, 0);
		inst->AddMember(0xd03, nullptr, 0);
		inst->AddMember(0xd04, (char*)"false", 0);
		inst->SetField60(&Handler_637440);
		inst->AddMethod(0x13a, &Handler_637440, &State_637500);
		inst->AddMethod(0x13c, &Handler_637440, &State_637510);
		inst->AddMethod(0x273, &Handler_637520, &State_637580);
		inst->AddLocal(&Handler_637440, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Handler_637520, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Local_6378F0, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Local_6378F0, tINTEGER);
		inst->AddLocal(&Local_6378F0, (DataType*)GlobalScriptsArray[83]);
		inst->AddLocal(&Local_6378F0, tEntity);
		inst->AddLocal(&Local_6378F0, tINTEGER);
		inst->AddLocal(&Local_637370, nullptr);
		inst->AddLocal(&Local_637970, tINTEGER);
		inst->AddLocal(&Local_637970, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Local_637970, tEntity);
		inst->AddLocal(&Local_637970, tINTEGER);
		inst->AddLocal(&Local_637970, tINTEGER);
		inst->AddLocal(&Local_637970, tINTEGER);
		inst->AddLocal(&Local_637380, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

cutscene_load_ctrl::Create();
