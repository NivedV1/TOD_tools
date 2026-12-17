class Conveyor_root : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (Cache params+0x274 dispatch walk in
	//  State_6333E0 / Local_634430 state 0). Null guards are
	//  port-side (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: raw parameter word at a byte offset (null-safe).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: clear the list(entity) word at a params offset via
	//  GlobalScriptsArray[65] operation 3 (clear) with the repo
	//  pointer-array convention (bd807ca), as in Helper_6322E0's
	//  params+0x4C reset (@0x632350 / @0x632F70). Null guards are
	//  port-side.
	static void ParamEntityListClear(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			listType->PerformOperation(3, pp);
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
		}
	}

	//  Purpose: count of the list(entity) word at a params offset
	//  (raw [storage+8] / elemSizeDwords, GlobalScriptsArray[65]
	//  +0x24; camera_sound_ctrl RawListCount precedent), used by
	//  Helper_6322E0's success tail.
	static int ParamEntityListCount(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (elemSize == 0)
			return 0;
		const uint32_t storageWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!storageWord || storageWord < 0x1000000)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	//  Purpose: advance step of the native @0x629A10 pair helper
	//  (tutorial_ctrl AdvancePair_629A10 precedent): pair[0] =
	//  pair[1], or pair[1]->m_NextSibling when pair[1] is named
	//  "NodeCursor" (native tSTRING PerformOperation(1) against the
	//  literal at 0x9C0204); a null/invalid node yields 0.
	static void AdvancePair_629A10(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input || (uintptr_t)input < 0x1000000)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: push an entity word into the list(entity) word at a
	//  params offset via GlobalScriptsArray[65] operation 9
	//  (push_back), repo pointer-array convention (bd807ca).
	static void PushEntityToList65(Node* node, int byteOffset, Node* value)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		if (!type || !listWord)
			return;
		int* pp[2] = {(int*)(uintptr_t)value, (int*)&listWord};
		type->PerformOperation(9, pp);
		node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
	}

	//  Purpose: push a float into the list word at a params offset via
	//  GlobalScriptsArray[18] operation 9 (push_back), used by the
	//  conveyor builder's params+0x50 / params+0x58 lists.
	static void PushFloatToList18(Node* node, int byteOffset, float value)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const type = (DataType*)GlobalScriptsArray[18];
		if (!type || !listWord)
			return;
		int* pp[2] = {(int*)&value, (int*)&listWord};
		type->PerformOperation(9, pp);
		node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
	}

	//  Purpose: clear the list word at a params offset via
	//  GlobalScriptsArray[18] operation 3 (clear).
	static void ClearList18(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const type = (DataType*)GlobalScriptsArray[18];
		if (!type || !listWord)
			return;
		int* pp[1] = {(int*)&listWord};
		type->PerformOperation(3, pp);
		node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
	}

	//  Purpose: native raw list element word (element base at
	//  [[listWord+4]+4], element size at [type+0x24]) following the
	//  repo std::vector<char> list-storage convention
	//  (default_lightEmitters RawListElemWord65).
	static uint32_t RawListElemWord(DataType* type, const uint32_t listWord, const int index)
	{
		if (!type || !listWord || listWord < 0x1000000 || index < 0)
			return 0;
		const int strideWords = *(const int*)((const char*)type + 0x24);
		if (strideWords <= 0)
			return 0;
		auto* list = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
		const size_t strideBytes = (size_t)strideWords * sizeof(uint32_t);
		if (((size_t)index + 1) * strideBytes > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * strideBytes);
	}

	static float RawListElemFloat(DataType* type, const uint32_t listWord, const int index)
	{
		const uint32_t word = RawListElemWord(type, listWord, index);
		return *(const float*)&word;
	}

	//  Purpose: direct script send (@869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args)
	//  (database_mission_specific SendScript_869E60 precedent).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  native computes sinf(x) in ST0). Copied from bird_aictrl
	//  Helper_465AA0 (camera_system precedent): sign/fold by pi,
	//  tiny-angle shortcut, else sign * r * poly(r^2).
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
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via the
	//  sine leaf above (bird_aictrl Helper_4659A0 precedent).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: conveyor path builder @0x6322E0 (called by the
	//  0x13A state): fills the mover point list at params+0x4C and
	//  the point/angle lists at params+0x50 / params+0x58, then
	//  writes the success flag to *out (1 only when the mover list
	//  is non-empty) and sets the traverse distance (25.0 when
	//  params+0x14 is set, else 10000.0). Two paths are selected by
	//  params+0x10 (0 = path A @0x632305, non-zero = path B
	//  @0x632EEC). Path A walks the "DynamicMovers" children,
	//  tracking the nearest/farthest mover (params+0x1C / +0x20),
	//  the span (params+0x68) and a steering direction
	//  (params+0x5C..0x64). Path B takes the "RotationPoint" pivot
	//  (params+0x24), its world position (params+0x40), pushes the
	//  movers and evenly distributes the angles. Every saved-
	//  callstack check bails like the native [thread+0x3C] tests.
	//  Null guards are port-side (the native dereferences unchecked).
	static void Helper_6322E0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		*out = 0;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int off) -> float { return *(const float*)&params[off / sizeof(uint32_t)]; };
		auto setParamF = [&](int off, float v) { params[off / sizeof(uint32_t)] = *(const uint32_t*)&v; };

		const float paramsC = paramF(0xC);

		if (params[0x10 / sizeof(uint32_t)] == 0)
		{
			//  Path A @0x632305.
			float minDist = 100000.0f;   //  [esp+0xAC] = @0x9B3B70
			float maxDist = -100000.0f;  //  [esp+0xB0] = @0x9C0560
			float lastLen = 0.0f;        //  [esp+0xB4]
			float acc = 0.0f;            //  [esp+0xC0]

			node->_86B4B0(0xB);
			ParamEntityListClear(node, 0x4C);
			int findArgs[2] = {0, (int)(uintptr_t)"DynamicMovers"};
			node->FindNode_Impl(findArgs);
			if (thread && thread->HasCallStackRef())
				return;
			Node* const found = findArgs[0] ? (Node*)(uintptr_t)findArgs[0] : node;
			if (found)
			{
				uint32_t pair[2] = {0, (uint32_t)(uintptr_t)found->m_FirstChild};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				AdvancePair_629A10(pair);
				Node* cursor = (Node*)(uintptr_t)pair[0];
				if (thread && thread->HasCallStackRef())
					return;
				Vector4f startPos(0.0f, 0.0f, 0.0f, 0.0f);
				if (cursor)
					cursor->GetWorldPos(startPos);
				node->_86B4B0(8);
				setParamF(0x28, startPos.x);
				setParamF(0x2C, startPos.y);
				setParamF(0x30, startPos.z);
				if (thread && thread->HasCallStackRef())
					return;
				while (cursor)
				{
					node->_86B4B0(0xB);
					PushEntityToList65(node, 0x4C, cursor);
					Vector4f childPos(0.0f, 0.0f, 0.0f, 0.0f);
					cursor->GetWorldPos(childPos);
					const float dx = childPos.x - paramF(0x28);
					const float dy = childPos.y - paramF(0x2C);
					const float dz = childPos.z - paramF(0x30);
					if (thread && thread->HasCallStackRef())
						return;
					const float dist = sqrtf(dx * dx + dy * dy + dz * dz) / paramsC;
					if (dist < minDist)
					{
						node->_86B4B0(5);
						params[0x1C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cursor;
						minDist = dist;
					}
					if (dist > maxDist)
					{
						node->_86B4B0(6);
						params[0x20 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cursor;
						maxDist = dist;
						lastLen = dist;
						int backArgs[2] = {0, (int)(uintptr_t)"Back_Pivot"};
						cursor->FindNode_Impl(backArgs);
						if (thread && thread->HasCallStackRef())
							return;
						if (backArgs[0])
						{
							Node* const back = (Node*)(uintptr_t)backArgs[0];
							Vector4f backPos(0.0f, 0.0f, 0.0f, 0.0f);
							Vector4f curPos(0.0f, 0.0f, 0.0f, 0.0f);
							back->GetWorldPos(backPos);
							cursor->GetWorldPos(curPos);
							const float bx = backPos.x - curPos.x;
							const float by = backPos.y - curPos.y;
							const float bz = backPos.z - curPos.z;
							lastLen = sqrtf(bx * bx + by * by + bz * bz);
							if (thread && thread->HasCallStackRef())
								return;
						}
					}
					if (paramsC == 2.0f)
					{
						node->_86B4B0(0xE);
						PushFloatToList18(node, 0x58, acc);
						node->_86B4B0(0xC);
						PushFloatToList18(node, 0x50, acc);
						acc += 0.362f;  //  @0x9C0540
					}
					else
					{
						node->_86B4B0(0xE);
						PushFloatToList18(node, 0x58, dist);
						node->_86B4B0(0xC);
						PushFloatToList18(node, 0x50, dist);
					}
					pair[1] = (uint32_t)(uintptr_t)cursor->m_NextSibling;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					AdvancePair_629A10(pair);
					if (thread && thread->HasCallStackRef())
						return;
					cursor = (Node*)(uintptr_t)pair[0];
				}
			}

			//  @0x6329D2: direction and span from the farthest mover.
			Node* const farNode = ParamNode(node, 0x20);
			Vector4f farPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (farNode)
				farNode->GetWorldPos(farPos);
			float dx = farPos.x - paramF(0x28);
			float dy = farPos.y - paramF(0x2C);
			float dz = farPos.z - paramF(0x30);
			const float spread = maxDist - minDist;
			lastLen = lastLen / paramsC;
			node->_86B4B0(0x10);
			setParamF(0x68, spread + lastLen);
			node->_86B4B0(0xF);
			const float invSpread = 1.0f / spread;   //  @0x9B33EC = 1.0
			setParamF(0x5C, dx * invSpread);
			setParamF(0x60, dy * invSpread);
			setParamF(0x64, dz * invSpread);
			if (paramsC == 2.0f)
			{
				node->_86B4B0(0xB);
				const int count = ParamEntityListCount(node, 0x4C);
				const float step = (float)(count - 1) * 0.362f;
				node->_86B4B0(0x10);
				setParamF(0x68, step + lastLen);
				const float len2 = dx * dx + dy * dy + dz * dz;
				if (len2 != 0.0f)
				{
					const float invLen = 1.0f / sqrtf(len2);
					dx *= invLen;
					dy *= invLen;
					dz *= invLen;
				}
				node->_86B4B0(0xF);
				setParamF(0x5C, dx * paramsC);
				setParamF(0x60, dy * paramsC);
				setParamF(0x64, dz * paramsC);
			}
		}
		else
		{
			//  Path B @0x632EEC.
			int findArgs[2] = {0, (int)(uintptr_t)"RotationPoint"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread && thread->HasCallStackRef())
				return;
			Node* const rotation = (Node*)(uintptr_t)findArgs[0];
			Vector4f rotPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (rotation)
				rotation->GetWorldPos(rotPos);
			node->_86B4B0(0xA);
			setParamF(0x40, rotPos.x);
			setParamF(0x44, rotPos.y);
			setParamF(0x48, rotPos.z);
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(0xB);
			ParamEntityListClear(node, 0x4C);
			int dynArgs[2] = {0, (int)(uintptr_t)"DynamicMovers"};
			node->FindNode_Impl(dynArgs);
			if (thread && thread->HasCallStackRef())
				return;
			Node* const dyn = (Node*)(uintptr_t)dynArgs[0];
			if (dyn)
			{
				uint32_t pair[2] = {0, (uint32_t)(uintptr_t)dyn->m_FirstChild};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				AdvancePair_629A10(pair);
				Node* cursor = (Node*)(uintptr_t)pair[0];
				if (thread && thread->HasCallStackRef())
					return;
				if (cursor)
				{
					Vector4f cursorPos(0.0f, 0.0f, 0.0f, 0.0f);
					cursor->GetWorldPos(cursorPos);
					node->_86B4B0(0xF);
					float dx = cursorPos.x - paramF(0x40);
					float dy = cursorPos.y - paramF(0x44);
					float dz = cursorPos.z - paramF(0x48);
					setParamF(0x5C, dx);
					setParamF(0x60, dy);
					setParamF(0x64, dz);
					if (thread && thread->HasCallStackRef())
						return;
					float conv[6] = {0.0f, 0.0f, 0.0f, dx, dy, dz};
					if (rotation)
						rotation->ConvertDirectionFromWorldSpace((int*)conv);
					node->_86B4B0(0xF);
					setParamF(0x5C, conv[0]);
					setParamF(0x60, conv[1]);
					setParamF(0x64, conv[2]);
					if (thread && thread->HasCallStackRef())
						return;
					for (;;)
					{
						node->_86B4B0(0xB);
						PushEntityToList65(node, 0x4C, cursor);
						pair[1] = (uint32_t)(uintptr_t)cursor->m_NextSibling;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						AdvancePair_629A10(pair);
						cursor = (Node*)(uintptr_t)pair[0];
						if (thread && thread->HasCallStackRef())
							return;
						if (!cursor)
							break;
					}
				}
			}
			node->_86B4B0(0xB);
			const int count = ParamEntityListCount(node, 0x4C);
			const float invCount = 1.0f / (float)count;   //  @0x9B33EC
			node->_86B4B0(0xC);
			ClearList18(node, 0x50);
			for (int i = 0; i <= count - 1; ++i)
			{
				const float angle = (float)i * invCount * 3.1415927f * 0.5f;  //  @0x9C051C * @0x9B37C8
				node->_86B4B0(0xC);
				PushFloatToList18(node, 0x50, angle);
				node->_86B4B0(0xE);
				PushFloatToList18(node, 0x58, invCount);
			}
			node->_86B4B0(0x10);
			setParamF(0x68, 1.5707964f);  //  @0x9BE5A8 = pi/2
		}

		node->_86B4B0(0xB);
		if (ParamEntityListCount(node, 0x4C) == 0)
			return;
		node->SetTraverseDistance(params[0x14 / sizeof(uint32_t)] != 0 ? 25.0f : 10000.0f);
		*out = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x634EE0, objdump;
	//  the linear dump mis-decodes the preceding jump table, so
	//  this was read with a targeted objdump): journals 0x12 on
	//  the current node, sets params+0x70 = 1, runs the conveyor
	//  builder Helper_6322E0, and on its success flag installs
	//  the Handler_633360 -> Local_634430 transition pair
	//  (@0x48CE10, field_4=0) with dummy GlobalScriptsArray[261]
	//  ([0xA3BBB8]). Ends with DecreaseStateMessageCount.
	static void State_634EE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x12);
			node->m_Parameters[0x70 / sizeof(uint32_t)] = 1;
			int built = 0;
			Helper_6322E0(thread, &built);
			if (built != 0)
			{
				thread->StoreMethodInformation(&Handler_633360, 0, &Local_634430,
				                               node, (Scriptbaked*)GlobalScriptsArray[261]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x633420, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x633420 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_633420(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35D (@0x6333E0, objdump):
	//  journals 0x14 on the current node and copies the Cache
	//  params+0x274 node's params+0x04 word into this node's
	//  params+0x78, then the DecreaseStateMessageCount tail.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_6333E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
		if (node && node->m_Parameters && cache274 && cache274->m_Parameters)
		{
			node->_86B4B0(0x14);
			node->m_Parameters[0x78 / sizeof(uint32_t)] =
				cache274->m_Parameters[0x04 / sizeof(uint32_t)];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x633360 (field_60; Adjust(1) park
	//  variant): state 0 reserves 1 slot then parks; states 1/2
	//  gate pop(2) with a one-slot decrement on the pop paths;
	//  park epilogue writes state 1, Sleeping set / SleepRealTime
	//  clear, scene time read, deadline -1 (global_prop_list
	//  Handler_688F40 precedent).
	static void Handler_633360(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: s_genericres slot (GlobalScriptsArray[255], two
	//  entity words) ReturnNew (@0x87AE70) / Delete (@0x87AE10) /
	//  Clone (@0x87AD80) modelling for Local_634430's slot 9,
	//  following camera_sound_ctrl and database_mission_specific
	//  GenericResReturnNew/Delete/CloneInto. The slot is not nulled
	//  by native Delete; the port zeroes it after freeing (frame is
	//  dead either way).
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	static void GenericResCloneInto(int& slot, const uint32_t* srcWords)
	{
		if (!srcWords)
			return;
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
		{
			buf = new uint32_t[2]();
			slot = (int)(uintptr_t)buf;
		}
		buf[0] = srcWords[0];
		buf[1] = srcWords[1];
	}

	//  Purpose: element count/base of the nested GlobalScriptsArray[403]
	//  list word at the Cache params+0x254 -> +0x40 node's params+0x14
	//  (database_mission_specific List403Elems precedent, strideMul 4):
	//  the inner list word is read at [[listWord+4]+4+scale403*strideMul],
	//  its byte size at +8 divided by the [336] element size gives the
	//  count, and +4 is the inner element buffer.
	static bool List403Elems(const uint32_t listWord, const uint32_t strideMul,
	                         int& count, uint32_t& elemBase, int& scale336)
	{
		count = 0;
		elemBase = 0;
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		const int32_t scale403 = type403 ? *(const int32_t*)((const char*)type403 + 0x24) : 0;
		scale336 = type336 ? *(const int32_t*)((const char*)type336 + 0x24) : 0;
		if (!listWord || listWord < 0x1000000 || scale336 == 0)
			return false;
		const uint32_t midWord = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (midWord < 0x1000000)
			return false;
		const uint32_t strideWord = *(const uint32_t*)(uintptr_t)(midWord + 4 + (uint32_t)scale403 * strideMul);
		if (strideWord < 0x1000000)
			return false;
		count = (int)(*(const uint32_t*)(uintptr_t)(strideWord + 8)) / scale336;
		elemBase = *(const uint32_t*)(uintptr_t)(strideWord + 4);
		return elemBase != 0;
	}

	//  Purpose: engine helper @0x633430 (cdecl (thread, float* delta),
	//  called only from Local_634430's speed tail): advances every
	//  entity of the conveyor mover list (params+0x4C) along the point
	//  list (params+0x50) by 'delta', wraps the angle into
	//  [0, params+0x68), stores it back into the angle list
	//  (params+0x58, list operation 0xB) and places the entity:
	//  position mode (params+0x10 == 0) sets world pos to
	//  params+0x28 + direction(params+0x5C..0x64) * angle; orientation
	//  mode rotates the direction by the angle (half-angle quaternion
	//  composed twice), converts it through the params+0x24 pivot,
	//  sets world pos to the params+0x40 pivot + rotated direction and
	//  composes the pivot orientation with the angle into SetOrient.
	//  When the angle wrapped it sends -4 with the mover to the Cache
	//  params+0x254 node's params+0x54 script. The orientation-mode
	//  body is a slot-accurate transliteration of the native frame
	//  (S(0xNN) is the float slot at native [esp+0xNN], in Ghidra's
	//  naming order); every saved-callstack exit matches [thread+0x3C].
	static void Helper_633430(ScriptThread* thread, float* delta)
	{
		Node* const context = ScriptThread::CurrentScriptNode;
		if (!context || !context->m_Parameters || !delta)
			return;
		uint32_t* const params = context->m_Parameters;
		DataType* const type65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		auto paramF = [&](int off) -> float {
			return *(const float*)&params[off / sizeof(uint32_t)];
		};

		context->_86B4B0(0xB);
		const int last = ParamEntityListCount(context, 0x4C) - 1;
		if (last < 0)
			return;

		for (int i = 0; i <= last; ++i)
		{
			context->_86B4B0(0xB);
			Node* const mover = (Node*)(uintptr_t)RawListElemWord(type65, params[0x4C / sizeof(uint32_t)], i);
			context->_86B4B0(0xC);
			float angle = RawListElemFloat(type18, params[0x50 / sizeof(uint32_t)], i) + *delta;
			const float spacing = paramF(0x68);
			while (angle >= spacing)
				angle -= spacing;
			context->_86B4B0(0xE);
			const bool wrapped = RawListElemFloat(type18, params[0x58 / sizeof(uint32_t)], i) > angle;
			context->_86B4B0(0xE);
			{
				uint32_t listWord = params[0x58 / sizeof(uint32_t)];
				if (type18 && listWord)
				{
					int* pp[3] = {&i, (int*)&angle, (int*)&listWord};
					type18->PerformOperation(0xB, pp);
				}
				params[0x58 / sizeof(uint32_t)] = listWord;
			}

			const float paramsC = paramF(0xC);
			if (params[0x10 / sizeof(uint32_t)] == 0)
			{
				//  Position mode @0x633585.
				float pos[4] = {
					paramF(0x5C) * angle + paramF(0x28),
					paramF(0x60) * angle + paramF(0x2C),
					paramF(0x64) * angle + paramF(0x30),
					0.0f};
				if (mover)
					mover->SetWorldPos((int*)pos);
				if (thread && thread->HasCallStackRef())
					return;
			}
			else
			{
				//  Orientation mode @0x6337EA.
				float st[0x340 / sizeof(uint32_t)] = {};
				auto S = [&](int off) -> float& { return st[off / sizeof(uint32_t)]; };
				Node* const rotNode = ParamNode(context, 0x24);

				S(0x148) = 0.0f - angle;
				if (0.0f < paramsC || paramsC == 0.0f)
					S(0x148) = angle;
				S(0x338) = S(0x148) * -0.5f;   //  @0x9B3B50
				S(0x144) = params[0x5C / sizeof(uint32_t)];
				S(0x140) = params[0x60 / sizeof(uint32_t)];
				S(0x13c) = params[0x64 / sizeof(uint32_t)];
				S(0x33c) = Helper_4659A0(S(0x338));   //  cos
				S(0x1c) = Helper_465AA0(S(0x338));    //  sin
				S(0x330) = S(0x1c);
				S(0x1c0) = S(0x144);
				S(0x1bc) = S(0x140);
				S(0x1b8) = S(0x13c);
				S(0x220) = 0.0f;
				S(0x334) = 0.0f;
				S(0x214) = S(0x33c);
				S(0x328) = S(0x33c);
				S(0x218) = 0.0f;
				S(0x32c) = 0.0f;
				S(0x1b4) = 0.0f;
				S(0x2d4) = S(0x144);
				S(0x2d0) = S(0x140);
				S(0x2cc) = S(0x13c);
				S(0x2c8) = 0.0f;
				S(0x274) = 1.0f / sqrtf(S(0x330) * S(0x330) + S(0x33c) * S(0x33c) + 0.0f + 0.0f);
				S(0x200) = S(0x274) * 0.0f;
				S(0x1fc) = S(0x330) * S(0x274);
				S(0x1f8) = S(0x274) * 0.0f;
				S(0x274) = S(0x33c) * S(0x274);
				S(0x2f4) = 0.0f - S(0x200);
				S(0x2f0) = 0.0f - S(0x1fc);
				S(0x2ec) = 0.0f - S(0x1f8);
				S(0x27c) = S(0x2f0) * 0.0f;
				S(0x280) = S(0x2f4) * 0.0f;
				S(0x278) = S(0x2ec) * 0.0f;
				S(0x270) = S(0x274) * S(0x144);
				S(0x26c) = S(0x140) * S(0x274);
				S(0x268) = S(0x13c) * S(0x274);
				S(0x264) = 0.0f;
				S(0xa0) = 0.0f;
				S(0x314) = S(0x270) + S(0x280) + (S(0x13c) * S(0x2f0) - S(0x2ec) * S(0x140));
				S(0x310) = S(0x26c) + S(0x27c) + (S(0x2ec) * S(0x144) - S(0x13c) * S(0x2f4));
				S(0x30c) = S(0x268) + S(0x278) + (S(0x140) * S(0x2f4) - S(0x2f0) * S(0x144));
				S(0x308) = S(0x274) * 0.0f - (S(0x144) * S(0x2f4) + S(0x13c) * S(0x2ec) + S(0x140) * S(0x2f0));
				S(0x250) = S(0x33c) * S(0x314);
				S(0x24c) = S(0x310) * S(0x33c);
				S(0x248) = S(0x30c) * S(0x33c);
				S(0x2c4) = S(0x308) * 0.0f;
				S(0x2c0) = S(0x308) * S(0x330);
				S(0x2bc) = S(0x308) * 0.0f;
				S(0x2b8) = S(0x33c);
				S(0x110) = S(0x33c);
				S(0x338) = S(0x330) * S(0x314);
				S(0x304) = S(0x2c4) + S(0x250) + (S(0x310) * 0.0f - S(0x30c) * S(0x330));
				S(0x300) = S(0x2c0) + S(0x24c) + (S(0x30c) * 0.0f - S(0x314) * 0.0f);
				S(0x2f8) = S(0x308) * S(0x33c) - (S(0x314) * 0.0f + S(0x30c) * 0.0f + S(0x310) * S(0x330));
				S(0x2fc) = S(0x2bc) + S(0x248) + (S(0x338) - S(0x310) * 0.0f);
				S(0x244) = S(0x308);
				S(0x21c) = S(0x330);
				S(0x1f4) = S(0x274);
				S(0x144) = S(0x304);
				S(0x140) = S(0x300);
				S(0x13c) = S(0x2fc);
				S(0x11c) = S(0x2c4);
				S(0x118) = S(0x2c0);
				S(0x114) = S(0x2bc);
				S(0xfc) = S(0x304);
				S(0xf8) = S(0x300);
				S(0xf4) = S(0x2fc);
				S(0xf0) = S(0x2f8);
				S(0xec) = S(0x280);
				S(0xe8) = S(0x27c);
				S(0xe4) = S(0x278);
				S(0xe0) = S(0x274);
				S(0xcc) = S(0x250);
				S(0xc8) = S(0x24c);
				S(0xc4) = S(0x248);
				S(0xc0) = S(0x308);
				S(0xac) = S(0x270);
				S(0xa8) = S(0x26c);
				S(0xa4) = S(0x268);
				float conv[6] = {0.0f, 0.0f, 0.0f, S(0x304), S(0x300), S(0x2fc)};
				if (rotNode)
					rotNode->ConvertDirectionToWorldSpace((int*)conv);
				S(0x38) = conv[0];
				S(0x34) = conv[1];
				S(0x30) = conv[2];
				S(0x128) = S(0x38);
				S(0x124) = S(0x34);
				S(0x120) = S(0x30);
				if (thread && thread->HasCallStackRef())
					return;
				S(0x210) = params[0x40 / sizeof(uint32_t)];
				S(0x230) = S(0x38);
				S(0x22c) = S(0x34);
				S(0x228) = S(0x30);
				S(0x224) = 0.0f;
				S(0x204) = 0.0f;
				S(0xdc) = S(0x38);
				S(0xd8) = S(0x34);
				S(0x20c) = params[0x44 / sizeof(uint32_t)];
				S(0xd4) = S(0x30);
				S(0x290) = S(0x38) + S(0x210);
				S(0x208) = params[0x48 / sizeof(uint32_t)];
				S(0xd0) = 0.0f;
				S(0x28c) = S(0x34) + S(0x20c);
				S(0x288) = S(0x30) + S(0x208);
				S(0x1e4) = 0.0f;
				S(0x284) = 0.0f;
				S(0xb0) = 0.0f;
				S(0x1f0) = S(0x210);
				S(0x1ec) = S(0x20c);
				S(0x1e8) = S(0x208);
				S(0xbc) = S(0x290);
				S(0xb8) = S(0x28c);
				S(0xb4) = S(0x288);
				S(0x60) = S(0x290);
				S(0x5c) = S(0x28c);
				S(0x58) = S(0x288);
				float setpos[4] = {S(0x60), S(0x5c), S(0x58), S(0x248)};
				if (mover)
					mover->SetWorldPos((int*)setpos);
				if (thread && thread->HasCallStackRef())
					return;
				Orientation orient;
				if (rotNode)
					rotNode->GetOrient(orient);
				S(0x2a0) = orient.w;
				S(0x29c) = orient.x;
				S(0x298) = orient.y;
				S(0x294) = orient.z;
				S(0x2b4) = 0.0f;
				S(0x2ac) = 0.0f;
				S(0x2b0) = S(0x1c);
				S(0x2a8) = S(0x33c);
				S(0x2e4) = 0.0f;
				S(0x2dc) = 0.0f;
				S(0x2d8) = S(0x33c);
				S(0x2e0) = S(0x1c);
				S(0x18c) = S(0x29c) * S(0x33c);
				S(0x188) = S(0x298) * S(0x33c);
				S(0x190) = S(0x33c) * S(0x2a0);
				S(0x170) = S(0x294) * 0.0f;
				S(0x16c) = S(0x1c) * S(0x294);
				S(0x168) = S(0x294) * 0.0f;
				S(0x164) = S(0x33c);
				S(0x324) = S(0x170) + S(0x190) + (S(0x29c) * 0.0f - S(0x298) * S(0x1c));
				S(0x318) = S(0x33c) * S(0x294) - (S(0x298) * 0.0f + S(0x1c) * S(0x29c) + S(0x2a0) * 0.0f);
				S(0x320) = S(0x16c) + S(0x18c) + (S(0x298) * 0.0f - S(0x2a0) * 0.0f);
				S(0x70) = S(0x33c);
				S(0x31c) = S(0x168) + S(0x188) + (S(0x1c) * S(0x2a0) - S(0x29c) * 0.0f);
				S(0x33c) = S(0x1c) * S(0x2a0);
				S(0x184) = S(0x294);
				S(0x180) = S(0x324);
				S(0x17c) = S(0x320);
				S(0x178) = S(0x31c);
				S(0x174) = S(0x318);
				S(0x9c) = S(0x190);
				S(0x98) = S(0x18c);
				S(0x94) = S(0x188);
				S(0x90) = S(0x294);
				S(0x7c) = S(0x170);
				S(0x78) = S(0x16c);
				S(0x74) = S(0x168);
				S(0x48) = S(0x324);
				S(0x44) = S(0x320);
				S(0x40) = S(0x31c);
				S(0x3c) = S(0x318);
				Orientation outOrient;
				outOrient.w = S(0x48);
				outOrient.x = S(0x44);
				outOrient.y = S(0x40);
				outOrient.z = S(0x3c);
				if (mover)
					mover->SetOrient(outOrient);
			}

			if (wrapped)
			{
				Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
				if (cache254)
				{
					uint32_t moverWord = (uint32_t)(uintptr_t)mover;
					SendScript_869E60(ParamNode(cache254, 0x54), -4, &moverWord);
					if (thread && thread->HasCallStackRef())
						return;
				}
			}
		}
	}

	//  Purpose: conveyor mover local @0x634430 (9 registered
	//  locals spanning 17 stack dwords: three tVECTOR at 0-2 / 3-5 /
	//  6-8, an s_genericres at 9, tEntity at 10, tVECTOR at 11-13,
	//  tINTEGER at 14, tNUMBER at 15, tINTEGER at 16; jump table
	//  @0x634EB8 states 0..9 = 634471, 634501, 634532 x2, 6346BA,
	//  634755, 634B05, 634B98, 6348A8, 634E3B). State 0 reserves 17
	//  slots, ReturnNews slot 9, journals 0x13, sets the params+0x74
	//  speed from the Cache params+0x274 node's params+0x04 minus
	//  params+0x78 (x0.01) and snapshots the node world pos into
	//  slots 0-2; then the gates (pop(1)/pop(3)/pop(4..9)) run the
	//  steering: slot 3-5 direction from Common+0x84 (or a speed
	//  refresh), converted to world space into slots 6-8, the mover
	//  scan over the [403] list clones each element into slot 9 and
	//  stores its world pos delta in slots 11-13, converts that into
	//  slots 6-8 and, when it lies in the (-0.75..0.75, -40..40) box,
	//  triggers global script 0x523 on the mover's property 0x698.
	//  When the point index overflows, the speed tail splits
	//  params+0x74 by params+0x68 and calls Helper_633430.
	//  All saved-callstack exits, the stack-17 pop tail and the
	//  frame-wait epilogue match the native shape. Null guards are
	//  port-side (native dereferences unchecked).
	static void Local_634430(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		auto slot = [&](int index) -> int& { return thread->CurrentLocalSlot(index); };
		auto slotF = [&](int index) -> float { return *(const float*)&thread->CurrentLocalSlot(index); };
		auto setSlotF = [&](int index, float value) { thread->CurrentLocalSlot(index) = *(const int*)&value; };
		auto paramF = [&](int off) -> float {
			return params ? *(const float*)&params[off / sizeof(uint32_t)] : 0.0f;
		};
		auto setParamF = [&](int off, float value) {
			if (params)
				params[off / sizeof(uint32_t)] = *(const uint32_t*)&value;
		};
		auto popTail = [&]() {
			GenericResDelete(slot(9));
			for (int i = 0; i < 17; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto frameWaitTail = [&]() {
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetFrameWait((thread->IsSceneTimeSynced()
				? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		//  Gate @0x48E8F0: returns false when the thread popped (pop tail)
		//  or resumed a new method (plain return), true to fall into the body.
		auto gateContinue = [&](int gateIndex) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			if (result == 1)
				return false;
			return true;
		};

		int state = (int)thread->GetCurrentStackElement()->m_Current;
		for (;;)
		{
			switch (state)
			{
			case 0:
			{
				thread->AdjustStackSize(17);
				GenericResReturnNew(slot(9));
				if (node && node->m_Parameters)
				{
					Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
					const int base = (cache274 && cache274->m_Parameters)
						? (int)cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
					node->_86B4B0(0x13);
					const float speed = (float)(base - (int)node->m_Parameters[0x78 / sizeof(uint32_t)]) * 0.01f;  //  @0x9B342C
					setParamF(0x74, speed);
					Vector4f worldPos;
					node->GetWorldPos(worldPos);
					setSlotF(0, worldPos.x);
					setSlotF(1, worldPos.y);
					setSlotF(2, worldPos.z);
				}
				state = 1;
				continue;
			}

			case 1:
				if (!gateContinue(1))
					return;
				frameWaitTail();
				return;

			case 2:
			case 3:
				if (!gateContinue(3))
					return;
				if (params && params[0x18 / sizeof(uint32_t)] != 0)
				{
					Node* const common84 = ParamNode(CommonScriptNode, 0x84);
					Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
					if (common84)
						common84->GetWorldPos(wp);
					setSlotF(3, wp.x - slotF(0));
					setSlotF(4, wp.y - slotF(1));
					setSlotF(5, wp.z - slotF(2));
					state = 4;
					continue;
				}
				if (node && node->m_Parameters)
				{
					Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
					const int base = (cache274 && cache274->m_Parameters)
						? (int)cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
					const int diff = base - (int)node->m_Parameters[0x78 / sizeof(uint32_t)];
					node->_86B4B0(0x13);
					setParamF(0x74, (float)diff * 0.01f);
				}
				state = 10;
				continue;

			case 4:
			{
				if (!gateContinue(4))
					return;
				slot(4) = 0;
				float conv[6] = {0.0f, 0.0f, 0.0f, slotF(3), 0.0f, slotF(5)};
				if (node)
					node->ConvertDirectionToWorldSpace((int*)conv);
				setSlotF(6, conv[0]);
				setSlotF(7, conv[1]);
				setSlotF(8, conv[2]);
				state = 5;
				continue;
			}

			case 5:
				if (!gateContinue(5))
					return;
				{
					const float vx = slotF(6);
					if (vx > 1.1f || vx < -1.1f)   //  @0x9B4A80 / @0x9C0564
					{
						if (node)
						{
							node->_86B4B0(0x13);
							setParamF(0x74, paramF(0x74) + Scene::TimePassed);   //  @0xA3DCC4
						}
					}
					slot(14) = -1;
					GenericResDelete(slot(9));
					GenericResReturnNew(slot(9));
				}
				state = 12;
				continue;

			case 6:
			{
				if (!gateContinue(6))
					return;
				slot(12) = 0;
				float conv[6] = {0.0f, 0.0f, 0.0f, slotF(11), 0.0f, slotF(13)};
				if (node)
					node->ConvertDirectionToWorldSpace((int*)conv);
				setSlotF(6, conv[0]);
				setSlotF(7, conv[1]);
				setSlotF(8, conv[2]);
				state = 7;
				continue;
			}

			case 7:
			{
				if (!gateContinue(7))
					return;
				const float vx = slotF(6);
				const float vz = slotF(8);
				if (vx < 0.75f && vx > -0.75f && vz > -40.0f && vz < 40.0f)   //  @0x9B397C/@0x9BF75C/@0x9BF510/@0x9BF514
				{
					Node* const mover = (Node*)(uintptr_t)(uint32_t)slot(10);
					if (mover)
					{
						int prop = 0;
						mover->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop);
						Node* const target = (Node*)(uintptr_t)(uint32_t)prop;
						if (target)
							target->TriggerGlobalScript(0x523, nullptr);
					}
					state = 8;
				}
				else
				{
					//  Native out-of-range exit goes straight to the scan.
					state = 12;
				}
				continue;
			}

			case 8:
				if (!gateContinue(8))
					return;
				state = 12;
				continue;

			case 9:
				if (!gateContinue(9))
					return;
				frameWaitTail();
				return;

			case 10:
			{
				//  Speed tail @0x634DE5.
				if (!node || !node->m_Parameters)
				{
					state = 9;
					continue;
				}
				const float frames = paramF(0x74) / paramF(0x68);
				setSlotF(15, frames);
				const int whole = (int)frames;
				slot(16) = whole;
				setSlotF(15, (float)whole * paramF(0x68));
				node->_86B4B0(0x13);
				float delta = paramF(0x74) - slotF(15);
				setParamF(0x74, delta);
				ScriptThread::CurrentScriptNode = node;
				Helper_633430(thread, &delta);
				state = 9;
				continue;
			}

			case 12:
			{
				//  Mover scan @0x6348CA.
				bool toSpeedTail = false;
				for (;;)
				{
					Node* const listNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
					if (listNode)
						listNode->_86B4B0(4);
					slot(14) += 1;
					int count = 0;
					uint32_t elemBase = 0;
					int scale336 = 0;
					List403Elems(ParamWord(listNode, 0x14), 4, count, elemBase, scale336);
					if (!(slot(14) < count))
					{
						toSpeedTail = true;
						break;
					}
					GenericResDelete(slot(9));
					const uint32_t* srcWords = elemBase
						? (const uint32_t*)(uintptr_t)(elemBase + (uint32_t)(scale336 * slot(14)) * 4)
						: nullptr;
					GenericResCloneInto(slot(9), srcWords);
					const uint32_t* buf = (const uint32_t*)(uintptr_t)(uint32_t)slot(9);
					if (!buf || buf[0] == 0)
						continue;
					slot(10) = (int)buf[0];
					Node* const mover = (Node*)(uintptr_t)buf[0];
					Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
					mover->GetWorldPos(wp);
					setSlotF(11, wp.x - slotF(0));
					setSlotF(12, wp.y - slotF(1));
					setSlotF(13, wp.z - slotF(2));
					state = 6;
					break;
				}
				if (toSpeedTail)
					state = 10;
				continue;
			}

			default:
				popTail();
				return;
			}
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Conveyor_root", "Node", false, true);

		inst->AddMember(0x373, (char*)"23", 0);
		inst->AddMember(0x12c1, (char*)"2.000000", 0);
		inst->AddMember(0x12c2, (char*)"false", 0);
		inst->AddMember(0x12c3, (char*)"true", 0);
		inst->AddMember(0x12c4, (char*)"false", 0);
		inst->AddMember(0x12c5, nullptr, 0);
		inst->AddMember(0x12c6, nullptr, 0);
		inst->AddMember(0x12c7, nullptr, 0);
		inst->AddMember(0x12c8, nullptr, 0);
		inst->AddMember(0x12c9, nullptr, 0);
		inst->AddMember(0x12ca, nullptr, 0);
		inst->AddMember(0x12cb, nullptr, 0);
		inst->AddMember(0x12cc, nullptr, 0);
		inst->AddMember(0x12cd, nullptr, 0);
		inst->AddMember(0x12ce, nullptr, 0);
		inst->AddMember(0x12cf, nullptr, 0);
		inst->AddMember(0x12d0, nullptr, 0);
		inst->AddMember(0x12d1, nullptr, 0);
		inst->AddMember(0x12d2, (char*)"false", 0);
		inst->AddMember(0x12d3, (char*)"0.000000", 0);
		inst->AddMember(0x12d4, (char*)"0", 0);
		inst->AddMember(0x12d5, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//  *(inst+0x60) = @0x633360 (objdump @0x634F8B).
		inst->SetField60(&Handler_633360);

		//  Method registrations in Create @0x635123-0x63514F
		//  (objdump): 0x13A (thread @633360, state @634EE0), 0x1E7
		//  (@633360/@633420), 0x35D (@633360/@6333E0).
		inst->AddMethod(0x13a, &Handler_633360, &State_634EE0);
		inst->AddMethod(0x1e7, &Handler_633360, &State_633420);
		inst->AddMethod(0x35d, &Handler_633360, &State_6333E0);

		//  Local registrations in Create (objdump): (@633360,
		//  tINTEGER [0xA3CEB8]) and nine (@634430, ...) slots:
		//  tVECTOR x3 [0xA3CEB4], GlobalScriptsArray[255]
		//  s_genericres [0xA3BBA0], tEntity [0xA3CEE0], tVECTOR,
		//  tINTEGER, tNUMBER [0xA3CEC0], tINTEGER.
		inst->AddLocal(&Handler_633360, tINTEGER);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Local_634430, tEntity);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, tINTEGER);
		inst->AddLocal(&Local_634430, tNUMBER);
		inst->AddLocal(&Local_634430, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Conveyor_root::Create();
