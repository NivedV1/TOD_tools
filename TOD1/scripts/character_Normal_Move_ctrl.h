class character_Normal_Move_ctrl : public Scriptbaked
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
	//  Purpose: pair helper @0x629490: pair[0] = pair[1]
	//  (a node word), cleared to 0 when that node is
	//  tagged for unload (Node::GetIsTaggedForUnload
	//  @88D490); pair[1] untouched.
	static void Helper_629490(uint32_t pair[2])
	{
		uint32_t value = pair[1];
		Node* const target = (Node*)(uintptr_t)value;
		if (value != 0 && target && IsRegisteredNode(target) && target->GetIsTaggedForUnload())
			value = 0;
		pair[0] = value;
	}

	// Native 0x55B880 (helper called from several
	// Normal_Move states with (thread, &outWord); REA
	// pseudocode + objdump receiver tracking). Purpose:
	// decide whether the params[0x24] node's stance
	// (params+0x144, fallback +0x140, else the parent
	// params[0x4C] node's parent) is acceptable: it must
	// HasPropertyId Cache params[0xCC] (@0x86A130) and poll
	// prop 0 == 0xD, or == 0x15 with prop 0x75C (@0x86A6A0)
	// non-zero. An acceptable +0x144 node must also
	// HasPropertyId Cache params[0x1AC] and prop 0x9C5
	// != that node. Otherwise (or when the +0x144 check
	// passes but the 0x1AC/0x9C5 check fails are handled
	// above) it probes: send -8 {this node, params[0x4C]
	// node's params[0xC]} to this node; a zero result word
	// runs the shared-probe snap (trigger 0xB8, SetPos
	// y+0.95, +0xF0 = 0.22f, setter 0xF3 = 0.5f, +0xE8 =
	// Common params[0xBC], TriggerScript 0x3A/0x44, up*0.3
	// + world-pos sums, optional ConvertDirectionToWorld
	// (@0x88C9C0) when outPair[1] != 0, TriggerScript
	// (0x46,0xB0) on the probe) and a zero trigger result
	// keeps the result 1, else 0. Writes *outPair.
	static void Helper_55B880(ScriptThread* thread, uint32_t* outPair)
	{
		if (!outPair)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t result = 1;
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n))
				n->GetScriptEntityPropertyValue(prop, (uint8_t*)&word);
			return word;
		};
		auto hasProperty = [&](Node* n, const uint32_t cacheOff) -> bool {
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, cacheOff) };
			if (n && n->m_ScriptEntity)
				n->HasPropertyId(ga);
			return ga[0] != 0;
		};
		auto stanceOk = [&](Node* n) -> bool {
			if (!n || !hasProperty(n, 0xcc))
				return false;
			if (pollWord(n, 0) == 0xd)
				return true;
			if (pollWord(n, 0) != 0x15)
				return false;
			return pollScriptWord(n, 0x75c) != 0;
		};
		Node* const params24 = ParamNode(node, 0x24);
		const uint32_t word144 = ParamWord(params24, 0x144);
		bool probeSection = false;
		if (word144 != 0)
		{
			Node* const node144 = (Node*)(uintptr_t)word144;
			bool accepted = stanceOk(IsRegisteredNode(node144) ? node144 : nullptr);
			Node* acceptedNode = IsRegisteredNode(node144) ? node144 : nullptr;
			if (!accepted)
			{
				Node* const node140 = ParamNode(params24, 0x140);
				if (node140 && stanceOk(node140))
				{
					accepted = true;
					acceptedNode = node140;
				}
			}
			if (!accepted)
			{
				Node* const parent = node->m_Parent;
				Node* const parent4c = ParamNode(parent, 0x4c);
				Node* const parent4cParent = parent4c ? parent4c->m_Parent : nullptr;
				if (!stanceOk(parent4cParent))
					probeSection = true;
				acceptedNode = parent4cParent;
			}
			if (!probeSection)
			{
				if (!hasProperty(acceptedNode, 0x1ac))
				{
					*outPair = 0;
					return;
				}
				if (pollScriptWord(acceptedNode, 0x9c5) == word144)
				{
					*outPair = 0;
					return;
				}
			}
		}
		if (!probeSection)
		{
			Node* const parent = node->m_Parent;
			Node* const parent4c = ParamNode(parent, 0x4c);
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, ParamWord(parent4c, 0xc) };
			SendScript(node, -8, buf);
			if (buf[0] == 0)
				probeSection = true;
			else
				result = 0;
		}
		if (probeSection)
		{
			CollisionProbe* probe = nullptr;
			node->GetSharedProbe(&probe);
			Node* const probeNode = reinterpret_cast<Node*>(probe);
			if (thread->HasSavedCallStack())
				return;
			if (probeNode)
			{
				probeNode->TriggerGlobalScript(0xb8, nullptr);
				if (thread->HasSavedCallStack())
					return;
				Node* const parent = node->m_Parent;
				Node* const posNode = ParamNode(parent, 0x50);
				Vector4f probePos(0.0f, 0.0f, 0.0f, 0.0f);
				if (posNode)
					posNode->GetWorldPos(probePos);
				float* pf = reinterpret_cast<float*>(&probePos);
				pf[1] += 0.95f;
				pf[3] = 0.0f;
				probeNode->SetPos(probePos);
				if (thread->HasSavedCallStack())
					return;
				if (probe)
					*reinterpret_cast<float*>(reinterpret_cast<char*>(probe) + 0xf0) = 0.22f;
				if (thread->HasSavedCallStack())
					return;
				{
					const float f05 = 0.5f;
					probeNode->CallPropertySetter(0xf3, &f05);
				}
				if (probe)
					*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(probe) + 0xe8) = ParamWord(CommonScriptNode, 0xbc);
				if (thread->HasSavedCallStack())
					return;
				{
					uint32_t tbuf[1] = { (uint32_t)(uintptr_t)parent };
					probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)tbuf);
				}
				if (thread->HasSavedCallStack())
					return;
				probeNode->TriggerScript(0x44, 0xae, nullptr);
				if (thread->HasSavedCallStack())
					return;
				Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				const float* up = reinterpret_cast<const float*>(&upVec);
				const float scaled[3] = { up[0] * 0.3f, up[1] * 0.3f, up[2] * 0.3f };
				Vector4f nodePos(0.0f, 0.0f, 0.0f, 0.0f);
				node->GetWorldPos(nodePos);
				const float* np = reinterpret_cast<const float*>(&nodePos);
				if (thread->HasSavedCallStack())
					return;
				float conv[3] = { scaled[0], scaled[1], scaled[2] };
				if (outPair[1] != 0)
				{
					const float c04 = 0.4f;
					const float c03 = 0.3f;
					float cargs[6] = { scaled[0], scaled[1], scaled[2], 0.0f, c04, c03 };
					probeNode->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(cargs));
					conv[0] = cargs[0];
					conv[1] = cargs[1];
					conv[2] = cargs[2];
					if (thread->HasSavedCallStack())
						return;
				}
				const float sums[3] = { conv[0] + np[0], conv[1] + np[1], conv[2] + np[2] };
				auto fbits = [&](const float v) -> uint32_t {
					uint32_t bits;
					std::memcpy(&bits, &v, sizeof(bits));
					return bits;
				};
				uint32_t tbuf[8] = { 0, 0xffffffff, fbits(sums[0]), fbits(sums[1]), fbits(sums[2]), 0, 0, 0 };
				probeNode->TriggerScript(0x46, 0xb0, (const uint8_t*)tbuf);
				if (tbuf[0] != 0)
					result = 0;
			}
		}
		*outPair = result;
	}

	static void SetSpeedMultiplier_5010A0(Node* animLayer, float value)
	{
		if (!animLayer)
			return;
		float* speed = reinterpret_cast<float*>((char*)animLayer + 0x8C);
		if (*speed != value)
			animLayer->StoreProperty(31, speed, tNUMBER);
		*speed = value;
	}

	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	// Native 0x566190 (helper called from State_566790,
	// method id 0x2E5, thread Handler_55CB50, with
	// (thread, buf); 0x566190-0x566571 ret, REA
	// pseudocode + objdump receiver tracking). Purpose:
	// sweep the params[0x40] node's params[0xD8]
	// list(entity) by index (marker 0x30 on the
	// params[0x40] node before every list refresh):
	// for each non-zero element, poll prop 0x12
	// (@0x869E80) on it; when 0, poll prop 7 on it then
	// prop 0xA73 (@0x86A6A0) on the prop-7 result --
	// when that is 0x10/0x12/0x13/0x16 and buf[4]==0
	// the element is skipped. Otherwise poll prop
	// 0xF5 on the element, AddScriptProperty(0x24,{1})
	// (@0x869EA0) on the prop-0xF5 node, re-poll 0xF5
	// and TriggerGlobalScript(0x2F2,{buf[0..3]}) on
	// that node (saved-callstack bail returns), re-poll
	// 0xF5 and poll prop 0x24 on that node -- non-zero
	// skips. When 0: poll prop 5 on the element; when
	// non-zero, re-poll 5, poll prop 0xA80 on the
	// result, journal it back (_86BB80 @0x86BB80) and
	// PerformOperation(3) clear the prop-0xA80 word.
	// Then PerformOperation(4) erase(index) on the
	// params[0xD8] list and the same index is retried
	// (no increment); every other path increments.
	// buf layout (from State_566790): buf[0..2] words,
	// buf[3] float bits, buf[4] flag word (1 there).
	// List size/element reads use the Global[65]
	// PerformOperation(5)/(10) idiom (Helper_566040
	// precedent); op3/op4 use the char_root /
	// database_enemy_speaks pp conventions.
	static void Helper_566190(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const node40 = ParamNode(node, 0x40);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto wordNode = [&](const uint32_t word) -> Node* {
			Node* const wordPtr = (Node*)(uintptr_t)word;
			return (wordPtr && IsRegisteredNode(wordPtr)) ? wordPtr : nullptr;
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n))
				n->GetScriptEntityPropertyValue(prop, (uint8_t*)&word);
			return word;
		};
		auto refreshList = [&]() -> uint32_t {
			const uint32_t listWord = ParamWord(node40, 0xd8);
			if (node40)
				node40->_86B4B0(0x30);
			return listWord;
		};
		auto listCount = [&](const uint32_t listWord) -> int {
			int count = 0;
			if (list65 && listWord)
			{
				int* sizeParams[2] = { &count, (int*)&listWord };
				list65->PerformOperation(5, sizeParams); // size
			}
			return count;
		};
		auto elemAt = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			if (list65 && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				list65->PerformOperation(10, getParams); // [](integer)
			}
			return elementWord;
		};
		uint32_t listWord = refreshList();
		int count = listCount(listWord);
		int index = 0;
		if (0 < count)
		{
			do
			{
				bool advance = true;
				listWord = refreshList();
				const uint32_t elementWord = elemAt(listWord, index);
				if (elementWord != 0)
				{
					listWord = refreshList();
					Node* elemNode = wordNode(elemAt(listWord, index));
					if (pollWord(elemNode, 0x12) == 0)
					{
						listWord = refreshList();
						elemNode = wordNode(elemAt(listWord, index));
						const uint32_t prop7 = pollWord(elemNode, 7);
						const uint32_t propA73 = pollScriptWord(wordNode(prop7), 0xa73);
						const bool skipA73 = (propA73 == 0x10 || propA73 == 0x12 ||
						                      propA73 == 0x13 || propA73 == 0x16) && buf[4] == 0;
						if (!skipA73)
						{
							listWord = refreshList();
							elemNode = wordNode(elemAt(listWord, index));
							const uint32_t pollF5First = pollScriptWord(elemNode, 0xf5);
							{
								uint32_t one = 1;
								if (Node* const f5Node = wordNode(pollF5First))
									f5Node->AddScriptProperty(0x24, &one); // @869EA0
							}
							listWord = refreshList();
							elemNode = wordNode(elemAt(listWord, index));
							const uint32_t pollF5Second = pollScriptWord(elemNode, 0xf5);
							{
								uint32_t triggerBuf[4] = { buf[0], buf[1], buf[2], buf[3] };
								if (Node* const f5Node = wordNode(pollF5Second))
									f5Node->TriggerGlobalScript(0x2f2, triggerBuf);
							}
							if (thread->HasSavedCallStack())
								return;
							listWord = refreshList();
							elemNode = wordNode(elemAt(listWord, index));
							const uint32_t pollF5Third = pollScriptWord(elemNode, 0xf5);
							if (pollWord(wordNode(pollF5Third), 0x24) == 0)
							{
								listWord = refreshList();
								elemNode = wordNode(elemAt(listWord, index));
								if (pollWord(elemNode, 5) != 0)
								{
									listWord = refreshList();
									elemNode = wordNode(elemAt(listWord, index));
									const uint32_t prop5 = pollWord(elemNode, 5);
									uint32_t propA80 = pollScriptWord(wordNode(prop5), 0xa80);
									if (Node* const prop5Node = wordNode(prop5))
										prop5Node->_86BB80(0xa80, &propA80);
									if (list65 && propA80)
									{
										uint32_t clearWord = propA80;
										int* clearParams[1] = { (int*)&clearWord };
										list65->PerformOperation(3, clearParams); // clear
									}
								}
								listWord = refreshList();
								if (list65 && listWord)
								{
									int eraseIndex = index;
									uint32_t eraseListWord = listWord;
									int* eraseParams[2] = { &eraseIndex, (int*)&eraseListWord };
									list65->PerformOperation(4, eraseParams); // erase(integer)
								}
								advance = false;
							}
						}
					}
				}
				if (advance)
					++index;
				listWord = refreshList();
				count = listCount(listWord);
			} while (index < count);
		}
	}

	//  Thread handlers for character_Normal_Move_ctrl (native
	//  addresses in names): full per-frame bodies ported from
	//  the native disassembly (dispatch jump tables, gate word
	//  counts, Adjust counts and park/release tails verified
	//  per handler in the Purpose comments below).
	//  Handler native @0X55B6D0: 0 method(s), 1 local(s), no
	//  AdjustStackSize call in the native body. Purpose:
	//  one-shot trigger thread. State 0 (jump table
	//  @0x55B78C, states 0..3): when Cache params[0x814]
	//  is non-zero, dispatch _86A250(0x5E, {that word, -1})
	//  on the parent node (node+0x40), then gate on 1
	//  (shared with state 1). Zero Cache word parks
	//  directly. States 2/3 gate on 3. Park tail
	//  (@0x55B760): state = 2, SetSleepTime(-1.0f, false)
	//  (@0x48F2E0). Gate result -1 and out-of-range states
	//  release via PopFromCallstack (@0x48E470) only (no
	//  stack-size decrement; native never adjusts).
	//  Port: native @55B6D0 has no PushToCallStack here; no
	//  self-push added (hang in Scene::Start 0x13B broadcast).
	static void Handler_55B6D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		if (state == 0)
		{
			//  Port: native @55B6D0 has no PushToCallStack here; no self-push added.
			if (ParamWord(CacheScriptNode, 0x814) == 0)
			{
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			if (Node* const parent = node ? node->m_Parent : nullptr)
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x814), 0xffffffff };
				parent->_86A250(0x5e, buf);
			}
			if (!gate(1))
				return;
		}
		else if (state == 1)
		{
			if (!gate(1))
				return;
		}
		else if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Handler native @0X55CB50: 8 method(s), 1 local(s), AdjustStackSize(1).
	//  Purpose: field_60 idle thread for this script. State 0
	//  adjusts the 1-word frame; states 1/2 gate on 2
	//  (result 1 = stay); the shared tail sets state 1,
	//  sleep flags (bit 24 set / bit 25 clear =
	//  SetSleepFlags(true,false) @0x48CD00-clock read),
	//  reads the scene time and sets the sleep deadline
	//  -1. Other states drop the frame and pop
	//  (@0x48E470). No self-push in the native body.
	static void Handler_55CB50(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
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

	//  Handler native @0X55D760: 3 method(s), 5 local(s), AdjustStackSize(7).
	//  Purpose: Normal_Move slide-orientation driver.
	//  State 0 adjusts the 7-word frame; marker 0xF on the
	//  parent, its params[0x6C] = 0x32; local 1 = params[8]
	//  word of the parent params[0x64] node, local 0 = 0.
	//  When parent params[0x24] is set: TriggerGlobalScript
	//  (0x336, {params[0x24] world pos, parent world orient})
	//  (@0x88CA80/@0x88CAE0 reads) on that node; gate 1.
	//  Then send -3 {7, 3.0f, 0} to the parent params[0x9C]
	//  node. Gate 2: local 0 = Cache params[0x274] node's
	//  params[4] + 100. When local 1 is zero: Rand_number
	//  (@0x484FA0) to local 6; >= 0.5 dispatch _86A250(0x5E,
	//  {Cache params[0x718], Cache params[0x20C]}) on the
	//  parent and gate 9, else the 0x714 variant and gate 8,
	//  both into the state-10 park. Otherwise locals 2-4 =
	//  ConvertDirectionFromWorldSpace (@0x88CA20 on this
	//  node) of (local-1-node world pos - this world pos);
	//  gate 3; the dz<0 branch of the native comparison
	//  chain may set local 5. Local 5 zero: Rand_number to
	//  local 6; > 0.2 the 0x718 dispatch + gate 7, else
	//  0x714 + gate 6. Local 5 set: 0x710 dispatch, gate 4,
	//  send -14 {3} to the params[0x24] node, gate 5. All
	//  roads park state 10 + sleep -1. States 10/11 gate
	//  11 pop on any non-stay result. Other states drop the
	//  7-word frame and pop. Receivers verified from
	//  objdump (@0x55D760-0x55DEC4, table @0x55DED0).
	static void Handler_55D760(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 7; ++i)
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
		auto randNumber = [&]() -> float {
			float value = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&value);
			return value;
		};
		auto dispatch5e = [&](Node* recv, const uint32_t cacheOff) {
			uint32_t buf[2] = { ParamWord(CacheScriptNode, cacheOff), ParamWord(CacheScriptNode, 0x20c) };
			if (recv)
				recv->_86A250(0x5e, buf);
		};
		if (state < 0 || state > 0xb)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3Body;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10:
		case 0xb:
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0xb);
				if (result == 1)
					return;
			}
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(7);
		//  Port: native @55D760 has no PushToCallStack here; no self-push added.
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x32);
			thread->CurrentLocalSlot(0) = 0;
			thread->CurrentLocalSlot(1) = (int)ParamWord(ParamNode(parent, 0x64), 0x8);
			if (ParamWord(parent, 0x24) != 0)
			{
				Node* const target24 = ParamNode(parent, 0x24);
				if (target24)
				{
					Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
					target24->GetWorldPos(pos);
					int orientBuf[4] = { 0, 0, 0, 0 };
					if (parent)
						parent->GetWorldOrient(orientBuf);
					const float* pp = reinterpret_cast<const float*>(&pos);
					float buf[7];
					buf[0] = pp[0];
					buf[1] = pp[1];
					buf[2] = pp[2];
					for (int i = 0; i < 4; ++i)
					{
						float f;
						std::memcpy(&f, &orientBuf[i], sizeof(f));
						buf[3 + i] = f;
					}
					target24->TriggerGlobalScript(0x336, buf);
				}
				goto Gate1Entry;
			}
		}
	Gate1:
		if (!gate(1))
			return;
		goto AfterGate1;
	Gate1Entry:
		if (!gate(1))
			return;
	AfterGate1:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[3] = { 7, 0x40400000, 0 };
			SendScript(ParamNode(parent, 0x9c), -3, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			thread->CurrentLocalSlot(0) = (int)(ParamWord(cache274, 0x4) + 100);
		}
		if (thread->CurrentLocalSlot(1) == 0)
		{
			const float r = randNumber();
			slotF(6) = r;
			Node* const parent = node ? node->m_Parent : nullptr;
			if (0.5f <= r)
			{
				dispatch5e(parent, 0x718);
				goto Gate9Entry;
			}
			dispatch5e(parent, 0x714);
			goto Gate8Entry;
		}
		{
			Node* const slot1Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
			const bool slot1Live = slot1Node && IsRegisteredNode(slot1Node);
			Vector4f posA(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f posB(0.0f, 0.0f, 0.0f, 0.0f);
			if (slot1Live)
				slot1Node->GetWorldPos(posA);
			if (node)
				node->GetWorldPos(posB);
			const float* pa = reinterpret_cast<const float*>(&posA);
			const float* pb = reinterpret_cast<const float*>(&posB);
			float conv[4] = { pa[0] - pb[0], pa[1] - pb[1], pa[2] - pb[2], 0.0f };
			if (node)
				node->ConvertDirectionFromWorldSpaceV4(reinterpret_cast<int*>(conv));
			slotF(2) = conv[0];
			slotF(3) = conv[1];
			slotF(4) = conv[2];
		}
	Gate3:
		if (!gate(3))
			return;
	Gate3Body:
		thread->CurrentLocalSlot(5) = 0;
		if (slotF(4) < 0.0f)
		{
			const float dx = slotF(2);
			const float dz = slotF(4);
			bool bVar8;
			float fVar4;
			if (dx <= 0.0f)
			{
				bVar8 = dx < dz;
				fVar4 = dz;
			}
			else
			{
				bVar8 = -dz < dx;
				fVar4 = -dz;
			}
			if (!bVar8 && fVar4 != dx)
				thread->CurrentLocalSlot(5) = 1;
		}
		if (thread->CurrentLocalSlot(5) == 0)
		{
			const float r = randNumber();
			slotF(6) = r;
			Node* const parent = node ? node->m_Parent : nullptr;
			if (0.2f < r)
			{
				dispatch5e(parent, 0x718);
				goto Gate7Entry;
			}
			dispatch5e(parent, 0x714);
			goto Gate6Entry;
		}
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			dispatch5e(parent, 0x710);
		}
	Gate4:
		if (!gate(4))
			return;
		{
			uint32_t buf = 3;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate5:
		if (!gate(5))
			return;
	Gate9:
		goto Gate9Entry;
	Gate8:
		goto Gate8Entry;
	Gate7:
		goto Gate7Entry;
	Gate6:
		goto Gate6Entry;
	Gate9Entry:
		if (!gate(9))
			return;
		goto Park10;
	Gate8Entry:
		if (!gate(8))
			return;
		goto Park10;
	Gate7Entry:
		if (!gate(7))
			return;
		goto Park10;
	Gate6Entry:
		if (!gate(6))
			return;
	Park10:
		thread->SetCurrentStackState(10);
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Handler native @0X55DF70: 0 method(s), 6 local(s), AdjustStackSize(6).
	//  Purpose: Normal_Move idle-sleep driver. State 0
	//  adjusts the 6-word frame; when Cache params[0x768]
	//  is set, dispatch _86A250(0x5E, {that word, -1}) on
	//  the parent and gate 1, else local 0 = 2 and fall into
	//  the LAB section directly. LAB: local 3 = (parent
	//  GetLodDistance (@0x493F70) < 30.0); local 4 = 1;
	//  local 5 = poll prop 0x285 (@0x86A6A0) on the parent
	//  params[0x58] node when parent params[0x24] is zero,
	//  else prop 0x2AF on the parent params[0x24] node;
	//  local 5 in {4, 0xB, 0x16, 0x1C, 0x1D} clears local 4.
	//  Park: state 2 + sleep 3.0. States 2/3 gate 3; when
	//  LOD >= 20.0, local 4 is zero, or Rand_number
	//  (@0x484FA0) >= 0.3 they take the state-8 rand-sleep
	//  park; else AddScriptProperty(0x83, -2000 bits)
	//  (@0x869EA0) and TriggerGlobalScript(0x602, {2}) on
	//  the parent params[0x58] node. Gate 4 sends -3
	//  {Rand_integer (@0x484F80) + 8, 1.0f bits, 0} to the
	//  parent params[0x9C] node. Gate 5 parks state 6 +
	//  sleep 1.0. States 6/7 gate 7 into state 8 + sleep
	//  Rand_number*5. States 8/9 gate 9; local 1 keeps
	//  0x1D/0x1E as 0x1F else Rand_integer(31); by range it
	//  dispatches _86A250(0x5E, {Cache params[0x768/76C/770/
	//  778/774], -1}) on the parent (ranges ..0xF gate 10,
	//  0x10..0x14 gate 11, 0x15..0x1C gate 14, 0x1D..0x1E
	//  gate 15, 0x1F gate 16), all into the state-2 park.
	//  The 0x10..0x14 range continues after gate 11: when
	//  local 4 is set, LOD < 35.0: marker 0xD6 on Cache and
	//  send -15 {raw Cache params[0x3D8] list word at
	//  Global63 stride*0x234 (Rand_number >= 0.5) or
	//  *0x230, parent} to the Cache params[0x254] node's
	//  params[0x3C] node; gates 13/12 into the park. Other
	//  states drop the 6-word frame and pop. Receivers
	//  verified from objdump (@0x55DF70-0x55E5BB, table
	//  @0x55E5BC).
	static void Handler_55DF70(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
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
		auto randInteger = [&](const int bound) -> int {
			int buf[2] = { 0, bound };
			if (tBuiltin)
				tBuiltin->Rand_integer(buf);
			return buf[0];
		};
		auto randNumber = [&]() -> float {
			float value = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&value);
			return value;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n)
				n->GetScriptEntityPropertyValue(prop, (uint8_t*)&word);
			return word;
		};
		if (state < 0 || state > 0x10)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2:
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto Park8Rand;
		case 8:
		case 9: goto Gate9;
		case 10: goto Gate10Only;
		case 0xb: goto Gate11Only;
		case 0xc: goto Gate12Only;
		case 0xd: goto Gate13Only;
		case 0xe: goto Gate14Only;
		case 0xf: goto Gate15Only;
		case 0x10: goto Gate16Only;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(6);
		//  Port: native @55DF70 has no PushToCallStack here; no self-push added.
		if (ParamWord(CacheScriptNode, 0x768) != 0)
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x768), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		else
		{
			thread->CurrentLocalSlot(0) = 2;
			goto Lab;
		}
	Gate1:
		if (!gate(1))
			return;
	Lab:
		thread->CurrentLocalSlot(3) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent && parent->GetLodDistance() < 30.0f)
				thread->CurrentLocalSlot(3) = 1;
			thread->CurrentLocalSlot(4) = 1;
			uint32_t polled;
			if (ParamWord(parent, 0x24) == 0)
				polled = pollScriptWord(ParamNode(parent, 0x58), 0x285);
			else
				polled = pollScriptWord(ParamNode(parent, 0x24), 0x2af);
			thread->CurrentLocalSlot(5) = (int)polled;
			if (polled == 4 || polled == 0xb || polled == 0x16 || polled == 0x1c || polled == 0x1d)
				thread->CurrentLocalSlot(4) = 0;
		}
		goto Park2;
	Gate3:
		if (!gate(3))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			const float lod = parent ? parent->GetLodDistance() : 0.0f;
			if (20.0f <= lod || thread->CurrentLocalSlot(4) == 0 || 0.3f <= randNumber())
				goto Park8Rand;
			if (Node* const p58 = ParamNode(parent, 0x58))
			{
				uint32_t neg2000 = 0xfffff830;
				p58->AddScriptProperty(0x83, &neg2000);
				uint32_t trigBuf = 2;
				p58->TriggerGlobalScript(0x602, &trigBuf);
			}
		}
	Gate4:
		if (!gate(4))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[3] = { (uint32_t)(randInteger(3) + 8), 0x3f800000, 0 };
			SendScript(ParamNode(parent, 0x9c), -3, buf);
		}
	Gate5:
		if (!gate(5))
			return;
		thread->SetCurrentStackState(6);
		thread->SetSleepTime(1.0f, false);
		return;
	Park8Rand:
		thread->SetCurrentStackState(8);
		thread->SetSleepTime(randNumber() * 5.0f, false);
		return;
	Gate9:
		if (!gate(9))
			return;
		{
			int v = thread->CurrentLocalSlot(1);
			if (v == 0x1d || v == 0x1e)
			{
				v = 0x1f;
				thread->CurrentLocalSlot(1) = v;
			}
			else
			{
				v = randInteger(0x1f);
				thread->CurrentLocalSlot(1) = v;
			}
			Node* const parent = node ? node->m_Parent : nullptr;
			auto dispatch5e = [&](const uint32_t cacheOff) {
				uint32_t buf[2] = { ParamWord(CacheScriptNode, cacheOff), 0xffffffff };
				if (parent)
					parent->_86A250(0x5e, buf);
			};
			if (0 <= v && v <= 0xf)
			{
				dispatch5e(0x768);
				goto Park2Gate10;
			}
			if (0x10 <= v && v <= 0x14)
			{
				dispatch5e(0x76c);
				goto RangeB;
			}
			if (0x15 <= v && v <= 0x1c)
			{
				dispatch5e(0x770);
				goto Park2Gate14;
			}
			if (0x1d <= v && v <= 0x1e)
			{
				dispatch5e(0x778);
				goto Gate15Only;
			}
			if (v == 0x1f)
			{
				dispatch5e(0x774);
				goto Gate16Entry;
			}
			goto Park2;
		}
	Gate16Only:
		if (!gate(0x10))
			return;
		goto Park2;
	Gate16Entry:
		if (!gate(0x10))
			return;
		goto Park2;
	Park2Gate10:
		if (!gate(0xa))
			return;
		goto Park2;
	Gate10Only:
		if (!gate(0xa))
			return;
		goto Park2;
	Park2Gate14:
		if (!gate(0xe))
			return;
		goto Park2;
	Gate14Only:
		if (!gate(0xe))
			return;
		goto Park2;
	Gate15Only:
		if (!gate(0xf))
			return;
		goto Park2;
	Gate12Only:
		if (!gate(0xc))
			return;
		goto Park2;
	Gate13Only:
		if (!gate(0xd))
			return;
		goto Park2;
	RangeB:
		if (!gate(0xb))
			return;
		goto Gate11OnlyContinue;
	Gate11Only:
		if (!gate(0xb))
			return;
	Gate11OnlyContinue:
		if (thread->CurrentLocalSlot(4) == 0)
			goto Park2;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (35.0f <= (parent ? parent->GetLodDistance() : 0.0f))
				goto Park2;
			const float r = randNumber();
			Node* const node254 = ParamNode(CacheScriptNode, 0x254);
			const uint32_t targetWord = ParamWord(node254, 0x3c);
			Node* const targetNode = (Node*)(uintptr_t)targetWord;
			const bool targetLive = targetNode && IsRegisteredNode(targetNode);
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3d8);
			uint32_t byteScale = 0x230;
			if (0.5f <= r)
				byteScale = 0x234;
			uint32_t elemWord = 0;
			if (listWord && GlobalScriptsArray[65])
			{
				const uint32_t stride = *reinterpret_cast<const uint32_t*>((const char*)GlobalScriptsArray[65] + 0x24);
				const char* const stage1 = *reinterpret_cast<char* const*>((const char*)(uintptr_t)listWord + 4);
				const char* const stage2 = stage1 ? *reinterpret_cast<char* const*>(stage1 + 4) : nullptr;
				if (stage2)
					elemWord = *reinterpret_cast<const uint32_t*>(stage2 + (size_t)stride * byteScale);
			}
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xd6);
			uint32_t buf[2] = { elemWord, (uint32_t)(uintptr_t)parent };
			if (targetLive)
				SendScript(targetNode, -15, buf);
			if (!gate(0.5f <= r ? 0xd : 0xc))
				return;
		}
		goto Park2;
	Park2:
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(3.0f, false);
		return;
	}

	//  Handler native @0X55F040: 2 method(s), 2 local(s), AdjustStackSize(2).
	//  Purpose: Normal_Move mode-exit driver. State 0
	//  adjusts the 2-word frame; marker 0x78 on the
	//  params[0x24] node and its params[0x33C] = -1000.0f
	//  bits; marker 0xF on the parent, its params[0x6C] = 1;
	//  marker 3 on this node, params[0x14] = 0;
	//  TriggerGlobalScript(0x544, {parent AnimLayer
	//  GetTargetAnimNode (@0x50B490)}) on the Cache
	//  params[0x6E0] node. Gate 1 dispatches _86A250(0x5E,
	//  {Cache params[0x6E0], -1}) on the parent. Gate 2
	//  calls SetBlendFinishedEvent (@0x5011A0, Cache
	//  params[0x208]) on the parent AnimLayer and sends
	//  -14 {0} to the params[0x24] node. Gate 3: when
	//  params[0x28] is set, send -20 {w74-1, 0, w78, 0}
	//  (params+0x70 block) to it; gate 4 sends -21 with the
	//  negated up vector (@0x487F10 on tBuiltin) to it;
	//  gate 5 enters the LAB section. There, when the
	//  parent is Common params[0x84], send -93
	//  {params[0x6C] * TimePassed} to the params[0x38] node
	//  and gate 6. Marker 0 on the params[0x24] node, its
	//  params[0x24] = parent params[0x50]. When params[0x18]
	//  and [0x1C] are both zero and the parent velocity is
	//  not the zero vector (@0x487F70) and parent
	//  params[0xF4] is zero: when params[0x28] is set send
	//  -20 {w74, 0, w78, 0} to it and gate 7; then
	//  TriggerGlobalScript(0x642, null) on this node and
	//  gate 8. Tail: state 9 + frame wait. States 9/10 gate
	//  10 into the tail. Other states drop the 2-word frame
	//  and pop. Receivers verified from objdump
	//  (@0x55F040-0x55F601, table @0x55F604).
	static void Handler_55F040(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 2; ++i)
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
		if (state < 0 || state > 10)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9:
		case 10:
			if (!gate(10))
				return;
			goto Tail9;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(2);
		//  Port: native @55F040 has no PushToCallStack here; no self-push added.
		{
			if (Node* const target24 = ParamNode(node, 0x24))
				target24->_86B4B0(0x78);
			SetParamWord(ParamNode(node, 0x24), 0x33c, 0xfffffc18);
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 1);
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, 0);
			Node* const animNode = parent ? static_cast<AnimLayer*>(parent)->GetTargetAnimNode() : nullptr;
			uint32_t trigBuf = (uint32_t)(uintptr_t)animNode;
			if (Node* const cache6e0 = ParamNode(CacheScriptNode, 0x6e0))
				cache6e0->TriggerGlobalScript(0x544, &trigBuf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x6e0), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				static_cast<AnimLayer*>(parent)->SetBlendFinishedEvent(ParamWord(CacheScriptNode, 0x208));
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate3:
		if (!gate(3))
			return;
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			const float buf[4] = {
				paramFloat(target28, 0x74) - 1.0f,
				0.0f,
				paramFloat(target28, 0x78),
				0.0f,
			};
			SendScript(target28, -20, buf);
			goto Gate4Entry;
		}
		goto Lab;
	Gate4:
		goto Gate4Entry;
	Gate5:
		goto Gate5Entry;
	Gate4Entry:
		if (!gate(4))
			return;
		{
			Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			const float* up = reinterpret_cast<const float*>(&upVec);
			const float buf[4] = { -up[0], -up[1], -up[2], 0.0f };
			SendScript(ParamNode(node, 0x28), -21, buf);
		}
	Gate5Entry:
		if (!gate(5))
			return;
	Lab:
		if (node && (uint32_t)(uintptr_t)node->m_Parent == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const target38 = ParamNode(node, 0x38);
			const float scaled = paramFloat(node, 0x6c) * Scene::TimePassed;
			SendScript(target38, -93, &scaled);
			goto Gate6Entry;
		}
		goto AfterGate6;
	Gate6:
		if (!gate(6))
			return;
		goto AfterGate6;
	Gate6Entry:
		if (!gate(6))
			return;
	AfterGate6:
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0);
		SetParamWord(ParamNode(node, 0x24), 0x24, ParamWord(parent, 0x50));
	}
	if (ParamWord(node, 0x18) != 0 || ParamWord(node, 0x1c) != 0)
		goto Tail9;
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		const float vx = paramFloat(parent, 0x44);
		const float vy = paramFloat(parent, 0x48);
		const float vz = paramFloat(parent, 0x4c);
		Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);
		const float* zv = reinterpret_cast<const float*>(&zeroVec);
		const bool velIsZero = (vx == zv[0] && vy == zv[1] && vz == zv[2]);
		if (velIsZero || ParamWord(parent, 0xf4) != 0)
			goto Tail9;
	}
	if (ParamWord(node, 0x28) != 0)
	{
		Node* const target28 = ParamNode(node, 0x28);
		const float buf[4] = {
			paramFloat(target28, 0x74),
			0.0f,
			paramFloat(target28, 0x78),
			0.0f,
		};
		SendScript(target28, -20, buf);
		goto Gate7Entry;
	}
	goto Trig642;
	Gate7:
		if (!gate(7))
			return;
		goto Trig642;
	Gate7Entry:
		if (!gate(7))
			return;
	Trig642:
		if (node)
			node->TriggerGlobalScript(0x642, nullptr);
	Gate8:
		if (!gate(8))
			return;
	Tail9:
		thread->SetCurrentStackState(9);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Native 0x55B7A0 (helper called from Handler_561370
	//  LAB tail with (thread, buf{elemBits, 2, 1}); caller
	//  sets CurrentScriptNode = this node first). Purpose:
	//  when the parent AnimLayer target anim node
	//  (@0x50B490) differs from buf[0], dispatch
	//  _86A250(0x5E, {buf[0], -1}) on the parent, send
	//  -14 {0} to the params[0x24] node, dispatch
	//  _86A250(0x4A, null) on the parent (each step bails
	//  when the thread gains a saved callstack), journal
	//  marker 0xF on the parent and store buf[1] into its
	//  params[0x6C]; when parent params[0x14] == 7 send -7
	//  {buf[2]} to the params[0x2C] node. Verified from
	//  objdump (@0x55B7A0-0x55B85D).
	static void Helper_55B7A0(ScriptThread* thread, const uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const parent = node->m_Parent;
		Node* const animNode = parent ? static_cast<AnimLayer*>(parent)->GetTargetAnimNode() : nullptr;
		if ((uint32_t)(uintptr_t)animNode == buf[0])
			return;
		{
			uint32_t dispatchBuf[2] = { buf[0], 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, dispatchBuf);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t sendBuf = 0;
			SendScript(ParamNode(node, 0x24), -14, &sendBuf);
		}
		if (thread->HasSavedCallStack())
			return;
		if (parent)
			parent->_86A250(0x4a, nullptr);
		if (thread->HasSavedCallStack())
			return;
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, buf[1]);
		if (ParamWord(parent, 0x14) == 7)
		{
			uint32_t sendBuf = buf[2];
			SendScript(ParamNode(node, 0x2c), -7, &sendBuf);
		}
	}

	//  Handler native @0X561370: 1 method(s), 2 local(s), AdjustStackSize(4).
	//  Purpose: Normal_Move slide-mode driver. State 0
	//  adjusts the 4-word frame; marker 0xF on the parent,
	//  its params[0x6C] = 2; local 0 = 0. Shared section:
	//  when parent params[0x10C] is zero,
	//  StoreMethodInformation (@0x48CDF0) to Handler_568960
	//  and gate 1; when the parent is Common params[0x84],
	//  send -93 {params[0x70] * TimePassed} to the
	//  params[0x38] node and gate 2. Locals 1-3 = parent
	//  velocity (params+0x44/48/4C). Z <= 0: when parent
	//  params[0x14] == 7 send -7 {0} to the params[0x2C]
	//  node (gate 3); when params[0x28] is set send -6
	//  {2,10,1,0} (gate 4), -17 {params+0x70 block, 0}
	//  (gate 5) and -11 {params+0x10 quat, 0} (gate 6) to
	//  it; tail state 7 + frame wait. Z > 0 LAB section:
	//  when local 0 and params[0x28] are set, send -6
	//  {10,10,10,0} (gate 10), -16 {parent54*0.15+t70, 0,
	//  parent5C, 0, t70,t74,t78, 0} (gate 11), -7
	//  {parent5C*0.25+t78, 0, t78, 0, parent54,58,5C, 0}
	//  (gate 12) and -11 quat (gate 13) to the params[0x28]
	//  node (t70 block / parent54 block are params+0x70 /
	//  +0x54 floats). Then, when Z > 0: marker 0x195 on
	//  Cache; Helper_55B7A0 with the Cache params[0x6D4]
	//  list element at index params[0x38] node's
	//  params[0xB4] (gate 14) or params[0x3C] node's
	//  params[0x248] when params[0x38] is zero (gate 15).
	//  Marker 0 on the params[0x24] node, its params[0x24]
	//  = parent params[0x50]; tail state 0x10 + frame wait.
	//  States 7/8 gate 8, store a null method, gate 9 into
	//  the LAB section; states 0x10/0x11 gate 0x11 into the
	//  shared section. Other states drop the 4-word frame
	//  and pop. Receivers verified from objdump
	//  (@0x561370-0x561C0C, table @0x561C10).
	static void Handler_561370(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
		auto listElem65 = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				listType->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		if (state < 0 || state > 0x11)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7:
		case 8:
			if (!gate(8))
				return;
			thread->StoreMethodInformation(&Handler_561370, -1, nullptr, node, nullptr);
			goto Gate9Flow;
		case 9:
			goto Gate9Flow;
		case 10: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc: goto Gate12;
		case 0xd: goto Gate13;
		case 0xe: goto Gate14;
		case 0xf: goto Gate15;
		case 0x10:
		case 0x11:
			if (!gate(0x11))
				return;
			goto StoreCheck;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(4);
		//  Port: native @561370 has no PushToCallStack here; no self-push added.
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 2);
			thread->CurrentLocalSlot(0) = 0;
		}
		goto StoreCheck;
	Gate9Flow:
		if (!gate(9))
			return;
		goto Lab;
	StoreCheck:
		if (ParamWord(node ? node->m_Parent : nullptr, 0x10c) == 0)
		{
			thread->StoreMethodInformation(&Handler_561370, -1, &Handler_568960,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		Gate1:
			if (!gate(1))
				return;
		}
		if (node && (uint32_t)(uintptr_t)node->m_Parent == ParamWord(CommonScriptNode, 0x84))
		{
			{
				Node* const target38 = ParamNode(node, 0x38);
				const float scaled = paramFloat(node, 0x70) * Scene::TimePassed;
				SendScript(target38, -93, &scaled);
			}
		Gate2:
			if (!gate(2))
				return;
		}
		slotF(1) = paramFloat(node ? node->m_Parent : nullptr, 0x44);
		slotF(2) = paramFloat(node ? node->m_Parent : nullptr, 0x48);
		slotF(3) = paramFloat(node ? node->m_Parent : nullptr, 0x4c);
		if (slotF(3) <= 0.0f)
		{
			if (ParamWord(parent, 0x14) == 7)
			{
				{
					uint32_t buf = 0;
					SendScript(ParamNode(node, 0x2c), -7, &buf);
				}
			Gate3:
				if (!gate(3))
					return;
			}
			if (ParamWord(node, 0x28) != 0)
			{
				{
					Node* const target28 = ParamNode(node, 0x28);
					const float buf[4] = { 2.0f, 10.0f, 1.0f, 0.0f };
					SendScript(target28, -6, buf);
				}
			Gate4:
				if (!gate(4))
					return;
				{
					Node* const target28 = ParamNode(node, 0x28);
					uint32_t buf[4] = {
						ParamWord(target28, 0x70),
						ParamWord(target28, 0x74),
						ParamWord(target28, 0x78),
						0,
					};
					SendScript(target28, -17, buf);
				}
			Gate5:
				if (!gate(5))
					return;
				{
					Node* const target28 = ParamNode(node, 0x28);
					uint32_t buf[5] = {
						ParamWord(target28, 0x10),
						ParamWord(target28, 0x14),
						ParamWord(target28, 0x18),
						ParamWord(target28, 0x1c),
						0,
					};
					SendScript(target28, -11, buf);
				}
			Gate6:
				if (!gate(6))
					return;
			}
			thread->SetCurrentStackState(7);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
	Lab:
		if (thread->CurrentLocalSlot(0) != 0 && ParamWord(node, 0x28) != 0)
		{
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float buf[4] = { 10.0f, 10.0f, 10.0f, 0.0f };
				SendScript(target28, -6, buf);
			}
		Gate10:
			if (!gate(10))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float t70 = paramFloat(target28, 0x70);
				const float t74 = paramFloat(target28, 0x74);
				const float t78 = paramFloat(target28, 0x78);
				const float p54 = paramFloat(parent, 0x54);
				const float p58 = paramFloat(parent, 0x58);
				const float p5c = paramFloat(parent, 0x5c);
				const float buf[8] = { p54 * 0.15f + t70, 0.0f, p5c, 0.0f, t70, t74, t78, 0.0f };
				SendScript(target28, -16, buf);
			}
		Gate11:
			if (!gate(0xb))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float t70 = paramFloat(target28, 0x70);
				const float t74 = paramFloat(target28, 0x74);
				const float t78 = paramFloat(target28, 0x78);
				const float p54 = paramFloat(parent, 0x54);
				const float p58 = paramFloat(parent, 0x58);
				const float p5c = paramFloat(parent, 0x5c);
				const float buf[8] = { p5c * 0.25f + t78, 0.0f, t78, 0.0f, p54, p58, p5c, 0.0f };
				SendScript(target28, -7, buf);
			}
		Gate12:
			if (!gate(0xc))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				uint32_t buf[5] = {
					ParamWord(target28, 0x10),
					ParamWord(target28, 0x14),
					ParamWord(target28, 0x18),
					ParamWord(target28, 0x1c),
					0,
				};
				SendScript(target28, -11, buf);
			}
		Gate13:
			if (!gate(0xd))
				return;
		}
		if (0.0f < slotF(3))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x195);
			uint32_t elemWord;
			int gateIndex;
			if (ParamWord(node, 0x38) == 0)
			{
				const int index = (int)ParamWord(ParamNode(node, 0x3c), 0x248);
				elemWord = listElem65(ParamWord(CacheScriptNode, 0x6d4), index);
				gateIndex = 0xf;
			}
			else
			{
				const int index = (int)ParamWord(ParamNode(node, 0x38), 0xb4);
				elemWord = listElem65(ParamWord(CacheScriptNode, 0x6d4), index);
				gateIndex = 0xe;
			}
			{
				uint32_t buf[3] = { elemWord, 2, 1 };
				ScriptThread::CurrentScriptNode = node;
				Helper_55B7A0(thread, buf);
			}
			if (!gate(gateIndex))
				return;
		}
	Gate14:
		if (!gate(0xe))
			return;
		goto LabTail;
	Gate15:
		if (!gate(0xf))
			return;
	LabTail:
		{
			if (Node* const target24 = ParamNode(node, 0x24))
				target24->_86B4B0(0);
			SetParamWord(ParamNode(node, 0x24), 0x24, ParamWord(parent, 0x50));
		}
		thread->SetCurrentStackState(0x10);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Handler native @0X563400: 3 method(s), 4 local(s), AdjustStackSize(8).
	//  Purpose: Normal_Move slide-position driver. State 0
	//  adjusts the 8-word frame; marker 0xF on the parent,
	//  its params[0x6C] = 0x38; local 0 = Cache
	//  params[0x7BC]; dispatch _86A250(0x5E, {local 0, Cache
	//  params[0x1FC]}) on the parent. Gate 1 sends -14 {3} to
	//  the params[0x24] node. Gate 2 journals marker 9 on
	//  the parent, clears its params[0x34], calls
	//  SetUpdateAbsolute(true) (@0x5230B0) on the parent
	//  MotionLayer, copies the params[0x24] node's
	//  params+0x3C block into locals 1-3 and 4-6, runs
	//  TriggerScript(0x45,0x60) then (0x44,0x5F) with that
	//  block on the local-0 node (@0x86A2B0), and recomputes
	//  local 2 = ((w40 - 0.45) + first-buf[1]) - second-buf[1].
	//  Gate 3 journals marker 0x49 on the params[0x24] node,
	//  stores locals 4-6 into its params+0x23C, sends -17
	//  (null) to it. Gate 4 clears local 7. The shared LAB
	//  tail advances local 7 by Scene::TimePassed clamped to
	//  [0,1], lerps locals 1-3 toward the parent params+0x164
	//  block by it and stores via MotionLayer::SetWorldEndPos
	//  (@0x543B40) on the parent, then state 5 + frame wait.
	//  States 5/6 gate 6 into the LAB tail. Other states drop
	//  the 8-word frame and pop. Receivers verified from
	//  objdump (@0x563400-0x563AA8, table @0x563AAC).
	static void Handler_563400(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 8; ++i)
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
		if (state < 0 || state > 6)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5:
		case 6:
			if (!gate(6))
				return;
			goto Lab;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(8);
		//  Port: native @563400 has no PushToCallStack here; no self-push added.
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x38);
			thread->CurrentLocalSlot(0) = (int)ParamWord(CacheScriptNode, 0x7bc);
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7bc), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			uint32_t buf = 3;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(9);
			SetParamWord(parent, 0x34, 0);
			if (parent)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
					motion->SetUpdateAbsolute(true);
			}
			Node* const target24 = ParamNode(node, 0x24);
			const float w3c = paramFloat(target24, 0x3c);
			const float w40 = paramFloat(target24, 0x40);
			const float w44 = paramFloat(target24, 0x44);
			slotF(1) = w3c;
			slotF(2) = w40;
			slotF(3) = w44;
			slotF(4) = w3c;
			slotF(5) = w40;
			slotF(6) = w44;
			Node* const slot0Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
			const bool slot0Live = slot0Node && IsRegisteredNode(slot0Node);
			float bufA[4] = { w3c, w40, w44, 0.0f };
			if (slot0Live)
				slot0Node->TriggerScript(0x45, 0x60, (const uint8_t*)bufA);
			float bufB[4] = { w3c, w40, w44, 0.0f };
			if (slot0Live)
				slot0Node->TriggerScript(0x44, 0x5f, (const uint8_t*)bufB);
			slotF(2) = ((w40 - 0.45f) + bufA[1]) - bufB[1];
		}
	Gate3:
		if (!gate(3))
			return;
		{
			Node* const target24 = ParamNode(node, 0x24);
			if (target24)
				target24->_86B4B0(0x49);
			SetParamWord(target24, 0x23c, (uint32_t)thread->CurrentLocalSlot(4));
			SetParamWord(target24, 0x240, (uint32_t)thread->CurrentLocalSlot(5));
			SetParamWord(target24, 0x244, (uint32_t)thread->CurrentLocalSlot(6));
			SendScript(target24, -17, nullptr);
		}
	Gate4:
		if (!gate(4))
			return;
		slotF(7) = 0.0f;
	Lab:
		{
			float t = slotF(7) + Scene::TimePassed;
			if (t < 0.0f)
				t = 0.0f;
			if (1.0f < t)
				t = 1.0f;
			slotF(7) = t;
			Node* const parent = node ? node->m_Parent : nullptr;
			const float base0 = paramFloat(parent, 0x164);
			const float base1 = paramFloat(parent, 0x168);
			const float base2 = paramFloat(parent, 0x16c);
			const float blend = 1.0f - t;
			Vector4f endPos(slotF(1) * t + base0 * blend,
			                slotF(2) * t + base1 * blend,
			                slotF(3) * t + base2 * blend,
			                0.0f);
			if (parent)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
					motion->SetWorldEndPos(endPos);
			}
		}
		thread->SetCurrentStackState(5);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Handler native @0X563B10: 5 method(s), 2 local(s), AdjustStackSize(4).
	//  Purpose: Normal_Move stance-swap trigger thread.
	//  State 0 adjusts the 4-word frame, stores local 3 =
	//  params[0x30] node's params[0x20]; when that word is
	//  a live node whose prop 1 polls (@0x869E80) 0xB, 0x13,
	//  0x12 or 0x11 (re-polled in that order), poll prop
	//  0x6C0 (@0x86A6A0) on it and TriggerGlobalScript
	//  (0x188, null) (@0x86A340) on the polled node, then
	//  gate 1. The shared section journals marker 0xF on
	//  the parent and stores 8 into its params[0x6C];
	//  marker 0 on the params[0x24] node and clears its
	//  params[0x24]; marker 0x12A on Cache; dispatches
	//  _86A250(0x5E, {nested Cache params[0x528] element
	//  [parent params[0x24] index][12], Cache params[0x200]})
	//  on the parent; gate 2; send -14 {0} to the
	//  params[0x24] node; gate 3; park state 4 with sleep
	//  -1. States 4/5 gate 5 into the state-6 park;
	//  states 6/7 gate 7 into the same park. Other states
	//  drop the 4-word frame and pop. Receivers verified
	//  from objdump (@0x563B10-0x563DA0, table @0x563DA4).
	static void Handler_563B10(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
		auto wordNode = [&](const uint32_t word) -> Node* {
			Node* const wordPtr = (Node*)(uintptr_t)word;
			return (wordPtr && IsRegisteredNode(wordPtr)) ? wordPtr : nullptr;
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			goto Park6;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto Park6;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(4);
		//  Port: native @563B10 has no PushToCallStack here; no self-push added.
		thread->CurrentLocalSlot(3) = (int)ParamWord(ParamNode(node, 0x30), 0x20);
		if (thread->CurrentLocalSlot(3) != 0)
		{
			Node* const slot3Node = wordNode((uint32_t)thread->CurrentLocalSlot(3));
			bool hit = pollWord(slot3Node, 1) == 0xb;
			if (!hit)
				hit = pollWord(slot3Node, 1) == 0x13;
			if (!hit)
				hit = pollWord(slot3Node, 1) == 0x12;
			if (!hit)
				hit = pollWord(slot3Node, 1) == 0x11;
			if (hit)
			{
				uint32_t polled = (uint32_t)thread->CurrentLocalSlot(3);
				if (slot3Node)
					slot3Node->GetScriptEntityPropertyValue(0x6c0, (uint8_t*)&polled);
				if (Node* const trigNode = wordNode(polled))
					trigNode->TriggerGlobalScript(0x188, nullptr);
				goto Gate1Entry;
			}
			goto AfterGate1;
		}
		goto AfterGate1;
	Gate1:
		if (!gate(1))
			return;
		goto AfterGate1;
	Gate1Entry:
		if (!gate(1))
			return;
	AfterGate1:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 8);
			if (Node* const target24 = ParamNode(node, 0x24))
				target24->_86B4B0(0);
			SetParamWord(ParamNode(node, 0x24), 0x24, 0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x12a);
			uint32_t elem = 0;
			{
				DataType* const outerType = (DataType*)GlobalScriptsArray[203];
				DataType* const innerType = (DataType*)GlobalScriptsArray[65];
				auto listElem = [&](DataType* listType, const uint32_t listWord, const int index) -> uint32_t {
					uint32_t elementWord = 0;
					if (listType && listWord)
					{
						int elemIndex = index;
						int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
						listType->PerformOperation(10, getParams);
					}
					return elementWord;
				};
				const int index = (int)ParamWord(parent, 0x24);
				const uint32_t outerWord = listElem(outerType, ParamWord(CacheScriptNode, 0x528), index);
				elem = listElem(innerType, outerWord, 12);
			}
			uint32_t buf[2] = { elem, ParamWord(CacheScriptNode, 0x200) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate3:
		if (!gate(3))
			return;
		thread->SetCurrentStackState(4);
		thread->SetSleepTime(-1.0f, false);
		return;
	Park6:
		thread->SetCurrentStackState(6);
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Handler native @0X565360: 1 method(s), 4 local(s), AdjustStackSize(6).
	//  Purpose: Normal_Move lean-rotate driver. State 0
	//  adjusts the 6-word frame; marker 0xF on the parent,
	//  its params[0x6C] = 10; marker 0x12A on Cache; local 3
	//  = nested Cache params[0x528] float element
	//  [parent params[0x24] index][0] (Global[203]/[65]
	//  PerformOperation modelling, as in Handler_56C0A0);
	//  dispatch _86A250(0x5E, {local 3 bits, -1}) on the
	//  parent. Gate 1 sends -14 {1} to the params[0x24]
	//  node. Gate 2 enters the LAB section: when
	//  params[0x28] is set, local 4 = -0.1 * params[0x24]
	//  params+0x10C clamped above at 1.5707964 (pi/2);
	//  marker 6 on the parent params[0x28] node; local 5 =
	//  that node's params[0x28] list(entity) element 20;
	//  when that element lives and its prop 8 polls zero,
	//  rotate the params[0x28] node's params+0x10 quat by
	//  -local4/2 about Y (Helper_4659A0/465AA0 cos/sin; the
	//  interleaved GetOrient(this) read is dead) and send
	//  -11 {rotated quat, 0} to the params[0x28] node;
	//  gate 3. Tail: state 4 + frame wait. States 4/5 gate
	//  5 into the LAB section. Other states drop the 6-word
	//  frame and pop. Receivers verified from objdump
	//  (@0x565360-0x56587A, table @0x56587C).
	static void Handler_565360(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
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
		if (state < 0 || state > 5)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			goto Lab;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(6);
		//  Port: native @565360 has no PushToCallStack here; no self-push added.
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 10);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x12a);
			uint32_t elem = 0;
			{
				DataType* const outerType = (DataType*)GlobalScriptsArray[203];
				DataType* const innerType = (DataType*)GlobalScriptsArray[65];
				auto listElem = [&](DataType* listType, const uint32_t listWord, const int index) -> uint32_t {
					uint32_t elementWord = 0;
					if (listType && listWord)
					{
						int elemIndex = index;
						int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
						listType->PerformOperation(10, getParams);
					}
					return elementWord;
				};
				const int index = (int)ParamWord(parent, 0x24);
				const uint32_t outerWord = listElem(outerType, ParamWord(CacheScriptNode, 0x528), index);
				elem = listElem(innerType, outerWord, 0);
			}
			thread->CurrentLocalSlot(3) = (int)elem;
			uint32_t buf[2] = { elem, 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			uint32_t buf = 1;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate2:
		if (!gate(2))
			return;
	Lab:
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target24 = ParamNode(node, 0x24);
			float lean = -paramFloat(target24, 0x10c) * 0.1f;
			if (1.5707964f < lean)
				lean = 1.5707964f;
			slotF(4) = lean;
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent28 = ParamNode(parent, 0x28);
			if (parent28)
				parent28->_86B4B0(6);
			uint32_t elemWord = 0;
			{
				DataType* const list65 = (DataType*)GlobalScriptsArray[65];
				const uint32_t listWord = ParamWord(parent28, 0x28);
				if (list65 && listWord)
				{
					int elemIndex = 20;
					int* getParams[3] = { (int*)&elemWord, &elemIndex, (int*)&listWord };
					list65->PerformOperation(10, getParams);
				}
			}
			thread->CurrentLocalSlot(5) = (int)elemWord;
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			const bool elemLive = elemNode && IsRegisteredNode(elemNode);
			uint32_t prop8 = 0;
			if (elemLive && elemNode->m_ScriptEntity && elemNode->m_ScriptEntity->Script)
				elemNode->m_ScriptEntity->Script->PollPropertyWord_869E80(elemNode, 8, (int*)&prop8);
			if (elemLive && prop8 == 0)
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float a = paramFloat(target28, 0x10);
				const float b = paramFloat(target28, 0x14);
				const float c = paramFloat(target28, 0x18);
				const float d = paramFloat(target28, 0x1c);
				const float angle = slotF(4) * -0.5f;
				const float cosA = Helper_4659A0(angle);
				const float sinA = Helper_465AA0(angle);
				const float rotated[4] = {
					a * cosA + d * sinA,
					b * cosA + c * sinA,
					c * cosA - b * sinA,
					d * cosA - a * sinA,
				};
				uint32_t buf[5];
				for (int i = 0; i < 4; ++i)
					std::memcpy(&buf[i], &rotated[i], sizeof(rotated[i]));
				buf[4] = 0;
				SendScript(target28, -11, buf);
			}
			else
			{
				goto Tail;
			}
		}
		if (ParamWord(node, 0x28) == 0 || thread->CurrentLocalSlot(5) == 0)
			goto Tail;
	Gate3:
		if (!gate(3))
			return;
	Tail:
		thread->SetCurrentStackState(4);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Purpose: find the last acceptable element of the
	//  params[0x80] node's property-0x30 list(entity):
	//  polls prop 0x30 on that node (journalling marker
	//  0x30 on it after every poll), walks the list by
	//  index, and for each non-zero element polls prop 7
	//  on the element then prop 1 on the prop-7 result;
	//  when the prop-1 result is 0 the element's prop-7
	//  value becomes the running result. Native
	//  @0x566040-0x56618C ret (objdump + REA pseudocode;
	//  pair[1] carries the params[0x80] node word, pair[0]
	//  receives the result). List size/element reads use
	//  the list(entity) PerformOperation(5)/(10) idiom
	//  (database_enemy_speaks Helper_644DE0 precedent).
	static void Helper_566040(ScriptThread*, uint32_t* outPair)
	{
		if (!outPair)
			return;
		outPair[0] = 0;
		Node* const node80 = IsRegisteredNode((Node*)(uintptr_t)outPair[1])
		                       ? (Node*)(uintptr_t)outPair[1] : nullptr;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		uint32_t result = 0;
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto poll30 = [&]() -> uint32_t {
			const uint32_t word = pollWord(node80, 0x30);
			if (node80)
				node80->_86B4B0(0x30);
			return word;
		};
		auto listCount = [&](const uint32_t listWord) -> int {
			int count = 0;
			if (list65 && listWord)
			{
				int* sizeParams[2] = { &count, (int*)&listWord };
				list65->PerformOperation(5, sizeParams); //  size
			}
			return count;
		};
		auto elemAt = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			if (list65 && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				list65->PerformOperation(10, getParams); //  [](integer)
			}
			return elementWord;
		};
		uint32_t listWord = poll30();
		int count = listCount(listWord);
		int index = 0;
		if (count - 1 >= 0)
		{
			do
			{
				listWord = poll30();
				const uint32_t elementWord = elemAt(listWord, index);
				if (elementWord != 0)
				{
					listWord = poll30();
					Node* const elemNode = IsRegisteredNode((Node*)(uintptr_t)elemAt(listWord, index))
					                       ? (Node*)(uintptr_t)elemAt(listWord, index) : nullptr;
					const uint32_t prop7 = pollWord(elemNode, 7);
					const uint32_t prop1 = pollWord(
					    IsRegisteredNode((Node*)(uintptr_t)prop7) ? (Node*)(uintptr_t)prop7 : nullptr, 1);
					if (prop1 == 0)
					{
						listWord = poll30();
						Node* const elemNode2 = IsRegisteredNode((Node*)(uintptr_t)elemAt(listWord, index))
						                        ? (Node*)(uintptr_t)elemAt(listWord, index) : nullptr;
						result = pollWord(elemNode2, 7);
					}
				}
				++index;
				listWord = poll30();
				count = listCount(listWord);
			} while (index <= count - 1);
		}
		outPair[0] = result;
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  trace/diagonal branch selection; bird_aictrl
	//  precedent for the exact branch layout). Input is a
	//  4x4 row-major matrix (16 floats), output the
	//  quaternion (x,y,z,w) written to out4.
	static void Helper_46BB10(const float* m, float* out4)
	{
		const float trace = m[0] + m[5] + m[10];
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f) * 2.0f;
			out4[3] = 0.25f * s;
			out4[0] = (m[9] - m[6]) / s;
			out4[1] = (m[2] - m[8]) / s;
			out4[2] = (m[7] - m[1]) / s;
		}
		else if (m[0] > m[5] && m[0] > m[10])
		{
			const float s = sqrtf(1.0f + m[0] - m[5] - m[10]) * 2.0f;
			out4[3] = (m[9] - m[6]) / s;
			out4[0] = 0.25f * s;
			out4[1] = (m[1] + m[4]) / s;
			out4[2] = (m[2] + m[8]) / s;
		}
		else if (m[5] > m[10])
		{
			const float s = sqrtf(1.0f + m[5] - m[0] - m[10]) * 2.0f;
			out4[3] = (m[2] - m[8]) / s;
			out4[0] = (m[1] + m[4]) / s;
			out4[1] = 0.25f * s;
			out4[2] = (m[6] + m[9]) / s;
		}
		else
		{
			const float s = sqrtf(1.0f + m[10] - m[0] - m[5]) * 2.0f;
			out4[3] = (m[7] - m[1]) / s;
			out4[0] = (m[2] + m[8]) / s;
			out4[1] = (m[6] + m[9]) / s;
			out4[2] = 0.25f * s;
		}
	}

	//  Purpose: quaternion slerp (@0x46C070, ECX = out
	//  buffer, in place on q1): interpolates q0 -> q1 by
	//  t (bird_aictrl/camera_basic_ai Helper_46C070 ports,
	//  libm acosf/sinf substituted for the native CRT
	//  leaves).
	static void Helper_46C070(const float* q0, float* q1, float t)
	{
		const float w0 = q1[0], w1 = q1[1], w2 = q1[2], w3 = q1[3];
		float dot = q0[2] * w2 + q0[1] * w1 + w3 * q0[3] + q0[0] * w0;
		const bool flip = dot < 0.0f;
		if (flip)
			dot = -dot;
		float f0, f1;
		if (1.0f - dot <= 0.01f)
		{
			f0 = 1.0f - t;
			f1 = t;
		}
		else
		{
			const float theta = acosf(dot);
			const float sinTheta = sinf(theta);
			f0 = sinf((1.0f - t) * theta) / sinTheta;
			f1 = sinf(t * theta) / sinTheta;
		}
		if (flip)
			f1 = -f1;
		q1[0] = q0[0] * f0 + w0 * f1;
		q1[1] = q0[1] * f0 + w1 * f1;
		q1[2] = q0[2] * f0 + w2 * f1;
		q1[3] = q0[3] * f0 + w3 * f1;
	}

	//  Handler native @0X5667E0: 5 method(s), 10 local(s), AdjustStackSize(26).
	//  Purpose: Normal_Move turn-to-face driver. State 0
	//  zeroes locals 5-7, sets local 8 = 1.0f, locals
	//  10-12 = 0 / 13 = 1.0f, local 0 = 0, journals marker
	//  0x1B on this node, clears params[0x84] and local 1,
	//  journals marker 0xF on the parent (node+0x40) and
	//  stores 0x33 into its params[0x6C], then dispatches
	//  _86A250(0x5E, {Cache params[0x764] floatbits, Cache
	//  params[0x1FC] word}) on the parent. Gate 1 sends -14
	//  {3} to the params[0x24] node. Gate 2 journals marker
	//  9 on the parent, clears its params[0x34], calls
	//  MotionLayer::SetUpdateAbsolute(true) on the parent
	//  (@0x5230B0, dynamic_cast guard as in State_56B550),
	//  journals marker 4 on the params[0x24] node and sets
	//  its params[0x34] = 1, copies the parent MotionLayer
	//  world-end pos xyz into locals 2-4 and world-end
	//  orient (x,y,z,w memory order) into locals 5-8,
	//  zeroes locals 9/1, and when params[0x80] is set
	//  runs Helper_566040 into local 1 (Cache =
	//  this node). The shared LAB section (states 3 and
	//  6/7 fallthrough, gate 3) snapshots the slot-1
	//  node's world pos (@0x88CA80) into locals 14-16
	//  when local 1 != 0 && local 0 == 0; gate 4 snapshots
	//  again into locals 17-19; gate 5 builds the facing
	//  matrix from the normalized XZ difference
	//  (locals 20-25), converts it with Helper_46BB10
	//  into locals 10-13, slerps the parent orient toward
	//  it by local 9 (Helper_46C070) and stores the result
	//  via MotionLayer::SetWorldEndOrient (@0x543B80,
	//  dynamic_cast guard), then advances local 9 by
	//  2*Scene::TimePassed (@A3DCC4) clamped to 1.0f.
	//  Tail: state 6 + frame wait (TotalFrames /
	//  NewFrameNumber by the synced bit). Other states
	//  drop the 26-word frame and pop. Receivers verified
	//  from objdump (@0x5667E0-0x5672xx).
	static void Handler_5667E0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto wordBits = [&](const float value) -> uint32_t {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			return bits;
		};
		auto popTail = [&]() {
			for (int i = 0; i < 0x1a; ++i)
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
		auto worldPosOfSlot1 = [&]() -> Vector4f {
			Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
			Node* const target = (Node*)(uintptr_t)thread->CurrentLocalSlot(1);
			if (target && IsRegisteredNode(target))
				target->GetWorldPos(vec);
			return vec;
		};
		const uint32_t saved80 = ParamWord(node, 0x80);
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
			goto Gate2;
		case 3:
			goto LabB32;
		case 4:
			goto Gate4Body;
		case 5:
			goto Gate5Body;
		case 6:
		case 7:
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(7);
				if (result == 1)
					return;
				if (result == -1)
				{
					popTail();
					return;
				}
			}
			goto LabB32;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x1a);
		thread->CurrentLocalSlot(5) = 0;
		thread->CurrentLocalSlot(6) = 0;
		thread->CurrentLocalSlot(7) = 0;
		slotF(8) = 1.0f;
		thread->CurrentLocalSlot(10) = 0;
		thread->CurrentLocalSlot(11) = 0;
		thread->CurrentLocalSlot(12) = 0;
		slotF(13) = 1.0f;
		thread->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(0x1b);
		SetParamWord(node, 0x84, 0);
		thread->CurrentLocalSlot(1) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x33);
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x764), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			uint32_t buf = 3;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(9);
			SetParamWord(parent, 0x34, 0);
			if (parent)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
					motion->SetUpdateAbsolute(true);
			}
		}
		if (Node* const target24 = ParamNode(node, 0x24))
		{
			target24->_86B4B0(4);
			SetParamWord(target24, 0x34, 1);
		}
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (auto* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
			{
				Vector4f endPos(0.0f, 0.0f, 0.0f, 0.0f);
				motion->GetWorldEndPos(endPos);
				const float* ep = reinterpret_cast<const float*>(&endPos);
				thread->CurrentLocalSlot(2) = (int)wordBits(ep[0]);
				thread->CurrentLocalSlot(3) = (int)wordBits(ep[1]);
				thread->CurrentLocalSlot(4) = (int)wordBits(ep[2]);
				Orientation endOrient{};
				motion->GetWorldEndOrient(endOrient);
				float eo[4];
				std::memcpy(eo, &endOrient, sizeof(eo));
				thread->CurrentLocalSlot(5) = (int)wordBits(eo[0]);
				thread->CurrentLocalSlot(6) = (int)wordBits(eo[1]);
				thread->CurrentLocalSlot(7) = (int)wordBits(eo[2]);
				thread->CurrentLocalSlot(8) = (int)wordBits(eo[3]);
			}
		}
		thread->CurrentLocalSlot(9) = 0;
		thread->CurrentLocalSlot(1) = 0;
		if (saved80 != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			uint32_t pair[2] = { 0, saved80 };
			Helper_566040(thread, pair);
			thread->CurrentLocalSlot(1) = (int)pair[0];
		}
	LabB32:
		if (!gate(3))
			return;
		if (thread->CurrentLocalSlot(1) != 0 && thread->CurrentLocalSlot(0) == 0)
		{
			const Vector4f vec = worldPosOfSlot1();
			const float* vp = reinterpret_cast<const float*>(&vec);
			thread->CurrentLocalSlot(14) = (int)wordBits(vp[0]);
			thread->CurrentLocalSlot(15) = (int)saved80;
			thread->CurrentLocalSlot(16) = thread->CurrentLocalSlot(7);
			goto Gate4Body;
		}
		goto Tail6;
	Gate4Body:
		if (!gate(4))
			return;
		{
			const Vector4f vec = worldPosOfSlot1();
			const float* vp = reinterpret_cast<const float*>(&vec);
			thread->CurrentLocalSlot(17) = (int)wordBits(vp[0]);
			thread->CurrentLocalSlot(18) = (int)saved80;
			thread->CurrentLocalSlot(19) = thread->CurrentLocalSlot(7);
		}
	Gate5Body:
		if (!gate(5))
			return;
		{
			slotF(20) = slotF(14) - slotF(17);
			slotF(21) = 0.0f;
			slotF(22) = slotF(16) - slotF(19);
			//  The native Y difference (slot15 - slot18)
			//  is stored then overwritten with 0 before
			//  the normalize reads it; net Y = 0.
			float ndx = slotF(20);
			float ndy = slotF(21);
			float ndz = slotF(22);
			if (ndx * ndx + ndy * ndy + ndz * ndz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(ndx * ndx + ndy * ndy + ndz * ndz);
				ndx *= inv;
				ndy *= inv;
				ndz *= inv;
			}
			slotF(23) = ndx;
			slotF(24) = ndy;
			slotF(25) = ndz;
			const float crossX = ndz;
			const float crossZ = -ndx;
			const float matrix[16] = {
				crossX, 0.0f, crossZ, 0.0f,
				0.0f, 1.0f, 0.0f, 0.0f,
				ndx, ndy, ndz, 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f,
			};
			float targetQuat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_46BB10(matrix, targetQuat);
			thread->CurrentLocalSlot(10) = (int)wordBits(targetQuat[0]);
			thread->CurrentLocalSlot(11) = (int)wordBits(targetQuat[1]);
			thread->CurrentLocalSlot(12) = (int)wordBits(targetQuat[2]);
			thread->CurrentLocalSlot(13) = (int)wordBits(targetQuat[3]);
			const float parentQuat[4] = { slotF(5), slotF(6), slotF(7), slotF(8) };
			Helper_46C070(parentQuat, targetQuat, slotF(9));
			if (node)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(node))
				{
					Orientation orient{};
					std::memcpy(&orient, targetQuat, sizeof(targetQuat));
					motion->SetWorldEndOrient(orient);
				}
			}
			const float advanced = Scene::TimePassed * 2.0f + slotF(9);
			slotF(9) = advanced;
			if (1.0f < advanced)
				slotF(9) = 1.0f;
		}
	Tail6:
		thread->SetCurrentStackState(6);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Native 0x566580 (helper called from Handler_567270
	//  LAB tail with (thread, 0); caller sets
	//  CurrentScriptNode = this node first). Purpose:
	//  retry loop picking a random Cache params[0x3CC] list
	//  element: esi = params[0x30] node's params[0x20]
	//  (-1 when absent; 0x10 returns immediately). Each
	//  iteration r = Rand_integer(Common params[0x290])
	//  (@0x484F80 on tBuiltin): r==0 retries when esi is
	//  -1, in [2,4], [7,14] or [16,19]; r==2 clears the
	//  candidate when params[0x30] params[0x2C] is set or
	//  Rand_number < 0.7, then retries when prop 0x2AF
	//  (@0x86A6A0) on the parent params[0x24] node is
	//  4/0xB/0x1C/0x1D; r==3 retries when that params[0x2C]
	//  word is set; r==4/5 retry when esi in [2,4]/[7,10]/
	//  {12,13}/16; other r exits. On exit with a live
	//  candidate: marker 0xD3 on Cache, dispatch
	//  _86A250(0x5E, {element, Cache params[0x1FC]}) on the
	//  parent (bails on saved callstack), marker 0xF on the
	//  parent and its params[0x6C] = esi. Verified from
	//  objdump (@0x566580-0x56678F).
	static void Helper_566580(ScriptThread* thread)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const parent = node->m_Parent;
		int esi = -1;
		if (Node* const node30 = ParamNode(node, 0x30))
			esi = (int)ParamWord(node30, 0x20);
		if (esi == 0x10)
			return;
		auto randInteger = [&](const int bound) -> int {
			int buf[2] = { 0, bound };
			if (tBuiltin)
				tBuiltin->Rand_integer(buf);
			return buf[0];
		};
		auto randNumber = [&]() -> float {
			float value = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&value);
			return value;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n)
				n->GetScriptEntityPropertyValue(prop, (uint8_t*)&word);
			return word;
		};
		int candidate = -1;
		for (;;)
		{
			const int r = randInteger((int)ParamWord(CommonScriptNode, 0x290));
			candidate = r;
			bool retry = false;
			bool exitLoop = false;
			if (r == 0)
			{
				if (esi == -1 || (2 <= esi && esi <= 4) || (7 <= esi && esi <= 14) || (16 <= esi && esi <= 19))
					retry = true;
				else
					exitLoop = true;
			}
			else if (r == 2)
			{
				if (ParamWord(ParamNode(node, 0x30), 0x2c) != 0)
					candidate = -1;
				if (randNumber() < 0.7f)
					candidate = -1;
				const uint32_t polled = pollScriptWord(ParamNode(parent, 0x24), 0x2af);
				if (polled == 4 || polled == 0xb || polled == 0x1c || polled == 0x1d)
					retry = true;
				else
					exitLoop = true;
			}
			else if (r == 3)
			{
				if (ParamWord(ParamNode(node, 0x30), 0x2c) != 0)
					retry = true;
				else
					exitLoop = true;
			}
			else if (r == 4 || r == 5)
			{
				if ((2 <= esi && esi <= 4) || (7 <= esi && esi <= 10) || esi == 12 || esi == 13 || esi == 16)
					retry = true;
				else
					exitLoop = true;
			}
			else
			{
				exitLoop = true;
			}
			if (retry)
				continue;
			if (exitLoop && candidate == -1)
				continue;
			break;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd3);
		uint32_t elemWord = 0;
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3cc);
			if (listType && listWord)
			{
				int elemIndex = candidate;
				int* getParams[3] = { (int*)&elemWord, &elemIndex, (int*)&listWord };
				listType->PerformOperation(10, getParams);
			}
		}
		uint32_t buf[2] = { elemWord, ParamWord(CacheScriptNode, 0x1fc) };
		if (parent)
			parent->_86A250(0x5e, buf);
		if (thread->HasSavedCallStack())
			return;
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, (uint32_t)esi);
	}

	//  Handler native @0X567270: 9 method(s), 6 local(s), AdjustStackSize(9).
	//  Purpose: Normal_Move stance-pick driver. State 0
	//  adjusts the 9-word frame, seeds identity quat locals
	//  0-3 ({0,0,0,1.0f}); marker 0xF on the parent, its
	//  params[0x6C] = 0.0f; marker 1 on the params[0x24]
	//  node, its params[0x28] = 0. Chain check (parent
	//  params[0x4C] node's params[0xC] node's params[0x1C]
	//  == 4): dispatch _86A250(0x5E, {Cache params[0x7B0],
	//  -1}) on the parent, gate 1. Else when params[0x38]
	//  is zero / set: marker 0x196 on Cache; when the
	//  parent AnimLayer target anim node (@0x50B490) differs
	//  from the Cache params[0x6D8] list element at index
	//  params[0x3C] node's params[0x248] (or params[0x38]
	//  node's [0xB4]) or parent byte +0x88 bit 0 is clear,
	//  marker 0x196 again and TriggerGlobalScript(0x544,
	//  {target anim node}) on that element node, entering
	//  at gate 4 (params[0x38] zero) or gate 2 (set); the
	//  gate-2/4 sections dispatch _86A250(0x5E, {element,
	//  -1}) on the parent (gates 3/5). Shared break: parent
	//  AnimLayer SetBlendFinishedEvent (@0x5011A0, Cache
	//  params[0x208]); send -14 {0} to params[0x24]; gate 6;
	//  local 4 = Cache params[0x274] node's params[4],
	//  local 5 = Rand_integer(700), local 6 = 0. LAB section:
	//  gate 0x1B/0x1D fallthrough recomputes the stance
	//  probe (parent params[0x4C] node's params[0x10] == 0,
	//  parent params[0x64] node's params[8] float == 0,
	//  prop 0xA7A on params[0x34] node is 6 or 4, and
	//  Cache274word - Cache254node params[0x3C] node's
	//  params[0xEC] > 0x9C4). Inside: local 5 below
	//  Cache274word - local 4, parent not Common84, probe
	//  zero: Rand_number < 0.5 re-rolls local 5
	//  (Rand_integer(2000)); else parent params[0x24] set:
	//  prop 0x2AF poll selects local 8 = Rand_integer +
	//  {0: +0 (bound 3), 3: +0x12 (bound 5), 22: +4, 11:
	//  +10} (0/1 share bound 3), marker 0xD2 on Cache,
	//  dispatch _86A250(0x5E, {Cache params[0x3C8] element
	//  [local 8], Cache params[0x20C]}) on the parent
	//  (gates 7/0xB/0xF/0x13), each into a velocity-zero
	//  check (parent velocity == zero vector (@0x487F70):
	//  marker 0x1C on this node, params[0x88] = 0, park
	//  state 8/0xC/0x10/0x14 sleep -1; else
	//  TriggerGlobalScript(0x642) on this node, common
	//  gates 10/0xE/0x12/0x16). Local 6 zero + local 5 below
	//  Cache274word - local 4 + probe zeros: local 6 = 1,
	//  send -22 (null) to parent params[0x4C] node (gate
	//  0x17), Helper_566580 (gate 0x18). Common84 parent
	//  with params[0x38] params[0x3C] float > 0: send -93
	//  {params[0x6C] * 0.5} to params[0x38] (gate 0x19).
	//  Tails: Common84 parent -> marker 0x1C, params[0x88]
	//  = 0, state 0x1A + sleep 0.5; else marker 0x1C,
	//  params[0x88] = 0, state 0x1C + sleep
	//  Rand_number + 3.0. Other states drop the 9-word frame
	//  and pop. Receivers verified from objdump
	//  (@0x567270-0x5682CD, table @0x5682D0).
	static void Handler_567270(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 9; ++i)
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
		auto randInteger = [&](const int bound) -> int {
			int buf[2] = { 0, bound };
			if (tBuiltin)
				tBuiltin->Rand_integer(buf);
			return buf[0];
		};
		auto randNumber = [&]() -> float {
			float value = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&value);
			return value;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n)
				n->GetScriptEntityPropertyValue(prop, (uint8_t*)&word);
			return word;
		};
		auto listElem65 = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				listType->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		auto marker1cPark = [&](const int parkState, const float sleepSeconds) {
			if (node)
				node->_86B4B0(0x1c);
			SetParamWord(node, 0x88, 0);
			thread->SetCurrentStackState(parkState);
			thread->SetSleepTime(sleepSeconds, false);
		};
		auto velZeroCheck = [&](const int parkState, const int commonGate) -> bool {
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const float* zv = reinterpret_cast<const float*>(&zeroVec);
			const float vx = paramFloat(parent, 0x44);
			const float vy = paramFloat(parent, 0x48);
			const float vz = paramFloat(parent, 0x4c);
			if (vx == zv[0] && vy == zv[1] && vz == zv[2])
			{
				marker1cPark(parkState, -1.0f);
				return false;
			}
			if (node)
				node->TriggerGlobalScript(0x642, nullptr);
			return gate(commonGate);
		};
		int cache274word2 = 0;
		if (state < 0 || state > 0x1d)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1Entry;
		case 2: goto Gate2Entry;
		case 3: goto Gate3Entry;
		case 4: goto Gate4Entry;
		case 5: goto Gate5Entry;
		case 6: goto Gate6Entry;
		case 7: goto Gate7Entry;
		case 8:
		case 9: goto Gate9Entry;
		case 10: goto Gate10Entry;
		case 0xb: goto Gate11Entry;
		case 0xc:
		case 0xd: goto Gate13Entry;
		case 0xe: goto Gate14Entry;
		case 0xf: goto Gate15Entry;
		case 0x10:
		case 0x11: goto Gate17Entry;
		case 0x12: goto Gate18Entry;
		case 0x13: goto Gate19Entry;
		case 0x14:
		case 0x15: goto Gate21Entry;
		case 0x16: goto Gate22Entry;
		case 0x17: goto Gate23Entry;
		case 0x18: goto Gate24Entry;
		case 0x19: goto Gate25Entry;
		case 0x1a:
		case 0x1b:
			if (!gate(0x1b))
				return;
			goto Lab850;
		case 0x1c:
		case 0x1d:
			if (!gate(0x1d))
				return;
			goto Lab850;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(9);
		//  Port: native @567270 pushes Handler_567270 only from Handler_5685F0; no self-push here.
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		thread->CurrentLocalSlot(2) = 0;
		slotF(3) = 1.0f;
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0);
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(1);
		SetParamWord(ParamNode(node, 0x24), 0x28, 0);
		if (ParamWord(ParamNode(ParamNode(parent, 0x4c), 0xc), 0x1c) == 4)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7b0), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
			goto Gate1Entry;
		}
		{
			Node* const animNode = parent ? static_cast<AnimLayer*>(parent)->GetTargetAnimNode() : nullptr;
			auto tryTrigger544 = [&](Node* indexNode, const int off) -> bool {
				const int index = (int)paramFloat(indexNode, off);
				const uint32_t elemWord = listElem65(ParamWord(CacheScriptNode, 0x6d8), index);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x196);
				const uint8_t parentByte88 = parent ? *reinterpret_cast<const uint8_t*>((const char*)parent + 0x88) : 0;
				if ((uint32_t)(uintptr_t)animNode == elemWord && (parentByte88 & 1) != 0)
					return false;
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x196);
				Node* const elemNode = (Node*)(uintptr_t)elemWord;
				uint32_t trigBuf = (uint32_t)(uintptr_t)animNode;
				if (elemNode && IsRegisteredNode(elemNode))
					elemNode->TriggerGlobalScript(0x544, &trigBuf);
				return true;
			};
			if (ParamWord(node, 0x38) == 0)
			{
				if (tryTrigger544(ParamNode(node, 0x3c), 0x248))
					goto Gate4Entry;
			}
			else
			{
				if (tryTrigger544(ParamNode(node, 0x38), 0xb4))
					goto Gate2Entry;
			}
		}
		goto BreakSection;
	Gate1Entry:
		if (!gate(1))
			return;
		goto BreakSection;
	Gate2Entry:
		if (!gate(2))
			return;
		goto Dispatch38;
	Gate3Entry:
		if (!gate(3))
			return;
		goto BreakSection;
	Gate4Entry:
		if (!gate(4))
			return;
		goto Dispatch3C;
	Gate5Entry:
		if (!gate(5))
			return;
		goto BreakSection;
	Dispatch38:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x196);
		{
			const int index = (int)paramFloat(ParamNode(node, 0x38), 0xb4);
			const uint32_t elem = listElem65(ParamWord(CacheScriptNode, 0x6d8), index);
			uint32_t buf[2] = { elem, 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(3))
			return;
		goto BreakSection;
	Dispatch3C:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x196);
		{
			const int index = (int)paramFloat(ParamNode(node, 0x3c), 0x248);
			const uint32_t elem = listElem65(ParamWord(CacheScriptNode, 0x6d8), index);
			uint32_t buf[2] = { elem, 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(5))
			return;
		goto BreakSection;
	BreakSection:
		if (parent)
			static_cast<AnimLayer*>(parent)->SetBlendFinishedEvent(ParamWord(CacheScriptNode, 0x208));
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate6Entry:
		if (!gate(6))
			return;
		thread->CurrentLocalSlot(4) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
		thread->CurrentLocalSlot(5) = randInteger(700);
		thread->CurrentLocalSlot(6) = 0;
	Lab850:
	{
		const int probe10 = (int)ParamWord(ParamNode(parent, 0x4c), 0x10);
		const float node64f = paramFloat(ParamNode(parent, 0x64), 0x8);
		const bool stanceOk = pollScriptWord(ParamNode(node, 0x34), 0xa7a) == 6 ||
		                      pollScriptWord(ParamNode(node, 0x34), 0xa7a) == 4;
		const int cache274word = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
		const int cache254ec = (int)ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0xec);
		if (probe10 == 0 && node64f == 0.0f && stanceOk && 0x9c4 < cache274word - cache254ec)
		{
			if (thread->CurrentLocalSlot(5) < cache274word - thread->CurrentLocalSlot(4) &&
			    node && (uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84) &&
			    probe10 == 0)
			{
				if (randNumber() < 0.5f)
				{
					thread->CurrentLocalSlot(5) = randInteger(2000);
				}
				else if (ParamWord(parent, 0x24) != 0)
				{
					const uint32_t polled = pollScriptWord(ParamNode(parent, 0x24), 0x2af);
					auto dispatchPick = [&](const int slot8value, const int gateIndex, const int parkState, const int commonGate) -> bool {
						thread->CurrentLocalSlot(8) = slot8value;
						if (CacheScriptNode)
							CacheScriptNode->_86B4B0(0xd2);
						const uint32_t elem = listElem65(ParamWord(CacheScriptNode, 0x3c8), slot8value);
						uint32_t buf[2] = { elem, ParamWord(CacheScriptNode, 0x20c) };
						if (parent)
							parent->_86A250(0x5e, buf);
						if (!gate(gateIndex))
							return false;
						return velZeroCheck(parkState, commonGate);
					};
					bool cont = false;
					if (polled == 0 || polled == 1)
						cont = dispatchPick(randInteger(3), 7, 8, 10);
					else if (polled == 3)
						cont = dispatchPick(randInteger(5) + 0x12, 0xb, 0xc, 0xe);
					else if (polled == 22)
						cont = dispatchPick(randInteger(3) + 4, 0xf, 0x10, 0x12);
					else if (polled == 11)
						cont = dispatchPick(randInteger(3) + 10, 0x13, 0x14, 0x16);
					if (!cont)
						return;
				}
			}
		}
	}
	Gate23Entry:
		if (!gate(0x17))
			return;
		goto HelperCall;
	Gate24Entry:
		if (!gate(0x18))
			return;
		goto CommonTail;
	SecondBlock:
	{
		cache274word2 = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
		if (thread->CurrentLocalSlot(6) == 0 &&
		    thread->CurrentLocalSlot(5) < cache274word2 - thread->CurrentLocalSlot(4) &&
		    ParamWord(ParamNode(parent, 0x4c), 0x10) == 0 &&
		    ParamWord(ParamNode(parent, 0x64), 0x8) == 0)
		{
			thread->CurrentLocalSlot(6) = 1;
			SendScript(ParamNode(parent, 0x4c), -22, nullptr);
			if (!gate(0x17))
				return;
		HelperCall:
			ScriptThread::CurrentScriptNode = node;
			Helper_566580(thread);
			if (!gate(0x18))
				return;
		}
	}
	CommonTail:
	if (node && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84) &&
	    0.0f < paramFloat(ParamNode(node, 0x38), 0x3c))
	{
		{
			Node* const target38 = ParamNode(node, 0x38);
			const float scaled = paramFloat(node, 0x6c) * 0.5f;
			SendScript(target38, -93, &scaled);
		}
	Gate25Entry:
		if (!gate(0x19))
			return;
	}
	if (node && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
	{
		marker1cPark(0x1a, 0.5f);
		return;
	}
	marker1cPark(0x1c, randNumber() + 3.0f);
	return;
	Gate7Entry:
		if (!gate(7))
			return;
		if (!velZeroCheck(8, 10))
			return;
		goto SecondBlock;
	Gate9Entry:
		if (!gate(9))
			return;
		if (!velZeroCheck(8, 10))
			return;
		goto SecondBlock;
	Gate10Entry:
		if (!gate(10))
			return;
		goto SecondBlock;
	Gate11Entry:
		if (!gate(0xb))
			return;
		if (!velZeroCheck(0xc, 0xe))
			return;
		goto SecondBlock;
	Gate13Entry:
		if (!gate(0xd))
			return;
		if (!velZeroCheck(0xc, 0xe))
			return;
		goto SecondBlock;
	Gate14Entry:
		if (!gate(0xe))
			return;
		goto SecondBlock;
	Gate15Entry:
		if (!gate(0xf))
			return;
		if (!velZeroCheck(0x10, 0x12))
			return;
		goto SecondBlock;
	Gate17Entry:
		if (!gate(0x11))
			return;
		if (!velZeroCheck(0x10, 0x12))
			return;
		goto SecondBlock;
	Gate18Entry:
		if (!gate(0x12))
			return;
		goto SecondBlock;
	Gate19Entry:
		if (!gate(0x13))
			return;
		if (!velZeroCheck(0x14, 0x16))
			return;
		goto SecondBlock;
	Gate21Entry:
		if (!gate(0x15))
			return;
		if (!velZeroCheck(0x14, 0x16))
			return;
		goto SecondBlock;
	Gate22Entry:
		if (!gate(0x16))
			return;
		goto SecondBlock;
	}

	//  Handler native @0X5685F0: 7 method(s), 4 local(s), AdjustStackSize(6).
	//  Purpose: Normal_Move mode-entry driver. State 0
	//  adjusts the 6-word frame and sends -7 {0} to the
	//  params[0x2C] node; gate 1. When the parent node is
	//  not Common params[0x84], send -9 (null) to the
	//  params[0x2C] node and gate 2. When params[0x28] is
	//  set, send -7 with the params[0x28] node's
	//  params+0x70/74/78 words shuffled into an 8-word
	//  buffer {w78, 0, w78, 0, w70, w74, w78, 0} to the
	//  params[0x2C] node; gate 3; clear local 5. The
	//  shared tail (@0x56880F) decides on params[0x14]:
	//  zero -> state 6 and push Handler_567270; non-zero
	//  -> marker 3 on this node, params[0x14] = 0, state 4
	//  and push Handler_55F040 (both PushToCallStack
	//  @0x48E700 with GlobalScriptsArray[43]). States 4/5
	//  gate 5 and 6/7 gate 7 into state 8 + frame wait;
	//  states 8/9 gate 9 into the shared tail. Other
	//  states drop the 6-word frame and pop. Receivers
	//  verified from objdump (@0x5685F0-0x56888B, table
	//  @0x56888C).
	static void Handler_5685F0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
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
		if (state < 0 || state > 9)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			goto FrameTail;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto FrameTail;
		case 8:
		case 9:
			if (!gate(9))
				return;
			goto DecideTail;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(6);
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x2c), -7, &buf);
		}
	Gate1:
		if (!gate(1))
			return;
		if (node && (uint32_t)(uintptr_t)node->m_Parent != ParamWord(CommonScriptNode, 0x84))
		{
			SendScript(ParamNode(node, 0x2c), -9, nullptr);
			goto Gate2Entry;
		}
		goto AfterGate2;
	Gate2:
		if (!gate(2))
			return;
		goto AfterGate2;
	Gate2Entry:
		if (!gate(2))
			return;
	AfterGate2:
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			const uint32_t w70 = ParamWord(target28, 0x70);
			const uint32_t w74 = ParamWord(target28, 0x74);
			const uint32_t w78 = ParamWord(target28, 0x78);
			uint32_t buf[8] = { w78, 0, w78, 0, w70, w74, w78, 0 };
			SendScript(ParamNode(node, 0x2c), -7, buf);
			goto Gate3Entry;
		}
		goto DecideTail;
	Gate3:
		if (!gate(3))
			return;
		thread->CurrentLocalSlot(5) = 0;
		goto DecideTail;
	Gate3Entry:
		if (!gate(3))
			return;
		thread->CurrentLocalSlot(5) = 0;
	DecideTail:
		if (ParamWord(node, 0x14) == 0)
		{
			thread->SetCurrentStackState(6);
			thread->PushToCallStack(&Handler_567270, 0, node, nullptr);
			return;
		}
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		thread->SetCurrentStackState(4);
		thread->PushToCallStack(&Handler_55F040, 0, node, nullptr);
		return;
	FrameTail:
		thread->SetCurrentStackState(8);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Handler native @0X568960: 2 method(s), 9 local(s), AdjustStackSize(15).
	//  Purpose: Normal_Move slide-mode driver (sibling of
	//  Handler_561370 with a timer slot and a velocity-branch
	//  tail). State 0 adjusts the 15-word frame; when parent
	//  params[0x14] == 7 or prop 0x29E (@0x86A6A0) on the
	//  params[0x34] node polls 1, send -7 {1} to the
	//  params[0x2C] node; gate 1. Marker 0xF on the parent,
	//  its params[0x6C] = 3; locals 5/6 = 0. LAB timer: local
	//  6 counts down by TimePassed (expiry clears local 7 and
	//  local 6; local 7 set with local 6 zero reloads 0.5).
	//  When parent params[0x10C] is set: Store null + gate 3
	//  (parent velocity Z <= 0) or Store to Handler_561370 +
	//  gate 2 (Z > 0) (@0x48CDF0). When the parent is Common
	//  params[0x84], send -93 {params[0x70] * TimePassed} to
	//  the params[0x38] node; gate 4. Locals 8-10 = parent
	//  velocity, 11-13 = parent params+0x54 block (copied from
	//  velocity when the parent is not Common84). Zero
	//  velocity: parent14==7 send -7 {0} to params[0x2C]
	//  (gate 5); params[0x28] set: -6 {2,10,1,0} (gate 6),
	//  -17 {+0x70 block} (gate 7), -11 {+0x10 quat} (gate 8);
	//  Store null, gate 9. Local 5 set + params[0x28]:
	//  -6 {10,10,10,0} (gate 10), -16 {p54*0.15+t70,0,p5C,0,
	//  t70,t74,t78,0} (gate 11), -7 {p5C*0.25+t78,0,t78,0,
	//  p54,p58,p5C,0} (gate 12), -11 quat (gate 13).
	//  Local 14 = 1; Common84 parent: send -24 {params[0x74]}
	//  to params[0x38] node; zero clears local 14, marker
	//  0x17 on this node, params[0x74] = params[0x78].
	//  Velocity-Z branch (locals 8-10): Z <= 7 or local 14
	//  zero with Z > 3: marker 5 on parent, its params[0x24]
	//  = 1; parent params[0x50] > 45 -> Helper_55B7A0
	//  {Cache[0x6F8],3,1} gate 0x11 then -16 {...+0.1} gate
	//  0x12 common; in [-45,45] -> Helper {Cache[0x6F0],1,3}
	//  gate 0x15 common; below -45 -> Helper {Cache[0x6F4],
	//  3,1} gate 0x13 then -16 {...-0.1} gate 0x14 common
	//  (the -16 sends only when local 5 and params[0x28]).
	//  Z <= 3: Z < -3 -> marker 5, params[0x24] = 8, Helper
	//  {Cache[0x704],7,1} gate 0x16 common; else local 11
	//  < 0 -> Helper {Cache[0x708],8,0} gate 0x17, > 0 ->
	//  {Cache[0x70C],9,0} gate 0x18 (both then marker 0x1A
	//  on this node + parent params[0xA8] = params[0x64]
	//  node's params[8] when parent params[0x14] != 7);
	//  local 11 == 0 and Z > 0 -> marker 0x195 on Cache,
	//  Helper {Cache[0x6D4] element at params[0x38] node's
	//  params[0xB4] (or params[0x3C] node's [0x248] when
	//  params[0x38] zero),2,1} gates 0x19/0x1A common.
	//  Z > 7 with local 14: marker 5, params[0x24] = 2;
	//  Common84: send -26 {(params[0x74]+params[0x70]) *
	//  TimePassed} to params[0x38] (gate 0xE); marker 0x17,
	//  params[0x74] = params[0x78]; Helper {Cache[0x700],5,1}
	//  gate 0xF; local 5 + params[0x28]: send -7
	//  {p5C*0.35+t78+0.3,...} gate 0x10 common. Tail: state
	//  0x1B + frame wait. States 0x1B/0x1C gate 0x1C into the
	//  LAB timer. Other states drop the 15-word frame and
	//  pop. Receivers verified from objdump
	//  (@0x568960-0x569CE7, table @0x569D00).
	static void Handler_568960(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = thread->CurrentStackState();
		float velZ = 0.0f;
		float p50val = 0.0f;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 15; ++i)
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
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n)
				n->GetScriptEntityPropertyValue(prop, (uint8_t*)&word);
			return word;
		};
		auto runHelper = [&](const uint32_t elemWord, const uint32_t second, const uint32_t third) {
			uint32_t buf[3] = { elemWord, second, third };
			ScriptThread::CurrentScriptNode = node;
			Helper_55B7A0(thread, buf);
		};
		auto send16Buffer = [&](Node* target28, const float comp, const float third) {
			const float t70 = paramFloat(target28, 0x70);
			const float t74 = paramFloat(target28, 0x74);
			const float t78 = paramFloat(target28, 0x78);
			const float buf[8] = { comp, 0.0f, third, 0.0f, t70, t74, t78, 0.0f };
			SendScript(target28, -16, buf);
		};
		if (state < 0 || state > 0x1c)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc: goto Gate12;
		case 0xd: goto Gate13;
		case 0xe: goto Gate14;
		case 0xf: goto Gate15;
		case 0x10: goto Gate16;
		case 0x11: goto Gate17;
		case 0x12: goto Gate18;
		case 0x13: goto Gate19;
		case 0x14: goto Gate20;
		case 0x15: goto Gate21;
		case 0x16: goto Gate22;
		case 0x17: goto Gate23;
		case 0x18: goto Gate24;
		case 0x19: goto Gate25;
		case 0x1a: goto Gate26;
		case 0x1b:
		case 0x1c:
			if (!gate(0x1c))
				return;
			goto LabTimer;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(15);
		//  Port: native @568960 has no PushToCallStack in state 0.
		if (ParamWord(parent, 0x14) == 7 || pollScriptWord(ParamNode(node, 0x34), 0x29e) == 1)
		{
			{
				uint32_t buf = 1;
				SendScript(ParamNode(node, 0x2c), -7, &buf);
			}
		Gate1:
			if (!gate(1))
				return;
		}
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 3);
		thread->CurrentLocalSlot(5) = 0;
		slotF(6) = 0.0f;
	LabTimer:
		if (0.0f < slotF(6))
		{
			slotF(6) = slotF(6) - Scene::TimePassed;
			if (slotF(6) < 0.0f)
			{
				thread->CurrentLocalSlot(7) = 0;
				slotF(6) = 0.0f;
			}
		}
		if (thread->CurrentLocalSlot(7) != 0 && slotF(6) == 0.0f)
			slotF(6) = 0.5f;
		if (ParamWord(parent, 0x10c) != 0)
		{
			velZ = paramFloat(parent, 0x4c);
			if (velZ <= 0.0f)
			{
				thread->StoreMethodInformation(&Handler_568960, -1, nullptr, node, nullptr);
			Gate3:
				if (!gate(3))
					return;
			}
			else
			{
				thread->StoreMethodInformation(&Handler_568960, -1, &Handler_561370,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[43]);
			Gate2:
				if (!gate(2))
					return;
			}
		}
	Common84Check:
		if (node && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			{
				Node* const target38 = ParamNode(node, 0x38);
				const float scaled = paramFloat(node, 0x70) * Scene::TimePassed;
				SendScript(target38, -93, &scaled);
			}
		Gate4:
			if (!gate(4))
				return;
		}
	SlotsSection:
		slotF(8) = paramFloat(parent, 0x44);
		slotF(9) = paramFloat(parent, 0x48);
		slotF(10) = paramFloat(parent, 0x4c);
		slotF(11) = paramFloat(parent, 0x54);
		slotF(12) = paramFloat(parent, 0x58);
		slotF(13) = paramFloat(parent, 0x5c);
		if (node && (uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84))
		{
			slotF(11) = slotF(8);
			slotF(12) = slotF(9);
			slotF(13) = slotF(10);
		}
		if (slotF(8) * slotF(8) + slotF(10) * slotF(10) + slotF(9) * slotF(9) == 0.0f)
		{
			if (ParamWord(parent, 0x14) == 7)
			{
				{
					uint32_t buf = 0;
					SendScript(ParamNode(node, 0x2c), -7, &buf);
				}
			Gate5:
				if (!gate(5))
					return;
			}
			if (ParamWord(node, 0x28) != 0)
			{
				{
					Node* const target28 = ParamNode(node, 0x28);
					const float buf[4] = { 2.0f, 10.0f, 1.0f, 0.0f };
					SendScript(target28, -6, buf);
				}
			Gate6:
				if (!gate(6))
					return;
				{
					Node* const target28 = ParamNode(node, 0x28);
					uint32_t buf[4] = {
						ParamWord(target28, 0x70),
						ParamWord(target28, 0x74),
						ParamWord(target28, 0x78),
						0,
					};
					SendScript(target28, -17, buf);
				}
			Gate7:
				if (!gate(7))
					return;
				{
					Node* const target28 = ParamNode(node, 0x28);
					uint32_t buf[5] = {
						ParamWord(target28, 0x10),
						ParamWord(target28, 0x14),
						ParamWord(target28, 0x18),
						ParamWord(target28, 0x1c),
						0,
					};
					SendScript(target28, -11, buf);
				}
			Gate8:
				if (!gate(8))
					return;
			}
			thread->StoreMethodInformation(&Handler_568960, -1, nullptr, node, nullptr);
		Gate9:
			if (!gate(9))
				return;
		}
		if (thread->CurrentLocalSlot(5) != 0 && ParamWord(node, 0x28) != 0)
		{
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float buf[4] = { 10.0f, 10.0f, 10.0f, 0.0f };
				SendScript(target28, -6, buf);
			}
		Gate10:
			if (!gate(10))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float comp = paramFloat(parent, 0x54) * 0.15f + paramFloat(target28, 0x70);
				send16Buffer(target28, comp, paramFloat(parent, 0x5c));
			}
		Gate11:
			if (!gate(0xb))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				const float buf[8] = {
					paramFloat(parent, 0x5c) * 0.25f + paramFloat(target28, 0x78), 0.0f,
					paramFloat(target28, 0x78), 0.0f,
					paramFloat(parent, 0x54), paramFloat(parent, 0x58), paramFloat(parent, 0x5c), 0.0f,
				};
				SendScript(target28, -7, buf);
			}
		Gate12:
			if (!gate(0xc))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				uint32_t buf[5] = {
					ParamWord(target28, 0x10),
					ParamWord(target28, 0x14),
					ParamWord(target28, 0x18),
					ParamWord(target28, 0x1c),
					0,
				};
				SendScript(target28, -11, buf);
			}
		Gate13:
			if (!gate(0xd))
				return;
		}
		thread->CurrentLocalSlot(14) = 1;
		if (node && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			{
				Node* const target38 = ParamNode(node, 0x38);
				const float scaled = paramFloat(node, 0x74);
				SendScript(target38, -24, &scaled);
				if (scaled == 0.0f)
				{
					thread->CurrentLocalSlot(14) = 0;
					if (node)
						node->_86B4B0(0x17);
					SetParamWord(node, 0x74, ParamWord(node, 0x78));
				}
			}
		}
		if (slotF(10) <= 7.0f || thread->CurrentLocalSlot(14) == 0)
		{
			if (3.0f < slotF(10))
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 1);
				p50val = paramFloat(parent, 0x50);
				if (45.0f < p50val)
				{
					runHelper(ParamWord(CacheScriptNode, 0x6f8), 3, 1);
				Gate17:
					if (!gate(0x11))
						return;
					if (thread->CurrentLocalSlot(5) != 0 && ParamWord(node, 0x28) != 0)
					{
						Node* const target28 = ParamNode(node, 0x28);
						const float comp = paramFloat(parent, 0x54) * 0.15f + paramFloat(target28, 0x70) + 0.1f;
						send16Buffer(target28, comp, paramFloat(parent, 0x5c));
					}
					else
					{
						goto Tail1B;
					}
				Gate18:
					if (!gate(0x12))
						return;
					goto Tail1B;
				}
				if (-45.0f <= p50val)
				{
					runHelper(ParamWord(CacheScriptNode, 0x6f0), 1, 3);
				Gate21:
					if (!gate(0x15))
						return;
					goto Tail1B;
				}
				runHelper(ParamWord(CacheScriptNode, 0x6f4), 3, 1);
			Gate19:
				if (!gate(0x13))
					return;
				if (thread->CurrentLocalSlot(5) == 0 || ParamWord(node, 0x28) == 0)
					goto Tail1B;
				{
					Node* const target28 = ParamNode(node, 0x28);
					const float comp = paramFloat(parent, 0x54) * 0.15f + paramFloat(target28, 0x70) - 0.1f;
					send16Buffer(target28, comp, paramFloat(parent, 0x5c));
				}
			Gate20:
				if (!gate(0x14))
					return;
				goto Tail1B;
			}
			if (slotF(10) < -3.0f)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 8);
				runHelper(ParamWord(CacheScriptNode, 0x704), 7, 1);
			Gate22:
				if (!gate(0x16))
					return;
				goto Tail1B;
			}
			if (slotF(11) < 0.0f)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 8);
				runHelper(ParamWord(CacheScriptNode, 0x708), 8, 0);
			Gate23:
				if (!gate(0x17))
					return;
				goto Marker1A;
			}
			if (0.0f < slotF(11))
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 8);
				runHelper(ParamWord(CacheScriptNode, 0x70c), 9, 0);
			Gate24:
				if (!gate(0x18))
					return;
			Marker1A:
				if (ParamWord(parent, 0x14) != 7)
				{
					if (node)
						node->_86B4B0(0x1a);
					SetParamWord(parent, 0xa8, ParamWord(ParamNode(parent, 0x64), 0x8));
				}
				goto Tail1B;
			}
			if (slotF(10) <= 0.0f)
				goto Tail1B;
			goto Helper6D4;
		Gate25:
			if (!gate(0x19))
				return;
			goto Tail1B;
		Gate26:
			if (!gate(0x1a))
				return;
			goto Tail1B;
		Helper6D4:
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x195);
			{
				DataType* const list65 = (DataType*)GlobalScriptsArray[65];
				auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
					uint32_t elementWord = 0;
					if (list65 && listWord)
					{
						int elemIndex = index;
						int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
						list65->PerformOperation(10, getParams);
					}
					return elementWord;
				};
				uint32_t elem;
				int gateIndex;
				if (ParamWord(node, 0x38) == 0)
				{
					const int index = (int)ParamWord(ParamNode(node, 0x3c), 0x248);
					elem = listElem(ParamWord(CacheScriptNode, 0x6d4), index);
					gateIndex = 0x1a;
				}
				else
				{
					const int index = (int)ParamWord(ParamNode(node, 0x38), 0xb4);
					elem = listElem(ParamWord(CacheScriptNode, 0x6d4), index);
					gateIndex = 0x19;
				}
				runHelper(elem, 2, 1);
				if (!gate(gateIndex))
					return;
				goto Tail1B;
			}
		}
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 2);
		if (node && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			{
				Node* const target38 = ParamNode(node, 0x38);
				const float scaled = (paramFloat(node, 0x74) + paramFloat(node, 0x70)) * Scene::TimePassed;
				SendScript(target38, -26, &scaled);
			}
		Gate14:
			if (!gate(0xe))
				return;
		}
		if (node)
			node->_86B4B0(0x17);
		SetParamWord(node, 0x74, ParamWord(node, 0x78));
		runHelper(ParamWord(CacheScriptNode, 0x700), 5, 1);
	Gate15:
		if (!gate(0xf))
			return;
		if (thread->CurrentLocalSlot(5) == 0 || ParamWord(node, 0x28) == 0)
			goto Tail1B;
		{
			Node* const target28 = ParamNode(node, 0x28);
			const float buf[8] = {
				paramFloat(parent, 0x5c) * 0.35f + paramFloat(target28, 0x78) + 0.3f, 0.0f,
				paramFloat(parent, 0x5c), 0.0f,
				paramFloat(parent, 0x54), paramFloat(parent, 0x58), paramFloat(parent, 0x5c), 0.0f,
			};
			SendScript(target28, -7, buf);
		}
	Gate16:
		if (!gate(0x10))
			return;
	Tail1B:
		thread->SetCurrentStackState(0x1b);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Handler native @0X569D80: 6 method(s), 2 local(s), AdjustStackSize(4).
	//  Purpose: Normal_Move mode-select retry loop. State 0
	//  adjusts the 4-word frame, journals marker 1 on the
	//  params[0x24] node and clears its params[0x28]; when
	//  params[0x28] is set, send -11 {its params+0x10..1C, 0}
	//  to it; gate 1. The LAB section sets local 3 = 1
	//  (0 when parent params[0x74] is set), journals marker
	//  3 on this node, clears params[0x14], then loops:
	//  while the parent velocity (params+0x44/48/4C) is all
	//  zero, StoreMethodInformation (@0x48CDF0) to
	//  Handler_5685F0 and gate 2; non-zero velocity with
	//  parent params[0x10C] zero -> state 6, push
	//  Handler_568960; positive Z -> state 3, push
	//  Handler_561370; otherwise Store to Handler_5685F0
	//  and gate 5. A passed gate recomputes local 3 and
	//  retries; result 1 stays, -1 pops. States 3/4 gate
	//  4, state 5 gate 5, states 6/7 gate 7, all into the
	//  LAB retry. Other states drop the 4-word frame and
	//  pop. Receivers verified from objdump
	//  (@0x569D80-0x56A0E1, table @0x56A0E4).
	static void Handler_569D80(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
		auto recomputeSlot3 = [&]() {
			thread->CurrentLocalSlot(3) = 1;
			if (ParamWord(node ? node->m_Parent : nullptr, 0x74) != 0)
				thread->CurrentLocalSlot(3) = 0;
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2:
			if (!gate(2))
				return;
			goto LoopRepeat;
		case 3:
		case 4:
			if (!gate(4))
				return;
			goto LoopRepeat;
		case 5:
			if (!gate(5))
				return;
			goto LoopRepeat;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto LoopRepeat;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(4);
		//  Native @569D80 has no PushToCallStack in state 0 (pushes live in the LAB tail).
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(1);
		SetParamWord(ParamNode(node, 0x24), 0x28, 0);
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			uint32_t buf[5] = {
				ParamWord(target28, 0x10),
				ParamWord(target28, 0x14),
				ParamWord(target28, 0x18),
				ParamWord(target28, 0x1c),
				0,
			};
			SendScript(target28, -11, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		recomputeSlot3();
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		goto LoopHead;
	LoopRepeat:
		recomputeSlot3();
	LoopHead:
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		const float vx = paramFloat(parent, 0x44);
		const float vy = paramFloat(parent, 0x48);
		const float vz = paramFloat(parent, 0x4c);
		if (vx == 0.0f && vy == 0.0f && vz == 0.0f)
		{
			thread->StoreMethodInformation(&Handler_569D80, -1, &Handler_5685F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			if (!gate(2))
				return;
			goto LoopRepeat;
		}
		if (ParamWord(parent, 0x10c) == 0)
		{
			thread->SetCurrentStackState(6);
			thread->PushToCallStack(&Handler_568960, 0, node, nullptr);
			return;
		}
		if (0.0f < vz)
		{
			thread->SetCurrentStackState(3);
			thread->PushToCallStack(&Handler_561370, 0, node, nullptr);
			return;
		}
		thread->StoreMethodInformation(&Handler_569D80, -1, &Handler_5685F0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		if (!gate(5))
			return;
		goto LoopRepeat;
	}
	}

	//  Handler native @0X56A170: 29 method(s), 16 local(s), AdjustStackSize(33).
	//  Purpose: Normal_Move locomotion driver. State 0
	//  allocates the slot-7 list(entity) local (ReturnNew on
	//  Global[65] list(entity) @0x4C8A50), zeroes locals
	//  19/20/21, sets local 22 = 1.0f, journals marker 0x63
	//  on the params[0x24] node, sets that node's
	//  params[0x2B4] = 1 and sends it -11 (null). The gate-1
	//  section (state 1) then: when the parent node's
	//  params[0xF4] is set, journals marker 3 on this node
	//  and sets this node's params[0x14] = 1; local 32 =
	//  (parent params[0x6C] == 0x12); journals marker 0xF on
	//  the parent and stores 0x2D into its params[0x6C];
	//  when the params[0x30] node's params[0x48] is set,
	//  sends -29 (null) to it and gates on 2; when local 32
	//  is set, sends -18 (null) to the params[0x30] node and
	//  gates on 3. Finally, when the parent params velocity
	//  (floats at +0x44/+0x48/+0x4C) is non-zero and this
	//  node's params[0x14] == 0 it sets state 4 and pushes
	//  Handler_569D80, else state 6 and Handler_5685F0
	//  (native PushToCallStack @0x48E700 with this script
	//  [0xA3B8AC] = GlobalScriptsArray[43]). States 4/5
	//  gate on 5 and 6/7 on 7 (result 1 = stay). The shared
	//  tail Deletes the slot-7 list (@0x8718D0), drops the
	//  33-word frame and pops the callstack (@0x48E470).
	//  Receivers verified from objdump (@0x56A170-0x56A4xx):
	//  node+0x40 = parent (m_Parent, cf. State_56B550).
	static void Handler_56A170(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto popTail = [&]() {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(7)); //  @8718D0
			for (int i = 0; i < 0x21; ++i)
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
		auto gateTail = [&](const int gateIndex) {
			if (!thread->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == 1)
				return;
			popTail();
		};
		auto finish = [&]() {
			Node* const parent = node ? node->m_Parent : nullptr;
			const float vx = paramFloat(parent, 0x44);
			const float vy = paramFloat(parent, 0x48);
			const float vz = paramFloat(parent, 0x4c);
			if ((0.0f < vx * vx + vy * vy + vz * vz) && ParamWord(node, 0x14) == 0)
			{
				thread->SetCurrentStackState(4);
				thread->PushToCallStack(&Handler_569D80, 0, node, nullptr);
				return;
			}
			thread->SetCurrentStackState(6);
			thread->PushToCallStack(&Handler_5685F0, 0, node, nullptr);
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			gateTail(5);
			return;
		case 6:
		case 7:
			gateTail(7);
			return;
		case 1:
			goto Gate1;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x21);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->ReturnNew((char*)&thread->CurrentLocalSlot(7)); //  @4C8A50
		}
		thread->CurrentLocalSlot(19) = 0;
		thread->CurrentLocalSlot(20) = 0;
		thread->CurrentLocalSlot(21) = 0;
		*reinterpret_cast<float*>(&thread->CurrentLocalSlot(22)) = 1.0f;
		if (Node* const target24 = ParamNode(node, 0x24))
		{
			target24->_86B4B0(0x63);
			SetParamWord(target24, 0x2b4, 1);
		}
		SendScript(ParamNode(node, 0x24), -11, nullptr);
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (ParamWord(parent, 0xf4) != 0)
			{
				if (node)
					node->_86B4B0(3);
				SetParamWord(node, 0x14, 1);
			}
			thread->CurrentLocalSlot(32) = 0;
			if (ParamWord(parent, 0x6c) == 0x12)
				thread->CurrentLocalSlot(32) = 1;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x2d);
			if (ParamWord(ParamNode(node, 0x30), 0x48) != 0)
			{
				SendScript(ParamNode(node, 0x30), -29, nullptr);
				goto Gate2Entry;
			}
		}
		goto LabAfterGate2;
	Gate2:
		if (!gate(2))
			return;
		goto LabAfterGate2;
	Gate2Entry:
		if (!gate(2))
			return;
	LabAfterGate2:
		if (thread->CurrentLocalSlot(32) != 0)
		{
			SendScript(ParamNode(node, 0x30), -18, nullptr);
			goto Gate3Entry;
		}
		finish();
		return;
	Gate3:
		if (!gate(3))
			return;
		finish();
		return;
	Gate3Entry:
		if (!gate(3))
			return;
		finish();
		return;
	}

	//  Handler native @0X56B620: 2 method(s), 5 local(s), AdjustStackSize(5).
	//  Purpose: Normal_Move lean-mode driver. State 0
	//  adjusts the 5-word frame; marker 0xF on the parent,
	//  its params[0x6C] = 9; when params[0x28] is set send
	//  -10 {0.75f, 0} to it; gate 1. When parent
	//  params[0x24] is 1, 2 or 8: dispatch _86A250(0x5E,
	//  {Cache params[0x82C], -1}) on the parent; gate 2;
	//  send -14 {1} to the params[0x24] node; gate 3;
	//  local 0 = 2, state 4 + sleep 0.5. Otherwise the LAB
	//  section: marker 0x12A on Cache; local 1 = nested
	//  Cache params[0x528] element [parent params[0x24]
	//  index][1]; dispatch _86A250(0x5E, {local 1, -1}) on
	//  the parent; gate 6; send -14 {1} to the params[0x24]
	//  node; gate 7. Local 2 = |params[0x24] params+0x10C|;
	//  above 12.0 StoreMethodInformation (@0x48CDF0) to
	//  Handler_565360 and gate 8. When params[0x28] is set
	//  and that float is below -10.0: local 3 =
	//  -0.1*float clamped above at pi/2; marker 6 on the
	//  parent params[0x28] node; local 4 = its params[0x28]
	//  list(entity) element 20; when it lives and prop 8
	//  polls zero, rotate the params[0x28] node's
	//  params+0x10 quat by -local3/2 about Y (dead
	//  GetOrient read omitted) and send -11 {rotated, 0}
	//  to it; gate 9. Tail: state 10 + frame wait. States
	//  4/5 gate 5 into the LAB section; states 10/11 gate
	//  11 into the local-2 section. Other states drop the
	//  5-word frame and pop. Receivers verified from
	//  objdump (@0x56B620-0x56BDE1, table @0x56BDF0).
	static void Handler_56B620(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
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
		uint32_t parent24 = ParamWord(parent, 0x24);
		if (state < 0 || state > 0xb)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			goto Lab803;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10:
		case 0xb:
			if (!gate(0xb))
				return;
			goto Lab8FB;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(5);
		//  Port: native @56B620 has no PushToCallStack here; no self-push added.
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 9);
		if (ParamWord(node, 0x28) != 0)
		{
			uint32_t buf[2] = { 0x3f400000, 0 };
			SendScript(ParamNode(node, 0x28), -10, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			parent24 = ParamWord(parent, 0x24);
			if (parent24 == 8 || parent24 == 1 || parent24 == 2)
			{
				{
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x82c), 0xffffffff };
					if (parent)
						parent->_86A250(0x5e, buf);
				}
			Gate2:
				if (!gate(2))
					return;
				{
					uint32_t sendBuf = 1;
					SendScript(ParamNode(node, 0x24), -14, &sendBuf);
				}
			Gate3:
				if (!gate(3))
					return;
				thread->CurrentLocalSlot(0) = 2;
				thread->SetCurrentStackState(4);
				thread->SetSleepTime(0.5f, false);
				return;
			}
		}
		goto Lab803;
	Lab803:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x12a);
		{
			uint32_t elem = 0;
			DataType* const outerType = (DataType*)GlobalScriptsArray[203];
			DataType* const innerType = (DataType*)GlobalScriptsArray[65];
			auto listElem = [&](DataType* listType, const uint32_t listWord, const int index) -> uint32_t {
				uint32_t elementWord = 0;
				if (listType && listWord)
				{
					int elemIndex = index;
					int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
					listType->PerformOperation(10, getParams);
				}
				return elementWord;
			};
			const int index = (int)ParamWord(parent, 0x24);
			const uint32_t outerWord = listElem(outerType, ParamWord(CacheScriptNode, 0x528), index);
			elem = listElem(innerType, outerWord, 1);
			thread->CurrentLocalSlot(1) = (int)elem;
			uint32_t buf[2] = { elem, 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		{
			uint32_t buf = 1;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate7:
		if (!gate(7))
			return;
	Lab8FB:
		{
			Node* const target24 = ParamNode(node, 0x24);
			const float vy = paramFloat(target24, 0x10c);
			slotF(2) = fabsf(vy);
			if (12.0f < fabsf(vy))
			{
				thread->StoreMethodInformation(&Handler_56B620, -1, &Handler_565360,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[43]);
				goto Gate8Entry;
			}
		}
		goto AfterGate8;
	Gate8:
		goto Gate8Entry;
	Gate8Entry:
		if (!gate(8))
			return;
	AfterGate8:
	{
		Node* const target24 = ParamNode(node, 0x24);
		const float vy = paramFloat(target24, 0x10c);
		if (ParamWord(node, 0x28) == 0 || -10.0f <= vy)
			goto Tail10;
		{
			float lean = -vy * 0.1f;
			if (1.5707964f < lean)
				lean = 1.5707964f;
			slotF(3) = lean;
			Node* const parent28 = ParamNode(parent, 0x28);
			if (parent28)
				parent28->_86B4B0(6);
			uint32_t elemWord = 0;
			{
				DataType* const list65 = (DataType*)GlobalScriptsArray[65];
				const uint32_t listWord = ParamWord(parent28, 0x28);
				if (list65 && listWord)
				{
					int elemIndex = 20;
					int* getParams[3] = { (int*)&elemWord, &elemIndex, (int*)&listWord };
					list65->PerformOperation(10, getParams);
				}
			}
			thread->CurrentLocalSlot(4) = (int)elemWord;
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			const bool elemLive = elemNode && IsRegisteredNode(elemNode);
			uint32_t prop8 = 0;
			if (elemLive && elemNode->m_ScriptEntity && elemNode->m_ScriptEntity->Script)
				elemNode->m_ScriptEntity->Script->PollPropertyWord_869E80(elemNode, 8, (int*)&prop8);
			if (!elemLive || prop8 != 0)
				goto Tail10;
			Node* const target28 = ParamNode(node, 0x28);
			const float a = paramFloat(target28, 0x10);
			const float b = paramFloat(target28, 0x14);
			const float c = paramFloat(target28, 0x18);
			const float d = paramFloat(target28, 0x1c);
			const float angle = slotF(3) * -0.5f;
			const float cosA = Helper_4659A0(angle);
			const float sinA = Helper_465AA0(angle);
			const float rotated[4] = {
				a * cosA + d * sinA,
				b * cosA + c * sinA,
				c * cosA - b * sinA,
				d * cosA - a * sinA,
			};
			uint32_t buf[5];
			for (int i = 0; i < 4; ++i)
				std::memcpy(&buf[i], &rotated[i], sizeof(rotated[i]));
			buf[4] = 0;
			SendScript(target28, -11, buf);
		}
		goto Gate9Entry;
	}
	Gate9:
		goto Gate9Entry;
	Gate9Entry:
		if (!gate(9))
			return;
	Tail10:
		thread->SetCurrentStackState(10);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Handler native @0X56BE20: 8 method(s), 5 local(s), AdjustStackSize(13).
	//  Purpose: Normal_Move mode-entry sweep. State 0
	//  adjusts the 13-word frame; marker 0x7E on the
	//  params[0x24] node, its params[0x35C] = 0; send -11
	//  (null) to it. Gate 1 converts the forward vector
	//  {0,0,-1,0} to world space on the parent
	//  (@0x88C9C0) and runs Helper_566190 (native
	//  @0x566190) with {converted floats, 0, 0} (CurrentScriptNode
	//  = this node). Gate 2: when parent params[0x14] == 7,
	//  send -7 {0} to the params[0x2C] node; gate 3. Marker
	//  0xF on this node, params[0x44] = 0; marker 1 on the
	//  params[0x24] node, its params[0x28] = 0; when
	//  params[0x3C] is set, send -72 (null) to that node and
	//  gate 4. Tail: state 5 and push Handler_56B620
	//  (@0x48E700). States 5/6 gate 6 pop on any non-stay
	//  result. Other states drop the 13-word frame and pop.
	//  Receivers verified from objdump (@0x56BE20-0x56C01D).
	static void Handler_56BE20(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 13; ++i)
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
		if (state < 0 || state > 6)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5:
		case 6:
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(6);
				if (result == 1)
					return;
			}
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(13);
		//  Port: native @56BE20 has no PushToCallStack here; no self-push added.
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x7e);
		SetParamWord(ParamNode(node, 0x24), 0x35c, 0);
		SendScript(ParamNode(node, 0x24), -11, nullptr);
	Gate1:
		if (!gate(1))
			return;
		{
			const Vector4f localDirection(0.0f, 0.0f, -1.0f, 0.0f);
			Vector4f worldDirection = localDirection;
			if (parent)
				parent->GetLocalSpaceDirection(worldDirection, localDirection);
			uint32_t buf[5] = {};
			std::memcpy(buf, &worldDirection, 3 * sizeof(float));
			ScriptThread::CurrentScriptNode = node;
			Helper_566190(thread, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (ParamWord(parent, 0x14) == 7)
		{
			{
				uint32_t buf = 0;
				SendScript(ParamNode(node, 0x2c), -7, &buf);
			}
		Gate3:
			if (!gate(3))
				return;
		}
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x44, 0);
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(1);
		SetParamWord(ParamNode(node, 0x24), 0x28, 0);
		Gate4:
			if (ParamWord(node, 0x3c) == 0)
				goto TailPush;
			SendScript(ParamNode(node, 0x3c), -72, nullptr);
			if (!gate(4))
				return;
	TailPush:
		thread->SetCurrentStackState(5);
		thread->PushToCallStack(&Handler_56B620, 0, node, nullptr);
		return;
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; bird_aictrl/camera_system copies).
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float pp = r2 * 2.6019031338364584e-06f;
		pp = pp - 0.00019807417993433774f;
		pp = pp * r2;
		pp = pp + 0.008333025500178337f;
		pp = pp * r2;
		pp = pp - 0.16666656732559204f;
		pp = pp * r2;
		pp = pp + 1.0f;
		pp = pp * r;
		return (float)sign * pp;
	}

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2)
	//  via the sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Handler native @0X56C0A0: 30 method(s), 12 local(s), AdjustStackSize(30).
	//  Purpose: Normal_Move locomotion-mode driver. State 0
	//  seeds identity quats in locals 5-28; when this
	//  node's params[0x40] word equals the Common node's
	//  params[0x84] word it sends -78 to the params[0x38]
	//  node and gates 1. Gate 1 (also the state-0
	//  fallthrough): local 1 = (parent params[0x6C] == 10);
	//  marker 1 on this node, params[0xC] = -1; marker 0xF
	//  on the parent, its params[0x6C] = 11; marker 1 on
	//  params[0x24], its params[0x28] = params[0x24] = 0
	//  (marker 0); marker 6 on the parent; local 2 = the
	//  parent params[0x28] list(entity) element 20
	//  (Global[65] PerformOperation(10) modelling of the
	//  native raw index). Parent velocity (params+0x44/
	//  48/4C) negative-Z or local 1: marker 0x12A on Cache,
	//  local 4 = nested Cache params[0x528]
	//  list(list(entity)) element [parent params[0x24]
	//  index][12] (recomputed; zero -> marker 5 on parent,
	//  its params[0x24] = 8, recompute), _86A250(0x5E,
	//  {local4, Cache params[0x1FC]}) on the parent, gate
	//  3. Else local 3 = 1, _86A250(0x5E,{Cache
	//  params[0x6FC], Cache params[0x1FC]}) on the parent,
	//  gate 2. Then send -14 {0} to params[0x24]. Gate 4:
	//  local 0 = 0; when local 2 (as node) poll prop 9 is
	//  non-zero, setter 9 = 0 on it and, when the parent
	//  params[0x70] word is set, send -29 to that node
	//  (gate 5); poll prop 8 on the local-2 node: non-zero
	//  -> local 0 = 1, setter 8 = 0, and when params[0x28]
	//  is set: locals 5-8 = orient (@0x483680) of the
	//  params[0x28] node, locals 9-16 = {0, sin(-pi/4), 0,
	//  cos(-pi/4), 0,0,0,1}, locals 17-20 = params[0x24]
	//  params+0xB0 block, locals 21-24 = that quat rotated
	//  by -pi/4, locals 25-28 = rotated by -pi/2 (cos/sin
	//  via Helper_4659A0/465AA0; the interleaved
	//  GetOrient(this) reads are dead), marker 0xE on
	//  params[0x28], its params[0xB0] = 50.0f, local 29
	//  (blend) = 0. LAB (states 8/9 gate 9 fallthrough):
	//  local 29 < 1 advances by 2.5*TimePassed; >= 0.5
	//  slerps locals 9-12 -> 13-16 by clamp(2t-1), sends
	//  -11 {result,3} to params[0x28], gate 7, slerps
	//  locals 21-24 -> 25-28; else slerps locals 5-8 ->
	//  9-12 by clamp(2t), sends -11 {result,3}, gate 6,
	//  slerps locals 17-20 -> 21-24; a final slerp stores
	//  to params[0x24] params+0xDC (marker 0x1E) and
	//  +0xB0 (marker 0x1B), state 8 + frame wait. (The
	//  native LAB stack buffers alias the slerp outputs;
	//  modelled semantically as above.) Local 29 >= 1:
	//  marker 2 on params[0x28], its params+0x20 = locals
	//  13-16; marker 0x1E on params[0x24], its params+0xDC
	//  = locals 25-28; marker 0xE on params[0x28], its
	//  params[0xB0] = 10.0f. Then, when params[0x28] set:
	//  send -15 to it, gate 10 send -10 {10.0f,0} to it,
	//  gate 11 send -11 {its params+0x10..1C, 0} to it,
	//  gate 12. Marker 5 on the Common node clears its
	//  params[0x54]. Local 0 set -> StoreMethodInformation
	//  (@0x48CDF0) to Handler_56A170, gate 0xD. Local 1 ->
	//  state 0xE + sleep 1.0; local 3 -> state 0x10 +
	//  sleep 0.1. Parent velocity non-zero (z or |w|):
	//  Store to Handler_56A170, gate 0x13. Tail: state
	//  0x14 + frame wait. States 0xE/0xF gate 0xF into
	//  LAB; 0x10/0x11 gate 0x11 then Store; 0x12 gate
	//  result 1 = stay else pop; 0x14/0x15 gate 0x15 into
	//  LAB. Receivers verified from objdump
	//  (@0x56C0A0-0x56D7xx); node+0x40 = parent.
	static void Handler_56C0A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		int labPhase = 0;
		bool skipVelStore = false;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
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
		auto popTail = [&]() {
			for (int i = 0; i < 0x1e; ++i)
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
		auto clamp01 = [](const float v) -> float {
			if (v < 0.0f)
				return 0.0f;
			if (1.0f < v)
				return 1.0f;
			return v;
		};
		auto listElem = [&](DataType* listType, const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			if (listType && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				listType->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		auto nestedLookup528 = [&]() -> uint32_t {
			DataType* const outerType = (DataType*)GlobalScriptsArray[203];
			DataType* const innerType = (DataType*)GlobalScriptsArray[65];
			Node* const parent = node ? node->m_Parent : nullptr;
			const int index = (int)ParamWord(parent, 0x24);
			const uint32_t outerWord = listElem(outerType, ParamWord(CacheScriptNode, 0x528), index);
			return listElem(innerType, outerWord, 12);
		};
		auto sendQuat128 = [&](Node* target, const float q[4]) {
			if (!target)
				return;
			uint32_t buf[5];
			for (int i = 0; i < 4; ++i)
				std::memcpy(&buf[i], &q[i], sizeof(q[i]));
			buf[4] = 3;
			SendScript(target, -11, buf);
		};
		if (state < 0 || state > 0x15)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6:
			labPhase = 6;
			goto Lab;
		case 7:
			labPhase = 7;
			goto Lab;
		case 8:
		case 9:
			if (!gate(9))
				return;
			goto Lab;
		case 0xa: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc: goto Gate12;
		case 0xd: goto Gate13;
		case 0xe:
		case 0xf:
			if (!gate(0xf))
				return;
			goto Lab;
		case 0x10:
		case 0x11:
			if (!gate(0x11))
				return;
			thread->StoreMethodInformation(&Handler_56C0A0, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			goto Gate12Flow;
		case 0x12:
			if (!gate(0x12))
				return;
			popTail();
			return;
		case 0x13:
			skipVelStore = true;
			goto LabVel;
		case 0x14:
		case 0x15:
			if (!gate(0x15))
				return;
			goto LabTailVel;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x1e);
		for (int i = 5; i <= 28; i += 4)
		{
			thread->CurrentLocalSlot(i) = 0;
			thread->CurrentLocalSlot(i + 1) = 0;
			thread->CurrentLocalSlot(i + 2) = 0;
			slotF(i + 3) = 1.0f;
		}
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript(ParamNode(node, 0x38), -78, nullptr);
			goto Gate1;
		}
	Gate1:
		if (!gate(1))
			return;
		thread->CurrentLocalSlot(1) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (ParamWord(parent, 0x6c) == 10)
				thread->CurrentLocalSlot(1) = 1;
		}
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0xc, 0xffffffff);
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 11);
		}
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(1);
		SetParamWord(ParamNode(node, 0x24), 0x28, 0);
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0);
		SetParamWord(ParamNode(node, 0x24), 0x24, 0);
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(6);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			thread->CurrentLocalSlot(2) = (int)listElem(list65, ParamWord(parent, 0x28), 20);
		}
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (paramFloat(parent, 0x4c) <= 0.0f || thread->CurrentLocalSlot(1) != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x12a);
				uint32_t elem = nestedLookup528();
				thread->CurrentLocalSlot(4) = (int)elem;
				if (elem == 0)
				{
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, 8);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x12a);
					elem = nestedLookup528();
					thread->CurrentLocalSlot(4) = (int)elem;
				}
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x12a);
				elem = nestedLookup528();
				uint32_t buf[2] = { elem, ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
				goto Gate3Flow;
			}
			thread->CurrentLocalSlot(3) = 1;
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x6fc), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
			}
		}
	Gate2:
		if (!gate(2))
			return;
		goto LabAfterGate23;
	Gate3:
		goto Gate3Flow;
	Gate3Flow:
		if (!gate(3))
			return;
	LabAfterGate23:
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate4:
		if (!gate(4))
			return;
		thread->CurrentLocalSlot(0) = 0;
		{
			Node* const slot2Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2);
			const bool slot2Live = slot2Node && IsRegisteredNode(slot2Node);
			auto pollSlot2 = [&](const uint32_t prop) -> uint32_t {
				uint32_t word = 0;
				if (slot2Live && slot2Node->m_ScriptEntity && slot2Node->m_ScriptEntity->Script)
					slot2Node->m_ScriptEntity->Script->PollPropertyWord_869E80(slot2Node, prop, (int*)&word);
				return word;
			};
			auto setSlot2 = [&](const uint32_t prop) {
				uint32_t zero = 0;
				if (slot2Live)
					slot2Node->AddScriptProperty(prop, &zero); //  @869EA0
			};
			if (thread->CurrentLocalSlot(2) != 0 && pollSlot2(9) != 0)
			{
				setSlot2(9);
				Node* const parent = node ? node->m_Parent : nullptr;
				if (ParamWord(parent, 0x70) != 0)
				{
					SendScript(ParamNode(parent, 0x70), -29, nullptr);
					if (!gate(5))
						return;
				}
			}
		Poll8Section:
			if (pollSlot2(8) != 0)
			{
				thread->CurrentLocalSlot(0) = 1;
				setSlot2(8);
				if (ParamWord(node, 0x28) != 0)
				{
					Node* const target28 = ParamNode(node, 0x28);
					if (target28)
					{
						Orientation orient{};
						target28->GetOrient(orient);
						float comps[4];
						std::memcpy(comps, &orient, sizeof(comps));
						slotF(5) = comps[0];
						slotF(6) = comps[1];
						slotF(7) = comps[2];
						slotF(8) = comps[3];
					}
					const float cos1 = Helper_4659A0(-0.7853982f);
					const float sin1 = Helper_465AA0(-0.7853982f);
					thread->CurrentLocalSlot(9) = 0;
					slotF(10) = sin1;
					thread->CurrentLocalSlot(11) = 0;
					slotF(12) = cos1;
					thread->CurrentLocalSlot(13) = 0;
					thread->CurrentLocalSlot(14) = 0;
					thread->CurrentLocalSlot(15) = 0;
					slotF(16) = 1.0f;
					Node* const target24 = ParamNode(node, 0x24);
					slotF(17) = paramFloat(target24, 0xb0);
					slotF(18) = paramFloat(target24, 0xb4);
					slotF(19) = paramFloat(target24, 0xb8);
					slotF(20) = paramFloat(target24, 0xbc);
					{
						const float a = slotF(17), b = slotF(18), c = slotF(19), d = slotF(20);
						slotF(21) = a * cos1 - c * sin1;
						slotF(22) = b * cos1 + d * sin1;
						slotF(23) = c * cos1 + a * sin1;
						slotF(24) = d * cos1 - b * sin1;
					}
					const float cos2 = Helper_4659A0(-1.5707963705062866f);
					const float sin2 = Helper_465AA0(-1.5707963705062866f);
					{
						const float a = slotF(17), b = slotF(18), c = slotF(19), d = slotF(20);
						slotF(25) = a * cos2 - c * sin2;
						slotF(26) = b * cos2 + d * sin2;
						slotF(27) = c * cos2 + a * sin2;
						slotF(28) = d * cos2 - b * sin2;
					}
					if (target28)
						target28->_86B4B0(0xe);
					setParamFloat(target28, 0xb0, 50.0f);
					thread->CurrentLocalSlot(29) = 0;
				}
			}
		}
		goto Lab;
	Gate5:
		if (!gate(5))
			return;
		goto Poll8Section;
	Lab:
		if (labPhase == 0 && !(slotF(29) <= 1.0f && slotF(29) != 1.0f))
		{
			Node* const target28 = ParamNode(node, 0x28);
			if (target28)
				target28->_86B4B0(2);
			SetParamWord(target28, 0x20, (uint32_t)thread->CurrentLocalSlot(13));
			SetParamWord(target28, 0x24, (uint32_t)thread->CurrentLocalSlot(14));
			SetParamWord(target28, 0x28, (uint32_t)thread->CurrentLocalSlot(15));
			SetParamWord(target28, 0x2c, (uint32_t)thread->CurrentLocalSlot(16));
			Node* const target24 = ParamNode(node, 0x24);
			if (target24)
				target24->_86B4B0(0x1e);
			SetParamWord(target24, 0xdc, (uint32_t)thread->CurrentLocalSlot(25));
			SetParamWord(target24, 0xe0, (uint32_t)thread->CurrentLocalSlot(26));
			SetParamWord(target24, 0xe4, (uint32_t)thread->CurrentLocalSlot(27));
			SetParamWord(target24, 0xe8, (uint32_t)thread->CurrentLocalSlot(28));
			if (target28)
				target28->_86B4B0(0xe);
			setParamFloat(target28, 0xb0, 10.0f);
			goto LabSend15;
		}
		{
			float result2[4];
			float q0fin[4];
			const bool secondA = (labPhase == 7) || (labPhase == 0 && slotF(29) >= 0.5f && Scene::TimePassed * 2.5f + slotF(29) >= 0.5f);
			if (labPhase == 0)
			{
				float t = Scene::TimePassed * 2.5f + slotF(29);
				slotF(29) = t;
				if (t >= 0.5f)
				{
					if (1.0f < t)
						slotF(29) = 1.0f;
					const float tt = clamp01(slotF(29) * 2.0f - 1.0f);
					const float qa[4] = { slotF(9), slotF(10), slotF(11), slotF(12) };
					float qb[4] = { slotF(13), slotF(14), slotF(15), slotF(16) };
					Helper_46C070(qa, qb, tt);
					sendQuat128(ParamNode(node, 0x28), qb);
				}
				else
				{
					const float tt = clamp01(slotF(29) * 2.0f);
					const float qa[4] = { slotF(5), slotF(6), slotF(7), slotF(8) };
					float qb[4] = { slotF(9), slotF(10), slotF(11), slotF(12) };
					Helper_46C070(qa, qb, tt);
					sendQuat128(ParamNode(node, 0x28), qb);
				}
			}
			if (secondA)
			{
				if (!gate(7))
					return;
				const float tt2 = clamp01(slotF(29) * 2.0f - 1.0f);
				const float qc[4] = { slotF(21), slotF(22), slotF(23), slotF(24) };
				float qd[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
				Helper_46C070(qc, qd, tt2);
				result2[0] = qd[0];
				result2[1] = qd[1];
				result2[2] = qd[2];
				result2[3] = qd[3];
				q0fin[0] = slotF(21);
				q0fin[1] = slotF(22);
				q0fin[2] = slotF(23);
				q0fin[3] = slotF(28);
			}
			else
			{
				if (!gate(6))
					return;
				const float tt2 = clamp01(slotF(29) * 2.0f);
				const float qc[4] = { slotF(17), slotF(18), slotF(19), slotF(20) };
				float qd[4] = { slotF(21), slotF(22), slotF(23), slotF(24) };
				Helper_46C070(qc, qd, tt2);
				result2[0] = qd[0];
				result2[1] = qd[1];
				result2[2] = qd[2];
				result2[3] = qd[3];
				q0fin[0] = slotF(17);
				q0fin[1] = slotF(18);
				q0fin[2] = slotF(19);
				q0fin[3] = slotF(20);
			}
			float qfin[4] = { result2[0], result2[1], result2[2], result2[3] };
			Helper_46C070(q0fin, qfin, clamp01(secondA ? slotF(29) * 2.0f - 1.0f : slotF(29) * 2.0f));
			Node* const target24 = ParamNode(node, 0x24);
			if (target24)
				target24->_86B4B0(0x1e);
			setParamFloat(target24, 0xdc, qfin[0]);
			setParamFloat(target24, 0xe0, qfin[1]);
			setParamFloat(target24, 0xe4, qfin[2]);
			setParamFloat(target24, 0xe8, qfin[3]);
			if (target24)
				target24->_86B4B0(0x1b);
			setParamFloat(target24, 0xb0, qfin[0]);
			setParamFloat(target24, 0xb4, qfin[1]);
			setParamFloat(target24, 0xb8, qfin[2]);
			setParamFloat(target24, 0xbc, qfin[3]);
			thread->SetCurrentStackState(8);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
	LabSend15:
		if (ParamWord(node, 0x28) != 0)
		{
			SendScript(ParamNode(node, 0x28), -15, nullptr);
		Gate10:
			if (!gate(10))
				return;
			{
				const float ten = 10.0f;
				uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&ten), 0 };
				SendScript(ParamNode(node, 0x28), -10, buf);
			}
		Gate11:
			if (!gate(11))
				return;
			{
				Node* const target28 = ParamNode(node, 0x28);
				uint32_t buf[5] = {
					ParamWord(target28, 0x10),
					ParamWord(target28, 0x14),
					ParamWord(target28, 0x18),
					ParamWord(target28, 0x1c),
					0,
				};
				SendScript(target28, -11, buf);
			}
		Gate12:
			if (!gate(12))
				return;
		}
	LabMarker5:
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(5);
		SetParamWord(CommonScriptNode, 0x54, 0);
		if (thread->CurrentLocalSlot(0) != 0)
		{
			thread->StoreMethodInformation(&Handler_56C0A0, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		Gate13:
			if (!gate(13))
				return;
		}
		if (thread->CurrentLocalSlot(1) != 0)
		{
			thread->SetCurrentStackState(0xe);
			thread->SetSleepTime(1.0f, false);
			return;
		}
	LabTailVel:
		if (thread->CurrentLocalSlot(3) != 0)
		{
			thread->SetCurrentStackState(0x10);
			thread->SetSleepTime(0.1f, false);
			return;
		}
	LabVel:
		{
			bool doGate19 = skipVelStore;
			if (!skipVelStore)
			{
				Node* const parent = node ? node->m_Parent : nullptr;
				const float vz = paramFloat(parent, 0x4c);
				const float vy = paramFloat(parent, 0x48);
				const float vx = paramFloat(parent, 0x44);
				const float vw = paramFloat(parent, 0x50);
				if ((0.0f < vz * vz + vy * vy + vx * vx) || (0.0f < fabsf(vw)))
				{
					thread->StoreMethodInformation(&Handler_56C0A0, -1, &Handler_56A170,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[43]);
					doGate19 = true;
				}
			}
			if (doGate19 && !gate(0x13))
				return;
		}
		thread->SetCurrentStackState(0x14);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Gate12Flow:
		if (!thread->HasSavedCallStack())
		{
			popTail();
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == 1)
				return;
		}
		popTail();
		return;
	}

	//  Purpose: quat -> axis-angle extraction (@0x46BA10,
	//  ECX = quat): when -1 < w < 1, angle = 2*acos(w) and
	//  axis = xyz/sqrt(1-w*w) (axis[3] = w); otherwise
	//  angle = 0 and axis = (1,0,0,0) (camera_system copy;
	//  libm acosf substituted for the native CRT leaf).
	static void Helper_46BA10(const float* quat, float* angleOut, float* axisOut)
	{
		const float w = quat[3];
		if (w < 1.0f && -1.0f < w)
		{
			*angleOut = 2.0f * acosf(w);
			const float inv = 1.0f / sqrtf(1.0f - w * w);
			axisOut[0] = quat[0] * inv;
			axisOut[1] = quat[1] * inv;
			axisOut[2] = quat[2] * inv;
			axisOut[3] = w;
		}
		else
		{
			*angleOut = 0.0f;
			axisOut[0] = 1.0f;
			axisOut[1] = 0.0f;
			axisOut[2] = 0.0f;
			axisOut[3] = 0.0f;
		}
	}

	// Native @0x55BFB0 (helper called from Handler_56EE80
	// state 0 with (thread, buf{out3, in3}); REA pseudocode
	// + objdump receiver tracking). Purpose: snap this
	// node's shared collision probe near the in-vector and
	// report the XZ facing direction from this node toward
	// in[] in out[0..2]: world pos (@0x88CA80) minus in[],
	// normalized in XZ (locals prev/final). Shared probe
	// (@0x88C790); bail when saved at any step (native
	// runs the whole body only while no callstack is
	// saved). Trigger 0xB8 on the probe; probe world pos
	// with Y + 0.95 SetPos (@0x88D6C0) on it; probe+0xF0 =
	// 0.01f; setter 0xF3 = 0.5f (@0x86A6C0); probe+0xE8 =
	// Common params[0xBC]; TriggerScript(0x3A,0x3A,
	// {parent word}) and (0x44,0xAE,null) on the probe.
	// TriggerScript(0x47,0xB1, buf{sum, -nan bits, sum,
	// in[]}) on the probe; a non-zero result word
	// re-derives the direction (normalized XZ, flipped
	// when opposed to prev). out = final dir, or prev
	// when final is exactly zero.
	static void Helper_55BFB0(ScriptThread* thread, float* pair)
	{
		if (!pair || !thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto bail = [&]() { return thread->HasSavedCallStack(); };
		if (bail())
			return;
		Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
		node->GetWorldPos(pos);
		const float* pp = reinterpret_cast<const float*>(&pos);
		const float dirx = pp[0] - pair[3];
		const float dirz = pp[2] - pair[5];
		float nx = dirx;
		float nz = dirz;
		if (dirx * dirx + dirz * dirz != 0.0f)
		{
			const float inv = 1.0f / sqrtf(dirx * dirx + dirz * dirz);
			nx = dirx * inv;
			nz = dirz * inv;
		}
		const float prevx = nx;
		const float prevz = nz;
		float finx = nx;
		float finz = nz;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		Node* const probeNode = reinterpret_cast<Node*>(probe);
		if (bail())
			return;
		if (probeNode)
			probeNode->TriggerGlobalScript(0xb8, nullptr);
		if (bail())
			return;
		{
			Vector4f probePos(0.0f, 0.0f, 0.0f, 0.0f);
			if (probeNode)
				probeNode->GetWorldPos(probePos);
			float* pf = reinterpret_cast<float*>(&probePos);
			pf[1] += 0.95f;
			pf[3] = 0.0f;
			if (probeNode)
				probeNode->SetPos(probePos);
		}
		if (bail())
			return;
		if (probe)
			*reinterpret_cast<float*>(reinterpret_cast<char*>(probe) + 0xf0) = 0.01f;
		if (bail())
			return;
		{
			const float f05 = 0.5f;
			if (probeNode)
				probeNode->CallPropertySetter(0xf3, &f05);
		}
		if (probe)
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(probe) + 0xe8) = ParamWord(CommonScriptNode, 0xbc);
		if (bail())
			return;
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)(node ? node->m_Parent : nullptr) };
			if (probeNode)
				probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (bail())
			return;
		if (probeNode)
			probeNode->TriggerScript(0x44, 0xae, nullptr);
		if (bail())
			return;
		const float sumx = finx + pair[3];
		const float sumy = pair[4];
		const float sumz = finz + pair[5];
		uint32_t buf[8];
		auto fbits = [&](const float v) -> uint32_t {
			uint32_t bits;
			std::memcpy(&bits, &v, sizeof(bits));
			return bits;
		};
		buf[0] = fbits(sumx);
		buf[1] = 0xffc00000; //  -nan bits stored by the native body
		buf[2] = fbits(sumx);
		buf[3] = fbits(sumy);
		buf[4] = fbits(sumz);
		buf[5] = fbits(pair[3]);
		buf[6] = fbits(pair[4]);
		buf[7] = fbits(pair[5]);
		if (probeNode)
			probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)buf);
		float resf;
		std::memcpy(&resf, &buf[0], sizeof(resf));
		if (resf != 0.0f)
		{
			float dz;
			std::memcpy(&dz, &buf[2], sizeof(dz));
			float rnx = resf;
			float rnz = dz;
			if (resf * resf + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(resf * resf + dz * dz);
				rnx = resf * inv;
				rnz = dz * inv;
			}
			finx = rnx;
			finz = rnz;
			if (prevx * rnx + prevz * rnz < 0.0f)
			{
				finx = rnx * -1.0f;
				finz = rnz * -1.0f;
			}
		}
		if (finx == 0.0f && finz == 0.0f)
		{
			pair[0] = prevx;
			pair[1] = 0.0f;
			pair[2] = prevz;
		}
		else
		{
			pair[0] = finx;
			pair[1] = 0.0f;
			pair[2] = finz;
		}
	}

	//  Handler native @0X56DB10: 25 method(s), 12 local(s), AdjustStackSize(25).
	//  Purpose: Normal_Move move-target facing driver.
	//  State 0 seeds identity quats in locals 6-9/14-17,
	//  runs Helper_55BFB0 (Cache = this node) on the
	//  parent params[0x68] node's params+0x3C/40/44 into
	//  locals 0-2. Gate 1 crosses the direction with the
	//  up vector (@0x487F10 on tBuiltin) into locals 3-5,
	//  builds the facing matrix (cross, up, dir rows) and
	//  converts it (Helper_46BB10) into locals 6-9;
	//  local 10 = Rand_integer(3); when the parent
	//  params[0x24] word is set, poll prop 0xD on it into
	//  local 11, marker 0x12E on Cache, and when its
	//  Cache params[0x538] list element is non-zero,
	//  TriggerGlobalScript(0x542) on the element into
	//  local 12. Gate 2: local 12 == 0 dispatches
	//  _86A250(0x5E,{Cache params[0x6DC],-1}) on the
	//  parent, then gate 3 stores locals 6-9 at the
	//  params[0x24] node's params+0xDC (marker 0x1E) with
	//  state 4 + sleep 1.0; local 12 == 4 re-rolls local
	//  10 as Rand_integer(3)+1. Shared LAB (gate 6 pass):
	//  when the parent params[0x24] word is set, blends
	//  the parent-params[0x24] node world pos toward
	//  locals 0-2 by 0.2, reads the parent world orient
	//  (@0x88CAE0) and fires TriggerGlobalScript(0x336)
	//  on that node; gate 7. Then marker 0 on
	//  params[0x24] (its params[0x24] = 0) and the local
	//  10 branches set local 13 (0.35/1.05/0.34) with
	//  _86A250(0x5E,{Cache params[0x788/784/780], Cache
	//  params[0x1FC]}) on the parent (gates 8/9/10);
	//  otherwise send -14 {3} to params[0x24]. Gate 11:
	//  marker 9 + params[0x34] = 0 + SetUpdateAbsolute
	//  (true) (@0x5230B0) on the parent; parent MotionLayer
	//  world-end orient into locals 14-17 and end pos xyz
	//  into locals 18-20; locals 21-23 = dir*local13 +
	//  params+0x3C/40/44; local 24 = 0. States 0xC/0xD
	//  (gate 0xD): local 24 += 2.5*TimePassed clamped to
	//  1, slerp locals 14-17 -> 6-9 by local 24
	//  (Helper_46C070) applied via SetWorldEndOrient
	//  (@0x543B80) on this node, position blend into
	//  locals 21-23 applied via SetWorldEndPos
	//  (@0x543B40) on the parent. Local 24 >= 1 stores
	//  locals 6-9 at params[0x24] params+0xDC (marker
	//  0x1E), state 0xE, sleep Rand_number*10+5; else
	//  state 0xC + frame wait. States 0xE/0xF (gate
	//  0xF): parent params[0x24] set -> Trigger 0x337 on
	//  it, gate 0x10; else StoreMethodInformation
	//  (@0x48CDF0) to Handler_569D80, gate 0x11 result 1
	//  = stay else pop. States 4/5 gate 5 then Store;
	//  state 6 gates 6 into the shared LAB. Any gate -1
	//  pops the 25-word frame. Receivers verified from
	//  objdump (@0x56DB10-0x56EDxx); node+0x40 = parent.
	static void Handler_56DB10(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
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
		auto fbitsOf = [&](const float value) -> uint32_t {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			return bits;
		};
		auto popTail = [&]() {
			for (int i = 0; i < 0x19; ++i)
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
		auto storeQuat24 = [&]() {
			Node* const target24 = ParamNode(node, 0x24);
			if (target24)
				target24->_86B4B0(0x1e);
			setParamFloat(target24, 0xdc, slotF(6));
			setParamFloat(target24, 0xe0, slotF(7));
			setParamFloat(target24, 0xe4, slotF(8));
			setParamFloat(target24, 0xe8, slotF(9));
		};
		auto tailBlend = [&]() {
			if (slotF(24) > 1.0f || slotF(24) == 1.0f)
			{
				storeQuat24();
				thread->SetCurrentStackState(0xe);
				float r = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&r);
				thread->SetSleepTime(r * 10.0f + 5.0f, false);
				return;
			}
			thread->SetCurrentStackState(0xc);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto storeInstall = [&]() {
			thread->StoreMethodInformation(&Handler_56DB10, -1, &Handler_569D80,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		};
		if (state < 0 || state > 0x11)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			storeInstall();
			goto Gate6Flow;
		case 6: goto Gate6Flow;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 0xa: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc:
		case 0xd: goto Gate13;
		case 0xe:
		case 0xf: goto Gate15;
		case 0x10: goto Gate16;
		case 0x11: goto Gate17;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x19);
		slotF(6) = 0.0f;
		slotF(7) = 0.0f;
		slotF(8) = 0.0f;
		slotF(9) = 1.0f;
		slotF(14) = 0.0f;
		slotF(15) = 0.0f;
		slotF(16) = 0.0f;
		slotF(17) = 1.0f;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent68 = ParamNode(parent, 0x68);
			float pair[6] = {
				0.0f, 0.0f, 0.0f,
				paramFloat(parent68, 0x3c),
				paramFloat(parent68, 0x40),
				paramFloat(parent68, 0x44),
			};
			ScriptThread::CurrentScriptNode = node;
			Helper_55BFB0(thread, pair);
			thread->CurrentLocalSlot(0) = (int)fbitsOf(pair[0]);
			thread->CurrentLocalSlot(1) = (int)fbitsOf(pair[1]);
			thread->CurrentLocalSlot(2) = (int)fbitsOf(pair[2]);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			//  Up vector (@0x487F10 on tBuiltin = (0,1,0,0)
			//  per GetUpVector's native body; read through
			//  the port getter for fidelity).
			Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			const float* up = reinterpret_cast<const float*>(&upVec);
			const float dx = slotF(0);
			const float dy = slotF(1);
			const float dz = slotF(2);
			const float cx = dz * up[1] - dy * up[2];
			const float cy = up[2] * dx - dz * up[0];
			const float cz = dy * up[0] - dx * up[1];
			slotF(3) = cx;
			slotF(4) = cy;
			slotF(5) = cz;
			if (node)
			{
				Orientation orient{};
				node->GetOrient(orient);
			}
			const float matrix[16] = {
				cx, cy, cz, up[3],
				up[0], up[1], up[2], up[3],
				dx, dy, dz, 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f,
			};
			float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_46BB10(matrix, quat);
			slotF(6) = quat[0];
			slotF(7) = quat[1];
			slotF(8) = quat[2];
			slotF(9) = quat[3];
			int randBuf[2] = { 0, 3 };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			thread->CurrentLocalSlot(10) = randBuf[0];
			Node* const parent = node ? node->m_Parent : nullptr;
			if (ParamWord(parent, 0x24) != 0)
			{
				uint32_t pollWord = 0;
				Node* const pollNode = ParamNode(parent, 0x24);
				if (pollNode && pollNode->m_ScriptEntity && pollNode->m_ScriptEntity->Script)
					pollNode->m_ScriptEntity->Script->PollPropertyWord_869E80(pollNode, 0xd, (int*)&pollWord);
				thread->CurrentLocalSlot(11) = (int)pollWord;
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x12e);
				const uint32_t listWord = ParamWord(CacheScriptNode, 0x538);
				uint32_t elemWord = 0;
				if (DataType* const list65 = (DataType*)GlobalScriptsArray[65])
				{
					if (listWord)
					{
						int idx = (int)pollWord;
						int* getParams[3] = { (int*)&elemWord, &idx, (int*)&listWord };
						list65->PerformOperation(10, getParams);
					}
				}
				if (pollWord != 0 && elemWord != 0)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x12e);
					Node* const elemNode = (Node*)(uintptr_t)elemWord;
					uint32_t buf[1] = { listWord };
					if (elemNode && IsRegisteredNode(elemNode))
						elemNode->TriggerGlobalScript(0x542, buf);
					thread->CurrentLocalSlot(12) = (int)buf[0];
					goto Gate2Flow;
				}
			}
		}
		goto LabE140;
	Gate2:
		goto Gate2Flow;
	Gate2Flow:
		if (!gate(2))
			return;
		if (slotF(12) == 0.0f)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x6dc), 0xffffffff };
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86A250(0x5e, buf);
			goto Gate3Flow;
		}
		if (thread->CurrentLocalSlot(12) == 4)
		{
			int randBuf[2] = { 0, 3 };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			thread->CurrentLocalSlot(10) = randBuf[0] + 1;
		}
		goto LabE140;
	Gate3:
		goto Gate3Flow;
	Gate3Flow:
		if (!thread->HasSavedCallStack())
		{
			storeQuat24();
			thread->SetCurrentStackState(4);
			thread->SetSleepTime(1.0f, false);
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
			if (result == -1)
			{
				popTail();
				return;
			}
		}
		storeQuat24();
		thread->SetCurrentStackState(4);
		thread->SetSleepTime(1.0f, false);
		return;
	Gate6Flow:
		if (!gate(6))
			return;
	LabE140:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent24 = ParamNode(parent, 0x24);
			if (parent24)
			{
				Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
				parent24->GetWorldPos(wpos);
				const float* wp = reinterpret_cast<const float*>(&wpos);
				float blended[3] = {
					slotF(0) * 0.2f + wp[0],
					slotF(1) * 0.2f + wp[1],
					slotF(2) * 0.2f + wp[2],
				};
				if (parent)
				{
					int orientBuf[4] = { 0, 0, 0, 0 };
					parent->GetWorldOrient(orientBuf);
				}
				uint32_t buf[4] = {
					fbitsOf(blended[0]),
					fbitsOf(blended[1]),
					fbitsOf(blended[2]),
					0,
				};
				parent24->TriggerGlobalScript(0x336, buf);
			}
		}
		goto Gate7Flow;
	Gate7:
		goto Gate7Flow;
	Gate7Flow:
		if (!gate(7))
			return;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0);
		SetParamWord(ParamNode(node, 0x24), 0x24, 0);
		if (thread->CurrentLocalSlot(10) == 1)
		{
			slotF(13) = 0.35f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x788), ParamWord(CacheScriptNode, 0x1fc) };
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86A250(0x5e, buf);
			goto Gate8Flow;
		}
		if (thread->CurrentLocalSlot(10) == 2)
		{
			slotF(13) = 1.05f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x784), ParamWord(CacheScriptNode, 0x1fc) };
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86A250(0x5e, buf);
			goto Gate9Flow;
		}
		if (thread->CurrentLocalSlot(10) == 3)
		{
			slotF(13) = 0.34f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x780), ParamWord(CacheScriptNode, 0x1fc) };
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86A250(0x5e, buf);
			goto Gate10Flow;
		}
		{
			uint32_t buf = 3;
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
		goto Gate11Flow;
	Gate8:
		goto Gate8Flow;
	Gate8Flow:
		if (!gate(8))
			return;
		goto LabAfterBranches;
	Gate9:
		goto Gate9Flow;
	Gate9Flow:
		if (!gate(9))
			return;
		goto LabAfterBranches;
	Gate10:
		goto Gate10Flow;
	Gate10Flow:
		if (!gate(10))
			return;
	LabAfterBranches:
		{
			uint32_t buf[1] = { 3 };
			SendScript(ParamNode(node, 0x24), -14, &buf);
		}
	Gate11:
		goto Gate11Flow;
	Gate11Flow:
		if (!gate(11))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(9);
			setParamFloat(parent, 0x34, 0.0f);
			if (parent)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
					motion->SetUpdateAbsolute(true);
			}
			if (auto* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
			{
				Orientation endOrient{};
				motion->GetWorldEndOrient(endOrient);
				float eo[4];
				std::memcpy(eo, &endOrient, sizeof(eo));
				slotF(14) = eo[0];
				slotF(15) = eo[1];
				slotF(16) = eo[2];
				slotF(17) = eo[3];
				Vector4f endPos(0.0f, 0.0f, 0.0f, 0.0f);
				motion->GetWorldEndPos(endPos);
				const float* ep = reinterpret_cast<const float*>(&endPos);
				slotF(18) = ep[0];
				slotF(19) = ep[1];
				slotF(20) = ep[2];
			}
			Node* const parent68 = ParamNode(parent, 0x68);
			slotF(21) = slotF(0) * slotF(13) + paramFloat(parent68, 0x3c);
			slotF(22) = slotF(1) * slotF(13) + paramFloat(parent68, 0x40);
			slotF(23) = slotF(2) * slotF(13) + paramFloat(parent68, 0x44);
			slotF(24) = 0.0f;
		}
		tailBlend();
		return;
	Gate13:
		if (!gate(13))
			return;
		{
			float t = Scene::TimePassed * 2.5f + slotF(24);
			slotF(24) = t;
			if (1.0f < t)
				slotF(24) = 1.0f;
			const float q0[4] = { slotF(14), slotF(15), slotF(16), slotF(17) };
			float q[4] = { slotF(6), slotF(7), slotF(8), slotF(9) };
			Helper_46C070(q0, q, slotF(24));
			if (node)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(node))
				{
					Orientation orient{};
					std::memcpy(&orient, q, sizeof(q));
					motion->SetWorldEndOrient(orient);
				}
			}
			const float blend = 1.0f - slotF(24);
			const float bx = slotF(21) * slotF(24) + slotF(18) * blend;
			const float by = slotF(22) * slotF(24) + slotF(19) * blend;
			const float bz = slotF(23) * slotF(24) + slotF(20) * blend;
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
			{
				if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				{
					Vector4f endPos(bx, by, bz, 0.0f);
					motion->SetWorldEndPos(endPos);
				}
			}
		}
		tailBlend();
		return;
	Gate15:
		if (!gate(15))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent24 = ParamNode(parent, 0x24);
			if (parent24)
			{
				parent24->TriggerGlobalScript(0x337, nullptr);
				goto Gate16Flow;
			}
		}
		goto LabStore;
	Gate16:
		goto Gate16Flow;
	Gate16Flow:
		if (!gate(16))
			return;
	LabStore:
		storeInstall();
	Gate17:
		goto Gate17Flow;
	Gate17Flow:
		if (!thread->HasSavedCallStack())
		{
			popTail();
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(0x11);
			if (result == 1)
				return;
		}
		popTail();
		return;
	}

	//  Handler native @0X56EE80: 25 method(s), 10 local(s), AdjustStackSize(25).
	//  Purpose: Normal_Move random-turn / facing driver.
	//  State 0 zeroes identity quats in locals 8-11/21-24,
	//  stores the zero vector (@0x487F70) into the parent's
	//  params[0x78..80] (marker 0x12 on the parent), then
	//  runs Helper_55BFB0 on {parent params[0x68] node's
	//  params+0x3C/40/44} into locals 0-2 (Cache = this
	//  node). Gate 1: marker 0 on the params[0x24] node,
	//  its params[0x24] = 0; local 3 = that node's
	//  params[0x38] word; marker 0x1A on the parent, its
	//  params[0xA8] = local 3; marker 0x17 on params[0x24],
	//  its params[0x98] = 0; _86A250(0x5E, {Cache
	//  params[0x6DC], -1}) on the parent. Gate 2: params
	//  [0x3C] == 0 -> state 5 + sleep 1.0, else send -75
	//  {0} to the params[0x3C] node. Gate 3: Rand_integer
	//  (bound 3) + 8 as float, send -3 {that, 1.7f, 0} to
	//  the parent params[0x9C] node. Gate 4 pass/none ->
	//  state 5 + sleep 1.0. Gates 5/6: parent markers
	//  0x1A/0x19 clear params[0xA8]/[0xA4]; marker 0x1BF on
	//  the Cache node; local 4 = Cache params[0x77C] list
	//  count (float); local 5 = Rand_integer(that count);
	//  when the parent params[0x24] node's word is set,
	//  poll prop 0xD on it into local 6, marker 0x12E on
	//  Cache, and when local 6's Cache params[0x538] list
	//  element is non-zero, marker 0x12E again +
	//  TriggerGlobalScript(0x541, buf) on the element into
	//  local 7. Shared tail (states 7/8/11 breaks):
	//  marker 0x1BF on Cache, _86A250(0x5E, {77C list
	//  element float at local 5, Cache params[0x1FC]}) on
	//  the parent, gate 0xC, state 0xD + sleep -1. Gate 7:
	//  local 7 == 7 -> state 8 + sleep 3.0; == 8 ->
	//  Rand_integer into local 5; else local 5 = clamp
	//  (local 7 in [0, local 4)). Gates 8/9 (states 8/9):
	//  TriggerGlobalScript(0x605) on the params[0x34]
	//  node. Gate 10 (state 0xA): StoreMethodInformation
	//  (@0x48CDF0) to Handler_569D80. Gate 0xB (state
	//  0xB): shared tail. Gate 0xE (states 0xD/0xE):
	//  parent markers 0x1A/0x19 clear params[0xA8]/[0xA4];
	//  Rand_number < 0.75 builds a random XZ direction
	//  (locals 12-14), cross with the up vector
	//  (@0x487F10, locals 15-17) into locals 18-20, the
	//  facing matrix -> quat (Helper_46BB10) stored at the
	//  params[0x24] node's params+0xDC (marker 0x1E);
	//  quat multiply of its params+0xB0 block by the
	//  negated +0xDC block into locals 21-24; axis-angle
	//  (Helper_46BA10) under 1.8849558 restores +0xDC from
	//  +0xB0 (marker 0x1E). Tail: state 0xF + sleep 0.2.
	//  Gate 0x10 (states 0xF/0x10): Trigger 0x605 on
	//  params[0x34]; gate 0x11 (state 0x11):
	//  StoreMethodInformation to Handler_569D80; gate
	//  0x12 (states 0x12+): result 1 = stay, else pop.
	//  Receivers verified from objdump
	//  (@0x56EE80-0x56FFxx); node+0x40 = parent.
	static void Handler_56EE80(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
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
		auto fbitsOf = [&](const float value) -> uint32_t {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			return bits;
		};
		auto popTail = [&]() {
			for (int i = 0; i < 0x19; ++i)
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
		auto sleepTail = [&](const int nextState, const float seconds) {
			thread->SetCurrentStackState(nextState);
			thread->SetSleepTime(seconds, false);
		};
		auto randInteger = [&](const int bound) -> int {
			int buf[2] = { 0, bound };
			if (tBuiltin)
				tBuiltin->Rand_integer(buf);
			return buf[0];
		};
		auto randNumber = [&]() -> float {
			float value = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&value);
			return value;
		};
		auto listElemWord = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				list65->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		auto listCount = [&](const uint32_t listWord) -> int {
			int count = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int* sizeParams[2] = { &count, (int*)&listWord };
				list65->PerformOperation(5, sizeParams);
			}
			return count;
		};
		auto sharedTail = [&]() {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x1bf);
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x77c);
			const uint32_t elemWord = listElemWord(listWord, thread->CurrentLocalSlot(5));
			uint32_t buf[2] = { elemWord, ParamWord(CacheScriptNode, 0x1fc) };
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86A250(0x5e, buf);
		};
		if (state < 0 || state > 0x12)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5:
		case 6: goto Gate56;
		case 7: goto Gate7;
		case 8: goto Gate9Note;
		case 9: goto Gate9Note2;
		case 0xa: goto Gate10;
		case 0xb: goto Gate11Check;
		case 0xc: goto Gate12Check;
		case 0xd:
		case 0xe: goto Gate14;
		case 0xf:
		case 0x10: goto Gate16;
		case 0x11: goto Gate17;
		case 0x12:
			if (!gate(0x12))
				return;
			popTail();
			return;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x19);
		thread->CurrentLocalSlot(8) = 0;
		thread->CurrentLocalSlot(9) = 0;
		thread->CurrentLocalSlot(10) = 0;
		thread->CurrentLocalSlot(11) = (int)0x3f800000;
		thread->CurrentLocalSlot(21) = 0;
		thread->CurrentLocalSlot(22) = 0;
		thread->CurrentLocalSlot(23) = 0;
		thread->CurrentLocalSlot(24) = (int)0x3f800000;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0x12);
			setParamFloat(parent, 0x78, 0.0f);
			setParamFloat(parent, 0x7c, 0.0f);
			setParamFloat(parent, 0x80, 0.0f);
			Node* const parent68 = ParamNode(parent, 0x68);
			float pair[6] = {
				0.0f, 0.0f, 0.0f,
				paramFloat(parent68, 0x3c),
				paramFloat(parent68, 0x40),
				paramFloat(parent68, 0x44),
			};
			ScriptThread::CurrentScriptNode = node;
			Helper_55BFB0(thread, pair);
			thread->CurrentLocalSlot(0) = (int)fbitsOf(pair[0]);
			thread->CurrentLocalSlot(1) = (int)fbitsOf(pair[1]);
			thread->CurrentLocalSlot(2) = (int)fbitsOf(pair[2]);
		}
	Gate1:
		if (!gate(1))
			return;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0);
		SetParamWord(ParamNode(node, 0x24), 0x24, 0);
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent68 = ParamNode(parent, 0x68);
			const uint32_t word38 = ParamWord(parent68, 0x38);
			thread->CurrentLocalSlot(3) = (int)word38;
			if (parent)
				parent->_86B4B0(0x1a);
			SetParamWord(parent, 0xa8, word38);
		}
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x17);
		SetParamWord(ParamNode(node, 0x24), 0x98, 0);
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x6dc), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (ParamWord(node, 0x3c) == 0)
		{
			sleepTail(5, 1.0f);
			return;
		}
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x3c), -75, &buf);
		}
	Gate3:
		if (!gate(3))
			return;
		{
			const int rolled = randInteger(3);
			const float first = (float)(rolled + 8);
			const float one7 = 1.7f;
			uint32_t buf[3] = { fbitsOf(first), fbitsOf(one7), 0 };
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x9c), -3, buf);
		}
	Gate4:
		if (!thread->HasSavedCallStack())
		{
			sleepTail(5, 1.0f);
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == 1)
				return;
			if (result == -1)
			{
				popTail();
				return;
			}
		}
		sleepTail(5, 1.0f);
		return;
	Gate56:
		if (!gate(6))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0x1a);
			SetParamWord(parent, 0xa8, 0);
			if (parent)
				parent->_86B4B0(0x19);
			setParamFloat(parent, 0xa4, 0.0f);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x1bf);
			const int count = listCount(ParamWord(CacheScriptNode, 0x77c));
			slotF(4) = (float)count;
			thread->CurrentLocalSlot(5) = randInteger(count);
			if (ParamWord(parent, 0x24) != 0)
			{
				uint32_t pollWord = 0;
				if (Node* const pollNode = ParamNode(parent, 0x24))
				{
					if (pollNode->m_ScriptEntity && pollNode->m_ScriptEntity->Script)
						pollNode->m_ScriptEntity->Script->PollPropertyWord_869E80(pollNode, 0xd, (int*)&pollWord);
				}
				thread->CurrentLocalSlot(6) = (int)pollWord;
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x12e);
				const uint32_t elemWord = listElemWord(ParamWord(CacheScriptNode, 0x538), (int)pollWord);
				if (pollWord != 0 && elemWord != 0)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x12e);
					Node* const elemNode = (Node*)(uintptr_t)elemWord;
					uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(5) };
					//  Native passes &fStack_b0 (the Rand buf
					//  area) whose word 0 the trigger may
					//  rewrite; the stored result is read
					//  back into local 7.
					if (elemNode && IsRegisteredNode(elemNode))
						elemNode->TriggerGlobalScript(0x541, buf);
					thread->CurrentLocalSlot(7) = (int)buf[0];
					goto Gate7Flow;
				}
			}
		}
		sharedTail();
		goto Gate12Check;
	Gate7:
		goto Gate7Flow;
	Gate7Flow:
		if (!gate(7))
			return;
		{
			const int value = thread->CurrentLocalSlot(7);
			if (value == 7)
			{
				sleepTail(8, 3.0f);
				return;
			}
			if (value == 8)
			{
				slotF(4) = slotF(4);
				thread->CurrentLocalSlot(5) = randInteger((int)slotF(4));
			}
			else
			{
				thread->CurrentLocalSlot(5) = value;
				if (value < 0)
					thread->CurrentLocalSlot(5) = 0;
				else if ((int)slotF(4) <= value)
					thread->CurrentLocalSlot(5) = 0;
			}
		}
		sharedTail();
		goto Gate12Check;
	Gate9Note:
		//  States 8/9 enter at gate 9 (inside the shared
		//  LAB after the state-7 clamp): Trigger 0x605.
		goto Gate9Flow;
	Gate9Note2:
		goto Gate9Flow;
	Gate9Flow:
		if (!gate(9))
			return;
		if (Node* const target34 = ParamNode(node, 0x34))
			target34->TriggerGlobalScript(0x605, nullptr);
	Gate10:
		if (!gate(10))
			return;
		thread->StoreMethodInformation(&Handler_56EE80, -1, &Handler_569D80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
	Gate11Check:
		if (!gate(11))
			return;
		sharedTail();
	Gate12Check:
		if (!gate(12))
			return;
		sleepTail(0xd, -1.0f);
		return;
	Gate14:
		if (!gate(14))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0x1a);
			SetParamWord(parent, 0xa8, 0);
			if (parent)
				parent->_86B4B0(0x19);
			setParamFloat(parent, 0xa4, 0.0f);
			if (randNumber() < 0.75f)
			{
				slotF(12) = randNumber() * 2.0f - 1.0f;
				slotF(14) = randNumber() * 2.0f - 1.0f;
				slotF(13) = 0.0f;
				float nx = slotF(12);
				float nz = slotF(14);
				if (nx * nx + nz * nz != 0.0f)
				{
					const float inv = 1.0f / sqrtf(nx * nx + nz * nz);
					nx *= inv;
					nz *= inv;
				}
				slotF(12) = nx;
				slotF(13) = 0.0f;
				slotF(14) = nz;
				const float up[3] = { 0.0f, 1.0f, 0.0f };
				slotF(15) = up[0];
				slotF(16) = up[1];
				slotF(17) = up[2];
				slotF(18) = slotF(14) * slotF(16) - slotF(13) * slotF(17);
				slotF(19) = slotF(17) * slotF(12) - slotF(14) * slotF(15);
				slotF(20) = slotF(13) * slotF(15) - slotF(16) * slotF(12);
				const float matrix[16] = {
					slotF(18), slotF(19), slotF(20), 0.0f,
					up[0], up[1], up[2], 0.0f,
					nx, 0.0f, nz, 0.0f,
					0.0f, 0.0f, 0.0f, 1.0f,
				};
				float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				Helper_46BB10(matrix, quat);
				Node* const target24 = ParamNode(node, 0x24);
				if (target24)
					target24->_86B4B0(0x1e);
				setParamFloat(target24, 0xdc, quat[0]);
				setParamFloat(target24, 0xe0, quat[1]);
				setParamFloat(target24, 0xe4, quat[2]);
				setParamFloat(target24, 0xe8, quat[3]);
				const float ax = paramFloat(target24, 0xb0);
				const float ay = paramFloat(target24, 0xb4);
				const float az = paramFloat(target24, 0xb8);
				const float aw = paramFloat(target24, 0xbc);
				const float bx = -paramFloat(target24, 0xdc);
				const float by = -paramFloat(target24, 0xe0);
				const float bz = -paramFloat(target24, 0xe4);
				const float bw = paramFloat(target24, 0xe8);
				slotF(21) = aw * bx + bw * ax + (bz * ay - az * by);
				slotF(22) = by * aw + bw * ay + (az * bx - bz * ax);
				slotF(23) = bz * aw + bw * az + (by * ax - ay * bx);
				slotF(24) = bw * aw - (bx * ax + by * ay + bz * az);
				const float rel[4] = { slotF(21), slotF(22), slotF(23), slotF(24) };
				float angle = 0.0f;
				float axis[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				Helper_46BA10(rel, &angle, axis);
				if (angle < 1.8849558f)
				{
					if (target24)
						target24->_86B4B0(0x1e);
					setParamFloat(target24, 0xdc, ax);
					setParamFloat(target24, 0xe0, ay);
					setParamFloat(target24, 0xe4, az);
					setParamFloat(target24, 0xe8, aw);
				}
			}
		}
		sleepTail(0xf, 0.2f);
		return;
	Gate16:
		if (!gate(16))
			return;
		if (Node* const target34 = ParamNode(node, 0x34))
			target34->TriggerGlobalScript(0x605, nullptr);
	Gate17:
		if (!gate(17))
			return;
		thread->StoreMethodInformation(&Handler_56EE80, -1, &Handler_569D80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		goto Gate12Flow;
	Gate12Flow:
		if (!thread->HasSavedCallStack())
		{
			popTail();
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == 1)
				return;
		}
		popTail();
		return;
	}


	//  Paired method states (native addresses in names):
	//  bodies ported; DecreaseStateMessageCount tails
	//  preserved where the native body jumps to @0x48CD50.
	//  Native 0x55CD30 (method id 0x11E, thread Handler_55CB50),
	//  0x55CD30-0x55CDFA jmp @0x48CD50 (both branches,
	//  objdump + REA). Purpose: marker-sequence copy:
	//  params[0x40] = parent's parent's parent node
	//  (three node+0x40 steps, marker 0xE on this node);
	//  that node's params[0x68] -> params[0x24]
	//  (marker 7); params[0x40] node's params[0x60] ->
	//  params[0x28] (marker 8), [0x5C] -> [0x2C]
	//  (marker 9), [0x6C] -> [0x30] (marker 0xA) and
	//  [0x58] -> [0x34] (marker 0xB), markers on this
	//  node before each store; when params[0x40] ==
	//  Common params[0x84], marker 0xC and
	//  params[0x38] = params[0x34], else marker 0xD and
	//  params[0x3C] = params[0x34]. Decrease tail on
	//  both branches.
	static void State_55CD30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		Node* const grandparent = parent ? parent->m_Parent : nullptr;
		Node* const greatGrandparent = grandparent ? grandparent->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0xe);
		SetParamWord(node, 0x40, (uint32_t)(uintptr_t)greatGrandparent);
		const uint32_t w68 = ParamWord(greatGrandparent, 0x68);
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x24, w68);
		const uint32_t w60 = ParamWord(ParamNode(node, 0x40), 0x60);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x28, w60);
		const uint32_t w5c = ParamWord(ParamNode(node, 0x40), 0x5c);
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x2c, w5c);
		const uint32_t w6c = ParamWord(ParamNode(node, 0x40), 0x6c);
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x30, w6c);
		const uint32_t w58 = ParamWord(ParamNode(node, 0x40), 0x58);
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x34, w58);
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x38, ParamWord(node, 0x34));
		}
		else
		{
			if (node)
				node->_86B4B0(0xd);
			SetParamWord(node, 0x3c, ParamWord(node, 0x34));
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x55CBD0 (method id 0x13A, thread Handler_55CB50),
	//  0x55CBD0-0x55CCBD jmp @0x48CD50 (objdump + REA).
	//  Purpose: marker-sequence copy: local slot 0 = 0
	//  ([[stack]+4][CurrentLocalOffset]); the Cache
	//  params[0x2B0] node's params[0xAC] -> params[0x6C]
	//  (marker 0x15 on this node), [0xB0] -> [0x70]
	//  (marker 0x16), [0xB4] -> [0x74] (marker 0x17);
	//  marker 0x18, then params[0x78] (float) =
	//  params[0x74] + 50.0f (@0x9B3968); marker 0x19,
	//  then params[0x7C] = params[0x74]. Decrease tail.
	static void State_55CBD0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(0) = 0;
		const uint32_t wac = ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0xac);
		if (node)
			node->_86B4B0(0x15);
		SetParamWord(node, 0x6c, wac);
		const uint32_t wb0 = ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0xb0);
		if (node)
			node->_86B4B0(0x16);
		SetParamWord(node, 0x70, wb0);
		const uint32_t wb4 = ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0xb4);
		if (node)
			node->_86B4B0(0x17);
		SetParamWord(node, 0x74, wb4);
		if (node)
			node->_86B4B0(0x18);
		{
			const uint32_t w74 = ParamWord(node, 0x74);
			float f74;
			std::memcpy(&f74, &w74, sizeof(f74));
			const float f78 = f74 + 50.0f;
			uint32_t w78;
			std::memcpy(&w78, &f78, sizeof(w78));
			SetParamWord(node, 0x78, w78);
		}
		if (node)
			node->_86B4B0(0x19);
		SetParamWord(node, 0x7c, ParamWord(node, 0x74));
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55CCD0 (method id 0x13C, thread Handler_55CB50),
	// 0x55CCD0-0x55CD21 ret (objdump). Purpose: Cache =
	// Common node; Helper_629490 on {0, params[0x5C]} (the
	// stored node word is cleared when tagged for
	// unload); marker 0x13 on this node; params[0x5C] =
	// result. Decrease tail.
	static void State_55CCD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 0, ParamWord(node, 0x5c) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629490(buf);
		if (node)
			node->_86B4B0(0x13);
		SetParamWord(node, 0x5c, buf[0]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x565C90 (method id 0x218, thread Handler_56BE20),
	// 0x565C90-0x565CB2 jmp Decrease tail (objdump). Purpose:
	// marker 0xF (@0x86B4B0) on this node; its params[0x44]
	// = 1. Decrease tail.
	static void State_565C90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x44, 1);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x562890 (method id 0x218, thread Handler_56A170),
	// 0x562890-0x5628D1 ret (objdump). Purpose: when this
	// node's params[0x40] word equals the Common node's
	// params[0x84] word, SetSpeedMultiplier (@0x5010A0)
	// 0.95f on the params[0x48] node; then send -59 (null)
	// to the parent node. Decrease tail (jmp @0x48CD50).
	static void State_562890(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		SendScript(parent, -59, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x55CE00 (method id 0x21B, thread Handler_55CB50),
	//  0x55CE00-0x55CE77 call @0x48CD50 (objdump + REA).
	//  Purpose: marker 6 on the parent; when element 5 of
	//  the parent params[0x28] list(entity) is non-zero,
	//  marker 6 on the parent again and
	//  AddScriptProperty(0x12, args[0] word) (@0x869EA0)
	//  on that element. Decrease tail.
	static void State_55CE00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
			parent->_86B4B0(6);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t listWord = ParamWord(parent, 0x28);
		uint32_t elemWord = 0;
		if (list65 && listWord)
		{
			int idx = 5;
			int* getParams[3] = { (int*)&elemWord, &idx, (int*)&listWord };
			list65->PerformOperation(10, getParams);
		}
		if (elemWord != 0)
		{
			if (parent)
				parent->_86B4B0(6);
			uint32_t value = args ? ((const uint32_t*)args)[0] : 0;
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			if (IsRegisteredNode(elemNode))
				elemNode->AddScriptProperty(0x12, &value);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56A670 (method id 0x250, thread Handler_56A170),
	// 0x56A670-0x56AD6D ret (objdump + REA pseudocode).
	// Purpose: speed gate (0.95f on the params[0x40] node's
	// params[0x48] node when params[0x40] == Common
	// params[0x84]). Slot 0 = 0x100000 query flags;
	// world pos (@0x88CA80) of the params[0x40] node into
	// slots 1-3; saved bail; ConvertDirectionToWorldSpace
	// (@0x88C9C0) of {0,0,0.8} (pool vec scaled by
	// [0x9B3B80] = 0.8f) on this node; centre = conv +
	// slots 1-3 + {0, 0.3, 0} into slots 4-6; saved bail;
	// QuadTreeQuery (@0x486950 on tBuiltin) over
	// {0, centre xyz bits, 1.2f, slot0 flags, 0, 0};
	// Delete (@0x8718D0 on Global[65]) slot 7, slot 7 =
	// query result, slot 10 counter = 0; element loop
	// (count = [result+8] / Global[65] Size): element
	// into slot 8, skip when it equals params[0x40] word
	// or poll prop 1 (@0x869E80) is 8; acceptance chain
	// re-polls prop 0xF5 (@0x86A6A0) on the element then
	// prop 0x696 on its result until the value is one
	// of {0, 2, 3, 5, 6, 7, 0x15, 0x23, 0x32, 0x33};
	// Helper_566040 (@0x566040, Cache = this node) with
	// pair {0, element} into slot 9; saved bail; nonzero
	// result polls prop 0x69F on the element then prop
	// 0x2D on its result; not 0x12 installs: marker 0x1A
	// on this node, params[0x80] = element,
	// StoreMethodInformation via @0x48CE10
	// (Handler_56A170, 0, Handler_5667E0, node,
	// GlobalScriptsArray[43]). Decrease tail (call +
	// ret). Modelling deviations: list count/element
	// reads use Global[65] PerformOperation(5)/(10)
	// (native reads [list+8]/Size and [[list+4]+4 +
	// idx*Size] raw); query word 7 is 0 here (the native
	// buffer word aliases a stack slot holding the
	// params pointer; QuadTreeQuery input word 7 is not
	// modelled by the VehicleRepulsor precedent either).
	static void State_56A670(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto fbitsOf = [&](const float value) -> uint32_t {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			return bits;
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n))
				n->GetScriptEntityPropertyValue((int)prop, (uint8_t*)&word);
			return word;
		};
		auto nodeFromWord = [&](const uint32_t word) -> Node* {
			Node* const n = (Node*)(uintptr_t)word;
			return (n && IsRegisteredNode(n)) ? n : nullptr;
		};
		auto listCount65 = [&](const uint32_t listWord) -> int {
			int count = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int* sizeParams[2] = { &count, (int*)&listWord };
				list65->PerformOperation(5, sizeParams);
			}
			return count;
		};
		auto listElem65 = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				list65->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		thread->CurrentLocalSlot(0) = 0x100000;
		{
			Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const recv40 = ParamNode(node, 0x40))
				recv40->GetWorldPos(wpos);
			const float* wp = reinterpret_cast<const float*>(&wpos);
			slotF(1) = wp[0];
			slotF(2) = wp[1];
			slotF(3) = wp[2];
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float conv[3] = { 0.0f, 0.0f, 0.0f };
		{
			float cargs[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f };
			if (node)
				node->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(cargs));
			conv[0] = cargs[0];
			conv[1] = cargs[1];
			conv[2] = cargs[2];
		}
		slotF(4) = conv[0] + slotF(1) + 0.0f;
		slotF(5) = conv[1] + slotF(2) + 0.3f;
		slotF(6) = conv[2] + slotF(3) + 0.0f;
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			const float radius = 1.2f;
			int query[8] = {
				0,
				(int)fbitsOf(slotF(4)),
				(int)fbitsOf(slotF(5)),
				(int)fbitsOf(slotF(6)),
				(int)fbitsOf(radius),
				thread->CurrentLocalSlot(0),
				0,
				0,
			};
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
				list65->Delete((char*)&thread->CurrentLocalSlot(7));
			thread->CurrentLocalSlot(7) = query[0];
		}
		thread->CurrentLocalSlot(10) = 0;
		const uint32_t listWord = (uint32_t)thread->CurrentLocalSlot(7);
		if (listCount65(listWord) <= 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		for (;;)
		{
			const int index = thread->CurrentLocalSlot(10);
			const uint32_t elemWord = listElem65(listWord, index);
			thread->CurrentLocalSlot(8) = (int)elemWord;
			Node* const elemNode = nodeFromWord(elemWord);
			bool accepted = false;
			if (elemWord != ParamWord(node, 0x40) && pollWord(elemNode, 1) != 8)
			{
				static const uint32_t acceptVals[10] = { 0, 2, 3, 5, 6, 7, 0x15, 0x23, 0x32, 0x33 };
				for (int k = 0; k < 10; ++k)
				{
					Node* const f5Node = nodeFromWord(pollScriptWord(elemNode, 0xf5));
					if (pollScriptWord(f5Node, 0x696) == acceptVals[k])
					{
						accepted = true;
						break;
					}
				}
			}
			if (accepted)
			{
				ScriptThread::CurrentScriptNode = node;
				uint32_t pair[2] = { 0, elemWord };
				Helper_566040(thread, pair);
				thread->CurrentLocalSlot(9) = (int)pair[0];
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (pair[0] != 0)
				{
					Node* const node69F = nodeFromWord(pollScriptWord(elemNode, 0x69f));
					if (pollScriptWord(node69F, 0x2d) != 0x12)
					{
						if (node)
							node->_86B4B0(0x1a);
						SetParamWord(node, 0x80, elemWord);
						thread->StoreMethodInformation(&Handler_56A170, 0, &Handler_5667E0,
						                               node,
						                               (Scriptbaked*)GlobalScriptsArray[43]);
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
			thread->CurrentLocalSlot(10) = index + 1;
			if (index + 1 >= listCount65(listWord))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
	}
	// Native 0x566790 (method id 0x2E5, thread
	// Handler_55CB50), 0x566790-0x5667DE ret (objdump;
	// Decrease @0x48CD50 called, not jumped, then
	// ret). Purpose: build buf {args[0], args[1],
	// args[2], args+0xC float bits, 1} and run
	// Helper_566190(thread, buf) -- the params[0xD8]
	// list sweep described there. Decrease tail.
	static void State_566790(ScriptThread* thread, void* args)
	{
		const uint32_t* const argWords = (const uint32_t*)args;
		uint32_t buf[5] = { 0, 0, 0, 0, 1 };
		if (argWords)
		{
			buf[0] = argWords[0];
			buf[1] = argWords[1];
			buf[2] = argWords[2];
			buf[3] = argWords[3];
		}
		Helper_566190(thread, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55E890 (method id 0x2ED, thread Handler_567270),
	// 0x55E890-0x55EA10 jmp 0x48CD50 (objdump; REA
	// pseudocode). Purpose: marker 0x1C on this node,
	// params[0x88] = 1; when the parent params[0x10C] word
	// is 0, TriggerGlobalScript(0x642, null) on this node
	// unless the parent params velocity floats
	// (+0x44/+0x48/+0x4C) are all zero (compared against
	// the zero vector at [0x9B7084]); when params[0x10C]
	// is non-zero, trigger unless velocity Z <= 0
	// (comiss/jbe). Decrease tail (jmp).
	static void State_55E890(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0x1c);
		SetParamWord(node, 0x88, 1);
		auto paramFloat = [](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		bool trigger = false;
		if (ParamWord(parent, 0x10c) == 0)
		{
			if (paramFloat(parent, 0x44) != 0.0f || paramFloat(parent, 0x48) != 0.0f || paramFloat(parent, 0x4c) != 0.0f)
				trigger = true;
		}
		else if (paramFloat(parent, 0x4c) > 0.0f)
			trigger = true;
		if (trigger && node)
			node->TriggerGlobalScript(0x642, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 562CD0 (method id 0x2F0, thread Handler_56A170),
	// 562CD0 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {2, 0x2f} to the
	// parent node (node+0x40). Decrease tail.
	static void State_562CD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 2, 0x2f };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55DF50 (method id 0x313, thread Handler_56EE80),
	// 0x55DF50-0x55DF6B jmp Decrease tail (objdump). Purpose:
	// clear the Sleeping flag ([thread+0x34] &= 0xFEFFFFFF,
	// bit 24) and set the frame-wait deadline ([thread+0x30])
	// to -1, via ClearSleepingAndFrameWait. Decrease tail.
	static void State_55DF50(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5683F0 (method id 0x313, thread
	// Handler_567270), 0x5683F0-0x568437 jmp 0x48CD50
	// (objdump receiver tracking: ECX for the trigger
	// is the params[0x34] word). Purpose:
	// TriggerGlobalScript(0x61B, null) on the
	// params[0x34] node; when the thread has no saved
	// callstack, StoreMethodInformation via 0x48CDF0
	// (Handler_567270, -1, Handler_567270, node,
	// GlobalScriptsArray[43] [0xA3B8AC]). Decrease tail.
	static void State_5683F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target34 = ParamNode(node, 0x34))
			target34->TriggerGlobalScript(0x61b, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_567270, -1, &Handler_567270,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5703E0 (method id 0x313, thread Handler_563B10),
	// 0x5703E0-0x5704CD ret (objdump). Purpose: marker 0x7E
	// on the params[0x24] node, its params[0x35C] = 0; when
	// params[0x58] == 0 -> Decrease. Else marker 0x17 on
	// the parent with its params[0x94] = params[0x5C],
	// marker 0x13 here, params[0x5C] = 0 and its
	// +0x60/64/68 words copied to the parent's +0x98/9C/A0
	// (marker 0x18 on the parent); TriggerGlobalScript
	// (0x188) on the parent-of-(parent params[0x6C] node's
	// params[0x20] node) (saved bail -> Decrease); send
	// -36 {5, 0x11} to the parent. Decrease tail.
	static void State_5703E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x7e);
		SetParamWord(ParamNode(node, 0x24), 0x35c, 0);
		if (ParamWord(node, 0x58) != 0)
		{
			if (parent)
				parent->_86B4B0(0x17);
			SetParamWord(parent, 0x94, ParamWord(node, 0x5c));
			if (node)
				node->_86B4B0(0x13);
			const uint32_t w60 = ParamWord(node, 0x60);
			const uint32_t w64 = ParamWord(node, 0x64);
			const uint32_t w68 = ParamWord(node, 0x68);
			SetParamWord(node, 0x5c, 0);
			if (parent)
				parent->_86B4B0(0x18);
			SetParamWord(parent, 0x98, w60);
			SetParamWord(parent, 0x9c, w64);
			SetParamWord(parent, 0xa0, w68);
			Node* const chain1 = ParamNode(parent, 0x6c);
			Node* const chain2 = ParamNode(chain1, 0x20);
			Node* const triggerNode = chain2 ? chain2->m_Parent : nullptr;
			if (triggerNode && IsRegisteredNode(triggerNode))
				triggerNode->TriggerGlobalScript(0x188, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf[2] = { 5, 0x11 };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56D9A0 (method id 0x313, thread
	// Handler_56C0A0), 0x56D9A0-0x56D9FC jmp 0x48CD50
	// (objdump; slot test via [[thread+8]+4] +
	// [0xA3B760]). Purpose: when thread local slot 0
	// is 0, marker(5) on the Common node, clear its
	// params[0x54], and StoreMethodInformation via
	// 0x48CDF0 (Handler_56C0A0, -1, Handler_56A170,
	// node, GlobalScriptsArray[43]). Decrease tail.
	static void State_56D9A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(0) == 0)
		{
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(5);
			SetParamWord(CommonScriptNode, 0x54, 0);
			thread->StoreMethodInformation(&Handler_56C0A0, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55CF70 (method id 0x313, thread Handler_5667E0),
	// 0x55CF70-0x55CF8B jmp Decrease tail (objdump). Purpose:
	// TriggerGlobalScript(0x60F, null) (@0x86A340) on this
	// node. Decrease tail.
	static void State_55CF70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x60f, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55D710 (method id 0x3EF, thread Handler_56DB10),
	// 0x55D710-0x55D74D jmp 0x48CD50 (objdump). Purpose:
	// when the params[0x40] node's params[0x24] word is
	// non-zero, TriggerGlobalScript(0x337, null) on that
	// params[0x24] node (saved bail -> Decrease);
	// MotionLayer::SetUpdateAbsolute(false) (@0x5230B0,
	// dynamic_cast guard as in State_56B550) on the parent
	// node (node+0x40). Decrease tail (jmp).
	static void State_55D710(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				motion->SetUpdateAbsolute(false);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55DF00 (method id 0x3EF, thread
	// Handler_55D760), 0x55DF00-0x55DF42 jmp 0x48CD50
	// (objdump receiver tracking). Purpose: when the
	// params[0x40] node's params[0x24] word is set,
	// TriggerGlobalScript(0x337, null) on that
	// params[0x24] node (saved bail -> Decrease,
	// skipping the rest); then MotionLayer::
	// SetUpdateAbsolute(false) (@0x5230B0,
	// dynamic_cast<MotionLayer*> guard) on the parent
	// node (node+0x40). Decrease tail.
	static void State_55DF00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				motion->SetUpdateAbsolute(false);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55CF20 (method id 0x3EF, thread Handler_5667E0),
	// 0x55CF20-0x55CF5D jmp 0x48CD50 (objdump). Purpose:
	// when the params[0x40] node's params[0x24] word is
	// non-zero, TriggerGlobalScript(0x337, null) on that
	// params[0x24] node (saved bail -> Decrease);
	// MotionLayer::SetUpdateAbsolute(false) (@0x5230B0,
	// dynamic_cast guard as in State_56B550) on the parent
	// node (node+0x40). Decrease tail (jmp).
	static void State_55CF20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				motion->SetUpdateAbsolute(false);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x562940 (method id 0x409, thread Handler_56A170),
	//  0x562940-0x5629C4 jmp @0x48CD50 (objdump + REA).
	//  Purpose: speed gate (0.95f on parent params[0x48]
	//  when params[0x40] == Common params[0x84]); marker
	//  0x28 on the parent, its params[0xF0] = 1; when the
	//  params[0x30] node's params[0x28] is non-zero and
	//  its params[0x20] node's params[0x14] == 0x10,
	//  marker 0x28 on the parent again and its
	//  params[0xF0] = 0. Decrease tail.
	static void State_562940(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (parent)
			parent->_86B4B0(0x28);
		SetParamWord(parent, 0xf0, 1);
		Node* const target30 = ParamNode(node, 0x30);
		if (ParamWord(target30, 0x28) != 0 && ParamWord(ParamNode(target30, 0x20), 0x14) == 0x10)
		{
			if (parent)
				parent->_86B4B0(0x28);
			SetParamWord(parent, 0xf0, 0);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 5628E0 (method id 0x40A, thread Handler_56A170),
	// 5628E0 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {4, 0x12} to the
	// parent node (node+0x40). Decrease tail.
	static void State_5628E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 4, 0x12 };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56B2B0 (method id 0x40B, thread Handler_56A170),
	// 0x56B2B0-0x56B3FE ret (objdump). Purpose: same shape
	// as State_56B160 with outPair {0,1} for
	// Helper_55B880 (its convert branch reads
	// outPair[1]), tBuiltin GetOutVector (@0x487E80)
	// converted on the parent feeding Helper_566190, and
	// send -36 {2, 0x1E} to the parent node. Decrease
	// tail (call + ret).
	static void State_56B2B0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(ParamNode(node, 0x40), 0x14) == 8)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(parent, 0x10c) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		uint32_t outPair[2] = { 0, 1 };
		Helper_55B880(thread, outPair);
		if (outPair[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			auto fbits = [](const float value) -> uint32_t {
				uint32_t bits;
				std::memcpy(&bits, &value, sizeof(bits));
				return bits;
			};
			Vector4f builtinVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetOutVector(builtinVec);
			const float* bv = reinterpret_cast<const float*>(&builtinVec);
			int conv[6] = { 0, 0, 0, (int)fbits(bv[0]), (int)fbits(bv[1]), (int)fbits(bv[2]) };
			if (parent)
				parent->ConvertDirectionToWorldSpace(conv);
			const float quarter = 0.25f;
			uint32_t helperBuf[5] = { (uint32_t)conv[0], (uint32_t)conv[1], (uint32_t)conv[2], fbits(quarter), 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_566190(thread, helperBuf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t buf[2] = { 2, 0x1e };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56B400 (method id 0x40C, thread Handler_56A170),
	// 0x56B400-0x56B54E ret (objdump). Purpose: same shape
	// as State_56B160 with outPair {0,0} for
	// Helper_55B880, tBuiltin GetInVector (@0x487E50)
	// converted on the parent feeding Helper_566190, and
	// send -36 {2, 0x1D} to the parent node. Decrease
	// tail (call + ret).
	static void State_56B400(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(ParamNode(node, 0x40), 0x14) == 8)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(parent, 0x10c) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		uint32_t outPair[2] = { 0, 0 };
		Helper_55B880(thread, outPair);
		if (outPair[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			auto fbits = [](const float value) -> uint32_t {
				uint32_t bits;
				std::memcpy(&bits, &value, sizeof(bits));
				return bits;
			};
			Vector4f builtinVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(builtinVec);
			const float* bv = reinterpret_cast<const float*>(&builtinVec);
			int conv[6] = { 0, 0, 0, (int)fbits(bv[0]), (int)fbits(bv[1]), (int)fbits(bv[2]) };
			if (parent)
				parent->ConvertDirectionToWorldSpace(conv);
			const float quarter = 0.25f;
			uint32_t helperBuf[5] = { (uint32_t)conv[0], (uint32_t)conv[1], (uint32_t)conv[2], fbits(quarter), 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_566190(thread, helperBuf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t buf[2] = { 2, 0x1d };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56AFC0 (method id 0x40D, thread Handler_56A170),
	// 0x56AFC0-0x56B156 ret (objdump). Purpose: same shape
	// as State_56B160 with outPair {0,0} for
	// Helper_55B880, tBuiltin GetRightVector (@0x487EB0)
	// converted on the parent feeding Helper_566190
	// (saved bail -> Decrease); then when params[0x40] ==
	// Common params[0x84], thread local slot 18 = 0
	// (native [[thread+8]+4][CurrentLocalOffset] + 0x48,
	// computed from the thread argument at entry); send
	// -36 {2, 0x1B} to the parent node. Decrease tail
	// (call + ret).
	static void State_56AFC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(ParamNode(node, 0x40), 0x14) == 8)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(parent, 0x10c) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		uint32_t outPair[2] = { 0, 0 };
		Helper_55B880(thread, outPair);
		if (outPair[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			auto fbits = [](const float value) -> uint32_t {
				uint32_t bits;
				std::memcpy(&bits, &value, sizeof(bits));
				return bits;
			};
			Vector4f builtinVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetRightVector(builtinVec);
			const float* bv = reinterpret_cast<const float*>(&builtinVec);
			int conv[6] = { 0, 0, 0, (int)fbits(bv[0]), (int)fbits(bv[1]), (int)fbits(bv[2]) };
			if (parent)
				parent->ConvertDirectionToWorldSpace(conv);
			const float quarter = 0.25f;
			uint32_t helperBuf[5] = { (uint32_t)conv[0], (uint32_t)conv[1], (uint32_t)conv[2], fbits(quarter), 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_566190(thread, helperBuf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			thread->CurrentLocalSlot(18) = 0;
		{
			uint32_t buf[2] = { 2, 0x1b };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56B160 (method id 0x40E, thread Handler_56A170),
	// 0x56B160-0x56B2AE ret (objdump). Purpose: speed gate
	// (0.95f on the params[0x40] node's params[0x48] node
	// when params[0x40] == Common params[0x84]); gates:
	// params[0x40] node's params[0x14] == 8 or parent
	// params[0x10C] != 0 or Helper_55B880 (outPair {0,0})
	// result 0 -> Decrease. When params[0x40] ==
	// Common params[0x84]: tBuiltin GetLeftVector
	// (@0x487EE0) converted to world space on the parent
	// (ConvertDirectionToWorldSpace @0x88C9C0, buffer
	// {0,0,0,left xyz}) feeds Helper_566190
	// {conv xyz, 0.25f ([0x9B6AE0]), 0} (saved bail ->
	// Decrease). Send -36 {2, 0x1C} to the parent node
	// (node+0x40). Decrease tail (call + ret).
	static void State_56B160(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(ParamNode(node, 0x40), 0x14) == 8)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(parent, 0x10c) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		uint32_t outPair[2] = { 0, 0 };
		Helper_55B880(thread, outPair);
		if (outPair[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			auto fbits = [](const float value) -> uint32_t {
				uint32_t bits;
				std::memcpy(&bits, &value, sizeof(bits));
				return bits;
			};
			Vector4f builtinVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetLeftVector(builtinVec);
			const float* bv = reinterpret_cast<const float*>(&builtinVec);
			int conv[6] = { 0, 0, 0, (int)fbits(bv[0]), (int)fbits(bv[1]), (int)fbits(bv[2]) };
			if (parent)
				parent->ConvertDirectionToWorldSpace(conv);
			const float quarter = 0.25f;
			uint32_t helperBuf[5] = { (uint32_t)conv[0], (uint32_t)conv[1], (uint32_t)conv[2], fbits(quarter), 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_566190(thread, helperBuf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t buf[2] = { 2, 0x1c };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55FAD0 (method id 0x413, thread Handler_5685F0),
	// 0x55FAD0-0x55FB4A ret (objdump). Purpose: when the
	// parent params[0x10C] word is 0, run Helper_55B880;
	// when its result is non-zero, marker 5 on the parent,
	// its params[0x24] = 8, and TriggerGlobalScript(0x644,
	// {0}) on this node. Decrease tail.
	static void State_55FAD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(parent, 0x10c) == 0)
		{
			uint32_t outPair[2] = { 0, 0 };
			Helper_55B880(thread, outPair);
			if (outPair[0] != 0)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 8);
				uint32_t buf[1] = { 0 };
				if (node)
					node->TriggerGlobalScript(0x644, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55FBD0 (method id 0x413, thread Handler_568960),
	// 0x55FBD0-0x55FC79 ret (objdump). Purpose: speed gate
	// (0.95f on parent params[0x48] when params[0x40] ==
	// Common params[0x84]); when parent params[0x10C] == 0,
	// Cache = this node, Helper_55B880; result non-zero ->
	// marker 5 on parent, its params[0x24] = 1, Trigger
	// 0x644 {0} on this node. Decrease tail.
	static void State_55FBD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (ParamWord(parent, 0x10c) == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			uint32_t outPair[2] = { 0, 0 };
			Helper_55B880(thread, outPair);
			if (outPair[0] != 0)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 1);
				uint32_t buf[1] = { 0 };
				if (node)
					node->TriggerGlobalScript(0x644, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55EA20 (method id 0x41D, thread Handler_567270),
	// 0x55EA20-0x55F039 ret (objdump + REA pseudocode).
	// Purpose: rotate the params[0x24] node's +0xDC quat
	// by -pi/2 about Y (cos/sin via Helper_4659A0/
	// Helper_465AA0 @0x4659A0/@0x465AA0 at -1.5707964f,
	// [0xBFC90FDB]; the expanded Hamilton product with
	// the (0,0,sin,cos) axis quat keeps its native
	// zero-component terms), store to +0xDC (marker
	// 0x1E) and +0xB0 (marker 0x1B), SetWorldOrient
	// (@0x88E660 wrapper -> @0x87F240) on the params[0x40]
	// node; saved bail; send -23 {0, 1} to the params[0x24]
	// node; saved bail; when params[0x28] is set: send
	// -11 {its params+0x10..1C words, 3} to it, saved
	// bail, a dead GetOrient (@0x483680) read on this node
	// (result unused, as in Handler_56C0A0), rotate its
	// params+0x10 quat the same way, SetOrient (@0x88DB20)
	// on it, send -10 {5.0f, 3} to it, saved bail; finally
	// send -5 (null) to the params[0x28] node. Decrease
	// tail (call + ret). Helper_4659A0/465AA0 already
	// exist in this class (no local copies needed).
	// Modelling deviation: the native repeated buffer
	// aliasing of the two rotations is modelled with
	// separate quat locals carrying the same values.
	static void State_55EA20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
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
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		auto rotateY = [&](const float q[4], float out[4]) {
			const float c = Helper_4659A0(-1.5707963705062866f);
			const float s = Helper_465AA0(-1.5707963705062866f);
			const float x = q[0];
			const float y = q[1];
			const float z = q[2];
			const float w = q[3];
			out[0] = w * 0.0f + x * c + (y * 0.0f - z * s);
			out[1] = w * s + y * c + (z * 0.0f - x * 0.0f);
			out[2] = w * 0.0f + z * c + (s * x - y * 0.0f);
			out[3] = w * c - (y * s + x * 0.0f + z * 0.0f);
		};
		Node* const target24 = ParamNode(node, 0x24);
		const float q24[4] = {
			paramFloat(target24, 0xdc),
			paramFloat(target24, 0xe0),
			paramFloat(target24, 0xe4),
			paramFloat(target24, 0xe8),
		};
		float rot[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		rotateY(q24, rot);
		if (target24)
			target24->_86B4B0(0x1e);
		setParamFloat(target24, 0xdc, rot[0]);
		setParamFloat(target24, 0xe0, rot[1]);
		setParamFloat(target24, 0xe4, rot[2]);
		setParamFloat(target24, 0xe8, rot[3]);
		if (target24)
			target24->_86B4B0(0x1b);
		setParamFloat(target24, 0xb0, rot[0]);
		setParamFloat(target24, 0xb4, rot[1]);
		setParamFloat(target24, 0xb8, rot[2]);
		setParamFloat(target24, 0xbc, rot[3]);
		{
			Orientation orient{};
			std::memcpy(&orient, rot, sizeof(rot));
			if (Node* const recv40 = ParamNode(node, 0x40))
				recv40->SetWorldOrient(orient);
		}
		if (bailDecrease())
			return;
		{
			uint32_t buf[2] = { 0, 1 };
			SendScript(target24, -23, buf);
		}
		if (bailDecrease())
			return;
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			{
				uint32_t buf[5] = {
					ParamWord(target28, 0x10),
					ParamWord(target28, 0x14),
					ParamWord(target28, 0x18),
					ParamWord(target28, 0x1c),
					3,
				};
				SendScript(target28, -11, buf);
			}
			if (bailDecrease())
				return;
			if (node)
			{
				Orientation deadOrient{};
				node->GetOrient(deadOrient);
			}
			const float q28[4] = {
				paramFloat(target28, 0x10),
				paramFloat(target28, 0x14),
				paramFloat(target28, 0x18),
				paramFloat(target28, 0x1c),
			};
			float rot2[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			rotateY(q28, rot2);
			{
				Orientation orient{};
				std::memcpy(&orient, rot2, sizeof(rot2));
				if (target28)
					target28->SetOrient(orient);
			}
			{
				const float five = 5.0f;
				uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 3 };
				SendScript(target28, -10, buf);
			}
			if (bailDecrease())
				return;
		}
		SendScript(ParamNode(node, 0x28), -5, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x568480 (method id 0x41E, thread Handler_55F040),
	// 0x568480-0x5685E8 ret (objdump; REA pseudocode for
	// the stack-buffer shuffle). Purpose: when
	// params[0x28] is set: its params+0x7C/80/84 words are
	// read, marker 9 on that node, and the same three
	// words written back to +0x7C/80/84 (the +-word
	// shuffle through the +0x70 block buffers is dead in
	// the native body); send -21 with an all-zero
	// 8-word buffer (the zero-vector stores) to that node;
	// saved bail -> Decrease (no store); thread local
	// slot 0 = 0 ([[thread+8]+4][CurrentLocalOffset],
	// port CurrentLocalSlot(0)). Then
	// StoreMethodInformation via 0x48CDF0 (Handler_55F040,
	// -1, Handler_567270, node, GlobalScriptsArray[43]).
	// Decrease tail (call + ret).
	static void State_568480(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			const uint32_t w7c = ParamWord(target28, 0x7c);
			const uint32_t w80 = ParamWord(target28, 0x80);
			const uint32_t w84 = ParamWord(target28, 0x84);
			if (target28)
				target28->_86B4B0(9);
			SetParamWord(target28, 0x7c, w7c);
			SetParamWord(target28, 0x80, w80);
			SetParamWord(target28, 0x84, w84);
			uint32_t buf[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
			SendScript(target28, -21, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(0) = 0;
		}
		thread->StoreMethodInformation(&Handler_55F040, -1, &Handler_567270,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x568390 (method id 0x583, thread Handler_567270),
	// 0x568390-0x5683BB jmp Decrease tail (objdump). Purpose:
	// StoreMethodInformation via 0x48CDF0 (Handler_567270,
	// -1, Handler_567270, node, GlobalScriptsArray[43]
	// [0xA3B8AC]). Decrease tail.
	static void State_568390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_567270, -1, &Handler_567270,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5683C0 (method id 0x586, thread Handler_567270),
	// 0x5683C0-0x5683EB jmp Decrease tail (objdump). Purpose:
	// StoreMethodInformation via 0x48CDF0 (Handler_567270,
	// -1, Handler_567270, node, GlobalScriptsArray[43]
	// [0xA3B8AC]). Decrease tail.
	static void State_5683C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_567270, -1, &Handler_567270,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5623E0 (method id 0x588, thread Handler_56A170),
	// 0x5623E0-0x562468 ret (objdump). Purpose: speed gate
	// (0.95f on parent params[0x48] when params[0x40] ==
	// Common params[0x84]); marker 6 on the parent; when
	// element 2 of the parent params[0x28] list(entity) is
	// non-zero, marker 6 on the parent again and
	// TriggerGlobalScript(0x648, null) on that element.
	// Decrease tail (jmp).
	static void State_5623E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (parent)
			parent->_86B4B0(6);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t listWord = ParamWord(parent, 0x28);
		uint32_t elemWord = 0;
		if (list65 && listWord)
		{
			int idx = 2;
			int* getParams[3] = { (int*)&elemWord, &idx, (int*)&listWord };
			list65->PerformOperation(10, getParams);
		}
		if (elemWord != 0)
		{
			if (parent)
				parent->_86B4B0(6);
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			if (IsRegisteredNode(elemNode))
				elemNode->TriggerGlobalScript(0x648, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 5629D0 (method id 0x58A, thread Handler_56A170),
	// 5629D0 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {2, 0x15} to the
	// parent node (node+0x40). Decrease tail.
	static void State_5629D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 2, 0x15 };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55CEC0 (method id 0x59C, thread
	// Handler_55CB50), 0x55CEC0-0x55CF16 jmp 0x48CD50
	// (objdump). Purpose: marker(2) on this node,
	// params[0x10] = 0; when params[0xC] is
	// 0/1/8/9/0xA/0xB, marker(2) again and
	// params[0x10] = 1. Decrease tail.
	static void State_55CEC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		const uint32_t wordC = ParamWord(node, 0xc);
		SetParamWord(node, 0x10, 0);
		if (wordC == 0 || wordC == 1 || wordC == 8 || wordC == 9 ||
		    wordC == 0xa || wordC == 0xb)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0x10, 1);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x56DA00 (method id 0x59D, thread Handler_55CB50),
	//  0x56DA00-0x56DAB8 jmp @0x48CD50 (objdump + REA).
	//  Purpose: send -11 (null) to the params[0x24] node;
	//  when the thread has no saved callstack, dispatch
	//  on params[0xC]: 0 -> Handler_56A170; 1 -> marker
	//  3 on this node, params[0x14] = 1, Handler_56A170;
	//  8 -> Handler_563B10; 9/0xA -> Handler_56BE20;
	//  0xB -> Handler_56C0A0; other values store nothing.
	//  Stored via @0x48CE10 (Handler_55CB50, 0, target,
	//  node, GlobalScriptsArray[43]). Decrease tail.
	static void State_56DA00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x24), -11, nullptr);
		if (!thread->HasSavedCallStack())
		{
			void (*target)(ScriptThread*) = nullptr;
			switch (ParamWord(node, 0xc))
			{
			case 0:
				target = &Handler_56A170;
				break;
			case 1:
				if (node)
					node->_86B4B0(3);
				SetParamWord(node, 0x14, 1);
				target = &Handler_56A170;
				break;
			case 8:
				target = &Handler_563B10;
				break;
			case 9:
			case 0xa:
				target = &Handler_56BE20;
				break;
			case 0xb:
				target = &Handler_56C0A0;
				break;
			default:
				break;
			}
			if (target)
				thread->StoreMethodInformation(&Handler_55CB50, 0, target, node, (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x570260 (method id 0x59D, thread Handler_563400),
	// 0x570260-0x570318 jmp 0x48CD50 (objdump). Purpose:
	// send -11 (null) to the params[0x24] node (saved
	// callstack -> Decrease); switch on params[0xC]:
	// 0/1 -> StoreMethodInformation via 0x48CDF0
	// (Handler_563400, -1, Handler_56A170, node,
	// GlobalScriptsArray[43]) (case 1 first marker 3 on
	// this node, params[0x14] = 1); 8 -> Handler_563B10;
	// 9/10 -> Handler_56BE20; 11 -> Handler_56C0A0; other
	// values store nothing. Decrease tail (jmp).
	static void State_570260(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x24), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		switch (ParamWord(node, 0xc))
		{
		case 0:
			thread->StoreMethodInformation(&Handler_563400, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 1:
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, 1);
			thread->StoreMethodInformation(&Handler_563400, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 8:
			thread->StoreMethodInformation(&Handler_563400, -1, &Handler_563B10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 9:
		case 10:
			thread->StoreMethodInformation(&Handler_563400, -1, &Handler_56BE20,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 11:
			thread->StoreMethodInformation(&Handler_563400, -1, &Handler_56C0A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		default:
			break;
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x570320 (method id 0x59D, thread Handler_563B10),
	// 0x570320-0x5703DB jmp 0x48CD50 (objdump). Purpose:
	// marker 0x7E on the params[0x24] node, its
	// params[0x35C] = 0; switch on params[0xC] (same
	// targets as State_570260): 0/1 -> StoreMethodInformation
	// via 0x48CDF0 (Handler_563B10, -1, Handler_56A170,
	// node, GlobalScriptsArray[43]) (case 1 first marker 3
	// on this node, params[0x14] = 1); 8 -> Handler_563B10;
	// 9/10 -> Handler_56BE20; 11 -> Handler_56C0A0; other
	// values store nothing. Decrease tail (jmp).
	static void State_570320(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x7e);
		SetParamWord(ParamNode(node, 0x24), 0x35c, 0);
		switch (ParamWord(node, 0xc))
		{
		case 0:
			thread->StoreMethodInformation(&Handler_563B10, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 1:
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, 1);
			thread->StoreMethodInformation(&Handler_563B10, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 8:
			thread->StoreMethodInformation(&Handler_563B10, -1, &Handler_563B10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 9:
		case 10:
			thread->StoreMethodInformation(&Handler_563B10, -1, &Handler_56BE20,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 11:
			thread->StoreMethodInformation(&Handler_563B10, -1, &Handler_56C0A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		default:
			break;
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x570500 (method id 0x59D, thread Handler_56BE20),
	//  0x570500-0x5705A1 jmp @0x48CD50 (objdump + REA).
	//  Purpose: dispatch on params[0xC]: 0 ->
	//  Handler_56A170; 1 -> marker 3 on this node,
	//  params[0x14] = 1, Handler_56A170; 8 ->
	//  Handler_563B10; 9/0xA -> Handler_56BE20; 0xB ->
	//  Handler_56C0A0; other values store nothing.
	//  Stored via @0x48CDF0 (Handler_56BE20, -1, target,
	//  node, GlobalScriptsArray[43]). Decrease tail.
	static void State_570500(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		void (*target)(ScriptThread*) = nullptr;
		switch (ParamWord(node, 0xc))
		{
		case 0:
			target = &Handler_56A170;
			break;
		case 1:
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, 1);
			target = &Handler_56A170;
			break;
		case 8:
			target = &Handler_563B10;
			break;
		case 9:
		case 0xa:
			target = &Handler_56BE20;
			break;
		case 0xb:
			target = &Handler_56C0A0;
			break;
		default:
			break;
		}
		if (target)
			thread->StoreMethodInformation(&Handler_56BE20, -1, target, node, (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x56D860 (method id 0x59D, thread Handler_56C0A0),
	//  0x56D860-0x56D909 jmp @0x48CD50 (objdump + REA).
	//  Purpose: marker 5 on the Common node, its
	//  params[0x54] = 0; dispatch on params[0xC]:
	//  0 -> Handler_56A170; 1 -> marker 3 on this node,
	//  params[0x14] = 1, Handler_56A170; 8 -> Handler_563B10;
	//  9 -> Handler_56BE20; 0xB -> Handler_56C0A0; other
	//  values store nothing. Stored via @0x48CDF0
	//  (Handler_56C0A0, -1, target, node,
	//  GlobalScriptsArray[43]). Decrease tail.
	static void State_56D860(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(5);
		SetParamWord(CommonScriptNode, 0x54, 0);
		void (*target)(ScriptThread*) = nullptr;
		switch (ParamWord(node, 0xc))
		{
		case 0:
			target = &Handler_56A170;
			break;
		case 1:
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, 1);
			target = &Handler_56A170;
			break;
		case 8:
			target = &Handler_563B10;
			break;
		case 9:
			target = &Handler_56BE20;
			break;
		case 0xb:
			target = &Handler_56C0A0;
			break;
		default:
			break;
		}
		if (target)
			thread->StoreMethodInformation(&Handler_56C0A0, -1, target, node, (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x570000 (method id 0x59D, thread Handler_56A170),
	// 0x570000-0x570103 jmp 0x48CD50 (objdump). Purpose:
	// when the params[0x40] node's params[0x24] word is
	// set, TriggerGlobalScript(0x337, null) on that node
	// (saved bail -> Decrease); MotionLayer::
	// SetUpdateAbsolute(false) (@0x5230B0) on the
	// params[0x40] node (dynamic_cast guard); marker 0x1A
	// on it, its params[0xA8] = 0; marker 0x19 on it, its
	// params[0xA4] = 0; switch on params[0xC] (same
	// targets as State_570260): 0/1 -> StoreMethodInformation
	// via 0x48CDF0 (Handler_56A170, -1, Handler_56A170,
	// node, GlobalScriptsArray[43]) (case 1 first marker 3
	// on this node, params[0x14] = 1); 8 -> Handler_563B10;
	// 9/10 -> Handler_56BE20; 11 -> Handler_56C0A0; other
	// values store nothing. Decrease tail (jmp).
	static void State_570000(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const node40 = ParamNode(node, 0x40);
		if (node40)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(node40))
				motion->SetUpdateAbsolute(false);
		}
		if (node40)
			node40->_86B4B0(0x1a);
		SetParamWord(node40, 0xa8, 0);
		if (node40)
			node40->_86B4B0(0x19);
		SetParamWord(node40, 0xa4, 0);
		switch (ParamWord(node, 0xc))
		{
		case 0:
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 1:
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, 1);
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 8:
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_563B10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 9:
		case 10:
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_56BE20,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		case 11:
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_56C0A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
			break;
		default:
			break;
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x563AD0 (method id 0x59E, thread Handler_563400),
	// 0x563AD0-0x563B07 jmp 0x48CD50 (objdump). Purpose:
	// send -11 (null) to the params[0x24] node; when the
	// thread has no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (&Handler_563400,
	// -1, nullptr [pushed 0], node, nullptr [pushed 0]).
	// Decrease tail (jmp).
	static void State_563AD0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x24), -11, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_563400, -1, nullptr,
			                               node,
			                               nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x563DD0 (method id 0x59E, thread Handler_563B10),
	// 0x563DD0-0x563E0E jmp 0x48CD50 (objdump). Purpose:
	// marker 0x7E on the params[0x24] node, its
	// params[0x35C] = 0; StoreMethodInformation via
	// 0x48CDF0 (&Handler_563B10, -1, nullptr [pushed 0],
	// node, nullptr [pushed 0]). Decrease tail (jmp).
	static void State_563DD0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x7e);
		SetParamWord(ParamNode(node, 0x24), 0x35c, 0);
		thread->StoreMethodInformation(&Handler_563B10, -1, nullptr,
		                               node,
		                               nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56C040 (method id 0x59E, thread Handler_56BE20),
	// 0x56C040-0x56C063 jmp Decrease tail (objdump). Purpose:
	// StoreMethodInformation via 0x48CDF0 (Handler_56BE20,
	// -1, nullptr, node, nullptr); the native pushes are
	// (0, node, 0, Handler_56BE20), i.e. null target handler
	// and null script. Decrease tail.
	static void State_56C040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_56BE20, -1, nullptr,
			                               node, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56D910 (method id 0x59E, thread Handler_56C0A0),
	// 0x56D910-0x56D94B jmp 0x48CD50 (objdump). Purpose:
	// marker 5 on the Common node, its params[0x54] = 0;
	// StoreMethodInformation via 0x48CDF0 (&Handler_56C0A0,
	// -1, nullptr [pushed 0], node, nullptr [pushed 0]).
	// Decrease tail (jmp).
	static void State_56D910(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(5);
		SetParamWord(CommonScriptNode, 0x54, 0);
		thread->StoreMethodInformation(&Handler_56C0A0, -1, nullptr,
		                               node,
		                               nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56A4F0 (method id 0x59E, thread Handler_56A170),
	// 0x56A4F0-0x56A662 ret (objdump; REA pseudocode).
	// Purpose: when params[0x40] == Common params[0x84]
	// and the params[0x40] node's params[0x48] node's
	// +0x8C speed float > 0.5 ([0x9B37C8], comiss/jbe),
	// SetSpeedMultiplier (@0x5010A0) 0.95f on it. When
	// params[0x84] is set: _86A250(0x46, {that node's
	// word, 3}) on the params[0x40] node's params[0x50]
	// node (saved bail); TriggerGlobalScript(0x2EF, null)
	// on the node word returned by prop 0xF5
	// (GetScriptEntityPropertyValue @0x86A6A0) of the
	// params[0x84] node's params[0x40] node (saved bail);
	// marker 0x1B on this node, params[0x84] = 0. When the
	// params[0x40] node's params[0x14] == 7: send -7 {0}
	// to the params[0x2C] node (saved bail). When its
	// params[0x24] word is set: TriggerGlobalScript(0x337,
	// null) on that node (saved bail). MotionLayer::
	// SetUpdateAbsolute(false) (@0x5230B0) on the parent
	// (dynamic_cast guard); marker 0x27 on the
	// params[0x24] node, its params[0x138] = 0; marker 1
	// on it, its params[0x28] = 0; StoreMethodInformation
	// via 0x48CDF0 (Handler_56A170, -1, nullptr [pushed
	// 0], node, nullptr [pushed 0]). Decrease tail
	// (call + ret).
	static void State_56A4F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const anim48 = ParamNode(ParamNode(node, 0x40), 0x48);
			float speed = 0.0f;
			if (anim48)
				speed = *reinterpret_cast<const float*>(reinterpret_cast<const char*>(anim48) + 0x8c);
			if (speed > 0.5f)
				SetSpeedMultiplier_5010A0(anim48, 0.95f);
		}
		if (ParamWord(node, 0x84) != 0)
		{
			Node* const node50 = ParamNode(ParamNode(node, 0x40), 0x50);
			{
				uint32_t buf[2] = { (uint32_t)(uintptr_t)node50, 3 };
				if (node50)
					node50->_86A250(0x46, buf);
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t f5Word = 0;
			if (Node* const node84_40 = ParamNode(ParamNode(node, 0x84), 0x40))
				node84_40->GetScriptEntityPropertyValue(0xf5, (uint8_t*)&f5Word);
			if (Node* const f5Node = (Node*)(uintptr_t)f5Word)
				f5Node->TriggerGlobalScript(0x2ef, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->_86B4B0(0x1b);
			SetParamWord(node, 0x84, 0);
		}
		if (ParamWord(ParamNode(node, 0x40), 0x14) == 7)
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(node, 0x2c), -7, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (parent)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				motion->SetUpdateAbsolute(false);
		}
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x27);
		SetParamWord(ParamNode(node, 0x24), 0x138, 0);
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(1);
		SetParamWord(ParamNode(node, 0x24), 0x28, 0);
		thread->StoreMethodInformation(&Handler_56A170, -1, nullptr,
		                               node,
		                               nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55FB90 (method id 0x5AA, thread Handler_5685F0),
	// 0x55FB90-0x55FBA6 ret (objdump). Purpose:
	// TriggerGlobalScript(0x645, null) on this node.
	// Decrease tail (jmp).
	static void State_55FB90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x645, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x562360 (method id 0x5AA, thread Handler_569D80),
	// 0x562360-0x56237B jmp Decrease tail (objdump). Purpose:
	// TriggerGlobalScript(0x645, null) (@0x86A340) on this
	// node. Decrease tail.
	static void State_562360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x645, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55E860 (method id 0x5AD, thread Handler_567270),
	// 0x55E860-0x55E883 jmp Decrease tail (objdump). Purpose:
	// send -9 (null) (@0x869E60) to the params[0x40] node's
	// params[0x28] node. Decrease tail.
	static void State_55E860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(node, 0x40), 0x28), -9, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55F630 (method id 0x5AD, thread Handler_55F040),
	// 0x55F630-0x55F66A jmp 0x48CD50 (objdump). Purpose:
	// marker 0x78 on the params[0x24] node, its
	// params[0x33C] = 0; send -9 (null) to the params[0x40]
	// node's params[0x28] node. Decrease tail (jmp).
	static void State_55F630(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x78);
		SetParamWord(ParamNode(node, 0x24), 0x33c, 0);
		SendScript(ParamNode(ParamNode(node, 0x40), 0x28), -9, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5659E0 (method id 0x5AE, thread Handler_56BE20),
	// 0x5659E0-0x565C87 ret (objdump + REA pseudocode).
	// Purpose: when the params[0x24] node's params[0x38]
	// node word is set and bit 4 of its user type
	// (@0x48F390 = Node::GetUserType, receiver verified in
	// objdump -- NOT SetSleepTime) is set, and the parent
	// params+0x4C float (velocity z) is > 0: marker 0x17
	// on the parent, its params[0x94] = that node's parent
	// word; marker 0x18 on the parent, its
	// params+0x98/A0 = the params[0x24] node's
	// params+0x3C/40/44 floats; ConvertDirectionToWorldSpace
	// (@0x88C9C0, input {0,0,1}, receiver = the
	// params[0x94] node) into slots 0-2; saved bail;
	// ConvertDirectionFromWorldSpace (@0x88CA20, input =
	// slots 0-2, receiver = the params[0x40] node) into
	// slots 3-5; saved bail; slot5 < 0 sends -36 {5, 0xC}
	// to the parent. Finally, when params[0x3C] is set,
	// send -48 (null) to the params[0x3C] node. Decrease
	// tail (call + ret). Null/registered guards are
	// port-side (native dereferences the words unchecked).
	static void State_5659E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		Node* const target38 = ParamNode(ParamNode(node, 0x24), 0x38);
		const bool userBit = target38 && (((uint32_t)target38->GetUserType() >> 4) & 1u) != 0;
		if (target38 && userBit)
		{
			if (paramFloat(parent, 0x4c) > 0.0f)
			{
				if (parent)
					parent->_86B4B0(0x17);
				SetParamWord(parent, 0x94, (uint32_t)(uintptr_t)(target38 ? target38->m_Parent : nullptr));
				if (parent)
					parent->_86B4B0(0x18);
				Node* const target24 = ParamNode(node, 0x24);
				setParamFloat(parent, 0x98, paramFloat(target24, 0x3c));
				setParamFloat(parent, 0x9c, paramFloat(target24, 0x40));
				setParamFloat(parent, 0xa0, paramFloat(target24, 0x44));
				{
					float conv[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
					if (Node* const recv94 = ParamNode(parent, 0x94))
						recv94->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(conv));
					slotF(0) = conv[0];
					slotF(1) = conv[1];
					slotF(2) = conv[2];
				}
				if (bailDecrease())
					return;
				{
					float conv[6] = { 0.0f, 0.0f, 0.0f, slotF(0), slotF(1), slotF(2) };
					if (Node* const recv40 = ParamNode(node, 0x40))
						recv40->ConvertDirectionFromWorldSpace(reinterpret_cast<int*>(conv));
					slotF(3) = conv[0];
					slotF(4) = conv[1];
					slotF(5) = conv[2];
				}
				if (bailDecrease())
					return;
				if (slotF(5) < 0.0f)
				{
					uint32_t buf[2] = { 5, 0xc };
					SendScript(parent, -36, buf);
					if (bailDecrease())
						return;
				}
			}
		}
		if (ParamWord(node, 0x3c) != 0)
			SendScript(ParamNode(node, 0x3c), -48, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x565210 (method id 0x5AE, thread Handler_56B620),
	// 0x565210-0x565295 ret (objdump). Purpose: when
	// params[0x28] is set, send -10 {5.0f, 0} to that node;
	// when the thread has no saved callstack, send -11
	// {its params+0x10..1C words, 0} to it. Decrease tail.
	static void State_565210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			const float five = 5.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 0 };
			SendScript(target28, -10, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf2[5] = {
					ParamWord(target28, 0x10),
					ParamWord(target28, 0x14),
					ParamWord(target28, 0x18),
					ParamWord(target28, 0x1c),
					0,
				};
				SendScript(target28, -11, buf2);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5624D0 (method id 0x5AE, thread Handler_56A170),
	// 0x5624D0-0x56288F ret (objdump + REA pseudocode).
	// Purpose: speed gate (0.95f on the params[0x40] node's
	// params[0x48] node via SetSpeedMultiplier_5010A0 when
	// params[0x40] == Common params[0x84]). When
	// params[0x34] is set: slot 11 flag = 1; when the
	// params[0x24] node's params[0x38] word is set and
	// that node HasPropertyId Cache params[0xCC]
	// (@0x86A130): poll prop 0 (@0x869E80) on it -- zero
	// clears the flag and sends -91 (null) to the
	// params[0x3C] node (when set, saved bail), one
	// clears the flag and sends -76 (null) likewise;
	// a still-set flag with params[0x3C] set sends -48.
	// Velocity section: when the params[0x38] word is
	// set, its GetUserType (@0x48F390) bit 4 is set and
	// the parent params+0x4C float > 0: marker 0x17 on
	// the parent, its params[0x94] = the node's parent
	// word; marker 0x18, its params+0x98/A0 = the
	// params[0x24] node's params+0x3C floats;
	// ConvertDirectionToWorldSpace (@0x88C9C0, input
	// {0,0,1}, receiver = params[0x94] node) into slots
	// 12-14; saved bail; ConvertDirectionFromWorldSpace
	// (@0x88CA20, input slots 12-14, receiver = the
	// params[0x40] node) into slots 15-17; saved bail;
	// slot17 z < 0 sends -36 {5, 0xC} to the parent.
	// Decrease tail (call + ret). Null/registered guards
	// are port-side.
	static void State_5624D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(node, 0x34) != 0)
		{
			thread->CurrentLocalSlot(11) = 1;
			Node* const target38 = ParamNode(ParamNode(node, 0x24), 0x38);
			if (target38)
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
				target38->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					if (pollWord(target38, 0) == 0)
					{
						thread->CurrentLocalSlot(11) = 0;
						if (ParamWord(node, 0x3c) != 0)
						{
							SendScript(ParamNode(node, 0x3c), -91, nullptr);
							if (bailDecrease())
								return;
						}
					}
					if (pollWord(target38, 0) == 1)
					{
						thread->CurrentLocalSlot(11) = 0;
						if (ParamWord(node, 0x3c) != 0)
						{
							SendScript(ParamNode(node, 0x3c), -76, nullptr);
							if (bailDecrease())
								return;
						}
					}
				}
			}
			if (thread->CurrentLocalSlot(11) != 0 && ParamWord(node, 0x3c) != 0)
			{
				SendScript(ParamNode(node, 0x3c), -48, nullptr);
				if (bailDecrease())
					return;
			}
		}
		Node* const target38v = ParamNode(ParamNode(node, 0x24), 0x38);
		if (!target38v)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if ((((uint32_t)target38v->GetUserType() >> 4) & 1u) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (!(paramFloat(parent, 0x4c) > 0.0f))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent)
			parent->_86B4B0(0x17);
		SetParamWord(parent, 0x94, (uint32_t)(uintptr_t)(target38v ? target38v->m_Parent : nullptr));
		if (parent)
			parent->_86B4B0(0x18);
		{
			Node* const target24 = ParamNode(node, 0x24);
			setParamFloat(parent, 0x98, paramFloat(target24, 0x3c));
			setParamFloat(parent, 0x9c, paramFloat(target24, 0x40));
			setParamFloat(parent, 0xa0, paramFloat(target24, 0x44));
		}
		{
			float conv[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
			if (Node* const recv94 = ParamNode(parent, 0x94))
				recv94->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(conv));
			slotF(12) = conv[0];
			slotF(13) = conv[1];
			slotF(14) = conv[2];
		}
		if (bailDecrease())
			return;
		{
			float conv[6] = { 0.0f, 0.0f, 0.0f, slotF(12), slotF(13), slotF(14) };
			if (Node* const recv40 = ParamNode(node, 0x40))
				recv40->ConvertDirectionFromWorldSpace(reinterpret_cast<int*>(conv));
			slotF(15) = conv[0];
			slotF(16) = conv[1];
			slotF(17) = conv[2];
		}
		if (bailDecrease())
			return;
		if (slotF(17) < 0.0f)
		{
			uint32_t buf[2] = { 5, 0xc };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5652A0 (method id 0x5AF, thread Handler_56B620),
	// 0x5652A0-0x56535C ret (objdump). Purpose: extended
	// State_565210 chain: after the -10 send, when no saved
	// callstack send -11 {params+0x10..1C, 0} to the
	// params[0x28] node; when still no saved callstack,
	// params[0x44] set -> send -59 (null) to the parent
	// node, else TriggerGlobalScript(0x649) on this node.
	// Decrease tail on the send-59 path and the trigger
	// path (saved-callstack exits decrease directly).
	static void State_5652A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x28) != 0)
		{
			Node* const target28 = ParamNode(node, 0x28);
			const float five = 5.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 0 };
			SendScript(target28, -10, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf2[5] = {
				ParamWord(target28, 0x10),
				ParamWord(target28, 0x14),
				ParamWord(target28, 0x18),
				ParamWord(target28, 0x1c),
				0,
			};
			SendScript(target28, -11, buf2);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x44) != 0)
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(parent, -59, nullptr);
		}
		else if (node)
		{
			node->TriggerGlobalScript(0x649, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5658A0 (method id 0x5AF, thread
	// Handler_565360), 0x5658A0-0x5659B6 jmp 0x48CD50
	// (objdump; the je at 0x5658DD reaches the second
	// block past the first Decrease jmp; slot base
	// via [[thread+8]+4] + [0xA3B760]).
	// Purpose: marker(5) on the parent, parent
	// params[0x24] = 9. When this node's params[0x44]
	// is set, send -59 (null) to the parent. Else:
	// copy the params[0x24] node's params+0x108/
	// 0x10C/0x110 words into thread locals 0/1/2
	// (local 1 then overwritten with 0.0f; the native
	// x*x+z*z sum and the 200.0f load at [0x9BE944]
	// are dead before the call) and
	// TriggerGlobalScript(0x649, null) on this node.
	// Decrease tail on both paths.
	static void State_5658A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 9);
		if (ParamWord(node, 0x44) != 0)
		{
			SendScript(parent, -59, nullptr);
		}
		else
		{
			Node* const target24 = ParamNode(node, 0x24);
			thread->CurrentLocalSlot(0) = (int)ParamWord(target24, 0x108);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(2) = (int)ParamWord(target24, 0x110);
			if (node)
				node->TriggerGlobalScript(0x649, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55FB50 (method id 0x5B0, thread Handler_5685F0),
	// 0x55FB50-0x55FB87 jmp Decrease tail (objdump). Purpose:
	// marker 5 (@0x86B4B0) on the parent, its params[0x24] =
	// 8; TriggerGlobalScript(0x5B6, null) (@0x86A340) on
	// this node. Decrease tail.
	static void State_55FB50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 8);
		if (node)
			node->TriggerGlobalScript(0x5b6, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x562380 (method id 0x5B0, thread
	// Handler_569D80), 0x562380-0x5623E0 jmp 0x48CD50
	// ending at the next function 0x5623E0 (objdump).
	// Purpose: speed gate (params[0x40] == Common
	// params[0x84] -> 0.95f on the params[0x40]
	// node's params[0x48] node); marker(5) on the
	// parent, parent params[0x24] = 8, then
	// TriggerGlobalScript(0x5B6, null) on this node.
	// Decrease tail.
	static void State_562380(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 8);
		if (node)
			node->TriggerGlobalScript(0x5b6, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56D950 (method id 0x5B0, thread Handler_56C0A0),
	// 0x56D950-0x56D993 jmp 0x48CD50 (objdump). Purpose:
	// marker 5 on the Common node, its params[0x54] = 0;
	// StoreMethodInformation via 0x48CDF0 (&Handler_56C0A0,
	// -1, &Handler_56BE20, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_56D950(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(5);
		SetParamWord(CommonScriptNode, 0x54, 0);
		thread->StoreMethodInformation(&Handler_56C0A0, -1, &Handler_56BE20,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55E600 (method id 0x5B1, thread Handler_567270),
	// 0x55E600-0x55E85B jmp @0x48CD50 (objdump + REA pseudocode).
	// Purpose: marker 0x13 on the parent node and its
	// params[0x84] = 1; the parent params+0x78/7C/80 float
	// block is halved (marker 0x12 on the parent; factor
	// [0x9B37C8] = 0.5f); when the halved squared length
	// is < 0.05f ([0x9B3BE8]) the block is zeroed (marker
	// 0x12 again). Decrease tail (jmp @0x48CD50).
	// Null guards are port-side (native dereferences the
	// parent and its params unchecked).
	static void State_55E600(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		if (parent)
			parent->_86B4B0(0x13);
		SetParamWord(parent, 0x84, 1);
		float vx = paramFloat(parent, 0x78) * 0.5f;
		float vy = paramFloat(parent, 0x7c) * 0.5f;
		float vz = paramFloat(parent, 0x80) * 0.5f;
		if (parent)
			parent->_86B4B0(0x12);
		setParamFloat(parent, 0x78, vx);
		setParamFloat(parent, 0x7c, vy);
		setParamFloat(parent, 0x80, vz);
		vx = paramFloat(parent, 0x78);
		vy = paramFloat(parent, 0x7c);
		vz = paramFloat(parent, 0x80);
		if (vx * vx + vy * vy + vz * vz < 0.05f)
		{
			if (parent)
				parent->_86B4B0(0x12);
			setParamFloat(parent, 0x78, 0.0f);
			setParamFloat(parent, 0x7c, 0.0f);
			setParamFloat(parent, 0x80, 0.0f);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55FC80 (method id 0x5B1, thread Handler_568960),
	// 0x55FC80-0x561367 ret (objdump + REA pseudocode).
	// Purpose: direction selection + parent velocity
	// shaping. When params[0x40] == Common params[0x84]:
	// SetSpeedMultiplier_5010A0 0.95f on the params[0x40]
	// node's params[0x48] node and slots 0-2 = parent
	// params+0x54 vec. Else by parent mode words: B8==0
	// normalizes parent params+0x44 vec into slots 0-2;
	// B8 set with BC==0 diffs parent params+0xC0 vec
	// against the params[0x40] node's world pos
	// (@0x88CA80), normalizes, ConvertDirectionFromWorld
	// Space (@0x88CA20 on the params[0x40] node) into
	// slots 0-2, saved bail, slots*4.0 stored to parent
	// params+0x44 (marker 0xB); BC set diffs the BC
	// node's world pos against the params[0x40] node's
	// likewise. Shared tail: marker 0x13 on the parent,
	// its params[0x84] = 1; when parent44.x == 0 and
	// parent44.z == 3.0f: slot 3 = params[0x38] node's
	// params+0xB4 (or params[0x3C] node's params+0x248
	// when params[0x38] is 0), bias = word==5 ? 0.083125f
	// : 0.3325f, parent78 = parent78*0.75 + {0,0,bias}
	// (marker 0x12). Else when parent44.z <= 7.0f:
	// slot length bands scale slots (params[0x40] node's
	// params+0x14 == 7 gate; speeds 0.95/0.8/0.65 via
	// SetSpeedMultiplier_5010A0, slot scales 1.35/1.7),
	// then parent78 = slots * (5 or 6 by |parent44.x|)
	// * 0.25 + parent78*0.75 (marker 0x12). Else
	// parent78 = parent78*0.75 + {0,0,2.25} (marker
	// 0x12). Decrease tail (call + ret). Modelling
	// deviations: the native stack-buffer aliasing of
	// the diff/slot vectors is modelled with locals;
	// slot3 compares the raw param word to integer 5
	// (native compares float bits).
	static void State_55FC80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto normalize3 = [&](float& x, float& y, float& z) {
			const float len2 = x * x + y * y + z * z;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				x *= inv;
				y *= inv;
				z *= inv;
			}
		};
		auto worldPosOf = [&](Node* n) -> Vector4f {
			Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
			if (n)
				n->GetWorldPos(vec);
			return vec;
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
			slotF(0) = paramFloat(parent, 0x54);
			slotF(1) = paramFloat(parent, 0x58);
			slotF(2) = paramFloat(parent, 0x5c);
		}
		else if (ParamWord(parent, 0xb8) == 0)
		{
			float x = paramFloat(parent, 0x44);
			float y = paramFloat(parent, 0x48);
			float z = paramFloat(parent, 0x4c);
			normalize3(x, y, z);
			slotF(0) = x;
			slotF(1) = y;
			slotF(2) = z;
		}
		else
		{
			float dx;
			float dy;
			float dz;
			if (ParamWord(parent, 0xbc) == 0)
			{
				const Vector4f wpos = worldPosOf(ParamNode(node, 0x40));
				const float* wp = reinterpret_cast<const float*>(&wpos);
				dx = paramFloat(parent, 0xc0) - wp[0];
				dy = paramFloat(parent, 0xc4) - wp[1];
				dz = paramFloat(parent, 0xc8) - wp[2];
			}
			else
			{
				const Vector4f wposBC = worldPosOf(ParamNode(parent, 0xbc));
				const Vector4f wpos40 = worldPosOf(ParamNode(node, 0x40));
				const float* pb = reinterpret_cast<const float*>(&wposBC);
				const float* p4 = reinterpret_cast<const float*>(&wpos40);
				dx = pb[0] - p4[0];
				dy = pb[1] - p4[1];
				dz = pb[2] - p4[2];
			}
			normalize3(dx, dy, dz);
			{
				float conv[6] = { 0.0f, 0.0f, 0.0f, dx, dy, dz };
				if (Node* const recv40 = ParamNode(node, 0x40))
					recv40->ConvertDirectionFromWorldSpace(reinterpret_cast<int*>(conv));
				slotF(0) = conv[0];
				slotF(1) = conv[1];
				slotF(2) = conv[2];
			}
			if (bailDecrease())
				return;
			if (parent)
				parent->_86B4B0(0xb);
			setParamFloat(parent, 0x44, slotF(0) * 4.0f);
			setParamFloat(parent, 0x48, slotF(1) * 4.0f);
			setParamFloat(parent, 0x4c, slotF(2) * 4.0f);
		}
		// Shared tail.
		if (parent)
			parent->_86B4B0(0x13);
		SetParamWord(parent, 0x84, 1);
		const float v44x = paramFloat(parent, 0x44);
		const float v44z = paramFloat(parent, 0x4c);
		float out78x;
		float out78y;
		float out78z;
		if (v44x == 0.0f && v44z == 3.0f)
		{
			uint32_t biasWord;
			if (ParamWord(node, 0x38) != 0)
				biasWord = ParamWord(ParamNode(node, 0x38), 0xb4);
			else
				biasWord = ParamWord(ParamNode(node, 0x3c), 0x248);
			thread->CurrentLocalSlot(3) = (int)biasWord;
			const float bias = (biasWord == 5) ? 0.083125f : 0.3325f;
			out78x = paramFloat(parent, 0x78) * 0.75f + 0.0f;
			out78y = paramFloat(parent, 0x7c) * 0.75f + 0.0f;
			out78z = bias + paramFloat(parent, 0x80) * 0.75f;
		}
		else if (!(v44z > 7.0f))
		{
			if (ParamWord(ParamNode(node, 0x40), 0x14) == 7)
			{
				const float sx = slotF(0);
				const float sy = slotF(1);
				const float sz = slotF(2);
				const float len = sqrtf(sx * sx + sy * sy + sz * sz);
				slotF(4) = len;
				Node* const speedNode = ParamNode(ParamNode(node, 0x40), 0x48);
				if (len < 0.5f)
				{
					SetSpeedMultiplier_5010A0(speedNode, 0.65f);
					slotF(0) = sx * 1.7f;
					slotF(1) = sy * 1.7f;
					slotF(2) = sz * 1.7f;
				}
				else if (len < 0.75f)
				{
					SetSpeedMultiplier_5010A0(speedNode, 0.8f);
					slotF(0) = sx * 1.35f;
					slotF(1) = sy * 1.35f;
					slotF(2) = sz * 1.35f;
				}
				else
				{
					SetSpeedMultiplier_5010A0(speedNode, 0.95f);
				}
			}
			const float factor = (fabsf(v44x) <= 0.0f) ? 6.0f : 5.0f;
			out78x = slotF(0) * factor * 0.25f + paramFloat(parent, 0x78) * 0.75f;
			out78y = slotF(1) * factor * 0.25f + paramFloat(parent, 0x7c) * 0.75f;
			out78z = slotF(2) * factor * 0.25f + paramFloat(parent, 0x80) * 0.75f;
		}
		else
		{
			out78x = paramFloat(parent, 0x78) * 0.75f + 0.0f;
			out78y = paramFloat(parent, 0x7c) * 0.75f + 0.0f;
			out78z = paramFloat(parent, 0x80) * 0.75f + 2.25f;
		}
		if (parent)
			parent->_86B4B0(0x12);
		setParamFloat(parent, 0x78, out78x);
		setParamFloat(parent, 0x7c, out78y);
		setParamFloat(parent, 0x80, out78z);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x561C60 (method id 0x5B1, thread Handler_561370),
	// 0x561C60-0x561E44 jmp 0x48CD50 (objdump; REA
	// pseudocode). Purpose: marker 0x13 on the parent
	// node, its params[0x84] = 1; read the parent
	// params floats at +0x78/+0x7C/+0x80, marker 0x12 on
	// the parent, and store back x*0.75 ([0x9B397C]) + 0,
	// y*0.75 + 0, z*0.75 + 0.3325 ([0x9BF634]). Decrease
	// tail (jmp).
	static void State_561C60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
			parent->_86B4B0(0x13);
		SetParamWord(parent, 0x84, 1);
		auto paramFloat = [](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamFloat = [](Node* n, const int off, const float value) {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			SetParamWord(n, off, bits);
		};
		const float fx = paramFloat(parent, 0x78);
		const float fy = paramFloat(parent, 0x7c);
		const float fz = paramFloat(parent, 0x80);
		if (parent)
			parent->_86B4B0(0x12);
		setParamFloat(parent, 0x78, fx * 0.75f + 0.0f);
		setParamFloat(parent, 0x7c, fy * 0.75f + 0.0f);
		setParamFloat(parent, 0x80, fz * 0.75f + 0.3325f);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x563E20 (method id 0x5B1, thread Handler_563B10),
	// 0x563E20-0x5650EF ret (objdump only; no REA procedure
	// contains this address). Purpose: twin of
	// State_55FC80 (Handler_568960) with these deviations
	// verified against its disassembly: no
	// SetSpeedMultiplier speed gate in the
	// params[0x40]==Common84 branch (slots 0-2 still take
	// the parent params+0x54 vec), no slot-3/bias-choice
	// section in the shared tail (bias is always
	// 0.3325f), and no length-band speed/scale section
	// (the parent44.z <= 7.0f branch goes straight to the
	// |parent44.x| 5/6 blend). Direction selection (B8/BC
	// branches), ConvertDirectionFromWorldSpace
	// (@0x88CA20) conversions, *4.0 parent44 stores
	// (marker 0xB), shared-tail markers and stores, and
	// the call+ret Decrease tail otherwise match
	// State_55FC80. Null/registered guards are port-side.
	static void State_563E20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto normalize3 = [&](float& x, float& y, float& z) {
			const float len2 = x * x + y * y + z * z;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				x *= inv;
				y *= inv;
				z *= inv;
			}
		};
		auto worldPosOf = [&](Node* n) -> Vector4f {
			Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
			if (n)
				n->GetWorldPos(vec);
			return vec;
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
		{
			slotF(0) = paramFloat(parent, 0x54);
			slotF(1) = paramFloat(parent, 0x58);
			slotF(2) = paramFloat(parent, 0x5c);
		}
		else if (ParamWord(parent, 0xb8) == 0)
		{
			float x = paramFloat(parent, 0x44);
			float y = paramFloat(parent, 0x48);
			float z = paramFloat(parent, 0x4c);
			normalize3(x, y, z);
			slotF(0) = x;
			slotF(1) = y;
			slotF(2) = z;
		}
		else
		{
			float dx;
			float dy;
			float dz;
			if (ParamWord(parent, 0xbc) == 0)
			{
				const Vector4f wpos = worldPosOf(ParamNode(node, 0x40));
				const float* wp = reinterpret_cast<const float*>(&wpos);
				dx = paramFloat(parent, 0xc0) - wp[0];
				dy = paramFloat(parent, 0xc4) - wp[1];
				dz = paramFloat(parent, 0xc8) - wp[2];
			}
			else
			{
				const Vector4f wposBC = worldPosOf(ParamNode(parent, 0xbc));
				const Vector4f wpos40 = worldPosOf(ParamNode(node, 0x40));
				const float* pb = reinterpret_cast<const float*>(&wposBC);
				const float* p4 = reinterpret_cast<const float*>(&wpos40);
				dx = pb[0] - p4[0];
				dy = pb[1] - p4[1];
				dz = pb[2] - p4[2];
			}
			normalize3(dx, dy, dz);
			{
				float conv[6] = { 0.0f, 0.0f, 0.0f, dx, dy, dz };
				if (Node* const recv40 = ParamNode(node, 0x40))
					recv40->ConvertDirectionFromWorldSpace(reinterpret_cast<int*>(conv));
				slotF(0) = conv[0];
				slotF(1) = conv[1];
				slotF(2) = conv[2];
			}
			if (bailDecrease())
				return;
			if (parent)
				parent->_86B4B0(0xb);
			setParamFloat(parent, 0x44, slotF(0) * 4.0f);
			setParamFloat(parent, 0x48, slotF(1) * 4.0f);
			setParamFloat(parent, 0x4c, slotF(2) * 4.0f);
		}
		// Shared tail.
		if (parent)
			parent->_86B4B0(0x13);
		SetParamWord(parent, 0x84, 1);
		const float v44x = paramFloat(parent, 0x44);
		const float v44z = paramFloat(parent, 0x4c);
		float out78x;
		float out78y;
		float out78z;
		if (v44x == 0.0f && v44z == 3.0f)
		{
			out78x = paramFloat(parent, 0x78) * 0.75f + 0.0f;
			out78y = paramFloat(parent, 0x7c) * 0.75f + 0.0f;
			out78z = 0.3325f + paramFloat(parent, 0x80) * 0.75f;
		}
		else if (!(v44z > 7.0f))
		{
			const float factor = (fabsf(v44x) <= 0.0f) ? 6.0f : 5.0f;
			out78x = slotF(0) * factor * 0.25f + paramFloat(parent, 0x78) * 0.75f;
			out78y = slotF(1) * factor * 0.25f + paramFloat(parent, 0x7c) * 0.75f;
			out78z = slotF(2) * factor * 0.25f + paramFloat(parent, 0x80) * 0.75f;
		}
		else
		{
			out78x = paramFloat(parent, 0x78) * 0.75f + 0.0f;
			out78y = paramFloat(parent, 0x7c) * 0.75f + 0.0f;
			out78z = paramFloat(parent, 0x80) * 0.75f + 2.25f;
		}
		if (parent)
			parent->_86B4B0(0x12);
		setParamFloat(parent, 0x78, out78x);
		setParamFloat(parent, 0x7c, out78y);
		setParamFloat(parent, 0x80, out78z);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x5701F0 (method id 0x5B6, thread Handler_56A170),
	//  0x5701F0-0x570257 jmp @0x48CD50 (objdump). Purpose:
	//  speed gate (0.95f on parent params[0x48] when
	//  params[0x40] == Common params[0x84]);
	//  TriggerGlobalScript(0x3EF, null) on this node; when
	//  the thread has no saved callstack, StoreMethodInformation
	//  via @0x48CDF0 (Handler_56A170, -1, Handler_56BE20,
	//  node, GlobalScriptsArray[43]). Decrease tail.
	static void State_5701F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_56BE20, node, (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55F670 (method id 0x5BD, thread Handler_5685F0),
	// 0x55F670-0x55FAC6 ret (objdump + REA pseudocode);
	// byte-identical twin of State_561EA0 (Handler_569D80).
	// Purpose: locomotion-mode latch. Block 1 (parent
	// params[0x88]==0 and [0x8C]==2): marker 0x13 on this
	// node, params[0x5C] = parent params[0x90] word,
	// GetWorldPos (@0x88CA80) on the params[0x90] node
	// into params+0x60/64/68 (marker 0x14 on this node),
	// saved bail, marker 5 on the parent with its
	// params[0x24] = 8, TriggerGlobalScript(0x644, {1})
	// on this node, saved bail. Block 2 (parent
	// params[0x88]==2 and [0x8C]==4):
	// ConvertDirectionFromWorldSpace (@0x88CA20,
	// receiver = the parent params[0x90] node, input =
	// the params[0x24] node's params+0x108 vec) into
	// slots 0-2; saved bail; slot2 z > 0.5f; the
	// params[0x40] node's params[0x48] node's
	// params+0x54 vec length > 0.3f ([0x9B74EC]);
	// ConvertDirectionToWorldSpace (@0x88C9C0) of that
	// vec on this node and of the tBuiltin in-vector
	// (@0x487E50) on the params[0x90] node; dot > 0:
	// marker 0x17 on the parent, its params[0x94] =
	// params[0x90], GetPos (@0x483620) on the
	// params[0x90] node into its params+0x98/A0 (marker
	// 0x18), send -36 {5, 0xD} to the parent. Decrease
	// tail (call + ret). Null/registered guards are
	// port-side.
	static void State_55F670(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		if (ParamWord(parent, 0x88) == 0 && ParamWord(parent, 0x8c) == 2)
		{
			if (node)
				node->_86B4B0(0x13);
			SetParamWord(node, 0x5c, ParamWord(parent, 0x90));
			Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const recv90 = ParamNode(parent, 0x90))
				recv90->GetWorldPos(wpos);
			const float* wp = reinterpret_cast<const float*>(&wpos);
			if (node)
				node->_86B4B0(0x14);
			setParamFloat(node, 0x60, wp[0]);
			setParamFloat(node, 0x64, wp[1]);
			setParamFloat(node, 0x68, wp[2]);
			if (bailDecrease())
				return;
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 8);
			{
				uint32_t buf[1] = { 1 };
				if (node)
					node->TriggerGlobalScript(0x644, buf);
			}
			if (bailDecrease())
				return;
		}
		if (ParamWord(parent, 0x88) == 2 && ParamWord(parent, 0x8c) == 4)
		{
			Node* const target24 = ParamNode(node, 0x24);
			float conv[6] = {
				0.0f, 0.0f, 0.0f,
				paramFloat(target24, 0x108),
				paramFloat(target24, 0x10c),
				paramFloat(target24, 0x110),
			};
			if (Node* const recv90 = ParamNode(parent, 0x90))
				recv90->ConvertDirectionFromWorldSpace(reinterpret_cast<int*>(conv));
			slotF(0) = conv[0];
			slotF(1) = conv[1];
			slotF(2) = conv[2];
			if (bailDecrease())
				return;
			if (!(slotF(2) > 0.5f))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* const node48 = ParamNode(ParamNode(node, 0x40), 0x48);
			const float vx = paramFloat(node48, 0x54);
			const float vy = paramFloat(node48, 0x58);
			const float vz = paramFloat(node48, 0x5c);
			if (!(sqrtf(vx * vx + vy * vy + vz * vz) > 0.3f))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			float conv1[3] = { 0.0f, 0.0f, 0.0f };
			{
				float cargs[6] = { 0.0f, 0.0f, 0.0f, vx, vy, vz };
				if (node)
					node->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(cargs));
				conv1[0] = cargs[0];
				conv1[1] = cargs[1];
				conv1[2] = cargs[2];
			}
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			const float* iv = reinterpret_cast<const float*>(&inVec);
			float conv2[3] = { 0.0f, 0.0f, 0.0f };
			{
				float cargs[6] = { 0.0f, 0.0f, 0.0f, iv[0], iv[1], iv[2] };
				if (Node* const recv90 = ParamNode(parent, 0x90))
					recv90->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(cargs));
				conv2[0] = cargs[0];
				conv2[1] = cargs[1];
				conv2[2] = cargs[2];
			}
			const float dot = conv2[0] * conv1[0] + conv2[1] * conv1[1] + conv2[2] * conv1[2];
			if (!(dot > 0.0f))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (parent)
				parent->_86B4B0(0x17);
			SetParamWord(parent, 0x94, ParamWord(parent, 0x90));
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const recv90 = ParamNode(parent, 0x90))
				recv90->GetPos(pos);
			const float* pp = reinterpret_cast<const float*>(&pos);
			if (parent)
				parent->_86B4B0(0x18);
			setParamFloat(parent, 0x98, pp[0]);
			setParamFloat(parent, 0x9c, pp[1]);
			setParamFloat(parent, 0xa0, pp[2]);
			uint32_t buf[2] = { 5, 0xd };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x561EA0 (method id 0x5BD, thread Handler_569D80),
	// 0x561EA0-0x5622F6 ret (objdump + REA pseudocode);
	// byte-identical twin of State_55F670 (Handler_5685F0)
	// apart from register allocation. Purpose: see
	// State_55F670 (locomotion-mode latch, blocks on the
	// parent params[0x88]/[0x8C] modes 0/2 and 2/4 with
	// the ConvertDirection/GetPos chain). Null/
	// registered guards are port-side.
	static void State_561EA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		if (ParamWord(parent, 0x88) == 0 && ParamWord(parent, 0x8c) == 2)
		{
			if (node)
				node->_86B4B0(0x13);
			SetParamWord(node, 0x5c, ParamWord(parent, 0x90));
			Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const recv90 = ParamNode(parent, 0x90))
				recv90->GetWorldPos(wpos);
			const float* wp = reinterpret_cast<const float*>(&wpos);
			if (node)
				node->_86B4B0(0x14);
			setParamFloat(node, 0x60, wp[0]);
			setParamFloat(node, 0x64, wp[1]);
			setParamFloat(node, 0x68, wp[2]);
			if (bailDecrease())
				return;
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 8);
			{
				uint32_t buf[1] = { 1 };
				if (node)
					node->TriggerGlobalScript(0x644, buf);
			}
			if (bailDecrease())
				return;
		}
		if (ParamWord(parent, 0x88) == 2 && ParamWord(parent, 0x8c) == 4)
		{
			Node* const target24 = ParamNode(node, 0x24);
			float conv[6] = {
				0.0f, 0.0f, 0.0f,
				paramFloat(target24, 0x108),
				paramFloat(target24, 0x10c),
				paramFloat(target24, 0x110),
			};
			if (Node* const recv90 = ParamNode(parent, 0x90))
				recv90->ConvertDirectionFromWorldSpace(reinterpret_cast<int*>(conv));
			slotF(0) = conv[0];
			slotF(1) = conv[1];
			slotF(2) = conv[2];
			if (bailDecrease())
				return;
			if (!(slotF(2) > 0.5f))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* const node48 = ParamNode(ParamNode(node, 0x40), 0x48);
			const float vx = paramFloat(node48, 0x54);
			const float vy = paramFloat(node48, 0x58);
			const float vz = paramFloat(node48, 0x5c);
			if (!(sqrtf(vx * vx + vy * vy + vz * vz) > 0.3f))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			float conv1[3] = { 0.0f, 0.0f, 0.0f };
			{
				float cargs[6] = { 0.0f, 0.0f, 0.0f, vx, vy, vz };
				if (node)
					node->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(cargs));
				conv1[0] = cargs[0];
				conv1[1] = cargs[1];
				conv1[2] = cargs[2];
			}
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			const float* iv = reinterpret_cast<const float*>(&inVec);
			float conv2[3] = { 0.0f, 0.0f, 0.0f };
			{
				float cargs[6] = { 0.0f, 0.0f, 0.0f, iv[0], iv[1], iv[2] };
				if (Node* const recv90 = ParamNode(parent, 0x90))
					recv90->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(cargs));
				conv2[0] = cargs[0];
				conv2[1] = cargs[1];
				conv2[2] = cargs[2];
			}
			const float dot = conv2[0] * conv1[0] + conv2[1] * conv1[1] + conv2[2] * conv1[2];
			if (!(dot > 0.0f))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (parent)
				parent->_86B4B0(0x17);
			SetParamWord(parent, 0x94, ParamWord(parent, 0x90));
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const recv90 = ParamNode(parent, 0x90))
				recv90->GetPos(pos);
			const float* pp = reinterpret_cast<const float*>(&pos);
			if (parent)
				parent->_86B4B0(0x18);
			setParamFloat(parent, 0x98, pp[0]);
			setParamFloat(parent, 0x9c, pp[1]);
			setParamFloat(parent, 0xa0, pp[2]);
			uint32_t buf[2] = { 5, 0xd };
			SendScript(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x565CC0 (method id 0x5BD, thread Handler_56BE20),
	// 0x565CC0-0x566039 ret (objdump + REA pseudocode).
	// Purpose: marker 6 on the parent; element 20 of the
	// parent params[0x28] list(entity) into slot 6 (zero
	// decreases at once). Block A (parent params[0x88]==0
	// and [0x8C]==1): poll prop 7 (@0x869E80) on the
	// element node; when the Cache params[0x274] node's
	// params+4 word minus the poll exceeds 100, marker
	// 0x17 on the parent, its params[0x94] =
	// params[0x90], GetWorldPos (@0x88CA80) on the
	// params[0x90] node into its params+0x98/A0 (marker
	// 0x18), TriggerGlobalScript(0x188, null) on the
	// parent-of-(its params[0x6C] node's params[0x20]
	// node), send -36 {5, 0x11} to the parent. Block B
	// (parent params[0x88]==0 and [0x8C]==4): poll prop 7
	// on the Cache-word node (receiver asymmetry vs block
	// A verified in objdump: block A polls the element,
	// block B polls the Cache word); same >100 gate, then
	// GetWorldPos on the params[0x40] node into slots
	// 7-9, ConvertFromWorldSpace (@0x88C960 wrapper ->
	// @88BC90, receiver = the parent params[0x90] node,
	// input slots 7-9) into slots 10-12; when slot12 z
	// < 0 the block-A trigger chain repeats. Saved bails
	// decrease. Modelling deviations: element 20 uses
	// Global[65] PerformOperation(10) (native indexes
	// [[list+4]+4 + 20*Size] raw); the 88C960 wrapper is
	// modelled with separate in/out vectors (native
	// converts the args[3..5] words in place into
	// args[0..2]); polled words validated as nodes
	// port-side.
	static void State_565CC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto nodeFromWord = [&](const uint32_t word) -> Node* {
			Node* const n = (Node*)(uintptr_t)word;
			return (n && IsRegisteredNode(n)) ? n : nullptr;
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		auto listElem65 = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				list65->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		auto triggerChain = [&]() {
			Node* const chain1 = ParamNode(ParamNode(node, 0x40), 0x6c);
			Node* const chain2 = ParamNode(chain1, 0x20);
			Node* const triggerNode = chain2 ? chain2->m_Parent : nullptr;
			if (triggerNode && IsRegisteredNode(triggerNode))
				triggerNode->TriggerGlobalScript(0x188, nullptr);
		};
		auto storeParentPos = [&](Node* recv90) {
			Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
			if (recv90)
				recv90->GetWorldPos(wpos);
			const float* wp = reinterpret_cast<const float*>(&wpos);
			if (parent)
				parent->_86B4B0(0x18);
			setParamFloat(parent, 0x98, wp[0]);
			setParamFloat(parent, 0x9c, wp[1]);
			setParamFloat(parent, 0xa0, wp[2]);
		};
		auto send36 = [&]() {
			uint32_t buf[2] = { 5, 0x11 };
			SendScript(parent, -36, buf);
		};
		if (parent)
			parent->_86B4B0(6);
		const uint32_t elemWord = listElem65(ParamWord(parent, 0x28), 20);
		thread->CurrentLocalSlot(6) = (int)elemWord;
		if (elemWord == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t cacheWord = ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
		if (ParamWord(parent, 0x88) == 0 && ParamWord(parent, 0x8c) == 1)
		{
			const uint32_t poll = pollWord(nodeFromWord(elemWord), 7);
			if ((int)cacheWord - (int)poll > 100)
			{
				if (parent)
					parent->_86B4B0(0x17);
				SetParamWord(parent, 0x94, ParamWord(parent, 0x90));
				storeParentPos(ParamNode(parent, 0x90));
				if (bailDecrease())
					return;
				triggerChain();
				if (bailDecrease())
					return;
				send36();
				if (bailDecrease())
					return;
			}
		}
		if (ParamWord(parent, 0x88) == 0 && ParamWord(parent, 0x8c) == 4)
		{
			const uint32_t poll = pollWord(nodeFromWord(cacheWord), 7);
			if ((int)cacheWord - (int)poll > 100)
			{
				{
					Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
					if (Node* const recv40 = ParamNode(node, 0x40))
						recv40->GetWorldPos(wpos);
					const float* wp = reinterpret_cast<const float*>(&wpos);
					slotF(7) = wp[0];
					slotF(8) = wp[1];
					slotF(9) = wp[2];
				}
				if (bailDecrease())
					return;
				{
					Vector4f inVec(slotF(7), slotF(8), slotF(9), 0.0f);
					Vector4f outVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (Node* const recv90 = ParamNode(parent, 0x90))
						recv90->ConvertFromWorldSpace(outVec, inVec);
					const float* op = reinterpret_cast<const float*>(&outVec);
					slotF(10) = op[0];
					slotF(11) = op[1];
					slotF(12) = op[2];
				}
				if (bailDecrease())
					return;
				if (slotF(12) < 0.0f)
				{
					if (parent)
						parent->_86B4B0(0x17);
					SetParamWord(parent, 0x94, ParamWord(parent, 0x90));
					storeParentPos(ParamNode(parent, 0x90));
					if (bailDecrease())
						return;
					triggerChain();
					if (bailDecrease())
						return;
					send36();
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55FBB0 (method id 0x5DB, thread Handler_5685F0),
	// 0x55FBB0-0x55FBC7 ret (objdump). Purpose: set thread
	// local slot 3 = 2 ([[stack]+4][CurrentLocalOffset] +
	// 0xC). Decrease tail (jmp).
	static void State_55FBB0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(3) = 2;
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x5688C0 (method id 0x5DD, thread Handler_5685F0),
	//  0x5688C0-0x568951 jmp @0x48CD50 (objdump + REA).
	//  Purpose: local slot 4 = 0 ([[stack]+4][CurrentLocalOffset]
	//  + 0x10); when params[0x40] != Common params[0x84],
	//  GetScriptEntityPropertyValue(0x285) (@0x86A6A0) on
	//  the params[0x24] node of the params[0x40] node, and
	//  a result of 0xE sets slot 4 = 1; then
	//  StoreMethodInformation via @0x48CE10
	//  (Handler_5685F0, 0, slot4 ? Handler_55B6D0 :
	//  Handler_55DF70, node, GlobalScriptsArray[43]).
	//  Decrease tail.
	static void State_5688C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(4) = 0;
		if (ParamWord(node, 0x40) != ParamWord(CommonScriptNode, 0x84))
		{
			Node* const wordNode = ParamNode(node, 0x40);
			Node* const target24 = ParamNode(wordNode, 0x24);
			uint32_t word = 0;
			if (target24)
				target24->GetScriptEntityPropertyValue(0x285, (uint8_t*)&word);
			if (word == 0xe)
				thread->CurrentLocalSlot(4) = 1;
		}
		void (*target)(ScriptThread*) = (thread->CurrentLocalSlot(4) != 0) ? &Handler_55B6D0 : &Handler_55DF70;
		thread->StoreMethodInformation(&Handler_5685F0, 0, target, node, (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x562D90 (method id 0x5DF, thread Handler_56A170),
	// 0x562D90-0x5633F4 ret (objdump + REA pseudocode).
	// Purpose: speed gate (0.95f on the params[0x40] node's
	// params[0x48] node when params[0x40] == Common
	// params[0x84]). When the args word (target node) is
	// set: world pos (@0x88CA80) of the params[0x40] node
	// minus world pos of the args node into slots 23-25;
	// saved bail; slot24 (y) overwritten with 0; the
	// XZ difference normalized in place when its squared
	// length is nonzero; up {0,1,0} into slots 26-28;
	// cross = up x dir (native component order) into
	// slots 29-31; facing matrix (cross, up, dir rows)
	// converted with Helper_46BB10 (@0x46BB10) and stored
	// at the params[0x24] node's params+0xDC (marker
	// 0x1E). Decrease tail (call + ret). Modelling
	// deviation: the native self-copy of the slot vector
	// and the zero-y overwrite round-trip through the
	// slots are collapsed to equivalent local stores.
	static void State_562D90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			SetParamWord(n, off, bits);
		};
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		const uint32_t argWord = args ? *(const uint32_t*)args : 0;
		if (argWord == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Vector4f pos1(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const recv40 = ParamNode(node, 0x40))
			recv40->GetWorldPos(pos1);
		Vector4f pos2(0.0f, 0.0f, 0.0f, 0.0f);
		{
			Node* const argNode = (Node*)(uintptr_t)argWord;
			if (argNode && IsRegisteredNode(argNode))
				argNode->GetWorldPos(pos2);
		}
		const float* p1 = reinterpret_cast<const float*>(&pos1);
		const float* p2 = reinterpret_cast<const float*>(&pos2);
		slotF(23) = p1[0] - p2[0];
		slotF(24) = p1[1] - p2[1];
		slotF(25) = p1[2] - p2[2];
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		slotF(24) = 0.0f;
		{
			float dx = slotF(23);
			float dy = slotF(24);
			float dz = slotF(25);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(23) = dx;
			slotF(24) = dy;
			slotF(25) = dz;
		}
		slotF(26) = 0.0f;
		slotF(27) = 1.0f;
		slotF(28) = 0.0f;
		slotF(29) = slotF(25) * slotF(27) - slotF(24) * slotF(28);
		slotF(30) = slotF(28) * slotF(23) - slotF(25) * slotF(26);
		slotF(31) = slotF(24) * slotF(26) - slotF(27) * slotF(23);
		const float matrix[16] = {
			slotF(29), slotF(30), slotF(31), 0.0f,
			slotF(26), slotF(27), slotF(28), 0.0f,
			slotF(23), slotF(24), slotF(25), 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f,
		};
		float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		Helper_46BB10(matrix, quat);
		Node* const target24 = ParamNode(node, 0x24);
		if (target24)
			target24->_86B4B0(0x1e);
		setParamFloat(target24, 0xdc, quat[0]);
		setParamFloat(target24, 0xe0, quat[1]);
		setParamFloat(target24, 0xe4, quat[2]);
		setParamFloat(target24, 0xe8, quat[3]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x570180 (method id 0x5E0, thread Handler_56A170),
	//  0x570180-0x5701E7 jmp @0x48CD50 (objdump). Purpose:
	//  speed gate (0.95f on parent params[0x48] when
	//  params[0x40] == Common params[0x84]);
	//  TriggerGlobalScript(0x3EF, null) on this node; when
	//  the thread has no saved callstack, StoreMethodInformation
	//  via @0x48CE10 (Handler_56A170, 0, Handler_56DB10,
	//  node, GlobalScriptsArray[43]). Decrease tail.
	static void State_570180(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_56A170, 0, &Handler_56DB10, node, (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x570110 (method id 0x5E3, thread Handler_56A170),
	//  0x570110-0x570177 jmp @0x48CD50 (objdump). Purpose:
	//  speed gate (0.95f on parent params[0x48] when
	//  params[0x40] == Common params[0x84]);
	//  TriggerGlobalScript(0x3EF, null) on this node; when
	//  the thread has no saved callstack, StoreMethodInformation
	//  via @0x48CE10 (Handler_56A170, 0, Handler_56EE80,
	//  node, GlobalScriptsArray[43]). Decrease tail.
	static void State_570110(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_56A170, 0, &Handler_56EE80, node, (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x568350 (method id 0x5EA, thread Handler_567270),
	// 0x568350-0x568386 jmp 0x48CD50 (objdump). Purpose: when
	// the parent node's (node+0x40) params[0x10C] word is 0,
	// StoreMethodInformation via 0x48CDF0 (&Handler_567270,
	// -1, &Handler_55F040, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_568350(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(parent, 0x10c) == 0)
		{
			thread->StoreMethodInformation(&Handler_567270, -1, &Handler_55F040,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x562300 (method id 0x5EA, thread
	// Handler_569D80), 0x562300-0x562358 jmp 0x48CD50
	// (objdump receiver tracking). Purpose: speed
	// gate (params[0x40] == Common params[0x84] ->
	// 0.95f on the params[0x40] node's params[0x48]
	// node); when the parent params[0xF4] word is
	// set, TriggerGlobalScript(0x60F, null) on this
	// node. Decrease tail.
	static void State_562300(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(parent, 0xf4) != 0)
		{
			if (node)
				node->TriggerGlobalScript(0x60f, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x56AE50 (method id 0x5EF, thread Handler_56A170),
	//  0x56AE50-0x56AED2 jmp @0x48CD50 (objdump). Purpose:
	//  speed gate (0.95f on parent params[0x48] when
	//  params[0x40] == Common params[0x84]);
	//  TriggerGlobalScript(0x3EF, null) on this node; when
	//  the thread has no saved callstack, marker 0x2E on
	//  the parent, its params[0x108] = 1, and
	//  StoreMethodInformation via @0x48CE10
	//  (Handler_56A170, 0, Handler_55D760, node,
	//  GlobalScriptsArray[43]). Decrease tail.
	static void State_56AE50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			if (parent)
				parent->_86B4B0(0x2e);
			SetParamWord(parent, 0x108, 1);
			thread->StoreMethodInformation(&Handler_56A170, 0, &Handler_55D760, node, (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56ED20 (method id 0x5F7, thread Handler_56DB10),
	// 0x56ED20-0x56ED5D jmp 0x48CD50 (objdump). Purpose:
	// TriggerGlobalScript(0x3EF, null) on this node; when
	// the thread has no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (&Handler_56DB10,
	// -1, &Handler_5685F0, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_56ED20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_56DB10, -1, &Handler_5685F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56ED70 (method id 0x5F7, thread Handler_55D760),
	// 0x56ED70-0x56EDAD jmp 0x48CD50 (objdump). Purpose:
	// TriggerGlobalScript(0x3EF, null) on this node; when
	// the thread has no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (&Handler_55D760,
	// -1, &Handler_5685F0, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_56ED70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_55D760, -1, &Handler_5685F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56FF60 (method id 0x5F7, thread Handler_56EE80),
	// 0x56FF60-0x56FF9D jmp 0x48CD50 (objdump). Purpose:
	// TriggerGlobalScript(0x3EF, null) on this node; when
	// the thread has no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (&Handler_56EE80,
	// -1, &Handler_5685F0, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_56FF60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_56EE80, -1, &Handler_5685F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x568440 (method id 0x5F7, thread Handler_567270),
	// 0x568440-0x568478 jmp Decrease tail (objdump). Purpose:
	// when this node's params[0x88] word is 0,
	// StoreMethodInformation via 0x48CDF0 (Handler_567270,
	// -1, Handler_567270, node, GlobalScriptsArray[43]
	// [0xA3B8AC]). Decrease tail.
	static void State_568440(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x88) == 0)
		{
			thread->StoreMethodInformation(&Handler_567270, -1, &Handler_567270,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56A110 (method id 0x5F7, thread
	// Handler_569D80), 0x56A110-0x56A165 jmp 0x48CD50
	// (objdump receiver tracking). Purpose: speed
	// gate (when params[0x40] == Common params[0x84],
	// SetSpeedMultiplier_5010A0 0.95f on the
	// params[0x40] node's params[0x48] node); then
	// StoreMethodInformation via 0x48CDF0
	// (Handler_569D80, -1, Handler_5685F0, node,
	// GlobalScriptsArray[43]). Decrease tail.
	static void State_56A110(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		thread->StoreMethodInformation(&Handler_569D80, -1, &Handler_5685F0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56DAC0 (method id 0x5F7, thread Handler_5667E0),
	// 0x56DAC0-0x56DAFD jmp 0x48CD50 (objdump). Purpose:
	// TriggerGlobalScript(0x3EF, null) on this node; when
	// the thread has no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (&Handler_5667E0,
	// -1, &Handler_5685F0, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_56DAC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5667E0, -1, &Handler_5685F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56C070 (method id 0x60F, thread Handler_56BE20),
	// 0x56C070-0x56C09B jmp Decrease tail (objdump). Purpose:
	// StoreMethodInformation via 0x48CDF0 (Handler_56BE20,
	// -1, Handler_56A170, node, GlobalScriptsArray[43]
	// [0xA3B8AC]). Decrease tail.
	static void State_56C070(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_56BE20, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56ADE0 (method id 0x60F, thread
	// Handler_56A170), 0x56ADE0-0x56AE4C jmp 0x48CD50
	// (objdump receiver tracking). Purpose: speed
	// gate (params[0x40] == Common params[0x84] ->
	// 0.95f on the params[0x40] node's params[0x48]
	// node); TriggerGlobalScript(0x3EF, null) on
	// this node; when no saved callstack,
	// StoreMethodInformation via 0x48CDF0
	// (Handler_56A170, -1, Handler_56A170, node,
	// GlobalScriptsArray[43]). Decrease tail.
	static void State_56ADE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_56A170,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x562B00 (method id 0x612, thread Handler_56A170),
	//  0x562B00-0x562B8D jmp @0x48CD50 (objdump + REA).
	//  Purpose: speed gate (0.95f on parent params[0x48]
	//  when params[0x40] == Common params[0x84]); marker
	//  0x1F on the parent, its params[0xCC] = 0; marker 6
	//  on the parent; when element 2 of the parent
	//  params[0x28] list(entity) is non-zero, marker 0x1F
	//  on the parent again and its params[0xCC] = 1.
	//  Decrease tail.
	static void State_562B00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		if (parent)
			parent->_86B4B0(0x1f);
		SetParamWord(parent, 0xcc, 0);
		if (parent)
			parent->_86B4B0(6);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t listWord = ParamWord(parent, 0x28);
		uint32_t elemWord = 0;
		if (list65 && listWord)
		{
			int idx = 2;
			int* getParams[3] = { (int*)&elemWord, &idx, (int*)&listWord };
			list65->PerformOperation(10, getParams);
		}
		if (elemWord != 0)
		{
			if (parent)
				parent->_86B4B0(0x1f);
			SetParamWord(parent, 0xcc, 1);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55CE80 (method id 0x624, thread Handler_55CB50),
	// 0x55CE80-0x55CEB3 ret (objdump). Purpose: run
	// Helper_55B880 into a local pair {result, 0} and store
	// the result through the args[0] pointer word.
	// Decrease tail.
	static void State_55CE80(ScriptThread* thread, void* args)
	{
		uint32_t outPair[2] = { 0, 0 };
		Helper_55B880(thread, outPair);
		const uint32_t* const argWords = (const uint32_t*)args;
		uint32_t* const dst = argWords ? (uint32_t*)(uintptr_t)argWords[0] : nullptr;
		if (dst)
			*dst = outPair[0];
		thread->DecreaseStateMessageCount();
	}
	// Native 0x561E50 (method id 0x63D, thread Handler_569D80),
	// 0x561E50-0x561E93 jmp 0x48CD50 (objdump). Purpose:
	// when this node's params[0x40] word equals the Common
	// node's params[0x84] word, SetSpeedMultiplier
	// (@0x5010A0) 0.95f (0x3F733333) on the params[0x40]
	// node's params[0x48] node; then
	// TriggerGlobalScript(0x647, null) on this node.
	// Decrease tail (jmp).
	static void State_561E50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x647, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56FFB0 (method id 0x642, thread
	// Handler_5685F0), 0x56FFB0-0x56FFF9 jmp 0x48CD50
	// (objdump receiver tracking). Purpose: send -56
	// (null) (@0x869E60) to the params[0x40] node's
	// params[0x4C] node; when the thread has no
	// saved callstack, StoreMethodInformation via
	// 0x48CDF0 (Handler_5685F0, -1, Handler_569D80,
	// node, GlobalScriptsArray[43]). Decrease tail.
	static void State_56FFB0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(node, 0x40), 0x4c), -56, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5685F0, -1, &Handler_569D80,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56AEE0 (method id 0x644, thread Handler_56A170),
	// 0x56AEE0-0x56AFB6 jmp 0x48CD50 (objdump). Purpose:
	// speed gate (0.95f on the params[0x40] node's
	// params[0x48] node when params[0x40] == Common
	// params[0x84]); TriggerGlobalScript(0x3EF, null) on
	// this node (saved bail -> Decrease); send -48 {out}
	// to the params[0x40] node's params[0x6C] node; flag =
	// out != 0, else the params[0x6C] node's params[0x20]
	// node's params[0x14] == 0xF; marker 0x12 on this node;
	// params[0x58] = (out != 0 && flag); saved bail;
	// StoreMethodInformation via 0x48CDF0 (Handler_56A170,
	// -1, Handler_563B10, node, GlobalScriptsArray[43]).
	// Decrease tail (jmp).
	static void State_56AEE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t buf[1] = { 0 };
		SendScript(ParamNode(ParamNode(node, 0x40), 0x6c), -48, buf);
		bool flag = false;
		if (buf[0] != 0)
			flag = true;
		else if (ParamWord(ParamNode(ParamNode(ParamNode(node, 0x40), 0x6c), 0x20), 0x14) == 0xf)
			flag = true;
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x58, (buf[0] != 0 && flag) ? 1 : 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_563B10,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 562470 (method id 0x645, thread Handler_56A170),
	// 562470 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {1, 0x23} to the
	// parent node (node+0x40). Decrease tail.
	static void State_562470(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 1, 0x23 };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56AD70 (method id 0x647, thread
	// Handler_56A170), 0x56AD70-0x56ADDC jmp 0x48CD50
	// (objdump receiver tracking). Purpose: speed
	// gate (params[0x40] == Common params[0x84] ->
	// 0.95f on the params[0x40] node's params[0x48]
	// node); TriggerGlobalScript(0x3EF, null) on
	// this node; when no saved callstack,
	// StoreMethodInformation via 0x48CDF0
	// (Handler_56A170, -1, Handler_563400, node,
	// GlobalScriptsArray[43]). Decrease tail.
	static void State_56AD70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (node)
			node->TriggerGlobalScript(0x3ef, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_56A170, -1, &Handler_563400,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5705B0 (method id 0x649, thread Handler_56BE20),
	// 0x5705B0-0x5705DB jmp Decrease tail (objdump). Purpose:
	// StoreMethodInformation via 0x48CDF0 (Handler_56BE20,
	// -1, Handler_56C0A0, node, GlobalScriptsArray[43]
	// [0xA3B8AC]). Decrease tail.
	static void State_5705B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_56BE20, -1, &Handler_56C0A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55CF90 (method id 0x64A, thread Handler_5667E0),
	// 0x55CF90-0x55D367 ret (objdump + REA pseudocode).
	// Purpose: when params[0x80] is set: marker 0x1B on
	// this node; params[0x84] = slot 1 word; poll 0xF5
	// (@0x86A6A0) on the params[0x80] node, poll prop 6
	// (@0x869E80) on its result, marker 6 on the 0xF5
	// result; ConvertDirectionToWorldSpace (@0x88C9C0,
	// input {1,0,0}, receiver = the parent) triggers
	// TriggerGlobalScript(0x2E5, {conv, 0}) on element 0
	// of the prop-6 list result; saved bail; poll prop 7
	// on the params[0x84] node's parent, CallPropertySetter
	// (@0x86A6C0) 0x6BB = params[0x40] word on its result;
	// poll prop 7 then prop 5 on the parent chain,
	// SetOrient (@0x88DB20, Common params+0x2C block) on
	// the prop-5 result, poll prop 7/5 again, SetPos zero
	// vector (@0x88D6C0) on that result; _86A250(0x45,
	// {3, parent word, "" [0x9B3356], "L Hand"
	// [0x9BEEA0]}) on the params[0x40] node's params[0x50]
	// node; saved bail; poll 0xF5 on the parent,
	// TriggerGlobalScript(0x2EC, null) on its result;
	// saved bail; poll prop 0 on the Cache params[0x278]
	// node's params[0x20] node, marker 0 on it, poll
	// prop 5 on the params[0x80] node, poll 0x2A8
	// (@0x86A6A0) on its result; when the raw
	// *(*(elem[idx]+4)+4) flag of the prop-0 list element
	// is not 1: poll 0x372 on the params[0x80] node,
	// TriggerGlobalScript(0x5E7, {params[0x40] word}) on
	// its result. Tail: marker 0x1A on this node,
	// params[0x80] = 0, slot 0 = 1. Modelling deviations:
	// the 0x2E5 receiver (native *(*(wB+4)+4)) is modelled
	// as list element 0 via Global[65] PerformOperation
	// (10); the final element/flag check uses
	// PerformOperation(10) plus guarded raw +4 derefs
	// (native indexes [[list+4]+4 + idx*Size] with Size
	// from Global[58]); polled words validated as nodes
	// port-side.
	static void State_55CF90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n))
				n->GetScriptEntityPropertyValue((int)prop, (uint8_t*)&word);
			return word;
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto nodeFromWord = [&](const uint32_t word) -> Node* {
			Node* const n = (Node*)(uintptr_t)word;
			return (n && IsRegisteredNode(n)) ? n : nullptr;
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		auto listElem65 = [&](const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				list65->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		auto tail1A = [&]() {
			if (node)
				node->_86B4B0(0x1a);
			SetParamWord(node, 0x80, 0);
			thread->CurrentLocalSlot(0) = 1;
		};
		if (ParamWord(node, 0x80) == 0)
		{
			tail1A();
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x1b);
		SetParamWord(node, 0x84, (uint32_t)thread->CurrentLocalSlot(1));
		Node* const nodeF5 = nodeFromWord(pollScriptWord(ParamNode(node, 0x80), 0xf5));
		const uint32_t word6 = pollWord(nodeF5, 6);
		if (nodeF5)
			nodeF5->_86B4B0(6);
		float convA[3] = { 0.0f, 0.0f, 0.0f };
		{
			float conv[6] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
			if (parent)
				parent->ConvertDirectionToWorldSpace(reinterpret_cast<int*>(conv));
			convA[0] = conv[0];
			convA[1] = conv[1];
			convA[2] = conv[2];
		}
		{
			auto fbits = [&](const float v) -> uint32_t {
				uint32_t bits;
				std::memcpy(&bits, &v, sizeof(bits));
				return bits;
			};
			uint32_t buf[4] = { fbits(convA[0]), fbits(convA[1]), fbits(convA[2]), 0 };
			Node* const trigNode = nodeFromWord(listElem65(word6, 0));
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2e5, buf);
		}
		if (bailDecrease())
			return;
		Node* const node84 = ParamNode(node, 0x84);
		Node* const parent84 = node84 ? node84->m_Parent : nullptr;
		{
			Node* const node7 = nodeFromWord(pollWord(parent84, 7));
			const uint32_t parent40Word = ParamWord(node, 0x40);
			if (node7)
				node7->CallPropertySetter(0x6bb, &parent40Word);
		}
		{
			Node* const node7 = nodeFromWord(pollWord(parent84, 7));
			Node* const node5 = nodeFromWord(pollWord(node7, 5));
			const float oc[4] = {
				paramFloat(CommonScriptNode, 0x2c),
				paramFloat(CommonScriptNode, 0x30),
				paramFloat(CommonScriptNode, 0x34),
				paramFloat(CommonScriptNode, 0x38),
			};
			Orientation orient{};
			std::memcpy(&orient, oc, sizeof(oc));
			if (node5)
				node5->SetOrient(orient);
		}
		{
			Node* const node7 = nodeFromWord(pollWord(parent84, 7));
			Node* const node5 = nodeFromWord(pollWord(node7, 5));
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (node5)
				node5->SetPos(zeroVec);
		}
		{
			uint32_t buf[4] = {
				3,
				(uint32_t)(uintptr_t)parent84,
				(uint32_t)(uintptr_t)"",
				(uint32_t)(uintptr_t)"L Hand",
			};
			if (Node* const target50 = ParamNode(ParamNode(node, 0x40), 0x50))
				target50->_86A250(0x45, buf);
		}
		if (bailDecrease())
			return;
		{
			Node* const pollNode = nodeFromWord(pollScriptWord(parent84, 0xf5));
			if (pollNode)
				pollNode->TriggerGlobalScript(0x2ec, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const cache278 = ParamNode(CacheScriptNode, 0x278);
		Node* const list20Node = ParamNode(cache278, 0x20);
		const uint32_t poll0Word = pollWord(list20Node, 0);
		if (list20Node)
			list20Node->_86B4B0(0);
		Node* const node5c = nodeFromWord(pollWord(ParamNode(node, 0x80), 5));
		const uint32_t idxWord = pollScriptWord(node5c, 0x2a8);
		const uint32_t elemWord = listElem65(poll0Word, (int)idxWord);
		uint32_t flagWord = 0;
		if (elemWord != 0)
		{
			const uint32_t p1 = *(const uint32_t*)(uintptr_t)(elemWord + 4);
			if (p1 != 0)
			{
				const uint32_t p2 = *(const uint32_t*)(uintptr_t)(p1 + 4);
				if (p2 != 0)
					flagWord = *(const uint32_t*)(uintptr_t)p2;
			}
		}
		if (flagWord != 1)
		{
			Node* const node372 = nodeFromWord(pollScriptWord(ParamNode(node, 0x80), 0x372));
			uint32_t buf[1] = { ParamWord(node, 0x40) };
			if (node372)
				node372->TriggerGlobalScript(0x5e7, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		tail1A();
		thread->DecreaseStateMessageCount();
	}
	// Native 0x55D370 (method id 0x64B, thread Handler_5667E0),
	// 0x55D370-0x55D70C ret (objdump + REA pseudocode).
	// Purpose: when params[0x84] is set, branch on the
	// Common params[0x84] node's params[0xDC] word and its
	// params[0xD8] list(entity) count (both zero = main):
	// _86A250(0x46, {3}) on the params[0x40] node's
	// params[0x50] node; main also _86A250(0x45,
	// {2, params[0x84] node's parent word, "" [0x9B3356],
	// "Head" [0x9BF188]}), SetPos zero vector (@0x487F70
	// on tBuiltin) and SetOrient (@0x88DB20, Common
	// params+0x2C block) on the params[0x84] node,
	// TriggerGlobalScript(0x2E4, {0x14}) on its parent,
	// marker 0x30 on the params[0x40] node,
	// PerformOperation(9) push of that parent word onto
	// its params[0xD8] list (Global[65]), then three
	// poll-0xF5 (@0x86A6A0) chains on the parent:
	// AddScriptProperty 0x23 = Cache params[0x2B0] node's
	// params+0xA0 float, AddScriptProperty 0x24 = 1, and
	// TriggerGlobalScript(0x2EC, null); polls prop 5
	// (@0x869E80) on the parent then prop 0xA73
	// (@0x86A6A0) on its result, send -8 {result, 1} to
	// the Cache params[0x268] node. Alt branch: poll 0xF5
	// on the parent, TriggerGlobalScript(0x2EF, null) on
	// its result. Tail: marker 0x1B on this node,
	// params[0x84] = 0. Saved bails decrease directly.
	// Modelling deviations: the empty-list count uses
	// Global[65] PerformOperation(5) (native reads
	// [list+8] / [GSA65+0x24] raw); the op-9 push uses
	// the in-class pointer-array param shape; polled
	// words are treated as nodes only when registered
	// (native dereferences them unchecked).
	static void State_55D370(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto pollScriptWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n))
				n->GetScriptEntityPropertyValue((int)prop, (uint8_t*)&word);
			return word;
		};
		auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
			uint32_t word = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, prop, (int*)&word);
			return word;
		};
		auto nodeFromWord = [&](const uint32_t word) -> Node* {
			Node* const n = (Node*)(uintptr_t)word;
			return (n && IsRegisteredNode(n)) ? n : nullptr;
		};
		auto bailDecrease = [&]() -> bool {
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		auto listCount65 = [&](const uint32_t listWord) -> int {
			int count = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int* sizeParams[2] = { &count, (int*)&listWord };
				list65->PerformOperation(5, sizeParams);
			}
			return count;
		};
		if (ParamWord(node, 0x84) == 0)
		{
			if (node)
				node->_86B4B0(0x1b);
			SetParamWord(node, 0x84, 0);
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		const uint32_t testWord = ParamWord(common84, 0xdc);
		const uint32_t listWordD8 = ParamWord(common84, 0xd8);
		if (common84)
			common84->_86B4B0(0x30);
		const bool mainBranch = (testWord == 0) && (listCount65(listWordD8) == 0);
		Node* const target50 = ParamNode(ParamNode(node, 0x40), 0x50);
		Node* const node84 = ParamNode(node, 0x84);
		Node* const parent84 = node84 ? node84->m_Parent : nullptr;
		if (mainBranch)
		{
			{
				uint32_t buf[1] = { 3 };
				if (target50)
					target50->_86A250(0x46, buf);
			}
			if (bailDecrease())
				return;
			{
				uint32_t buf[4] = {
					2,
					(uint32_t)(uintptr_t)parent84,
					(uint32_t)(uintptr_t)"",
					(uint32_t)(uintptr_t)"Head",
				};
				if (target50)
					target50->_86A250(0x45, buf);
			}
			if (bailDecrease())
				return;
			{
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				float* zf = reinterpret_cast<float*>(&zeroVec);
				zf[3] = 0.0f;
				if (node84)
					node84->SetPos(zeroVec);
			}
			{
				const float oc[4] = {
					paramFloat(CommonScriptNode, 0x2c),
					paramFloat(CommonScriptNode, 0x30),
					paramFloat(CommonScriptNode, 0x34),
					paramFloat(CommonScriptNode, 0x38),
				};
				Orientation orient{};
				std::memcpy(&orient, oc, sizeof(oc));
				if (node84)
					node84->SetOrient(orient);
			}
			{
				uint32_t buf[1] = { 0x14 };
				if (parent84)
					parent84->TriggerGlobalScript(0x2e4, buf);
			}
			if (bailDecrease())
				return;
			Node* const node40 = ParamNode(node, 0x40);
			if (node40)
				node40->_86B4B0(0x30);
			{
				DataType* const list65 = (DataType*)GlobalScriptsArray[65];
				uint32_t listWord = ParamWord(node40, 0xd8);
				uint32_t value = (uint32_t)(uintptr_t)parent84;
				if (list65 && listWord)
				{
					int* pushParams[2] = { (int*)(uintptr_t)value, (int*)&listWord };
					list65->PerformOperation(9, pushParams);
				}
			}
			{
				Node* const pollNode = nodeFromWord(pollScriptWord(parent84, 0xf5));
				float fval = paramFloat(ParamNode(CacheScriptNode, 0x2b0), 0xa0);
				if (pollNode)
					pollNode->AddScriptProperty(0x23, reinterpret_cast<const uint32_t*>(&fval));
			}
			{
				Node* const pollNode = nodeFromWord(pollScriptWord(parent84, 0xf5));
				uint32_t one = 1;
				if (pollNode)
					pollNode->AddScriptProperty(0x24, &one);
			}
			{
				Node* const pollNode = nodeFromWord(pollScriptWord(parent84, 0xf5));
				if (pollNode)
					pollNode->TriggerGlobalScript(0x2ec, nullptr);
			}
			if (bailDecrease())
				return;
			{
				Node* const node5 = nodeFromWord(pollWord(parent84, 5));
				const uint32_t vA73 = pollScriptWord(node5, 0xa73);
				uint32_t buf[2] = { vA73, 1 };
				SendScript(ParamNode(CacheScriptNode, 0x268), -8, buf);
			}
		}
		else
		{
			{
				uint32_t buf[1] = { 3 };
				if (target50)
					target50->_86A250(0x46, buf);
			}
			if (bailDecrease())
				return;
			Node* const pollNode = nodeFromWord(pollScriptWord(parent84, 0xf5));
			if (pollNode)
				pollNode->TriggerGlobalScript(0x2ef, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x1b);
		SetParamWord(node, 0x84, 0);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56EDC0 (method id 0x64C, thread Handler_55D760),
	// 0x56EDC0-0x56EE70 ret (objdump). Purpose: send -3 with
	// buf {1, 0.1f ([0x9B38F4]), 0} to the params[0x40] node's
	// params[0x9C] node (saved bail -> Decrease); when
	// params[0x40] node's params[0x24] word != 0: Trigger
	// 0x337 on that node (saved bail); when params[0x3C] word
	// != 0: send -132 (null) to params[0x3C] node (saved
	// bail); StoreMethodInformation via 0x48CDF0
	// (Handler_55D760, -1, Handler_569D80, node,
	// GlobalScriptsArray[43] [0xA3B8AC]). Decrease tail.
	static void State_56EDC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const float tenth = 0.1f;
			uint32_t buf[3] = { 1, *reinterpret_cast<const uint32_t*>(&tenth), 0 };
			SendScript(ParamNode(ParamNode(node, 0x40), 0x9c), -3, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x3c) != 0)
		{
			SendScript(ParamNode(node, 0x3c), -132, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_55D760, -1, &Handler_569D80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x56B550 (method id 0x313, thread Handler_563400),
	// 0x56B550-0x56B613 ret (objdump). Purpose: send -11
	// (null) to params[0x24] node (saved bail); marker(0x4A)
	// on it; its params[0x248]=1; MotionLayer::
	// SetUpdateAbsolute(false) (@0x5230B0) on the parent node
	// (dynamic_cast guard: native writes the parent's +0x184
	// bool; the port parent is the Character node, not a
	// MotionLayer, so the call is skipped unless it is one);
	// _86A250(0x5E, {Cache params[0x6DC] word, -1}) on the
	// parent node (saved bail); send -14 {0} to params[0x24]
	// node (saved bail); StoreMethodInformation via
	// 0x48CDF0 (Handler_563400, -1, Handler_56A170, node,
	// GlobalScriptsArray[43]). Decrease tail.
	static void State_56B550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x24), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const target = ParamNode(node, 0x24))
		{
			target->_86B4B0(0x4a);
			SetParamWord(target, 0x248, 1);
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				motion->SetUpdateAbsolute(false);
		}
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x6dc), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(node, 0x24), -14, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_563400, -1, &Handler_56A170,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x562A30 (method id 0x64D, thread
	// Handler_56A170), 0x562A30-0x562AFA jmp 0x48CD50
	// (objdump; the je at 0x562A71 reaches the second
	// block past the first Decrease jmp). Purpose:
	// speed gate (params[0x40] == Common params[0x84]
	// -> 0.95f on the params[0x40] node's
	// params[0x48] node). When parent params[0x10C]
	// is set: marker(0x20) on the parent, parent
	// params[0xD0] = 0. Else: marker(6) on the
	// parent, element 3 of its params[0x28]
	// list(entity) (raw offset 12*stride = index 3,
	// Global[65] PerformOperation(10) modelling as
	// in State_5623E0), marker(0x20) on the parent,
	// parent params[0xD0] = (element 3 != 0).
	// Decrease tail on both paths.
	static void State_562A30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(ParamNode(node, 0x40), 0x48), 0.95f);
		if (ParamWord(parent, 0x10c) != 0)
		{
			if (parent)
				parent->_86B4B0(0x20);
			SetParamWord(parent, 0xd0, 0);
		}
		else
		{
			if (parent)
				parent->_86B4B0(6);
			uint32_t elemWord = 0;
			if (DataType* const list65 = (DataType*)GlobalScriptsArray[65])
			{
				const uint32_t listWord = ParamWord(parent, 0x28);
				if (listWord)
				{
					int idx = 3;
					int* getParams[3] = { (int*)&elemWord, &idx, (int*)&listWord };
					list65->PerformOperation(10, getParams); // [](integer)
				}
			}
			if (parent)
				parent->_86B4B0(0x20);
			SetParamWord(parent, 0xd0, (elemWord != 0) ? 1 : 0);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 562BA0 (method id 0x64E, thread Handler_56A170),
	// 562BA0 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {3, 0x16} to the
	// parent node (node+0x40). Decrease tail.
	static void State_562BA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 3, 0x16 };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 562C10 (method id 0x64F, thread Handler_56A170),
	// 562C10 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {2, 0x1a} to the
	// parent node (node+0x40). Decrease tail.
	static void State_562C10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 2, 0x1a };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 562C70 (method id 0x650, thread Handler_56A170),
	// 562C70 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {2, 0x2c} to the
	// parent node (node+0x40). Decrease tail.
	static void State_562C70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 2, 0x2c };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 562D30 (method id 0x651, thread Handler_56A170),
	// 562D30 ret (objdump). Purpose: when this node's
	// params[0x40] word equals the Common node's
	// params[0x84] word, AnimLayer::SetSpeedMultiplier
	// (@0x5010A0) 0.95f on the params[0x48] node via the
	// local helper; then send -36 {2, 0x30} to the
	// parent node (node+0x40). Decrease tail.
	static void State_562D30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84))
			SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		uint32_t buf[2] = { 2, 0x30 };
		SendScript(parent, -36, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5650F0 (method id 0x652, thread Handler_563B10),
	// 0x5650F0-0x565205 ret (objdump; REA pseudocode for
	// the raw nested-list read). Purpose: marker 0x7E on
	// the params[0x24] node, its params[0x35C] = 1; marker
	// 0x12A on the Cache node; _86A250(0x5E, {elem,
	// Cache params[0x1FC]}) on the parent node, elem =
	// element 4 (native byte offset Size<<4 with the
	// list(entity) element size 1 word) of element
	// [parent params[0x24]] of the Cache params[0x528]
	// list(list(entity)) (Global[203]/Global[65]
	// PerformOperation(10) modelling of the native raw
	// [[outer+4]+4][index*size*4] then [data+size<<4]
	// reads); saved bail; send -14 {1} to the
	// params[0x24] node (saved bail); marker 0x23 on it
	// and its params+0x108..110 words written back with
	// the middle word replaced by 7.0f ([0x9B3B9C] bits).
	// Decrease tail (call + ret).
	static void State_5650F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (Node* const target24 = ParamNode(node, 0x24))
			target24->_86B4B0(0x7e);
		SetParamWord(ParamNode(node, 0x24), 0x35c, 1);
		const uint32_t outerWord = ParamWord(CacheScriptNode, 0x528);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x12a);
		auto listElem = [](DataType* listType, const uint32_t listWord, const int index) -> uint32_t {
			uint32_t elementWord = 0;
			if (listType && listWord)
			{
				int elemIndex = index;
				int* getParams[3] = { (int*)&elementWord, &elemIndex, (int*)&listWord };
				listType->PerformOperation(10, getParams);
			}
			return elementWord;
		};
		DataType* const outerType = (DataType*)GlobalScriptsArray[203];
		DataType* const innerType = (DataType*)GlobalScriptsArray[65];
		const uint32_t innerWord = listElem(outerType, outerWord, (int)ParamWord(parent, 0x24));
		uint32_t buf[2] = { listElem(innerType, innerWord, 4), ParamWord(CacheScriptNode, 0x1fc) };
		if (parent)
			parent->_86A250(0x5e, buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t sendBuf[1] = { 1 };
			SendScript(ParamNode(node, 0x24), -14, sendBuf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const target24 = ParamNode(node, 0x24);
		const uint32_t w108 = ParamWord(target24, 0x108);
		const uint32_t w110 = ParamWord(target24, 0x110);
		if (target24)
			target24->_86B4B0(0x23);
		const float seven = 7.0f;
		SetParamWord(target24, 0x108, w108);
		SetParamWord(target24, 0x10c, *reinterpret_cast<const uint32_t*>(&seven));
		SetParamWord(target24, 0x110, w110);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5659C0 (method id 0x653, thread Handler_56BE20),
	// 0x5659C0-0x5659DA jmp Decrease tail (objdump). Purpose:
	// send -59 (null) (@0x869E60) to the parent node
	// (node+0x40). Decrease tail.
	static void State_5659C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		SendScript(parent, -59, nullptr);
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Normal_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"0", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1648, (char*)"false", 0);
		inst->AddMember(0x1649, (char*)"false", 0);
		inst->AddMember(0x164a, (char*)"false", 0);
		inst->AddMember(0x164b, (char*)"0", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x164d, nullptr, 0);
		inst->AddMember(0x164e, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x164f, (char*)"false", 0);
		inst->AddMember(0x1650, (char*)"false", 0);
		inst->AddMember(0x1651, nullptr, 0);
		inst->AddMember(0x1652, (char*)"false", 0);
		inst->AddMember(0x1653, nullptr, 0);
		inst->AddMember(0x1654, nullptr, 0);
		inst->AddMember(0x13cb, (char*)"70.000000", 0);
		inst->AddMember(0x13cc, (char*)"25.000000", 0);
		inst->AddMember(0x13cd, (char*)"45.000000", 0);
		inst->AddMember(0x1655, nullptr, 0);
		inst->AddMember(0x1656, nullptr, 0);
		inst->AddMember(0x1657, nullptr, 0);
		inst->AddMember(0x1658, nullptr, 0);
		inst->AddMember(0x1659, (char*)"false", 0);
		//  field_60 = Handler_55CB50 (native ctor store).
		inst->SetField60(&Handler_55CB50);

		//  Method registration extracted from native ctor
		//  (99 methods; park handlers + states above).
		inst->AddMethod(0x11E, &Handler_55CB50, &State_55CD30);
		inst->AddMethod(0x13A, &Handler_55CB50, &State_55CBD0);
		inst->AddMethod(0x13C, &Handler_55CB50, &State_55CCD0);
		inst->AddMethod(0x218, &Handler_56BE20, &State_565C90);
		inst->AddMethod(0x218, &Handler_56A170, &State_562890);
		inst->AddMethod(0x21B, &Handler_55CB50, &State_55CE00);
		inst->AddMethod(0x250, &Handler_56A170, &State_56A670);
		inst->AddMethod(0x2E5, &Handler_55CB50, &State_566790);
		inst->AddMethod(0x2ED, &Handler_567270, &State_55E890);
		inst->AddMethod(0x2F0, &Handler_56A170, &State_562CD0);
		inst->AddMethod(0x313, &Handler_56EE80, &State_55DF50);
		inst->AddMethod(0x313, &Handler_567270, &State_5683F0);
		inst->AddMethod(0x313, &Handler_563400, &State_56B550);
		inst->AddMethod(0x313, &Handler_563B10, &State_5703E0);
		inst->AddMethod(0x313, &Handler_56C0A0, &State_56D9A0);
		inst->AddMethod(0x313, &Handler_5667E0, &State_55CF70);
		inst->AddMethod(0x3EF, &Handler_56DB10, &State_55D710);
		inst->AddMethod(0x3EF, &Handler_55D760, &State_55DF00);
		inst->AddMethod(0x3EF, &Handler_5667E0, &State_55CF20);
		inst->AddMethod(0x409, &Handler_56A170, &State_562940);
		inst->AddMethod(0x40A, &Handler_56A170, &State_5628E0);
		inst->AddMethod(0x40B, &Handler_56A170, &State_56B2B0);
		inst->AddMethod(0x40C, &Handler_56A170, &State_56B400);
		inst->AddMethod(0x40D, &Handler_56A170, &State_56AFC0);
		inst->AddMethod(0x40E, &Handler_56A170, &State_56B160);
		inst->AddMethod(0x413, &Handler_5685F0, &State_55FAD0);
		inst->AddMethod(0x413, &Handler_568960, &State_55FBD0);
		inst->AddMethod(0x41D, &Handler_567270, &State_55EA20);
		inst->AddMethod(0x41E, &Handler_55F040, &State_568480);
		inst->AddMethod(0x583, &Handler_567270, &State_568390);
		inst->AddMethod(0x586, &Handler_567270, &State_5683C0);
		inst->AddMethod(0x588, &Handler_56A170, &State_5623E0);
		inst->AddMethod(0x58A, &Handler_56A170, &State_5629D0);
		inst->AddMethod(0x59C, &Handler_55CB50, &State_55CEC0);
		inst->AddMethod(0x59D, &Handler_55CB50, &State_56DA00);
		inst->AddMethod(0x59D, &Handler_563400, &State_570260);
		inst->AddMethod(0x59D, &Handler_563B10, &State_570320);
		inst->AddMethod(0x59D, &Handler_56BE20, &State_570500);
		inst->AddMethod(0x59D, &Handler_56C0A0, &State_56D860);
		inst->AddMethod(0x59D, &Handler_56A170, &State_570000);
		inst->AddMethod(0x59E, &Handler_563400, &State_563AD0);
		inst->AddMethod(0x59E, &Handler_563B10, &State_563DD0);
		inst->AddMethod(0x59E, &Handler_56BE20, &State_56C040);
		inst->AddMethod(0x59E, &Handler_56C0A0, &State_56D910);
		inst->AddMethod(0x59E, &Handler_56A170, &State_56A4F0);
		inst->AddMethod(0x5AA, &Handler_5685F0, &State_55FB90);
		inst->AddMethod(0x5AA, &Handler_569D80, &State_562360);
		inst->AddMethod(0x5AD, &Handler_567270, &State_55E860);
		inst->AddMethod(0x5AD, &Handler_55F040, &State_55F630);
		inst->AddMethod(0x5AE, &Handler_56BE20, &State_5659E0);
		inst->AddMethod(0x5AE, &Handler_56B620, &State_565210);
		inst->AddMethod(0x5AE, &Handler_56A170, &State_5624D0);
		inst->AddMethod(0x5AF, &Handler_56B620, &State_5652A0);
		inst->AddMethod(0x5AF, &Handler_565360, &State_5658A0);
		inst->AddMethod(0x5B0, &Handler_5685F0, &State_55FB50);
		inst->AddMethod(0x5B0, &Handler_569D80, &State_562380);
		inst->AddMethod(0x5B0, &Handler_56C0A0, &State_56D950);
		inst->AddMethod(0x5B1, &Handler_567270, &State_55E600);
		inst->AddMethod(0x5B1, &Handler_568960, &State_55FC80);
		inst->AddMethod(0x5B1, &Handler_561370, &State_561C60);
		inst->AddMethod(0x5B1, &Handler_563B10, &State_563E20);
		inst->AddMethod(0x5B6, &Handler_56A170, &State_5701F0);
		inst->AddMethod(0x5BD, &Handler_5685F0, &State_55F670);
		inst->AddMethod(0x5BD, &Handler_569D80, &State_561EA0);
		inst->AddMethod(0x5BD, &Handler_56BE20, &State_565CC0);
		inst->AddMethod(0x5DB, &Handler_5685F0, &State_55FBB0);
		inst->AddMethod(0x5DD, &Handler_5685F0, &State_5688C0);
		inst->AddMethod(0x5DF, &Handler_56A170, &State_562D90);
		inst->AddMethod(0x5E0, &Handler_56A170, &State_570180);
		inst->AddMethod(0x5E3, &Handler_56A170, &State_570110);
		inst->AddMethod(0x5EA, &Handler_567270, &State_568350);
		inst->AddMethod(0x5EA, &Handler_569D80, &State_562300);
		inst->AddMethod(0x5EF, &Handler_56A170, &State_56AE50);
		inst->AddMethod(0x5F7, &Handler_56DB10, &State_56ED20);
		inst->AddMethod(0x5F7, &Handler_55D760, &State_56ED70);
		inst->AddMethod(0x5F7, &Handler_56EE80, &State_56FF60);
		inst->AddMethod(0x5F7, &Handler_567270, &State_568440);
		inst->AddMethod(0x5F7, &Handler_569D80, &State_56A110);
		inst->AddMethod(0x5F7, &Handler_5667E0, &State_56DAC0);
		inst->AddMethod(0x60F, &Handler_56BE20, &State_56C070);
		inst->AddMethod(0x60F, &Handler_56A170, &State_56ADE0);
		inst->AddMethod(0x612, &Handler_56A170, &State_562B00);
		inst->AddMethod(0x624, &Handler_55CB50, &State_55CE80);
		inst->AddMethod(0x63D, &Handler_569D80, &State_561E50);
		inst->AddMethod(0x642, &Handler_5685F0, &State_56FFB0);
		inst->AddMethod(0x644, &Handler_56A170, &State_56AEE0);
		inst->AddMethod(0x645, &Handler_56A170, &State_562470);
		inst->AddMethod(0x647, &Handler_56A170, &State_56AD70);
		inst->AddMethod(0x649, &Handler_56BE20, &State_5705B0);
		inst->AddMethod(0x64A, &Handler_5667E0, &State_55CF90);
		inst->AddMethod(0x64B, &Handler_5667E0, &State_55D370);
		inst->AddMethod(0x64C, &Handler_55D760, &State_56EDC0);
		inst->AddMethod(0x64D, &Handler_56A170, &State_562A30);
		inst->AddMethod(0x64E, &Handler_56A170, &State_562BA0);
		inst->AddMethod(0x64F, &Handler_56A170, &State_562C10);
		inst->AddMethod(0x650, &Handler_56A170, &State_562C70);
		inst->AddMethod(0x651, &Handler_56A170, &State_562D30);
		inst->AddMethod(0x652, &Handler_563B10, &State_5650F0);
		inst->AddMethod(0x653, &Handler_56BE20, &State_5659C0);

		//  Local registration (118 locals in native order).
		inst->AddLocal(&Handler_55CB50, tINTEGER);
		inst->AddLocal(&Handler_5667E0, tTRUTH);
		inst->AddLocal(&Handler_5667E0, tEntity);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tQUATERNION);
		inst->AddLocal(&Handler_5667E0, tNUMBER);
		inst->AddLocal(&Handler_5667E0, tQUATERNION);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tQUATERNION);
		inst->AddLocal(&Handler_56DB10, tINTEGER);
		inst->AddLocal(&Handler_56DB10, tINTEGER);
		inst->AddLocal(&Handler_56DB10, tINTEGER);
		inst->AddLocal(&Handler_56DB10, tNUMBER);
		inst->AddLocal(&Handler_56DB10, tQUATERNION);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tNUMBER);
		inst->AddLocal(&Handler_55D760, tINTEGER);
		inst->AddLocal(&Handler_55D760, tEntity);
		inst->AddLocal(&Handler_55D760, tVECTOR);
		inst->AddLocal(&Handler_55D760, tTRUTH);
		inst->AddLocal(&Handler_55D760, tNUMBER);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tEntity);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tQUATERNION);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tQUATERNION);
		inst->AddLocal(&Handler_55B6D0, nullptr);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_55DF70, tTRUTH);
		inst->AddLocal(&Handler_55DF70, tTRUTH);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_567270, tQUATERNION);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_567270, tTRUTH);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_55F040, tNUMBER);
		inst->AddLocal(&Handler_55F040, tINTEGER);
		inst->AddLocal(&Handler_5685F0, tVECTOR);
		inst->AddLocal(&Handler_5685F0, tINTEGER);
		inst->AddLocal(&Handler_5685F0, tTRUTH);
		inst->AddLocal(&Handler_5685F0, tINTEGER);
		inst->AddLocal(&Handler_568960, tVECTOR);
		inst->AddLocal(&Handler_568960, tINTEGER);
		inst->AddLocal(&Handler_568960, tNUMBER);
		inst->AddLocal(&Handler_568960, tTRUTH);
		inst->AddLocal(&Handler_568960, tNUMBER);
		inst->AddLocal(&Handler_568960, tTRUTH);
		inst->AddLocal(&Handler_568960, tVECTOR);
		inst->AddLocal(&Handler_568960, tVECTOR);
		inst->AddLocal(&Handler_568960, tTRUTH);
		inst->AddLocal(&Handler_561370, tTRUTH);
		inst->AddLocal(&Handler_561370, tVECTOR);
		inst->AddLocal(&Handler_569D80, tVECTOR);
		inst->AddLocal(&Handler_569D80, tTRUTH);
		inst->AddLocal(&Handler_56A170, tINTEGER);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_56A170, tEntity);
		inst->AddLocal(&Handler_56A170, tEntity);
		inst->AddLocal(&Handler_56A170, tINTEGER);
		inst->AddLocal(&Handler_56A170, tTRUTH);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tINTEGER);
		inst->AddLocal(&Handler_56A170, tQUATERNION);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tTRUTH);
		inst->AddLocal(&Handler_563400, tEntity);
		inst->AddLocal(&Handler_563400, tVECTOR);
		inst->AddLocal(&Handler_563400, tVECTOR);
		inst->AddLocal(&Handler_563400, tNUMBER);
		inst->AddLocal(&Handler_563B10, tVECTOR);
		inst->AddLocal(&Handler_563B10, tEntity);
		inst->AddLocal(&Handler_56B620, tINTEGER);
		inst->AddLocal(&Handler_56B620, tEntity);
		inst->AddLocal(&Handler_56B620, tNUMBER);
		inst->AddLocal(&Handler_56B620, tNUMBER);
		inst->AddLocal(&Handler_56B620, tEntity);
		inst->AddLocal(&Handler_565360, tVECTOR);
		inst->AddLocal(&Handler_565360, tEntity);
		inst->AddLocal(&Handler_565360, tNUMBER);
		inst->AddLocal(&Handler_565360, tEntity);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56BE20, tEntity);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56C0A0, tTRUTH);
		inst->AddLocal(&Handler_56C0A0, tTRUTH);
		inst->AddLocal(&Handler_56C0A0, tEntity);
		inst->AddLocal(&Handler_56C0A0, tTRUTH);
		inst->AddLocal(&Handler_56C0A0, tEntity);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tNUMBER);
		//  All 20 thread-handler bodies and 99 paired states
		//  ported (native addresses in the Handler_/State_
		//  names above; AdjustStackSize values are the native
		//  state-0 pushes where recorded in the comments).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Normal_Move_ctrl::Create();