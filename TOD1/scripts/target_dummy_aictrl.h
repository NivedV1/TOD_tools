class target_dummy_aictrl : public Scriptbaked
{
public:
	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (target_ctrl PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word
	//  (@0x86A6A0 GetScriptEntityPropertyValue) into a zeroed
	//  word (camera_system PollPropNode_86A6A0 precedent).
	static uint32_t PollPropWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (bird_root SendScript precedent). Null guards port-side.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node when set
	//  (target_ctrl precedent); null guard is port-side.
	static void TriggerGlobal(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: word at a list-storage byte offset in a
	//  GlobalScriptsArray[65] list buffer (native idiom
	//  *(buffer + elemSize65 * K): generic_particle_emitter
	//  ListElement precedent, byte offset replicated literally).
	static uint32_t ListWord65AtByteOffset(uint32_t listWord, int byteOffsetK)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		if (!type || !listWord || listWord < 0x1000000 || byteOffsetK < 0)
			return 0;
		const int elemSize = *(const int*)((const char*)type + 0x24);
		if (elemSize == 0)
			return 0;
		//  Port ListType storage is a std::vector<char>*; keep the
		//  native byte formula elemSize*K against vector data.
		auto* list = (std::vector<char>*)(uintptr_t)listWord;
		const size_t off = (size_t)elemSize * (size_t)byteOffsetK;
		if (off + 4 > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + off);
	}

	//  Purpose: native @0x62E140 helper ((thread, targetSlot)
	//  cdecl; bird_root Helper_62E140 copy): under the current
	//  script node, sets the target node's Disable bit unless
	//  the target is the node's params+0x84 node, params+0x88
	//  is set, or the target is null.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: native @0x62E110 helper (the @0x44F946 thunk body
	//  at @0x62E115; barrel_respawn_manager Helper_62E110 copy):
	//  clears the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless CommonScriptNode
	//  params+0x88 is set. Thread argument is unused.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;

		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;

		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: SoundEmitter::IsPlaying (@0x89AE70) for the
	//  Cache params+0x284/+0x288 emitter nodes in Helper_7B3370:
	//  SoundEmitter.h is not complete in this TU, so the native
	//  emitter+0x60 (m_SoundSlot) word is read raw and the
	//  port's SoundSlot::IsPlaying consulted (camera_sound_ctrl
	//  raw-offset precedent). Documented deviation: the port
	//  slot query uses the slot's own stream-buffer index
	//  rather than the emitter's active stream slot
	//  (emitter+0x64), because StreamedSoundBuffer is only
	//  forward-declared in this TU; the native ref-counted
	//  alloc dance (@875320) is likewise not ported.
	static bool SoundEmitterIsPlaying(Node* emitter)
	{
		if (!emitter)
			return false;
		SoundSlot* slot = *(SoundSlot**)((char*)emitter + 0x60);
		if (!slot)
			return false;
		return slot->IsPlaying();
	}

	//  Purpose: no-Adjust park thread handler @0x7B3170
	//  (field_60; thread handler for method 0x161): state 0 parks
	//  directly; states 1/2 gate pop(2); -1/default pops the
	//  callstack with no stack-size decrement; gate result 1
	//  returns; otherwise parks (global_prop_list Handler_688F40
	//  shape, objdump @0x7B3170).
	static void Handler_7B3170(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: no-Adjust park thread handler @0x7B31E0 (thread
	//  handler for method 0xD7): byte-identical shape to
	//  Handler_7B3170 (objdump @0x7B31E0).
	static void Handler_7B31E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: script-local helper @0x7B3370 (cdecl (thread,
	//  &outWord); called by Handler_7B3680's prop-1 step when
	//  the parent's property 1 is 1; the out word is never read
	//  natively). Decoded structural skeleton (objdump):
	//  polls parent property 9 and runs Helper_62E140 on the
	//  result under CommonScriptNode; journals 0xDC on the
	//  Cache node and fires TriggerGlobalScript 0xF6 on the
	//  Cache params+0x3F0 list element at byte offset
	//  elemSize65*0x388 with a buffer built from the poll-9
	//  word and the parent's world position/orientation
	//  (stack-store layout reconstructed, seven words);
	//  then, by SoundEmitterIsPlaying(@0x89AE70) on Cache
	//  params+0x284 (branch A) or +0x288 (branch B), copies
	//  the parent's property-9 node's world position onto
	//  that emitter node (SetPos, w zeroed), journals 0xE2
	//  on the Cache node, and finishes with the unchecked
	//  _86A250 script dispatch (index 0x48, buffer {-1, word})
	//  on the emitter node. The final word is derived
	//  natively through the Cache params+0x408 list (type at
	//  GlobalScriptsArray[203], element 9) and a raw
	//  EntityType+4 dereference that has no port-layout
	//  equivalent; that word is passed as 0 here (documented
	//  deviation) while the dispatch itself, its index and
	//  first buffer word are preserved. Every step bails
	//  to the plain return when a saved callstack ref is set.
	static void Helper_7B3370(ScriptThread* thread, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		(void)params;
		Node* const parent = node->m_Parent;

		uint32_t out9 = 0;
		PollWord_869E80(parent, 9, out9);
		int out9Slot = (int)out9;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &out9Slot);
		if (thread->HasCallStackRef())
			return;

		if (!CacheScriptNode || !CacheScriptNode->m_Parameters)
			return;
		CacheScriptNode->_86B4B0(0xdc);
		Node* const entryNode = (Node*)(uintptr_t)ListWord65AtByteOffset(
			CacheScriptNode->m_Parameters[0x3f0 / sizeof(uint32_t)], 0x388);

		int quat[4] = {0, 0, 0, 0};
		if (parent)
			parent->GetWorldOrient(quat);
		if (thread->HasCallStackRef())
			return;

		uint32_t out9b = 0;
		PollWord_869E80(parent, 9, out9b);
		Vector4f worldPos;
		if (Node* const pollNode = (Node*)(uintptr_t)out9b)
			pollNode->GetWorldPos(worldPos);
		if (thread->HasCallStackRef())
			return;

		{
			int buf[7] = {(int)out9b,
			              *(const int*)&worldPos.x, *(const int*)&worldPos.y,
			              *(const int*)&worldPos.z,
			              quat[0], quat[1], quat[2]};
			TriggerGlobal(entryNode, 0xf6, buf);
		}
		if (thread->HasCallStackRef())
			return;

		Node* cache284 = ParamNode(CacheScriptNode, 0x284);
		Node* cache288 = ParamNode(CacheScriptNode, 0x288);
		Node* emitterNode = cache284;
		bool takeSecondBranch = false;
		if (SoundEmitterIsPlaying(cache284))
		{
			takeSecondBranch = true;
		}
		else
		{
			uint32_t poll9c = 0;
			PollWord_869E80(parent, 9, poll9c);
			Vector4f pos;
			if (Node* const pollNode2 = (Node*)(uintptr_t)poll9c)
				pollNode2->GetWorldPos(pos);
			pos.a = 0.0f;
			if (cache284)
				cache284->SetPos(pos);
			if (thread->HasCallStackRef())
				return;
			CacheScriptNode->_86B4B0(0xe2);
		}
		if (takeSecondBranch)
		{
			if (SoundEmitterIsPlaying(cache288))
				return;
			uint32_t poll9d = 0;
			PollWord_869E80(parent, 9, poll9d);
			Vector4f pos;
			if (Node* const pollNode3 = (Node*)(uintptr_t)poll9d)
				pollNode3->GetWorldPos(pos);
			pos.a = 0.0f;
			emitterNode = cache288;
			if (cache288)
				cache288->SetPos(pos);
			if (thread->HasCallStackRef())
				return;
			CacheScriptNode->_86B4B0(0xe2);
		}

		if (emitterNode)
		{
			int buf[2] = {-1, 0};
			emitterNode->_86A250(0x48, buf);
		}
	}

	//  Purpose: per-frame thread handler @0x7B3680 (thread for
	//  method 0x13E; jump table @0x7B3958, states 0-9, >9 pops):
	//  state 0 polls parent property 0x18 and, when nonzero,
	//  fires TriggerGlobalScript 0x1FF on the Cache
	//  params+0x268 node's params+0x20 node with the eight-word
	//  buffer {0, parent, params+0xC, params+0x10, parent world
	//  pos xyz, params+0x14} (stack-store layout decoded);
	//  a zero poll skips straight to the send step. The
	//  fallthrough cascade then sends -4 ({1}) to the Cache
	//  params+0x254 node's params+0x1C node, runs
	//  Helper_7B3370 when parent property 1 is 1, triggers
	//  0x200 on the Cache params+0x264 node's params+0x2C node
	//  with {parent}, sends -5 ({parent}) to Cache
	//  params+0x27C and -8 ({parent}) to Cache params+0x26C,
	//  clears bit 0x40 of the parent's user type
	//  (GetUserType @48F390 / SetUserType @48F3A0) and triggers
	//  0x1FC (null args) on the parent; states 8/9 and the
	//  epilogue park at state 8 with SetSleepTime(-1.0f).
	//  Each gate is pop(k) with -1 popping the callstack and 1
	//  returning quietly. Null guards are port-side.
	static void Handler_7B3680(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const parent = node->m_Parent;
		int result = 0;
		uint32_t outWord = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			goto CASE0;
		case 1:
			goto GATE1;
		case 2:
			goto GATE2;
		case 3:
			goto GATE3;
		case 4:
			goto GATE4;
		case 5:
			goto GATE5;
		case 6:
			goto GATE6;
		case 7:
			goto GATE7;
		case 8:
		case 9:
			goto GATE9;
		default:
			goto POP_EXIT;
		}

	CASE0:
		PollWord_869E80(parent, 0x18, outWord);
		if (outWord == 0)
			goto STEP_SEND_MINUS4;
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (parent)
				parent->GetWorldPos(worldPos);
			int buf[8] = {0, (int)(uintptr_t)parent,
			              (int)params[0xc / sizeof(uint32_t)],
			              (int)params[0x10 / sizeof(uint32_t)],
			              *(const int*)&worldPos.x, *(const int*)&worldPos.y,
			              *(const int*)&worldPos.z,
			              (int)params[0x14 / sizeof(uint32_t)]};
			TriggerGlobal(ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20), 0x1ff, buf);
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	STEP_SEND_MINUS4:
		{
			int buf[1] = {1};
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		PollWord_869E80(parent, 1, outWord);
		if ((int)outWord == 1)
		{
			ScriptThread::CurrentScriptNode = node;
			int outSlot = (int)outWord;
			Helper_7B3370(thread, &outSlot);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		{
			int buf[1] = {(int)(uintptr_t)parent};
			TriggerGlobal(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c), 0x200, buf);
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		{
			int buf[1] = {(int)(uintptr_t)parent};
			SendScript(ParamNode(CacheScriptNode, 0x27c), -5, buf);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		{
			int buf[1] = {(int)(uintptr_t)parent};
			SendScript(ParamNode(CacheScriptNode, 0x26c), -8, buf);
		}

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		if (parent)
			parent->SetUserType(parent->GetUserType() & ~0x40);
		TriggerGlobal(parent, 0x1fc, nullptr);

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 8;
		thread->SetSleepTime(-1.0f, false);
		return;

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x161 (@0x7B32A0,
	//  objdump): polls parent property 8, snapshots that
	//  node's world orientation into params+0x18 (journal 5);
	//  gated, polls parent property 9, snapshots its world
	//  orientation into params+0x28 (journal 6); gated,
	//  installs the Handler_7B3170 -> Handler_7B31E0
	//  transition pair (@0x48CE10, field_4=0) with dummy
	//  GlobalScriptsArray[61] ([0xA3B898]). Ends with
	//  DecreaseStateMessageCount.
	static void State_7B32A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const parent = node->m_Parent;

			uint32_t out8 = 0;
			PollWord_869E80(parent, 8, out8);
			int quat[4] = {0, 0, 0, 0};
			if (Node* const node8 = (Node*)(uintptr_t)out8)
				node8->GetWorldOrient(quat);
			node->_86B4B0(5);
			for (int i = 0; i < 4; ++i)
				params[(0x18 + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];

			if (!thread->HasCallStackRef())
			{
				uint32_t out9 = 0;
				PollWord_869E80(parent, 9, out9);
				int quat2[4] = {0, 0, 0, 0};
				if (Node* const node9 = (Node*)(uintptr_t)out9)
					node9->GetWorldOrient(quat2);
				node->_86B4B0(6);
				for (int i = 0; i < 4; ++i)
					params[(0x28 + i * 4) / sizeof(uint32_t)] = (uint32_t)quat2[i];

				if (!thread->HasCallStackRef())
				{
					thread->StoreMethodInformation(&Handler_7B3170, 0, &Handler_7B31E0,
					                               node, (Scriptbaked*)GlobalScriptsArray[61]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7B3980,
	//  objdump): decoded structural skeleton. Sends -8
	//  ({parent}) to the Cache params+0x254 node's
	//  params+0x1C node; when the parent's property 1 is 1,
	//  polls property 9 and runs Helper_62E110 on it under
	//  CommonScriptNode, otherwise sets the world
	//  orientations of the property-8 and property-9 nodes
	//  from params+0x18/+0x28; then zeroes params+0x08..
	//  +0x14 under journals 1-4, sets bit 0x40 of the
	//  parent's user type, sends -4 ({parent}) to Cache
	//  params+0x27C and -6 ({parent}) to Cache params+0x26C,
	//  triggers 0x11E (null args) on the parent's property-6
	//  node and 0x1FB (null args) on the parent, and installs
	//  the Handler_7B3680 -> Handler_7B31E0 pair
	//  (@0x48CDF0, field_4=-1) with dummy
	//  GlobalScriptsArray[61]. A saved callstack ref after
	//  any step bails to the DecreaseStateMessageCount tail.
	static void State_7B3980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const parent = node->m_Parent;
			uint32_t outWord = 0;

			{
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c);
				int buf[1] = {(int)(uintptr_t)parent};
				SendScript(target, -8, buf);
			}
			if (thread->HasCallStackRef())
				goto DECREASE_TAIL;

			PollWord_869E80(parent, 1, outWord);
			if ((int)outWord == 1)
			{
				uint32_t out9 = 0;
				PollWord_869E80(parent, 9, out9);
				int out9Slot = (int)out9;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &out9Slot);
			}
			else
			{
				uint32_t out8 = 0;
				PollWord_869E80(parent, 8, out8);
				{
					float orient[4] = {*(float*)&params[0x18 / sizeof(uint32_t)],
					                   *(float*)&params[0x1c / sizeof(uint32_t)],
					                   *(float*)&params[0x20 / sizeof(uint32_t)],
					                   *(float*)&params[0x24 / sizeof(uint32_t)]};
					if (Node* const node8 = (Node*)(uintptr_t)out8)
						node8->SetWorldOrient(*reinterpret_cast<Orientation*>(orient));
				}
				if (thread->HasCallStackRef())
					goto DECREASE_TAIL;

				uint32_t out9 = 0;
				PollWord_869E80(parent, 9, out9);
				float orient2[4] = {*(float*)&params[0x28 / sizeof(uint32_t)],
				                    *(float*)&params[0x2c / sizeof(uint32_t)],
				                    *(float*)&params[0x30 / sizeof(uint32_t)],
				                    *(float*)&params[0x34 / sizeof(uint32_t)]};
				if (Node* const node9 = (Node*)(uintptr_t)out9)
					node9->SetWorldOrient(*reinterpret_cast<Orientation*>(orient2));
			}

			if (thread->HasCallStackRef())
				goto DECREASE_TAIL;

			node->_86B4B0(1);
			params[0x8 / sizeof(uint32_t)] = 0;
			node->_86B4B0(2);
			params[0xc / sizeof(uint32_t)] = 0;
			node->_86B4B0(3);
			params[0x10 / sizeof(uint32_t)] = 0;
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = 0;

			if (parent)
				parent->SetUserType(parent->GetUserType() | 0x40);

			{
				int buf[1] = {(int)(uintptr_t)parent};
				SendScript(ParamNode(CacheScriptNode, 0x27c), -4, buf);
			}
			if (thread->HasCallStackRef())
				goto DECREASE_TAIL;

			{
				int buf[1] = {(int)(uintptr_t)parent};
				SendScript(ParamNode(CacheScriptNode, 0x26c), -6, buf);
			}
			if (thread->HasCallStackRef())
				goto DECREASE_TAIL;

			uint32_t out6 = 0;
			PollWord_869E80(parent, 6, out6);
			TriggerGlobal((Node*)(uintptr_t)out6, 0x11e, nullptr);
			if (thread->HasCallStackRef())
				goto DECREASE_TAIL;

			TriggerGlobal(parent, 0x1fb, nullptr);
			if (thread->HasCallStackRef())
				goto DECREASE_TAIL;

			ScriptThread::CurrentScriptNode = node;
			thread->StoreMethodInformation(&Handler_7B3680, -1, &Handler_7B31E0,
			                               node, (Scriptbaked*)GlobalScriptsArray[61]);
		}

	DECREASE_TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x7B3BD0,
	//  objdump): journals 2/3/1 storing args[2] to
	//  params+0x0C, args[1] to params+0x10, and args[0]
	//  (float) accumulated into params+0x08; polls the
	//  parent's property 0x698 node for property 0x7EB and
	//  journals 4 storing (args[3] != that word) to
	//  params+0x14. When params+0x08 >= params+0x04 and the
	//  parent's property 1 is zero, fires
	//  TriggerGlobalScript 0x1FD with a 20.0f float buffer
	//  ([0x9B3BA0]) on the parent's property-8 node (or
	//  property-9 node when params+0x14 is nonzero);
	//  a nonzero property 1 skips the trigger. Installs
	//  the Handler_7B31E0 -> Handler_7B3680 pair
	//  (@0x48CDF0, field_4=-1) with dummy
	//  GlobalScriptsArray[61]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B3BD0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			Node* const parent = node->m_Parent;

			node->_86B4B0(2);
			params[0xc / sizeof(uint32_t)] = args ? argWords[2] : 0;
			node->_86B4B0(3);
			params[0x10 / sizeof(uint32_t)] = args ? argWords[1] : 0;
			node->_86B4B0(1);
			{
				float& acc = *(float*)&params[0x8 / sizeof(uint32_t)];
				acc += args ? *(const float*)args : 0.0f;
			}

			const uint32_t arg3 = (args && argWords) ? argWords[3] : 0;
			const uint32_t node698 = PollPropWord_86A6A0(parent, 0x698);
			const uint32_t out7eb = PollPropWord_86A6A0((Node*)(uintptr_t)node698, 0x7eb);
			const int differs = (arg3 != out7eb) ? 1 : 0;
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = (uint32_t)differs;

			if (!thread->HasCallStackRef() &&
			    !( *(const float*)&params[0x8 / sizeof(uint32_t)] <
			       *(const float*)&params[0x4 / sizeof(uint32_t)] ))
			{
				uint32_t out1 = 0;
				PollWord_869E80(parent, 1, out1);
				if (out1 == 0)
				{
					uint32_t outNode = 0;
					if ((int)params[0x14 / sizeof(uint32_t)] != 0)
						PollWord_869E80(parent, 9, outNode);
					else
						PollWord_869E80(parent, 8, outNode);
					float triggerArg = 20.0f;
					TriggerGlobal((Node*)(uintptr_t)outNode, 0x1fd, &triggerArg);
					if (thread->HasCallStackRef())
						goto DECREASE_TAIL;
				}
			}

			thread->StoreMethodInformation(&Handler_7B31E0, -1, &Handler_7B3680,
			                               node, (Scriptbaked*)GlobalScriptsArray[61]);
		}

	DECREASE_TAIL:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_dummy_aictrl", "Node", false, true);

		//  Members in Create order (objdump @0x7B3D4D):
		//  0x619 "20.000000", 0x618 "0.000000", 0x7F1-0x7F5 null.
		inst->AddMember(0x619, (char*)"20.000000", 0);
		inst->AddMember(0x618, (char*)"0.000000", 0);
		inst->AddMember(0x7f1, nullptr, 0);
		inst->AddMember(0x7f2, nullptr, 0);
		inst->AddMember(0x7f3, nullptr, 0);
		inst->AddMember(0x7f4, nullptr, 0);
		inst->AddMember(0x7f5, nullptr, 0);

		//  *(inst+0x60) = @0x7B3170 (objdump @0x7B3D5B).
		inst->SetField60(&Handler_7B3170);

		//  Method registrations in Create (objdump):
		//  0xD7 (thread @7B31E0, state @7B3BD0), 0x13E
		//  (@7B3680/@7B3980), 0x161 (@7B3170/@7B32A0).
		inst->AddMethod(0xd7, &Handler_7B31E0, &State_7B3BD0);
		inst->AddMethod(0x13e, &Handler_7B3680, &State_7B3980);
		inst->AddMethod(0x161, &Handler_7B3170, &State_7B32A0);

		//  Local registrations in Create (objdump):
		//  (@7B3170, null), (@7B31E0, null), (@7B3680, null).
		inst->AddLocal(&Handler_7B3170, nullptr);
		inst->AddLocal(&Handler_7B31E0, nullptr);
		inst->AddLocal(&Handler_7B3680, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

target_dummy_aictrl::Create();
