//  Combo_Score_Field_Ctrl (native ctor @0x629360, parent Node,
//  field_60 @0x627EF0): the controller behind one combo score
//  field digit row. 6 members, 3 methods, 3 locals, 6 distinct
//  registered bodies.
//    Handler_627EF0 @0x627EF0 — field_60 park driver (also the
//      thread handler of method 0x13A): state 0 parks, states 1/2
//      gated pop(2) fall into the park tail, any other state
//      releases the callstack.
//    Handler_627F60 @0x627F60 — thread handler of method 0x11E:
//      state 0 sets state 1 and sleeps forever (-1.0f); states
//      1/2 gated pop(2), keeping the element only on result 1,
//      everything else releases.
//    Handler_627FB0 @0x627FB0 — tSTRING local (method 0x246's
//      ticker): state 0 adjusts the stack by 1, zeroes slot 0
//      and sleeps forever; states 1/2 gated pop(2); the release
//      tail frees slot 0's string (@0x4778D0), drops one stack
//      word and pops the callstack.
//    State_6291C0 @0x6291C0 (method 0x13A) — runs the digit-node
//      collector Local_6287E0, reinstalls the
//      Handler_627EF0/Handler_627F60 pair in phase 0 against
//      GlobalScriptsArray[42] (@0xA3B84C), then Decreases.
//    State_629200 @0x629200 (method 0x11E) — installs the
//      Handler_627F60/Handler_627FB0 pair in phase -1 against
//      GlobalScriptsArray[42], then Decreases.
//    State_629230 @0x629230 (method 0x246) — the score display
//      tick: journals 5, stores args+0x10 into params+0x18,
//      runs the digit splitter/display Local_628050, fires
//      script 0xF6 on the indexed digit node with the args
//      triple plus the Cache+0x260 node's world orient, cycles
//      params+0x14 (0..4) and Decreases.
//  Unregistered callees decoded as sub-bodies: Local_6287E0
//  @0x6287E0 (digit collector), Local_628050 @0x628050 (digit
//  splitter/display), Local_6299E0 @0x6299E0 (float quotient),
//  Local_627E70 @0x627E70 (packed colour store), and the shared
//  flag helpers Helper_62E110 @0x62E110 / Helper_62E140
//  @0x62E140 (HUD_countdown copies).
class Combo_Score_Field_Ctrl : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr for missing/implausible words
	//  (port-side guard; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: write a scalar parameter word at byteOffset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	//  Purpose: read a float parameter word at byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0.0f;
		return *(const float*)&node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom): base = *(*(listWord+4)+4), element =
	//  *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard).
	static Node* ElemAt(const uint32_t listWord, const int index, DataType* listType)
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

	//  Purpose: raw list-chain word at a byte offset in the
	//  element buffer (native (*(*(word+4)+4))[offset] walk).
	static uint32_t RawFieldWord(const uint32_t listWord, const int byteOffset)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)byteOffset);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies.
	static void Trig86A340(Node* node, const int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when the current node's params[0x88] is set or the target
	//  is null; else SetFlags((flags & 0xFFE)) on the target.
	//  Callers set CurrentScriptNode to CommonScriptNode first,
	//  exactly as native.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when the target equals the current node's params+0x84,
	//  params+0x88 != 0, or the target is null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target (disable bit).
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

	//  Purpose: native @0x4778D0 ReleaseMemory on an owned string
	//  word (pool-strdup copy; slot not nulled, as native).
	static void ReleaseStringWord(const uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: pack a float vec4 into the node's colour word at
	//  byte offset 0x90 (@0x627E70, objdump): each component is
	//  scaled by 255.0f, truncated to int and shifted into a
	//  packed byte (w,z,y,x order). Called by Local_628050 on
	//  the four digit-node lists with the mode colour.
	static void Local_627E70(Node* node, const float* vec4)
	{
		if (!node || !vec4)
			return;
		int32_t packed = (int)(vec4[3] * 255.0f);
		packed = (packed << 8) | (int)(vec4[2] * 255.0f);
		packed = (packed << 8) | (int)(vec4[1] * 255.0f);
		packed = (packed << 8) | (int)(vec4[0] * 255.0f);
		*(uint32_t*)((char*)node + 0x90) = (uint32_t)packed;
	}

	//  Purpose: float quotient helper @0x6299E0 ((thread, pair)
	//  cdecl; pair = {out, dividend, divisor} as int triple):
	//  out = (int)((double)dividend / (double)divisor), via the
	//  native fdiv + floor + cast sequence. Used by
	//  Local_628050 to split a score into decimal digits.
	static void Local_6299E0(ScriptThread*, int* pair)
	{
		if (!pair || pair[2] == 0)
			return;
		pair[0] = (int)((double)pair[1] / (double)pair[2]);
	}

	//  Purpose: one digit-display block of Local_628050
	//  (journal id on the current node, then either the zero
	//  branch — disable-flag the indexed digit node under
	//  CommonScriptNode — or the display branch: journal 0xD8
	//  on the Cache+0x3E0 node, poll property 0x46 on its
	//  indexed element, save it back, copy it onto the indexed
	//  element of this node's list at listOff via property
	//  setter 0x46, journal again and clear-flag it under
	//  CommonScriptNode).
	static void DigitBlock_628050(ScriptThread* thread, Node* node,
	                              const int journalId, const int listOff,
	                              const int digit)
	{
		DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
		node->_86B4B0((uint32_t)journalId);

		const int index = (int)ParamWord(node, 0x14);
		Node* const dst = ElemAt(ParamWord(node, listOff), index, listType65);

		if (digit < 0)
		{
			//  Zero branch (native Helper_62E140 call).
			int slot = (int)(uintptr_t)dst;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			return;
		}

		if (Node* const cache3E0 = ParamNode(CacheScriptNode, 0x3E0))
			cache3E0->_86B4B0(0xD8);

		uint32_t propWord = 0;
		Node* const src = ElemAt(ParamWord(CacheScriptNode, 0x3E0), digit, listType65);
		if (src)
		{
			src->GetScriptEntityPropertyValue(0x46, (uint8_t*)&propWord);
			src->_86BB80(0x46, &propWord);
		}
		if (dst)
			dst->CallPropertySetter(0x46, &propWord);

		node->_86B4B0((uint32_t)journalId);
		int slot = (int)(uintptr_t)dst;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
	}

	//  Purpose: score digit splitter/display @0x628050
	//  ((thread, scorePair) cdecl; scorePair[0] is the score):
	//  clamps the score to 9999, splits it into thousands /
	//  hundreds / tens / ones with Local_6299E0 remainders,
	//  runs the four DigitBlock_628050 blocks (journals
	//  0/1/2/3 over the params+0x08/+0x0C/+0x10 digit lists,
	//  zero-branching on leading-zero digits), reads the mode
	//  colour vec3 from Common params by params+0x18 mode
	//  (0/1/2 -> +0x1C8, 3 -> +0x1EC, 4 -> +0x1F8, 6 -> +0x204,
	//  else zero), packs it onto the four indexed digit nodes
	//  via Local_627E70 (journals 1/2/3/0), and fires script
	//  0x4CF on the Cache+0x264 node's params+0x0C node's
	//  property-0xB3D node with the colour vec4. A set thread
	//  callstack ref bails after each digit block, as native.
	static void Local_628050(ScriptThread* thread, int* scorePair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !scorePair)
			return;

		int value = scorePair[0];
		if (value > 0x270F)
			value = 0x270F;

		int pair[3] = {0, value, 1000};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Local_6299E0(thread, pair);
		const int thousands = pair[0];
		value += thousands * -1000;

		pair[0] = 0; pair[1] = value; pair[2] = 100;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Local_6299E0(thread, pair);
		const int hundreds = pair[0];
		value += hundreds * -100;

		pair[0] = 0; pair[1] = value; pair[2] = 10;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Local_6299E0(thread, pair);
		const int tens = pair[0];
		value -= tens * 10;
		const int ones = value;

		//  Digit blocks 0 and 1 both write the params+0x08 list.
		DigitBlock_628050(thread, node, 0, 0x08, thousands == 0 ? -1 : thousands);
		if (thread && thread->HasCallStackRef())
			return;

		const bool block1Zero = (hundreds == 0 && thousands == 0);
		DigitBlock_628050(thread, node, 1, 0x08, block1Zero ? -1 : hundreds);
		if (thread && thread->HasCallStackRef())
			return;

		const bool block2Zero = (tens == 0 && hundreds == 0 && thousands == 0);
		DigitBlock_628050(thread, node, 2, 0x0C, block2Zero ? -1 : tens);
		if (thread && thread->HasCallStackRef())
			return;

		DigitBlock_628050(thread, node, 3, 0x10, ones);

		//  Mode colour vec3 from CommonScriptNode params.
		float colour[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		const int mode = (int)ParamWord(node, 0x18);
		int colourOff = -1;
		switch (mode)
		{
		case 0: case 1: case 2: colourOff = 0x1C8; break;
		case 3: colourOff = 0x1EC; break;
		case 4: colourOff = 0x1F8; break;
		case 6: colourOff = 0x204; break;
		default: break;
		}
		if (colourOff >= 0)
		{
			colour[0] = ParamFloat(CommonScriptNode, colourOff);
			colour[1] = ParamFloat(CommonScriptNode, colourOff + 4);
			colour[2] = ParamFloat(CommonScriptNode, colourOff + 8);
		}

		DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
		const int index = (int)ParamWord(node, 0x14);

		node->_86B4B0(1);
		Local_627E70(ElemAt(ParamWord(node, 0x08), index, listType65), colour);

		node->_86B4B0(2);
		Local_627E70(ElemAt(ParamWord(node, 0x0C), index, listType65), colour);

		node->_86B4B0(3);
		Local_627E70(ElemAt(ParamWord(node, 0x10), index, listType65), colour);

		node->_86B4B0(0);
		Local_627E70(ElemAt(ParamWord(node, 0x04), index, listType65), colour);

		//  Fire 0x4CF on the Cache+0x264 node's property node.
		uint32_t propNodeWord = 0;
		if (Node* const cache264Child = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C))
			cache264Child->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&propNodeWord);
		Trig86A340((Node*)(uintptr_t)propNodeWord, 0x4CF, colour);
	}

	//  Purpose: digit-node collector @0x6287E0 ((thread, out)
	//  cdecl): for each of the four digit names (First_digit,
	//  Second_digit, Third_digit, The_x) and each of the five
	//  field slots (byte offsets elemSize65 * {0x58,0x5C,0x60,
	//  0x64,0x68} in the Cache+0x3F0 element), journal 1 on the
	//  current node, journal 0xDC on the Cache+0x3F0 node,
	//  FindNode_Impl(name) on the field node and push the
	//  result onto this node's params+0x08 entity list
	//  (GlobalScriptsArray[65], PerformOperation 9). A set
	//  thread callstack ref bails mid-loop; on completion
	//  *out = 1 (native writes it only on the full path).
	static void Local_6287E0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
		const int32_t elemSize = listType65
			? *(const int32_t*)((const char*)listType65 + 0x24) : 0;

		static const char* const digitNames[4] = {
			"First_digit", "Second_digit", "Third_digit", "The_x" };
		static const int fieldMults[5] = {0x58, 0x5C, 0x60, 0x64, 0x68};

		for (int n = 0; n < 4; ++n)
		{
			for (int f = 0; f < 5; ++f)
			{
				node->_86B4B0(1);
				Node* const holder = ParamNode(CacheScriptNode, 0x3F0);
				if (holder)
					holder->_86B4B0(0xDC);

				//  Linux stores the list in a vector<char>; the Windows header
				//  offsets in RawFieldWord read its end/capacity pointers as list
				//  data, producing bogus element words (0x11 crashed FindNode_Impl).
				//  Use the list operation instead: element index is the byte
				//  offset divided by the 4-byte word, independent of elemSize.
				const uint32_t fieldWord = listType65
					? static_cast<ListType*>(listType65)->ReadElementWord(
						ParamWord(CacheScriptNode, 0x3F0), fieldMults[f] / 4)
					: 0;
				Node* const fieldNode = (Node*)(uintptr_t)fieldWord;
				int findArgs[2] = {0, (int)(uintptr_t)digitNames[n]};
				if (fieldNode)
					fieldNode->FindNode_Impl(findArgs);

				uint32_t buf9[2] = { (uint32_t)findArgs[0],
				                     (uint32_t)(uintptr_t)&node->m_Parameters[0x08 / sizeof(uint32_t)] };
				if (listType65)
					listType65->PerformOperation(9, buf9);

				if (thread && thread->HasCallStackRef())
					return;
			}
		}

		if (out)
			*out = 1;
	}

	//  Purpose: park tail shared by Handler_627EF0 (native
	//  0x627F20 block): state 1, Sleeping set / SleepRealTime
	//  cleared, scene-time read, sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: field_60 handler of Combo_Score_Field_Ctrl and
	//  thread handler of method 0x13A (@0x627EF0, objdump):
	//  state 0 parks; states 1/2 gated pop(2) (no saved ref or
	//  result 0 falls into the park tail, -1 releases, 1 keeps
	//  the element running); any other state releases via
	//  PopFromCallstack (@0x48E470).
	static void Handler_627EF0(ScriptThread* thread)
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

		ParkTail(thread);
	}

	//  Purpose: thread handler of method 0x11E (@0x627F60,
	//  objdump): state 0 sets the element state to 1 and sleeps
	//  forever via SetSleepTime(-1.0f, false) (@0x48F2E0);
	//  states 1/2 gated pop(2) — only result 1 keeps running,
	//  -1, other results, no saved ref and any other state all
	//  release via PopFromCallstack.
	static void Handler_627F60(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: tSTRING local of method 0x246 (@0x627FB0,
	//  objdump): state 0 AdjustStackSize(1) (@0x48E6A0), zeroes
	//  local slot 0, sets the element state to 1 and sleeps
	//  forever; states 1/2 gated pop(2) (result 1 returns);
	//  every other path (including -1 and no saved ref) takes
	//  the release tail: ReleaseMemory (@0x4778D0) on slot 0's
	//  string word, stack size -= 1, PopFromCallstack.
	static void Handler_627FB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			thread->CurrentLocalSlot(0) = 0;
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			break;

		default:
			break;
		}

		ReleaseStringWord((uint32_t)thread->CurrentLocalSlot(0));
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: state handler of method 0x13A (@0x6291C0,
	//  objdump): run the digit-node collector Local_6287E0
	//  (its out word is discarded, as native), then reinstall
	//  the Handler_627EF0/Handler_627F60 pair in phase 0
	//  (@0x48CE10) against GlobalScriptsArray[42] (@0xA3B84C)
	//  on the current node, then DecreaseStateMessageCount
	//  (@0x48CD50).
	static void State_6291C0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Local_6287E0(thread, &outFlag);
		thread->StoreMethodInformation(&Handler_627EF0, 0,
			(void (*)(ScriptThread*))&Handler_627F60, node,
			(Scriptbaked*)GlobalScriptsArray[42]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x11E (@0x629200,
	//  objdump): install the Handler_627F60/Handler_627FB0
	//  pair in phase -1 (@0x48CDF0) against
	//  GlobalScriptsArray[42] on the current node, then tail
	//  DecreaseStateMessageCount.
	static void State_629200(ScriptThread* thread, void* args)
	{
		(void)args;
		thread->StoreMethodInformation(&Handler_627F60, -1,
			(void (*)(ScriptThread*))&Handler_627FB0,
			ScriptThread::CurrentScriptNode,
			(Scriptbaked*)GlobalScriptsArray[42]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x246 (@0x629230,
	//  objdump): journal 5 on the current node, copy args+0x10
	//  into params+0x18, run Local_628050 with the score pair
	//  {args[0]} (CurrentScriptNode left as the current node),
	//  bail to Decrease when the thread gained a callstack ref,
	//  journal 0xDC on the Cache+0x3F0 node, read the world
	//  orient of the Cache+0x260 node's word, fire script 0xF6
	//  on the Cache+0x3F0 element indexed by
	//  (params+0x14 + 0x16) * elemSize65 with the 7-word buffer
	//  {args[4], args[8], args[0xC], orient[0..3]}, then — when
	//  no callstack ref — journal 4, bump params+0x14, and when
	//  it passes 4 journal 4 again and wrap it to 0. Tail:
	//  DecreaseStateMessageCount.
	static void State_629230(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;

		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = argWords[0x10 / sizeof(uint32_t)];

		int scorePair[1] = { (int)argWords[0] };
		ScriptThread::CurrentScriptNode = node;
		Local_628050(thread, scorePair);

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const cache3F0Node = ParamNode(CacheScriptNode, 0x3F0))
			cache3F0Node->_86B4B0(0xDC);

		float orient[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		if (Node* const orientNode = ParamNode(CacheScriptNode, 0x260))
			orientNode->GetWorldOrient((int*)orient);

		DataType* const listType65 = (DataType*)GlobalScriptsArray[65];
		const int32_t elemSize65 = listType65
			? *(const int32_t*)((const char*)listType65 + 0x24) : 0;
		const int elemIndex = ((int)parameters[0x14 / sizeof(uint32_t)] + 0x16) * elemSize65;
		Node* const target = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
		                            ((int)parameters[0x14 / sizeof(uint32_t)] + 0x16),
		                            listType65);
		(void)elemIndex;

		uint32_t fireBuf[7] = { argWords[0x04 / sizeof(uint32_t)],
		                        argWords[0x08 / sizeof(uint32_t)],
		                        argWords[0x0C / sizeof(uint32_t)],
		                        *(const uint32_t*)&orient[0],
		                        *(const uint32_t*)&orient[1],
		                        *(const uint32_t*)&orient[2],
		                        *(const uint32_t*)&orient[3] };
		Trig86A340(target, 0xF6, fireBuf);

		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(4);
			uint32_t count = parameters[0x14 / sizeof(uint32_t)] + 1;
			parameters[0x14 / sizeof(uint32_t)] = count;
			if ((int32_t)count > 4)
			{
				node->_86B4B0(4);
				parameters[0x14 / sizeof(uint32_t)] = 0;
			}
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Combo_Score_Field_Ctrl", "Node", false, true);
		inst->AddMember(0x14c9, nullptr, 0);
		inst->AddMember(0x14ca, nullptr, 0);
		inst->AddMember(0x14cb, nullptr, 0);
		inst->AddMember(0x14cc, nullptr, 0);
		inst->AddMember(0x14cd, (char*)"0", 0);
		inst->AddMember(0x1099, nullptr, 0);
		inst->SetField60(&Handler_627EF0);
		inst->AddMethod(0x11e, &Handler_627F60, &State_629200);
		inst->AddMethod(0x13a, &Handler_627EF0, &State_6291C0);
		inst->AddMethod(0x246, &Handler_627FB0, &State_629230);
		inst->AddLocal(&Handler_627EF0, nullptr);
		inst->AddLocal(&Handler_627F60, nullptr);
		inst->AddLocal(&Handler_627FB0, tSTRING);
		inst->CalculateSize();
		return inst;
	};
};

Combo_Score_Field_Ctrl::Create();
