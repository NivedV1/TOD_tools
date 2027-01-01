//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6DF0F0, Handler_6DE350 @0x6DE350, Handler_6DE3C0 @0x6DE3C0,
//    Local_6DE430 @0x6DE430, State_6DE6E0 @0x6DE6E0,
//    Local_6DE700 @0x6DE700, State_6DE9D0 @0x6DE9D0,
//    Local_6DEA00 @0x6DEA00, State_6DF0A0 @0x6DF0A0.
//
//  HUD overall-score readout: resolves the OverallScore_TB / Caption TB /
//  Caption TB BG text boxes, stacks the caption under the score, and
//  prints the cached score value (Cache params+0x2B0) into the score box.
//  Ctor registers 5 members, 3 methods (0x13A initialise, 0x260 refresh
//  with an argument word, 0x461 relayout) and the two thread/local
//  handlers below. GlobalScriptsArray slot for this class is 141
//  (@0xA3B9D8 = 0xA3B7A4 + 4*141).
class HUD_overall_score : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: park tail shared by both thread handlers (native park
	//  blocks @0x6DE380/@0x6DE3F0): state 1, Sleeping set / SleepRealTime
	//  cleared, sleep deadline -1. The GetSceneTime read is unconditional:
	//  the guard tests bit 25 of the flag word after it has just been
	//  cleared by the preceding and, so it never skips (@0x48CD00).
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy, see
	//  HUD_mission/HUD_countdown): bail when Common params+0x88 is set
	//  or the target is null; else clear the Disable bit on the target
	//  (SetFlags(flags & 0xFFE)).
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail when
	//  the target equals CurrentScriptNode params+0x84, params+0x88 is
	//  set, or the target is null; else SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: format an integer with the native "%i" formatter
	//  (@0x485E20, called as (fmt "%i" @0x9C10AC, tINTEGER @0xA3CEB8,
	//  value)). Returns an owned new char[] copy, freed by the caller
	//  (native releases it with @0x4778D0 right after SetText).
	static char* FormatInt_485E20(const int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return copy;
	}

	//  Purpose: thread handler @0x6DE350 (field_60; handler for methods
	//  0x13A/0x461 and the nullptr local): state 0 parks, states 1/2
	//  gate PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases via PopFromCallstack @0x48E470, 1 returns,
	//  otherwise parks), any other state releases. No stack-size change.
	static void Handler_6DE350(ScriptThread* thread)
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

	//  Purpose: thread handler @0x6DE3C0 (handler for method 0x260 and
	//  the nullptr local): byte-identical shape to Handler_6DE350.
	static void Handler_6DE3C0(ScriptThread* thread)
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

	//  Purpose: unregistered layout helper @0x6DE430 (called by
	//  State_6DE6E0 with (thread, nullptr); native reads only
	//  CurrentScriptNode): place params+0x04 at {Cache params+0x94,
	//  Cache params+0x98, 0, 0}, params+0x08 directly below it at
	//  {pos.x, pos.y + spriteSize.y + 10.0f, pos.z, 0} (10.0f is
	//  @0x9B3BA8), then params+0x0C at the params+0x08 node's new
	//  position + {1, 1, 0} (1.0f is @0x9B33EC). Null guards port-side.
	static void Local_6DE430(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const first = ParamNode(node, 0x04);
		if (!first)
			return;
		const float cache94 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? *(const float*)&CacheScriptNode->m_Parameters[0x94 / sizeof(uint32_t)] : 0.0f;
		const float cache98 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;
		first->SetPos(Vector4f(cache94, cache98, 0.0f, 0.0f));

		Vector4f pos;
		first->GetPos(pos);
		Vector4f size;
		((Sprite*)first)->GetSpriteSize(size);

		Node* const second = ParamNode(node, 0x08);
		if (second)
			second->SetPos(Vector4f(pos.x, pos.y + size.y + 10.0f, pos.z, 0.0f));

		if (Node* const third = ParamNode(node, 0x0C))
		{
			Vector4f pos2;
			if (second)
				second->GetPos(pos2);
			third->SetPos(Vector4f(pos2.x + 1.0f, pos2.y + 1.0f, pos2.z, 0.0f));
		}
	}

	//  Purpose: state for method 0x461 (@0x6DE6E0): run the layout
	//  helper Local_6DE430 with a null second argument, then tail
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_6DE6E0(ScriptThread* thread, void*)
	{
		Local_6DE430(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered score-refresh helper @0x6DE700 (called by
	//  State_6DE9D0 with (thread, &slot) where slot initially holds
	//  *args): print Cache params+0x2B0's [0x24] integer ("%i") into
	//  params+0x04, or clear it when the value is <= 0. Then inspect
	//  the Cache params+0x25C node's [0x38] index: when it is -1, when
	//  Cache params+0x254 node's [0x38]+0x04 word is non-zero, or when
	//  the indexed GlobalScriptsArray[290] (@0xA3BC2C) list element
	//  (journaled with _86B4B0(4) on the +0x25C node first) has type
	//  word [0x08] == 2, take the poll branch: poll property 1 then 3
	//  down Cache params+0x264->[0x0C], disable-flag the result under
	//  CommonScriptNode (Helper_62E140), clear-flag params+0x04
	//  (Helper_62E110), and when this thread still has no saved
	//  callstack ref and *argWord != 0, TriggerGlobalScript(0x460)
	//  on Cache params+0x264->[0x40] with args
	//  {params+0x04 word, 0, 0.05f (@0x9B3BE8), params+0x10, params+0x14}.
	//  Otherwise take the disable branch: Helper_62E140 on
	//  params+0x04/+0x08/+0x0C (each gated), poll 1 then 3 down the
	//  same +0x264->[0x0C] chain, and Helper_62E110 on the result.
	//  Any set saved callstack ref exits immediately, as native.
	static void Local_6DE700(ScriptThread* thread, int* argWord)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !CacheScriptNode || !CacheScriptNode->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const cacheParams = CacheScriptNode->m_Parameters;

		Node* const scoreHolder = ParamNode(CacheScriptNode, 0x2B0);
		const int score = (scoreHolder && scoreHolder->m_Parameters)
			? (int)scoreHolder->m_Parameters[0x24 / sizeof(uint32_t)] : 0;
		if (Node* const scoreBox = ParamNode(node, 0x04))
		{
			if (score > 0)
			{
				char* const text = FormatInt_485E20(score);
				((TextBox*)scoreBox)->SetText(text);
				delete[] text;	//  native @0x4778D0 release
			}
			else
			{
				((TextBox*)scoreBox)->SetText("");
			}
		}

		Node* const listHolder = ParamNode(CacheScriptNode, 0x25C);
		const int listIndex = (listHolder && listHolder->m_Parameters)
			? (int)listHolder->m_Parameters[0x38 / sizeof(uint32_t)] : -1;

		bool takePollBranch = (listIndex == -1);
		if (!takePollBranch)
		{
			Node* const gateHolder = ParamNode(CacheScriptNode, 0x254);
			Node* const gateNode = (gateHolder && gateHolder->m_Parameters)
				? ParamNode((Node*)(uintptr_t)gateHolder->m_Parameters[0x38 / sizeof(uint32_t)], 0x00)
				: nullptr;
			//  Native reads [gateParams+0x04] of the node reached via
			//  Cache params+0x254 -> params[0x38]; zero means "no gate".
			const uint32_t gateWord = (gateHolder && gateHolder->m_Parameters)
				? ((Node*)(uintptr_t)gateHolder->m_Parameters[0x38 / sizeof(uint32_t)] &&
				   ((Node*)(uintptr_t)gateHolder->m_Parameters[0x38 / sizeof(uint32_t)])->m_Parameters)
					? ((Node*)(uintptr_t)gateHolder->m_Parameters[0x38 / sizeof(uint32_t)])->m_Parameters[0x04 / sizeof(uint32_t)]
					: 0
				: 0;
			(void)gateNode;
			if (gateWord != 0)
			{
				takePollBranch = true;
			}
			else
			{
				//  Journal 4 on the +0x25C node, then test the indexed
				//  GlobalScriptsArray[290] element's type word.
				listHolder->_86B4B0(4);
				const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[290];
				const uint32_t* const listWords = (listHolder->m_Parameters)
					? (const uint32_t*)(uintptr_t)listHolder->m_Parameters[0x1C / sizeof(uint32_t)] : nullptr;
				uint32_t elementType = 0;
				if (listObject && listWords)
				{
					const uint32_t* const row = (const uint32_t*)(uintptr_t)listWords[0x04 / sizeof(uint32_t)];
					const uint32_t index = listObject[0x24 / sizeof(uint32_t)] * (uint32_t)listIndex;
					const uint32_t element = row ? row[index] : 0;
					elementType = element ? *(const uint32_t*)((const char*)(uintptr_t)element + 0x08) : 0;
				}
				if (elementType == 2)
					takePollBranch = true;
			}
		}

		if (takePollBranch)
		{
			Node* const chainNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C);
			uint32_t pollWordA = 0;
			PollWord_869E80(chainNode, 1, pollWordA);
			uint32_t pollWordB = 0;
			PollWord_869E80((Node*)(uintptr_t)pollWordA, 3, pollWordB);

			int word = (int)pollWordB;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
			if (thread->HasCallStackRef())
				return;

			word = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
			if (thread->HasCallStackRef())
				return;

			if (!argWord || *argWord == 0)
				return;

			uint32_t args[5] = {
				parameters[0x04 / sizeof(uint32_t)], 0, f2b(0.05f),
				parameters[0x10 / sizeof(uint32_t)], parameters[0x14 / sizeof(uint32_t)] };
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x40))
				target->TriggerGlobalScript(0x460, args);
			return;
		}

		//  Disable branch (native @0x6DE8F0).
		{
			int word = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
			if (thread->HasCallStackRef())
				return;
		}
		{
			int word = (int)parameters[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
			if (thread->HasCallStackRef())
				return;
		}
		{
			int word = (int)parameters[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
			if (thread->HasCallStackRef())
				return;
		}
		{
			Node* const chainNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C);
			uint32_t pollWordA = 0;
			PollWord_869E80(chainNode, 1, pollWordA);
			uint32_t pollWordB = 0;
			PollWord_869E80((Node*)(uintptr_t)pollWordA, 3, pollWordB);
			int word = (int)pollWordB;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
		}
	}

	//  Purpose: bit-cast helper for the float argument words above.
	static uint32_t f2b(const float value)
	{
		return *(const uint32_t*)&value;
	}

	//  Purpose: state for method 0x260 (@0x6DE9D0): copy *args into a
	//  stack word slot and run Local_6DE700(thread, &slot) (the slot
	//  is read by the helper but discarded here), then tail
	//  DecreaseStateMessageCount.
	static void State_6DE9D0(ScriptThread* thread, void* args)
	{
		int slot = args ? *(const int*)args : 0;
		Local_6DE700(thread, &slot);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered initialise helper @0x6DEA00 (called by
	//  State_6DF0A0 with (thread, &out)): store the 0.5f/0.75f text
	//  scales (params+0x10/+0x14), resolve OverallScore_TB (journal 0),
	//  Caption TB (journal 1) and Caption TB BG (journal 2) under the
	//  current node, size the score box {128,16,0,0}, set its text
	//  scale to {0.5,0.5,0,0}, place it at {Cache+0x94, Cache+0x98},
	//  left-align it, tint it with the Common params+0x1EC colour and
	//  clear its text; TriggerScript(0x48, 0xD3, &Cache params+0x2D4
	//  word) on the caption, poll property 0x42 on Cache
	//  params+0x390 into its text slot@60FA50, copy the score box size
	//  onto the caption and stack it below ({x, y+size.y+10, z});
	//  left-align the caption, copy the score text colour onto it,
	//  set its text scale {0.66,0.66,1,0} (@0x9BF294), repeat the
	//  TriggerScript on the BG box, give the BG the caption's size
	//  and position, copy the caption's horizontal alignment and
	//  zero colour onto the BG, copy its text scale, then set
	//  *out = 1. A set thread callstack ref exits at each gate
	//  without setting *out, exactly as native. Null guards port-side.
	static void Local_6DEA00(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		node->_86B4B0(3);
		*(float*)&parameters[0x10 / sizeof(uint32_t)] = 0.5f;
		node->_86B4B0(4);
		*(float*)&parameters[0x14 / sizeof(uint32_t)] = 0.75f;

		{
			int findArgs[2] = {0, (int)(uintptr_t)"OverallScore_TB"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(0);
			parameters[0x04 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}
		{
			int findArgs[2] = {0, (int)(uintptr_t)"Caption TB"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(1);
			parameters[0x08 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}
		{
			int findArgs[2] = {0, (int)(uintptr_t)"Caption TB BG"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		TextBox* const scoreBox = (TextBox*)ParamNode(node, 0x04);
		TextBox* const captionBox = (TextBox*)ParamNode(node, 0x08);
		TextBox* const bgBox = (TextBox*)ParamNode(node, 0x0C);
		if (!scoreBox)
			return;

		((Sprite*)scoreBox)->SetSpriteSize(Vector4f(128.0f, 16.0f, 0.0f, 0.0f));
		{
			const float scale = *(const float*)&parameters[0x10 / sizeof(uint32_t)];
			const float textScale[4] = {scale, scale, 0.0f, 0.0f};
			scoreBox->SetTextScale(textScale);
		}
		{
			const float cache94 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? *(const float*)&CacheScriptNode->m_Parameters[0x94 / sizeof(uint32_t)] : 0.0f;
			const float cache98 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;
			scoreBox->SetPos(Vector4f(cache94, cache98, 0.0f, 0.0f));
		}
		scoreBox->SetHorizontalAlignment((eHorizontalAlign)0);
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			const float* const colour = (const float*)&CommonScriptNode->m_Parameters[0x1EC / sizeof(uint32_t)];
			scoreBox->SetTextColor(ColorRGB(colour[0], colour[1], colour[2], 0.0f));
		}
		scoreBox->SetText("");

		uint32_t cache2D4 = 0;
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
			cache2D4 = CacheScriptNode->m_Parameters[0x2D4 / sizeof(uint32_t)];
		if (captionBox)
			captionBox->TriggerScript(0x48, 0xD3, (const uint8_t*)&cache2D4);
		if (thread->HasCallStackRef())
			return;

		{
			uint32_t pollWord = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x390), 0x42, pollWord);
			if (captionBox)
				captionBox->SetTextSlotIndex((int)pollWord);
		}
		{
			Vector4f size;
			((Sprite*)scoreBox)->GetSpriteSize(size);
			if (captionBox)
				((Sprite*)captionBox)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));
		}
		{
			Vector4f pos;
			scoreBox->GetPos(pos);
			Vector4f size;
			((Sprite*)scoreBox)->GetSpriteSize(size);
			if (captionBox)
				captionBox->SetPos(Vector4f(pos.x, pos.y + size.y + 10.0f, pos.z, 0.0f));
		}
		if (captionBox)
			captionBox->SetHorizontalAlignment((eHorizontalAlign)0);
		if (captionBox)
		{
			ColorRGB colour;
			scoreBox->GetTextColor(colour);
			captionBox->SetTextColor(ColorRGB(colour.r, colour.g, colour.b, 0.0f));
		}
		if (captionBox)
		{
			const float textScale[4] = {0.66f, 0.66f, 1.0f, 0.0f};
			captionBox->SetTextScale(textScale);
		}
		if (bgBox)
			bgBox->TriggerScript(0x48, 0xD3, (const uint8_t*)&cache2D4);
		if (thread->HasCallStackRef())
			return;

		{
			uint32_t pollWord = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x390), 0x42, pollWord);
			if (bgBox)
				bgBox->SetTextSlotIndex((int)pollWord);
		}
		if (bgBox && captionBox)
		{
			Vector4f size;
			((Sprite*)captionBox)->GetSpriteSize(size);
			((Sprite*)bgBox)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));
		}
		if (bgBox && captionBox)
		{
			Vector4f pos;
			captionBox->GetPos(pos);
			bgBox->SetPos(Vector4f(pos.x, pos.y, pos.z, 0.0f));
		}
		if (bgBox)
		{
			const int align = captionBox ? (int)captionBox->GetHorizontalAlignment() : 0;
			bgBox->SetHorizontalAlignment((eHorizontalAlign)align);
		}
		if (bgBox)
			bgBox->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
		if (bgBox && captionBox)
		{
			Vector4f scale;
			captionBox->GetTextScale(scale);
			bgBox->SetTextScale((const float*)&scale);
		}

		if (out)
			*out = 1;
	}

	//  Purpose: state for method 0x13A (@0x6DF0A0): run Local_6DEA00
	//  into a stack out-slot; when it reports success, bind
	//  Handler_6DE350 with Handler_6DE3C0 via StoreMethodInformation
	//  (@0x48CE10, field_4 = 0) on the saved current node with
	//  GlobalScriptsArray[141]; then DecreaseStateMessageCount.
	static void State_6DF0A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Local_6DEA00(thread, &out);
		if (out)
			thread->StoreMethodInformation(&Handler_6DE350, 0, &Handler_6DE3C0, node,
			                               (Scriptbaked*)GlobalScriptsArray[141]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_overall_score", "Node", false, true);
		inst->AddMember(0xf3f, nullptr, 0);
		inst->AddMember(0xf40, nullptr, 0);
		inst->AddMember(0xf41, nullptr, 0);
		inst->AddMember(0xf42, nullptr, 0);
		inst->AddMember(0xf43, nullptr, 0);
		inst->SetField60(&Handler_6DE350);
		inst->AddMethod(0x13a, &Handler_6DE350, &State_6DF0A0);
		inst->AddMethod(0x260, &Handler_6DE3C0, &State_6DE9D0);
		inst->AddMethod(0x461, &Handler_6DE350, &State_6DE6E0);
		inst->AddLocal(&Handler_6DE350, nullptr);
		inst->AddLocal(&Handler_6DE3C0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

HUD_overall_score::Create();
