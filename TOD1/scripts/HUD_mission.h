class HUD_mission : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: park thread handler @0x6D8660 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x341/0x461; objdump):
	//  state 0 falls straight into the park epilogue, states 1/2
	//  pop via @48E8F0(2) when a saved callstack ref exists, any
	//  other state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (CollisionWarning Handler_61DDE0 shape).
	static void Handler_6D8660(ScriptThread* thread)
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

	//  Purpose: disable-flag helper @0x62E140 (bird_root
	//  Helper_62E140 precedent): node = CurrentScriptNode (native
	//  sets it to CommonScriptNode before the call); target =
	//  *targetSlot. Bail when target == node params+0x84, node
	//  params+0x88 != 0, or target == 0; else target
	//  SetFlags((flags & 0xFFE) | 1) (sets the Disable bit 0).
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

	//  Purpose: sprite centering helper @0x6D87D0 (called by
	//  State_6D89A0 with a null second argument; objdump):
	//  reads the params+0x04 sprite's size (GetSpriteSize
	//  @5422D0), positions it at {CacheParams80*0.5 - size.x*0.5,
	//  CacheParams98, 0, 0} via SetPos (@88D6C0), then positions
	//  the params+0x08 sprite at that sprite's pos + {2,0,0}.
	//  Null guards are port-side (native dereferences directly).
	static void Helper_6D87D0(ScriptThread*, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* sprite = ParamNode(node, 0x04);
		if (!sprite)
			return;

		Vector4f size;
		((Sprite*)sprite)->GetSpriteSize(size);

		float cache80 = 0.0f;
		float cache98 = 0.0f;
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
		{
			cache80 = *(float*)&CacheScriptNode->m_Parameters[0x80 / sizeof(uint32_t)];
			cache98 = *(float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)];
		}

		Vector4f pos;
		pos.x = cache80 * 0.5f - size.x * 0.5f;
		pos.y = cache98;
		pos.z = 0.0f;
		pos.a = 0.0f;
		sprite->SetPos(pos);

		Vector4f cur;
		sprite->GetPos(cur);
		Node* sprite2 = ParamNode(node, 0x08);
		if (sprite2)
		{
			Vector4f pos2;
			pos2.x = cur.x + 2.0f;
			pos2.y = cur.y;
			pos2.z = cur.z;
			pos2.a = 0.0f;
			sprite2->SetPos(pos2);
		}
	}

	//  Purpose: paired state for method 0x13C (@0x6D86D0,
	//  objdump): builds pair = {0, params+0x0C word} under
	//  CommonScriptNode ([0xA3B590], CurrentScriptNode left set as
	//  native), clears pair[0] if the pair[1] node is tagged for
	//  unload (ClearNodePairIfTaggedForUnload @629490), journals
	//  _86B4B0(2) on the current node, stores pair[0] back to
	//  params+0x0C, then Decreases (camera_gfx_ctrl State_4B2A60
	//  shape).
	static void State_6D86D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x0C / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x341 (@0x6D8730,
	//  objdump): clears both text boxes at params+0x04/+0x08
	//  (SetText("") @8FD8F0), runs Helper_62E140 on each under
	//  CommonScriptNode (gated on the thread callstack ref after
	//  each), then journals _86B4B0(2) on the current node and
	//  zeroes params+0x0C before the Decrease tail.
	static void State_6D8730(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;

		if (Node* textBox = ParamNode(node, 0x04))
			((TextBox*)textBox)->SetText("");
		if (Node* textBox = ParamNode(node, 0x08))
			((TextBox*)textBox)->SetText("");

		if (parameters)
		{
			int slot = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			slot = (int)parameters[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6D89A0,
	//  objdump): runs the sprite-centering Helper_6D87D0 with a
	//  null second argument, then DecreaseStateMessageCount.
	static void State_6D89A0(ScriptThread* thread, void*)
	{
		Helper_6D87D0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out). Out is
	//  zeroed first (HUD_SettingsMenu PollWord_869E80 precedent).
	//  Used by Helper_6D89C0's Cache params+0x264 chain.
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: raw poll-chain dereference for Helper_6D89C0's
	//  GetPos target (@0x6D8AF5..@0x6D8B06, objdump): the second
	//  poll word is walked as [[word+4]+4][0]+4 to reach the node
	//  whose position anchors the countdown text box. Null and
	//  implausible-pointer guards are port-side (native
	//  dereferences directly; the word is a heap pointer in
	//  every live native run).
	static Node* CountdownChainNode(const uint32_t pollWord)
	{
		uintptr_t word = pollWord;
		if (word < 0x1000000)
			return nullptr;
		word = *(const uint32_t*)(word + 4);
		if (word < 0x1000000)
			return nullptr;
		word = *(const uint32_t*)(word + 4);
		if (word < 0x1000000)
			return nullptr;
		word = *(const uint32_t*)word;
		if (word < 0x1000000)
			return nullptr;
		return (Node*)(uintptr_t)*(const uint32_t*)(word + 4);
	}

	//  Purpose: countdown HUD setup helper @0x6D89C0 (called by
	//  State_6D8E60 with a success-flag out slot the wrapper
	//  discards; objdump/REA pseudocode): resolves
	//  Countdown_TB/Countdown_TB_BG under the current node
	//  (journals 0/1, params+0x04/+0x08), clears the fg box and
	//  sizes it to {128,50,0,0}, reads its sprite size, polls
	//  property 4 twice down the Cache params+0x264 -> +0x10
	//  chain (journal 4 on the intermediate node), anchors the
	//  fg box at {Cache params+0x80*0.5 - size.x*0.5,
	//  chainNode pos.y + 5} with text scale {0.5,0.75,1,0},
	//  disables it under CommonScriptNode, then clears and
	//  blackens the bg box, copies the fg sprite size onto it,
	//  positions it at fg pos + {2,2}, copies the fg text scale
	//  onto it, disables it under CommonScriptNode, and on
	//  completion journals 2, zeroes params+0x0C and sets
	//  *outFlag = 1. A set thread callstack ref bails after
	//  each segment exactly as native. Null guards on the
	//  resolved boxes are port-side.
	static void Helper_6D89C0(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int findArgs[2] = {0, (int)(uintptr_t)"Countdown_TB"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
			return;

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Countdown_TB_BG";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
			return;

		Node* const fgBox = ParamNode(node, 0x04);
		Node* const bgBox = ParamNode(node, 0x08);
		if (fgBox)
			((TextBox*)fgBox)->SetText("");
		if (fgBox)
			((Sprite*)fgBox)->SetSpriteSize(Vector4f(128.0f, 50.0f, 0.0f, 0.0f));

		const float cache80 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? *(const float*)&CacheScriptNode->m_Parameters[0x80 / sizeof(uint32_t)]
			: 0.0f;
		Vector4f size;
		if (fgBox)
			((Sprite*)fgBox)->GetSpriteSize(size);

		uint32_t pollWordA = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWordA);
		uint32_t pollWordB = 0;
		PollWord_869E80((Node*)(uintptr_t)pollWordA, 4, pollWordB);
		if (pollWordA >= 0x1000000 && (pollWordA & 3) == 0)
			((Node*)(uintptr_t)pollWordA)->_86B4B0(4);

		Vector4f chainPos;
		if (Node* const chainNode = CountdownChainNode(pollWordB))
			chainNode->GetPos(chainPos);

		if (fgBox)
			fgBox->SetPos(Vector4f(cache80 * 0.5f - size.x * 0.5f, chainPos.y + 5.0f, 0.0f, 0.0f));
		if (fgBox)
		{
			const float textScale[4] = {0.5f, 0.75f, 1.0f, 0.0f};
			((TextBox*)fgBox)->SetTextScale(textScale);
		}
		{
			int slot = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (bgBox)
			((TextBox*)bgBox)->SetText("");
		if (bgBox)
			((TextBox*)bgBox)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));

		Vector4f fgSize;
		if (fgBox)
			((Sprite*)fgBox)->GetSpriteSize(fgSize);
		if (bgBox)
			((Sprite*)bgBox)->SetSpriteSize(Vector4f(fgSize.x, fgSize.y, fgSize.z, 0.0f));

		Vector4f fgPos;
		if (fgBox)
			fgBox->GetPos(fgPos);
		if (bgBox)
			bgBox->SetPos(Vector4f(fgPos.x + 2.0f, fgPos.y + 2.0f, fgPos.z, 0.0f));

		Vector4f fgScale;
		if (fgBox)
			((TextBox*)fgBox)->GetTextScale(fgScale);
		if (bgBox)
			((TextBox*)bgBox)->SetTextScale((const float*)&fgScale);
		{
			int slot = (int)parameters[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: paired state for method 0x13B (@0x6D8E60,
	//  objdump): runs the countdown setup Helper_6D89C0 (the
	//  success-flag out slot is written by the helper but
	//  discarded here, as native), then
	//  DecreaseStateMessageCount.
	static void State_6D8E60(ScriptThread* thread, void*)
	{
		int outFlag = 0;
		Helper_6D89C0(thread, &outFlag);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_mission", "Node", false, false);
		
		inst->AddMember(0x91e, nullptr, 0);
		inst->AddMember(0x920, nullptr, 0);
		inst->AddMember(0x91f, nullptr, 0);

		//  Native ctor @0x6D8E80 (objdump): field_60 = 0x6D8660
		//  ([esi+0x60] store at 0x6D8EC8); AddMethod @48A690
		//  (state, thread, id): 0x13B state 0x6D8E60, 0x13C state
		//  0x6D86D0, 0x341 state 0x6D8730, 0x461 state 0x6D89A0,
		//  thread 0x6D8660 for all; AddLocal @48A700 (type 0,
		//  proc 0x6D8660).
		inst->SetField60(&Handler_6D8660);
		inst->AddMethod(0x13b, &Handler_6D8660, &State_6D8E60);
		inst->AddMethod(0x13c, &Handler_6D8660, &State_6D86D0);
		inst->AddMethod(0x341, &Handler_6D8660, &State_6D8730);
		inst->AddMethod(0x461, &Handler_6D8660, &State_6D89A0);
		inst->AddLocal(&Handler_6D8660, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_mission::Create();
