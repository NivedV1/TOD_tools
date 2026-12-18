//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x69CB80, Handler_69BB00 @0x69BB00 (field_60, methods 0x13A/
//    0x13B/0x4CD), Handler_69BBB0 @0x69BBB0 (method 0x11E),
//    Handler_69BC00 @0x69BC00 (methods 0x346/0x4C0/0x4C2/0x4CE),
//    State_69BB70 @0x69BB70 (0x4CD), State_69BC70 @0x69BC70 (0x4C2),
//    State_69BCA0 @0x69BCA0 (0x346), State_69C3D0 @0x69C3D0 (0x13A),
//    State_69C420 @0x69C420 (0x13B), State_69C480 @0x69C480 (0x11E),
//    State_69C4B0 @0x69C4B0 (0x4CE), State_69CB20 @0x69CB20 (0x4C0),
//    Local_69BCE0 @0x69BCE0 (reaction-case mapper), Local_69BD70
//    @0x69BD70 (cursor-move dispatcher), Local_69C170 @0x69C170 (grid
//    navigation local), Helper_69C820 @0x69C820 (reaction-step helper,
//    recursive), and the grid-clone sub-helper Local_69C4F0 @0x69C4F0.
//
//  Globals: the method/state pairs journal against
//  GlobalScriptsArray[160] (@0xA3BA24); the grid helpers read the
//  combo data manager at GlobalScriptsArray[216] (@0xA3BB04) and the
//  reaction journal type at GlobalScriptsArray[207] (@0xA3BAE0); the
//  dispatcher/navigators walk CacheScriptNode (@0xA3B58C) params.
class HUD_combo_reaction_sign : public Scriptbaked
{
public:
	//  Purpose: native @0x48CDF0 phase -1: register (state, thread)
	//  pair a1/a3 for `node` with the phase -1 method-info record of
	//  the given global baked script (HUD_countdown copy).
	static void InstallStatePair_48CDF0(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node, global);
	}

	//  Purpose: native @0x48CE10 phase 0 variant of the same install
	//  (State_69C420's re-install of the 0x69BBB0/0x69BB00 pair).
	static void InstallStatePair_48CE10(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node, global);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script
	//  (tutorial_ctrl PollWord_869E80 copy).
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: direct-send journal (@0x869E60) with a negative
	//  synthetic property id — the dispatcher's "move cursor" push.
	static void DirectSend_869E60(Node* node, const int propertyId)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, nullptr);
	}

	//  Purpose: read a Node* stored at a node's parameters byteOffset;
	//  nullptr when the slot holds no plausible node pointer
	//  (character_placeholder ParamNode copy).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		//  Registry check (pointer comparisons only): stale script-held node
		//  pointers are freed memory whose fields can alias other objects.
		if (!Node::IsLiveRegisteredNode(node) || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset (character_placeholder ParamWord copy).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!Node::IsLiveRegisteredNode(node) || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: shared park tail of Handler_69BB00/Handler_69BC00
	//  (state 0 and the non-pop fallthrough): set the stack element
	//  state to 1, clear the frame-wait sleep flag unless the thread
	//  is scene-time synced, park the thread without a frame wait and
	//  sleep forever (-1) (HUD_debug Handler_6A2B80 shape).
	static void ParkTail(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Native 0x69BB00 (objdump). Purpose: field_60 handler and the
	//  thread body of methods 0x13A/0x13B/0x4CD — the reaction-sign
	//  show/hide driver. State 0 parks one frame; states 1/2 gated
	//  pop(2): -1 releases, 1 returns (element keeps running), else
	//  release. Any other state releases via PopFromCallstack.
	static void Handler_69BB00(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkTail(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(2);

			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}

			if (result == 1)
				return;

			thread->PopFromCallstack();
			return;
		}

		thread->PopFromCallstack();
	}

	//  Native 0x69BBB0 (objdump). Purpose: thread body of method 0x11E
	//  (the paired sign driver): state 0 parks one frame via
	//  SetSleepTime(-1.0f, false) after setting the element state;
	//  states 1/2 gated pop(2), keep on 1, else release.
	static void Handler_69BBB0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(2);

			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}

			if (result == 1)
				return;

			thread->PopFromCallstack();
			return;
		}

		thread->PopFromCallstack();
	}

	//  Native 0x69BC00 (objdump). Purpose: thread body of methods
	//  0x346/0x4C0/0x4C2/0x4CE — byte-identical twin of
	//  Handler_69BB00 used by the cursor/clear side of the sign.
	static void Handler_69BC00(ScriptThread* thread)
	{
		Handler_69BB00(thread);
	}

	//  Native 0x69BB70 (objdump). Purpose: state handler of methods
	//  0x4CD and 0x346 (State_69BCA0 @0x69BCA0 is byte-identical and
	//  keeps its own name below) — clear the
	//  element's params: journal params slot 1 and zero params+0x8
	//  (the sign target), journal slot 2 and zero params+0xc (the
	//  reaction word), then drop the state message count.
	static void State_69BB70(ScriptThread* thread, void* args)
	{
		(void)args;
		//  edi = [esi+0x18]: the current stack element's params word
		//  block (objdump-faithful; the thread caches it at +0x18).
		uint32_t* const params = *(uint32_t**)((char*)thread + 0x18);

		//  NOTE: native ecx for the journal calls is the state
		//  handler's a1 (the thread); ported per the AA_chain_gun
		//  precedent as a journal on the current script node.
		if (Node* const node = ScriptThread::CurrentScriptNode)
			node->_86B4B0(1);
		if (params)
			params[0x8 / 4] = 0;

		if (Node* const node = ScriptThread::CurrentScriptNode)
			node->_86B4B0(2);
		if (params)
			params[0xc / 4] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69BCA0 (objdump). Purpose: state handler of method
	//  0x346 — byte-identical twin of State_69BB70 (clear the sign
	//  target and reaction word), kept as its own entry so the method
	//  table reads like the native.
	static void State_69BCA0(ScriptThread* thread, void* args)
	{
		State_69BB70(thread, args);
	}

	//  Native 0x69BC70 (objdump). Purpose: state handler of method
	//  0x4C2 — (re)install the 0x69BBB0/0x69BC00 pair against the
	//  global script slot 160 in phase -1, then drop the count.
	static void State_69BC70(ScriptThread* thread, void* args)
	{
		(void)args;
		InstallStatePair_48CDF0(thread, &Handler_69BC00, &Handler_69BBB0,
		                        ScriptThread::CurrentScriptNode,
		                        (Scriptbaked*)GlobalScriptsArray[160]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69C480 (objdump). Purpose: state handler of method
	//  0x11E — the mirror install of State_69BC70: pair 0x69BC00/
	//  0x69BBB0 in phase -1 against slot 160, then drop the count.
	static void State_69C480(ScriptThread* thread, void* args)
	{
		(void)args;
		InstallStatePair_48CDF0(thread, &Handler_69BBB0, &Handler_69BC00,
		                        ScriptThread::CurrentScriptNode,
		                        (Scriptbaked*)GlobalScriptsArray[160]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69C3D0 (objdump). Purpose: state handler of method
	//  0x13A — run the grid-navigation local on the element's params
	//  block; when it reports "no move" (0), journal params slot 0 and
	//  zero params+0x4 (the direction word); always drop the count.
	static void State_69C3D0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = (node && node->m_Parameters) ? node->m_Parameters : nullptr;

		//  Native out slot is the caller's pushed ecx (the thread under
		//  the dispatcher convention); Local_69C170 overwrites it with 1
		//  only when the cursor walk completes.
		uint32_t out = (uint32_t)(uintptr_t)thread;
		Local_69C170(thread, &out);
		const int result = (int)out;

		if (result == 0)
		{
			if (node)
				node->_86B4B0(0);
			if (params)
				params[0x4 / 4] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69C420 (objdump). Purpose: state handler of method
	//  0x13B — when the element's params+0x4 direction word is set,
	//  walk to the reaction-sign node (params+0x4 node's params+0x84
	//  node's params+0x8c), journal params slot 4 and store that
	//  node's word there, then re-install the 0x69BBB0/0x69BB00 pair
	//  in phase 0 against slot 160; drop the count.
	static void State_69C420(ScriptThread* thread, void* args)
	{
		(void)args;
		//  Native @69C42D reads the global CurrentScriptNode's parameters
		//  ([0xA3B75C]+0x18), not a field of the thread object. The port's
		//  ScriptThread layout differs from native, so the raw thread
		//  offset read a vector field as a pointer and wrote through it.
		Node* const hudNode = ScriptThread::CurrentScriptNode;
		uint32_t* const params = (hudNode && hudNode->m_Parameters) ? hudNode->m_Parameters : nullptr;

		if (params && params[0x4 / 4])
		{
			Node* const signNode =
				ParamNode(ParamNode((Node*)(uintptr_t)params[0x4 / 4], 0x84), 0x8c);
			const uint32_t word = ParamWord(signNode, 0);

			if (Node* const node = ScriptThread::CurrentScriptNode)
				node->_86B4B0(4);
			params[0x14 / 4] = word;

			InstallStatePair_48CE10(thread, &Handler_69BB00, &Handler_69BBB0,
			                        ScriptThread::CurrentScriptNode,
			                        (Scriptbaked*)GlobalScriptsArray[160]);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69C4B0 (objdump). Purpose: state handler of method
	//  0x4CE — when the cached cursor word (CacheScriptNode's
	//  params+0x25c node's params+0x78) is zero, run the cursor-move
	//  dispatcher on the args; drop the count either way.
	static void State_69C4B0(ScriptThread* thread, void* args)
	{
		Node* const cursorOwner =
			ParamNode(ParamNode(CacheScriptNode, 0x25c), 0);
		//  NOTE: objdump-faithful — the native dereferences the probe
		//  word only after testing it for zero.
		const uint32_t probe = cursorOwner ? ParamWord(cursorOwner, 0x78) : 0;

		if (probe == 0)
			Local_69BD70(thread, args);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69CB20 (objdump). Purpose: state handler of method
	//  0x4C0 — the reaction-step tick. When the cached cursor word is
	//  non-zero, just drop the count; otherwise journal params slot 1,
	//  bump params+0x8 (the step counter), run the reaction-step
	//  helper and drop the count.
	static void State_69CB20(ScriptThread* thread, void* args)
	{
		Node* const cursorOwner =
			ParamNode(ParamNode(CacheScriptNode, 0x25c), 0);
		const uint32_t probe = cursorOwner ? ParamWord(cursorOwner, 0x78) : 0;
		uint32_t* const params = *(uint32_t**)((char*)thread + 0x18);

		if (probe == 0)
		{
			if (Node* const node = ScriptThread::CurrentScriptNode)
				node->_86B4B0(1);
			if (params)
				params[0x8 / 4] += 1;

			Helper_69C820(thread, 0);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69BCE0 (objdump). Purpose: reaction-case mapper —
	//  translate a script direction id into the internal case index:
	//  7/13->0, 8->1, 9->2, 10->3, 11->4, 12->6, 14->8, 15->9,
	//  16->10, 17->11, anything else 0 (with 0x11 -> 11).
	//  Native takes one 2-word buffer {out, caseValue}; this wrapper
	//  keeps the (out, caseValue) call shape used by the ports.
	static void Local_69BCE0(int* out, const int caseValue)
	{
		int mapped;
		switch (caseValue)
		{
			case 0x7: case 0xd: mapped = 0x0; break;
			case 0x8:           mapped = 0x1; break;
			case 0x9:           mapped = 0x2; break;
			case 0xa:           mapped = 0x3; break;
			case 0xb:           mapped = 0x4; break;
			case 0xc:           mapped = 0x6; break;
			case 0xe:           mapped = 0x8; break;
			case 0xf:           mapped = 0x9; break;
			case 0x10:          mapped = 0xa; break;
			case 0x11:          mapped = 0xb; break;
			default:            mapped = 0x0; break;
		}
		*out = mapped;
	}

	//  Purpose: native pair helper @0x629A10 (Trigger_Condition_Logical
	//  Pair_629A10 copy): pair[0] = pair[1], or pair[1]->m_NextSibling
	//  when pair[1] is named "NodeCursor"; null input yields 0.
	static void Pair_629A10(ScriptThread*, int pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)(uint32_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (int)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: element scale (word count) of a list type: its
	//  m_ListElementSize at +0x24 (AA_chain_gun ListElemScale copy).
	static int ListElemScale(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words, the native list addressing idiom
	//  (AA_chain_gun ListWordAt copy). Null guards are port-side.
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * ListElemScale(type));
	}

	//  Purpose: element count of a list handle: the length word at
	//  +8 divided by the type's element scale (native idivl +0x24).
	static int ListCount(const uint32_t listHandle, DataType* type)
	{
		const int scale = ListElemScale(type);
		if (!listHandle || !scale)
			return 0;
		return *(const int*)(uintptr_t)(listHandle + 8) / scale;
	}

	//  Purpose: model a StructType self-clone (@0x87AD80, called with
	//  from == to == &slot): allocate a fresh type->Size buffer, copy
	//  the struct words, store the new pointer back (camera_sound_ctrl
	//  StructCloneSelf copy).
	static void StructCloneSelf_87AD80(uint32_t& slot, DataType* type)
	{
		if (!type)
			return;
		uint32_t* const src = (uint32_t*)(uintptr_t)slot;
		if (!src)
			return;
		uint32_t* const dst = new uint32_t[type->Size]();
		for (int i = 0; i < type->Size; ++i)
			dst[i] = src[i];
		slot = (uint32_t)(uintptr_t)dst;
	}

	//  Native 0x69BD70 (objdump). Purpose: the cursor-move dispatcher
	//  local — switch on args[0]: the plain cases forward the mapped
	//  id through the shared tail (poll the forwarded word on the
	//  sign's params+0x88 owner, direct-send -7, skip when the thread
	//  is marked at +0x3c); case 4 instead fires global script 0xB50
	//  on the params+0x348 node; cases -1/unknown do nothing.
	static void Local_69BD70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !args)
			return;

		const int caseId = ((int*)args)[0];
		const uint32_t ebx = *(uint32_t*)args; //  dispatcher's base word

		//  Case 4: fire the reaction flash script on the params+0x348
		//  node and fall into the common tail.
		if (caseId == 0x4)
		{
			Node* const flashOwner =
				ParamNode(ParamNode(node, 0x88), 0x348);
			if (flashOwner)
			{
				int flashArgs = 0;
				flashOwner->GetScriptEntityPropertyValue(0xb50, (uint8_t*)&flashArgs);
			}
			//  falls through to the tail checks below
		}
		else
		{
			int forwarded;
			switch (caseId)
			{
				case 0x10: forwarded = 0xf; break;
				case 0xf:  forwarded = 0xe; break;
				case 0xe:  forwarded = 0xd; break;
				case 0xd:  forwarded = 0xc; break;
				case 0xc:  forwarded = 0xb; break;
				case 0xb:  forwarded = 0xa; break;
				case 0xa:  forwarded = 0x9; break;
				case 0x9:  forwarded = 0x8; break;
				case 0x8:  forwarded = 0x7; break;
				case 0x7:  forwarded = 0x6; break;
				case 0x1:  forwarded = 0x1; break;
				case 0x2:  forwarded = 0x11; break;
				case 0x12: forwarded = 0x12; break;
				case 0x13: forwarded = 0x13; break;
				case 0x0:  forwarded = 0x0; break;
				case 0x3:  forwarded = 0x2; break;
				default:   return; //  -1 / unknown: tail with no push
			}

			//  Shared tail part 1: poll the forwarded word on the
			//  sign's params+0x84 -> params+0x88 owner, then direct-
			//  send the -7 "move" journal.
			Node* const owner =
				ParamNode(ParamNode(node, 0x84), 0x88);
			int word = 0;
			if (owner)
				PollWord_869E80(owner, forwarded, &word);
			DirectSend_869E60(node, -7);
		}

		//  Shared tail part 2 (native 0x69c0ee block): skip when the
		//  thread is marked; otherwise fire 0x486 on the cached
		//  params+0x264 node and poll word 4 for the 0x399 script.
		if (ParamWord(node, 0x3c))
			return;

		Node* const cached = ParamNode(CacheScriptNode, 0x264);
		if (!cached)
			return;

		if (Node* const target486 = ParamNode(cached, 0))
			target486->TriggerGlobalScript(0x486, &ebx);

		if (ParamWord(node, 0x3c))
			return;

		if (Node* const target399 = ParamNode(ParamNode(cached, 0), 0x10))
		{
			int word4 = 0;
			PollWord_869E80(target399, 4, &word4);
			cached->TriggerGlobalScript(0x399, &word4);
		}
	}

	//  Native 0x69C820 (objdump). Purpose: reaction-step helper called
	//  by State_69C3D0/State_69CB20 with one int arg — journal a
	//  reaction-record temporary against the type at slot 207, journal
	//  params slot 3, read the combo grid row for the element's
	//  column, compare the step counter against it, and on overflow
	//  fire global script 0x127 on the cached params+0x268 node before
	//  re-running the grid navigation and committing the journal
	//  (0x87AE10).
	static void Helper_69C820(ScriptThread* thread, const int stepArg)
	{
		(void)stepArg;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type207 = (DataType*)GlobalScriptsArray[207];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		DataType* const list363 = (DataType*)GlobalScriptsArray[363];

		//  Reaction-record temporary: an s_comboaward struct
		//  {+0 bound, +4 fire id, +8 grid list, +0xC reaction}
		//  allocated through slot 207 (@0x87AE70).
		uint32_t record = 0;
		GenericResReturnNew(record);
		uint32_t* rec = (uint32_t*)(uintptr_t)record;

		node->_86B4B0(3);

		//  Walk the combo grid rows while the reaction counter
		//  (params+0x0C) is below the list length.
		if ((int)params[0xC / 4] < ListCount(params[0x10 / 4], list363))
		{
			node->_86B4B0(3);

			//  Clone the current grid row into the record and
			//  swap it in for the previous temporary.
			uint32_t cloneWord = ListElemWord(params[0x10 / 4], list363, (int)params[0xC / 4]);
			StructCloneSelf_87AD80(cloneWord, type207);
			GenericResDelete(record);
			record = cloneWord;
			rec = (uint32_t*)(uintptr_t)record;

			//  Row bound check: params+0x08 (current column) must
			//  be >= the row bound word.
			if (rec[0] <= params[0x8 / 4])
			{
				//  Fire the row's 0x127 overflow script when set.
				if (rec[1] > 0)
				{
					int fireArg = (int)rec[1];
					Node* const fireTarget =
						ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
					if (fireTarget)
						fireTarget->TriggerGlobalScript(0x127, &fireArg);
					if (thread->HasCallStackRef())
						goto cleanup;
				}

				{
					//  Pick a grid column for the current row.
					int pair[2] = {0, (int)(uintptr_t)record};
					ScriptThread::CurrentScriptNode = node;
					Local_69C4F0(thread, pair);
					const int column = pair[0];
					if (thread->HasCallStackRef())
						goto cleanup;

					if (column != -1)
					{
						int moveWord = (int)ListElemWord(rec[2], list216, column);
						ScriptThread::CurrentScriptNode = node;
						Local_69BD70(thread, &moveWord);
						if (thread->HasCallStackRef())
							goto cleanup;

						if (rec[3] != 0)
						{
							int buf[10];
							const bool columnEmpty =
								ListElemWord(rec[2], list216, column) == 0;
							if (columnEmpty)
							{
								node->_86B4B0(3);
								buf[0] = *(int*)(uintptr_t)(
									ListElemWord(params[0x10 / 4], list363, 0) + 0xC);
							}
							else
							{
								buf[0] = (int)rec[3];
							}
							buf[1] = (int)ParamWord(CommonScriptNode, 0x1EC);
							buf[2] = (int)ParamWord(CommonScriptNode, 0x1F0);
							buf[3] = (int)ParamWord(CommonScriptNode, 0x1F4);
							buf[4] = (int)0x3F800000;   //  1.0f
							buf[5] = (int)0x3F800000;   //  1.0f
							buf[6] = 1;
							buf[7] = 1;
							buf[8] = (int)ParamWord(CacheScriptNode, 0x2DC);
							buf[9] = 0;
							Node* const target =
								ParamNode(ParamNode(CacheScriptNode, 0x264), 0x14);
							if (target)
								target->TriggerGlobalScript(0x23A, buf);
							if (thread->HasCallStackRef())
								goto cleanup;
						}
					}
				}

				//  Advance the grid counter and recurse for the
				//  next row.
				node->_86B4B0(2);
				++params[0xC / 4];
				ScriptThread::CurrentScriptNode = node;
				Helper_69C820(thread, 0);
			}
		}

	cleanup:
		GenericResDelete(record);
	}

	static void GenericResDelete(uint32_t& slot)
	{
		delete[] (uint32_t*)(uintptr_t)slot;
	}

	//  Purpose: allocate the s_comboaward temporary: the struct has
	//  four words (fields at +0/+4/+8/+0xC, see Local_69C170's writes).
	static void GenericResReturnNew(uint32_t& slot)
	{
		slot = (uint32_t)(uintptr_t)new uint32_t[4]();
	}

	//  Native 0x69C170 (objdump + REA). Purpose: grid-navigation
	//  local used by State_69C3D0. It allocates an s_comboaward
	//  temporary (slot 207), clears params+0x8/+0xC (journals 1/2/3),
	//  resets the params+0x10 grid list (op 3 on list 363), then walks
	//  the child/cursor chain under Cache params+0x328: for every
	//  element it polls properties 0/1/2 into the temporary
	//  ({+0/+4/+0xC}), clears the element's grid columns (op 3 on list
	//  216), pushes the property value plus the temporary's grid-list
	//  word (op 9) for every child, then advances the cursor
	//  (Helper_629A10) and pushes the temporary into the params+0x10
	//  list (op 9). The out slot is set to 1 only when the walk ends
	//  normally; a saved callstack ref bails out.
	static int Local_69C170(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = (int)(uintptr_t)thread;
		if (!node || !node->m_Parameters)
			return out;
		uint32_t* const params = node->m_Parameters;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		DataType* const list363 = (DataType*)GlobalScriptsArray[363];

		uint32_t record = 0;
		GenericResReturnNew(record);
		uint32_t* const rec = (uint32_t*)(uintptr_t)record;

		node->_86B4B0(1);
		params[0x8 / 4] = 0;
		node->_86B4B0(2);
		params[0xC / 4] = 0;
		node->_86B4B0(3);

		uint32_t firstRow = params[0x10 / 4];
		if (list363)
			list363->PerformOperation(3, &firstRow);

		int pair[2] = {0, 0};
		if (Node* const cached = ParamNode(CacheScriptNode, 0x328))
			pair[1] = (int)(uintptr_t)cached->m_FirstChild;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Pair_629A10(thread, pair);
		uint32_t element = (uint32_t)pair[0];

		bool bailed = thread->HasCallStackRef();
		//  Port guard: this walk runs for every node of the 0x13A scene-init
		//  broadcast and does list ops per cursor element without ever
		//  yielding (the native bail needs a VM call-stack ref the port does
		//  not set here), so the broadcast never returned. Cap the work per
		//  invocation; a capped run reports no completion.
		int workCount = 0;
		constexpr int kMaxWork = 4096;
		auto workCapped = [&]() -> bool {
			if (++workCount <= kMaxWork)
				return false;
			LogDump::LogA("HUD_combo_reaction_sign::Local_69C170 work capped at %d\n", kMaxWork);
			return true;
		};
		while (!bailed && element != 0)
		{
			if (workCapped())
			{
				bailed = true;
				break;
			}
			Node* const elemNode = (Node*)(uintptr_t)element;
			uint32_t word = 0;
			PollWord_869E80(elemNode, 0, (int*)&word);
			rec[0] = word;
			PollWord_869E80(elemNode, 1, (int*)&word);
			rec[1] = word;
			PollWord_869E80(elemNode, 2, (int*)&word);
			rec[3] = word;

			if (list216)
			{
				uint32_t op3 = rec[2];
				list216->PerformOperation(3, &op3);
			}

			pair[1] = (int)(uintptr_t)elemNode->m_FirstChild;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair);
			uint32_t inner = (uint32_t)pair[0];

			while (!thread->HasCallStackRef() && inner != 0)
			{
				if (workCapped())
				{
					bailed = true;
					break;
				}
				Node* const innerNode = (Node*)(uintptr_t)inner;
				uint32_t prop = 0;
				innerNode->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&prop);
				int buf[2] = {(int)prop, (int)rec[2]};
				if (list216)
					list216->PerformOperation(9, buf);
				pair[1] = (int)(uintptr_t)innerNode->m_NextSibling;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Pair_629A10(thread, pair);
				inner = (uint32_t)pair[0];
			}

			if (thread->HasCallStackRef() || bailed)
			{
				bailed = true;
				break;
			}

			node->_86B4B0(3);
			int buf[2] = {(int)(uintptr_t)record, (int)params[0x10 / 4]};
			if (list363)
				list363->PerformOperation(9, buf);

			pair[1] = (int)(uintptr_t)elemNode->m_NextSibling;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair);
			element = (uint32_t)pair[0];
		}

		if (!bailed && element == 0)
			out = 1;
		if (args)
			*(int*)args = out;
		GenericResDelete(record);
		return out;
	}

	//  Native 0x69C4F0 (objdump + REA). Purpose: grid-clone
	//  sub-helper used by Helper_69C820. It clones the two list handles
	//  stored on Common params+0x84 -> +0x8C -> +0x14 (journal 4 on the
	//  +0x8C node) into fresh list-216 lists, resets a third list (op
	//  3), then searches the record's grid list: for a one-row grid it
	//  maps the first element's direction and compares the two cloned
	//  lists at that index; for a larger grid it picks random indices
	//  (Rand_integer), filters them through op 7/op 9 until a fresh
	//  index appears, maps its direction and does the same comparison.
	//  The chosen index (or -1) is written back to pair[0].
	static int Local_69C4F0(ScriptThread* thread, void* args)
	{
		int* const pair = (int*)args;
		if (!pair)
			return -1;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];

		uint32_t listA = 0;
		uint32_t listB = 0;
		uint32_t listC = 0;
		int result = -1;
		if (list216)
		{
			list216->ReturnNew(&listA);
			list216->ReturnNew(&listB);
			list216->ReturnNew(&listC);
		}

		Node* const nodeB = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8C);
		if (nodeB)
			nodeB->_86B4B0(4);
		Node* const nodeC = ParamNode(nodeB, 0x14);
		if (nodeC && nodeC->m_Parameters)
		{
			uint32_t tmp = nodeC->m_Parameters[0];
			if (list216)
			{
				list216->Clone((const int*)&tmp, (int*)&tmp);
				list216->Delete((char*)&listA);
			}
			listA = tmp;
			tmp = nodeC->m_Parameters[1];
			if (list216)
			{
				list216->Clone((const int*)&tmp, (int*)&tmp);
				list216->Delete((char*)&listB);
			}
			listB = tmp;
		}
		if (list216)
			list216->PerformOperation(3, &listC);

		int* const record = (int*)(uintptr_t)pair[1];
		const uint32_t gridList = record ? (uint32_t)record[2] : 0;
		const int count = ListCount(gridList, list216);

		if (count <= 1)
		{
			const int element = (int)ListElemWord(gridList, list216, 0);
			ScriptThread::CurrentScriptNode = savedCurrent;
			int mapped = 0;
			Local_69BCE0(&mapped, element);
			if (!thread->HasCallStackRef())
			{
				if (mapped == 0 ||
				    (int)ListElemWord(listA, list216, mapped) <
				    (int)ListElemWord(listB, list216, mapped))
					result = 0;
			}
		}
		else
		{
			while (ListCount(listB, list216) < count)
			{
				int rnd = count;
				if (tBuiltin)
					tBuiltin->Rand_integer(&rnd);
				int op7buf[2] = {rnd, (int)listB};
				if (list216)
					list216->PerformOperation(7, op7buf);
				if (op7buf[0] == -1)
				{
					int op9buf[2] = {rnd, (int)listB};
					if (list216)
						list216->PerformOperation(9, op9buf);
					const int element = (int)ListElemWord(gridList, list216, rnd);
					ScriptThread::CurrentScriptNode = savedCurrent;
					int mapped = 0;
					Local_69BCE0(&mapped, element);
					if (thread->HasCallStackRef())
						break;
					if (mapped == 0 ||
					    (int)ListElemWord(listA, list216, mapped) <
					    (int)ListElemWord(listB, list216, mapped))
					{
						result = rnd;
						break;
					}
				}
			}
		}

		if (!thread->HasCallStackRef())
			pair[0] = result;

		if (list216)
		{
			list216->Delete((char*)&listA);
			list216->Delete((char*)&listB);
			list216->Delete((char*)&listC);
		}
		return result;
	}

	static Scriptbaked* Create()
	{
		//  Native 0x69CB80 (objdump): singleton guard on the built
		//  flag @0xA3AFBC; pool alloc from @0xA3AFC0 vtable+8 (0x64,
		//  "" @0x9B3356, 0); Scriptbaked ctor @0x48A530 with
		//  ("HUD_combo_reaction_sign" @0x9C2B1C, "Node" @0x9BDE64,
		//  0, 1).
		Scriptbaked* inst = new Scriptbaked("HUD_combo_reaction_sign", "Node", false, true);

		inst->SetField60(&Handler_69BB00);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x10a7, nullptr, 0);
		inst->AddMember(0x10a8, nullptr, 0);
		inst->AddMember(0x10a9, nullptr, 0);
		inst->AddMember(0x10aa, nullptr, 0);
		inst->AddMethod(0x11e, &Handler_69BBB0, &State_69C480);
		inst->AddMethod(0x13a, &Handler_69BB00, &State_69C3D0);
		inst->AddMethod(0x13b, &Handler_69BB00, &State_69C420);
		inst->AddMethod(0x346, &Handler_69BC00, &State_69BCA0);
		inst->AddMethod(0x4c0, &Handler_69BC00, &State_69CB20);
		inst->AddMethod(0x4c2, &Handler_69BC00, &State_69BC70);
		inst->AddMethod(0x4cd, &Handler_69BB00, &State_69BB70);
		inst->AddMethod(0x4ce, &Handler_69BC00, &State_69C4B0);
		inst->AddLocal(&Handler_69BB00, nullptr);
		inst->AddLocal(&Handler_69BBB0, nullptr);
		inst->AddLocal(&Handler_69BC00, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

HUD_combo_reaction_sign::Create();
