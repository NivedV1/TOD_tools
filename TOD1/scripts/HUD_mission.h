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

	//  TODO: unported 1 method handler (0x13B, native state
	//  @0x6D8E60 -> script-local helper @0x6D89C0): the helper
	//  resolves Countdown_TB/Countdown_TB_BG under the current
	//  node (journals 0/1, params+0x04/+0x08), clears/sizes them
	//  (SetText @8FD8F0, SetSpriteSize @8F3AA0 {128,50,0,0},
	//  SetTextScale @8FD200), polls a Cache params+0x264 chain
	//  (@869E80 x2 + journal 4), and positions them via GetPos/
	//  SetPos with CacheParams80/98 math. The step-7+ vector
	//  shuffles (@6D8AF5..@6D8E06) were not confidently decodable
	//  from disassembly alone, so 0x13B stays unregistered rather
	//  than guessed; register it once Helper_6D89C0 is ported.

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_mission", "Node", false, false);
		
		inst->AddMember(0x91e, nullptr, 0);
		inst->AddMember(0x920, nullptr, 0);
		inst->AddMember(0x91f, nullptr, 0);

		//  Native ctor @0x6D8E80 (objdump): field_60 = 0x6D8660
		//  ([esi+0x60] store at 0x6D8EC8); AddMethod @48A690
		//  (state, thread, id): 0x13B state 0x6D8E60 (UNPORTED,
		//  see TODO above), 0x13C state 0x6D86D0, 0x341 state
		//  0x6D8730, 0x461 state 0x6D89A0, thread 0x6D8660 for all;
		//  AddLocal @48A700 (type 0, proc 0x6D8660).
		inst->SetField60(&Handler_6D8660);
		inst->AddMethod(0x13c, &Handler_6D8660, &State_6D86D0);
		inst->AddMethod(0x341, &Handler_6D8660, &State_6D8730);
		inst->AddMethod(0x461, &Handler_6D8660, &State_6D89A0);
		inst->AddLocal(&Handler_6D8660, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_mission::Create();
