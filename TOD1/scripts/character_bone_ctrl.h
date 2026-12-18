class character_bone_ctrl : public Scriptbaked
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
		//  Registry check (pointer comparisons only): stale script-held node
		//  pointers are freed memory whose m_Parameters can alias other
		//  allocations (observed heap-use-after-free under ASan).
		if (!Node::IsLiveRegisteredNode(node) || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (Node::IsLiveRegisteredNode(node) && node->m_Parameters)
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

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  character_player_ai copy).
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
	//  sine leaf above (character_player_ai copy).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	// Locate the inline bone record used by animation initialization and
	// updates. The returned storage remains valid until the list is resized.
	static uint32_t* BoneListElemPtr(const uint32_t listWord, const int index)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[179];
		if (!type || type->TypeId != DataType::TYPE_LIST)
			return nullptr;
		return (uint32_t*)static_cast<ListType*>(type)->ReadElementAddress(listWord, index);
	}

	//  Purpose: first word of a bone-list element (the node word
	//  stored at elem+0 by Helper_514740) via the same chain.
	static uint32_t BoneListElemWord(const uint32_t listWord, const int index)
	{
		uint32_t* const elem = BoneListElemPtr(listWord, index);
		return elem ? elem[0] : 0;
	}

	// Count live inline bone records in the controller params+0x0C list.
	static int BoneListCount(const uint32_t listWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[179];
		if (!type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		int count = 0;
		uint32_t handle = listWord;
		int* args[] = { &count, (int*)&handle };
		type->PerformOperation(5, args);
		return count;
	}

	//  Purpose: read one float word of a bone element struct at a
	//  byte offset (native reads elem+off directly).
	static float BoneElemFloat(const uint32_t* elem, const int byteOff)
	{
		if (!elem)
			return 0.0f;
		float f;
		const uint32_t bits = *(const uint32_t*)((const char*)elem + byteOff);
		std::memcpy(&f, &bits, sizeof(f));
		return f;
	}

	//  Purpose: write one float word of a bone element struct.
	static void BoneElemSetFloat(uint32_t* elem, const int byteOff, const float value)
	{
		if (!elem)
			return;
		uint32_t bits;
		std::memcpy(&bits, &value, sizeof(bits));
		*(uint32_t*)((char*)elem + byteOff) = bits;
	}

	//  Purpose: bone index lookup helper @0x5146A0 (called from
	//  Helper_515130 with (thread, &idxSlot)): marker 2 here;
	//  PerformOperation(7) (type GlobalScriptsArray[216]) on
	//  {*idxSlot, params[0x10] list} -- find-by-key; when the
	//  result index is > -1: marker 2 twice, PerformOperation(7)
	//  again on the same pair, then PerformOperation(4) on
	//  {foundIndex, params[0x10] list} (set current).
	static void Helper_5146A0(ScriptThread*, int* idxSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !idxSlot)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		node->_86B4B0(2);
		int found = *idxSlot;
		{
			int idxCopy = found;
			uint32_t word = ParamWord(node, 0x10);
			// index(x): output, search value, list handle.
			int searchValue = idxCopy;
			int* pp[3] = { &idxCopy, &searchValue, (int*)&word };
			if (type216)
				type216->PerformOperation(7, pp);
			found = idxCopy;
		}
		if (found > -1)
		{
			node->_86B4B0(2);
			node->_86B4B0(2);
			int idxCopy = *idxSlot;
			uint32_t word = ParamWord(node, 0x10);
			// index(x): output, search value, list handle.
			int searchValue = idxCopy;
			int* pp[3] = { &idxCopy, &searchValue, (int*)&word };
			if (type216)
				type216->PerformOperation(7, pp);
			int found2 = idxCopy;
			uint32_t word2 = ParamWord(node, 0x10);
			int* pp4[2] = { &found2, (int*)&word2 };
			if (type216)
				type216->PerformOperation(4, pp4);
		}
	}

	//  Purpose: bone element push helper @0x514740 (called from
	//  Helper_5148B0 with cfg {index, namePtr, floatBits, flag}):
	//  allocate a zeroed element struct (@0x87AE70 modelled as a
	//  local zeroed array), FindNode_Impl (@0x88EB60) on this node
	//  for cfg name -> elem[0]; when no saved callstack and the
	//  found node is nonzero: zero elem[1..6] and elem[9], set
	//  elem[7] = cfg[2], elem[8] = cfg[3]; marker 1 here;
	//  PerformOperation(11) (type GlobalScriptsArray[179]) push
	//  {cfg[0], elem words, params[0x0C] list}; free the temp
	//  (@0x87AE10 modelled, slot not nulled as native).
	static void Helper_514740(ScriptThread* thread, const uint32_t* cfg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !cfg)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[179];
		uint32_t elemWords[16] = { 0 };
		{
			int findBuf[2] = { 0, (int)cfg[1] };
			node->FindNode_Impl(findBuf);
			elemWords[0] = (uint32_t)findBuf[0];
		}
		if (!thread->HasSavedCallStack() && elemWords[0] != 0)
		{
			for (int i = 1; i <= 6; ++i)
				elemWords[i] = 0;
			elemWords[9] = 0;
			elemWords[7] = cfg[2];
			elemWords[8] = cfg[3];
			node->_86B4B0(1);
			if (listType)
			{
				int idx = (int)cfg[0];
				uint32_t word = ParamWord(node, 0xc);
				int* pp[3] = { &idx, (int*)elemWords, (int*)&word };
				listType->PerformOperation(11, pp);
			}
		}
	}

	//  Purpose: bone list build helper @0x5148B0 (called from
	//  Handler_514CC0 state 0 and State_514F90 with (thread,
	//  &outSlot)): allocate temp element slot (@0x87AE70 modelled
	//  local, freed at the end via @0x87AE10 model); *slot = 0,
	//  slot[9] = 0; marker 1 here; PerformOperation(3) clear of
	//  the params[0x0C] list (type GlobalScriptsArray[179]);
	//  PerformOperation(9) placeholder pushes looped
	//  Common-params[0x29C] times (marker 1 each); Helper_514740
	//  for (0,"Head",5.0f),(1,"Neck",5.0f),(2,"L Clavicle",5.0f),
	//  (3,"R Clavicle",5.0f),(8,"R UpperArm",5.0f),
	//  (5,"Spine3",10.0f),(6,"Spine2",10.0f),(7,"Spine1",10.0f),
	//  (4,"Bip",5.0f) with flag word 1, each gated on no saved
	//  callstack; marker 2 + PerformOperation(3) clear of the
	//  type-216 [0xA3BB04] params[0x10] list (native buffer word
	//  is the list slot; modelled on params[0x10] word); marker 3;
	//  GetZeroVector (@0x487F70) -> params[0x14]/[0x18]/[0x1C] =
	//  vec[0..2]; marker 6 + params[0x28] = 0; marker 7 +
	//  params[0x2C] = 0; marker 8 + params[0x30] = 0; FindNode
	//  "Head" -> params[0x3C] (marker 0xB first); when no saved
	//  callstack: FindNode "Bip" -> params[0x40] (marker 0xC
	//  first); when still no saved callstack *outSlot = 1.
	static void Helper_5148B0(ScriptThread* thread, int* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[179];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		uint32_t elemWords[16] = { 0 };
		elemWords[0] = 0;
		elemWords[9] = 0;
		node->_86B4B0(1);
		if (listType)
		{
			uint32_t word = ParamWord(node, 0xc);
			int* pp3[1] = { (int*)&word };
			listType->PerformOperation(3, pp3);
		}
		{
			const int count = (int)ParamWord(CommonScriptNode, 0x29c);
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(1);
				if (listType)
				{
					uint32_t word = ParamWord(node, 0xc);
					int* pp9[2] = { (int*)elemWords, (int*)&word };
					static_cast<ListType*>(listType)->AppendElementWords(word, (const int*)elemWords);
				}
			}
		}
		struct BoneCfg { int idx; const char* name; float value; };
		static const BoneCfg kBones[] = {
			{ 0, "Head", 5.0f }, { 1, "Neck", 5.0f }, { 2, "L Clavicle", 5.0f },
			{ 3, "R Clavicle", 5.0f }, { 8, "R UpperArm", 5.0f },
			{ 5, "Spine3", 10.0f }, { 6, "Spine2", 10.0f }, { 7, "Spine1", 10.0f },
			{ 4, "Bip", 5.0f },
		};
		for (const auto& bone : kBones)
		{
			if (thread->HasSavedCallStack())
				break;
			const float value = bone.value;
			uint32_t cfg[4] = {
				(uint32_t)bone.idx,
				(uint32_t)(uintptr_t)bone.name,
				*reinterpret_cast<const uint32_t*>(&value),
				1,
			};
			ScriptThread::CurrentScriptNode = node;
			Helper_514740(thread, cfg);
		}
		if (!thread->HasSavedCallStack())
		{
			node->_86B4B0(2);
			if (type216)
			{
				uint32_t word = ParamWord(node, 0x10);
				int* pp3[1] = { (int*)&word };
				type216->PerformOperation(3, pp3);
			}
			node->_86B4B0(3);
			{
				Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
				tBuiltin->GetZeroVector(vec);
				SetParamWord(node, 0x14, *reinterpret_cast<const uint32_t*>(&vec.x));
				SetParamWord(node, 0x18, *reinterpret_cast<const uint32_t*>(&vec.y));
				SetParamWord(node, 0x1c, *reinterpret_cast<const uint32_t*>(&vec.z));
			}
			node->_86B4B0(6);
			SetParamWord(node, 0x28, 0);
			node->_86B4B0(7);
			SetParamWord(node, 0x2c, 0);
			node->_86B4B0(8);
			SetParamWord(node, 0x30, 0);
			{
				int findBuf[2] = { 0, (int)(uintptr_t)"Head" };
				node->FindNode_Impl(findBuf);
				node->_86B4B0(0xb);
				SetParamWord(node, 0x3c, (uint32_t)findBuf[0]);
			}
			if (!thread->HasSavedCallStack())
			{
				int findBuf[2] = { 0, (int)(uintptr_t)"Bip" };
				node->FindNode_Impl(findBuf);
				node->_86B4B0(0xc);
				SetParamWord(node, 0x40, (uint32_t)findBuf[0]);
				if (!thread->HasSavedCallStack() && outSlot)
					*outSlot = 1;
			}
		}
	}

	//  Purpose: bone element arm helper @0x515130 (called from the
	//  mode helpers with (thread, {index, floatBits})): index
	//  lookup via Helper_5146A0; with no saved callstack: marker 1
	//  here + element[index] +0x24 word = 1; marker 1 here +
	//  element[index] +0x1C word = floatBits.
	static void Helper_515130(ScriptThread* thread, const uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters || !pair)
			return;
		int idxSlot = (int)pair[0];
		Helper_5146A0(thread, &idxSlot);
		if (!thread->HasSavedCallStack())
		{
			uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), (int)pair[0]);
			node->_86B4B0(1);
			if (elem)
				*(uint32_t*)((char*)elem + 0x24) = 1;
			node->_86B4B0(1);
			if (elem)
				*(uint32_t*)((char*)elem + 0x1c) = pair[1];
		}
	}

	//  Purpose: mode-on-params[0x28] dispatcher @0x515220 (called
	//  from states 0x646/0x618 after storing params[0x28]): mode 0:
	//  marker 1 here; when element 0's +0x24 word is set
	//  TriggerGlobalScript(0x66E, {0}) (@0x86A340) here; when no
	//  saved callstack: marker 1; when element 1's +0x24 word is
	//  set TriggerGlobalScript(0x66E, {1}) here. Mode 1: arm
	//  {0, 3.0f}. Mode 2: arm {0, 5.0f} then {1, 5.0f} when no
	//  saved callstack. Mode 3: arm {0, 10.0f} then {1, 10.0f}
	//  when no saved callstack. (Helper_515130 arms.)
	static void Helper_515220(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		const uint32_t mode = ParamWord(node, 0x28);
		if (mode == 0)
		{
			node->_86B4B0(1);
			{
				uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), 0);
				if (elem && *(const uint32_t*)((const char*)elem + 0x24) != 0)
				{
					uint32_t buf[1] = { 0 };
					node->TriggerGlobalScript(0x66e, buf);
				}
			}
			if (!thread->HasSavedCallStack())
			{
				ScriptThread::CurrentScriptNode = node;
				node->_86B4B0(1);
				uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), 1);
				if (elem && *(const uint32_t*)((const char*)elem + 0x24) != 0)
				{
					uint32_t buf[1] = { 1 };
					node->TriggerGlobalScript(0x66e, buf);
				}
			}
			return;
		}
		if (mode == 1)
		{
			const float value = 3.0f;
			uint32_t pair[2] = { 0, *reinterpret_cast<const uint32_t*>(&value) };
			Helper_515130(thread, pair);
			return;
		}
		if (mode == 2)
		{
			const float value = 5.0f;
			uint32_t pair[2] = { 0, *reinterpret_cast<const uint32_t*>(&value) };
			Helper_515130(thread, pair);
			if (!thread->HasSavedCallStack())
			{
				uint32_t pair1[2] = { 1, *reinterpret_cast<const uint32_t*>(&value) };
				ScriptThread::CurrentScriptNode = node;
				Helper_515130(thread, pair1);
			}
			return;
		}
		if (mode == 3)
		{
			const float value = 10.0f;
			uint32_t pair[2] = { 0, *reinterpret_cast<const uint32_t*>(&value) };
			Helper_515130(thread, pair);
			if (!thread->HasSavedCallStack())
			{
				uint32_t pair1[2] = { 1, *reinterpret_cast<const uint32_t*>(&value) };
				ScriptThread::CurrentScriptNode = node;
				Helper_515130(thread, pair1);
			}
		}
	}

	//  Purpose: "try trigger" step of Helper_5153D0 (native
	//  inlined block): marker 1 here; when element[idx]'s +0x24
	//  word is set TriggerGlobalScript(0x66E, {idx}) on this node.
	static void BoneTryTrigger(ScriptThread* thread, Node* node, const int idx)
	{
		if (!node)
			return;
		node->_86B4B0(1);
		uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), idx);
		if (elem && *(const uint32_t*)((const char*)elem + 0x24) != 0)
		{
			uint32_t buf[1] = { (uint32_t)idx };
			node->TriggerGlobalScript(0x66e, buf);
		}
		(void)thread;
	}

	//  Purpose: mode-on-params[0x2C] dispatcher @0x5153D0 (called
	//  from states 0x646/0x66F): each step journals marker 1 here
	//  before its element check (BoneTryTrigger) and bails on a
	//  saved callstack. Mode 0: trigger 2, 3, 7; then when
	//  params[0x30] != 1: trigger 6, 5. Mode 1: trigger 2, 3, 0, 1;
	//  marker 6 + params[0x28] = 0; arm {7,5.0f}, {6,5.0f},
	//  {5,5.0f}. Mode 2: trigger 7; when params[0x30] == 1 arm
	//  {3,5.0f} and return; else trigger 6, 5 then arm {3,5.0f}.
	//  Mode 3: like mode 2 with arm {2,5.0f}. Mode 4: marker 6 +
	//  params[0x28] = 3; arm {0,10.0f}, {1,10.0f}; trigger 7; when
	//  params[0x30] != 1 trigger 6, 5; arm {2,5.0f}, {3,5.0f}.
	static void Helper_5153D0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		auto arm = [&](const int idx, const float value) {
			uint32_t pair[2] = { (uint32_t)idx, *reinterpret_cast<const uint32_t*>(&value) };
			ScriptThread::CurrentScriptNode = node;
			Helper_515130(thread, pair);
		};
		const uint32_t mode = ParamWord(node, 0x2c);
		if (mode == 0)
		{
			BoneTryTrigger(thread, node, 2);
			if (!thread->HasSavedCallStack())
			{
				BoneTryTrigger(thread, node, 3);
				if (!thread->HasSavedCallStack())
				{
					BoneTryTrigger(thread, node, 7);
					if (!thread->HasSavedCallStack() && ParamWord(node, 0x30) != 1)
					{
						BoneTryTrigger(thread, node, 6);
						if (!thread->HasSavedCallStack())
							BoneTryTrigger(thread, node, 5);
					}
				}
			}
			return;
		}
		if (mode == 1)
		{
			BoneTryTrigger(thread, node, 2);
			if (!thread->HasSavedCallStack())
			{
				BoneTryTrigger(thread, node, 3);
				if (!thread->HasSavedCallStack())
				{
					BoneTryTrigger(thread, node, 0);
					if (!thread->HasSavedCallStack())
					{
						BoneTryTrigger(thread, node, 1);
						if (!thread->HasSavedCallStack())
						{
							node->_86B4B0(6);
							SetParamWord(node, 0x28, 0);
							arm(7, 5.0f);
							if (!thread->HasSavedCallStack())
							{
								arm(6, 5.0f);
								if (!thread->HasSavedCallStack())
									arm(5, 5.0f);
							}
						}
					}
				}
			}
			return;
		}
		if (mode == 2)
		{
			BoneTryTrigger(thread, node, 7);
			if (!thread->HasSavedCallStack())
			{
				if (ParamWord(node, 0x30) == 1)
				{
					arm(3, 5.0f);
					return;
				}
				BoneTryTrigger(thread, node, 6);
				if (!thread->HasSavedCallStack())
				{
					BoneTryTrigger(thread, node, 5);
					if (!thread->HasSavedCallStack())
						arm(3, 5.0f);
				}
			}
			return;
		}
		if (mode == 3)
		{
			BoneTryTrigger(thread, node, 7);
			if (!thread->HasSavedCallStack())
			{
				if (ParamWord(node, 0x30) == 1)
				{
					arm(2, 5.0f);
					return;
				}
				BoneTryTrigger(thread, node, 6);
				if (!thread->HasSavedCallStack())
				{
					BoneTryTrigger(thread, node, 5);
					if (!thread->HasSavedCallStack())
						arm(2, 5.0f);
				}
			}
			return;
		}
		if (mode == 4)
		{
			node->_86B4B0(6);
			SetParamWord(node, 0x28, 3);
			arm(0, 10.0f);
			if (!thread->HasSavedCallStack())
			{
				arm(1, 10.0f);
				if (!thread->HasSavedCallStack())
				{
					BoneTryTrigger(thread, node, 7);
					if (!thread->HasSavedCallStack())
					{
						if (ParamWord(node, 0x30) != 1)
						{
							BoneTryTrigger(thread, node, 6);
							if (!thread->HasSavedCallStack())
								BoneTryTrigger(thread, node, 5);
						}
						if (!thread->HasSavedCallStack())
						{
							arm(2, 5.0f);
							if (!thread->HasSavedCallStack())
								arm(3, 5.0f);
						}
					}
				}
			}
		}
	}

	//  Purpose: mode-on-params[0x30] dispatcher @0x515C20 (called
	//  from states 0x646/0x5A8): mode 0: trigger 4; when no saved
	//  callstack and params[0x2C] != 1: trigger 6, then 5 (saved
	//  bail between). Mode 1: when the params[0x64] node's
	//  params[0x14] != 7: marker 8 here + params[0x30] = 0, return;
	//  else arm {4,5.0f}; when no saved callstack and
	//  params[0x2C] != 1: arm {6,5.0f}, {5,5.0f}. Mode 3: arm
	//  {4,-1.0f}; when no saved callstack: marker 1, element 4
	//  +0x20 word = 3, marker 1, element 4 position words
	//  +0x10/14/18 = GetZeroVector (@0x487F70), marker 4,
	//  params[0x20] = 0, SendScript(-14, {1}) (@0x869E60) here.
	static void Helper_515C20(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		auto arm = [&](const int idx, const float value) {
			uint32_t pair[2] = { (uint32_t)idx, *reinterpret_cast<const uint32_t*>(&value) };
			ScriptThread::CurrentScriptNode = node;
			Helper_515130(thread, pair);
		};
		const uint32_t mode = ParamWord(node, 0x30);
		if (mode == 0)
		{
			BoneTryTrigger(thread, node, 4);
			if (!thread->HasSavedCallStack() && ParamWord(node, 0x2c) != 1)
			{
				BoneTryTrigger(thread, node, 6);
				if (!thread->HasSavedCallStack())
					BoneTryTrigger(thread, node, 5);
			}
			return;
		}
		if (mode == 1)
		{
			Node* const node100 = ParamNode(node, 0x64);
			if (ParamWord(node100, 0x14) != 7)
			{
				node->_86B4B0(8);
				SetParamWord(node, 0x30, 0);
				return;
			}
			arm(4, 5.0f);
			if (!thread->HasSavedCallStack() && ParamWord(node, 0x2c) != 1)
			{
				arm(6, 5.0f);
				if (!thread->HasSavedCallStack())
					arm(5, 5.0f);
			}
			return;
		}
		if (mode == 3)
		{
			arm(4, -1.0f);
			if (!thread->HasSavedCallStack())
			{
				node->_86B4B0(1);
				uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), 4);
				if (elem)
					*(uint32_t*)((char*)elem + 0x20) = 3;
				node->_86B4B0(1);
				if (elem)
				{
					Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
					tBuiltin->GetZeroVector(vec);
					BoneElemSetFloat(elem, 0x10, vec.x);
					BoneElemSetFloat(elem, 0x14, vec.y);
					BoneElemSetFloat(elem, 0x18, vec.z);
				}
				node->_86B4B0(4);
				SetParamWord(node, 0x20, 0);
				uint32_t buf[1] = { 1 };
				SendScript(node, -14, buf);
			}
		}
	}

	//  Purpose: mode-on-params[0x34] dispatcher @0x515EF0 (called
	//  from state 0x670): when params[0x34] == 0: trigger 5; when
	//  no saved callstack trigger 6; when no saved callstack
	//  trigger 7 (BoneTryTrigger steps).
	static void Helper_515EF0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		if (ParamWord(node, 0x34) != 0)
			return;
		BoneTryTrigger(thread, node, 5);
		if (!thread->HasSavedCallStack())
		{
			BoneTryTrigger(thread, node, 6);
			if (!thread->HasSavedCallStack())
				BoneTryTrigger(thread, node, 7);
		}
	}

	//  Purpose: zero-bone prune helper @0x516000 (called from
	//  State_51CDF0): marker 2 here; iterate i over the
	//  params[0x10] list (count = *(list+8)/scale216): marker 1,
	//  marker 2; elem = params[0x0C]-list element at index
	//  params[0x10]-list[i] (type-179 chain over the type-216
	//  element word); when the position words +0x04/08/0C length
	//  squared >= 0.0001 advance i; else marker 1, marker 2, zero
	//  +0x04/08/0C, marker 1, marker 2, zero +0x10/14/18,
	//  marker 1, marker 2, +0x24 word = 0, marker 2,
	//  PerformOperation(4) (type GlobalScriptsArray[216]) erase
	//  {i, params[0x10] list}; marker 2 each iteration.
	static void Helper_516000(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		auto listElemWord216 = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !type216)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)type216 + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		auto count216 = [&](const uint32_t listWord) -> int {
			if (!listWord || !type216)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)type216 + 0x24);
			return scale ? *(const int*)(uintptr_t)(listWord + 8) / scale : 0;
		};
		node->_86B4B0(2);
		int i = 0;
		const int count = count216(ParamWord(node, 0x10));
		if (count <= 0)
			return;
		do
		{
			node->_86B4B0(1);
			node->_86B4B0(2);
			const int innerIdx = (int)listElemWord216(ParamWord(node, 0x10), i);
			uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), innerIdx);
			const float len2 = [&]() {
				if (!elem)
					return 0.0f;
				const float x = BoneElemFloat(elem, 0x4);
				const float y = BoneElemFloat(elem, 0x8);
				const float z = BoneElemFloat(elem, 0xc);
				return x * x + y * y + z * z;
			}();
			if (len2 >= 0.0001f)
			{
				i += 1;
			}
			else
			{
				node->_86B4B0(1);
				node->_86B4B0(2);
				if (elem)
				{
					BoneElemSetFloat(elem, 0x4, 0.0f);
					BoneElemSetFloat(elem, 0x8, 0.0f);
					BoneElemSetFloat(elem, 0xc, 0.0f);
				}
				node->_86B4B0(1);
				node->_86B4B0(2);
				if (elem)
				{
					BoneElemSetFloat(elem, 0x10, 0.0f);
					BoneElemSetFloat(elem, 0x14, 0.0f);
					BoneElemSetFloat(elem, 0x18, 0.0f);
				}
				node->_86B4B0(1);
				node->_86B4B0(2);
				if (elem)
					*(uint32_t*)((char*)elem + 0x24) = 0;
				node->_86B4B0(2);
				if (type216)
				{
					int idxCopy = i;
					uint32_t word = ParamWord(node, 0x10);
					int* pp[2] = { &idxCopy, (int*)&word };
					type216->PerformOperation(4, pp);
				}
			}
			node->_86B4B0(2);
		} while (i < count216(ParamWord(node, 0x10)));
	}

	//  Purpose: head-bone sway helper @0x5162B0 (installed via the
	//  @0x48F360 trampoline from State_51CDF0 mode 3): marker 1
	//  here; angle = params[0x20] * TimePassed (@0xA3DCC4) * 5.0 *
	//  (params[0x64] node's params[0x48] node's params[0xC+0x80]
	//  float) + element-4 word +0x18 float; wrap angle into
	//  [-2pi, 2pi] (subtract/add 6.2831855 loops); marker 1;
	//  element 4 words +0x10 = 0, +0x14 = 0, +0x18 = angle.
	static void Helper_5162B0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(1);
		Node* const node100 = ParamNode(node, 0x64);
		Node* const node48 = ParamNode(node100, 0x48);
		float rate = 0.0f;
		{
			const uint32_t bits = ParamWord(node48, 0x8c);
			std::memcpy(&rate, &bits, sizeof(rate));
		}
		float own;
		{
			const uint32_t bits = ParamWord(node, 0x20);
			std::memcpy(&own, &bits, sizeof(own));
		}
		uint32_t* const elem4 = BoneListElemPtr(ParamWord(node, 0xc), 4);
		float angle = own * Scene::TimePassed * 5.0f * rate + BoneElemFloat(elem4, 0x18);
		while (angle > 6.2831855f)
			angle -= 6.2831855f;
		while (angle < -6.2831855f)
			angle += 6.2831855f;
		node->_86B4B0(1);
		if (elem4)
		{
			uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), 4);
			BoneElemSetFloat(elem, 0x10, 0.0f);
			BoneElemSetFloat(elem, 0x14, 0.0f);
			BoneElemSetFloat(elem, 0x18, angle);
		}
	}

	//  Purpose: head-tilt helper @0x5163F0 (installed via the
	//  @0x48F360 trampoline from State_51CDF0 mode 1): read the
	//  (x,y) float pair at +0x78/+0x80 of the params[0x64] node's
	//  params[0x48] node's params block, normalize; angle =
	//  acosf(x) (native leaf @0x465C80, libm acosf substituted).
	//  Marker 1 before each of element 4 / 6 zeroing in the
	//  |y| <= 0.2 branch (fStack24 = 0), element 4 +0x14 =
	//  (angle - pi/2) * 0.6 and element 6 +0x14 = -(angle - pi/2)
	//  * 0.25 (then fStack24 *= 0.25) in the y < -0.2 branch, or
	//  the pi/2 - angle mirrors in the y > 0.2 branch; finally
	//  element 5 words +0x10 = 0, +0x14 = fStack24, +0x18 = 0.
	static void Helper_5163F0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const node100 = ParamNode(node, 0x64);
		Node* const node48 = ParamNode(node100, 0x48);
		uint32_t* const params48 = node48 && node48->m_Parameters ? (uint32_t*)node48->m_Parameters : nullptr;
		auto param48Float = [&](const int off) -> float {
			if (!params48)
				return 0.0f;
			float f;
			const uint32_t bits = params48[off / 4];
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		float x = param48Float(0x78);
		float y = param48Float(0x80);
		const float len2 = x * x + y * y;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			x *= inv;
			y *= inv;
		}
		const float angle = acosf(x);
		float stack24 = 0.0f;
		uint32_t* const elem4 = BoneListElemPtr(ParamWord(node, 0xc), 4);
		uint32_t* const elem6 = BoneListElemPtr(ParamWord(node, 0xc), 6);
		uint32_t* const elem5 = BoneListElemPtr(ParamWord(node, 0xc), 5);
		if (y > -0.2f && y <= 0.2f)
		{
			node->_86B4B0(1);
			if (elem4)
			{
				BoneElemSetFloat(elem4, 0x10, 0.0f);
				BoneElemSetFloat(elem4, 0x14, 0.0f);
				BoneElemSetFloat(elem4, 0x18, 0.0f);
			}
			node->_86B4B0(1);
			if (elem6)
			{
				BoneElemSetFloat(elem6, 0x10, 0.0f);
				BoneElemSetFloat(elem6, 0x14, 0.0f);
				BoneElemSetFloat(elem6, 0x18, 0.0f);
			}
			node->_86B4B0(1);
			stack24 = 0.0f;
		}
		else if (y < -0.2f)
		{
			node->_86B4B0(1);
			if (elem4)
			{
				BoneElemSetFloat(elem4, 0x10, 0.0f);
				BoneElemSetFloat(elem4, 0x14, (angle - 1.5707964f) * 0.6f);
				BoneElemSetFloat(elem4, 0x18, 0.0f);
			}
			node->_86B4B0(1);
			stack24 = -(angle - 1.5707964f);
			if (elem6)
			{
				BoneElemSetFloat(elem6, 0x10, 0.0f);
				BoneElemSetFloat(elem6, 0x14, stack24 * 0.25f);
				BoneElemSetFloat(elem6, 0x18, 0.0f);
			}
			node->_86B4B0(1);
			stack24 = stack24 * 0.25f;
		}
		else
		{
			node->_86B4B0(1);
			if (elem4)
			{
				BoneElemSetFloat(elem4, 0x10, 0.0f);
				BoneElemSetFloat(elem4, 0x14, (1.5707964f - angle) * 0.6f);
				BoneElemSetFloat(elem4, 0x18, 0.0f);
			}
			node->_86B4B0(1);
			stack24 = -(1.5707964f - angle);
			if (elem6)
			{
				BoneElemSetFloat(elem6, 0x10, 0.0f);
				BoneElemSetFloat(elem6, 0x14, stack24 * 0.25f);
				BoneElemSetFloat(elem6, 0x18, 0.0f);
			}
			node->_86B4B0(1);
			stack24 = stack24 * 0.25f;
		}
		if (elem5)
		{
			BoneElemSetFloat(elem5, 0x10, 0.0f);
			BoneElemSetFloat(elem5, 0x14, stack24);
			BoneElemSetFloat(elem5, 0x18, 0.0f);
		}
	}

	//  Purpose: direction-to-offset helper @0x516B50 (called from
	//  Helper_51BCF0/Helper_51C650/Helper_51CB30/Helper_51CC00
	//  with a 9-word buffer: [0..2] out, [3..5] world pos copy,
	//  [6..8] target vec): diff = [6..8] - [3..5];
	//  ConvertDirectionFromWorldSpace (@0x88CA20) on this node
	//  converts diff in place (buffer {0,0,0,diff} modelled);
	//  with no saved callstack: when the params[0x64] node's
	//  params[0x68] node's params[0x294] word == 3 and a poll of
	//  prop 4 (@0x869E80) on that node reads 0: recompute diff,
	//  reconvert, negate the result (saved bail returns early);
	//  normalize the direction (zero stays zero), clamp its z
	//  component to >= 0.25; x' = x * invSqrt(x*x+z*z) (or x when
	//  zero), y' = y * invSqrt(z*z+y*y) (or y); out =
	//  {0.04 - y'*0.95, x'*1.1, 0}.
	static void Helper_516B50(ScriptThread* thread, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !buf)
			return;
		float dirX = buf[6] - buf[3];
		float dirY = buf[7] - buf[4];
		float dirZ = buf[8] - buf[5];
		{
			float conv[6] = { 0.0f, 0.0f, 0.0f, dirX, dirY, dirZ };
			node->ConvertDirectionFromWorldSpace((int*)conv);
			dirX = conv[0];
			dirY = conv[1];
			dirZ = conv[2];
		}
		if (!thread->HasSavedCallStack())
		{
			Node* const node100 = ParamNode(node, 0x64);
			Node* const node68 = ParamNode(node100, 0x68);
			const uint32_t word294 = ParamWord(node68, 0x294);
			uint32_t poll4 = 0;
			PollEntityProp_869E80(node68, 4, poll4);
			if (word294 == 3 && poll4 == 0)
			{
				node->_86B4B0(1);
				float d2X = buf[6] - buf[3];
				float d2Y = buf[7] - buf[4];
				float d2Z = buf[8] - buf[5];
				{
					float conv[6] = { 0.0f, 0.0f, 0.0f, d2X, d2Y, d2Z };
					node->ConvertDirectionFromWorldSpace((int*)conv);
					d2X = conv[0];
					d2Y = conv[1];
					d2Z = conv[2];
				}
				if (thread->HasSavedCallStack())
					return;
				dirX = 0.0f - d2X;
				dirY = 0.0f - d2Y;
				dirZ = 0.0f - d2Z;
			}
			const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dirX *= inv;
				dirY *= inv;
				dirZ *= inv;
			}
			if (dirZ < 0.25f)
				dirZ = 0.25f;
			float xPrime;
			if (dirX * dirX + dirZ * dirZ == 0.0f)
				xPrime = dirX;
			else
				xPrime = dirX * (1.0f / sqrtf(dirX * dirX + dirZ * dirZ));
			float yPrime;
			if (dirY * dirY + dirZ * dirZ == 0.0f)
				yPrime = dirY;
			else
				yPrime = dirY * (1.0f / sqrtf(dirZ * dirZ + dirY * dirY));
			buf[0] = (0.0f - yPrime * 0.95f) + 0.04f;
			buf[1] = xPrime * 1.1f;
			buf[2] = 0.0f;
		}
	}

	//  Purpose: neck-chain offset helper @0x51BCF0 (called from
	//  Helper_51CCD0): params[0x2C] == 1: marker 1, zero element 0
	//  rotation words +0x10/14/18, marker 1, zero element 1, return.
	//  params[0x30] == 1: marker 1 x3; sum = elem4.pos + elem6.pos
	//  + elem5.pos (words +0x04/08/0C); marker 1 x2; GetWorldPos
	//  (@0x88CA80) here; Helper_516B50 with buffer {out, worldPos,
	//  params[0x14]/[0x18]/[0x1C]}; elem0 rotation = (out - sum)
	//  * 0.5; saved bail; marker 1 x2; GetWorldPos again;
	//  Helper_516B50 with buffer {out, worldPos.x, half.y,
	//  half.z, params[0x14]/[0x18]/[0x1C]}; elem1 rotation =
	//  (out - sum) * 0.5. Else (params[0x30] != 1): marker 1 x2,
	//  GetWorldPos, Helper_516B50 (same first buffer with
	//  zeroed half words), elem0 = out * 0.5; saved bail;
	//  marker 1 x2, GetWorldPos, Helper_516B50 (second buffer),
	//  elem1 = out * 0.5.
	static void Helper_51BCF0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		auto zeroElemRot = [&](const int idx) {
			uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), idx);
			if (elem)
			{
				BoneElemSetFloat(elem, 0x10, 0.0f);
				BoneElemSetFloat(elem, 0x14, 0.0f);
				BoneElemSetFloat(elem, 0x18, 0.0f);
			}
		};
		auto setElemRot = [&](const int idx, const float rx, const float ry, const float rz) {
			uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), idx);
			if (elem)
			{
				BoneElemSetFloat(elem, 0x10, rx);
				BoneElemSetFloat(elem, 0x14, ry);
				BoneElemSetFloat(elem, 0x18, rz);
			}
		};
		auto runOffset = [&](float* buf) {
			Helper_516B50(thread, buf);
		};
		if (ParamWord(node, 0x2c) == 1)
		{
			node->_86B4B0(1);
			zeroElemRot(0);
			node->_86B4B0(1);
			zeroElemRot(1);
			return;
		}
		if (ParamWord(node, 0x30) == 1)
		{
			node->_86B4B0(1);
			node->_86B4B0(1);
			node->_86B4B0(1);
			uint32_t* const e4 = BoneListElemPtr(ParamWord(node, 0xc), 4);
			uint32_t* const e6 = BoneListElemPtr(ParamWord(node, 0xc), 6);
			uint32_t* const e5 = BoneListElemPtr(ParamWord(node, 0xc), 5);
			const float sumX = BoneElemFloat(e4, 0x4) + BoneElemFloat(e6, 0x4) + BoneElemFloat(e5, 0x4);
			const float sumY = BoneElemFloat(e4, 0x8) + BoneElemFloat(e6, 0x8) + BoneElemFloat(e5, 0x8);
			const float sumZ = BoneElemFloat(e4, 0xc) + BoneElemFloat(e6, 0xc) + BoneElemFloat(e5, 0xc);
			node->_86B4B0(1);
			node->_86B4B0(1);
			Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetWorldPos(wpos);
			float buf[9] = { 0.0f, 0.0f, 0.0f, wpos.x, wpos.y, wpos.z,
			                 0.0f, 0.0f, 0.0f };
			{
				const uint32_t b0 = ParamWord(node, 0x14);
				const uint32_t b1 = ParamWord(node, 0x18);
				const uint32_t b2 = ParamWord(node, 0x1c);
				std::memcpy(&buf[6], &b0, sizeof(float));
				std::memcpy(&buf[7], &b1, sizeof(float));
				std::memcpy(&buf[8], &b2, sizeof(float));
			}
			ScriptThread::CurrentScriptNode = node;
			runOffset(buf);
			const float halfX = (buf[0] - sumX) * 0.5f;
			const float halfY = (buf[1] - sumY) * 0.5f;
			const float halfZ = (buf[2] - sumZ) * 0.5f;
			setElemRot(0, halfX, halfY, halfZ);
			if (thread->HasSavedCallStack())
				return;
			node->_86B4B0(1);
			node->_86B4B0(1);
			Vector4f wpos2(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetWorldPos(wpos2);
			float buf2[9] = { 0.0f, 0.0f, 0.0f, wpos2.x, halfY, halfZ,
			                  0.0f, 0.0f, 0.0f };
			{
				const uint32_t b0 = ParamWord(node, 0x14);
				const uint32_t b1 = ParamWord(node, 0x18);
				const uint32_t b2 = ParamWord(node, 0x1c);
				std::memcpy(&buf2[6], &b0, sizeof(float));
				std::memcpy(&buf2[7], &b1, sizeof(float));
				std::memcpy(&buf2[8], &b2, sizeof(float));
			}
			ScriptThread::CurrentScriptNode = node;
			runOffset(buf2);
			setElemRot(1, (buf2[0] - sumX) * 0.5f, (buf2[1] - sumY) * 0.5f, (buf2[2] - sumZ) * 0.5f);
			return;
		}
		node->_86B4B0(1);
		node->_86B4B0(1);
		Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
		node->GetWorldPos(wpos);
		float buf[9] = { 0.0f, 0.0f, 0.0f, wpos.x, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
		{
			const uint32_t b0 = ParamWord(node, 0x14);
			const uint32_t b1 = ParamWord(node, 0x18);
			const uint32_t b2 = ParamWord(node, 0x1c);
			std::memcpy(&buf[6], &b0, sizeof(float));
			std::memcpy(&buf[4], &b1, sizeof(float));
			std::memcpy(&buf[5], &b2, sizeof(float));
			//  Native second buffer word [4] holds the params
			//  +0x18 word and [5] the params +0x1C word while
			//  [3] holds world-pos x (see REA local mapping);
			//  [6] holds the params +0x14 word.
			std::memcpy(&buf[3], &wpos.x, sizeof(float));
		}
		ScriptThread::CurrentScriptNode = node;
		runOffset(buf);
		const float halfX = buf[0] * 0.5f;
		const float halfY = buf[1] * 0.5f;
		const float halfZ = buf[2] * 0.5f;
		setElemRot(0, halfX, halfY, halfZ);
		if (thread->HasSavedCallStack())
			return;
		node->_86B4B0(1);
		node->_86B4B0(1);
		Vector4f wpos2(0.0f, 0.0f, 0.0f, 0.0f);
		node->GetWorldPos(wpos2);
		float buf2[9] = { 0.0f, 0.0f, 0.0f, wpos2.x, halfY, halfZ, 0.0f, 0.0f, 0.0f };
		{
			const uint32_t b0 = ParamWord(node, 0x14);
			const uint32_t b1 = ParamWord(node, 0x18);
			const uint32_t b2 = ParamWord(node, 0x1c);
			std::memcpy(&buf2[6], &b0, sizeof(float));
			std::memcpy(&buf2[7], &b1, sizeof(float));
			std::memcpy(&buf2[8], &b2, sizeof(float));
		}
		ScriptThread::CurrentScriptNode = node;
		runOffset(buf2);
		setElemRot(1, buf2[0] * 0.5f, buf2[1] * 0.5f, buf2[2] * 0.5f);
	}

	//  Purpose: spine offset helper @0x51C650 (mode 1 of
	//  Helper_51CD60): marker 1 x3; rotation words of element 4
	//  (+0x10/14/18); marker 1; GetWorldPos (@0x88CA80) here;
	//  Helper_516B50 with buffer {out, worldPos, params[0x64]
	//  node's params[0x48] node's params +0x34/38/3C}; diff =
	//  out - elem4 rotation; with no saved callstack: marker 1,
	//  element 5 rotation = diff * 0.4; marker 1, element 6 =
	//  diff * 0.3; marker 1, element 7 = diff * 0.3.
	static void Helper_51C650(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		node->_86B4B0(1);
		node->_86B4B0(1);
		node->_86B4B0(1);
		uint32_t* const elem4 = BoneListElemPtr(ParamWord(node, 0xc), 4);
		const float rotX = BoneElemFloat(elem4, 0x10);
		const float rotY = BoneElemFloat(elem4, 0x14);
		const float rotZ = BoneElemFloat(elem4, 0x18);
		node->_86B4B0(1);
		Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
		node->GetWorldPos(wpos);
		Node* const node100 = ParamNode(node, 0x64);
		Node* const node48 = ParamNode(node100, 0x48);
		float buf[9] = { 0.0f, 0.0f, 0.0f, wpos.x, wpos.y, wpos.z,
		                 0.0f, 0.0f, 0.0f };
		{
			const uint32_t b0 = ParamWord(node48, 0x34);
			const uint32_t b1 = ParamWord(node48, 0x38);
			const uint32_t b2 = ParamWord(node48, 0x3c);
			std::memcpy(&buf[6], &b0, sizeof(float));
			std::memcpy(&buf[7], &b1, sizeof(float));
			std::memcpy(&buf[8], &b2, sizeof(float));
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_516B50(thread, buf);
		const float diffX = buf[0] - rotX;
		const float diffY = buf[1] - rotY;
		const float diffZ = buf[2] - rotZ;
		if (!thread->HasSavedCallStack())
		{
			node->_86B4B0(1);
			uint32_t* const e5 = BoneListElemPtr(ParamWord(node, 0xc), 5);
			if (e5)
			{
				BoneElemSetFloat(e5, 0x10, diffX * 0.4f);
				BoneElemSetFloat(e5, 0x14, diffY * 0.4f);
				BoneElemSetFloat(e5, 0x18, diffZ * 0.4f);
			}
			node->_86B4B0(1);
			uint32_t* const e6 = BoneListElemPtr(ParamWord(node, 0xc), 6);
			if (e6)
			{
				BoneElemSetFloat(e6, 0x10, diffX * 0.3f);
				BoneElemSetFloat(e6, 0x14, diffY * 0.3f);
				BoneElemSetFloat(e6, 0x18, diffZ * 0.3f);
			}
			node->_86B4B0(1);
			uint32_t* const e7 = BoneListElemPtr(ParamWord(node, 0xc), 7);
			if (e7)
			{
				BoneElemSetFloat(e7, 0x10, diffX * 0.3f);
				BoneElemSetFloat(e7, 0x14, diffY * 0.3f);
				BoneElemSetFloat(e7, 0x18, diffZ * 0.3f);
			}
		}
	}

	//  Purpose: clavicle offset helper @0x51CB30 (mode 2/4 of
	//  Helper_51CD60): marker 1 x2; GetWorldPos (@0x88CA80) here;
	//  Helper_516B50 with buffer {out, worldPos, params[0x64]
	//  node's params[0x48] node's params +0x34/38/3C}; element 3
	//  rotation words +0x10/14/18 = out.
	static void Helper_51CB30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		node->_86B4B0(1);
		node->_86B4B0(1);
		Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
		node->GetWorldPos(wpos);
		Node* const node48 = ParamNode(ParamNode(node, 0x64), 0x48);
		float buf[9] = { 0.0f, 0.0f, 0.0f, wpos.x, wpos.y, wpos.z, 0.0f, 0.0f, 0.0f };
		{
			const uint32_t b0 = ParamWord(node48, 0x34);
			const uint32_t b1 = ParamWord(node48, 0x38);
			const uint32_t b2 = ParamWord(node48, 0x3c);
			std::memcpy(&buf[6], &b0, sizeof(float));
			std::memcpy(&buf[7], &b1, sizeof(float));
			std::memcpy(&buf[8], &b2, sizeof(float));
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_516B50(thread, buf);
		uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), 3);
		if (elem)
		{
			BoneElemSetFloat(elem, 0x10, buf[0]);
			BoneElemSetFloat(elem, 0x14, buf[1]);
			BoneElemSetFloat(elem, 0x18, buf[2]);
		}
	}

	//  Purpose: shoulder offset helper @0x51CC00 (mode 3/4 of
	//  Helper_51CD60): as Helper_51CB30 but the target vec is the
	//  params[0x64].params[0x48] node's params +0x40/44/48 and
	//  the result lands in element 2.
	static void Helper_51CC00(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		node->_86B4B0(1);
		node->_86B4B0(1);
		Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
		node->GetWorldPos(wpos);
		Node* const node48 = ParamNode(ParamNode(node, 0x64), 0x48);
		float buf[9] = { 0.0f, 0.0f, 0.0f, wpos.x, wpos.y, wpos.z, 0.0f, 0.0f, 0.0f };
		{
			const uint32_t b0 = ParamWord(node48, 0x40);
			const uint32_t b1 = ParamWord(node48, 0x44);
			const uint32_t b2 = ParamWord(node48, 0x48);
			std::memcpy(&buf[6], &b0, sizeof(float));
			std::memcpy(&buf[7], &b1, sizeof(float));
			std::memcpy(&buf[8], &b2, sizeof(float));
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_516B50(thread, buf);
		uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), 2);
		if (elem)
		{
			BoneElemSetFloat(elem, 0x10, buf[0]);
			BoneElemSetFloat(elem, 0x14, buf[1]);
			BoneElemSetFloat(elem, 0x18, buf[2]);
		}
	}

	//  Purpose: params[0x28]-mode dispatcher @0x51CCD0 (called
	//  from State_51CDF0 when element 0's +0x24 word is set):
	//  mode 2 or 3 -> Helper_51BCF0 (mode 3 first copies the
	//  params[0x64].params[0x48] node's params +0x34/38/3C words
	//  into params[0x14]/[0x18]/[0x1C] after marker 3 here);
	//  modes 0/1/other do nothing.
	static void Helper_51CCD0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		const uint32_t mode = ParamWord(node, 0x28);
		if (mode == 0 || mode == 1)
			return;
		if (mode == 2)
		{
			Helper_51BCF0(thread);
			return;
		}
		if (mode == 3)
		{
			Node* const node48 = ParamNode(ParamNode(node, 0x64), 0x48);
			const uint32_t w0 = ParamWord(node48, 0x34);
			const uint32_t w1 = ParamWord(node48, 0x38);
			const uint32_t w2 = ParamWord(node48, 0x3c);
			node->_86B4B0(3);
			SetParamWord(node, 0x14, w0);
			SetParamWord(node, 0x18, w1);
			SetParamWord(node, 0x1c, w2);
			ScriptThread::CurrentScriptNode = node;
			Helper_51BCF0(thread);
		}
	}

	//  Purpose: params[0x2C]-mode dispatcher @0x51CD60 (called
	//  from State_51CDF0): mode 1 -> Helper_51C650; mode 2 ->
	//  Helper_51CB30; mode 3 -> Helper_51CC00; mode 4 ->
	//  Helper_51CC00 then (when no saved callstack)
	//  Helper_51CB30; mode 0/other: nothing.
	static void Helper_51CD60(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		const uint32_t mode = ParamWord(node, 0x2c);
		if (mode == 1)
		{
			Helper_51C650(thread);
			return;
		}
		if (mode == 2)
		{
			Helper_51CB30(thread);
			return;
		}
		if (mode == 3)
		{
			Helper_51CC00(thread);
			return;
		}
		if (mode == 4)
		{
			Helper_51CC00(thread);
			if (!thread->HasSavedCallStack())
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_51CB30(thread);
			}
		}
	}

	//  Purpose: bone pose interpolation helper @0x517610 (called
	//  from State_51CDF0 with args {flag}): allocate temp element
	//  slot (@0x87AE70 modelled local array); marker 1 here; loop
	//  idx over the params[0x0C] list (count via type-179 scale):
	//  process when (flag == 0 && idx == 4) || (flag != 0 && idx
	//  != 4): clone the element (@0x87AD80 into the temp), free
	//  temp source (@0x87AE10 model) keeping the clone words;
	//  when elem +0x24 != 0: src = words +0x04/08/0C, dst =
	//  +0x10/14/18; when src != dst: elem +0x1C <= 0 -> src =
	//  dst; else t = clamp01(elem+0x1C * dt * *(params[0x64] node's
	//  params[0x48] node's params float at +0x8C)) with dt =
	//  TimePassed (@0xA3DCC4) or the real-time passed (@0xA3DCC0)
	//  when the params[0x64] word == Common params[0x84] (the
	//  player node); src = dst*t + src*(1-t) stored back to
	//  +0x04/08/0C; then when |src-dst|^2 < 0.0001 snap src = dst;
	//  PerformOperation(11) write-back (type 179)
	//  {idx, elem words, params[0x0C] list}; marker 1 each
	//  iteration. Free temp at the end (@0x87AE10 model).
	//  UNCERTAINTY: the native temp clone/free dance (87AD80 into
	//  the slot itself, 87AE10 on the previous buffer) is modelled
	//  as a plain word copy; observed stores are identical.
	static void Helper_517610(ScriptThread* thread, const int* flagWord)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[179];
		const int flag = flagWord ? *flagWord : 0;
		uint32_t elemWords[16] = { 0 };
		node->_86B4B0(1);
		const int count = BoneListCount(ParamWord(node, 0xc));
		for (int idx = 0; idx < count; ++idx)
		{
			const bool process = (flag == 0 && idx == 4) || (flag != 0 && idx != 4);
			if (process)
			{
				node->_86B4B0(1);
				uint32_t* const elemPtr = BoneListElemPtr(ParamWord(node, 0xc), idx);
				for (int w = 0; w < 16; ++w)
					elemWords[w] = elemPtr ? elemPtr[w] : 0;
				if (elemPtr && *(const uint32_t*)((const char*)elemPtr + 0x24) != 0)
				{
					auto elemF = [&](const int off) -> float {
						float f;
						const uint32_t bits = elemWords[off / 4];
						std::memcpy(&f, &bits, sizeof(f));
						return f;
					};
					auto setElemF = [&](const int off, const float value) {
						uint32_t bits;
						std::memcpy(&bits, &value, sizeof(bits));
						elemWords[off / 4] = bits;
					};
					const float srcX = elemF(0x4), srcY = elemF(0x8), srcZ = elemF(0xc);
					const float dstX = elemF(0x10), dstY = elemF(0x14), dstZ = elemF(0x18);
					if (srcX != dstX || srcY != dstY || srcZ != dstZ)
					{
						if (elemF(0x1c) <= 0.0f)
						{
							setElemF(0x4, dstX);
							setElemF(0x8, dstY);
							setElemF(0xc, dstZ);
						}
						else
						{
							float dt = Scene::TimePassed;
							if (ParamWord(node, 0x64) == ParamWord(CommonScriptNode, 0x84))
								dt = Scene::RealTimePassed;
							Node* const node48 = ParamNode(ParamNode(node, 0x64), 0x48);
							float rate = 0.0f;
							{
								const uint32_t bits = ParamWord(node48, 0x8c);
								std::memcpy(&rate, &bits, sizeof(rate));
							}
							float t = elemF(0x1c) * dt * rate;
							if (t < 0.0f)
								t = 0.0f;
							else if (t > 1.0f)
								t = 1.0f;
							const float invT = 1.0f - t;
							setElemF(0x4, dstX * t + srcX * invT);
							setElemF(0x8, dstY * t + srcY * invT);
							setElemF(0xc, dstZ * t + srcZ * invT);
						}
						const float diffX = elemF(0x4) - elemF(0x10);
						const float diffY = elemF(0x8) - elemF(0x14);
						const float diffZ = elemF(0xc) - elemF(0x18);
						if (diffX * diffX + diffY * diffY + diffZ * diffZ < 0.0001f)
						{
							setElemF(0x4, elemF(0x10));
							setElemF(0x8, elemF(0x14));
							setElemF(0xc, elemF(0x18));
						}
					}
					node->_86B4B0(1);
					if (listType)
					{
						int idxCopy = idx;
						uint32_t word = ParamWord(node, 0xc);
						int* pp[3] = { &idxCopy, (int*)elemWords, (int*)&word };
						listType->PerformOperation(11, pp);
					}
				}
			}
			node->_86B4B0(1);
		}
	}

	//  Purpose: quaternion helpers for Helper_517D10 (native
	//  @0x517D10 expands Hamilton products inline; sin/cos leaves
	//  @0x465AA0/@0x4659A0 above). Standard Hamilton product
	//  (x,y,z,w) and axis-angle quats for angle * -0.5 via the
	//  native sin/cos leaves.
	static void QuatMul(const float* a, const float* b, float* out)
	{
		out[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
		out[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
		out[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
		out[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
	}
	static void QuatAxis(const int axis, const float angle, float* out)
	{
		out[0] = 0.0f;
		out[1] = 0.0f;
		out[2] = 0.0f;
		out[3] = 1.0f;
		const float half = angle * -0.5f;
		out[axis] = Helper_465AA0(half);
		out[3] = Helper_4659A0(half);
	}
	static void QuatNormalize(float* q)
	{
		const float len2 = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
		if (len2 == 0.0f)
			return;
		const float inv = 1.0f / sqrtf(len2);
		q[0] *= inv;
		q[1] *= inv;
		q[2] *= inv;
		q[3] *= inv;
	}

	//  Purpose: bone orientation apply helper @0x517D10 (called
	//  from State_51CDF0): seeds identity quats, captures this
	//  node's world orient (@0x88CAE0) as the entry quat; with no
	//  saved callstack loops idx over the params[0x0C] list:
	//  marker 1 here; clone the element (@0x87AD80 temp model);
	//  when its +0x24 word is set, by mode word at elem +0x20:
	//  mode 0: q = GetOrient(slot node) (@0x483680) composed with
	//  the euler axis quats of elem words +0x04/08/0C (X then Y
	//  then Z, angle * -0.5 leaves); SetOrient (@0x88DB20) on the
	//  slot node (elem word 0). Mode 1: q = GetWorldOrient(slot
	//  node) ⊗ conjugate(entry quat), then per-axis euler
	//  composes for nonzero euler words; SetWorldOrient
	//  (@0x88E660) on the slot node with the GetOrient buffer.
	//  Other modes: same world-orientation chain with all three
	//  axis composes, quat normalized twice (@0x48F2C0 modelled
	//  in-place), SetWorldOrient. Saved bail breaks the loop;
	//  marker 1 + PerformOperation(11) write-back (type 179) at
	//  the loop tail; marker 1 after each increment.
	//  UNCERTAINTY: the native body (@0x517D10, ~0x3CB0 bytes) is
	//  fully unrolled Hamilton expansions in two accumulation
	//  buffers with mode-1/mode-other guard structure only
	//  partially visible in pseudocode slices (nonzero-euler
	//  guards observed on the mode-1 X axis); the composition
	//  order above follows the mode-0 expansion order observed
	//  (X, then Y, then Z, then orient) and the store calls
	//  verified in objdump (88DB20 / 88E660 x2, 48F2C0 x2).
	static void Helper_517D10(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[179];
		float entryQuat[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
		{
			int orientBuf[4] = { 0, 0, 0, 0 };
			node->GetWorldOrient(orientBuf);
			std::memcpy(entryQuat, orientBuf, sizeof(entryQuat));
		}
		uint32_t elemWords[16] = { 0 };
		if (thread->HasSavedCallStack())
			return;
		const int count = BoneListCount(ParamWord(node, 0xc));
		for (int idx = 0; idx < count; ++idx)
		{
			node->_86B4B0(1);
			uint32_t* const elemPtr = BoneListElemPtr(ParamWord(node, 0xc), idx);
			for (int w = 0; w < 16; ++w)
				elemWords[w] = elemPtr ? elemPtr[w] : 0;
			auto elemF = [&](const int off) -> float {
				float f;
				const uint32_t bits = elemWords[off / 4];
				std::memcpy(&f, &bits, sizeof(f));
				return f;
			};
			if (elemPtr && *(const uint32_t*)((const char*)elemPtr + 0x24) != 0)
			{
				Node* const slotNode = (Node*)(uintptr_t)elemWords[0];
				const uint32_t mode = elemWords[0x20 / 4];
				const float eulerX = elemF(0x4);
				const float eulerY = elemF(0x8);
				const float eulerZ = elemF(0xc);
				if (mode == 0)
				{
					float qx[4], qy[4], qz4[4], q1[4], q2v[4], result[4];
					QuatAxis(0, eulerX, qx);
					QuatAxis(1, eulerY, qy);
					QuatAxis(2, eulerZ, qz4);
					QuatMul(qy, qx, q1);
					QuatMul(qz4, q1, q2v);
					float orientQ[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
					if (slotNode)
					{
						Orientation orient{};
						slotNode->GetOrient(orient);
						std::memcpy(orientQ, &orient, sizeof(orientQ));
					}
					QuatMul(orientQ, q2v, result);
					if (slotNode)
					{
						Orientation orient{};
						std::memcpy(&orient, result, sizeof(result));
						slotNode->SetOrient(orient);
					}
				}
				else if (mode == 1)
				{
					float worldQ[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
					if (slotNode)
					{
						int orientBuf[4] = { 0, 0, 0, 0 };
						slotNode->GetWorldOrient(orientBuf);
						std::memcpy(worldQ, orientBuf, sizeof(worldQ));
					}
					float conjEntry[4] = { -entryQuat[0], -entryQuat[1], -entryQuat[2], entryQuat[3] };
					float q[4];
					QuatMul(worldQ, conjEntry, q);
					const float eulers[3] = { eulerX, eulerY, eulerZ };
					for (int axis = 0; axis < 3; ++axis)
					{
						if (eulers[axis] == 0.0f)
							continue;
						float qa[4], next[4];
						QuatAxis(axis, eulers[axis], qa);
						QuatMul(qa, q, next);
						std::memcpy(q, next, sizeof(q));
					}
					if (slotNode)
					{
						Orientation orient{};
						slotNode->GetOrient(orient);
						std::memcpy(&orient, q, sizeof(q));
						slotNode->SetWorldOrient(orient);
					}
				}
				else
				{
					float worldQ[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
					if (slotNode)
					{
						int orientBuf[4] = { 0, 0, 0, 0 };
						slotNode->GetWorldOrient(orientBuf);
						std::memcpy(worldQ, orientBuf, sizeof(worldQ));
					}
					float conjEntry[4] = { -entryQuat[0], -entryQuat[1], -entryQuat[2], entryQuat[3] };
					float q[4];
					QuatMul(worldQ, conjEntry, q);
					const float eulers[3] = { eulerX, eulerY, eulerZ };
					for (int axis = 0; axis < 3; ++axis)
					{
						float qa[4], next[4];
						QuatAxis(axis, eulers[axis], qa);
						QuatMul(qa, q, next);
						std::memcpy(q, next, sizeof(q));
						QuatNormalize(q);
					}
					QuatNormalize(q);
					if (slotNode)
					{
						Orientation orient{};
						std::memcpy(&orient, q, sizeof(q));
						slotNode->SetWorldOrient(orient);
					}
				}
				if (thread->HasSavedCallStack())
					break;
			}
			node->_86B4B0(1);
			if (listType)
			{
				int idxCopy = idx;
				uint32_t word = ParamWord(node, 0xc);
				int* pp[3] = { &idxCopy, (int*)elemWords, (int*)&word };
				listType->PerformOperation(11, pp);
			}
			node->_86B4B0(1);
		}
	}

	//  Handler native @0x514620 (field_60; thread handler for
	//  method 0x13A): park thread with no frame adjust. States
	//  1/2 gate on 2 (@0x48E8F0: -1 plain pop @0x48E470, 1 stays);
	//  tail sets state 1, sleep flags (bit 24 set / bit 25
	//  clear), scene-time read, deadline -1. Any other state
	//  pops plainly.
	static void Handler_514620(ScriptThread* thread)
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

	//  Handler native @0x514CC0 (installed by State_514D80 /
	//  State_514F60 / State_51B9C0 via StoreMethodInformation;
	//  owns the null local): state 0 builds the bone list via
	//  Helper_5148B0 with CurrentScriptNode set to this node's
	//  callstack node; when the out slot is still 0 it reinstalls
	//  itself via StoreMethodInformation(&Handler_514CC0, -1,
	//  nullptr, node, nullptr) (@0x48CDF0) and gates on 1; the
	//  success tail (and gate-1 pass) sets state 2 and sleeps
	//  -1.0s (@0x48F2E0 SetSleepTime(-1.0f, false)). States 2/3
	//  gate on 3 with only result 1 staying; all other paths
	//  plain-pop (@0x48E470).
	static void Handler_514CC0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		if (!node)
			return;
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			int outSlot = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_5148B0(thread, &outSlot);
			if (outSlot != 0)
				goto sleepTail;
			thread->StoreMethodInformation(&Handler_514CC0, -1, nullptr,
			                               node,
			                               nullptr);
			goto gate1Flow;
		}
		if (state == 1)
			goto gate1Flow;
		if (state == 2 || state == 3)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == 1)
					return;
			}
			popTail();
			return;
		}
		popTail();
		return;
	gate1Flow:
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	sleepTail:
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Handler native @0x514E00 (thread handler for methods
	//  0x11F/0x2CF/0x3D3/0x5A8/0x618/0x646/0x65E/0x66E/0x66F/0x670;
	//  owns the tINTEGER local): state 0 adjusts the 1-word frame;
	//  when params[0x64] word != Common params[0x84]: marker 0
	//  here, params[0x08] = 0, Character::SetIsBoneControl(false)
	//  (@0x50B410) on the params[0x64] node's params[0x50] node.
	//  States 3/4 gate on 4 into the shared section; states 1/2
	//  gate on 2 into the state-3 frame-wait tail (gate -1 pops
	//  dec1). Shared: marker 2 here; when the params[0x10] list
	//  count (type-216 scale) == 0 and params[0x28]/[0x2C]/[0x30]
	//  are all 0: marker 0x12 here + params[0x68] = 0; when
	//  params[0x68] == 0: state 1 + SetSleepTime(-1.0f, false).
	//  Tail: state 3 + frame wait. Other states pop dec1.
	//  Receivers verified from objdump (@0x514E00-0x514F5x).
	static void Handler_514E00(ScriptThread* thread)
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
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
		case 2:
			if (!gate(2))
				return;
			goto Tail;
		case 3:
		case 4:
			if (!gate(4))
				return;
			goto Shared;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		thread->AdjustStackSize(1);
		if (ParamWord(node, 0x64) != ParamWord(CommonScriptNode, 0x84))
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x8, 0);
			Node* const targetNode = ParamNode(ParamNode(node, 0x64), 0x50);
			if (targetNode)
				((Character*)targetNode)->SetIsBoneControl(false);
		}
	Shared:
		if (node)
			node->_86B4B0(2);
		{
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			int count216 = 0;
			if (type216 && ParamWord(node, 0x10))
			{
				const int32_t scale = *(const int32_t*)((const char*)type216 + 0x24);
				if (scale != 0)
					count216 = *(const int*)(uintptr_t)(ParamWord(node, 0x10) + 8) / scale;
			}
			if (count216 == 0 && ParamWord(node, 0x28) == 0 && ParamWord(node, 0x2c) == 0 && ParamWord(node, 0x30) == 0)
			{
				node->_86B4B0(0x12);
				SetParamWord(node, 0x68, 0);
			}
		}
		if (ParamWord(node, 0x68) == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
	Tail:
		thread->SetCurrentStackState(3);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  State native @0x514D80 (method 0x13A, thread Handler_514620):
	//  HasPropertyId (@0x86A130) on the parent node (node+0x40 =
	//  m_Parent) for the Cache params[0xD4] property word; when
	//  absent store the grandparent word (parent +0x40) else the
	//  parent node word into params[0x64], marker 0x11 here first;
	//  StoreMethodInformation via @0x48CE10 (phase 0):
	//  (&Handler_514620, 0, &Handler_514CC0, node,
	//  GlobalScriptsArray[337] [0xA3BCE8]). Decrease tail.
	static void State_514D80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0xd4) };
		if (parent && parent->m_ScriptEntity)
			parent->HasPropertyId(hasBuf);
		uint32_t storeWord;
		if (hasBuf[0] == 0)
			storeWord = ParamWord(parent, 0x40);
		else
			storeWord = (uint32_t)(uintptr_t)parent;
		node->_86B4B0(0x11);
		SetParamWord(node, 0x64, storeWord);
		thread->StoreMethodInformation(&Handler_514620, 0, &Handler_514CC0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[337]);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x514F60 (method 0x11F, thread Handler_514E00):
	//  StoreMethodInformation via @0x48CDF0 (a2 = -1):
	//  (&Handler_514E00, -1, &Handler_514CC0, node,
	//  GlobalScriptsArray[337]). Decrease tail.
	static void State_514F60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_514E00, -1, &Handler_514CC0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[337]);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x514F90 (method 0x2CF, thread Handler_514E00):
	//  Helper_5148B0(thread, &tmpSlot) with the slot discarded.
	//  Decrease tail.
	static void State_514F90(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		int tmpSlot = 0;
		Helper_5148B0(thread, &tmpSlot);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x514FB0 (method 0x3D3, thread Handler_514E00):
	//  CurrentLocalSlot(0) = 1. Decrease tail.
	static void State_514FB0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x514FD0 (method 0x66E, thread Handler_514E00;
	//  args[0] int index): marker 2 here; PerformOperation(7)
	//  (type GlobalScriptsArray[216]) find {args[0], params[0x10]
	//  list}; proceed only when the found index == -1: marker 2,
	//  PerformOperation(9) placeholder push {args[0], list};
	//  marker 1; element args[0] of the params[0x0C] list (type
	//  179) rotation words +0x10/14/18 = zero-vector constants
	//  (@0x9B7084..90, all 0.0f); marker 1 again before each of
	//  the +0x1C stores: args[0] 0/1 -> 3.0f ([0x9B3798]), else
	//  10.0f ([0x9B3BA8]). Decrease tail on all paths.
	static void State_514FD0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		const int idx = (int)ArgWord(args);
		node->_86B4B0(2);
		int found = idx;
		{
			int idxCopy = found;
			uint32_t word = ParamWord(node, 0x10);
			// index(x): output, search value, list handle.
			int searchValue = idxCopy;
			int* pp[3] = { &idxCopy, &searchValue, (int*)&word };
			if (type216)
				type216->PerformOperation(7, pp);
			found = idxCopy;
		}
		if (found == -1)
		{
			node->_86B4B0(2);
			if (type216)
			{
				int idxCopy = idx;
				uint32_t word = ParamWord(node, 0x10);
				int* pp[2] = { &idxCopy, (int*)&word };
				static_cast<ListType*>(type216)->AppendElementWords(word, pp[0]);
			}
			node->_86B4B0(1);
			uint32_t* const elem = BoneListElemPtr(ParamWord(node, 0xc), idx);
			if (elem)
			{
				BoneElemSetFloat(elem, 0x10, 0.0f);
				BoneElemSetFloat(elem, 0x14, 0.0f);
				BoneElemSetFloat(elem, 0x18, 0.0f);
			}
			if (idx == 0 || idx == 1)
			{
				node->_86B4B0(1);
				if (elem)
					BoneElemSetFloat(elem, 0x1c, 3.0f);
			}
			else
			{
				node->_86B4B0(1);
				if (elem)
					BoneElemSetFloat(elem, 0x1c, 10.0f);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51B9C0 (method 0x11E, thread Handler_514CC0):
	//  StoreMethodInformation via @0x48CDF0 (a2 = -1):
	//  (&Handler_514CC0, -1, &Handler_514E00, node,
	//  GlobalScriptsArray[337]). Decrease tail.
	static void State_51B9C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_514CC0, -1, &Handler_514E00,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[337]);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51B9F0 (method 0x646, thread Handler_514E00):
	//  marker 6 + params[0x28] = 0, Helper_515220; when no saved
	//  callstack: marker 7 + params[0x2C] = 0, Helper_5153D0;
	//  when no saved callstack: marker 8 + params[0x30] = 0,
	//  Helper_515C20; when no saved callstack and params[0x68]
	//  == 0: marker 0x12, params[0x68] = 1, frame-wait clear
	//  ([thread+0x30] = -1, flags bit 24 cleared:
	//  ClearSleepingAndFrameWait). Decrease tail.
	static void State_51B9F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(6);
		SetParamWord(node, 0x28, 0);
		ScriptThread::CurrentScriptNode = node;
		Helper_515220(thread);
		if (!thread->HasSavedCallStack())
		{
			node->_86B4B0(7);
			SetParamWord(node, 0x2c, 0);
			ScriptThread::CurrentScriptNode = node;
			Helper_5153D0(thread);
			if (!thread->HasSavedCallStack())
			{
				node->_86B4B0(8);
				SetParamWord(node, 0x30, 0);
				ScriptThread::CurrentScriptNode = node;
				Helper_515C20(thread);
				if (!thread->HasSavedCallStack() && ParamWord(node, 0x68) == 0)
				{
					node->_86B4B0(0x12);
					SetParamWord(node, 0x68, 1);
					thread->ClearSleepingAndFrameWait();
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51BAB0 (method 0x618, thread Handler_514E00;
	//  args[0] word): when params[0x28] != args[0]: marker 6,
	//  params[0x28] = args[0], Helper_515220; when no saved
	//  callstack and params[0x68] == 0: marker 0x12, params[0x68]
	//  = 1, ClearSleepingAndFrameWait. Decrease tail.
	static void State_51BAB0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x28) != ArgWord(args))
		{
			node->_86B4B0(6);
			SetParamWord(node, 0x28, ArgWord(args));
			ScriptThread::CurrentScriptNode = node;
			Helper_515220(thread);
			if (!thread->HasSavedCallStack() && ParamWord(node, 0x68) == 0)
			{
				node->_86B4B0(0x12);
				SetParamWord(node, 0x68, 1);
				thread->ClearSleepingAndFrameWait();
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51BBB0 (method 0x5A8, thread Handler_514E00;
	//  args[0] word): when params[0x30] != args[0]: marker 8,
	//  params[0x30] = args[0], Helper_515C20; wake tail as in
	//  State_51BAB0. Decrease tail.
	static void State_51BBB0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x30) != ArgWord(args))
		{
			node->_86B4B0(8);
			SetParamWord(node, 0x30, ArgWord(args));
			ScriptThread::CurrentScriptNode = node;
			Helper_515C20(thread);
			if (!thread->HasSavedCallStack() && ParamWord(node, 0x68) == 0)
			{
				node->_86B4B0(0x12);
				SetParamWord(node, 0x68, 1);
				thread->ClearSleepingAndFrameWait();
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51BB30 (method 0x66F, thread Handler_514E00;
	//  args[0] word): when params[0x2C] != args[0]: marker 7,
	//  params[0x2C] = args[0], Helper_5153D0; wake tail as in
	//  State_51BAB0. Decrease tail.
	static void State_51BB30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x2c) != ArgWord(args))
		{
			node->_86B4B0(7);
			SetParamWord(node, 0x2c, ArgWord(args));
			ScriptThread::CurrentScriptNode = node;
			Helper_5153D0(thread);
			if (!thread->HasSavedCallStack() && ParamWord(node, 0x68) == 0)
			{
				node->_86B4B0(0x12);
				SetParamWord(node, 0x68, 1);
				thread->ClearSleepingAndFrameWait();
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51BC30 (method 0x670, thread Handler_514E00;
	//  args[0] word): when params[0x34] != args[0]: marker 9,
	//  params[0x34] = args[0], Helper_515EF0; wake tail as in
	//  State_51BAB0. Decrease tail.
	static void State_51BC30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x34) != ArgWord(args))
		{
			node->_86B4B0(9);
			SetParamWord(node, 0x34, ArgWord(args));
			ScriptThread::CurrentScriptNode = node;
			Helper_515EF0(thread);
			if (!thread->HasSavedCallStack() && ParamWord(node, 0x68) == 0)
			{
				node->_86B4B0(0x12);
				SetParamWord(node, 0x68, 1);
				thread->ClearSleepingAndFrameWait();
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x51CDF0 (method 0x65E, thread Handler_514E00):
	//  bail to Decrease when params[0x08] == 0 or params[0x68] ==
	//  0. Marker 1 here; when element 0 of the params[0x0C] list
	//  (type 179) has +0x24 word set: mode = params[0x30]; mode 1
	//  runs Helper_5163F0 and mode 3 runs Helper_5162B0 through
	//  the @0x48F360 trampoline (thread, func, 0, node,
	//  GlobalScriptsArray[337]) -- modelled as direct calls with
	//  CurrentScriptNode = node; saved bail; Helper_517610({1});
	//  saved bail. Marker 1 again; when element 0's +0x24 word
	//  is set: Helper_51CCD0; saved bail. Helper_51CD60; when no
	//  saved callstack: Helper_517610({0}); when no saved
	//  callstack: Helper_517D10; when no saved callstack:
	//  marker 2 here; when *(params[0x10] list + 8) / type-216
	//  scale > 0: Helper_516000. Decrease tail on all paths.
	static void State_51CDF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x8) == 0 || ParamWord(node, 0x68) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(1);
		{
			uint32_t* const elem0 = BoneListElemPtr(ParamWord(node, 0xc), 0);
			if (elem0 && *(const uint32_t*)((const char*)elem0 + 0x24) != 0)
			{
				const uint32_t mode = ParamWord(node, 0x30);
				if (mode != 0)
				{
					if (mode == 1)
					{
						ScriptThread::CurrentScriptNode = node;
						Helper_5163F0(thread);
					}
					else if (mode == 3)
					{
						ScriptThread::CurrentScriptNode = node;
						Helper_5162B0(thread);
					}
				}
				if (thread->HasSavedCallStack())
					goto tail;
				{
					int flagOne = 1;
					ScriptThread::CurrentScriptNode = node;
					Helper_517610(thread, &flagOne);
				}
				if (thread->HasSavedCallStack())
					goto tail;
			}
		}
		node->_86B4B0(1);
		{
			uint32_t* const elem0 = BoneListElemPtr(ParamWord(node, 0xc), 0);
			if (elem0 && *(const uint32_t*)((const char*)elem0 + 0x24) != 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_51CCD0(thread);
				if (thread->HasSavedCallStack())
					goto tail;
			}
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_51CD60(thread);
		if (!thread->HasSavedCallStack())
		{
			int flagZero = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_517610(thread, &flagZero);
			if (!thread->HasSavedCallStack())
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_517D10(thread);
				if (!thread->HasSavedCallStack())
				{
					node->_86B4B0(2);
					DataType* const type216 = (DataType*)GlobalScriptsArray[216];
					int count216 = 0;
					if (type216 && ParamWord(node, 0x10))
					{
						const int32_t scale = *(const int32_t*)((const char*)type216 + 0x24);
						if (scale != 0)
							count216 = *(const int*)(uintptr_t)(ParamWord(node, 0x10) + 8) / scale;
					}
					if (count216 > 0)
					{
						ScriptThread::CurrentScriptNode = node;
						Helper_516000(thread);
					}
				}
			}
		}
	tail:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_bone_ctrl", "Node", false, true);
		
		inst->AddMember(0x1691, (char*)"true", 0);
		inst->AddMember(0xa28, nullptr, 0);
		inst->AddMember(0x1692, nullptr, 0);
		inst->AddMember(0x15fa, nullptr, 0);
		inst->AddMember(0x1693, nullptr, 0);
		inst->AddMember(0x1694, nullptr, 0);
		inst->AddMember(0x1695, nullptr, 0);
		inst->AddMember(0x1696, nullptr, 0);
		inst->AddMember(0x1697, nullptr, 0);
		inst->AddMember(0x1698, nullptr, 0);
		inst->AddMember(0x1690, (char*)"false", 0);
		inst->AddMember(0xa2a, nullptr, 0);
		inst->AddMember(0x1625, nullptr, 0);
		inst->AddMember(0xd4d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x1699, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x78, (char*)"5.000000", 0);
		inst->AddMember(0x169a, (char*)"15.000000", 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0xf6, nullptr, 0);
		//	Ctor native @0x51CF80 (push site 0x51CFAB): field_60 =
		//	Handler_514620; 12 AddMethod (@0x48A690), 3 AddLocal
		//	(@0x48A700: null (Handler_514620), null
		//	(Handler_514CC0), [0xA3CEB8]=tINTEGER
		//	(Handler_514E00)) -- counts cross-checked against
		//	the skeleton census (12 handlers, 3 locals).
		inst->SetField60(&Handler_514620);
		inst->AddMethod(0x11e, &Handler_514CC0, &State_51B9C0);
		inst->AddMethod(0x11f, &Handler_514E00, &State_514F60);
		inst->AddMethod(0x13a, &Handler_514620, &State_514D80);
		inst->AddMethod(0x2cf, &Handler_514E00, &State_514F90);
		inst->AddMethod(0x3d3, &Handler_514E00, &State_514FB0);
		inst->AddMethod(0x5a8, &Handler_514E00, &State_51BBB0);
		inst->AddMethod(0x618, &Handler_514E00, &State_51BAB0);
		inst->AddMethod(0x646, &Handler_514E00, &State_51B9F0);
		inst->AddMethod(0x65e, &Handler_514E00, &State_51CDF0);
		inst->AddMethod(0x66e, &Handler_514E00, &State_514FD0);
		inst->AddMethod(0x66f, &Handler_514E00, &State_51BB30);
		inst->AddMethod(0x670, &Handler_514E00, &State_51BC30);
		inst->AddLocal(&Handler_514620, nullptr);
		inst->AddLocal(&Handler_514CC0, nullptr);
		inst->AddLocal(&Handler_514E00, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_bone_ctrl::Create();
