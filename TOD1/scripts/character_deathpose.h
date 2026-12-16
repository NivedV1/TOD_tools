class character_deathpose : public Scriptbaked
{
public:
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: VM pair helper @0x62E140 (character_root copy): bail
	//  when target == CurrentScriptNode params[0x84], params[0x88] != 0,
	//  or target == 0; else target SetFlags((flags & 0xFFE) | 1) --
	//  sets the node's Disable bit unless protected.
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

	//  Purpose: pair-flag helper @0x62E180 (wear_placeholder copy):
	//  SetFlags((flags & 0xFFF) | pair[1]) on pair[0]'s node; a null
	//  target is a no-op.
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: build the orientation quaternion for a direction
	//  vector in place in a 7-word message buffer (native helper
	//  @0x629AD0, database_decal copy): reads the direction at
	//  buf[4..6], builds an orthonormal basis, forms the rotation
	//  matrix with rows (n2, n1, dir) and converts it to a quaternion
	//  (@0x46BB10 layout), writing buf[0..3] = (x,y,z,w).
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		const float vx = buf[4], vy = buf[5], vz = buf[6];
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			cx = vz;
			cy = 0.0f;
			cz = -vx;
			len2 = cx * cx + cy * cy + cz * cz;
		}
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			cx *= invLen;
			cy *= invLen;
			cz *= invLen;
		}
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;
		const float m00 = nx, m01 = ny, m02 = nz;
		const float m10 = cx, m11 = cy, m12 = cz;
		const float m20 = vx, m21 = vy, m22 = vz;
		float qx, qy, qz, qw;
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float invS = 0.5f / s;
			qx = (m21 - m12) * invS;
			qy = (m02 - m20) * invS;
			qz = (m10 - m01) * invS;
			qw = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(1.0f + m00 - m11 - m22);
			const float invS = 0.5f / s;
			qw = (m21 - m12) * invS;
			qx = 0.5f * s;
			qy = (m01 + m10) * invS;
			qz = (m02 + m20) * invS;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(1.0f + m11 - m00 - m22);
			const float invS = 0.5f / s;
			qw = (m02 - m20) * invS;
			qx = (m01 + m10) * invS;
			qy = 0.5f * s;
			qz = (m12 + m21) * invS;
		}
		else
		{
			const float s = sqrtf(1.0f + m22 - m00 - m11);
			const float invS = 0.5f / s;
			qw = (m10 - m01) * invS;
			qx = (m02 + m20) * invS;
			qy = (m12 + m21) * invS;
			qz = 0.5f * s;
		}
		buf[0] = qx;
		buf[1] = qy;
		buf[2] = qz;
		buf[3] = qw;
	}

	//  Purpose: list(element) chain read used by the states below
	//  (native [[listWord+4]+4 + scale*index*4] with scale from the
	//  list type at +0x24; GlobalScriptsArray[65] / [203] types).
	static uint32_t ListElemWord(const uint32_t listWord, const int index, DataType* const listType)
	{
		if (!listWord || !listType)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
	}

	//  Handler native @0x53FB00 (field_60; thread handler for methods
	//  0x13A/0x13C/0x1DA/0x338/0x4E0): park thread. State 0 adjusts
	//  the 3-word frame (@0x48E6A0); states 1/2 gate on 2
	//  (@0x48E8F0: -1 pops dec3, 1 stays); the shared tail sets
	//  state 1, sleep flags (bit 24 set / bit 25 clear), reads the
	//  scene time (@0x48CD00) and sets the sleep deadline -1.
	//  Any other state drops the 3-word frame and pops
	//  (@0x48E470). No self-push in the native body.
	static void Handler_53FB00(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(3);
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0x53FA90 (thread handler for methods
	//  0x31F/0x339): park thread like Handler_53FB00 but with no
	//  frame adjust in state 0 and a plain pop (@0x48E470, no
	//  stack-size decrement) on gate -1 / other states.
	static void Handler_53FA90(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0x540180 (installed by states 0x31F/0x339 via
	//  StoreMethodInformation @0x48CDF0; owns the tNUMBER local):
	//  opacity fade thread. State 0 adjusts the 1-word frame,
	//  journals marker 4 here and sets params[0x14] = 1; states
	//  3/4 gate on 4 into the shared body; state 1 enters at the
	//  gate(1) + StoreMethodInformation(&Handler_540180, -1,
	//  &Handler_53FA90, node, GlobalScriptsArray[75]) sequence;
	//  state 2 enters at gate(2); any other state pops dec1.
	//  Shared body: slot0 = clamp01(TimePassed * params[0x10] +
	//  node+0x1B8 float) with marker 3 + params[0x10] = 0 on clamp;
	//  SetOpacity(slot0) (@0x4A5BA0) on this node; when
	//  params[0x10] == 0.0f: marker 4, params[0x14] = 0, and when
	//  params[0x34] == 0: Helper_62E140(this node) under the Common
	//  node, gate(1). Then (inside that block) StoreMethodInformation
	//  via @0x48CDF0 (a2 = -1), gate(2). Tail: state 3 + frame wait
	//  (scene-time-synced ? TotalFrames : NewFrameNumber) + 1.
	//  Receivers verified from objdump (@0x540180-0x540323).
	static void Handler_540180(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			SetParamWord(n, off, bits);
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1Flow;
		case 2: goto Gate2Flow;
		case 3:
		case 4:
			if (!gate(4))
				return;
			goto Body;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		thread->AdjustStackSize(1);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x14, 1);
	Body:
		{
			float t = Scene::TimePassed * paramFloat(node, 0x10) + *(const float*)((const char*)node + 0x1b8);
			thread->CurrentLocalSlot(0) = (int)*reinterpret_cast<const uint32_t*>(&t);
			if (t < 0.0f)
			{
				t = 0.0f;
				thread->CurrentLocalSlot(0) = (int)*reinterpret_cast<const uint32_t*>(&t);
				if (node)
					node->_86B4B0(3);
				setParamFloat(node, 0x10, 0.0f);
			}
			else if (t > 1.0f)
			{
				t = 1.0f;
				thread->CurrentLocalSlot(0) = (int)*reinterpret_cast<const uint32_t*>(&t);
				if (node)
					node->_86B4B0(3);
				setParamFloat(node, 0x10, 0.0f);
			}
			((Character*)node)->SetOpacity(t);
			if (paramFloat(node, 0x10) == 0.0f)
			{
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x14, 0);
				if (ParamWord(node, 0x34) == 0)
				{
					int slot = (int)(uintptr_t)node;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
					ScriptThread::CurrentScriptNode = node;
					goto Gate1Flow;
				}
			}
			goto Tail;
		}
	Gate1Flow:
		if (!gate(1))
			return;
		thread->StoreMethodInformation(&Handler_540180, -1, &Handler_53FA90,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[75]);
	Gate2Flow:
		if (!gate(2))
			return;
	Tail:
		thread->SetCurrentStackState(3);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  State native @0x53FB80 (method 0x13A, thread Handler_53FB00):
	//  find the "Animation" child on this node (FindNode_Impl
	//  @0x88EB60), journal marker 2 here and store it to
	//  params[0x0C]; TriggerScript(0x47, 0x58, null) (@0x86A2B0) on
	//  this node; Helper_62E140(this node) under the Common node;
	//  SetFadeThreshold(0.1f) (@0x540730) twice and
	//  SetLodThreshold(2.0f) (@0x5406A0) on this node; set user type
	//  bit 0 (GetUserType @0x48F390 | 1 -> SetUserType @0x48F3A0);
	//  Helper_62E180({this node, 2}) under the Common node;
	//  SetTraverseDistance(150.0f) (@0x500BF0) on this node.
	//  Saved-callstack bails (@0x48E8F0-style HasSavedCallStack
	//  checks on [thread+0x3C]) go to the Decrease tail (@0x48CD50).
	static void State_53FB80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		{
			int findBuf[2] = { 0, (int)(uintptr_t)"Animation" };
			node->FindNode_Impl(findBuf);
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0xc, (uint32_t)findBuf[0]);
		}
		if (thread->HasSavedCallStack())
			goto tail;
		node->TriggerScript(0x47, 0x58, nullptr);
		if (thread->HasSavedCallStack())
			goto tail;
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread->HasSavedCallStack())
			goto tail;
		node->SetFadeThreshold(0.1f);
		node->SetFadeThreshold(0.1f);
		node->SetLodThreshold(2.0f);
		node->SetUserType(node->GetUserType() | 1);
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 2 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread->HasSavedCallStack())
			goto tail;
		node->SetTraverseDistance(150.0f);
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x53FC80 (method 0x13C, thread Handler_53FB00):
	//  journal marker 0xE8 on the Cache node; read element 25 of
	//  the Cache params[0x420] list (GlobalScriptsArray[65] type
	//  chain) and TriggerGlobalScript(0x46, {elem}) (@0x86A340) on
	//  this node. Decrease tail (@0x48CD50).
	static void State_53FC80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xe8);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			const uint32_t elem = ListElemWord(ParamWord(CacheScriptNode, 0x420), 25, listType);
			uint32_t buf[1] = { elem };
			node->TriggerGlobalScript(0x46, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x53FCE0 (method 0x1DA, thread Handler_53FB00):
	//  SendScript(-4, {this node}) (@0x869E60) to the Cache
	//  params[0x254] node's params[0x40] node; with no saved
	//  callstack, StoreMethodInformation via @0x48CE10 (phase 0):
	//  (&Handler_53FB00, 0, &Handler_53FA90, node,
	//  GlobalScriptsArray[75] [0xA3B8D0]). Decrease tail.
	static void State_53FCE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -4, buf);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_53FB00, 0, &Handler_53FA90,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[75]);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x540340 (method 0x31F, thread Handler_53FA90;
	//  args[0] float duration): when duration > 0: SetOpacity(0.0f)
	//  (@0x4A5BA0) on this node, marker 3, params[0x10] = 1/duration,
	//  StoreMethodInformation via @0x48CDF0 (a2 = -1):
	//  (&Handler_53FA90, -1, &Handler_540180, node,
	//  GlobalScriptsArray[75]); Decrease tail. Else SetOpacity(1.0f),
	//  marker 3, params[0x10] = 0; Decrease tail.
	static void State_540340(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		float duration = 0.0f;
		if (args && node->m_Parameters)
			std::memcpy(&duration, args, sizeof(duration));
		if (duration > 0.0f)
		{
			((Character*)node)->SetOpacity(0.0f);
			node->_86B4B0(3);
			const float rate = 1.0f / duration;
			const uint32_t bits = *reinterpret_cast<const uint32_t*>(&rate);
			SetParamWord(node, 0x10, bits);
			thread->StoreMethodInformation(&Handler_53FA90, -1, &Handler_540180,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[75]);
			thread->DecreaseStateMessageCount();
			return;
		}
		((Character*)node)->SetOpacity(1.0f);
		node->_86B4B0(3);
		SetParamWord(node, 0x10, 0);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x53FD40 (method 0x338, thread Handler_53FB00;
	//  args words: [0] list index, [1] mode flag): select the Cache
	//  params[0x52C] list (mode 0: marker 0x12B on Cache, element
	//  sub-index 3) or params[0x530] list (mode != 0: marker 0x12C
	//  on Cache, sub-index 1); read sub-element word via the
	//  GlobalScriptsArray[203] list chain (index args[0]) then the
	//  GlobalScriptsArray[65] chain (sub-index), store it to
	//  CurrentLocalSlot(0). TriggerScript(0x46, 0x64, {word, -1})
	//  (@0x86A2B0) and TriggerScript(0x4B, 0x69, {1.0f}) on the
	//  params[0x0C] (Animation) node; CallPropertySetter(0xCD,
	//  {1.0f}) (@0x86A6C0) on it; TriggerScript(0x48, 0x59, null)
	//  on this node; ForceLodCalculation (@0x88D0F0) on this node
	//  when no saved callstack. Decrease tail.
	static void State_53FD40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const w = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		auto wordAt = [&](const int i) -> uint32_t { return w ? w[i] : 0; };
		Node* const animNode = ParamNode(node, 0xc);
		uint32_t listNodeWord;
		int subIndex;
		if (wordAt(1) == 0)
		{
			listNodeWord = ParamWord(CacheScriptNode, 0x52c);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x12b);
			subIndex = 3;
		}
		else
		{
			listNodeWord = ParamWord(CacheScriptNode, 0x530);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x12c);
			subIndex = 1;
		}
		DataType* const type203 = (DataType*)GlobalScriptsArray[203];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t elemWord = ListElemWord(listNodeWord, (int)wordAt(0), type203);
		const uint32_t resultWord = ListElemWord(elemWord, subIndex, listType);
		thread->CurrentLocalSlot(0) = (int)resultWord;
		{
			uint32_t buf[2] = { resultWord, 0xffffffffu };
			if (animNode)
				animNode->TriggerScript(0x46, 0x64, (const uint8_t*)buf);
		}
		if (thread->HasSavedCallStack())
			goto tail;
		{
			const float one = 1.0f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
			if (animNode)
				animNode->TriggerScript(0x4b, 0x69, (const uint8_t*)buf);
		}
		if (thread->HasSavedCallStack())
			goto tail;
		{
			const float one = 1.0f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
			if (animNode)
				animNode->CallPropertySetter(0xcd, buf);
		}
		if (animNode)
		{
			uint32_t buf2[1] = { 0 };
			(void)buf2;
		}
		node->TriggerScript(0x48, 0x59, nullptr);
		if (!thread->HasSavedCallStack())
			node->ForceLodCalculation();
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x5403D0 (method 0x339, thread Handler_53FA90;
	//  args[0] float duration): mirror of State_540340 with the
	//  opacity inverted: duration > 0 -> SetOpacity(1.0f), marker
	//  3, params[0x10] = -1/duration, StoreMethodInformation via
	//  @0x48CDF0 (a2 = -1) to Handler_540180 with
	//  GlobalScriptsArray[75]; else SetOpacity(0.0f), marker 3,
	//  params[0x10] = 0. Decrease tail on both paths.
	static void State_5403D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		float duration = 0.0f;
		if (args)
			std::memcpy(&duration, args, sizeof(duration));
		if (duration > 0.0f)
		{
			((Character*)node)->SetOpacity(1.0f);
			node->_86B4B0(3);
			const float rate = -1.0f / duration;
			const uint32_t bits = *reinterpret_cast<const uint32_t*>(&rate);
			SetParamWord(node, 0x10, bits);
			thread->StoreMethodInformation(&Handler_53FA90, -1, &Handler_540180,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[75]);
			thread->DecreaseStateMessageCount();
			return;
		}
		((Character*)node)->SetOpacity(0.0f);
		node->_86B4B0(3);
		SetParamWord(node, 0x10, 0);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x53FEA0 (method 0x4E0, thread Handler_53FB00):
	//  poll prop 0 on the Cache params[0x398] node and prop 0x1D on
	//  the params[0x18] node (@0x869E80); bail to the Decrease tail
	//  when poll0 < 2 or poll0x1D != 0. When the Cache
	//  params[0x284] node is set: GetWorldPos (@0x88CA80) on this
	//  node, SetPos (@0x88D6C0, w = 0) on it; marker 0xD6 on Cache;
	//  _86A250(0x48, {elem125 of Cache params[0x3D8] list, -1})
	//  (@0x86A250) on it. Rand_number (@0x484FA0 on tBuiltin) into
	//  CurrentLocalSlot(1); slot2 tier = rand < 0.33 ? 0xAF :
	//  rand < 0.66 ? 0xB0 : 0xAE. Marker 0xDC on Cache; GetWorldPos
	//  on this node; Helper_629AD0 builds the up-direction
	//  quaternion into a 7-word buffer; TriggerGlobalScript(0xF6,
	//  {quat}) (@0x86A340) on element slot2 of the Cache
	//  params[0x3F0] list; Helper_62E140(params[0x18] node) under
	//  the Common node when no saved callstack. Decrease tail.
	//  Buffer note: the native 10-word stack buffer seeds dir
	//  (0,1,0) at [4..6] (constants @0x9B70B4) with the world pos at
	//  [7..9]; Helper_629AD0 reads only [4..6].
	static void State_53FEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t poll0 = 0;
		uint32_t poll1D = 0;
		PollEntityProp_869E80(ParamNode(CacheScriptNode, 0x398), 0, poll0);
		PollEntityProp_869E80(ParamNode(node, 0x18), 0x1d, poll1D);
		if ((int32_t)poll0 < 2 || poll1D != 0)
			goto tail;
		{
			Node* const target284 = ParamNode(CacheScriptNode, 0x284);
			if (target284)
			{
				Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
				node->GetWorldPos(pos);
				Vector4f posCopy = pos;
				posCopy.a = 0.0f;
				target284->SetPos(posCopy);
				if (thread->HasSavedCallStack())
					goto tail;
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xd6);
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				const uint32_t elem = ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 125, listType);
				uint32_t buf[2] = { elem, 0xffffffffu };
				target284->_86A250(0x48, buf);
				if (thread->HasSavedCallStack())
					goto tail;
			}
		}
		{
			float randValue = 0.0f;
			tBuiltin->Rand_number(&randValue);
			thread->CurrentLocalSlot(1) = (int)*reinterpret_cast<const uint32_t*>(&randValue);
			int tier = 0xae;
			if (randValue < 0.33f)
				tier = 0xaf;
			else if (randValue < 0.66f)
				tier = 0xb0;
			thread->CurrentLocalSlot(2) = tier;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		{
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetWorldPos(pos);
			float buf[10] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, pos.x, pos.y, pos.z };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, buf);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			const uint32_t elem = ListElemWord(ParamWord(CacheScriptNode, 0x3f0), thread->CurrentLocalSlot(2), listType);
			uint32_t tbuf[4];
			std::memcpy(tbuf, buf, sizeof(tbuf));
			if (Node* const elemNode = (Node*)(uintptr_t)elem)
				elemNode->TriggerGlobalScript(0xf6, tbuf);
		}
		if (!thread->HasSavedCallStack())
		{
			int slot = (int)ParamWord(node, 0x18);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
	tail:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_deathpose", "Character", false, true);
		
		inst->AddMember(0x373, (char*)"18", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x69f, nullptr, 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0xa45, nullptr, 0);
		inst->AddMember(0x166e, nullptr, 0);
		inst->AddMember(0x166f, nullptr, 0);
		inst->AddMember(0x1670, nullptr, 0);
		inst->AddMember(0x1671, nullptr, 0);
		inst->AddMember(0x62a, (char*)"9", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		//	Ctor native @0x540470 (push site 0x54049B): field_60 =
		//	Handler_53FB00; 7 AddMethod (@0x48A690), 5 AddLocal
		//	(@0x48A700: [0xA3CEE0]=tEntity, [0xA3CEC0]=tNUMBER,
		//	[0xA3CEB8]=tINTEGER, null, tNUMBER) -- counts cross-
		//	checked against the skeleton census (7 handlers, 5 locals).
		inst->SetField60(&Handler_53FB00);
		inst->AddMethod(0x13a, &Handler_53FB00, &State_53FB80);
		inst->AddMethod(0x13c, &Handler_53FB00, &State_53FC80);
		inst->AddMethod(0x1da, &Handler_53FB00, &State_53FCE0);
		inst->AddMethod(0x31f, &Handler_53FA90, &State_540340);
		inst->AddMethod(0x338, &Handler_53FB00, &State_53FD40);
		inst->AddMethod(0x339, &Handler_53FA90, &State_5403D0);
		inst->AddMethod(0x4e0, &Handler_53FB00, &State_53FEA0);
		inst->AddLocal(&Handler_53FB00, tEntity);
		inst->AddLocal(&Handler_53FB00, tNUMBER);
		inst->AddLocal(&Handler_53FB00, tINTEGER);
		inst->AddLocal(&Handler_53FA90, nullptr);
		inst->AddLocal(&Handler_540180, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_deathpose::Create();
