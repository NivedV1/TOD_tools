//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6A22B0, Handler_6A0710 @0x6A0710 (field_60; methods
//    0x13B/0x13D/0x341/0x344/0x347/0x461/0x4B7), Handler_6A0820
//    @0x6A0820 (0x11E), Handler_6A0BA0 @0x6A0BA0 (0x11F/0x22D/0x245/
//    0x4B9), Handler_6A0E20 @0x6A0E20 (0x247), Handler_6A1490
//    @0x6A1490 (0x4BA), State_6A0780 @0x6A0780 (0x4B7), State_6A07D0
//    @0x6A07D0 (0x344), State_6A0B40 @0x6A0B40 (0x461), State_6A0C60
//    @0x6A0C60 (0x11F), State_6A0CD0 @0x6A0CD0 (0x13B), State_6A0D20
//    @0x6A0D20 (0x341), State_6A0DB0 @0x6A0DB0 (0x11E), State_6A1160
//    @0x6A1160 (0x247), State_6A1370 @0x6A1370 (0x13D), State_6A1390
//    @0x6A1390 (0x347), State_6A13B0 @0x6A13B0 (0x22D), State_6A1420
//    @0x6A1420 (0x245), State_6A2120 @0x6A2120 (0x4BA), State_6A2270
//    @0x6A2270 (0x4B9), plus the unregistered helpers Helper_6A0870
//    (score text), Helper_6A0990 (TotalScore_TB setup) and
//    Helper_6A1230 (score-text refresh) in the same cluster.
//
//  Combo total-score bar: a HUD text box whose score counts down
//  (Handler_6A0E20) and is displayed as a "%i" string through the
//  parent's property-0xB3D node chain (Handler_6A1490's text
//  updates, Helper_6A0870). The method pairs are installed against
//  GlobalScriptsArray[317] (@0xA3BC98). Null guards are port-side
//  (native dereferences directly).
class HUD_combo_total_score_bar : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0,
	//  GetScriptEntityPropertyValue); out zeroed first.
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: direct-send journal (@0x869E60) with a negative
	//  synthetic script id (character_combat_ctrl SendScript_869E60
	//  copy), args passed through.
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: format an integer with the native "%i" formatter
	//  (@485E20, called as (fmt "%i" @0x9C10AC, tINTEGER @A3CEB8,
	//  value); HUD_combo_root FormatInt_485E20 copy). Returns an
	//  owned new char[] copy, paired with ReleaseFormatted_4014B0.
	static uint32_t FormatInt_485E20(int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release a FormatInt_485E20 owned string (native
	//  @4014B0 ReleaseMemory wrapper over @4778D0).
	static void ReleaseFormatted_4014B0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: native @0x62E110 flag helper (HUD_health_effects_bar
	//  copy): clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless Common params+0x88 is set.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (HUD_health_effects_bar
	//  copy): set the target node's Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) unless target is this node's
	//  params+0x84, params+0x88 is set, or target is null.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E180 pair-flag helper (animal_placeholder
	//  copy): when pair[0] is non-null, SetFlags((flags & 0xFFF) |
	//  pair[1]) on that node.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (camera_sound_ctrl
	//  copy): when pair[0] is non-null, SetFlags((flags & ~mask) &
	//  0xFFF) on that node, mask = pair[1].
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: frame-wait tail: wait on Scene::TotalFrames + 1
	//  (@A3DCE4) when scene-time synced, else
	//  Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: element word of a list handle for type `type`:
	//  [[list+4]+4] + index*elemScale*4 (elemScale at type+0x24).
	//  Null chain links return 0 (port guard; native dereferences).
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || listHandle < 0x1000000 || !type)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		const int scale = *(const int*)((const char*)type + 0x24);
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
	}

	//  Purpose: score-text helper @0x6A0870 (cdecl (thread, &value);
	//  called by Handler_6A0E20/Handler_6A1490/State_6A1160/
	//  State_6A13B0/State_6A2120 with CurrentScriptNode = the bar
	//  node): poll property 1 on the params+0x04 node (@0x869E80)
	//  for the text box; when *value > 0 set its text to the "%i"
	//  formatting of the value (@0x485E20, freed via @0x4778D0),
	//  else set "" (@0x9B3356).
	static void Helper_6A0870(ScriptThread*, int* valuePtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !valuePtr)
			return;
		const int value = *valuePtr;
		int pollWord = 0;
		PollWord_869E80(ParamNode(node, 0x04), 1, &pollWord);
		Node* const textBox = (Node*)(uintptr_t)(uint32_t)pollWord;
		if (!textBox)
			return;
		if (value > 0)
		{
			const uint32_t formatted = FormatInt_485E20(value);
			((TextBox*)textBox)->SetText((const char*)(uintptr_t)formatted);
			ReleaseFormatted_4014B0(formatted);
		}
		else
		{
			((TextBox*)textBox)->SetText("");
		}
	}

	//  Purpose: TotalScore text-box setup helper @0x6A0990 (cdecl
	//  (thread, &outFlag); called by State_6A0CD0): journal 0xA,
	//  params+0x2C = 0.5f; journal 0xB, params+0x30 = 0.75f; resolve
	//  "TotalScore_TB" under the current node (journal 3) into
	//  params+0x10; bail on a saved callstack ref. Then size it
	//  {128, 16, 0, 0} (@0x8F3AA0), text-scale {0.5, 0.5, 0, 0}
	//  (@0x8FD200), position it at the Cache params+0x94/+0x98 point
	//  (@0x88D6C0), horizontal alignment 0 (@0x8FD340) and text
	//  colour {1,1,1,0} (@0x8FCFE0). Journal 5, journal 6, clear
	//  params+0x18/+0x1C, poll property 0xB3D on the parent node
	//  (@0x86A6A0), journal 0, store the word in params+0x04 and
	//  set *outFlag = 1.
	static void Helper_6A0990(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		node->_86B4B0(0xA);
		PF(0x2C) = 0.5f;
		node->_86B4B0(0xB);
		PF(0x30) = 0.75f;

		int findArgs[2] = {0, (int)(uintptr_t)"TotalScore_TB"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		Node* const textBox = ParamNode(node, 0x10);
		if (textBox)
		{
			((Sprite*)textBox)->SetSpriteSize(Vector4f(128.0f, 16.0f, 0.0f, 0.0f));
			const float scale[4] = {PF(0x2C), PF(0x2C), 0.0f, 0.0f};
			((TextBox*)textBox)->SetTextScale(scale);
			const float cache94 = CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[0x94 / sizeof(uint32_t)] : 0.0f;
			const float cache98 = CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;
			textBox->SetPos(Vector4f(cache94, cache98, 0.0f, 0.0f));
			((TextBox*)textBox)->SetHorizontalAlignment((eHorizontalAlign)0);
			((TextBox*)textBox)->SetTextColor(ColorRGB(1.0f, 1.0f, 1.0f, 0.0f));
		}

		node->_86B4B0(5);
		node->_86B4B0(6);
		params[0x18 / sizeof(uint32_t)] = 0;
		params[0x1C / sizeof(uint32_t)] = 0;

		uint32_t word = 0;
		PollWord_86A6A0(node->m_Parent, 0xB3D, word);
		node->_86B4B0(0);
		params[0x04 / sizeof(uint32_t)] = word;
		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: score-text refresh helper @0x6A1230 (cdecl
	//  (thread, 0); called by State_6A1370/State_6A1390/
	//  State_6A13B0, Handler_6A1490 and State_6A2120): read the
	//  index at the Cache params+0x25C node's params+0x38; when it
	//  is -1, or the GlobalScriptsArray[290] (@0xA3BC2C) list
	//  element at that index (list at the 0x25C node's params+0x1C)
	//  has word +8 == 2, fire script 0x260 on the Cache params+0x264
	//  node's params+0x44 node with {1, 0} (@0x86A340). Otherwise
	//  journal 4 on the current node, set the params+0x10 text box
	//  to the "%i" formatting of the Cache params+0x268 node's
	//  params+0x40 word (or "" when zero, freed via @0x4778D0), and
	//  fire script 0x460 on the Cache params+0x264 node's
	//  params+0x40 node with
	//  {params+0x10 word, 0, 0.05f, params+0x2C, params+0x30}.
	static void Helper_6A1230(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
		const int index = cache25C && cache25C->m_Parameters
			? (int)cache25C->m_Parameters[0x38 / sizeof(uint32_t)] : -1;

		bool tailB = (index == -1);
		if (!tailB && cache25C && cache25C->m_Parameters)
		{
			const uint32_t listWord = cache25C->m_Parameters[0x1C / sizeof(uint32_t)];
			const uint32_t elem = ListElemWord(listWord,
				(DataType*)GlobalScriptsArray[290], index);
			if (elem && *(const int*)(uintptr_t)(elem + 8) == 2)
				tailB = true;
		}

		if (tailB)
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x44);
			uint32_t buf[2] = {1, 0};
			if (target)
				target->TriggerGlobalScript(0x260, buf);
			return;
		}

		node->_86B4B0(4);

		Node* const textBox = ParamNode(node, 0x10);
		const uint32_t scoreWord = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x40);
		if (textBox)
		{
			if (scoreWord != 0)
			{
				const uint32_t formatted = FormatInt_485E20((int)scoreWord);
				((TextBox*)textBox)->SetText((const char*)(uintptr_t)formatted);
				ReleaseFormatted_4014B0(formatted);
			}
			else
			{
				((TextBox*)textBox)->SetText("");
			}
		}

		Node* const target460 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x40);
		uint32_t buf[5];
		buf[0] = ParamWord(node, 0x10);
		buf[1] = 0;
		*(float*)&buf[2] = 0.05f;
		buf[3] = params[0x2C / sizeof(uint32_t)];
		buf[4] = params[0x30 / sizeof(uint32_t)];
		if (target460)
			target460->TriggerGlobalScript(0x460, buf);
	}

	//  Purpose: park handler @0x6A0710 (field_60; thread handler for
	//  methods 0x13B/0x13D/0x341/0x344/0x347/0x461/0x4B7): state 0
	//  falls into the park epilogue, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns), any other state releases.
	//  Epilogue: state = 1, Sleeping set / SleepRealTime cleared,
	//  scene time read, sleep until -1.
	static void Handler_6A0710(ScriptThread* thread)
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

	//  Purpose: sleep handler @0x6A0820 (thread handler of method
	//  0x11E): state 0 sets state 1 and SetSleepTime(-1.0f, false);
	//  states 1/2 gate PopFromStackAndSetCurrent(2) when a saved
	//  callstack ref exists (1 returns, anything else releases via
	//  PopFromCallstack); any other state releases.
	static void Handler_6A0820(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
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

	//  Purpose: thread handler @0x6A0BA0 (methods 0x11F/0x22D/0x245/
	//  0x4B9; jump table @0x6A0C44, states 0..3): state 0 runs
	//  Helper_62E110 on params+0x10 through the @0x48F360 trampoline
	//  under CommonScriptNode, gates pop(1), then sets state 2 and
	//  SetSleepTime(-1.0f, false). State 1 gates pop(1) into the
	//  same sleep tail; states 2/3 gate pop(3) into it (-1 and all
	//  other non-1 results fall through to the sleep tail except
	//  -1, which releases). Any other state releases via
	//  PopFromCallstack. No stack-size adjustment.
	static void Handler_6A0BA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto sleepTail = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			{
				ScriptThread::CurrentScriptNode = node;
				int slot = (int)params[0x10 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
			}
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			sleepTail();
			return;

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			sleepTail();
			return;

		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			sleepTail();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: score countdown thread handler @0x6A0E20 (thread
	//  handler of method 0x247; jump table @0x6A112C, states 0..9):
	//  state 0 adjusts by 1 local, journals 7, seeds
	//  params+0x20 = params+0x1C * 0.01f (journal 5), sets
	//  params+0x18 = 1 and fires script 0x4B8 on the params+0x04
	//  node, then gates pop(1) into the common body. Common:
	//  when params+0x1C <= 0 the score is done -- journal 6, clear
	//  params+0x1C, Helper_6A0870 with 0 (blank text), gate pop(6),
	//  journal 5, clear params+0x18, fire 0x48D on params+0x04,
	//  gate pop(7), fire 0x248 on params+0x24, gate pop(8),
	//  install the Handler_6A0E20 -> Handler_6A0BA0 pair in phase
	//  -1 against GlobalScriptsArray[317], gate pop(9) into the
	//  release (stack size -1, PopFromCallstack). When
	//  params+0x1C > 0: local 0 = params+0x1C, Helper_6A0870 with
	//  it, gate pop(2), journal 7, params+0x20 -= params+0x28 *
	//  Scene::TimePassed (@A3DCC4), params+0x1C = (int)(params+0x20
	//  * 100) (journal 6); when (int)(old*0.002) - (int)(new*0.002)
	//  > 0, direct-send -19 {126, -1.0f} to the Cache params+0x254
	//  node's params+0x3C node (gate pop(3)); then state 4 and a
	//  one-frame wait. States 1 (gate 1), 4/5 (gate 5) enter the
	//  common body; state 2 gates pop(2) into the timer update;
	//  state 3 gates pop(3) into the frame wait; states 6/7/8 gate
	//  pop(6/7/8) into the tail segments; state 9 gates pop(9).
	static void Handler_6A0E20(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		auto release = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			{
				const int score = (int)params[0x1C / sizeof(uint32_t)];
				node->_86B4B0(7);
				node->_86B4B0(5);
				PF(0x20) = (float)score * 0.01f;
				params[0x18 / sizeof(uint32_t)] = 1;
				if (Node* const target = ParamNode(node, 0x04))
					target->TriggerGlobalScript(0x4B8, nullptr);
			}
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 1:
		case 4:
		case 5:
			{
				const int gateWords = (thread->GetCurrentStackElement()->m_Current == 1) ? 1 : 5;
				const int r = gate(gateWords);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto timer_update;

		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto frame_wait;

		case 6:
			{
				const int r = gate(6);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto tail_48d;

		case 7:
			{
				const int r = gate(7);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto tail_248;

		case 8:
			{
				const int r = gate(8);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto tail_install;

		case 9:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(9);
				if (result == 1)
					return;
			}
			release();
			return;

		default:
			release();
			return;
		}

		//  Common body (states 0/1/4/5 fallthrough).
		if ((int)params[0x1C / sizeof(uint32_t)] > 0)
		{
			local(0) = (int)params[0x1C / sizeof(uint32_t)];
			int buf[2] = {local(0), 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_6A0870(thread, buf);
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		}
		else
		{
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = 0;
			int buf[2] = {0, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_6A0870(thread, buf);
			{
				const int r = gate(6);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		}
		if ((int)params[0x1C / sizeof(uint32_t)] <= 0)
		{
		tail_48d:
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] = 0;
			if (Node* const target = ParamNode(node, 0x04))
				target->TriggerGlobalScript(0x48D, nullptr);
			{
				const int r = gate(7);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		tail_248:
			if (Node* const target = ParamNode(node, 0x24))
				target->TriggerGlobalScript(0x248, nullptr);
			{
				const int r = gate(8);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		tail_install:
			thread->StoreMethodInformation(&Handler_6A0E20, -1, &Handler_6A0BA0,
			                               node, (Scriptbaked*)GlobalScriptsArray[317]);
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(9);
				if (result == 1)
					return;
			}
			release();
			return;
		}

	timer_update:
		node->_86B4B0(7);
		{
			float value = PF(0x20) - PF(0x28) * Scene::TimePassed;
			PF(0x20) = value;
			value = value * 100.0f;
			node->_86B4B0(6);
			const int newScore = (int)value;
			params[0x1C / sizeof(uint32_t)] = (uint32_t)newScore;
			const int oldScaled = (int)((float)local(0) * 0.002f);
			const int newScaled = (int)((float)newScore * 0.002f);
			if (oldScaled - newScaled > 0)
			{
				uint32_t sendBuf[2] = {0x7E, 0xBF800000u};
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
				                  -19, sendBuf);
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		}

	frame_wait:
		thread->GetCurrentStackElement()->m_Current = 4;
		FrameWaitTail(thread);
	}

	//  Purpose: score display thread handler @0x6A1490 (thread
	//  handler of method 0x4BA; jump table @0x6A20D8, states 0..14;
	//  13 locals): state 0 resolves the parent's property-0xB3D
	//  chain into local 0 (property 2), local 1 (property 1) and
	//  local 3 (property 8), AddScriptProperty(8, 0) on it, seeds
	//  local 2 = 0.05f, local 4 = 3.0f and locals 7..9 = local 1's
	//  position, then state 1 and a frame wait. States 1/2 gate
	//  pop(2) into the common body: direct-send -19 {122, -1} to
	//  the Cache params+0x254 node's params+0x3C node. State 3
	//  gates pop(3) to local 10 = 0, local 11 = 0.04f, local 12 =
	//  0.7f; when the parent chain's property 7 is > 0, local 11 =
	//  min(0.25/property7, 0.07f) (gate pop(6) for states 5/6).
	//  When property 7 <= 0: state 7, SetSleepTime(0.2f, false).
	//  Otherwise local 10 += Scene::RealTimePassed (@A3DCC0); below
	//  0.2f state 5 and a frame wait. On expiry: direct-send -25
	//  {123, local 12} to the same node (gate pop(4) for state 4),
	//  local 12 += local 11 (clamped to 1.9), local 10 = 0, then
	//  decrement property 7 (AddScriptProperty) and rewrite both
	//  text boxes from properties 7/8 (local 0 gets prop 7, local 1
	//  gets prop 8 + local 3), state 5 and a frame wait. States
	//  7/8 gate pop(8) into: direct-send -19 {124, -1}; state 9
	//  gates pop(9); compute local 5 = (local1.y - params10.y) *
	//  local 4 and local 6 = (local1.x - params10.x) * local 4;
	//  states 10/11 gate pop(11). When local1.y <= params10.y:
	//  Helper_6A0870 with 0, gate pop(12), SetPos(local 1) to
	//  locals 7..9, Helper_6A1230, gate pop(13), journal 1, clear
	//  params+0x08, install the Handler_6A1490 -> Handler_6A0BA0
	//  pair in phase -1 against GlobalScriptsArray[317], gate
	//  pop(14) into the release (stack size -= 13, Pop). When
	//  local1.y > params10.y: move local 1 toward the anchor --
	//  y -= local 5 * RealTimePassed, then x -= local 6 *
	//  RealTimePassed (fresh GetPos each step), fade its property
	//  0x28 by local 4 * RealTimePassed * 0.5 clamped to [0,1]
	//  (@0x86A6C0), state 10 and a frame wait.
	static void Handler_6A1490(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto localF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		auto release = [&]()
		{
			for (int i = 0; i < 13; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto frameWait = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = state;
			FrameWaitTail(thread);
		};
		//  Parent property-0xB3D chain node (native re-polls it at
		//  every use; the value is stable within one handler pass).
		auto parentChain = [&]() -> Node*
		{
			uint32_t word = 0;
			PollWord_86A6A0(node->m_Parent, 0xB3D, word);
			return (Node*)(uintptr_t)word;
		};
		auto pollProp = [&](int propertyId) -> int
		{
			int out = 0;
			PollWord_869E80(parentChain(), propertyId, &out);
			return out;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(13);
			{
				int t = 0;
				PollWord_869E80(parentChain(), 2, &t);
				local(0) = t;
				PollWord_869E80(parentChain(), 1, &t);
				local(1) = t;
				PollWord_869E80(parentChain(), 8, &t);
				local(3) = t;
				{
					Node* const chain = parentChain();
					const uint32_t zero = 0;
					if (chain && chain->m_ScriptEntity && chain->m_ScriptEntity->Script)
						chain->AddScriptProperty(8, &zero);
				}
				localF(2) = 0.05f;
				Vector4f pos;
				if (Node* const l1 = (Node*)(uintptr_t)(uint32_t)local(1))
					l1->GetPos(pos);
				localF(7) = pos.x;
				localF(8) = pos.y;
				localF(9) = pos.z;
				localF(4) = 3.0f;
			}
			frameWait(1);
			return;

		case 1:
		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto send_7a;

		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto after_send_gate;

		case 4:
			{
				const int r = gate(4);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto scale_step;

		case 5:
		case 6:
			{
				const int r = gate(6);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto prop7_check;

		case 7:
		case 8:
			{
				const int r = gate(8);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto send_7c;

		case 9:
			{
				const int r = gate(9);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto compute_deltas;

		case 10:
		case 11:
			{
				const int r = gate(11);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto compare_y;

		case 12:
			{
				const int r = gate(12);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto restore_pos;

		case 13:
			{
				const int r = gate(13);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto finish_install;

		case 14:
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(14);
				if (result == 1)
					return;
			}
			release();
			return;

		default:
			release();
			return;
		}

	send_7a:
		{
			uint32_t sendBuf[2] = {0x7A, 0xBF800000u};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                  -19, sendBuf);
		}
		{
			const int r = gate(3);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	after_send_gate:
		localF(10) = 0.0f;
		localF(11) = 0.04f;
		localF(12) = 0.7f;
		if (pollProp(7) > 0)
		{
			const int v7 = pollProp(7);
			float rate = (v7 != 0) ? 0.25f / (float)v7 : 0.07f;
			if (rate > 0.07f)
				rate = 0.07f;
			localF(11) = rate;
			const int r = gate(6);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	prop7_check:
		if (pollProp(7) <= 0)
		{
			thread->GetCurrentStackElement()->m_Current = 7;
			thread->SetSleepTime(0.2f, false);
			return;
		}
		localF(10) = localF(10) + Scene::RealTimePassed;
		if (localF(10) < 0.2f)
		{
			frameWait(5);
			return;
		}
		{
			uint32_t sendBuf[2] = {0x7B, *(const uint32_t*)&localF(12)};
			//  Native builds {123, local12-as-float}; copy the bits
			//  through a named temp (localF(12) reference is taken
			//  before the call, as in native).
			const float scale = localF(12);
			sendBuf[1] = *(const uint32_t*)&scale;
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                  -25, sendBuf);
		}
		{
			const int r = gate(4);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	scale_step:
		localF(12) = localF(12) + localF(11);
		if (localF(12) > 1.9f)
			localF(12) = 1.9f;
		localF(10) = 0.0f;
		{
			Node* const chain1 = parentChain();
			Node* const chain2 = parentChain();
			int v7 = 0;
			PollWord_869E80(chain1, 7, &v7);
			const int decremented = v7 - 1;
			if (chain2 && chain2->m_ScriptEntity && chain2->m_ScriptEntity->Script)
				chain2->AddScriptProperty(7, (const uint32_t*)&decremented);

			const int text7 = pollProp(7);
			if (Node* const l0 = (Node*)(uintptr_t)(uint32_t)local(0))
			{
				const uint32_t formatted = FormatInt_485E20(text7);
				((TextBox*)l0)->SetText((const char*)(uintptr_t)formatted);
				ReleaseFormatted_4014B0(formatted);
			}

			Node* const chain3 = parentChain();
			Node* const chain4 = parentChain();
			int v8 = 0;
			PollWord_869E80(chain3, 8, &v8);
			const int sum = local(3) + v8;
			if (chain4 && chain4->m_ScriptEntity && chain4->m_ScriptEntity->Script)
				chain4->AddScriptProperty(8, (const uint32_t*)&sum);

			const int text8 = pollProp(8);
			if (Node* const l1 = (Node*)(uintptr_t)(uint32_t)local(1))
			{
				const uint32_t formatted = FormatInt_485E20(text8);
				((TextBox*)l1)->SetText((const char*)(uintptr_t)formatted);
				ReleaseFormatted_4014B0(formatted);
			}
		}
		frameWait(5);
		return;

	send_7c:
		{
			uint32_t sendBuf[2] = {0x7C, 0xBF800000u};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                  -19, sendBuf);
		}
		{
			const int r = gate(9);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	compute_deltas:
		{
			Vector4f posA, posB, posC, posD;
			Node* const l1 = (Node*)(uintptr_t)(uint32_t)local(1);
			Node* const anchor = ParamNode(node, 0x10);
			if (l1)
				l1->GetPos(posA);
			if (anchor)
				anchor->GetPos(posB);
			localF(5) = (posA.y - posB.y) * localF(4);
			if (l1)
				l1->GetPos(posC);
			if (anchor)
				anchor->GetPos(posD);
			localF(6) = (posC.x - posD.x) * localF(4);
		}
		{
			const int r = gate(11);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	compare_y:
		{
			Vector4f posE, posF;
			Node* const l1 = (Node*)(uintptr_t)(uint32_t)local(1);
			Node* const anchor = ParamNode(node, 0x10);
			if (l1)
				l1->GetPos(posE);
			if (anchor)
				anchor->GetPos(posF);
			if (posE.y > posF.y)
				goto moving;
		}

		{
			int buf[2] = {0, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_6A0870(thread, buf);
		}
		{
			const int r = gate(12);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	restore_pos:
		if (Node* const l1 = (Node*)(uintptr_t)(uint32_t)local(1))
			l1->SetPos(Vector4f(localF(7), localF(8), localF(9), 0.0f));
		ScriptThread::CurrentScriptNode = node;
		Helper_6A1230(thread, 0);
		{
			const int r = gate(13);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	finish_install:
		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_6A1490, -1, &Handler_6A0BA0,
		                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		if (!thread->HasCallStackRef())
		{
			release();
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(14);
			if (result == 1)
				return;
		}
		release();
		return;

	moving:
		{
			Node* const l1 = (Node*)(uintptr_t)(uint32_t)local(1);
			Vector4f posG, posH, posI, posJ;
			if (l1)
				l1->GetPos(posG);
			if (l1)
				l1->GetPos(posH);
			const float newY = posH.y - localF(5) * Scene::RealTimePassed;
			if (l1)
				l1->SetPos(Vector4f(posG.x, newY, posG.z, 0.0f));
			if (l1)
				l1->GetPos(posI);
			if (l1)
				l1->GetPos(posJ);
			const float newX = posJ.x - localF(6) * Scene::RealTimePassed;
			if (l1)
				l1->SetPos(Vector4f(newX, posI.y, posI.z, 0.0f));

			uint32_t propBits = 0;
			PollWord_86A6A0(l1, 0x28, propBits);
			float v = *(const float*)&propBits;
			v = v - localF(4) * Scene::RealTimePassed * 0.5f;
			if (v > 1.0f)
				v = 1.0f;
			else if (v < 0.0f)
				v = 0.0f;
			if (l1)
				l1->CallPropertySetter(0x28, &v);
		}
		frameWait(10);
	}

	//  Purpose: paired state for method 0x4B7 (@0x6A0780, objdump):
	//  pair {params+0x10, 4} through Helper_62E180 under
	//  CommonScriptNode (@0x48F360-free direct call; CurrentScriptNode
	//  left as Common, as native). Decrease tail.
	static void State_6A0780(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = {ParamWord(node, 0x10), 4};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x344 (@0x6A07D0, objdump):
	//  pair {params+0x10, 4} through Helper_62E1B0 under
	//  CommonScriptNode (CurrentScriptNode left as Common, as
	//  native). Decrease tail.
	static void State_6A07D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = {ParamWord(node, 0x10), 4};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E1B0(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6A0B40, objdump):
	//  position the params+0x10 node at
	//  {Cache params+0x94, Cache params+0x98, 0, 0} (@0x88D6C0).
	//  Decrease tail.
	static void State_6A0B40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			const float cx = CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[0x94 / sizeof(uint32_t)] : 0.0f;
			const float cy = CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;
			if (Node* const target = ParamNode(node, 0x10))
				target->SetPos(Vector4f(cx, cy, 0.0f, 0.0f));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x6A0C60, objdump):
	//  run Helper_62E140 on params+0x10 through the @0x48F360
	//  trampoline under CommonScriptNode; when no saved callstack
	//  ref remains, install the Handler_6A0BA0 -> Handler_6A0820
	//  pair in phase -1 against GlobalScriptsArray[317].
	//  Decrease tail.
	static void State_6A0C60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int slot = (int)ParamWord(node, 0x10);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6A0BA0, -1, &Handler_6A0820,
			                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x6A0CD0, objdump):
	//  run Helper_6A0990(thread, &out); when out is set, install
	//  the Handler_6A0710 -> Handler_6A0BA0 pair in phase 0 against
	//  GlobalScriptsArray[317] (@0x48CE10). Decrease tail.
	static void State_6A0CD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6A0990(thread, &out);
		if (out != 0)
			thread->StoreMethodInformation(&Handler_6A0710, 0, &Handler_6A0BA0,
			                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x341 (@0x6A0D20, objdump):
	//  poll property 1 on the Cache params+0x264 node's
	//  params+0x0C node (@0x869E80), then property 3 on the result,
	//  and clear its text ("" @0x8FD8F0). When params+0x18 is set,
	//  journal 5, clear it and install the Handler_6A0710 ->
	//  Handler_6A0BA0 pair in phase 0 against
	//  GlobalScriptsArray[317]. Decrease tail.
	static void State_6A0D20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const first = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C);
		int word1 = 0;
		PollWord_869E80(first, 1, &word1);
		int word3 = 0;
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)word1, 3, &word3);
		if (Node* const textBox = (Node*)(uintptr_t)(uint32_t)word3)
			((TextBox*)textBox)->SetText("");

		if (node && node->m_Parameters &&
		    node->m_Parameters[0x18 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(5);
			node->m_Parameters[0x18 / sizeof(uint32_t)] = 0;
			thread->StoreMethodInformation(&Handler_6A0710, 0, &Handler_6A0BA0,
			                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x6A0DB0, objdump):
	//  run Helper_62E110 on params+0x10 through the @0x48F360
	//  trampoline under CommonScriptNode; when no saved callstack
	//  ref remains, install the Handler_6A0820 -> Handler_6A0BA0
	//  pair in phase -1 against GlobalScriptsArray[317].
	//  Decrease tail.
	static void State_6A0DB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int slot = (int)ParamWord(node, 0x10);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6A0820, -1, &Handler_6A0BA0,
			                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x247 (@0x6A1160, objdump):
	//  when args[0] == 0, fire script 0x127 (@0x86A340) on the
	//  Cache params+0x268 node's params+0x20 node with
	//  {params+0x1C} (bail to the Decrease tail on a saved
	//  callstack ref). Then journal 6, clear params+0x1C,
	//  Helper_6A0870 with 0 under the current node (bail on ref),
	//  journal 5, clear params+0x18, fire 0x48D on the params+0x04
	//  node (bail on ref), and install the Handler_6A0E20 ->
	//  Handler_6A0BA0 pair in phase -1 against
	//  GlobalScriptsArray[317]. Decrease tail.
	static void State_6A1160(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;

		if (argWords[0] == 0)
		{
			const int score = (int)params[0x1C / sizeof(uint32_t)];
			int buf[1] = {score};
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20))
				target->TriggerGlobalScript(0x127, buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 0;
		int buf[2] = {0, 0};
		ScriptThread::CurrentScriptNode = node;
		Helper_6A0870(thread, buf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = 0;
		if (Node* const target = ParamNode(node, 0x04))
			target->TriggerGlobalScript(0x48D, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_6A0E20, -1, &Handler_6A0BA0,
		                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x6A1370, objdump):
	//  run Helper_6A1230(thread, 0); Decrease tail.
	static void State_6A1370(ScriptThread* thread, void*)
	{
		Helper_6A1230(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x347 (@0x6A1390, objdump):
	//  byte-identical twin of State_6A1370: Helper_6A1230(thread, 0);
	//  Decrease tail.
	static void State_6A1390(ScriptThread* thread, void*)
	{
		Helper_6A1230(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x22D (@0x6A13B0, objdump):
	//  when the Cache params+0x268 node's params+0x10 word is zero,
	//  Helper_6A0870 with 0 under the current node (bail to the
	//  Decrease tail on a saved callstack ref); then
	//  Helper_6A1230(thread, 0) under the current node. Decrease
	//  tail.
	static void State_6A13B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t word = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x10);
		if (word == 0)
		{
			int buf[2] = {0, 0};
			Helper_6A0870(thread, buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6A1230(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x245 (@0x6A1420, objdump):
	//  journal 8, params+0x24 = args[1]; journal 6, params+0x1C =
	//  args[0]; journal 9, params+0x28 = args[2]; then install the
	//  Handler_6A0BA0 -> Handler_6A0E20 pair in phase -1 against
	//  GlobalScriptsArray[317]. Decrease tail.
	static void State_6A1420(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;

		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = argWords[1];
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = argWords[2];

		thread->StoreMethodInformation(&Handler_6A0BA0, -1, &Handler_6A0E20,
		                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4BA (@0x6A2120, objdump):
	//  direct-send -19 {55, -1.0f} to the Cache params+0x254 node's
	//  params+0x3C node (@0x869E60). Bail to the Decrease tail on a
	//  saved callstack ref. Helper_6A0870 with 0 (bail on ref).
	//  SetPos on the Handler_6A1490 local-1 node to locals 7..9
	//  (at CurrentLocalOffset), CallPropertySetter(0x28, 1.0f) on
	//  it (@0x86A6C0), Helper_6A1230(thread, 0) (bail on ref).
	//  Journal 1, clear params+0x08, install the Handler_6A1490 ->
	//  Handler_6A0BA0 pair in phase -1 against
	//  GlobalScriptsArray[317]. Decrease tail.
	static void State_6A2120(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		{
			uint32_t sendBuf[2] = {0x37, 0xBF800000u};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                  -19, sendBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int buf[2] = {0, 0};
		ScriptThread::CurrentScriptNode = node;
		Helper_6A0870(thread, buf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const local1Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		Vector4f pos;
		pos.x = *(const float*)&thread->CurrentLocalSlot(7);
		pos.y = *(const float*)&thread->CurrentLocalSlot(8);
		pos.z = *(const float*)&thread->CurrentLocalSlot(9);
		pos.a = 0.0f;
		if (local1Node)
			local1Node->SetPos(pos);
		{
			const float one = 1.0f;
			if (local1Node)
				local1Node->CallPropertySetter(0x28, &one);
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_6A1230(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_6A1490, -1, &Handler_6A0BA0,
		                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4B9 (@0x6A2270, objdump):
	//  journal 1, params+0x08 = 1, install the Handler_6A0BA0 ->
	//  Handler_6A1490 pair in phase -1 against
	//  GlobalScriptsArray[317] (@0x48CDF0). Decrease tail.
	static void State_6A2270(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(1);
		if (node && node->m_Parameters)
			node->m_Parameters[0x08 / sizeof(uint32_t)] = 1;
		thread->StoreMethodInformation(&Handler_6A0BA0, -1, &Handler_6A1490,
		                               node, (Scriptbaked*)GlobalScriptsArray[317]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_combo_total_score_bar", "Node", false, true);
		inst->AddMember(0x108e, nullptr, 0);
		inst->AddMember(0x108f, nullptr, 0);
		inst->AddMember(0x1090, nullptr, 0);
		inst->AddMember(0xf44, nullptr, 0);
		inst->AddMember(0x1091, nullptr, 0);
		inst->AddMember(0x8af, nullptr, 0);
		inst->AddMember(0x1092, nullptr, 0);
		inst->AddMember(0x8b0, nullptr, 0);
		inst->AddMember(0x1093, nullptr, 0);
		inst->AddMember(0x1094, nullptr, 0);
		inst->AddMember(0xf42, nullptr, 0);
		inst->AddMember(0xf43, nullptr, 0);
		inst->SetField60(&Handler_6A0710);
		inst->AddMethod(0x11e, &Handler_6A0820, &State_6A0DB0);
		inst->AddMethod(0x11f, &Handler_6A0BA0, &State_6A0C60);
		inst->AddMethod(0x13b, &Handler_6A0710, &State_6A0CD0);
		inst->AddMethod(0x13d, &Handler_6A0710, &State_6A1370);
		inst->AddMethod(0x22d, &Handler_6A0BA0, &State_6A13B0);
		inst->AddMethod(0x245, &Handler_6A0BA0, &State_6A1420);
		inst->AddMethod(0x247, &Handler_6A0E20, &State_6A1160);
		inst->AddMethod(0x341, &Handler_6A0710, &State_6A0D20);
		inst->AddMethod(0x344, &Handler_6A0710, &State_6A07D0);
		inst->AddMethod(0x347, &Handler_6A0710, &State_6A1390);
		inst->AddMethod(0x461, &Handler_6A0710, &State_6A0B40);
		inst->AddMethod(0x4b7, &Handler_6A0710, &State_6A0780);
		inst->AddMethod(0x4b9, &Handler_6A0BA0, &State_6A2270);
		inst->AddMethod(0x4ba, &Handler_6A1490, &State_6A2120);
		inst->AddLocal(&Handler_6A0710, nullptr);
		inst->AddLocal(&Handler_6A0820, nullptr);
		inst->AddLocal(&Handler_6A0BA0, nullptr);
		inst->AddLocal(&Handler_6A1490, tEntity);
		inst->AddLocal(&Handler_6A1490, tEntity);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A1490, tINTEGER);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A1490, tVECTOR);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A1490, tNUMBER);
		inst->AddLocal(&Handler_6A0E20, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_combo_total_score_bar::Create();
