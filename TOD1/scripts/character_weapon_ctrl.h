//  Ported from TOD-GOG.exe (see per-function purpose notes).
class character_weapon_ctrl : public Scriptbaked
{
public:
	// Translate this script's inline VM words into ListType's slot arguments.
	// Clear takes a list slot, push_back keeps its first word inline, and
	// indexed assignment takes addresses for index, value and list.
	static void PerformListOperation(DataType* type, int op, uint32_t* words)
	{
		int* slots[3] = {};
		switch (op)
		{
		case 3:
			slots[0] = reinterpret_cast<int*>(&words[0]);
			break;
		case 7: // index(x) returns the index in the third script word.
			slots[0] = reinterpret_cast<int*>(&words[2]);
			slots[1] = reinterpret_cast<int*>(&words[0]);
			slots[2] = reinterpret_cast<int*>(&words[1]);
			break;
		case 9:
			slots[0] = reinterpret_cast<int*>(words[0]);
			slots[1] = reinterpret_cast<int*>(&words[1]);
			break;
		case 11:
			for (int i = 0; i < 3; ++i)
				slots[i] = reinterpret_cast<int*>(&words[i]);
			break;
		default:
			return;
		}
		type->PerformOperation(op, slots);
	}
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
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		float value;
		std::memcpy(&value, &bits, sizeof(value));
		return value;
	}
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		uint32_t bits;
		std::memcpy(&bits, &value, sizeof(bits));
		SetParamWord(node, byteOffset, bits);
	}
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	static void PollWords_869E80(Node* node, uint32_t propertyIndex, uint32_t* out)
	{
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out);
	}
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	static void PollFloat_86A6A0(Node* node, int propertyId, float& out)
	{
		out = 0.0f;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	static Node* ParentNode(Node* node)
	{
		return node ? node->m_Parent : nullptr;
	}
	static MotionLayer* MotionParent(Node* node)
	{
		Node* const parent = ParentNode(node);
		return parent ? dynamic_cast<MotionLayer*>(parent) : nullptr;
	}
	static AnimLayer* AnimParent(Node* node)
	{
		Node* const parent = ParentNode(node);
		return parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
	}
	static uint32_t& NodeWordRef(Node* node, const int byteOffset)
	{
		return *reinterpret_cast<uint32_t*>((char*)node + byteOffset);
	}
	static float& NodeFloatRef(Node* node, const int byteOffset)
	{
		return *reinterpret_cast<float*>((char*)node + byteOffset);
	}
	static uint32_t NodeWordVal(Node* node, const int byteOffset)
	{
		return node ? NodeWordRef(node, byteOffset) : 0;
	}
	static bool IsPlayerNode(Node* node)
	{
		return node && ParamWord(node, 0x20) == ParamWord(CommonScriptNode, 0x84);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; bird_aictrl Helper_465AA0 copy).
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

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via
	//  the sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: quaternion slerp (@0x46C070; camera_basic_ai
	//  Helper_46C070 copy).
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

	//  Purpose: Hamilton quaternion product (bird_aictrl
	//  QuatMul copy): out = a (x) b, x/y/z/w order.
	static void QuatMul(const float* a, const float* b, float* out)
	{
		const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
		const float b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
		out[0] = a3 * b0 + b3 * a0 + (b2 * a1 - a2 * b1);
		out[1] = b1 * a3 + a1 * b3 + (a2 * b0 - b2 * a0);
		out[2] = a2 * b3 + b2 * a3 + (b1 * a0 - a1 * b0);
		out[3] = a3 * b3 - (a0 * b0 + a2 * b2 + a1 * b1);
	}

	//  Purpose: ListStorage-backed list access by type index
	//  (65 = list(entity); powerup_ctrl precedent).
	static int ListElemSizeByType(const int typeIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[typeIndex];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}
	static std::vector<char>* RawListByType(const uint32_t listWord)
	{
		//  Port guard: only a storage this port allocated is a list. Native
		//  handles are raw list headers, so a word from an unresolved slot
		//  (serialized id, stale or reused heap block) used to be read as a
		//  std::vector and its header dereferenced (observed SIGSEGV in
		//  Helper_613C00 with a reused block address).
		if (!listWord || listWord < 0x1000000 || !ListType::IsLiveStorage(listWord))
			return nullptr;
		return (std::vector<char>*)(uintptr_t)listWord;
	}
	static int ListCountByType(const int typeIndex, const uint32_t listWord)
	{
		std::vector<char>* const list = RawListByType(listWord);
		const int elemSize = ListElemSizeByType(typeIndex);
		if (!list || elemSize <= 0)
			return 0;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}
	static uint32_t ListElemByType(const int typeIndex, const uint32_t listWord, const int index)
	{
		std::vector<char>* const list = RawListByType(listWord);
		const int elemSize = ListElemSizeByType(typeIndex);
		if (!list || elemSize <= 0 || index < 0)
			return 0;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}
	static Node* ListElemNode65(const uint32_t listWord, const int index)
	{
		return (Node*)(uintptr_t)ListElemByType(65, listWord, index);
	}
	static uint32_t StructWord(const uint32_t structPtr, const int byteOffset)
	{
		//  Port guard: a serialized scalar in the struct-pointer word
		//  must not be dereferenced.
		return structPtr >= 0x1000000 ? *(const uint32_t*)(uintptr_t)(structPtr + byteOffset) : 0;
	}

	//  Purpose: element word of a list held at a struct-record field. Native
	//  reads that field word, hops the two native list-header links
	//  ([field+4] header and [+4] data base) and indexes the result by
	//  element size * index (@0x613E6D / @0x613F28 / @0x614155). A port
	//  record stores a ListType storage handle in a list-typed field, so
	//  the header hops have no equivalent; the checked accessor performs
	//  the same index and yields 0 for a word that is not a live list
	//  (native would follow it into foreign memory).
	static uint32_t StructFieldListElem(const uint32_t structPtr, const int byteOffset,
	                                   DataType* const listType, const int index)
	{
		if (!listType || listType->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(listType)->ReadElementWord(StructWord(structPtr, byteOffset), index);
	}

	//  Purpose: native @0x62E110 flag helper (barrel_
	//  respawn_manager copy): bail when Common params[0x88]
	//  set or target null; else SetFlags(flags & 0xFFE).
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

	//  Purpose: native @0x62E140 flag helper (traffic_vehicle_
	//  placeholder copy): bail when target equals Common
	//  params+0x84, params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target node.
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

	//  Purpose: native @0x62E180 flag helper (traffic_vehicle_
	//  placeholder copy): when pair[0] is non-null, node
	//  SetFlags((flags & 0xFFF) | pair[1]) via @0x500BE0.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}


	//  Purpose: native @0x62E1B0 flag helper (cdecl
	//  (thread, pair) with pair = {nodeWord, maskWord}):
	//  when pair[0] non-null, node
	//  SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}


	//  Purpose: state @0x611C00: TriggerGlobalScript
	//  0x591 (null) on this node; Decrease.
	static void State_611C00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x591, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x611B60: TriggerGlobalScript
	//  0x4EF {1} on this node; Decrease.
	static void State_611B60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (node)
			node->TriggerGlobalScript(0x4ef, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x611E20: TriggerGlobalScript
	//  0x4E2 {1} on this node; Decrease.
	static void State_611E20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (node)
			node->TriggerGlobalScript(0x4e2, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6163A0: Helper_613C00(thread,
	//  0) (shared weapon teardown helper); Decrease.
	static void State_6163A0(ScriptThread* thread, void*)
	{
		Helper_613C00(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6102A0:
	//  StoreMethodInformation(Handler_610250, -1,
	//  null, node, null); Decrease.
	static void State_6102A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610250, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6108D0:
	//  StoreMethodInformation(Handler_610830, -1,
	//  Handler_610250, node, GSA[393]); Decrease.
	static void State_6108D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610830, -1, &Handler_610250, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6163C0:
	//  StoreMethodInformation(Handler_610830, -1,
	//  Handler_611900, node, GSA[393]); Decrease.
	static void State_6163C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610830, -1, &Handler_611900, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619320:
	//  StoreMethodInformation(Handler_6191A0, -1,
	//  Handler_6191A0, node, GSA[393]); Decrease
	//  (self-reinstall park).
	static void State_619320(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6191A0, -1, &Handler_6191A0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619350:
	//  StoreMethodInformation(Handler_6191A0, -1,
	//  Handler_610200, node, GSA[393]); Decrease.
	static void State_619350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6191A0, -1, &Handler_610200, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619820:
	//  StoreMethodInformation(Handler_610830, -1,
	//  Handler_616450, node, GSA[393]); Decrease.
	static void State_619820(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610830, -1, &Handler_616450, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619850:
	//  StoreMethodInformation(Handler_610830, -1,
	//  Handler_6167D0, node, GSA[393]); Decrease.
	static void State_619850(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610830, -1, &Handler_6167D0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B790:
	//  StoreMethodInformation(Handler_61A6F0, -1,
	//  Handler_611900, node, GSA[393]); Decrease.
	static void State_61B790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_61A6F0, -1, &Handler_611900, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B7C0:
	//  StoreMethodInformation(Handler_61A6F0, -1,
	//  Handler_616450, node, GSA[393]); Decrease.
	static void State_61B7C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_61A6F0, -1, &Handler_616450, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B7F0:
	//  StoreMethodInformation(Handler_61A6F0, -1,
	//  Handler_6167D0, node, GSA[393]); Decrease.
	static void State_61B7F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_61A6F0, -1, &Handler_6167D0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C990:
	//  StoreMethodInformation(Handler_610200, -1,
	//  Handler_6191A0, node, GSA[393]); Decrease.
	static void State_61C990(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610200, -1, &Handler_6191A0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C9C0:
	//  StoreMethodInformation(Handler_610830, -1,
	//  Handler_61A6F0, node, GSA[393]); Decrease.
	static void State_61C9C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_610830, -1, &Handler_61A6F0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61CB40:
	//  StoreMethodInformation(Handler_619980, -1,
	//  Handler_61A230, node, GSA[393]); Decrease.
	static void State_61CB40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_619980, -1, &Handler_61A230, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61CEC0:
	//  StoreMethodInformation(Handler_61A6F0, -1,
	//  Handler_61CB70, node, GSA[393]); Decrease.
	static void State_61CEC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_61A6F0, -1, &Handler_61CB70, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x610800: Helper_6105D0
	//  (owning-handler resolver) writes its result
	//  through the state arg word; Decrease.
	static void State_610800(ScriptThread* thread, void* argWords)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (argWords)
			*(int*)argWords = resolved;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619380: marker 9 on node,
	//  params[0x30] = *argWords word, Helper_618C60
	//  (thread, 0); Decrease.
	static void State_619380(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x30, argWords ? *(const uint32_t*)argWords : 0);
		Helper_618C60(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6194E0: marker 9 on node,
	//  params[0x30] = *argWords word, Helper_616B90
	//  (thread, 0); Decrease.
	static void State_6194E0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x30, argWords ? *(const uint32_t*)argWords : 0);
		Helper_616B90(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B5D0: marker 9 on node,
	//  params[0x30] = *argWords word, Helper_616B90
	//  (thread, 0); Decrease.
	static void State_61B5D0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x30, argWords ? *(const uint32_t*)argWords : 0);
		Helper_616B90(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61A3B0: clear bits 26-27 of
	//  the flag word at params[0x60] node +0x20 ->
	//  +4 -> +0x34 when present; marker 9 on node,
	//  params[0x30] = *argWords word, Helper_616B90
	//  (thread, 0); Decrease.
	static void State_61A3B0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
		Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
		if (inner20)
		{
			Node* const inner4 = *(Node**)((char*)inner20 + 4);
			if (inner4)
				*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
		}
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x30, argWords ? *(const uint32_t*)argWords : 0);
		Helper_616B90(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619520: Helper_6105D0
	//  resolver; nonzero result -> Helper_617420
	//  (thread, 0); Decrease.
	static void State_619520(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_617420(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619560: Helper_6105D0
	//  resolver; nonzero result -> Helper_6176F0
	//  (thread, 0); Decrease.
	static void State_619560(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_6176F0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6195A0: Helper_6105D0
	//  resolver; nonzero result -> Helper_6179B0
	//  (thread, 0); Decrease.
	static void State_6195A0(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_6179B0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619660: Helper_6105D0
	//  resolver; nonzero result -> Helper_617C20
	//  (thread, 0); Decrease.
	static void State_619660(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_617C20(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6196A0: Helper_6105D0
	//  resolver; nonzero result -> Helper_617D10
	//  (thread, 0); Decrease.
	static void State_6196A0(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_617D10(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B710: Helper_6105D0
	//  resolver; nonzero result -> Helper_617C20
	//  (thread, 0); Decrease.
	static void State_61B710(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_617C20(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B750: Helper_6105D0
	//  resolver; nonzero result -> Helper_617D10
	//  (thread, 0); Decrease.
	static void State_61B750(ScriptThread* thread, void*)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
			Helper_617D10(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C720: when local slot 0
	//  set and slot 2 clear, set slot 2 and run
	//  Helper_616B10 (thread, 0); Decrease.
	//  (native reads [[thread+8]+4] indexed slots,
	//  modelled as current-frame local slots 0/2).
	static void State_61C720(ScriptThread* thread, void*)
	{
		if (thread->CurrentLocalSlot(0) != 0 && thread->CurrentLocalSlot(2) == 0)
		{
			thread->CurrentLocalSlot(2) = 1;
			Helper_616B10(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x6105D0 (thread, int* out):
	//  owning-handler resolver for weapon states.
	//  Reads params[0x58] node params[0x10] mode and
	//  params[0x20]/[0x28] presence: mode 6 or poll
	//  prop 0x1C == 0 on the params[0x20] node's parent
	//  clears the result. When set, requires the
	//  parent node to be the Common84 player node,
	//  then polls prop 0x8D2 on the parent, fires
	//  TriggerGlobalScript 0x26E {buf} on it and
	//  accepts when buf == 0 or one of three poll
	//  prop 7 reads on the 0x8D2 node is 0/6/8/3.
	//  Writes 1/0 to *out.
	static void Helper_6105D0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!out)
			return;
		int result = 1;
		Node* const node58 = ParamNode(node, 0x58);
		const uint32_t mode10 = ParamWord(node58, 0x10);
		thread->CurrentLocalSlot(0) = (int)mode10;
		if (mode10 == 6)
		{
			result = 0;
		}
		else
		{
			Node* const node20 = ParamNode(node, 0x20);
			Node* const node28 = ParamNode(node, 0x28);
			if (node20 && node28)
			{
				Node* const node20Parent = ParentNode(node20);
				uint32_t poll1c = 0;
				PollWord_869E80(node20Parent, 0x1c, poll1c);
				if (poll1c == 0)
					result = 0;
			}
		}
		if (result == 0)
		{
			*out = 0;
			return;
		}
		Node* const parent = ParentNode(node);
		if ((uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84))
		{
			*out = 1;
			return;
		}
		uint32_t prop8d2 = 0;
		PollWord_86A6A0(parent, 0x8d2, prop8d2);
		uint32_t trigBuf = 0;
		if (parent)
			parent->TriggerGlobalScript(0x26e, &trigBuf);
		if (trigBuf == 0)
		{
			*out = 1;
			return;
		}
		for (int i = 0; i < 4; ++i)
		{
			Node* const node8d2 = (Node*)(uintptr_t)prop8d2;
			uint32_t poll7 = 0;
			PollWord_869E80(node8d2, 7, poll7);
			if (i == 0 && poll7 == 0)
			{
				*out = 1;
				return;
			}
			if (i == 1 && poll7 == 6)
			{
				*out = 1;
				return;
			}
			if (i == 2 && poll7 == 8)
			{
				*out = 1;
				return;
			}
			if (i == 3 && poll7 == 3)
			{
				*out = 1;
				return;
			}
			prop8d2 = 0;
			PollWord_86A6A0(parent, 0x8d2, prop8d2);
		}
		*out = 0;
	}

	//  Purpose: native @0x6102D0 (thread,
	//  uint32_t* inout): distance-threshold check
	//  used by Handler_611900. Bail (no write) when a
	//  saved callstack exists. Distance from the
	//  Cache260 node world pos to inout[2..4] vec;
	//  params[0x20] node ranges 0x84/88/8C select
	//  thresholds 0.15/0.1/0.05; inout[0] = 1 when
	//  threshold >= inout[1] float, else 0 (and 0
	//  when the distance exceeds every range).
	static void Helper_6102D0(ScriptThread* thread, uint32_t* inout)
	{
		if (!inout || thread->HasSavedCallStack())
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		Vector4f pos;
		if (cache260)
			cache260->GetWorldPos(pos);
		float dx, dy, dz;
		std::memcpy(&dx, &inout[2], sizeof(dx));
		std::memcpy(&dy, &inout[3], sizeof(dy));
		std::memcpy(&dz, &inout[4], sizeof(dz));
		dx -= pos.x;
		dy -= pos.y;
		dz -= pos.z;
		const float len = sqrtf(dx * dx + dy * dy + dz * dz);
		Node* const node20 = ParamNode(node, 0x20);
		float thresh = 0.0f;
		if (ParamFloat(node20, 0x84) >= len)
			thresh = 0.15f;
		else if (ParamFloat(node20, 0x88) >= len)
			thresh = 0.1f;
		else if (ParamFloat(node20, 0x8c) >= len)
			thresh = 0.05f;
		else
		{
			inout[0] = 0;
			return;
		}
		float argF;
		std::memcpy(&argF, &inout[1], sizeof(argF));
		inout[0] = (thresh >= argF) ? 1 : 0;
	}

	//  Purpose: native @0x610760 (thread, int* out):
	//  weapon-mode classifier: params[0x5C] node
	//  params[0x6C] word in {0x11, 0x18..0x19,
	//  0x1B..0x20, 0x24, 0x26..0x27} -> *out = 1,
	//  else 0.
	static void Helper_610760(ScriptThread* thread, int* out)
	{
		(void)thread;
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node5c = ParamNode(node, 0x5c);
		const uint32_t mode = ParamWord(node5c, 0x6c);
		const bool ok = (mode == 0x11)
			|| (mode >= 0x18 && mode <= 0x19)
			|| (mode >= 0x1b && mode <= 0x20)
			|| (mode == 0x24)
			|| (mode >= 0x26 && mode <= 0x27);
		*out = ok ? 1 : 0;
	}

	//  Purpose: native @0x616B10 (thread, int):
	//  weapon teardown sender. When params[0x28] and
	//  params[0x20] exist and params[0x58] node
	//  params[0x1C] set: run Helper_611E50 (thread,
	//  pair{0, word}) and return when its buf[0] is
	//  set. Else (or when no saved callstack after
	//  the Helper_611E50 path): send -13 (null) to
	//  params[0x20] node, then when params[0x2C] and
	//  params[0x24] exist send -13 (null) to the
	//  params[0x24] node.
	static void Helper_616B10(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		if (ParamWord(node, 0x28) != 0 && node20)
		{
			Node* const node58 = ParamNode(node, 0x58);
			const uint32_t word1c = ParamWord(node58, 0x1c);
			if (word1c != 0)
			{
				uint32_t pair[2] = { 0, word1c };
				Helper_611E50(thread, pair);
				if (pair[0] != 0)
					return;
			}
			SendScript_869E60(node20, -13, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		if (ParamWord(node, 0x2c) == 0 || !node24)
			return;
		SendScript_869E60(node24, -13, nullptr);
	}

	//  Purpose: native @0x618C60 (thread, int):
	//  weapon slot rotation helper. When
	//  params[0x20] == params[0x30]: params[0x24]
	//  set -> markers 5/6/8/0xB on node, params
	//  [0x20] = params[0x24], params[0x24] = 0,
	//  params[0x2C] = 0, params[0x38] = params[0x20]
	//  node params[0x14] word; clear -> markers
	//  5/0xB, params[0x20] = 0, params[0x38] = -1.
	//  Else when params[0x24] == params[0x30]:
	//  marker 0xB, params[0x38] = params[0x20] node
	//  params[0x14], marker 6, params[0x24] = 0.
	//  Tail always: marker 0xB on node, params
	//  [0x38] = -1, TriggerGlobalScript 0x57E {0} on
	//  params[0x68] node; no saved callstack ->
	//  Helper_613C00 via the @0x48F360 trampoline
	//  (direct call, CurrentScriptNode = node).
	static void Helper_618C60(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t word20 = ParamWord(node, 0x20);
		const uint32_t word30 = ParamWord(node, 0x30);
		if (word20 == word30)
		{
			if (ParamWord(node, 0x24) == 0)
			{
				if (node)
					node->_86B4B0(5);
				if (node)
					node->_86B4B0(0xb);
				SetParamWord(node, 0x20, 0);
				SetParamWord(node, 0x38, 0xffffffff);
			}
			else
			{
				if (node)
					node->_86B4B0(5);
				SetParamWord(node, 0x20, ParamWord(node, 0x24));
				if (node)
					node->_86B4B0(6);
				SetParamWord(node, 0x24, 0);
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x2c, 0);
				Node* const node20 = ParamNode(node, 0x20);
				const uint32_t word14 = ParamWord(node20, 0x14);
				if (node)
					node->_86B4B0(0xb);
				SetParamWord(node, 0x38, word14);
			}
		}
		else if (ParamWord(node, 0x24) == word30)
		{
			Node* const node20 = ParamNode(node, 0x20);
			const uint32_t word14 = ParamWord(node20, 0x14);
			if (node)
				node->_86B4B0(0xb);
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x38, word14);
			SetParamWord(node, 0x24, 0);
		}
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, 0xffffffff);
		{
			uint32_t buf[1] = { 0 };
			Node* const node68 = ParamNode(node, 0x68);
			if (node68)
				node68->TriggerGlobalScript(0x57e, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_613C00(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
	}

	//  Purpose: native @0x611E50 (thread,
	//  uint32_t* pair): weapon-transfer helper used
	//  by Helper_616B10. pair[1] node -> parent ->
	//  grandparent node; when the grandparent has
	//  CacheScriptNode params[0xCC] property and poll
	//  prop 0 == 0xE, and (params[0x20] node
	//  params[0x20] in 1..5, or its params[0x14] is
	//  0xF/0x10): direction = normalize(worldPos of
	//  grandparent - worldPos of params[0x20] node's
	//  parent); TriggerGlobalScript 0x4F1 {grand-
	//  parent, 0, zeroVec, dir, -dir} on the params
	//  [0x20] parent poll-prop-1 node (saved-gated),
	//  again for params[0x24] parent when params
	//  [0x2C] set; marker 0xCF on CacheScriptNode,
	//  poll prop 0xBCD on list-65 Cache params[0x3BC]
	//  element params[0x14-of-params20], then
	//  TriggerGlobalScript 0xD7 {10.0f, node parent,
	//  poll, 0...} on the grandparent. pair[0] = 1
	//  on completion (saved bails leave it unwritten).
	static void Helper_611E50(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t result = 0;
		Node* const pairNode = (Node*)(uintptr_t)pair[1];
		Node* const parentNode = pairNode ? ParentNode(pairNode) : nullptr;
		Node* const grandNode = parentNode ? ParentNode(parentNode) : nullptr;
		if (grandNode)
		{
			bool ok = false;
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			grandNode->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(grandNode, 0, poll0);
				ok = (poll0 == 0xe);
			}
			if (ok)
			{
				Node* const node20 = ParamNode(node, 0x20);
				const uint32_t word20 = ParamWord(node20, 0x20);
				const uint32_t word14 = ParamWord(node20, 0x14);
				const bool inRange = (word20 >= 1 && word20 <= 5);
				if (inRange || word14 == 0xf || word14 == 0x10)
				{
					Vector4f wp1, wp2;
					grandNode->GetWorldPos(wp1);
					Node* const node20Parent = ParentNode(node20);
					uint32_t poll1Word = 0;
					PollWord_869E80(node20Parent, 1, poll1Word);
					if (node20Parent)
						node20Parent->GetWorldPos(wp2);
					float dx = wp1.x - wp2.x;
					float dy = wp1.y - wp2.y;
					float dz = wp1.z - wp2.z;
					const float len2 = dx * dx + dy * dy + dz * dz;
					if (len2 != 0.0f)
					{
						const float inv = 1.0f / sqrtf(len2);
						dx *= inv;
						dy *= inv;
						dz *= inv;
					}
					if (thread->HasSavedCallStack())
						return;
					Node* const trigNode = (Node*)(uintptr_t)poll1Word;
					uint32_t tbuf[11];
					tbuf[0] = (uint32_t)(uintptr_t)grandNode;
					tbuf[1] = 0;
					tbuf[2] = 0;
					tbuf[3] = 0;
					tbuf[4] = 0;
					std::memcpy(&tbuf[5], &dx, sizeof(dx));
					std::memcpy(&tbuf[6], &dy, sizeof(dy));
					std::memcpy(&tbuf[7], &dz, sizeof(dz));
					std::memcpy(&tbuf[8], &dx, sizeof(dx));
					tbuf[8] = (uint32_t)(-(int32_t)tbuf[8]);
					{
						float ndx = -dx, ndy = -dy, ndz = -dz;
						std::memcpy(&tbuf[8], &ndx, sizeof(ndx));
						std::memcpy(&tbuf[9], &ndy, sizeof(ndy));
						std::memcpy(&tbuf[10], &ndz, sizeof(ndz));
					}
					if (trigNode)
						trigNode->TriggerGlobalScript(0x4f1, tbuf);
					if (thread->HasSavedCallStack())
						return;
					if (ParamWord(node, 0x2c) != 0)
					{
						if (trigNode)
							trigNode->TriggerGlobalScript(0x4f1, tbuf);
						if (thread->HasSavedCallStack())
							return;
					}
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xcf);
					const uint32_t elemWord = ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), (int)word14);
					Node* const elemNode = (Node*)(uintptr_t)elemWord;
					uint32_t pollBcd = 0;
					PollWord_86A6A0(elemNode, 0xbcd, pollBcd);
					uint32_t tbuf2[11];
					tbuf2[0] = 0x41200000;
					tbuf2[1] = (uint32_t)(uintptr_t)ParentNode(node);
					tbuf2[2] = pollBcd;
					tbuf2[3] = 0;
					tbuf2[4] = 0;
					tbuf2[5] = 0;
					tbuf2[6] = 0;
					tbuf2[7] = 0;
					tbuf2[8] = 0;
					tbuf2[9] = 0;
					tbuf2[10] = 0;
					if (grandNode)
						grandNode->TriggerGlobalScript(0xd7, tbuf2);
					if (thread->HasSavedCallStack())
						return;
					result = 1;
				}
			}
		}
		pair[0] = result;
	}

	//  Purpose: native @0x613C00 (thread, int):
	//  weapon teardown / hand-swap for the current
	//  node. params[0x20] node params[0x14] index and
	//  Cache list-65 params[0x3BC] element
	//  params[0x38] poll 0x1F0 seed the swap. Fires
	//  TriggerScript 0x46/0x57 {0} then {1} on the
	//  parent poll-0x69F node and TriggerGlobalScript
	//  0x2E7 {params20/24 words} on the parent
	//  (saved-gated throughout). Main path (params
	//  [0x20] present, params[0x38] >= 0): Helper_
	//  62E110 on params[0x20]; type-216
	//  PerformOperation(0xB) list lookups keyed by
	//  params[0x14] ptr lists +0x10/+0x14; writes the
	//  swapped indices into params[0x20]/[0x24] node
	//  params[0x14]/[0x18]/[0x64], send -5 to the hand
	//  nodes, Helper_62E110/62E140+Trigger 0x165 on
	//  the left hand, params[0x2C] hand-mode flag,
	//  AddScriptProperty(0x35) on both hand parents,
	//  bone attach TriggerScript 0x45/0x56 for
	//  "R Hand"/"L Hand" on the poll-0x69F parent
	//  node, TriggerGlobalScript 0x324 {hand words}
	//  on the parent, copies params[0x20] node
	//  params[0x9C]/[0xA0] into params[0x58] node
	//  params[0x90]/[0x8C]. Cleanup path clears both
	//  hand slots via Helper_62E140. Tail: player
	//  (parent == Common84) fires 0x22D on params
	//  [0x10] node and 0x57F {0} on params[0x68] node
	//  when Cache params[0xA8] == 2; 0x580 on params
	//  [0x64] node; sends -6/-7 (null) to params
	//  [0x58] params[0xC] node by the Cache254 chain,
	//  -49 to params[0x5C] node, -39 to params[0x58]
	//  node, 0x584 on params[0x68] node, and 0x295 on
	//  Cache params[0x264] params[0x10] node for the
	//  player when poll prop 4 is clear.
	static void Helper_613C00(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		int idx14 = 0;
		if (node20)
			idx14 = (int)ParamWord(node20, 0x14);
		uint32_t poll1f0 = 0;
		if ((int32_t)ParamWord(node, 0x38) >= 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elem38 = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), (int32_t)ParamWord(node, 0x38));
			PollWord_86A6A0(elem38, 0x1f0, poll1f0);
		}
		{
			uint32_t poll69f = 0;
			PollWord_86A6A0(parent, 0x69f, poll69f);
			Node* const trigNode = (Node*)(uintptr_t)poll69f;
			uint32_t buf46 = 0;
			if (IsRegisteredNode(trigNode))
				trigNode->TriggerScript(0x46, 0x57, (const uint8_t*)&buf46);
			if (thread->HasSavedCallStack())
				return;
			PollWord_86A6A0(parent, 0x69f, poll69f);
			Node* const trigNode2 = (Node*)(uintptr_t)poll69f;
			buf46 = 1;
			if (IsRegisteredNode(trigNode2))
				trigNode2->TriggerScript(0x46, 0x57, (const uint8_t*)&buf46);
			if (thread->HasSavedCallStack())
				return;
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			if (parent)
				parent->TriggerGlobalScript(0x2e7, buf);
			if (thread->HasSavedCallStack())
				return;
			buf[0] = ParamWord(node, 0x24);
			if (parent)
				parent->TriggerGlobalScript(0x2e7, buf);
			if (thread->HasSavedCallStack())
				return;
		}
		bool mainPath = false;
		if (node20 && (int32_t)ParamWord(node, 0x38) >= 0)
		{
			mainPath = true;
			{
				uint32_t targetWord = ParamWord(node, 0x20);
				Helper_62E110(thread, (int*)&targetWord);
				if (thread->HasSavedCallStack())
					return;
			}
			DataType* const type216 = (DataType*)GlobalScriptsArray[216];
			if (idx14 >= 0)
			{
				if (node)
					node->_86B4B0(2);
				uint32_t bufB[3];
				bufB[0] = (uint32_t)idx14;
				bufB[1] = ParamWord(node20, 0x64);
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
				if (type216)
					PerformListOperation(type216, 0xb, bufB);
				if (ParamWord(node, 0x2c) != 0 && node24)
				{
					if (node)
						node->_86B4B0(2);
					bufB[0] = (uint32_t)idx14;
					bufB[1] = ParamWord(node24, 0x64);
					bufB[2] = StructWord(ParamWord(node, 0x14), 0x14);
					if (type216)
						PerformListOperation(type216, 0xb, bufB);
				}
			}
			const uint32_t word38 = ParamWord(node, 0x38);
			if (node)
				node->_86B4B0(1);
			SetParamWord(node20, 0x14, word38);
			if ((int32_t)word38 == 0xe)
			{
				if (node)
					node->_86B4B0(2);
				SetParamWord(node20, 0x18, ParamWord(node, 0x74));
			}
			SendScript_869E60(node20, -5, nullptr);
			if (thread->HasSavedCallStack())
				return;
			if (node)
				node->_86B4B0(2);
			{
				const uint32_t elemW = StructFieldListElem(ParamWord(node, 0x14), 0x10, type216, (int)word38);
				if (node)
					node->_86B4B0(0x13);
				SetParamWord(node20, 0x64, elemW);
			}
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x28, 1);
			{
				uint32_t zero = 0;
				Node* const node20Parent = ParentNode(node20);
				if (node20Parent)
					node20Parent->AddScriptProperty(0x35, &zero);
			}
			if (node24)
			{
				uint32_t one = 1;
				Node* const node24Parent = ParentNode(node24);
				if (node24Parent)
					node24Parent->AddScriptProperty(0x35, &one);
				const uint32_t word50 = ParamWord(node20, 0x50);
				if (node)
					node->_86B4B0(2);
				Node* const common84Node = (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
				Node* const poll4Node = ParamNode(common84Node, 0x58);
				uint32_t poll4 = 0;
				PollWord_869E80(poll4Node, 4, poll4);
				DataType* const type334 = (DataType*)GlobalScriptsArray[334];
				const uint32_t elem334 = StructFieldListElem(ParamWord(node, 0x14), 4, type334, (int)poll1f0);
				if (word50 == 0 || elem334 == 0 || poll4 != 0)
				{
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node24, 0x64, 0);
					if (node24Parent)
						node24Parent->TriggerGlobalScript(0x165, nullptr);
					if (thread->HasSavedCallStack())
						return;
					{
						uint32_t targetWord = ParamWord(node, 0x24);
						Helper_62E140(thread, (int*)&targetWord);
						if (thread->HasSavedCallStack())
							return;
					}
					if (node)
						node->_86B4B0(8);
					SetParamWord(node, 0x2c, 0);
				}
				else
				{
					{
						uint32_t targetWord = ParamWord(node, 0x24);
						Helper_62E110(thread, (int*)&targetWord);
						if (thread->HasSavedCallStack())
							return;
					}
					if (node)
						node->_86B4B0(1);
					SetParamWord(node24, 0x14, word38);
					SendScript_869E60(node24, -5, nullptr);
					if (thread->HasSavedCallStack())
						return;
					if (node)
						node->_86B4B0(2);
					const uint32_t elemW24 = StructFieldListElem(ParamWord(node, 0x14), 0x14, type216, (int)word38);
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node24, 0x64, elemW24);
					if (node)
						node->_86B4B0(8);
					SetParamWord(node, 0x2c, 1);
				}
			}
			{
				uint32_t poll69f = 0;
				PollWord_86A6A0(parent, 0x69f, poll69f);
				Node* const handNode = ParamWord(node20, 0x2c) == 0 ? node20 : ParentNode(node20);
				uint32_t buf[4];
				buf[0] = 0;
				buf[1] = (uint32_t)(uintptr_t)handNode;
				buf[2] = (uint32_t)(uintptr_t)"r_hand_default";
				buf[3] = (uint32_t)(uintptr_t)"R Hand";
				Node* const trigNode = (Node*)(uintptr_t)poll69f;
				if (IsRegisteredNode(trigNode))
					trigNode->TriggerScript(0x45, 0x56, (const uint8_t*)buf);
				if (thread->HasSavedCallStack())
					return;
			}
			{
				uint32_t buf[1] = { ParamWord(node, 0x20) };
				if (parent)
					parent->TriggerGlobalScript(0x324, buf);
				if (thread->HasSavedCallStack())
					return;
			}
			if (node24)
			{
				const uint32_t word50r = ParamWord(node20, 0x50);
				if (node)
					node->_86B4B0(2);
				DataType* const type334 = (DataType*)GlobalScriptsArray[334];
				const uint32_t elem334 = StructFieldListElem(ParamWord(node, 0x14), 4, type334, (int)poll1f0);
				if (word50r != 0 && elem334 != 0)
				{
					uint32_t poll69f = 0;
					PollWord_86A6A0(parent, 0x69f, poll69f);
					Node* const handNode = ParamWord(node24, 0x2c) == 0 ? node24 : ParentNode(node24);
					uint32_t buf[4];
					buf[0] = 1;
					buf[1] = (uint32_t)(uintptr_t)handNode;
					buf[2] = (uint32_t)(uintptr_t)"l_hand_default";
					buf[3] = (uint32_t)(uintptr_t)"L Hand";
					Node* const trigNode = (Node*)(uintptr_t)poll69f;
					if (IsRegisteredNode(trigNode))
						trigNode->TriggerScript(0x45, 0x56, (const uint8_t*)buf);
					if (thread->HasSavedCallStack())
						return;
					uint32_t buf324[1] = { ParamWord(node, 0x24) };
					if (parent)
						parent->TriggerGlobalScript(0x324, buf324);
					if (thread->HasSavedCallStack())
						return;
				}
			}
			{
				const uint32_t v9c = ParamWord(node20, 0x9c);
				if (node)
					node->_86B4B0(0x19);
				SetParamWord(ParamNode(node, 0x58), 0x90, v9c);
				const uint32_t va0 = ParamWord(node20, 0xa0);
				if (node)
					node->_86B4B0(0x18);
				SetParamWord(ParamNode(node, 0x58), 0x8c, va0);
			}
		}
		if (!mainPath)
		{
			if (node20)
			{
				if (node)
					node->_86B4B0(1);
				SetParamWord(node20, 0x14, 0xffffffff);
				uint32_t targetWord = ParamWord(node, 0x20);
				Helper_62E140(thread, (int*)&targetWord);
				if (thread->HasSavedCallStack())
					return;
			}
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x28, 0);
			if (node24)
			{
				if (node)
					node->_86B4B0(1);
				SetParamWord(node24, 0x14, 0xffffffff);
				uint32_t targetWord = ParamWord(node, 0x24);
				Helper_62E140(thread, (int*)&targetWord);
				if (thread->HasSavedCallStack())
					return;
			}
			if (node)
				node->_86B4B0(8);
			SetParamWord(node, 0x2c, 0);
		}
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const node10 = ParamNode(node, 0x10);
			if (node10)
				node10->TriggerGlobalScript(0x22d, nullptr);
			if (thread->HasSavedCallStack())
				return;
			if (ParamWord(CacheScriptNode, 0xa8) == 2)
			{
				uint32_t buf[1] = { 0 };
				Node* const node68 = ParamNode(node, 0x68);
				if (node68)
					node68->TriggerGlobalScript(0x57f, buf);
				if (thread->HasSavedCallStack())
					return;
			}
		}
		{
			Node* const node64 = ParamNode(node, 0x64);
			if (node64)
				node64->TriggerGlobalScript(0x580, nullptr);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			Node* const node58 = ParamNode(node, 0x58);
			Node* const node58c = ParamNode(node58, 0xc);
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const cache38 = ParamNode(cache254, 0x38);
			const bool condA = (!cache38 || ParamWord(cache38, 4) == 0) && ParamWord(node, 0x90) == 0;
			if (condA)
			{
				SendScript_869E60(node58c, -6, nullptr);
				if (thread->HasSavedCallStack())
					return;
			}
			else
			{
				SendScript_869E60(node58c, -7, nullptr);
				if (thread->HasSavedCallStack())
					return;
				if (node)
					node->_86B4B0(0x21);
				SetParamWord(node, 0x90, 0);
			}
			Node* const node5c = ParamNode(node, 0x5c);
			SendScript_869E60(node5c, -49, nullptr);
			if (thread->HasSavedCallStack())
				return;
			SendScript_869E60(node58, -39, nullptr);
			if (thread->HasSavedCallStack())
				return;
			Node* const node68b = ParamNode(node, 0x68);
			if (node68b)
				node68b->TriggerGlobalScript(0x584, nullptr);
			if (thread->HasSavedCallStack())
				return;
			if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
			{
				Node* const common84Node = (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
				Node* const poll4Node = ParamNode(common84Node, 0x58);
				uint32_t poll4 = 0;
				PollWord_869E80(poll4Node, 4, poll4);
				if (poll4 == 0)
				{
					Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
					Node* const target = ParamNode(cache264, 0x10);
					if (target)
						target->TriggerGlobalScript(0x295, nullptr);
				}
			}
		}
	}

	//  Purpose: native @0x613040 (thread, int):
	//  weapon slot synchronisation helper. Reads
	//  params[0x30] node params[0x14] index (mode
	//  0xB/0x12/0x13 special-cased via type-216 list
	//  diffs at params[0x14] lists +0xC/+0x10); player
	//  fires TriggerGlobalScript 0xE6 on the params
	//  [0x30] parent. Runs type-216 PerformOperation
	//  (0xB) lookups for params[0x20]/[0x24] hand
	//  indices, Helper_612740/612AA0 resolution when
	//  the right-hand index matches, then list-8/4/
	//  0x10 halving writes and the poll-0xAF2 /
	//  Helper_612630 fallback, ending in Helper_
	//  612AA0. Saved callstack bails at the 0xE6 and
	//  0x22D player triggers.
	static void Helper_613040(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node30 = ParamNode(node, 0x30);
		const int idx30 = (int)ParamWord(node30, 0x14);
		const int word1c30 = (int)ParamWord(node30, 0x1c);
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		auto performB = [&](uint32_t* buf) {
			if (type216)
				PerformListOperation(type216, 0xb, buf);
		};
		int local4 = 0;
		if (idx30 == 0xb || idx30 == 0x12)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			local4 = lst(0xc, 216, idx30) - lst(0x10, 216, idx30);
		}
		else if (idx30 != 0x13)
		{
			if (node)
				node->_86B4B0(2);
			local4 = lst(0xc, 216, idx30);
		}
		else
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			local4 = lst(0xc, 216, idx30) - lst(0x10, 216, idx30);
		}
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const node30Parent = ParentNode(node30);
			uint32_t poll2 = 0;
			PollWord_869E80(node30Parent, 2, poll2);
			uint32_t bufE6[3];
			bufE6[0] = poll2;
			bufE6[1] = ParamWord(node30, 0xb8);
			bufE6[2] = 0xffffffff;
			if (node30Parent)
				node30Parent->TriggerGlobalScript(0xe6, bufE6);
			if (thread->HasSavedCallStack())
				return;
		}
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		int idx20 = -1;
		int idx24 = -1;
		if (node20)
		{
			idx20 = (int)ParamWord(node20, 0x14);
			if (idx20 != -1)
			{
				if (node)
					node->_86B4B0(2);
				uint32_t buf[3];
				buf[0] = (uint32_t)idx20;
				buf[1] = ParamWord(node20, 0x64);
				buf[2] = StructWord(ParamWord(node, 0x14), 0x10);
				performB(buf);
			}
		}
		if (node24 && ParamWord(node, 0x2c) != 0)
		{
			idx24 = (int)ParamWord(node24, 0x14);
			if (idx24 != -1)
			{
				if (node)
					node->_86B4B0(2);
				uint32_t buf[3];
				buf[0] = (uint32_t)idx24;
				buf[1] = ParamWord(node24, 0x64);
				buf[2] = StructWord(ParamWord(node, 0x14), 0x14);
				performB(buf);
			}
		}
		if (idx20 == idx30)
		{
			uint32_t bufR[2];
			bufR[0] = (uint32_t)idx30;
			bufR[1] = (uint32_t)idx30;
			if (idx24 == -1)
			{
				Helper_612740(thread, bufR);
				if (bufR[0] != 0)
				{
					if (node)
						node->_86B4B0(2);
					const int v = lst(0x10, 216, idx20);
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node20, 0x64, (uint32_t)v);
				}
			}
			else
			{
				Helper_612AA0(thread, bufR);
				if (bufR[0] != 0)
				{
					if (node)
						node->_86B4B0(2);
					const int v = lst(0x10, 216, idx20);
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node20, 0x64, (uint32_t)v);
					if (node)
						node->_86B4B0(2);
					const int v2 = lst(0x14, 216, idx20);
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node24, 0x64, (uint32_t)v2);
				}
			}
			if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
			{
				Node* const node10 = ParamNode(node, 0x10);
				if (node10)
					node10->TriggerGlobalScript(0x22d, nullptr);
				if (thread->HasSavedCallStack())
					return;
			}
		}
		if (node)
			node->_86B4B0(2);
		if (node)
			node->_86B4B0(2);
		{
			uint32_t buf[3];
			buf[0] = (uint32_t)idx30;
			buf[1] = (uint32_t)(lst(0x8, 216, idx30) + (int)ParamWord(node30, 0x80));
			buf[2] = StructWord(ParamWord(node, 0x14), 0x8);
			performB(buf);
			if ((int)buf[1] < lst(0x8, 216, idx30))
			{
				if (node)
					node->_86B4B0(2);
				uint32_t buf2[3];
				buf2[0] = (uint32_t)idx30;
				buf2[1] = StructWord(ParamWord(node, 0x14), 0x8);
				buf2[2] = buf[1];
				performB(buf2);
			}
		}
		if (node)
			node->_86B4B0(2);
		if (lst(0x4, 334, word1c30) == 0 || lst(0x10, 216, idx30) == 0)
		{
			if (node)
				node->_86B4B0(0xcf);
			uint32_t pollAf2 = 0;
			PollWord_86A6A0(node, 0xaf2, pollAf2);
			if (node)
				node->_86B4B0(2);
			if (pollAf2 == 0 || lst(0x4, 334, word1c30) == 0)
			{
				uint32_t bufR[2];
				bufR[0] = (uint32_t)idx30;
				bufR[1] = (uint32_t)idx30;
				Helper_612740(thread, bufR);
				return;
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[3];
				buf[0] = (uint32_t)idx30;
				buf[1] = StructWord(ParamWord(node, 0x14), 0x10);
				buf[2] = (uint32_t)(int)((float)lst(0x10, 216, idx30) * 0.5f);
				performB(buf);
			}
			if (node)
				node->_86B4B0(2);
			if (lst(0x10, 216, idx30) < 1)
			{
				if (node)
					node->_86B4B0(2);
				uint32_t buf[3];
				buf[0] = (uint32_t)idx30;
				buf[1] = StructWord(ParamWord(node, 0x14), 0x10);
				buf[2] = 1;
				performB(buf);
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[3];
				buf[0] = (uint32_t)idx30;
				buf[1] = StructWord(ParamWord(node, 0x14), 0x14);
				buf[2] = (uint32_t)lst(0x10, 216, idx30);
				performB(buf);
			}
			{
				uint32_t bufR[2];
				bufR[0] = (uint32_t)idx30;
				bufR[1] = (uint32_t)idx30;
				Helper_612AA0(thread, bufR);
			}
			return;
		}
		if (node)
			node->_86B4B0(0xcf);
		uint32_t pollAf2b = 0;
		PollWord_86A6A0(node, 0xaf2, pollAf2b);
		if (node)
			node->_86B4B0(2);
		{
			uint32_t bufR[2];
			bufR[0] = (uint32_t)local4;
			bufR[1] = (uint32_t)idx30;
			uint32_t res630 = 0;
			Helper_612630(thread, bufR);
			res630 = bufR[0];
			if (pollAf2b != 0 && lst(0x4, 334, word1c30) == 0 && res630 != 0)
			{
				int halfSrc = 0;
				if (ParamWord(node, 0x28) == 0 || ParamWord(node20, 0x14) != (uint32_t)idx30)
				{
					if (node)
						node->_86B4B0(2);
					if (node)
						node->_86B4B0(2);
					halfSrc = lst(0x10, 216, idx30);
				}
				else
				{
					if (node)
						node->_86B4B0(2);
					halfSrc = (int)ParamWord(node20, 0x64);
				}
				{
					uint32_t buf[3];
					buf[0] = (uint32_t)idx30;
					buf[1] = StructWord(ParamWord(node, 0x14), 0x10);
					buf[2] = (uint32_t)(int)((float)halfSrc * 0.5f);
					performB(buf);
				}
				if (node)
					node->_86B4B0(2);
				if (lst(0x10, 216, idx30) < 1)
				{
					if (node)
						node->_86B4B0(2);
					uint32_t buf[3];
					buf[0] = (uint32_t)idx30;
					buf[1] = StructWord(ParamWord(node, 0x14), 0x10);
					buf[2] = 1;
					performB(buf);
				}
				if (node)
					node->_86B4B0(2);
				if (node)
					node->_86B4B0(2);
				{
					uint32_t buf[3];
					buf[0] = (uint32_t)idx30;
					buf[1] = StructWord(ParamWord(node, 0x14), 0x14);
					buf[2] = (uint32_t)lst(0x10, 216, idx30);
					performB(buf);
				}
				{
					uint32_t bufA[2];
					bufA[0] = (uint32_t)local4;
					bufA[1] = (uint32_t)idx30;
					Helper_612AA0(thread, bufA);
				}
				if (!thread->HasSavedCallStack() && ParamWord(node, 0x28) != 0 && ParamWord(node20, 0x14) == (uint32_t)idx30)
				{
					if (node)
						node->_86B4B0(2);
					const int v = lst(0x10, 216, idx30);
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node20, 0x64, (uint32_t)v);
				}
			}
		}
	}

	//  Purpose: native @0x612630 (thread,
	//  uint32_t* buf): marker 0xCF on node, poll
	//  0xAF2 word and poll prop 1 on node. When
	//  poll1 != 7 or no Cache params[0x2B0] node:
	//  buf[0] = poll0xAF2. Else buf[1] selects a word
	//  from the Cache params[0x2B0] node params
	//  (0x190/194/198/19C/1A0/1A4 for modes
	//  0/1/6/5/3/0x10); buf[0] = 1 when both the
	//  poll and the selected word are set, else 0.
	static void Helper_612630(ScriptThread* thread, uint32_t* buf)
	{
		(void)thread;
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xcf);
		uint32_t pollAf2 = 0;
		PollWord_86A6A0(node, 0xaf2, pollAf2);
		uint32_t poll1 = 0;
		PollWord_869E80(node, 1, poll1);
		Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
		if (poll1 != 7 || !cache2b0)
		{
			buf[0] = pollAf2;
			return;
		}
		uint32_t selected = 0;
		switch (buf[1])
		{
		case 0: selected = ParamWord(cache2b0, 0x190); break;
		case 1: selected = ParamWord(cache2b0, 0x194); break;
		case 6: selected = ParamWord(cache2b0, 0x198); break;
		case 5: selected = ParamWord(cache2b0, 0x19c); break;
		case 3: selected = ParamWord(cache2b0, 0x1a0); break;
		case 0x10: selected = ParamWord(cache2b0, 0x1a4); break;
		default: break;
		}
		buf[0] = (pollAf2 != 0 && selected != 0) ? 1 : 0;
	}

	//  Purpose: native @0x612740 (thread,
	//  uint32_t* buf): weapon amount resolver.
	//  Polls prop 0xA76 on node; buf[0] = 0 when it
	//  does not exceed the params[0x14] list-0x10
	//  element buf[1]. Player path checks the Cache
	//  params[0x2B0]/[0x254] chains via marker 0xC.
	//  Otherwise type-216 PerformOperation(0xB)
	//  writes the list-8 amount minus list-0x10
	//  amount plus the poll into list 8; when the
	//  remainder fits list 8, writes the complement
	//  into lists 8/0x10 and buf[0] = 1; when list 8
	//  is positive, writes the summed amount into
	//  list 0x10 and buf[0] = 1.
	static void Helper_612740(ScriptThread* thread, uint32_t* buf)
	{
		(void)thread;
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		auto performB = [&](uint32_t* b) {
			if (type216)
				PerformListOperation(type216, 0xb, b);
		};
		uint32_t result = 0;
		if (node)
			node->_86B4B0(0xcf);
		uint32_t pollA76 = 0;
		PollWord_86A6A0(node, 0xa76, pollA76);
		const int a76 = (int)pollA76;
		const int idx = (int)buf[1];
		if (node)
			node->_86B4B0(2);
		if (a76 <= lst(0x10, 216, idx))
		{
			buf[0] = 0;
			return;
		}
		bool playerBlocked = false;
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			const uint32_t w50 = ParamWord(cache2b0, 0x50);
			if (node)
				node->_86B4B0(0xc);
			//  Native @0x612807 reads the record at w50, its field word at +4
			//  and two list-header hops; the port stores the list handle in
			//  the field, so the checked accessor performs the index.
			const int elem334 = (int)ListElemByType(334, StructWord(w50, 4), idx);
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const cache28 = ParamNode(cache254, 0x28);
			const int w24 = (int)ParamWord(cache28, 0x24);
			if (elem334 == 0 && w24 == 0)
				playerBlocked = true;
		}
		if (!playerBlocked)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = (uint32_t)idx;
			bufB[1] = (uint32_t)(lst(0x8, 216, idx) - lst(0x10, 216, idx) + a76);
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x8);
			performB(bufB);
		}
		if (node)
			node->_86B4B0(2);
		const int rem = a76 - lst(0x10, 216, idx);
		if (node)
			node->_86B4B0(2);
		if (rem <= lst(0x8, 216, idx))
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = (uint32_t)idx;
			bufB[1] = (uint32_t)(lst(0x8, 216, idx) - rem);
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x8);
			performB(bufB);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB2[1] = { StructWord(ParamWord(node, 0x14), 0x10) };
			performB(bufB2);
			buf[0] = 1;
			return;
		}
		if (node)
			node->_86B4B0(2);
		if (lst(0x8, 216, idx) > 0)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = (uint32_t)idx;
			bufB[1] = (uint32_t)(lst(0x10, 216, idx) + lst(0x8, 216, idx));
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
			performB(bufB);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB2[1] = { StructWord(ParamWord(node, 0x14), 0x8) };
			performB(bufB2);
			result = 1;
		}
		buf[0] = result;
	}

	//  Purpose: native @0x612AA0 (thread,
	//  uint32_t* buf): two-hand weapon amount
	//  resolver. Polls prop 0xA76 on node; the
	//  player Cache chains (marker 0xC) may zero it.
	//  Type-216 PerformOperation(0xB) writes into
	//  lists 8/0x10/0x14 by the params[0x28]/[0x2C]
	//  hand modes; buf[0] receives the residual
	//  list-8 amount (or 0 when list 8 is empty).
	static void Helper_612AA0(ScriptThread* thread, uint32_t* buf)
	{
		(void)thread;
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		auto performB = [&](uint32_t* b) {
			if (type216)
				PerformListOperation(type216, 0xb, b);
		};
		if (node)
			node->_86B4B0(0xcf);
		uint32_t pollA76 = 0;
		PollWord_86A6A0(node, 0xa76, pollA76);
		const int a76 = (int)pollA76;
		const int idx = (int)buf[1];
		bool playerBlocked = false;
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			const uint32_t w50 = ParamWord(cache2b0, 0x50);
			if (node)
				node->_86B4B0(0xc);
			//  Native @0x612807 reads the record at w50, its field word at +4
			//  and two list-header hops; the port stores the list handle in
			//  the field, so the checked accessor performs the index.
			const int elem334 = (int)ListElemByType(334, StructWord(w50, 4), idx);
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const cache28 = ParamNode(cache254, 0x28);
			if (elem334 == 0 && ParamWord(cache28, 0x24) == 0)
				playerBlocked = true;
		}
		if (!playerBlocked)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = (uint32_t)idx;
			bufB[1] = (uint32_t)(lst(0x8, 216, idx) - lst(0x14, 216, idx) - lst(0x10, 216, idx) + a76 * 2);
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x8);
			performB(bufB);
		}
		if (node)
			node->_86B4B0(2);
		if (lst(0x8, 216, idx) < 1)
		{
			buf[0] = 0;
			return;
		}
		int iStack10 = 1;
		int localC = 0;
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		if (ParamWord(node, 0x28) == 0 || ParamWord(node, 0x2c) == 0)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			localC = a76 * 2 - lst(0x14, 216, idx) - lst(0x10, 216, idx);
		}
		else if (node20 && node24)
		{
			localC = a76 * 2 - (int)ParamWord(node24, 0x64) - (int)ParamWord(node20, 0x64);
		}
		if (node)
			node->_86B4B0(2);
		int result;
		if (localC < lst(0x8, 216, idx))
		{
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = (uint32_t)idx;
			bufB[1] = (uint32_t)a76;
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
			performB(bufB);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB2[2];
			bufB2[0] = StructWord(ParamWord(node, 0x14), 0x14);
			bufB2[1] = (uint32_t)a76;
			performB(bufB2);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			result = lst(0x8, 216, idx) - (int)bufB2[0];
		}
		else
		{
			result = 0;
			if (node)
				node->_86B4B0(2);
			const int half = (int)((float)lst(0x8, 216, idx) * 0.5f);
			iStack10 = half;
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = (uint32_t)idx;
			bufB[1] = (uint32_t)(lst(0x10, 216, idx) + half);
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
			performB(bufB);
			if (node)
				node->_86B4B0(2);
			if (a76 < lst(0x10, 216, idx))
			{
				if (node)
					node->_86B4B0(2);
				uint32_t bufB2[2];
				bufB2[0] = StructWord(ParamWord(node, 0x14), 0x10);
				bufB2[1] = (uint32_t)a76;
				performB(bufB2);
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB3[2];
			bufB3[0] = StructWord(ParamWord(node, 0x14), 0x14);
			bufB3[1] = (uint32_t)(lst(0x14, 216, idx) + iStack10);
			performB(bufB3);
			if (node)
				node->_86B4B0(2);
			if (a76 < lst(0x14, 216, idx))
			{
				if (node)
					node->_86B4B0(2);
				uint32_t bufB4[2];
				bufB4[0] = StructWord(ParamWord(node, 0x14), 0x14);
				bufB4[1] = (uint32_t)a76;
				performB(bufB4);
			}
			if (node)
				node->_86B4B0(2);
			{
				const uint32_t parity = (uint32_t)lst(0x8, 216, idx) & 0x80000001u;
				const bool odd = parity != 0;
				if (odd && (lst(0x10, 216, idx) < a76 || lst(0x10, 216, idx) < a76))
				{
					if (node)
						node->_86B4B0(2);
					if (node)
						node->_86B4B0(2);
					uint32_t bufB5[2];
					bufB5[0] = StructWord(ParamWord(node, 0x14), 0x10);
					bufB5[1] = (uint32_t)a76;
					performB(bufB5);
				}
			}
			if (node)
				node->_86B4B0(2);
		}
		{
			uint32_t bufB6[2];
			bufB6[0] = StructWord(ParamWord(node, 0x14), 0x10);
			bufB6[1] = (uint32_t)a76;
			performB(bufB6);
		}
		buf[0] = (uint32_t)result;
	}

	//  Purpose: native @0x613870 (thread,
	//  uint32_t* out): weapon-use permission check.
	//  Player branch (parent == Common84): params
	//  [0x5C] node params[0x6C] == 0x11 polls prop
	//  0x1235 on it, else poll prop 4 (zero -> allow)
	//  then poll prop 1 mode selects prop 0xD5B
	//  (mode 1), 0xD5A (modes 2/0x19) or 0x10FA;
	//  *out = 0 when that prop is zero, else 1.
	//  Non-player branch: *out = 1 unless the
	//  CacheCC property check / poll 0x2B5 / selected
	//  prop all pass, in which case Helper_62E180
	//  (thread, {params[0x20] word, 4}) runs and
	//  *out = 1 when no saved callstack remains.
	static void Helper_613870(ScriptThread* thread, uint32_t* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node5c = ParamNode(node, 0x5c);
		uint32_t result = 1;
		auto selectProp = [&](uint32_t& propId) -> bool {
			uint32_t poll4 = 0;
			PollWord_869E80(node5c, 4, poll4);
			if (poll4 == 0)
				return false;
			uint32_t mode1 = 0;
			PollWord_869E80(node5c, 1, mode1);
			if (mode1 == 1)
			{
				if (node)
					node->_86B4B0(0xcf);
				propId = 0xd5b;
				return true;
			}
			PollWord_869E80(node5c, 4, poll4);
			PollWord_869E80(node5c, 1, mode1);
			if (mode1 != 2)
			{
				PollWord_869E80(node5c, 4, poll4);
				PollWord_869E80(node5c, 1, mode1);
				if (mode1 != 0x19)
				{
					if (node)
						node->_86B4B0(0xcf);
					propId = 0x10fa;
					return true;
				}
			}
			if (node)
				node->_86B4B0(0xcf);
			propId = 0xd5a;
			return true;
		};
		if ((uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t poll4 = 0;
			PollWord_869E80(parent, 4, poll4);
			if (poll4 == 0)
			{
				*out = result;
				return;
			}
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x1c0) };
			if (node5c)
				node5c->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				*out = result;
				return;
			}
			uint32_t poll2b5 = 0;
			PollWord_86A6A0(node5c, 0x2b5, poll2b5);
			if (poll2b5 != 0)
			{
				*out = result;
				return;
			}
			uint32_t propId = 0;
			if (!selectProp(propId))
			{
				*out = result;
				return;
			}
			uint32_t pollProp = 0;
			PollWord_86A6A0(node5c, (int)propId, pollProp);
			if (pollProp == 0)
			{
				uint32_t pair[2];
				pair[0] = ParamWord(node, 0x20);
				pair[1] = 4;
				Helper_62E180(thread, pair);
				if (!thread->HasSavedCallStack())
					*out = result;
				return;
			}
			*out = result;
			return;
		}
		uint32_t propId;
		if (ParamWord(node5c, 0x6c) == 0x11)
		{
			if (node)
				node->_86B4B0(0xcf);
			propId = 0x1235;
		}
		else
		{
			if (!selectProp(propId))
			{
				*out = result;
				return;
			}
		}
		uint32_t pollProp = 0;
		PollWord_86A6A0(node5c, (int)propId, pollProp);
		if (pollProp == 0)
			result = 0;
		*out = result;
	}

	//  Purpose: native @0x614640 (thread,
	//  uint32_t* buf): scans Common params[0x16C]
	//  count, polling prop 0x1F0 on node (with
	//  marker 0xCF) until it equals buf[1]; writes
	//  the matching index (or 0) to buf[0].
	static void Helper_614640(ScriptThread* thread, uint32_t* buf)
	{
		(void)thread;
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		const int maxIdx = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
		if (maxIdx < 0)
		{
			buf[0] = 0;
			return;
		}
		for (int i = 0; i <= maxIdx; ++i)
		{
			if (node)
				node->_86B4B0(0xcf);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(node, 0x1f0, poll1f0);
			if (poll1f0 == buf[1])
			{
				buf[0] = (uint32_t)i;
				return;
			}
		}
		buf[0] = 0;
	}

	//  Purpose: native @0x6170C0 (thread,
	//  uint32_t* buf): weapon switch commit helper.
	//  Polls 0x1F0 on node; when the type-334 list
	//  element is empty, PerformOperation(0xB,
	//  {poll, 1, params[0x14] head}) and the
	//  params[0x28]-gated params[0x38] copy. Runs
	//  Helper_612630 on {0, buf[0]}; when nonzero:
	//  marker 2, mode 0x11 (params[0x5C] params
	//  [0x6C]) -> marker 6, poll 0x14, marker 0x14,
	//  type-216 PerformOperation(9), else type-334
	//  PerformOperation(0xB) into list +4; params
	//  [0x38] copy when buf[0] matches the right
	//  hand index; poll 0xA76 -> PerformOperation
	//  (0xB) into list +0x14 when buf[1] set. When
	//  buf[1] set (outside the 612630 gate too):
	//  PerformOperation(0xB) into list +0x10.
	//  buf[2] set -> params[0x38] = buf[0] and
	//  Helper_613C00 (thread, 0).
	static void Helper_6170C0(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		if (node)
			node->_86B4B0(0xcf);
		uint32_t poll1f0 = 0;
		PollWord_86A6A0(node, 0x1f0, poll1f0);
		const int idx1f0 = (int)poll1f0;
		if (node)
			node->_86B4B0(2);
		const uint32_t head14 = StructWord(ParamWord(node, 0x14), 0);
		if (chainElem(head14, 334, idx1f0) == 0)
		{
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = poll1f0;
			bufB[1] = 1;
			bufB[2] = head14;
			if (type334)
				PerformListOperation(type334, 0xb, bufB);
			Node* const node20 = ParamNode(node, 0x20);
			if (ParamWord(node, 0x28) != 0 && node20)
			{
				const int word1c = (int)ParamWord(node20, 0x1c);
				uint32_t poll7 = 0;
				PollWord_869E80(node20, 7, poll7);
				if (word1c < idx1f0 && poll7 != 0)
				{
					if (node)
						node->_86B4B0(0xb);
					SetParamWord(node, 0x38, buf[0]);
				}
			}
		}
		uint32_t buf630[2];
		buf630[0] = 0;
		buf630[1] = buf[0];
		Helper_612630(thread, buf630);
		if (buf630[0] != 0)
		{
			if (node)
				node->_86B4B0(2);
			if (chainElem(StructWord(ParamWord(node, 0x14), 4), 334, idx1f0) == 0)
			{
				Node* const node5c = ParamNode(node, 0x5c);
				if (ParamWord(node5c, 0x6c) == 0x11)
				{
					if (node)
						node->_86B4B0(6);
					uint32_t poll14 = ParamWord(CacheScriptNode, 0x3bc);
					PollWord_869E80(node, 0x14, poll14);
					if (node)
						node->_86B4B0(0x14);
					uint32_t bufB[2];
					bufB[0] = poll1f0;
					bufB[1] = poll14;
					if (type216)
						PerformListOperation(type216, 9, bufB);
				}
				else
				{
					if (node)
						node->_86B4B0(2);
					uint32_t bufB[3];
					bufB[0] = poll1f0;
					bufB[1] = 1;
					bufB[2] = StructWord(ParamWord(node, 0x14), 4);
					if (type334)
						PerformListOperation(type334, 0xb, bufB);
				}
				Node* const node20b = ParamNode(node, 0x20);
				if (ParamWord(node, 0x28) != 0 && buf[0] == ParamWord(node20b, 0x14))
				{
					if (node)
						node->_86B4B0(0xb);
					SetParamWord(node, 0x38, buf[0]);
				}
			}
			if (buf[1] != 0)
			{
				if (node)
					node->_86B4B0(2);
				if (node)
					node->_86B4B0(0xcf);
				uint32_t pollA76 = 0;
				PollWord_86A6A0(node, 0xa76, pollA76);
				uint32_t bufB[3];
				bufB[0] = buf[0];
				bufB[1] = pollA76;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x14);
				if (type216)
					PerformListOperation(type216, 0xb, bufB);
			}
		}
		if (buf[1] != 0)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(0xcf);
			uint32_t pollA76 = 0;
			PollWord_86A6A0(node, 0xa76, pollA76);
			uint32_t bufB[3];
			bufB[0] = buf[0];
			bufB[1] = pollA76;
			bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
			if (type216)
				PerformListOperation(type216, 0xb, bufB);
		}
		if (buf[2] != 0)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, buf[0]);
			Helper_613C00(thread, 0);
		}
	}

	//  Purpose: native @0x6179B0 (thread, int):
	//  previous-weapon scan. Walks the type-334 list
	//  downward from Common params[0x16C], resolving
	//  each index via Helper_614640, skipping poll
	//  prop 0 modes 6/8, requiring list-216 amounts
	//  in list 8 or 0x10 and Helper_613870 approval.
	//  On exhaustion falls back to index 0xE check;
	//  writes params[0x38] (or -1 + Trigger 0x57E)
	//  and runs Helper_613C00.
	static void Helper_6179B0(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		int idx = (int)ParamWord(CommonScriptNode, 0x16c);
		int found = -1;
		bool exhausted = false;
		while (true)
		{
			int curIdx = idx;
			bool haveElem = false;
			while (true)
			{
				if (curIdx < 1)
				{
					exhausted = true;
					break;
				}
				--curIdx;
				if (node)
					node->_86B4B0(2);
				if (lst(0, 334, curIdx) != 0)
				{
					haveElem = true;
					break;
				}
			}
			if (exhausted)
				break;
			if (!haveElem)
				break;
			idx = curIdx;
			uint32_t buf640[2];
			buf640[0] = 0;
			buf640[1] = (uint32_t)curIdx;
			Helper_614640(thread, buf640);
			if (thread->HasSavedCallStack())
				return;
			if (node)
				node->_86B4B0(0xcf);
			found = (int)buf640[0];
			uint32_t poll0a = 0, poll0b = 0;
			PollWord_869E80(node, 0, poll0a);
			if (node)
				node->_86B4B0(0xcf);
			PollWord_869E80(node, 0, poll0b);
			if (poll0a == 6 || poll0b == 8)
				continue;
			if (node)
				node->_86B4B0(2);
			if (lst(0x8, 216, found) < 1)
			{
				if (node)
					node->_86B4B0(2);
				if (lst(0x10, 216, found) < 1)
					continue;
			}
			uint32_t allow = 0;
			Helper_613870(thread, &allow);
			if (allow == 0)
				continue;
			break;
		}
		if (exhausted || found < 0)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(0xcf);
			uint32_t poll1f0fb = 0;
			PollWord_86A6A0(node, 0x1f0, poll1f0fb);
			found = 0xe;
			uint32_t allowFb = 0;
			Helper_613870(thread, &allowFb);
			if (lst(0, 334, (int)poll1f0fb) == 0 || allowFb == 0)
			{
				if (node)
					node->_86B4B0(0xb);
				SetParamWord(node, 0x38, 0xffffffff);
				uint32_t buf[1] = { 0 };
				if (node)
					node->TriggerGlobalScript(0x57e, buf);
				if (thread->HasSavedCallStack())
					return;
				Helper_613C00(thread, 0);
				return;
			}
		}
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, (uint32_t)found);
		Helper_613C00(thread, 0);
	}

	//  Purpose: native @0x617C20 (thread, int):
	//  poll prop 5 node word+0x7C bits 12-16 select
	//  the next weapon index (0x1E000 -> params[0x20]
	//  node params[0xA4], else the extracted field);
	//  marker 0xB, params[0x38] = index; when the
	//  right hand index differs: marker 0xC,
	//  params[0x3C] = 1, Helper_613C00.
	static void Helper_617C20(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t node5 = 0;
		PollWord_869E80(node, 5, node5);
		if (node5 == 0)
			return;
		PollWord_869E80(node, 5, node5);
		Node* const node5obj = (Node*)(uintptr_t)node5;
		uint32_t word7c = node5obj ? *(const uint32_t*)((const char*)node5obj + 0x7c) : 0;
		if ((word7c & 0x1f000) == 0x1f000)
			return;
		PollWord_869E80(node, 5, node5);
		Node* const node5obj2 = (Node*)(uintptr_t)node5;
		word7c = node5obj2 ? *(const uint32_t*)((const char*)node5obj2 + 0x7c) : 0;
		int idx;
		if ((word7c & 0x1f000) == 0x1e000)
		{
			Node* const node20 = ParamNode(node, 0x20);
			if (!node20)
				return;
			idx = (int)ParamWord(node20, 0xa4);
		}
		else
		{
			PollWord_869E80(node, 5, node5);
			Node* const node5obj3 = (Node*)(uintptr_t)node5;
			word7c = node5obj3 ? *(const uint32_t*)((const char*)node5obj3 + 0x7c) : 0;
			idx = (int32_t)((int32_t)word7c << 0xf) >> 0x1b;
		}
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, (uint32_t)idx);
		Node* const node20b = ParamNode(node, 0x20);
		if (node20b && ParamWord(node20b, 0x14) != (uint32_t)idx)
		{
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x3c, 1);
			Helper_613C00(thread, 0);
		}
	}

	//  Purpose: native @0x617D10 (thread, int):
	//  first-available weapon scan: for each index
	//  != right-hand params[0x14], poll 0x1F0 and
	//  check the type-334 list element; on hit write
	//  params[0x38] = index, marker 0xC, params
	//  [0x3C] = 0, Helper_613C00 and return.
	static void Helper_617D10(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node20 = ParamNode(node, 0x20);
		if (!node20)
			return;
		const int maxIdx = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
		if (maxIdx < 0)
			return;
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		for (int i = 0; i <= maxIdx; ++i)
		{
			if (i != (int)ParamWord(node20, 0x14))
			{
				if (node)
					node->_86B4B0(2);
				if (node)
					node->_86B4B0(0xcf);
				uint32_t poll1f0 = 0;
				PollWord_86A6A0(node, 0x1f0, poll1f0);
				const uint32_t head14 = StructWord(ParamWord(node, 0x14), 0);
				if (chainElem(head14, 334, (int)poll1f0) != 0)
				{
					if (node)
						node->_86B4B0(0xb);
					SetParamWord(node, 0x38, (uint32_t)i);
					if (node)
						node->_86B4B0(0xc);
					SetParamWord(node, 0x3c, 0);
					Helper_613C00(thread, 0);
					return;
				}
			}
		}
	}

	//  Purpose: native @0x617E10 (thread,
	//  uint32_t* buf): explicit weapon select.
	//  Poll 0x1F0 on node; when its type-334 element
	//  exists and buf[0] has list-216 amount in list
	//  8 or 0x10 and Helper_613870 allows: marker
	//  0xB, params[0x38] = buf[0], TriggerGlobalScript
	//  0x4D4 {buf[0]} on node; no saved -> Helper_
	//  613C00 (thread, 0).
	static void Helper_617E10(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		if (node)
			node->_86B4B0(0xcf);
		uint32_t poll1f0 = 0;
		PollWord_86A6A0(node, 0x1f0, poll1f0);
		if (node)
			node->_86B4B0(2);
		const uint32_t head14 = StructWord(ParamWord(node, 0x14), 0);
		if (chainElem(head14, 334, (int)poll1f0) == 0)
			return;
		if (node)
			node->_86B4B0(2);
		{
			int idxW = (int)buf[0];
			if (lst(0x8, 216, idxW) < 1)
			{
				if (node)
					node->_86B4B0(2);
				idxW = (int)buf[0];
				if (lst(0x10, 216, idxW) < 1)
					return;
			}
		}
		uint32_t allow = 0;
		Helper_613870(thread, &allow);
		if (allow == 0)
			return;
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, buf[0]);
		uint32_t bufTrig[1] = { buf[0] };
		if (node)
			node->TriggerGlobalScript(0x4d4, bufTrig);
		if (!thread->HasSavedCallStack())
			Helper_613C00(thread, 0);
	}

	//  Purpose: native @0x615F40 (thread,
	//  uint32_t* out): weapon slot initialisation.
	//  Polls props 0xF/0xF5/0xAD5/0x372 on node into
	//  params[0x58]/[0x5C]/[0x60]/[0x68] (markers
	//  0x13/0x14/0x15/0x17), copies the type-65 list
	//  element 8 of the Common84 params[0x48] node's
	//  params[0x28] list into params[0x64] (markers
	//  6/0x16). params[0xC] clear -> params[0x20]/
	//  [0x24] = 0; else FindNode "PrimWeapon"/
	//  "SecWeapon" on node into params[0x20]/[0x24]
	//  (markers 5/6, saved-gated, missing -> *out=0).
	//  Player: FindNode "Head_Shot_Bracket" into
	//  params[0x50] (marker 0x11), TriggerGlobalScript
	//  0x48D on node. Clears params[0x28]/[0x2C]/
	//  [0x3C] (markers 7/8/0xC), poll prop 0 into
	//  params[0x10] (marker 1), Helper_6150E0
	//  (thread, 0); *out = 1 when no saved callstack.
	static void Helper_615F40(ScriptThread* thread, uint32_t* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pollW = 0;
		PollWord_869E80(node, 0xf, pollW);
		if (node)
			node->_86B4B0(0x13);
		SetParamWord(node, 0x58, pollW);
		PollWord_86A6A0(node, 0xf5, pollW);
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x5c, pollW);
		PollWord_86A6A0(node, 0xad5, pollW);
		if (node)
			node->_86B4B0(0x15);
		SetParamWord(node, 0x60, pollW);
		PollWord_86A6A0(node, 0x372, pollW);
		if (node)
			node->_86B4B0(0x17);
		SetParamWord(node, 0x68, pollW);
		{
			Node* const common84 = (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
			Node* const c84p48 = ParamNode(common84, 0x48);
			const uint32_t list28 = ParamWord(c84p48, 0x28);
			if (node)
				node->_86B4B0(6);
			if (node)
				node->_86B4B0(0x16);
			const auto* listType = static_cast<const ListType*>(GlobalScriptsArray[65]);
			const uint32_t elem8 = listType ? listType->ReadElementWord(list28, 8) : 0;
			SetParamWord(node, 0x64, elem8);
		}
		if (ParamWord(node, 0xc) == 0)
		{
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x20, 0);
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x24, 0);
		}
		else
		{
			// Native @0x615F40 searches the parent (the player character)
			// for the weapon models; they are siblings of this controller
			// under Animation, not descendants of WeaponCtrl.
			Node* const weaponOwner = ParentNode(node);
			int found[2] = { 0, (int)(const char*)"PrimWeapon" };
			if (weaponOwner)
				weaponOwner->FindNode_Impl(found);
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x20, (uint32_t)found[0]);
			if (thread->HasSavedCallStack())
				return;
			if (found[0] == 0)
			{
				*out = 0;
				return;
			}
			int found2[2] = { 0, (int)(const char*)"SecWeapon" };
			if (weaponOwner)
				weaponOwner->FindNode_Impl(found2);
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x24, (uint32_t)found2[0]);
			if (thread->HasSavedCallStack())
				return;
			if (found2[0] == 0)
			{
				*out = 0;
				return;
			}
		}
		Node* const parent = ParentNode(node);
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			// Native @0x6160D2 resolves it under the HUD root's
			// params+0x10 node, not under the weapon controller.
			Node* const hudRoot = ParamNode(CacheScriptNode, 0x264);
			Node* const bracketOwner = ParamNode(hudRoot, 0x10);
			int found[2] = { 0, (int)(const char*)"Head_Shot_Bracket" };
			if (bracketOwner)
				bracketOwner->FindNode_Impl(found);
			if (node)
				node->_86B4B0(0x11);
			SetParamWord(node, 0x50, (uint32_t)found[0]);
			if (thread->HasSavedCallStack())
				return;
			if (found[0] == 0)
			{
				*out = 0;
				return;
			}
			if (node)
				node->TriggerGlobalScript(0x48d, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x28, 0);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x2c, 0);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x3c, 0);
		PollWord_869E80(node, 0, pollW);
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0x10, pollW);
		Helper_6150E0(thread);
		if (!thread->HasSavedCallStack())
			*out = 1;
	}

	//  Purpose: native @0x617FB0 (thread,
	//  uint32_t* buf): category weapon auto-select.
	//  params[0x38] = -1 (marker 0xB), then scans
	//  the type-334 list downward resolving via
	//  Helper_614640; buf[1] == 0 requires a
	//  list-216 amount in list 8 or 0x10. Category
	//  buf[0] gates the resolved index set
	//  (0->{0..3}, 1->{4,5}, 2->{6..9}, 3->{0xB,0xC,
	//  0xD,0x12,0x13}) plus Helper_613870 approval;
	//  params[0x38] set on accept. Exit: buf[2] ->
	//  marker 0x21 + params[0x90] = 1;
	//  TriggerGlobalScript 0x4D4 {params[0x38]} on
	//  node; no saved -> Helper_613C00 (thread, 0).
	static void Helper_617FB0(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, 0xffffffff);
		int idx = (int)ParamWord(CommonScriptNode, 0x16c);
		while (true)
		{
			--idx;
			if (idx < 0)
			{
				if ((int32_t)ParamWord(node, 0x38) == -1)
					return;
				break;
			}
			if ((int32_t)ParamWord(node, 0x38) != -1)
				break;
			if (node)
				node->_86B4B0(2);
			if (lst(0, 334, idx) == 0)
				continue;
			uint32_t buf640[2];
			buf640[0] = 0;
			buf640[1] = (uint32_t)idx;
			Helper_614640(thread, buf640);
			const int resolved = (int)buf640[0];
			if (thread->HasSavedCallStack())
				return;
			if (buf[1] == 0)
			{
				if (node)
					node->_86B4B0(2);
				if (lst(0x8, 216, resolved) < 1)
				{
					if (node)
						node->_86B4B0(2);
					if (lst(0x10, 216, resolved) < 1)
						continue;
				}
			}
			const uint32_t cat = buf[0];
			bool inCat;
			if (cat == 0)
				inCat = (resolved == 0 || resolved == 1 || resolved == 2 || resolved == 3);
			else if (cat == 1)
				inCat = (resolved == 4 || resolved == 5);
			else if (cat == 2)
				inCat = (resolved == 6 || resolved == 7 || resolved == 8 || resolved == 9);
			else
				inCat = (cat == 3 && (resolved == 0xb || resolved == 0xc || resolved == 0xd || resolved == 0x12 || resolved == 0x13));
			if (!inCat)
				continue;
			uint32_t allow = 0;
			Helper_613870(thread, &allow);
			if (allow != 0)
			{
				if (node)
					node->_86B4B0(0xb);
				SetParamWord(node, 0x38, (uint32_t)resolved);
			}
		}
		if (buf[2] != 0)
		{
			if (node)
				node->_86B4B0(0x21);
			SetParamWord(node, 0x90, 1);
		}
		uint32_t bufTrig[1] = { ParamWord(node, 0x38) };
		if (node)
			node->TriggerGlobalScript(0x4d4, bufTrig);
		if (!thread->HasSavedCallStack())
			Helper_613C00(thread, 0);
	}

	//  Purpose: native @0x616B90 (thread, int):
	//  weapon holster/swap commit. Runs Helper_
	//  613040 first (saved-gated). Copies the right
	//  hand index into params[0x38] when params
	//  [0x28]/[0x20] set. Player with right-hand
	//  index -1 (or empty slot non-player): fills
	//  params[0x20] from params[0x30], type-334
	//  PerformOperation(0xB), Helper_613870 result
	//  into params[0x38] (-1 when denied, 0xE ->
	//  params[0x74] from params[0x30] params[0x18]),
	//  clears right-hand params[0x14]. Else scans
	//  for a usable alternate index when the right
	//  hand is 0xE, then the type-334 Perform path
	//  or Helper_612630 path for the left hand.
	//  Tail: send -17 (player, null) / -15 (parent
	//  word) on node; no saved -> 0xE params[0x74]
	//  copy, Helper_613C00, TriggerGlobalScript
	//  0x57D (null) on node.
	static void Helper_616B90(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		Node* const node30 = ParamNode(node, 0x30);
		const int idx30c = (int)ParamWord(node30, 0x14);
		int idx30 = (int)ParamWord(node30, 0x1c);
		const int idx30save = idx30;
		Helper_613040(thread, 0);
		if (thread->HasSavedCallStack())
			return;
		if (ParamWord(node, 0x28) != 0 && ParamWord(node, 0x20) != 0)
		{
			Node* const node20a = ParamNode(node, 0x20);
			idx30 = (int)ParamWord(node20a, 0x14);
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, (uint32_t)idx30);
		}
		Node* const node20 = ParamNode(node, 0x20);
		bool takeFill;
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
			takeFill = ((int32_t)ParamWord(node20, 0x14) == -1);
		else
			takeFill = (node20 == nullptr);
		if (takeFill)
		{
			if (!node20)
			{
				if (node)
					node->_86B4B0(5);
				SetParamWord(node, 0x20, ParamWord(node, 0x30));
			}
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)idx30;
				bufB[1] = 1;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				if (type334)
					PerformListOperation(type334, 0xb, bufB);
			}
			idx30 = idx30c;
			uint32_t allow = 0;
			Helper_613870(thread, &allow);
			if (allow == 0)
			{
				if (node)
					node->_86B4B0(0xb);
				SetParamWord(node, 0x38, 0xffffffff);
			}
			else
			{
				if (node)
					node->_86B4B0(0xb);
				SetParamWord(node, 0x38, (uint32_t)idx30);
				if (idx30 == 0xe)
				{
					if (node)
						node->_86B4B0(0x1a);
					SetParamWord(node, 0x74, ParamWord(node30, 0x18));
				}
			}
			if (node)
				node->_86B4B0(1);
			SetParamWord(ParamNode(node, 0x20), 0x14, 0xffffffff);
		}
		else
		{
			Node* const node20b = ParamNode(node, 0x20);
			if ((int32_t)ParamWord(node20b, 0x14) == 0xe)
			{
				if (node)
					node->_86B4B0(0xcf);
				uint32_t pollA = 0;
				PollWord_86A6A0(node, 0x1f0, pollA);
				const int pollAidx = (int)pollA;
				if (node)
					node->_86B4B0(0xcf);
				uint32_t pollB = 0;
				PollWord_86A6A0(node, 0x1f0, pollB);
				const int pollBidx = (int)pollB;
				int scanIdx = 0;
				const int maxCommon = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
				bool foundAlt = false;
				int altIdx = idx30;
				if (maxCommon > -1)
				{
					for (int i = 0; i <= maxCommon; ++i)
					{
						scanIdx = i;
						if (node)
							node->_86B4B0(2);
						const uint32_t head334 = StructWord(ParamWord(node, 0x14), 0);
						if (chainElem(head334, 334, i) != 0 && i != pollAidx && i != pollBidx)
						{
							uint32_t buf640[2];
							buf640[0] = 0;
							buf640[1] = (uint32_t)i;
							Helper_614640(thread, buf640);
							altIdx = (int)buf640[0];
							if (thread->HasSavedCallStack())
								return;
							if (node)
								node->_86B4B0(2);
							bool anyAmt = lst(0x8, 216, altIdx) > 0;
							if (node)
								node->_86B4B0(2);
							anyAmt = anyAmt || lst(0x10, 216, altIdx) > 0;
							if (node)
								node->_86B4B0(2);
							anyAmt = anyAmt || lst(0x14, 216, altIdx) > 0;
							if (anyAmt)
							{
								foundAlt = true;
								break;
							}
						}
					}
				}
				if (foundAlt)
				{
					idx30 = altIdx;
				}
				else
				{
					if (node)
						node->_86B4B0(0xb);
					SetParamWord(node, 0x38, (uint32_t)idx30c);
				}
				(void)scanIdx;
			}
			if (ParamWord(node, 0x24) == 0)
			{
				if (node)
					node->_86B4B0(6);
				SetParamWord(node, 0x24, ParamWord(node, 0x30));
			}
			if (node)
				node->_86B4B0(2);
			const uint32_t head334b = StructWord(ParamWord(node, 0x14), 0);
			if (chainElem(head334b, 334, idx30) == 0)
			{
				if (node)
					node->_86B4B0(2);
				uint32_t bufB[3];
				bufB[0] = (uint32_t)idx30;
				bufB[1] = 1;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				if (type334)
					PerformListOperation(type334, 0xb, bufB);
				Node* const node20c = ParamNode(node, 0x20);
				const int word1c20 = (int)ParamWord(node20c, 0x1c);
				uint32_t poll7 = 0;
				PollWord_869E80(node20c, 7, poll7);
				if (word1c20 < idx30 && poll7 != 0)
				{
					if (node)
						node->_86B4B0(0xb);
					SetParamWord(node, 0x38, (uint32_t)idx30c);
				}
				idx30 = idx30c;
			}
			else
			{
				uint32_t buf630[2];
				buf630[0] = (uint32_t)idx30c;
				buf630[1] = (uint32_t)idx30c;
				Helper_612630(thread, buf630);
				if (node)
					node->_86B4B0(2);
				if (buf630[0] != 0 && chainElem(head334b, 334, idx30) == 0)
				{
					if (node)
						node->_86B4B0(2);
					uint32_t bufB[3];
					bufB[0] = (uint32_t)idx30;
					bufB[1] = 1;
					bufB[2] = StructWord(ParamWord(node, 0x14), 4);
					if (type334)
						PerformListOperation(type334, 0xb, bufB);
				}
				idx30 = idx30c;
			}
		}
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(node, -17, nullptr);
		}
		else
		{
			uint32_t bufParent[1] = { (uint32_t)(uintptr_t)parent };
			SendScript_869E60(node, -15, bufParent);
		}
		if (!thread->HasSavedCallStack())
		{
			if (idx30 == 0xe)
			{
				if (node)
					node->_86B4B0(0x1a);
				SetParamWord(node, 0x74, ParamWord(node30, 0x18));
			}
			Helper_613C00(thread, 0);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->TriggerGlobalScript(0x57d, nullptr);
			}
		}
		(void)idx30save;
		(void)type216;
	}

	//  Purpose: native @0x617420 (thread, int):
	//  next-weapon scan (downward). Starts from
	//  params[0x20] node params[0x1C] (or Common
	//  params[0x16C] when params[0x28] clear),
	//  walks the type-334 list downward resolving
	//  via Helper_614640, requiring list-216 amounts
	//  and Helper_613870 approval; writes params
	//  [0x38], poll prop 0, TriggerGlobalScript
	//  0x4D5 {params[0x38]} on node. Exhaustion ->
	//  TriggerGlobalScript 0x57E on node. No saved
	//  -> Helper_613C00 (thread, 0).
	static void Helper_617420(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		Node* const node20 = ParamNode(node, 0x20);
		int idx;
		if (ParamWord(node, 0x28) == 0)
			idx = (int)ParamWord(CommonScriptNode, 0x16c);
		else
			idx = (int)ParamWord(node20, 0x1c);
		int found = -1;
		bool accepted = false;
		while (true)
		{
			bool restartLow = false;
			while (true)
			{
				if (idx < 1)
				{
					if (ParamWord(node, 0x28) == 0)
					{
						accepted = false;
						goto ScanDone617420;
					}
					idx = (int)ParamWord(CommonScriptNode, 0x16c);
					if ((int)ParamWord(node20, 0x1c) < idx)
						break;
					restartLow = true;
					break;
				}
				--idx;
				if (node)
					node->_86B4B0(2);
				if (lst(0, 334, idx) != 0)
					break;
			}
			if (restartLow)
			{
				goto ScanFail617420;
			}
			if (idx < 1)
			{
				goto ScanFail617420;
			}
			{
				uint32_t buf640[2];
				buf640[0] = 0;
				buf640[1] = (uint32_t)idx;
				Helper_614640(thread, buf640);
				if (thread->HasSavedCallStack())
					return;
				if (node)
					node->_86B4B0(2);
				found = (int)buf640[0];
				bool anyAmt = lst(0x8, 216, found) >= 1;
				if (!anyAmt)
				{
					if (node)
						node->_86B4B0(2);
					anyAmt = lst(0x10, 216, found) >= 1;
				}
				if (!anyAmt)
					continue;
				uint32_t allow = 0;
				Helper_613870(thread, &allow);
				if (allow != 0)
				{
					accepted = true;
					break;
				}
			}
		}
	ScanDone617420:
		if (accepted)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, (uint32_t)found);
			uint32_t poll0 = 0;
			PollWord_869E80(node, 0, poll0);
			uint32_t bufTrig[1] = { ParamWord(node, 0x38) };
			if (node)
				node->TriggerGlobalScript(0x4d5, bufTrig);
			if (!thread->HasSavedCallStack())
				Helper_613C00(thread, 0);
			return;
		}
	ScanFail617420:
		if (ParamWord(node, 0x28) != 0 && ParamWord(node20, 0x64) == 0)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 0xffffffff);
		}
		if (node)
			node->TriggerGlobalScript(0x57e, nullptr);
		if (!thread->HasSavedCallStack())
			Helper_613C00(thread, 0);
	}

	//  Purpose: native @0x6176F0 (thread, int):
	//  next-weapon scan (upward). Starts from
	//  params[0x20] node params[0x1C] (or -1), walks
	//  the type-334 list upward to Common params
	//  [0x16C]-1 resolving via Helper_614640,
	//  requiring list-216 amounts and Helper_613870
	//  approval; writes params[0x38], poll prop 0,
	//  TriggerGlobalScript 0x4D4 {params[0x38]} on
	//  node. Second pass wraps to the params[0x1C]
	//  bound. Exhaustion -> TriggerGlobalScript
	//  0x57E on node. No saved -> Helper_613C00.
	static void Helper_6176F0(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		Node* const node20 = ParamNode(node, 0x20);
		int idx;
		if (ParamWord(node, 0x28) == 0)
			idx = -1;
		else
			idx = (int)ParamWord(node20, 0x1c);
		const int maxIdx = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
		int found = -1;
		bool accepted = false;
		for (int pass = 0; pass < 2 && !accepted; ++pass)
		{
			const int hi = (pass == 0) ? maxIdx : (int)ParamWord(node20, 0x1c);
			if (pass == 1 && ParamWord(node, 0x28) == 0)
				break;
			while (idx < hi)
			{
				++idx;
				if (node)
					node->_86B4B0(2);
				if (lst(0, 334, idx) == 0)
					continue;
				uint32_t buf640[2];
				buf640[0] = 0;
				buf640[1] = (uint32_t)idx;
				Helper_614640(thread, buf640);
				if (thread->HasSavedCallStack())
					return;
				if (node)
					node->_86B4B0(2);
				found = (int)buf640[0];
				bool anyAmt = lst(0x8, 216, found) > 0;
				if (!anyAmt)
				{
					if (node)
						node->_86B4B0(2);
					anyAmt = lst(0x10, 216, found) > 0;
				}
				if (!anyAmt)
					continue;
				uint32_t allow = 0;
				Helper_613870(thread, &allow);
				if (allow != 0)
				{
					accepted = true;
					break;
				}
			}
			if (pass == 0)
				idx = -1;
		}
		if (accepted)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, (uint32_t)found);
			uint32_t poll0 = 0;
			PollWord_869E80(node, 0, poll0);
			uint32_t bufTrig[1] = { ParamWord(node, 0x38) };
			if (node)
				node->TriggerGlobalScript(0x4d4, bufTrig);
			if (!thread->HasSavedCallStack())
				Helper_613C00(thread, 0);
			return;
		}
		if (ParamWord(node, 0x28) != 0 && ParamWord(node20, 0x64) == 0)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 0xffffffff);
		}
		if (node)
			node->TriggerGlobalScript(0x57e, nullptr);
		if (!thread->HasSavedCallStack())
			Helper_613C00(thread, 0);
	}

	//  Purpose: native @0x614FF0 (thread,
	//  uint32_t* buf): marker 0xCF on
	//  CacheScriptNode, poll 0x1F0 on the Cache
	//  list-65 params[0x3BC] element *buf, marker 2
	//  on node; type-334 PerformOperation(0xB,
	//  {poll, 1, params[0x14] head}) when its
	//  type-334 element is empty, else into list +4.
	static void Helper_614FF0(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xcf);
		Node* const elem65 = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), (int)buf[0]);
		uint32_t poll1f0 = 0;
		PollWord_86A6A0(elem65, 0x1f0, poll1f0);
		if (node)
			node->_86B4B0(2);
		const uint32_t head14 = StructWord(ParamWord(node, 0x14), 0);
		if (node)
			node->_86B4B0(2);
		uint32_t bufB[3];
		bufB[0] = poll1f0;
		bufB[1] = 1;
		if (chainElem(head14, 334, (int)poll1f0) == 0)
		{
			if (node)
				node->_86B4B0(2);
			bufB[2] = head14;
		}
		else
		{
			if (node)
				node->_86B4B0(2);
			bufB[2] = StructWord(ParamWord(node, 0x14), 4);
		}
		if (type334)
			PerformListOperation(type334, 0xb, bufB);
		(void)thread;
	}

	//  Purpose: native @0x6144C0 (thread,
	//  uint32_t* buf): when buf[1] > 0: marker 0xCF,
	//  poll 0x1F0 on node, marker 2, type-334
	//  PerformOperation(0xB, {poll, 1, params[0x14]
	//  head}); marker 2, marker 0xCF, poll 0xA76,
	//  type-216 PerformOperation(0xB,
	//  {buf[0], (buf[1]-1)*elemsize, params[0x14]
	//  list+8}); marker 2, marker 0xCF, poll 0xA76,
	//  type-216 PerformOperation(0xB, {params[0x14]
	//  list+0x10 word, poll}) (buf layout per asm).
	static void Helper_6144C0(ScriptThread* thread, uint32_t* buf)
	{
		(void)thread;
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		if ((int32_t)buf[1] > 0)
		{
			if (node)
				node->_86B4B0(0xcf);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(node, 0x1f0, poll1f0);
			if (node)
				node->_86B4B0(2);
			uint32_t bufB[3];
			bufB[0] = poll1f0;
			bufB[1] = 1;
			bufB[2] = StructWord(ParamWord(node, 0x14), 0);
			//  Port ListType ops take pointers to each argument
			//  ({&idx, &x, &list}); passing the value buffer made
			//  op11 dereference bufB[2]'s value as a ListStorage**.
			if (type334)
				PerformListOperation(type334, 0xb, bufB);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(0xcf);
			uint32_t pollA76 = 0;
			PollWord_86A6A0(node, 0xa76, pollA76);
			const int es216 = ListElemSizeByType(216);
			uint32_t bufB2[3];
			bufB2[0] = buf[0];
			bufB2[1] = (uint32_t)((int32_t)buf[1] - 1) * (uint32_t)es216;
			bufB2[2] = StructWord(ParamWord(node, 0x14), 8);
			(void)pollA76;
			if (type216)
				PerformListOperation(type216, 0xb, bufB2);
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(0xcf);
			uint32_t pollA76b = 0;
			//  Native @6145F8-@614606 polls 0xA76 on the Cache+0x3BC
			//  list element at index buf[0], then calls op11 with
			//  {buf[0], poll, struct+0x10 list} (@61460B-@614632).
			Node* const elem3BC = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), (int)buf[0]);
			PollWord_86A6A0(elem3BC, 0xa76, pollA76b);
			uint32_t bufB3[3];
			bufB3[0] = buf[0];
			bufB3[1] = pollA76b;
			bufB3[2] = StructWord(ParamWord(node, 0x14), 0x10);
			if (type216)
				PerformListOperation(type216, 0xb, bufB3);
		}
	}

	//  Purpose: native @0x6146E0 (thread, int):
	//  for modes 0..14 (saved-gated after the first):
	//  Helper_6144C0 (thread, {Cache params[0x2B0]
	//  node params[0x128 + mode*4] word, mode}).
	static void Helper_6146E0(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
		for (int mode = 0; mode <= 14; ++mode)
		{
			uint32_t buf[2];
			buf[0] = ParamWord(cache2b0, 0x128 + mode * 4);
			buf[1] = (uint32_t)mode;
			Helper_6144C0(thread, buf);
			if (thread->HasSavedCallStack())
				return;
		}
	}

	//  Purpose: native @0x618220 (thread,
	//  uint32_t* buf): weapon list re-sort + select.
	//  Allocates a type-65 list via ReturnNew
	//  (@0x4C8A50). Modes 1..8 poll 0x1F0 and fire
	//  type-216 PerformOperation(9) (mode 8 twice,
	//  mode 7 once via the shared tail poll).
	//  Bubble-sorts the first three elements via
	//  PerformOperation(0xB). Finds the current
	//  right-hand index (PerformOperation(7)) and
	//  scans upward for the first Helper_614640-
	//  resolvable element with list-216 amount,
	//  then Helper_617E10 (thread, {index}).
	//  Frees the list via Delete (@0x8718D0).
	static void Helper_618220(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		uint32_t listWord = 0;
		if (type65)
			type65->ReturnNew((char*)&listWord);
		const int es216 = ListElemSizeByType(216);
		auto elemCount = [&]() -> int {
			std::vector<char>* const lst = RawListByType(listWord);
			if (!lst || es216 <= 0)
				return 0;
			return (int)(lst->size() / ((size_t)es216 * 4));
		};
		auto elemAt = [&](const int idx) -> int {
			std::vector<char>* const lst = RawListByType(listWord);
			if (!lst || es216 <= 0)
				return 0;
			const size_t off = (size_t)es216 * (size_t)idx * 4;
			if (off + 4 > lst->size())
				return 0;
			return *(const int*)(lst->data() + off);
		};
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		auto perform216 = [&](const int op, uint32_t* b) {
			if (type216)
				PerformListOperation(type216, op, b);
		};
		const int mode = (int)buf[0];
		auto pollPerform9 = [&]() {
			if (node)
				node->_86B4B0(0xcf);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(node, 0x1f0, poll1f0);
			uint32_t bufB[2];
			bufB[0] = poll1f0;
			bufB[1] = listWord;
			perform216(9, bufB);
			if (node)
				node->_86B4B0(0xcf);
		};
		bool didTail = false;
		if (mode >= 1 && mode <= 6)
		{
			pollPerform9();
			didTail = true;
		}
		else if (mode == 7)
		{
			if (node)
				node->_86B4B0(0xcf);
			didTail = true;
		}
		else if (mode == 8)
		{
			pollPerform9();
			if (node)
				node->_86B4B0(0xcf);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(node, 0x1f0, poll1f0);
			uint32_t bufB[2];
			bufB[0] = poll1f0;
			bufB[1] = 0;
			perform216(9, bufB);
			if (node)
				node->_86B4B0(0xcf);
			didTail = true;
		}
		if (didTail)
			pollPerform9();
		int startIdx = 0;
		if (elemCount() > 1 && elemAt(1) < elemAt(0))
		{
			uint32_t bufB[4];
			bufB[0] = 0;
			bufB[1] = (uint32_t)elemAt(1);
			bufB[2] = listWord;
			bufB[3] = (uint32_t)elemAt(0);
			perform216(0xb, bufB);
			uint32_t bufB2[3] = { 1, 0, 0 };
			perform216(0xb, bufB2);
		}
		if (elemCount() > 2 && elemAt(2) < elemAt(1))
		{
			uint32_t bufB[4];
			bufB[0] = 1;
			bufB[1] = (uint32_t)elemAt(2);
			bufB[2] = listWord;
			bufB[3] = (uint32_t)elemAt(1);
			perform216(0xb, bufB);
			uint32_t bufB2[3] = { 2, 0, 0 };
			perform216(0xb, bufB2);
			if (elemAt(1) < elemAt(0))
			{
				uint32_t bufB3[4];
				bufB3[0] = 0;
				bufB3[1] = (uint32_t)elemAt(1);
				bufB3[2] = listWord;
				bufB3[3] = (uint32_t)elemAt(0);
				perform216(0xb, bufB3);
				uint32_t bufB4[3] = { 1, 0, 0 };
				perform216(0xb, bufB4);
			}
		}
		Node* const node20 = ParamNode(node, 0x20);
		if ((int32_t)ParamWord(node20, 0x14) != -1)
		{
			if (node)
				node->_86B4B0(0xcf);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(node, 0x1f0, poll1f0);
			uint32_t bufSort[4];
			bufSort[0] = poll1f0;
			bufSort[1] = listWord;
			bufSort[2] = 0;
			bufSort[3] = 0;
			perform216(7, bufSort);
			const int sortIdx = (int)bufSort[2];
			if (sortIdx == -1 || sortIdx == elemCount() - 1)
				startIdx = 0;
			else
				startIdx = sortIdx + 1;
		}
		bool foundAny = false;
		uint32_t foundIdx = 0;
		int scan = startIdx;
		const int count = elemCount();
		while (scan <= count - 1)
		{
			if (node)
				node->_86B4B0(2);
			const int elemI = elemAt(scan);
			if (lst(0, 334, elemI) != 0)
			{
				uint32_t buf640[2];
				buf640[0] = 0;
				buf640[1] = (uint32_t)elemI;
				Helper_614640(thread, buf640);
				foundIdx = buf640[0];
				if (thread->HasSavedCallStack())
					break;
				if (node)
					node->_86B4B0(2);
				if (lst(0x8, 216, (int)foundIdx) > 0 || lst(0x10, 216, (int)foundIdx) > 0)
				{
					if (node)
						node->_86B4B0(2);
					foundAny = true;
					break;
				}
			}
			++scan;
		}
		if (!foundAny && startIdx > 0)
		{
			scan = 0;
			while (scan < startIdx)
			{
				if (node)
					node->_86B4B0(2);
				const int elemI = elemAt(scan);
				if (lst(0, 334, elemI) != 0)
				{
					uint32_t buf640[2];
					buf640[0] = 0;
					buf640[1] = (uint32_t)elemI;
					Helper_614640(thread, buf640);
					foundIdx = buf640[0];
					if (thread->HasSavedCallStack())
						break;
					if (node)
						node->_86B4B0(2);
					if (lst(0x8, 216, (int)foundIdx) > 0 || lst(0x10, 216, (int)foundIdx) > 0)
					{
						foundAny = true;
						break;
					}
				}
				++scan;
			}
		}
		if (foundAny)
		{
			uint32_t selBuf[1] = { foundIdx };
			Helper_617E10(thread, selBuf);
		}
		if (type65)
			type65->Delete((char*)&listWord);
	}

	//  Purpose: native @0x614AC0 (thread,
	//  uint32_t* buf): weapon list rebuild. For
	//  each index 0..Common params[0x16C]-1 (markers
	//  3/2): type-334 PerformOperation(0xB) writes
	//  the list-0/list-4 elements into lists head/
	//  +4, type-216 PerformOperation(0xB) writes
	//  lists +8/+0x10/+0x14 elements; buf[0] set
	//  zero-clears all five lists (marker 2s).
	//  Indices 0xF..0x11: marker 0xCF on
	//  CacheScriptNode, poll 0x1F0 on the Cache
	//  list-65 params[0x3BC] element, zero-writes
	//  via PerformOperation(0xB). Tail copies Cache
	//  params[0x2B0] words into params[0x78..0x88]
	//  (markers 0x1B..0x1F, 4) and params[0x1C] = 1.
	static void Helper_614AC0(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		auto performB = [&](DataType* type, uint32_t* b) {
			if (type)
				PerformListOperation(type, 0xb, b);
		};
		const int maxIdx = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
		Node* const node18 = ParamNode(node, 0x18);
		for (int i = 0; i <= maxIdx; ++i)
		{
			if (node)
				node->_86B4B0(3);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(0, 334, i);
				bufB[2] = StructWord(ParamWord(node, 0x18), 0);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(3);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(4, 334, i);
				bufB[2] = StructWord(ParamWord(node, 0x18), 4);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(3);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(8, 216, i);
				bufB[2] = StructWord(ParamWord(node, 0x18), 8);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(0x10, 216, i);
				bufB[2] = StructWord(ParamWord(node, 0x18), 0x10);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(0x14, 216, i);
				bufB[2] = StructWord(ParamWord(node, 0x18), 0x14);
				performB(type216, bufB);
			}
			if (buf[0] != 0)
			{
				if (node)
					node->_86B4B0(2);
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				performB(type334, bufB);
				if (node)
					node->_86B4B0(2);
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x14), 4);
				performB(type334, bufB);
				if (node)
					node->_86B4B0(2);
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x14), 8);
				performB(type216, bufB);
				if (node)
					node->_86B4B0(2);
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
				performB(type216, bufB);
				if (node)
					node->_86B4B0(2);
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x14);
				performB(type216, bufB);
			}
		}
		for (int i = 0xf; i <= 0x11; ++i)
		{
			if (node)
				node->_86B4B0(3);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elem65 = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), i);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(elem65, 0x1f0, poll1f0);
			{
				uint32_t bufB[3];
				bufB[0] = poll1f0;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 0);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(3);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			PollWord_86A6A0(elem65, 0x1f0, poll1f0);
			{
				uint32_t bufB[3];
				bufB[0] = poll1f0;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 4);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 8);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 0x10);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 0x14);
				performB(type216, bufB);
			}
		}
		{
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			if (node)
				node->_86B4B0(0x1b);
			SetParamWord(node, 0x78, ParamWord(cache2b0, 0x190));
			if (node)
				node->_86B4B0(0x1c);
			SetParamWord(node, 0x7c, ParamWord(cache2b0, 0x194));
			if (node)
				node->_86B4B0(0x1d);
			SetParamWord(node, 0x80, ParamWord(cache2b0, 0x198));
			if (node)
				node->_86B4B0(0x1e);
			SetParamWord(node, 0x84, ParamWord(cache2b0, 0x19c));
			if (node)
				node->_86B4B0(0x1f);
			SetParamWord(node, 0x88, ParamWord(cache2b0, 0x1a0));
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, 1);
		}
		(void)node18;
	}

	//  Purpose: native @0x618D50 (thread, int):
	//  full weapon list rebuild + slot revalidation.
	//  Per index 0..Common params[0x16C]-1 (markers
	//  2/3): type-334 PerformOperation(0xB) copies
	//  list head/+4 elements from the params[0x18]
	//  lists, zero-writes lists head/+4; type-216
	//  PerformOperation(0xB) copies lists +8/+0x10/
	//  +0x14 elements and zero-writes +0x10/+0x14.
	//  Tail: params[0x78..0x88] mismatches against
	//  Cache params[0x2B0] words run Helper_614FF0
	//  (thread, {0/1/6/5/3}) saved-gated; marker 4,
	//  params[0x1C] = 0.
	static void Helper_618D50(ScriptThread* thread, const int arg)
	{
		(void)arg;
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst = [&](const int off, const int typeIdx, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), typeIdx, idx);
		};
		auto performB = [&](DataType* type, uint32_t* b) {
			if (type)
				PerformListOperation(type, 0xb, b);
		};
		const int maxIdx = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
		for (int i = 0; i <= maxIdx; ++i)
		{
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(0, 334, i);
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(4, 334, i);
				bufB[2] = StructWord(ParamWord(node, 0x14), 4);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 0);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 4);
				performB(type334, bufB);
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(8, 216, i);
				bufB[2] = StructWord(ParamWord(node, 0x14), 8);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 8);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(0x10, 216, i);
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(2);
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = (uint32_t)lst(0x14, 216, i);
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x14);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 0x10);
				performB(type216, bufB);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)i;
				bufB[1] = 0;
				bufB[2] = StructWord(ParamWord(node, 0x18), 0x14);
				performB(type216, bufB);
			}
		}
		Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
		struct SlotCheck { int paramOff; int cacheOff; uint32_t mode; };
		const SlotCheck checks[5] = {
			{ 0x78, 0x190, 0 }, { 0x7c, 0x194, 1 }, { 0x80, 0x198, 6 },
			{ 0x84, 0x19c, 5 }, { 0x88, 0x1a0, 3 },
		};
		for (const SlotCheck& chk : checks)
		{
			if (ParamWord(node, chk.paramOff) != ParamWord(cache2b0, chk.cacheOff))
			{
				uint32_t bufMode[1] = { chk.mode };
				Helper_614FF0(thread, bufMode);
				if (thread->HasSavedCallStack())
					return;
			}
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, 0);
	}

	//  Purpose: native @0x6150E0 (thread):
	//  full weapon list initialisation. Phase A:
	//  marker 2/3 + type-334 PerformOperation(3)
	//  resets of params[0x14] lists head/+4 and
	//  params[0x18] lists. Loop 1 (Common params
	//  [0x16C] count): type-334 PerformOperation(9)
	//  zero-writes. Phase B: type-216
	//  PerformOperation(3) resets of lists +8/+0xC
	//  (params[0x14]/[0x18]). Loop 2: type-216
	//  PerformOperation(9) zero-writes of lists
	//  +8/+0xC/+0x10/+0x14. Phase C: per mode
	//  (0..11, 18, 19, 12, 13) marker 0xCF on
	//  CacheScriptNode, poll 0xA76 on the Cache
	//  list-65 params[0x3BC] element, multiply by
	//  the Cache params[0x2B0] amount word at
	//  0xB8+4*seq, type-216 PerformOperation(0xB,
	//  {mode, product, params[0x14] list+0xC});
	//  modes 14/15/17/16 write 1. Tail: markers
	//  0xD/0xE/0xF/0x12/0x19 with params[0x40]/
	//  [0x44]/[0x48]/[0x54] cleared, type-65
	//  PerformOperation(3) on params[0x70],
	//  FindNode "Weapons" (Cache params[0x368]
	//  node) and "ShooterWeapons" (saved-gated),
	//  then FindNode the three EXPL_PINATA_*
	//  nodes each type-65 PerformOperation(9,
	//  {found, params[0x70]}) saved-gated.
	static void Helper_6150E0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		auto perform = [&](DataType* type, const int op, uint32_t* b) {
			if (type)
				PerformListOperation(type, op, b);
		};
		auto word14 = [&](const int off) -> uint32_t {
			return StructWord(ParamWord(node, 0x14), off);
		};
		auto word18 = [&](const int off) -> uint32_t {
			return StructWord(ParamWord(node, 0x18), off);
		};
		//  Phase A: type-334 op 3 resets.
		if (node)
			node->_86B4B0(2);
		{
			uint32_t buf[1] = { word14(0) };
			perform(type334, 3, buf);
		}
		if (node)
			node->_86B4B0(2);
		{
			uint32_t buf[1] = { word14(4) };
			perform(type334, 3, buf);
		}
		if (node)
			node->_86B4B0(3);
		{
			uint32_t buf[1] = { word18(0) };
			perform(type334, 3, buf);
		}
		if (node)
			node->_86B4B0(3);
		{
			uint32_t buf[1] = { word18(4) };
			perform(type334, 3, buf);
		}
		const int maxIdx = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
		for (int i = 0; i <= maxIdx; ++i)
		{
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[2] = { 0, word14(0) };
				perform(type334, 9, buf);
			}
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[2] = { 0, word14(4) };
				perform(type334, 9, buf);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t buf[2] = { 0, word18(0) };
				perform(type334, 9, buf);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t buf[2] = { 0, word18(4) };
				perform(type334, 9, buf);
			}
		}
		//  Phase B: type-216 op 3 resets.
		if (node)
			node->_86B4B0(2);
		{
			uint32_t buf[1] = { word14(8) };
			perform(type216, 3, buf);
		}
		if (node)
			node->_86B4B0(2);
		{
			uint32_t buf[1] = { word14(0xc) };
			perform(type216, 3, buf);
		}
		if (node)
			node->_86B4B0(3);
		{
			uint32_t buf[1] = { word18(8) };
			perform(type216, 3, buf);
		}
		if (node)
			node->_86B4B0(3);
		{
			uint32_t buf[1] = { word18(0xc) };
			perform(type216, 3, buf);
		}
		for (int i = 0; i <= maxIdx; ++i)
		{
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[2] = { 0, word14(8) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[2] = { 0, word14(0xc) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[2] = { 0, word14(0x10) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(2);
			{
				uint32_t buf[2] = { 0, word14(0x14) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t buf[2] = { 0, word18(8) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t buf[2] = { 0, word18(0xc) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t buf[2] = { 0, word18(0x10) };
				perform(type216, 9, buf);
			}
			if (node)
				node->_86B4B0(3);
			{
				uint32_t buf[2] = { 0, word18(0x14) };
				perform(type216, 9, buf);
			}
		}
		//  Phase C: amount writes per mode.
		Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
		struct PollBlock { int cacheOff; int mode; };
		const PollBlock pollBlocks[16] = {
			{ 0xb8, 0 }, { 0xbc, 1 }, { 0xc0, 2 }, { 0xc4, 3 },
			{ 0xc8, 4 }, { 0xcc, 5 }, { 0xd0, 6 }, { 0xd4, 7 },
			{ 0xd8, 8 }, { 0xdc, 9 }, { 0xe0, 10 }, { 0xec, 11 },
			{ 0xe4, 18 }, { 0xe8, 19 }, { 0xf0, 12 }, { 0xf4, 13 },
		};
		if (node)
			node->_86B4B0(2);
		for (const PollBlock& blk : pollBlocks)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), blk.mode);
			uint32_t pollA76 = 0;
			PollWord_86A6A0(elemNode, 0xa76, pollA76);
			const int32_t product = (int32_t)ParamWord(cache2b0, blk.cacheOff) * (int32_t)pollA76;
			uint32_t buf[3];
			buf[0] = (uint32_t)blk.mode;
			buf[1] = (uint32_t)product;
			buf[2] = word14(0xc);
			perform(type216, 0xb, buf);
			if (node)
				node->_86B4B0(2);
		}
		const int constModes[4] = { 14, 15, 17, 16 };
		for (int mode : constModes)
		{
			uint32_t buf[3];
			buf[0] = (uint32_t)mode;
			buf[1] = 1;
			buf[2] = word14(0xc);
			perform(type216, 0xb, buf);
			if (node)
				node->_86B4B0(2);
		}
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x40, 0);
		if (node)
			node->_86B4B0(0xe);
		SetParamFloat(node, 0x44, 0.0f);
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x48, 0);
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x54, 0);
		if (node)
			node->_86B4B0(0x19);
		{
			uint32_t buf[1] = { ParamWord(node, 0x70) };
			perform(type65, 3, buf);
		}
		{
			Node* const cache368 = ParamNode(CacheScriptNode, 0x368);
			int found[2] = { 0, (int)(const char*)"Weapons" };
			if (cache368)
				cache368->FindNode_Impl(found);
			int found2[2] = { 0, (int)(const char*)"ShooterWeapons" };
			if (node)
				node->FindNode_Impl(found2);
		}
		if (thread->HasSavedCallStack())
			return;
		const char* pinNames[3] = { "EXPL_PINATA_DUCK", "EXPL_PINATA_HORSE", "EXPL_PINATA_SPHERE" };
		for (int i = 0; i < 3; ++i)
		{
			if (node)
				node->_86B4B0(0x19);
			int found[2] = { 0, (int)pinNames[i] };
			if (node)
				node->FindNode_Impl(found);
			uint32_t buf[2];
			buf[0] = (uint32_t)found[0];
			buf[1] = ParamWord(node, 0x70);
			perform(type65, 9, buf);
			if (i < 2 && thread->HasSavedCallStack())
				return;
		}
	}

	//  Purpose: asm-label binding for
	//  ControlSetup::IsControlDown_Impl (@925880,
	//  private); static wrapper forwards a setup
	//  word and control id (Trigger_Activate_Camera
	//  precedent).
	bool IsControlDown_Impl(float controlId) const
		asm("_ZNK12ControlSetup18IsControlDown_ImplEf");

	static bool IsControlDown_Impl_925880(const void* setup, float controlId)
	{
		if (!setup)
			return false;
		return ((const character_weapon_ctrl*)setup)->IsControlDown_Impl(controlId);
	}

	//  Purpose: state @0x61CEF0: send -50 (null)
	//  to params[0x5C] node; no saved ->
	//  StoreMethodInformation(Handler_610830, -1,
	//  Handler_61CB70, node, GSA[393]); Decrease.
	static void State_61CEF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(node, 0x5c), -50, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_610830, -1, &Handler_61CB70, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6197D0: Helper_6105D0
	//  resolver; nonzero -> Helper_618220 (thread,
	//  {*argWords word}); Decrease.
	static void State_6197D0(ScriptThread* thread, void* argWords)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			uint32_t buf618[1] = { argWords ? *(const uint32_t*)argWords : 0 };
			Helper_618220(thread, buf618);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6163F0: Helper_613C00
	//  (thread, 0); no saved and Cache params
	//  [0xA8] == 2 -> TriggerGlobalScript 0x57F
	//  {0} on params[0x68] node; Decrease.
	static void State_6163F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_613C00(thread, 0);
		if (!thread->HasSavedCallStack() && ParamWord(CacheScriptNode, 0xa8) == 2)
		{
			uint32_t buf[1] = { 0 };
			Node* const node68 = ParamNode(node, 0x68);
			if (node68)
				node68->TriggerGlobalScript(0x57f, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x610190: player node
	//  (parent == Common84) with params[0x28] set:
	//  poll IsControlDown (@925880) on the Cache254
	//  chain params[0x2C] node params[0x94] float;
	//  not down -> TriggerGlobalScript 0x93
	//  (null) on node; Decrease.
	static void State_610190(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84) && ParamWord(node, 0x28) != 0)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const cache2c = ParamNode(cache254, 0x2c);
			bool controlDown = false;
			if (cache2c)
			{
				Node* const setupNode = ParamNode(cache2c, 0x18);
				const uint32_t controlWord = ParamWord(cache2c, 0x94);
				const float controlId = *(const float*)&controlWord;
				controlDown = IsControlDown_Impl_925880(setupNode, controlId);
			}
			if (!controlDown && node)
				node->TriggerGlobalScript(0x93, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x616250: params[0x1C]
	//  clear -> Helper_614AC0 (thread, {*argWords
	//  word}), saved bail; *argWords set ->
	//  TriggerGlobalScript 0x229 (null) on node;
	//  Decrease.
	static void State_616250(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x1c) == 0)
		{
			uint32_t buf[1] = { argWords ? *(const uint32_t*)argWords : 0 };
			Helper_614AC0(thread, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (argWords && *(const uint32_t*)argWords != 0 && node)
			node->TriggerGlobalScript(0x229, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61A5B0: Helper_6105D0
	//  resolver; nonzero -> Helper_617C20
	//  (thread, 0); no saved -> marker 0x10 on
	//  node, params[0x4C] = 0.0f; Decrease.
	static void State_61A5B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			Helper_617C20(thread, 0);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamFloat(node, 0x4c, 0.0f);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61A610: Helper_6105D0
	//  resolver; nonzero -> Helper_617D10
	//  (thread, 0); no saved -> marker 0x10 on
	//  node, params[0x4C] = 0.0f; Decrease.
	static void State_61A610(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			Helper_617D10(thread, 0);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamFloat(node, 0x4c, 0.0f);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: field_60 handler native @0x610020
	//  (park handler): state 0 parks (state 1,
	//  Sleeping set / SleepRealTime clear, scene
	//  time read, deadline -1); states 1/2 gate 2
	//  (-1 pop @0x48E470, 1 stays, else parks);
	//  other states pop.
	static void Handler_610020(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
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
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			thread->PopFromCallstack();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: handler native @0x610250 (park
	//  handler): state 0 parks (state 1, sleep
	//  -1.0f); states 1/2 with saved stack gate 2
	//  (1 stays, else pop); all other paths pop
	//  (@0x48E470).
	static void Handler_610250(ScriptThread* thread)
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
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
		}
		thread->PopFromCallstack();
	}

	//  Purpose: state @0x611B90: clear local slot
	//  1; params[0x28]+[0x20] -> send -12 (null)
	//  to params[0x20] node (saved bail);
	//  params[0x2C]+[0x24] -> send -12 (null) to
	//  params[0x24] node; Decrease.
	static void State_611B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(1) = 0;
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x611C20: clear local slot
	//  2; params[0x28]+[0x20] -> send -12 (null)
	//  to params[0x20] node (saved bail);
	//  params[0x2C]+[0x24] -> send -12 (null) to
	//  params[0x24] node; Decrease.
	static void State_611C20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(2) = 0;
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x611DB0: send -12 (null)
	//  to params[0x20] node when params[0x28] set
	//  (saved bail), then to params[0x24] node
	//  when params[0x2C] set; no saved -> clear
	//  local slot 0; Decrease.
	static void State_611DB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		if (!thread->HasSavedCallStack())
			thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C770: flag local slot
	//  1 (params[0x58] node params[0x7C] set, or
	//  slot 1 float < 0); slot 0 clear + flag ->
	//  Helper_616B10 (thread, 0); no saved ->
	//  slot 0 = 1; Decrease.
	static void State_61C770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node58 = ParamNode(node, 0x58);
		bool flag;
		if (ParamWord(node58, 0x7c) != 0)
			flag = true;
		else
			flag = thread->CurrentLocalSlot(1) < 0;
		if (thread->CurrentLocalSlot(0) == 0 && flag)
		{
			Helper_616B10(thread, 0);
			if (!thread->HasSavedCallStack())
				thread->CurrentLocalSlot(0) = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6195E0: Helper_6105D0
	//  resolver; nonzero -> marker 0xB on node,
	//  params[0x38] = -1, TriggerGlobalScript
	//  0x57E {0} on params[0x68] node; no saved ->
	//  Helper_613C00 via the @0x48F360 trampoline
	//  (direct call); Decrease.
	static void State_6195E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 0xffffffff);
			uint32_t buf[1] = { 0 };
			Node* const node68 = ParamNode(node, 0x68);
			if (node68)
				node68->TriggerGlobalScript(0x57e, buf);
			if (!thread->HasSavedCallStack())
				Helper_613C00(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B610: params[0x20]
	//  present -> Helper_613870 (thread,
	//  {params[0x20] params[0x14]}); result 0 ->
	//  Helper_6179B0 (thread, 0); no saved ->
	//  TriggerGlobalScript 0x58C (null) on node;
	//  Decrease.
	static void State_61B610(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node20 = ParamNode(node, 0x20);
		if (node20)
		{
			uint32_t buf870[1] = { ParamWord(node20, 0x14) };
			Helper_613870(thread, buf870);
			if (buf870[0] == 0)
			{
				Helper_6179B0(thread, 0);
				if (!thread->HasSavedCallStack() && node)
					node->TriggerGlobalScript(0x58c, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x611880: TriggerGlobalScript
	//  0x48D (null) on params[0x50] node; no saved ->
	//  TriggerGlobalScript 0x497 (null) on Cache
	//  params[0x264] params[0x10] node; no saved ->
	//  marker 0x12 on node, params[0x54] = 0,
	//  StoreMethodInformation(Handler_610E60, -1,
	//  null, node, null); Decrease.
	static void State_611880(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node50 = ParamNode(node, 0x50);
		if (node50)
			node50->TriggerGlobalScript(0x48d, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
			Node* const target = ParamNode(cache264, 0x10);
			if (target)
				target->TriggerGlobalScript(0x497, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x54, 0);
		thread->StoreMethodInformation(&Handler_610E60, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6193C0: Helper_6105D0
	//  resolver; Helper_6170C0 (thread, buf) with
	//  buf = {argWords[0], argWords[1], argWords[2]}
	//  when resolved, else {argWords[0], argWords[1],
	//  0}; Decrease.
	static void State_6193C0(ScriptThread* thread, void* argWords)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		uint32_t buf6170[3];
		if (argWords)
		{
			const uint32_t* const words = (const uint32_t*)argWords;
			buf6170[0] = words[0];
			buf6170[1] = words[1];
			buf6170[2] = (resolved != 0) ? words[2] : 0;
		}
		else
		{
			buf6170[0] = 0;
			buf6170[1] = 0;
			buf6170[2] = 0;
		}
		Helper_6170C0(thread, buf6170);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619440: Helper_6105D0
	//  resolver; nonzero -> send -12 (null) to
	//  params[0x20] node when params[0x28] set,
	//  then to params[0x24] node when params
	//  [0x2C] set; no saved -> Helper_617E10
	//  (thread, {*argWords word}); Decrease.
	static void State_619440(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
			{
				SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[1] = { argWords ? *(const uint32_t*)argWords : 0 };
				Helper_617E10(thread, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619770: Helper_6105D0
	//  resolver; nonzero -> Helper_617FB0 (thread,
	//  {argWords[0..2]}); Decrease.
	static void State_619770(ScriptThread* thread, void* argWords)
	{
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			uint32_t buf[3] = { 0, 0, 0 };
			if (argWords)
			{
				const uint32_t* const words = (const uint32_t*)argWords;
				buf[0] = words[0];
				buf[1] = words[1];
				buf[2] = words[2];
			}
			Helper_617FB0(thread, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61CE10: clear bits 26-27
	//  of the flag word at params[0x60] node +0x20
	//  -> +4 -> +0x34 when present; send -12
	//  (null) to params[0x20] node when params
	//  [0x28] set (saved bail to the install
	//  check), then to params[0x24] node when
	//  params[0x2C] set; no saved -> marker 0x10
	//  on node, params[0x4C] = 0.0f,
	//  StoreMethodInformation(Handler_61CB70, -1,
	//  null, node, null); Decrease.
	static void State_61CE10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
		Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
		if (inner20)
		{
			Node* const inner4 = *(Node**)((char*)inner20 + 4);
			if (inner4)
				*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
		}
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(0x10);
			SetParamFloat(node, 0x4c, 0.0f);
			thread->StoreMethodInformation(&Handler_61CB70, -1, nullptr, node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C7E0: marker 2 on node,
	//  type-334 PerformOperation(0xB, {slot0, 0,
	//  params[0x14] head}), Helper_6179B0 (thread,
	//  0); no saved and *argWords clear -> poll
	//  0x8D2 on parent, TriggerGlobalScript 0x270
	//  {poll, 10} on parent (saved bail); then
	//  StoreMethodInformation(Handler_6167D0, -1,
	//  null, node, null); Decrease.
	static void State_61C7E0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		if (node)
			node->_86B4B0(2);
		{
			uint32_t bufB[3];
			bufB[0] = (uint32_t)thread->CurrentLocalSlot(0);
			bufB[1] = 0;
			bufB[2] = StructWord(ParamWord(node, 0x14), 0);
			if (type334)
				PerformListOperation(type334, 0xb, bufB);
		}
		Helper_6179B0(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (!argWords || *(const uint32_t*)argWords == 0)
		{
			uint32_t poll8d2 = 0;
			PollWord_86A6A0(parent, 0x8d2, poll8d2);
			uint32_t bufTrig[2];
			bufTrig[0] = poll8d2;
			bufTrig[1] = 10;
			if (parent)
				parent->TriggerGlobalScript(0x270, bufTrig);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_6167D0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x610830 (park
	//  variant): state 0 adjusts stack by 1, clears
	//  bits 26-27 of the params[0x60] chain flag
	//  word, then parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene time read,
	//  deadline -1); states 1/2 gate 2 (-1 ->
	//  decrement stack + pop @0x48E470, 1 stays,
	//  else parks); other states decrement + pop.
	static void Handler_610830(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popDec = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
			Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
			if (inner20)
			{
				Node* const inner4 = *(Node**)((char*)inner20 + 4);
				if (inner4)
					*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
			}
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popDec();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popDec();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: handler native @0x610200 (park
	//  handler): state 0 parks (state 1, sleep
	//  -1.0f); states 1/2 with saved stack gate 2
	//  (1 stays, else pop @0x48E470); other paths
	//  pop. (Sibling of Handler_610250.)
	static void Handler_610200(ScriptThread* thread)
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
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
		}
		thread->PopFromCallstack();
	}

	//  Purpose: state @0x6162B0: clear local slot
	//  0; params[0x28]+[0x20] with params[0x20]
	//  params[0x64] > 0 -> slot 0 = 1, else
	//  params[0x2C]+[0x24] with params[0x24]
	//  params[0x64] > 0 -> slot 0 = 1. Marker 0xCF
	//  on CacheScriptNode, poll prop 0x46 on the
	//  Cache list-65 params[0x3BC] element index
	//  params[0x20] params[0x14]; nonzero + slot 0
	//  -> StoreMethodInformation(Handler_610830,
	//  -1, Handler_610E60, node, GSA[393]);
	//  Decrease.
	static void State_6162B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(0) = 0;
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			Node* const node20 = ParamNode(node, 0x20);
			int32_t word64 = (int32_t)ParamWord(node20, 0x64);
			bool setSlot = word64 > 0;
			if (!setSlot && ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			{
				Node* const node24 = ParamNode(node, 0x24);
				word64 = (int32_t)ParamWord(node24, 0x64);
				setSlot = word64 > 0;
			}
			if (setSlot)
				thread->CurrentLocalSlot(0) = 1;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xcf);
		Node* const node20b = ParamNode(node, 0x20);
		Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), (int)ParamWord(node20b, 0x14));
		uint32_t poll46 = 0;
		PollWord_869E80(elemNode, 0x46, poll46);
		if (poll46 != 0 && thread->CurrentLocalSlot(0) != 0)
			thread->StoreMethodInformation(&Handler_610830, -1, &Handler_610E60, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x610090: pair-clear
	//  (@0x629490, Common current) chain over
	//  params[0x20] (marker 5), params[0x24]
	//  (marker 6), params[0x30] (marker 9),
	//  params[0x50] (marker 0x11), saved-gated
	//  between each pair; Decrease.
	static void State_610090(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		struct PairStep { int off; int marker; };
		const PairStep steps[4] = { { 0x20, 5 }, { 0x24, 6 }, { 0x30, 9 }, { 0x50, 0x11 } };
		for (const PairStep& step : steps)
		{
			uint32_t pair[2] = { ParamWord(node, step.off), 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (node)
				node->_86B4B0(step.marker);
			SetParamWord(node, step.off, pair[0]);
			if (thread->HasSavedCallStack())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6161D0: Helper_615F40
	//  (thread, &tmp); nonzero -> params[0xC] set
	//  and player (parent == Common84) runs
	//  Helper_6146E0 (thread, 0) saved-gated, then
	//  StoreMethodInformation(Handler_610020, 0,
	//  Handler_610200, node, GSA[393]) (@0x48CE10);
	//  Decrease.
	static void State_6161D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		uint32_t tmp = 0;
		Helper_615F40(thread, &tmp);
		if (tmp != 0)
		{
			bool install = true;
			if (ParamWord(node, 0xc) != 0 && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
			{
				Helper_6146E0(thread, 0);
				if (thread->HasSavedCallStack())
					install = false;
			}
			if (install)
				thread->StoreMethodInformation(&Handler_610020, 0, &Handler_610200, node, (Scriptbaked*)GlobalScriptsArray[393]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C8B0: TriggerGlobalScript
	//  0x585 (null) on node; no saved -> markers
	//  7/8/0xC with params[0x28]/[0x2C]/[0x3C]
	//  cleared, Helper_6150E0 (thread); no saved ->
	//  params[0xC] set + player runs Helper_6146E0
	//  (thread, 0); no saved -> Helper_6179B0
	//  (thread, 0); no saved ->
	//  StoreMethodInformation(Handler_610020, 0,
	//  Handler_6191A0, node, GSA[393]) (@0x48CE10);
	//  Decrease.
	static void State_61C8B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (node)
			node->TriggerGlobalScript(0x585, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x28, 0);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x2c, 0);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x3c, 0);
		Helper_6150E0(thread);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0xc) != 0 && (uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			Helper_6146E0(thread, 0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Helper_6179B0(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_610020, 0, &Handler_6191A0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x611C90 (timer
	//  handler, 2 stack words): state 0 adjusts 2,
	//  slot0 = 0, slot1 = 30.0f; states 1/2 gate 2,
	//  states 3/4 gate 4 (-1 -> decrement x2 + pop
	//  @0x48E470, 1 stays, else fall through);
	//  fall-through decrements slot1 by
	//  Scene::TimePassed: negative -> state 3,
	//  sleep -1.0f; else state 1, frame-wait
	//  (scene-synced counter + 1). Other states
	//  decrement x2 + pop.
	static void Handler_611C90(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popDec = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 4)
		{
			popDec();
			return;
		}
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popDec();
				return false;
			}
			return result != 1;
		};
		auto& slot1f = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(1));
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 0;
			slot1f = 30.0f;
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popDec();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
				{
					popDec();
					return;
				}
				if (result == 1)
					return;
			}
		}
		if (slot1f < 0.0f)
		{
			thread->SetCurrentStackState(3);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		slot1f -= Scene::TimePassed;
		thread->SetCurrentStackState(1);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: state @0x6196E0: Helper_6105D0
	//  resolver; nonzero -> send -12 (null) to
	//  params[0x20] node when params[0x28] set,
	//  then to params[0x24] node when params
	//  [0x2C] set; no saved -> Helper_617E10
	//  (thread, {*argWords word}); Decrease.
	static void State_6196E0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
			{
				SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[1] = { argWords ? *(const uint32_t*)argWords : 0 };
				Helper_617E10(thread, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x619880 (jump
	//  table @0x619968, states 0..4): state 0 runs
	//  Helper_616B10 (thread, 0) then gate 1;
	//  state 1 gate 1; state 2 gate 2; states 3/4
	//  gate 4 (-1 pop @0x48E470, 1 stays, else
	//  fall through). Fall-through: params[0x58]
	//  node params[0x7C] clear ->
	//  StoreMethodInformation(self, -1,
	//  Handler_61CA10, node, GSA[393]) then gate 2;
	//  frame-wait tail (state 3).
	static void Handler_619880(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(3);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 4)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_616B10(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (state == 0 || state == 1)
		{
			if (thread->HasSavedCallStack())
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
			goto LabEf;
		}
		if (state == 2)
		{
			goto Gate2Seg;
		}
		//  states 3/4
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
	LabEf:
		if (ParamWord(ParamNode(node, 0x58), 0x7c) == 0)
		{
			thread->StoreMethodInformation(&Handler_619880, -1, &Handler_61CA10, node, (Scriptbaked*)GlobalScriptsArray[393]);
		}
		else
		{
			frameWaitTail();
			return;
		}
	Gate2Seg:
		if (thread->HasSavedCallStack())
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
		frameWaitTail();
	}

	//  Purpose: state @0x61A4E0: Helper_6105D0
	//  resolver; nonzero -> clear bits 26-27 of
	//  the params[0x60] chain flag word, send -12
	//  (null) to params[0x20] node when params
	//  [0x28] set, then to params[0x24] node when
	//  params[0x2C] set; no saved -> Helper_6176F0
	//  (thread, 0); no saved and params[0x28] set
	//  -> Helper_616B10 (thread, 0); Decrease.
	static void State_61A4E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
		Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
		if (inner20)
		{
			Node* const inner4 = *(Node**)((char*)inner20 + 4);
			if (inner4)
				*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
		}
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Helper_6176F0(thread, 0);
		if (!thread->HasSavedCallStack() && ParamWord(node, 0x28) != 0)
			Helper_616B10(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x61CA10 (jump
	//  table @0x61CB28, states 0..4): state 0 sends
	//  -12 (null) to params[0x20]/[0x24] nodes
	//  (params[0x28]/[0x2C] gated) then gate 1;
	//  state 1 gate 1; state 2 gate 2; states 3/4
	//  gate 4 (-1 pop @0x48E470, 1 stays, else fall
	//  through). Fall-through: params[0x58] node
	//  params[0x7C] set ->
	//  StoreMethodInformation(self, -1,
	//  Handler_619880, node, GSA[393]) then gate 2;
	//  frame-wait tail (state 3).
	static void Handler_61CA10(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(3);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 4)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
			{
				SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (thread->HasSavedCallStack())
					goto Gate1Seg;
			}
			if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (state == 0 || state == 1)
		{
		Gate1Seg:
			if (thread->HasSavedCallStack())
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
			goto LabAe;
		}
		if (state == 2)
		{
			goto Gate2Seg;
		}
		//  states 3/4
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
	LabAe:
		if (ParamWord(ParamNode(node, 0x58), 0x7c) == 0)
		{
			frameWaitTail();
			return;
		}
		thread->StoreMethodInformation(&Handler_61CA10, -1, &Handler_619880, node, (Scriptbaked*)GlobalScriptsArray[393]);
	Gate2Seg:
		if (thread->HasSavedCallStack())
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
		frameWaitTail();
	}

	//  Purpose: handler native @0x61A230 (jump
	//  table @0x61A390, states 0..4): state 0 sends
	//  -12 (null) to params[0x20]/[0x24] nodes
	//  (params[0x28]/[0x2C] gated) then gate 1;
	//  state 1 gate 1 (no saved -> frame-wait);
	//  states 2/3 gate 3; state 4 gate 4 (-1 pop
	//  @0x48E470, 1 stays, else fall through).
	//  Gate-3 fall-through: flag from the
	//  params[0x58] params[0x18] chain / params
	//  [0x20], params[0x5C] params[0x6C] == 0x23 or
	//  Common params[0x90] set -> frame-wait;
	//  else StoreMethodInformation(self, -1,
	//  Handler_619980, node, GSA[393]) then gate 4.
	//  Frame-wait tail: state 2.
	static void Handler_61A230(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(2);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 4)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
			{
				SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (thread->HasSavedCallStack())
					goto Gate1Seg61A230;
			}
			if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (state == 0 || state == 1)
		{
			if (!thread->HasSavedCallStack())
			{
				frameWaitTail();
				return;
			}
		Gate1Seg61A230:
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
			frameWaitTail();
			return;
		}
		if (state == 2 || state == 3)
		{
			if (thread->HasSavedCallStack())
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
			Node* const node5c = ParamNode(node, 0x5c);
			Node* const node58 = ParamNode(node, 0x58);
			Node* const node58p = ParamNode(node58, 0x18);
			const uint32_t word6c = ParamWord(node5c, 0x6c);
			bool flag;
			if (node58p && ParamWord(node58p, 0x18) != 0 && ParamWord(node58p, 0x7c) != 0)
				flag = true;
			else
				flag = ParamWord(node, 0x20) == 0;
			if (word6c == 0x23 || !flag || ParamWord(CommonScriptNode, 0x90) != 0)
			{
				frameWaitTail();
				return;
			}
			thread->StoreMethodInformation(&Handler_61A230, -1, &Handler_619980, node, (Scriptbaked*)GlobalScriptsArray[393]);
		}
	Gate4Seg61A230:
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		frameWaitTail();
	}

	//  Purpose: handler native @0x6191A0 (jump
	//  table @0x6192FC, states 0..5): state 0
	//  (params[0xC] set) markers 0xB/1 on both hand
	//  nodes with params[0x3C] = parent word,
	//  send -19 (null) to each, params[0x14] = -1,
	//  Helper_6179B0; gates 1/2/3 between segments
	//  (-1 pop @0x48E470, 1 stays, else fall
	//  through). States 1/2/3 enter at gates
	//  1/2/3; states 4/5 gate 5. Tail: state 4,
	//  PushToCallStack(Handler_610830, 0, node,
	//  GSA[393]) (@0x48E700).
	static void Handler_6191A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const parent = ParentNode(node);
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 5)
		{
			popTail();
			return;
		}
		if (state == 0)
		{
			if (ParamWord(node, 0xc) == 0)
				goto Lab2ca;
			Node* const node20 = ParamNode(node, 0x20);
			if (node20)
				node20->_86B4B0(0xb);
			SetParamWord(node20, 0x3c, (uint32_t)(uintptr_t)parent);
			SendScript_869E60(node20, -19, nullptr);
		}
		if (state == 0 || state == 1)
		{
		Gate1Seg:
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
			{
				Node* const node20b = ParamNode(node, 0x20);
				if (node20b)
					node20b->_86B4B0(1);
				SetParamWord(node20b, 0x14, 0xffffffff);
				Node* const node24 = ParamNode(node, 0x24);
				if (node24)
					node24->_86B4B0(0xb);
				SetParamWord(node24, 0x3c, (uint32_t)(uintptr_t)parent);
				SendScript_869E60(node24, -19, nullptr);
			}
		}
		if (state == 0 || state == 1 || state == 2)
		{
		Gate2Seg:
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
			{
				Node* const node24b = ParamNode(node, 0x24);
				if (node24b)
					node24b->_86B4B0(1);
				SetParamWord(node24b, 0x14, 0xffffffff);
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_6179B0(thread, 0);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
		}
		if (state == 0 || state == 1 || state == 2 || state == 3)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Lab2ca;
		}
		//  states 4/5
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	Lab2ca:
		thread->SetCurrentStackState(4);
		thread->PushToCallStack(&Handler_610830, 0, node, (Scriptbaked*)GlobalScriptsArray[393]);
	}

	//  Purpose: state @0x61CD90: clear bits 26-27 of
	//  the params[0x60] chain flag word; when the
	//  params[0x2C]/params[0x24] params[0x64] word
	//  (or params[0x28] with no 0x2C) and the
	//  params[0x20] params[0x64] word both clear,
	//  install Handler_61CB70 -> Handler_61A6F0 on
	//  node; Decrease.
	static void State_61CD90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
		Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
		if (inner20)
		{
			Node* const inner4 = *(Node**)((char*)inner20 + 4);
			if (inner4)
				*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
		}
		bool install = false;
		if (ParamWord(node, 0x2c) != 0)
		{
			if (ParamWord(ParamNode(node, 0x24), 0x64) == 0)
				install = ParamWord(ParamNode(node, 0x20), 0x64) == 0;
		}
		else if (ParamWord(node, 0x28) != 0)
			install = ParamWord(ParamNode(node, 0x20), 0x64) == 0;
		if (install)
			thread->StoreMethodInformation(&Handler_61CB70, -1, &Handler_61A6F0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B550: player node
	//  (parent == Common84) -> TriggerGlobalScript
	//  0x22D (null) on params[0x10] node (saved
	//  bail); send -40 (null) to params[0x58]
	//  node (saved bail), send -22 (null) to
	//  params[0x60] node; no saved ->
	//  StoreMethodInformation(Handler_61A6F0, -1,
	//  null, node, null); Decrease.
	static void State_61B550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const node10 = ParamNode(node, 0x10);
			if (node10)
				node10->TriggerGlobalScript(0x22d, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript_869E60(ParamNode(node, 0x58), -40, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript_869E60(ParamNode(node, 0x60), -22, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_61A6F0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B680: Helper_6105D0
	//  resolver; nonzero -> marker 0xB on node,
	//  params[0x38] = -1, TriggerGlobalScript
	//  0x57E (null) on params[0x68] node, no saved
	//  -> Helper_613C00 via the @0x48F360
	//  trampoline (direct call); no saved ->
	//  TriggerGlobalScript 0x58C (null) on node;
	//  Decrease.
	static void State_61B680(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 0xffffffff);
			Node* const node68 = ParamNode(node, 0x68);
			if (node68)
				node68->TriggerGlobalScript(0x57e, nullptr);
			if (!thread->HasSavedCallStack())
				Helper_613C00(thread, 0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->TriggerGlobalScript(0x58c, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61A670: Helper_6105D0
	//  resolver; nonzero -> clear bits 26-27 of
	//  the params[0x60] chain flag word,
	//  Helper_6179B0 (thread, 0); no saved ->
	//  marker 0x10 on node, params[0x4C] = 0.0f;
	//  Decrease.
	static void State_61A670(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved != 0)
		{
			Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
			Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
			if (inner20)
			{
				Node* const inner4 = *(Node**)((char*)inner20 + 4);
				if (inner4)
					*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
			}
			Helper_6179B0(thread, 0);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamFloat(node, 0x4c, 0.0f);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x619160: params[0x1C] set
	//  -> Helper_618D50 (thread, 0) (weapon list
	//  rebuild); no saved -> TriggerGlobalScript
	//  0x424 (null) on node; Decrease.
	static void State_619160(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x1c) != 0)
		{
			Helper_618D50(thread, 0);
			if (!thread->HasSavedCallStack() && node)
				node->TriggerGlobalScript(0x424, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C350: tear down both
	//  hand nodes (send -12 to params[0x20]/
	//  [0x24] gated by params[0x28]/[0x2C],
	//  saved-gated); marker 0xDC on Cache, poll
	//  prop 3 on the params[0x20] params[0x40]
	//  node, TriggerScript 0x49/0xFB {poll} on
	//  the Cache params[0x3F0] list element at
	//  elemSize*0x128 (saved bail); marker 2,
	//  type-334 PerformOperation(0xB, {slot0,
	//  0, params[0x14] head}), Helper_6179B0;
	//  Cache params[0xA8] == 2 -> Trigger 0x57F
	//  {0} on params[0x68]; *argWords clear ->
	//  poll 0x8D2 on parent, Trigger 0x270 {2}
	//  on the poll node; install
	//  Handler_611900; Decrease.
	static void State_61C350(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const poll3node = ParamNode(node20, 0x40);
		uint32_t poll3 = 0;
		PollWord_869E80(poll3node, 3, poll3);
		//  Native reads the enabled-entries list at Cache params+0x3F0 and
		//  indexes element 0x128 through its list header; the port word is
		//  the ListType storage handle, so the checked accessor indexes it.
		const uint32_t elemWord49 = ListElemByType(65, ParamWord(CacheScriptNode, 0x3f0), 0x128);
		Node* const trig49node = (Node*)(uintptr_t)elemWord49;
		if (trig49node)
			trig49node->TriggerScript(0x49, 0xfb, (const uint8_t*)&poll3);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(2);
		{
			DataType* const type334 = (DataType*)GlobalScriptsArray[334];
			uint32_t bufB[3];
			bufB[0] = (uint32_t)thread->CurrentLocalSlot(0);
			bufB[1] = 0;
			bufB[2] = StructWord(ParamWord(node, 0x14), 0);
			if (type334)
				PerformListOperation(type334, 0xb, bufB);
		}
		Helper_6179B0(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(CacheScriptNode, 0xa8) == 2)
		{
			uint32_t buf57f[1] = { 0 };
			Node* const node68 = ParamNode(node, 0x68);
			if (node68)
				node68->TriggerGlobalScript(0x57f, buf57f);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (!argWords || *(const uint32_t*)argWords == 0)
		{
			uint32_t poll8d2 = 0;
			PollWord_86A6A0(parent, 0x8d2, poll8d2);
			uint32_t buf270[1] = { 2 };
			Node* const pollNode = (Node*)(uintptr_t)poll8d2;
			if (pollNode)
				pollNode->TriggerGlobalScript(0x270, buf270);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_611900, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C500: local slot 1
	//  clear -> slot 1 = 1, Helper_616B10
	//  (thread, 0); Decrease. (native tests/sets
	//  the slot-1 word at the [[thread+8]+4]
	//  indexed [0xA3B760] slot base +4).
	static void State_61C500(ScriptThread* thread, void*)
	{
		if (thread->CurrentLocalSlot(1) == 0)
		{
			thread->CurrentLocalSlot(1) = 1;
			Helper_616B10(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61C540: send -12 (null)
	//  to params[0x20] node when params[0x28] set
	//  (saved bail), then to params[0x24] node
	//  when params[0x2C] set (saved bail);
	//  marker 2 on node, type-334
	//  PerformOperation(0xB, {slot 1, 0,
	//  params[0x14] head}), marker 2,
	//  PerformOperation(0xB, {slot 1, 0,
	//  params[0x14] head+4}), Helper_6179B0
	//  (thread, 0) (saved bail); poll 0xF5 on
	//  node, AddScriptProperty(0x2F, 0) on the
	//  poll node, poll 0x69F on node,
	//  SetIsBoneControl(true) (@0x50B410) on the
	//  poll node, CallPropertySetter(0x151C,
	//  slot 3 float) and AddScriptProperty(5,
	//  slot 4 bits) on params[0x68] node,
	//  marker 0x25 on Common params[0x84] node
	//  with its params[0xA4] = 1.0f
	//  ([0x9B33EC]); StoreMethodInformation(
	//  Handler_616450, -1, null, node, null);
	//  Decrease.
	static void State_61C540(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(2);
		{
			uint32_t bufB[3];
			bufB[0] = (uint32_t)thread->CurrentLocalSlot(1);
			bufB[1] = 0;
			bufB[2] = StructWord(ParamWord(node, 0x14), 0);
			if (type334)
				PerformListOperation(type334, 0xb, bufB);
		}
		if (node)
			node->_86B4B0(2);
		{
			uint32_t bufB[3];
			bufB[0] = (uint32_t)thread->CurrentLocalSlot(1);
			bufB[1] = 0;
			bufB[2] = StructWord(ParamWord(node, 0x14), 4);
			if (type334)
				PerformListOperation(type334, 0xb, bufB);
		}
		Helper_6179B0(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t pollF5 = 0;
		PollWord_86A6A0(node, 0xf5, pollF5);
		{
			uint32_t zero = 0;
			Node* const nodeF5 = (Node*)(uintptr_t)pollF5;
			if (nodeF5)
				nodeF5->AddScriptProperty(0x2f, &zero);
		}
		uint32_t poll69f = 0;
		PollWord_86A6A0(node, 0x69f, poll69f);
		{
			Node* const node69f = (Node*)(uintptr_t)poll69f;
			if (node69f)
				((Character*)node69f)->SetIsBoneControl(true);
		}
		{
			Node* const node68 = ParamNode(node, 0x68);
			const float slot3f = *reinterpret_cast<const float*>(&thread->CurrentLocalSlot(3));
			if (node68)
				node68->CallPropertySetter(0x151c, &slot3f);
			const uint32_t slot4bits = (uint32_t)thread->CurrentLocalSlot(4);
			if (node68)
				node68->AddScriptProperty(5, &slot4bits);
		}
		{
			Node* const common84 = (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
			if (common84)
				common84->_86B4B0(0x25);
			SetParamFloat(common84, 0xa4, 1.0f);
		}
		thread->StoreMethodInformation(&Handler_616450, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61A410: Helper_6105D0
	//  resolver; nonzero -> clear bits 26-27 of
	//  the params[0x60] chain flag word, send -12
	//  (null) to params[0x20] node when params
	//  [0x28] set, then to params[0x24] node when
	//  params[0x2C] set; no saved -> Helper_617420
	//  (thread, 0); no saved and params[0x28] set
	//  -> Helper_616B10 (thread, 0); Decrease.
	//  (Sibling of State_61A4E0 with
	//  Helper_617420 in place of Helper_6176F0.)
	static void State_61A410(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int resolved = 0;
		Helper_6105D0(thread, &resolved);
		if (resolved == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
		Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
		if (inner20)
		{
			Node* const inner4 = *(Node**)((char*)inner20 + 4);
			if (inner4)
				*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
		}
		if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
		{
			SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
			SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Helper_617420(thread, 0);
		if (!thread->HasSavedCallStack() && ParamWord(node, 0x28) != 0)
			Helper_616B10(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x611900 (jump
	//  table @0x611B40, states 0..4; 2 stack
	//  words): weapon-list setup handler. State 0
	//  adjusts stack by 2, clears local slot 1,
	//  markers Cache 0xCF and polls prop 0x1F0 on
	//  the Cache list-65 params[0x3BC] element 15
	//  into slot 0, markers node 2, runs type-334
	//  PerformOperation(0xB, {slot0, 1,
	//  params[0x14] head}), markers node 2, again
	//  Cache 0xCF + poll 0xA76 on element 15,
	//  type-216 PerformOperation(0xB, {15, poll,
	//  params[0x14]+0x10}), marker 0xB on node,
	//  params[0x38] = 15, TriggerGlobalScript
	//  0x22D (null) on node, then gate 1. States
	//  0/1 gate-1 fall-through: Cache marker
	//  0xDC, poll prop 3 on the params[0x20] node
	//  params[0x40] node, TriggerGlobalScript
	//  0xF7 {poll} on Cache list-65
	//  params[0x3F0] element 74, then gate 2.
	//  State 2 enters at gate 2; states 3/4 gate
	//  4 (-1 -> decrement x2 + pop @0x48E470, 1
	//  stays, else fall through). Tail: state 3,
	//  sleep -1.0f.
	static void Handler_611900(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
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
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(1) = 0;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elem15 = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), 15);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(elem15, 0x1f0, poll1f0);
			thread->CurrentLocalSlot(0) = (int)poll1f0;
			if (node)
				node->_86B4B0(2);
			{
				DataType* const type334 = (DataType*)GlobalScriptsArray[334];
				uint32_t bufB[3];
				bufB[0] = (uint32_t)thread->CurrentLocalSlot(0);
				bufB[1] = 1;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				if (type334)
					PerformListOperation(type334, 0xb, bufB);
			}
			if (node)
				node->_86B4B0(2);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elem15b = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), 15);
			uint32_t pollA76 = 0;
			PollWord_86A6A0(elem15b, 0xa76, pollA76);
			{
				DataType* const type216 = (DataType*)GlobalScriptsArray[216];
				uint32_t bufB2[3];
				bufB2[0] = 15;
				bufB2[1] = pollA76;
				bufB2[2] = StructWord(ParamWord(node, 0x14), 0x10);
				if (type216)
					PerformListOperation(type216, 0xb, bufB2);
			}
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 15);
			if (node)
				node->TriggerGlobalScript(0x22d, nullptr);
		}
		if (state == 0 || state == 1)
		{
			if (!gate(1))
				return;
			goto LabB611900;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Tail611900;
		}
		//  states 3/4
		if (!gate(4))
			return;
		goto Tail611900;
	LabB611900:
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xdc);
			Node* const node20 = ParamNode(node, 0x20);
			uint32_t poll3 = 0;
			PollWord_869E80(ParamNode(node20, 0x40), 3, poll3);
			Node* const trigNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3f0), 74);
			if (trigNode)
			{
				uint32_t bufF7[1] = { poll3 };
				trigNode->TriggerGlobalScript(0xf7, bufF7);
			}
		}
		if (!gate(2))
			return;
	Tail611900:
		thread->SetCurrentStackState(3);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: handler native @0x61CB70 (jump
	//  table @0x61CD60, states 0..8; no stack
	//  adjustment): hand-property / timer handler
	//  installed (State_61CE10) after resetting
	//  params[0x4C]. State 0 sets script property
	//  0x35 {0} on the params[0x20] node
	//  params[0x40] node and {1} on the
	//  params[0x24] node params[0x40] node, and
	//  swaps to {0}/{1} on the 24/20 targets when
	//  params[0x2C] is set and the params[0x24]
	//  node params[0x64] exceeds the params[0x20]
	//  node's. Player (parent == Common84) then
	//  pushes Handler_61CA10 at state 5 and
	//  returns. Common fall-through: params
	//  [0x4C] float <= 0 -> state 3 and push
	//  Handler_61A230; > 0 -> marker 0x10 on
	//  node, params[0x4C] -= Scene::TimePassed,
	//  frame-wait at state 1. States 1/2 gate 2
	//  into the same timer; states 3/4 gate 4,
	//  5/6 gate 6, 7/8 gate 8 (-1 -> pop
	//  @0x48E470, 1 stays, else fall through) to
	//  the sleep tail: state 7, sleep -1.0f.
	static void Handler_61CB70(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(1);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 8)
		{
			popTail();
			return;
		}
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
			Node* const node20 = ParamNode(node, 0x20);
			if (node20)
			{
				uint32_t zero = 0;
				Node* const target20 = ParamNode(node20, 0x40);
				if (target20)
					target20->AddScriptProperty(0x35, &zero);
			}
			Node* const node24 = ParamNode(node, 0x24);
			if (node24)
			{
				uint32_t one = 1;
				Node* const target24 = ParamNode(node24, 0x40);
				if (target24)
					target24->AddScriptProperty(0x35, &one);
			}
			if (ParamWord(node, 0x2c) != 0 && (int32_t)ParamWord(node24, 0x64) > (int32_t)ParamWord(node20, 0x64))
			{
				uint32_t zero = 0;
				Node* const target24b = ParamNode(node24, 0x40);
				if (target24b)
					target24b->AddScriptProperty(0x35, &zero);
				uint32_t one = 1;
				Node* const target20b = ParamNode(node20, 0x40);
				if (target20b)
					target20b->AddScriptProperty(0x35, &one);
			}
			goto PlayerLab61CB70;
		}
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			goto TimerLab61CB70;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto SleepTail61CB70;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto SleepTail61CB70;
		}
		//  states 7/8
		if (!gate(8))
			return;
		goto SleepTail61CB70;
	PlayerLab61CB70:
		{
			Node* const parent = ParentNode(node);
			if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
			{
				thread->SetCurrentStackState(5);
				thread->PushToCallStack(&Handler_61CA10, 0, node, (Scriptbaked*)GlobalScriptsArray[393]);
				return;
			}
		}
	TimerLab61CB70:
		{
			if (ParamFloat(node, 0x4c) > 0.0f)
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamFloat(node, 0x4c, ParamFloat(node, 0x4c) - Scene::TimePassed);
				frameWaitTail();
				return;
			}
			thread->SetCurrentStackState(3);
			thread->PushToCallStack(&Handler_61A230, 0, node, (Scriptbaked*)GlobalScriptsArray[393]);
			return;
		}
	SleepTail61CB70:
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: handler native @0x616450 (jump table
	//  @0x6167A8, states 0..7): state 0 adjusts the
	//  stack by 5 and clears slots 0/2, adds
	//  property 0x2F=1 to the node polled via
	//  property 0xF5, clears bone-control on the
	//  node polled via 0x69F, polls floats
	//  0x151C/5 from params[0x68] into slots 3/4,
	//  marks the common-params[0x84] node (0x25)
	//  and sets its params[0xA4] from Cache
	//  params[0x2B0] params[0x1B0], marks Cache
	//  (0xCF), polls 0x1F0 on Cache list
	//  params[0x3BC] element 16 into slot 1,
	//  pushes two list(truth) entries (op 0xB)
	//  from params[0x14], then runs
	//  Helper_613C00 (thread, 0). Gate 1
	//  fall-through sets params[0x68] property
	//  0x151C / property 5 from the Cache
	//  params[0x2B0] floats 0x1A8/0x1AC, state 2,
	//  frame-wait; states 2/3 gate 3 -> state 4
	//  frame-wait; states 4/5 gate 5 -> slot 0=1,
	//  sleep state 6; states 6/7 gate 7 -> sleep
	//  state 6. Gate -1 pops the 5-word frame.
	static void Handler_616450(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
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
		auto frameWaitTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(5);
			thread->CurrentLocalSlot(0) = 0;
			thread->CurrentLocalSlot(2) = 0;
			uint32_t pollF5 = 0;
			PollWord_86A6A0(node, 0xf5, pollF5);
			Node* const f5Node = (Node*)(uintptr_t)pollF5;
			if (f5Node)
			{
				uint32_t propVal = 1;
				f5Node->AddScriptProperty(0x2f, &propVal);
			}
			uint32_t poll69f = 0;
			PollWord_86A6A0(node, 0x69f, poll69f);
			Node* const f69fNode = (Node*)(uintptr_t)poll69f;
			if (f69fNode)
				((Character*)f69fNode)->SetIsBoneControl(false);
			Node* const node68 = ParamNode(node, 0x68);
			float poll151c = 0.0f;
			PollFloat_86A6A0(node68, 0x151c, poll151c);
			slotF(3) = poll151c;
			uint32_t poll5 = 0;
			PollWord_869E80(node68, 5, poll5);
			slotF(4) = *(const float*)&poll5;
			Node* const common84Node = (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
			Node* const node2b0 = ParamNode(CacheScriptNode, 0x2b0);
			const float f1b0 = ParamFloat(node2b0, 0x1b0);
			if (common84Node)
				common84Node->_86B4B0(0x25);
			SetParamFloat(common84Node, 0xa4, f1b0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), 16);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(elemNode, 0x1f0, poll1f0);
			thread->CurrentLocalSlot(1) = (int)poll1f0;
			DataType* const type334 = (DataType*)GlobalScriptsArray[334];
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = poll1f0;
				bufB[1] = 1;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				if (type334)
					PerformListOperation(type334, 0xb, bufB);
			}
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB2[3];
				bufB2[0] = poll1f0;
				bufB2[1] = 1;
				bufB2[2] = StructWord(ParamWord(node, 0x14), 4);
				if (type334)
					PerformListOperation(type334, 0xb, bufB2);
			}
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 0x10);
			ScriptThread::CurrentScriptNode = node;
			Helper_613C00(thread, 0);
			if (!gate(1))
				return;
			goto SetterSeg616450;
		}
		else if (state == 1)
		{
			if (!gate(1))
				return;
			goto SetterSeg616450;
		}
		else if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			thread->SetCurrentStackState(4);
			frameWaitTail();
			return;
		}
		else if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			thread->CurrentLocalSlot(0) = 1;
			goto SleepSeg616450;
		}
		else
		{
			if (!gate(7))
				return;
		}
	SleepSeg616450:
		thread->SetCurrentStackState(6);
		thread->SetSleepTime(-1.0f, false);
		return;
	SetterSeg616450:
		{
			Node* const node68 = ParamNode(node, 0x68);
			Node* const node2b0 = ParamNode(CacheScriptNode, 0x2b0);
			float f1a8 = ParamFloat(node2b0, 0x1a8);
			if (node68)
				node68->CallPropertySetter(0x151c, &f1a8);
			float f1ac = ParamFloat(node2b0, 0x1ac);
			if (node68)
				node68->AddScriptProperty(5, reinterpret_cast<const uint32_t*>(&f1ac));
		}
		thread->SetCurrentStackState(2);
		frameWaitTail();
	}

	//  Purpose: handler native @0x6167D0 (jump table
	//  @0x616AE4, states 0..9): state 0 adjusts the
	//  stack by 1, marks Cache (0xCF), polls 0x1F0
	//  on Cache list params[0x3BC] element 17 into
	//  slot 0, pushes one list(truth) entry (op
	//  0xB) from params[0x14], then runs
	//  Helper_613C00 (thread, 0). Gate 1
	//  fall-through draws a random index in 0..2
	//  (Rand_number * 3.0, redrawn on 3) into
	//  params[0x6C], calls _86A250(0x45) on
	//  params[0x20] with that element of the
	//  params[0x70] list. Gate 2 fall-through
	//  marks params[0x20] (0x13), sets its
	//  params[0x64]=1 and sends -12 (null) to the
	//  params[0x20]/[0x24] nodes (params[0x28]/
	//  [0x2C] gated). Gate 3 fall-through: state
	//  4, frame-wait; states 4/5 gate 5 -> state
	//  6, PushToCallStack(Handler_611C90, 0, node,
	//  GSA[393]); states 6/7 gate 7 and states
	//  8/9 gate 9 -> sleep state 8. Gate -1 pops
	//  the 1-word frame.
	static void Handler_6167D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 9)
		{
			popTail();
			return;
		}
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
		auto frameWaitTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* node20 = nullptr;
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xcf);
			Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(CacheScriptNode, 0x3bc), 17);
			uint32_t poll1f0 = 0;
			PollWord_86A6A0(elemNode, 0x1f0, poll1f0);
			thread->CurrentLocalSlot(0) = (int)poll1f0;
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = poll1f0;
				bufB[1] = 1;
				bufB[2] = StructWord(ParamWord(node, 0x14), 0);
				DataType* const type334 = (DataType*)GlobalScriptsArray[334];
				if (type334)
					PerformListOperation(type334, 0xb, bufB);
			}
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x38, 0x11);
			ScriptThread::CurrentScriptNode = node;
			Helper_613C00(thread, 0);
			if (!gate(1))
				return;
			goto SegAfterGate16167D0;
		}
		else if (state == 1)
		{
			if (!gate(1))
				return;
			goto SegAfterGate16167D0;
		}
		else if (state == 2)
		{
			goto Gate2Seg6167D0;
		}
		else if (state == 3)
		{
			goto Gate3Seg6167D0;
		}
		else if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto PushSeg6167D0;
		}
		else if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			goto SleepSeg6167D0;
		}
		else
		{
			if (!gate(9))
				return;
		}
	SleepSeg6167D0:
		thread->SetCurrentStackState(8);
		thread->SetSleepTime(-1.0f, false);
		return;
	PushSeg6167D0:
		thread->SetCurrentStackState(6);
		thread->PushToCallStack(&Handler_611C90, 0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		return;
	SegAfterGate16167D0:
		{
			if (node)
				node->_86B4B0(0x18);
			int pickIdx = 3;
			SetParamWord(node, 0x6c, (uint32_t)pickIdx);
			do
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				pickIdx = (int)(randF * 3.0f);
				if (node)
					node->_86B4B0(0x18);
				SetParamWord(node, 0x6c, (uint32_t)pickIdx);
			} while (pickIdx == 3);
			if (node)
				node->_86B4B0(0x19);
			uint32_t elem = ListElemByType(65, ParamWord(node, 0x70), (int)ParamWord(node, 0x6c));
			node20 = ParamNode(node, 0x20);
			if (node20)
				node20->_86A250(0x45, &elem);
		}
	Gate2Seg6167D0:
		if (!gate(2))
			return;
		{
			node20 = ParamNode(node, 0x20);
			if (node20)
				node20->_86B4B0(0x13);
			SetParamWord(node20, 0x64, 1);
			ScriptThread::CurrentScriptNode = node;
			if (ParamWord(node, 0x28) != 0 && ParamNode(node, 0x20))
			{
				SendScript_869E60(ParamNode(node, 0x20), -12, nullptr);
				if (thread->HasSavedCallStack())
					goto Gate3Seg6167D0;
			}
			if (ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(ParamNode(node, 0x24), -12, nullptr);
		}
	Gate3Seg6167D0:
		if (!gate(3))
			return;
		thread->SetCurrentStackState(4);
		frameWaitTail();
	}

	//  Purpose: handler native @0x61A6F0 (thread
	//  handler, 9 stack words, states 0..0x23):
	//  main weapon equip/swap state machine. State
	//  0 adjusts 9, slot4 = 0.25f, mode-gated
	//  TriggerGlobalScript 0x58C. Early gates
	//  1/3/2 (58C + hand-index latching into slots
	//  6/7, -12 sends), gate 4, then the resolver:
	//  type-216 PerformOperation(0xB) amount writes
	//  with Helper_612740/612AA0 setting slots 0/1,
	//  list refresh writes into params[0x64] of
	//  both hands. Poll prop 0x2C modes drive
	//  params[0x48] flag, Helper_6179B0 calls
	//  (gates 5/6, 0xB/0xC, 0x20/0x21) and Sends
	//  -5/-41. Tail: slot0/slot1 completion sets
	//  state + frame-wait or SetSleepTime(slot4)
	//  for non-players; timer states 0x11..0x1F
	//  decrement slot5 by TimePassed blends;
	//  slot1 path polls prop 2 + Trigger 0xE6 and
	//  arms state 0x16/0x18; exhaustion ->
	//  marker 0x10, params[0x4C] clear, optional
	//  right-hand rand lerp (gate 0x22),
	//  TriggerGlobalScript 0x58C, gate 0x23.
	//  Pop tail: stack -= 9, pop.
	static void Handler_61A6F0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 9; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x23)
		{
			popTail();
			return;
		}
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
		Node* const parent = ParentNode(node);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto sleepTail = [&](const int newState, const float sleepF) {
			thread->SetCurrentStackState(newState);
			thread->SetSleepTime(sleepF, false);
		};
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		auto chainElem = [&](const uint32_t listPtr, const int typeIdx, const int idx) -> int {
			//  `listPtr` is the list handle stored in the struct field; native
			//  follows its list header ([listPtr+4] -> [+4]) here, which the
			//  port does not reproduce (see StructFieldListElem). The checked
			//  accessor indexes the same element and answers 0 for a word that
			//  is not a live list (native reads foreign memory on those).
			return (int)ListElemByType(typeIdx, listPtr, idx);
		};
		auto lst216 = [&](const int off, const int idx) -> int {
			return chainElem(StructWord(ParamWord(node, 0x14), off), 216, idx);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(9);
			slotF(4) = 0.25f;
			const int32_t mode6c = (int32_t)ParamWord(ParamNode(node, 0x5c), 0x6c);
			if (mode6c > 0xb && mode6c < 0x11)
			{
				if (node)
					node->TriggerGlobalScript(0x58c, nullptr);
				goto Case1Seg;
			}
			goto Lab7b1;
		}
		if (state == 1)
		{
		Case1Seg:
			if (!gate(1))
				return;
			goto Lab7b1;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto AfterSlot7;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto AfterSlot7;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Body;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto After58cGate7;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto After58cGate7;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto LabAc2d;
		}
		if (state == 8 || state == 9)
		{
			if (!gate(9))
				return;
			goto LabAc2d;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto LabAc2d;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto After58cGateD;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto After58cGateD;
		}
		if (state == 13)
		{
			if (!gate(0xd))
				return;
			goto LabAc2d;
		}
		if (state == 14)
		{
			if (!gate(0xe))
				return;
			goto Send41Seg;
		}
		if (state == 15)
		{
			if (!gate(0xf))
				return;
			goto LabAc2dTail;
		}
		if (state == 16)
		{
			if (!gate(0x10))
				return;
			goto Slot0Tail;
		}
		if (state == 17 || state == 18)
		{
			if (!gate(0x12))
				return;
			slotF(5) -= Scene::TimePassed * 0.25f + Scene::RealTimePassed * 0.75f;
			if (slotF(5) > 0.0f)
			{
				frameWaitTail(0x11);
				return;
			}
			goto BreakTail;
		}
		if (state == 19 || state == 20)
		{
			if (!gate(0x14))
				return;
			goto BreakTail;
		}
		if (state == 21)
		{
			if (!gate(0x15))
				return;
			goto Slot1Tail;
		}
		if (state == 22 || state == 23)
		{
			if (!gate(0x17))
				return;
			slotF(5) -= Scene::TimePassed * 0.25f + Scene::RealTimePassed * 0.75f;
			if (slotF(5) <= 0.0f)
				goto LabB38f;
			frameWaitTail(0x16);
			return;
		}
		if (state == 24 || state == 25)
		{
			if (!gate(0x19))
				return;
			goto LabB38f;
		}
		if (state == 26 || state == 27)
		{
			if (!gate(0x1b))
				return;
			if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
				slotF(5) -= Scene::TimePassed * 0.25f + Scene::RealTimePassed * 0.75f;
			else
				slotF(5) -= Scene::TimePassed;
			if (slotF(5) > 0.0f)
			{
				frameWaitTail(0x1a);
				return;
			}
			goto LabB38f;
		}
		if (state == 28 || state == 29)
		{
			if (!gate(0x1d))
				return;
			slotF(5) -= Scene::RealTimePassed;
			goto LabB295;
		}
		if (state == 30 || state == 31)
		{
			if (!gate(0x1f))
				return;
			goto LabB2fc;
		}
		if (state == 32)
		{
			if (!gate(0x20))
				return;
			goto BreakTail;
		}
		if (state == 33)
		{
			if (!gate(0x21))
				return;
			goto BreakTail;
		}
		if (state == 34)
		{
			if (!gate(0x22))
				return;
			goto LabB38fCont;
		}
		//  state 35
		if (!gate(0x23))
			return;
		popTail();
		return;
	Lab7b1:
		if (ParamWord(node, 0x28) == 0 || ParamWord(node, 0x20) == 0)
		{
			if (node)
				node->TriggerGlobalScript(0x58c, nullptr);
			if (!gate(3))
				return;
		}
		else
		{
			thread->CurrentLocalSlot(6) = (int)ParamWord(node20, 0x14);
			if ((int32_t)ParamWord(node20, 0x28) == -1 && (int32_t)ParamWord(node20, 0x64) > 0)
			{
				if (node)
					node->TriggerGlobalScript(0x58c, nullptr);
				if (!gate(2))
					return;
			}
		}
	AfterSlot7:
		if (ParamWord(node, 0x2c) != 0)
			thread->CurrentLocalSlot(7) = (int)ParamWord(node24, 0x14);
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			bool sendSecond = false;
			if (ParamWord(node, 0x28) == 0 || ParamWord(node, 0x20) == 0)
				sendSecond = true;
			else
			{
				SendScript_869E60(node20, -12, nullptr);
				sendSecond = !thread->HasSavedCallStack();
			}
			if (sendSecond && ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(node24, -12, nullptr);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(4))
			return;
	Case4Body:
		if ((int32_t)ParamWord(node20, 0x64) < (int32_t)ParamWord(node20, 0x68))
		{
			if (node)
				node->_86B4B0(2);
			{
				uint32_t bufB[3];
				bufB[0] = (uint32_t)thread->CurrentLocalSlot(6);
				bufB[1] = ParamWord(node20, 0x64);
				bufB[2] = StructWord(ParamWord(node, 0x14), 0x10);
				if (type216)
					PerformListOperation(type216, 0xb, bufB);
			}
			if (ParamWord(node, 0x2c) == 0)
			{
				uint32_t bufR[2];
				bufR[0] = (uint32_t)thread->CurrentLocalSlot(6);
				bufR[1] = (uint32_t)thread->CurrentLocalSlot(6);
				Helper_612740(thread, bufR);
				if (bufR[0] != 0)
					thread->CurrentLocalSlot(0) = 1;
			}
			else
			{
				if (node)
					node->_86B4B0(2);
				{
					uint32_t bufB[3];
					bufB[0] = (uint32_t)thread->CurrentLocalSlot(7);
					bufB[1] = ParamWord(node24, 0x64);
					bufB[2] = StructWord(ParamWord(node, 0x14), 0x14);
					if (type216)
						PerformListOperation(type216, 0xb, bufB);
				}
				if (thread->CurrentLocalSlot(6) == thread->CurrentLocalSlot(7))
				{
					if ((int32_t)ParamWord(node24, 0x64) < (int32_t)ParamWord(node24, 0x68))
					{
						uint32_t bufR[2];
						bufR[0] = (uint32_t)thread->CurrentLocalSlot(6);
						bufR[1] = (uint32_t)thread->CurrentLocalSlot(6);
						Helper_612AA0(thread, bufR);
						if (bufR[0] != 0)
						{
							thread->CurrentLocalSlot(0) = 1;
							thread->CurrentLocalSlot(1) = 1;
						}
					}
					else
					{
						uint32_t bufR[2];
						bufR[0] = (uint32_t)thread->CurrentLocalSlot(6);
						bufR[1] = (uint32_t)thread->CurrentLocalSlot(6);
						Helper_612740(thread, bufR);
						if (bufR[0] != 0)
							thread->CurrentLocalSlot(0) = 1;
					}
				}
				else
				{
					uint32_t bufR[2];
					bufR[0] = (uint32_t)thread->CurrentLocalSlot(6);
					bufR[1] = (uint32_t)thread->CurrentLocalSlot(6);
					Helper_612740(thread, bufR);
					if (bufR[0] != 0)
						thread->CurrentLocalSlot(0) = 1;
					uint32_t bufR2[2];
					bufR2[0] = (uint32_t)thread->CurrentLocalSlot(7);
					bufR2[1] = (uint32_t)thread->CurrentLocalSlot(7);
					Helper_612740(thread, bufR2);
					if (bufR2[0] != 0)
						thread->CurrentLocalSlot(1) = 1;
				}
			}
			if (node)
				node->_86B4B0(2);
			{
				const int v20 = lst216(0x10, thread->CurrentLocalSlot(6));
				if (node)
					node->_86B4B0(0x13);
				SetParamWord(node20, 0x64, (uint32_t)v20);
			}
			if (ParamWord(node, 0x2c) != 0)
			{
				if (node)
					node->_86B4B0(2);
				const int v24 = lst216(0x14, thread->CurrentLocalSlot(7));
				if (node)
					node->_86B4B0(0x13);
				SetParamWord(node24, 0x64, (uint32_t)v24);
			}
		}
		if ((uint32_t)(uintptr_t)parent == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t poll2c = 0;
			PollWord_869E80(node, 0x2c, poll2c);
			if (poll2c == 0)
			{
				thread->CurrentLocalSlot(8) = 0;
			}
			else
			{
				PollWord_869E80(node, 0x2c, poll2c);
				if (poll2c == 1)
				{
					int modeFlag = 0;
					Helper_610760(thread, &modeFlag);
					if (modeFlag == 0)
					{
						if (ParamWord(node, 0x48) != 0)
						{
							if (node)
								node->_86B4B0(0xf);
							SetParamWord(node, 0x48, 0);
							frameWaitTail(8);
							return;
						}
					}
					else
					{
						if (node)
							node->_86B4B0(0xf);
						SetParamWord(node, 0x48, 1);
						if (ParamWord(node20, 0x64) == 0)
						{
							if (ParamWord(node, 0x2c) == 0)
							{
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = node;
								Helper_6179B0(thread, 0);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
								if (!gate(6))
									return;
							}
							else if (ParamWord(node24, 0x64) == 0)
							{
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = node;
								Helper_6179B0(thread, 0);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
								if (!gate(5))
									return;
							}
						}
						if (node)
							node->TriggerGlobalScript(0x58c, nullptr);
						if (!gate(7))
							return;
					}
				}
				else
				{
					PollWord_869E80(node, 0x2c, poll2c);
					if (poll2c == 2)
					{
						SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
						if (!gate(10))
							return;
					}
					else
					{
						PollWord_869E80(node, 0x2c, poll2c);
						if (poll2c == 3)
						{
							if (ParamWord(node20, 0x64) == 0)
							{
								if (ParamWord(node, 0x2c) == 0)
								{
									const Node* const savedNode = ScriptThread::CurrentScriptNode;
									ScriptThread::CurrentScriptNode = node;
									Helper_6179B0(thread, 0);
									ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
									if (!gate(0xc))
										return;
								}
								else if (ParamWord(node24, 0x64) == 0)
								{
									const Node* const savedNode = ScriptThread::CurrentScriptNode;
									ScriptThread::CurrentScriptNode = node;
									Helper_6179B0(thread, 0);
									ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
									if (!gate(0xb))
										return;
								}
							}
							if (node)
								node->TriggerGlobalScript(0x58c, nullptr);
							if (!gate(0xd))
								return;
						}
					}
				}
			}
		}
	LabAc2d:
		if (thread->CurrentLocalSlot(0) == 0 && thread->CurrentLocalSlot(1) == 0)
		{
			goto Slot0Tail2;
		}
		if (ParamWord(node, 0x20) == 0)
		{
			if (node)
				node->TriggerGlobalScript(0x58c, nullptr);
			if (!gate(0xe))
				return;
		}
	Send41Seg:
		{
			float sendF = ParamFloat(node20, 0x6c);
			SendScript_869E60(ParamNode(node, 0x58), -41, &sendF);
		}
		if (!gate(0xf))
			return;
	LabAc2dTail:
		(void)0;
	Slot0Tail2:
		if (thread->CurrentLocalSlot(0) != 0)
		{
		Slot0Tail:
			if (thread->CurrentLocalSlot(6) != 0xb && thread->CurrentLocalSlot(6) != 0x12 && thread->CurrentLocalSlot(6) != 0x13)
			{
				Node* const node20Parent = ParentNode(node20);
				uint32_t poll2 = 0;
				PollWord_869E80(node20Parent, 2, poll2);
				uint32_t bufE6[2];
				bufE6[0] = ParamWord(node20, 0xb4);
				bufE6[1] = 0xffffffff;
				Node* const trigNode = (Node*)(uintptr_t)poll2;
				if (trigNode)
					trigNode->TriggerGlobalScript(0xe6, bufE6);
				if (!gate(0x10))
					return;
			}
			if ((uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84))
			{
				sleepTail(0x13, slotF(4));
				return;
			}
			slotF(5) = slotF(4);
			frameWaitTail(0x11);
			return;
		}
		goto BreakTail;
	After58cGate7:
		if (node)
			node->TriggerGlobalScript(0x58c, nullptr);
		if (!gate(7))
			return;
		goto LabAc2d;
	After58cGateD:
		if (node)
			node->TriggerGlobalScript(0x58c, nullptr);
		if (!gate(0xd))
			return;
	LabB295:
		if (slotF(5) > 0.0f)
		{
			frameWaitTail(0x1c);
			return;
		}
		goto LabB2fc;
	BreakTail:
		(void)0;
	LabB2fc:
		if (ParamWord(node, 0x20) != 0 && ParamWord(node20, 0x64) == 0)
		{
			if (ParamWord(node, 0x2c) == 0)
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_6179B0(thread, 0);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (!gate(0x21))
					return;
			}
			else if (ParamWord(node24, 0x64) == 0)
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_6179B0(thread, 0);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (!gate(0x20))
					return;
			}
		}
		goto TailEnd61A6F0;
	Slot1Tail:
		(void)0;
		goto TailEnd61A6F0;
	LabB38f:
		if (node)
			node->_86B4B0(0x10);
		SetParamFloat(node, 0x4c, 0.0f);
		if ((uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84) && ParamWord(node, 0x20) != 0)
		{
			const int32_t idx20w = (int32_t)ParamWord(node20, 0x14);
			if (idx20w == 0x12 || idx20w == 0x13 || idx20w == 0xb)
			{
				float lerpF = 0.0f;
				if (ParamWord(node20, 0x74) != 0)
				{
					float randF = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&randF);
					lerpF = (ParamFloat(node20, 0x108) - ParamFloat(node20, 0x104)) * randF + ParamFloat(node20, 0x104);
				}
				if (node)
					node->_86B4B0(0x10);
				SetParamFloat(node, 0x4c, lerpF);
				if (!gate(0x22))
					return;
			}
		}
	TailEnd61A6F0:
		if (node)
			node->TriggerGlobalScript(0x58c, nullptr);
	LabB38fCont:
		if (!gate(0x23))
			return;
		popTail();
	}

	//  Purpose: handler native @0x610E60 (thread
	//  handler, 0x20 stack words, states 0..0x14):
	//  weapon throw/aim controller. State 0 adjusts
	//  0x20, slot4 = 0.25f bits pattern init (slots
	//  0x38/0x3C/0x34 zeroed), marker 0x12,
	//  params[0x54] = 1, slot0x16 = params[0x20]
	//  params[0x14], slot0x17 = params[0x60] params
	//  [8] float; nonzero target polls prop 6 /
	//  0xA0C / 0 on the params[0x5C] chain and may
	//  TriggerGlobalScript 0x3E4 on the Cache264
	//  params[0x10] node. Gate 1 -> Trigger 0x495
	//  on params[0x50] node; gate 2 sets timer
	//  slots 0x10/0x11 = 2.0, 0x12 = 3.0, 0x13 = 0.1.
	//  Slot0x17 zero -> Trigger 0x48D on params
	//  [0x50] node, marker 0x12, params[0x54] = 0,
	//  StoreMethodInformation(self, -1, null, node,
	//  null) (@48CDF0), gate 0x14 -> pop. Thispath
	//  gates 3 (slot0x15 clear after poll 0x62D on
	//  parent + Trigger 0x590 on poll result),
	//  slot0x16 modes 12/13 (marker 4, params[0x58]
	//  params[0x1C] = slot0x17, send -45 {0}) gate
	//  4, world-pos capture gate 5, else poll 6/5
	//  path (Trigger 0x2CD on poll5 result, parent
	//  params[0x58] write, send -45 {3}) gates
	//  6/7, direction capture gate 8, distance
	//  check vs params[0x20] params[0x8C] (Trigger
	//  0x48D, gate 9, Trigger 0x497 on Cache264
	//  node, gate 10, marker 0x12 + params[0x54] =
	//  0 + StoreMethodInformation(self) gate 0xB).
	//  Timer: slot0x11 -= slot0x12 * RealTimePassed;
	//  negative -> Trigger 0x4D3 {1, 0, slot0xD,
	//  slot0} on params[0x50] node gate 0xC, slots
	//  0x1E/0x1F = 0. Elapsed<=0x13 or frames<2 ->
	//  state 0xD frame-wait; else slot0x11 =
	//  slot0x10, slot0x15 = 1. Helper_6102D0
	//  (thread, {slot0x11, slot1..3 from slot0,
	//  slot0xF out}) gate 0xF, Trigger 0x4D3
	//  {slot0xF, slot0, slot0x11, slot0xD} gate
	//  0x10, angle wrap slot0xD += slot0xE *
	//  RealTimePassed (mod 2PI) when slot0x11 <=
	//  0.5, state 0x11 frame-wait. States 0x11/0x12
	//  gate 0x12 refresh slot0x17; states 0xD/0xE
	//  gate 0xE. Pop tail: stack -= 0x20, pop.
	static void Handler_610E60(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x20; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x14)
		{
			popTail();
			return;
		}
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
		Node* const parent = ParentNode(node);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node50 = ParamNode(node, 0x50);
		Node* const node58 = ParamNode(node, 0x58);
		Node* const node60 = ParamNode(node, 0x60);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		float targetF53 = 0.0f;
		uint32_t hPoll6w = 0, hPoll5w = 0, hPoll4w = 0;
		Vector4f hWp610;
		Node* hCache264node = nullptr;
		Node* hCacheTarget = nullptr;
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x20);
			thread->CurrentLocalSlot(0x38 / 4) = 0x4116cbe4;
			thread->CurrentLocalSlot(0x38 / 4 + 1) = 0;
			thread->CurrentLocalSlot(0x38 / 4 - 1) = 0;
			if (node)
				node->_86B4B0(0x12);
			SetParamWord(node, 0x54, 1);
			thread->CurrentLocalSlot(0x58 / 4) = (int)ParamWord(node20, 0x14);
			const float targetF = ParamFloat(node60, 8);
			thread->CurrentLocalSlot(0x54 / 4) = 1;
			slotF(0x5c / 4) = targetF;
			if (targetF != 0.0f)
			{
				Node* const targetNode = (Node*)(uintptr_t)ParamWord(node60, 8);
				uint32_t poll6 = 0;
				PollWord_869E80(targetNode, 6, poll6);
				uint32_t pollA0c = 0;
				PollWord_86A6A0((Node*)(uintptr_t)poll6, 0xa0c, pollA0c);
				uint32_t poll0 = 0;
				PollWord_869E80(ParamNode(node, 0x5c), 0, poll0);
				if (pollA0c == 1 && poll0 != 6)
				{
					Node* const cache264node = ParamNode(CacheScriptNode, 0x264);
					Node* const cacheTarget = ParamNode(cache264node, 0x10);
					if (cacheTarget)
						cacheTarget->TriggerGlobalScript(0x3e4, nullptr);
					goto TimerSeg;
				}
			}
			goto Lab11066;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			if (node50)
				node50->TriggerGlobalScript(0x495, nullptr);
			goto Case2Seg;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			slotF(0x15) = 0.0f;
			goto AfterSlot15;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Body;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Body;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Body;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Body;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Body;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Body;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto TimerSeg;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto TimerSeg;
		}
		if (state == 13 || state == 14)
		{
			if (!gate(0xe))
				return;
			goto ElapsedSeg;
		}
		if (state == 15)
		{
			if (!gate(0xf))
				return;
			goto Case15Body;
		}
		if (state == 16)
		{
			if (!gate(0x10))
				return;
			goto Case16Body;
		}
		if (state == 17 || state == 18)
		{
			if (!gate(0x12))
				return;
			slotF(0x17) = ParamFloat(node60, 8);
			goto Lab1105f;
		}
		if (state == 19)
		{
			if (!gate(0x13))
				return;
			goto Lab11066;
		}
		//  state 20
		if (!gate(0x14))
			return;
		popTail();
		return;
	Case2Seg:
		if (!gate(2))
			return;
	Case2Body:
		slotF(0x10) = 2.0f;
		slotF(0x11) = 2.0f;
		slotF(0x12) = 3.0f;
		slotF(0x13) = 0.1f;
	Lab1105f:
		if (slotF(0x17) == 0.0f)
		{
		Lab11066:
			if (node50)
				node50->TriggerGlobalScript(0x48d, nullptr);
			if (!gate(0x13))
				return;
			if (node)
				node->_86B4B0(0x12);
			SetParamWord(node, 0x54, 0);
			thread->StoreMethodInformation(&Handler_610E60, -1, nullptr, node, nullptr);
			if (!gate(0x14))
				return;
			popTail();
			return;
		}
		if (slotF(0x15) != 0.0f)
		{
			uint32_t poll62d = 0;
			PollWord_86A6A0(parent, 0x62d, poll62d);
			Node* const pollNode = (Node*)(uintptr_t)poll62d;
			if (pollNode)
				pollNode->TriggerGlobalScript(0x590, nullptr);
			if (!gate(3))
				return;
			slotF(0x15) = 0.0f;
		}
	AfterSlot15:
		if (thread->CurrentLocalSlot(0x16) == 12 || thread->CurrentLocalSlot(0x16) == 13)
		{
			targetF53 = slotF(0x17);
			if (node)
				node->_86B4B0(4);
			SetParamFloat(node58, 0x1c, targetF53);
			{
				uint32_t buf0[1] = { 0 };
				SendScript_869E60(node58, -45, buf0);
			}
			if (!gate(4))
				return;
		Case4Body:
			{
				Vector4f wp;
				if (parent)
					parent->GetWorldPos(wp);
				slotF(1) = wp.x;
				slotF(2) = wp.y;
				slotF(3) = wp.z;
			}
			if (!gate(5))
				return;
		Case5Body:
			slotF(0) = slotF(0x17);
		}
		else
		{
			PollWord_869E80(node, 6, hPoll6w);
			PollWord_869E80(node, 5, hPoll5w);
			slotF(0) = *(const float*)&hPoll5w;
			{
				Node* const poll5Node = (Node*)(uintptr_t)hPoll5w;
				if (poll5Node)
					poll5Node->TriggerGlobalScript(0x2cd, nullptr);
			}
			if (!gate(6))
				return;
		Case6Body:
			{
				PollWord_869E80(node, 4, hPoll4w);
				slotF(1) = *(const float*)&hPoll4w;
				slotF(2) = slotF(2);
				slotF(3) = slotF(3);
			}
			{
				const float slot0f = slotF(0);
				if (node)
					node->_86B4B0(4);
				SetParamFloat(node58, 0x1c, slot0f);
			}
			{
				uint32_t buf3[1] = { 3 };
				SendScript_869E60(node58, -45, buf3);
			}
			if (!gate(7))
				return;
		Case7Body:
			{
				if (parent)
					parent->GetWorldPos(hWp610);
				slotF(4) = slotF(1) - hWp610.x;
				slotF(5) = slotF(2) - hWp610.y;
				slotF(6) = slotF(3) - hWp610.z;
			}
			if (!gate(8))
				return;
		Case8Body:
			if (ParamFloat(node20, 0x8c) < sqrtf(slotF(4) * slotF(4) + slotF(5) * slotF(5) + slotF(6) * slotF(6)))
			{
				if (node50)
					node50->TriggerGlobalScript(0x48d, nullptr);
				if (!gate(9))
					return;
			Case9Body:
				{
					hCache264node = ParamNode(CacheScriptNode, 0x264);
					hCacheTarget = ParamNode(hCache264node, 0x10);
					if (hCacheTarget)
						hCacheTarget->TriggerGlobalScript(0x497, nullptr);
				}
				if (!gate(10))
					return;
			Case10Body:
				if (node)
					node->_86B4B0(0x12);
				SetParamWord(node, 0x54, 0);
				thread->StoreMethodInformation(&Handler_610E60, -1, nullptr, node, nullptr);
				if (!gate(0xb))
					return;
			}
		}
	TimerSeg:
		slotF(0x11) -= slotF(0x12) * Scene::RealTimePassed;
		if (slotF(0x11) < 0.0f)
		{
			slotF(0xf) = 1.0f;
			{
				uint32_t buf4d3[4];
				buf4d3[0] = 1;
				buf4d3[1] = 0;
				buf4d3[2] = (uint32_t)thread->CurrentLocalSlot(0xd);
				buf4d3[3] = (uint32_t)thread->CurrentLocalSlot(0);
				if (node50)
					node50->TriggerGlobalScript(0x4d3, buf4d3);
			}
			if (!gate(0xc))
				return;
			slotF(0x1e) = 0.0f;
			slotF(0x1f) = 0.0f;
		}
	ElapsedSeg:
		if (thread->CurrentLocalSlot(0x1e) <= thread->CurrentLocalSlot(0x13) || thread->CurrentLocalSlot(0x1f) < 2)
		{
			slotF(0x1e) += Scene::RealTimePassed;
			slotF(0x1f) = (float)((int)slotF(0x1f) + 1);
			frameWaitTail(0xd);
			return;
		}
		slotF(0x11) = slotF(0x10);
		slotF(0xd) = 0.0f;
		slotF(0x15) = 1.0f;
		{
			uint32_t bufD0[16] = {};
			bufD0[0] = (uint32_t)thread->CurrentLocalSlot(0x11);
			bufD0[1] = (uint32_t)thread->CurrentLocalSlot(1);
			bufD0[2] = (uint32_t)thread->CurrentLocalSlot(2);
			bufD0[3] = (uint32_t)thread->CurrentLocalSlot(3);
			Helper_6102D0(thread, bufD0);
			thread->CurrentLocalSlot(0xf) = (int)bufD0[0];
		}
		if (!gate(0xf))
			return;
	Case15Body:
		{
			uint32_t buf4d3[4];
			buf4d3[0] = (uint32_t)thread->CurrentLocalSlot(0xf);
			buf4d3[1] = (uint32_t)thread->CurrentLocalSlot(0);
			buf4d3[2] = (uint32_t)thread->CurrentLocalSlot(0x11);
			buf4d3[3] = (uint32_t)thread->CurrentLocalSlot(0xd);
			if (node50)
				node50->TriggerGlobalScript(0x4d3, buf4d3);
		}
		if (!gate(0x10))
			return;
	Case16Body:
		if (slotF(0x11) <= 0.5f)
		{
			float ang = slotF(0xe) * Scene::RealTimePassed + slotF(0xd);
			if (ang > 6.2831855f)
				ang -= 6.2831855f;
			slotF(0xd) = ang;
		}
		frameWaitTail(0x11);
		return;
	BreakTail610E60:
		popTail();
	}

	//  Purpose: state @0x610DE0: poll props
	//  0x372/0x618/0x372/0x619 (floats) on the
	//  parent node; 0x619 <= 0x618 ->
	//  TriggerGlobalScript 0x58C (null) on node;
	//  Decrease.
	static void State_610DE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		float v372 = 0.0f, v618 = 0.0f, v619 = 0.0f;
		PollFloat_86A6A0(parent, 0x372, v372);
		PollFloat_86A6A0(parent, 0x618, v618);
		PollFloat_86A6A0(parent, 0x372, v372);
		PollFloat_86A6A0(parent, 0x619, v619);
		if (v619 <= v618 && node)
			node->TriggerGlobalScript(0x58c, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x61B820: weapon throw
	//  resolution. Slot23 = params[0x60] params[8]
	//  word; slot15 clear or slot23 clear -> slot17
	//  = slot16, Decrease. Slot22 modes 12/13:
	//  marker 0xD on params[0x20] node, copy slots
	//  1..3 into its params[0x44..4C], Helper_
	//  616B10, send -45 {3} to params[0x58] node.
	//  Else poll prop 0 on params[0x5C] node (0 or
	//  repoll 0x13): capture world positions,
	//  normalized direction into slots 27..29,
	//  slot20 = poll 0x1138 on params[0x20] parent
	//  node * 4.0, polls 0x698/0x7EB, prop-0/1
	//  gated AddScriptProperty(0x4C) on the parent,
	//  Trigger 0xD7 {slot20, parent, pollBcd,
	//  poll698, poll7eb, 0...} and Trigger 0x4F1
	//  {slot23, slots24..26, slots27..29, -dir}
	//  on params[0x5C] node / parent; second hand
	//  likewise when params[0x2C] set. Tail:
	//  Trigger 0x48D on params[0x50] node; no saved
	//  -> Trigger 0x497 on Cache264 params[0x10]
	//  node; no saved -> marker 0x48 on Cache254
	//  params[0x2C] node, its params[0x140] = 0,
	//  marker 0x12, params[0x54] = 0,
	//  StoreMethodInformation(Handler_610E60, -1,
	//  null, node, null); Decrease.
	static void State_61B820(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		Node* const node58 = ParamNode(node, 0x58);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		thread->CurrentLocalSlot(23) = (int)ParamWord(ParamNode(node, 0x60), 8);
		if (thread->CurrentLocalSlot(15) == 0 || thread->CurrentLocalSlot(23) == 0)
		{
			thread->CurrentLocalSlot(17) = thread->CurrentLocalSlot(16);
			thread->DecreaseStateMessageCount();
			return;
		}
		if (thread->CurrentLocalSlot(22) == 12 || thread->CurrentLocalSlot(22) == 13)
		{
			if (node20)
				node20->_86B4B0(0xd);
			SetParamWord(node20, 0x44, (uint32_t)thread->CurrentLocalSlot(1));
			SetParamFloat(node20, 0x48, slotF(2));
			SetParamFloat(node20, 0x4c, slotF(3));
			Helper_616B10(thread, 0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			{
				uint32_t buf3[1] = { 3 };
				SendScript_869E60(node58, -45, buf3);
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			Node* const node5c = ParamNode(node, 0x5c);
			uint32_t poll0w = 0;
			PollWord_869E80(node5c, 0, poll0w);
			bool takePath = (poll0w == 0);
			if (!takePath)
			{
				PollWord_869E80(node5c, 0, poll0w);
				takePath = (poll0w == 0x13);
			}
			if (takePath && node20)
			{
				Node* const node20Parent = ParentNode(node20);
				float poll1138 = 0.0f;
				PollFloat_86A6A0(node20Parent, 0x1138, poll1138);
				slotF(20) = poll1138 * 4.0f;
				uint32_t poll698w = 0;
				PollWord_86A6A0(node5c, 0x698, poll698w);
				uint32_t poll7ebw = 0;
				PollWord_86A6A0((Node*)(uintptr_t)poll698w, 0x7eb, poll7ebw);
				Vector4f wp1;
				if (node20Parent)
					node20Parent->GetWorldPos(wp1);
				slotF(24) = wp1.x;
				slotF(25) = wp1.y;
				slotF(26) = wp1.z;
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				Vector4f wp2;
				if (node20)
					node20->GetWorldPos(wp2);
				float dx = wp2.x - slotF(24);
				float dy = wp2.y - slotF(25);
				float dz = wp2.z - slotF(26);
				const float len2 = dx * dx + dy * dy + dz * dz;
				if (len2 != 0.0f)
				{
					const float inv = 1.0f / sqrtf(len2);
					dx *= inv;
					dy *= inv;
					dz *= inv;
				}
				slotF(27) = dx;
				slotF(28) = dy;
				slotF(29) = dz;
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				{
					uint32_t poll0b = 0, poll1b = 0;
					PollWord_869E80(node, 0, poll0b);
					PollWord_869E80(node, 1, poll1b);
					if (poll0b == 0 && poll1b != 7)
					{
						uint32_t poll372 = 0;
						PollWord_86A6A0(node, 0x372, poll372);
						uint32_t one = 1;
						if (node20Parent)
							node20Parent->AddScriptProperty(0x4c, &one);
					}
				}
				{
					uint32_t pollBcd = 0;
					PollWord_86A6A0(parent, 0xbcd, pollBcd);
					uint32_t bufD7[11];
					bufD7[0] = (uint32_t)thread->CurrentLocalSlot(20);
					bufD7[1] = (uint32_t)(uintptr_t)parent;
					bufD7[2] = pollBcd;
					bufD7[3] = poll698w;
					bufD7[4] = poll7ebw;
					bufD7[5] = 0;
					bufD7[6] = 0;
					bufD7[7] = 0;
					bufD7[8] = 0;
					bufD7[9] = 0;
					bufD7[10] = 0;
					if (node)
						node->_86B4B0(0xcf);
					if (node5c)
						node5c->TriggerGlobalScript(0xd7, bufD7);
				}
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				{
					uint32_t buf4f1[11];
					buf4f1[0] = (uint32_t)thread->CurrentLocalSlot(23);
					buf4f1[1] = (uint32_t)thread->CurrentLocalSlot(24);
					buf4f1[2] = (uint32_t)thread->CurrentLocalSlot(25);
					buf4f1[3] = (uint32_t)thread->CurrentLocalSlot(26);
					buf4f1[4] = (uint32_t)thread->CurrentLocalSlot(27);
					buf4f1[5] = (uint32_t)thread->CurrentLocalSlot(28);
					buf4f1[6] = (uint32_t)thread->CurrentLocalSlot(29);
					{
						float ndx = -slotF(27), ndy = -slotF(28), ndz = -slotF(29);
						std::memcpy(&buf4f1[4], &ndx, sizeof(ndx));
						std::memcpy(&buf4f1[5], &ndy, sizeof(ndy));
						std::memcpy(&buf4f1[6], &ndz, sizeof(ndz));
						std::memcpy(&buf4f1[7], &ndx, sizeof(ndx));
						std::memcpy(&buf4f1[8], &ndy, sizeof(ndy));
						std::memcpy(&buf4f1[9], &ndz, sizeof(ndz));
					}
					buf4f1[10] = 0;
					if (node20Parent)
						node20Parent->TriggerGlobalScript(0x4f1, buf4f1);
				}
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (ParamWord(node, 0x2c) != 0 && ParamWord(node24, 0x50) != 0)
				{
					Node* const node24Parent = ParentNode(node24);
					uint32_t poll0c = 0, poll1c = 0;
					PollWord_869E80(node, 0, poll0c);
					PollWord_869E80(node, 1, poll1c);
					if (poll0c == 0 && poll1c != 7)
					{
						uint32_t poll372 = 0;
						PollWord_86A6A0(node, 0x372, poll372);
						uint32_t one = 1;
						if (node24Parent)
							node24Parent->AddScriptProperty(0x4c, &one);
					}
					uint32_t pollBcd = 0;
					PollWord_86A6A0(parent, 0xbcd, pollBcd);
					uint32_t poll698w2 = 0, poll7ebw2 = 0;
					PollWord_86A6A0(node5c, 0x698, poll698w2);
					PollWord_86A6A0((Node*)(uintptr_t)poll698w2, 0x7eb, poll7ebw2);
					uint32_t bufD7[11];
					bufD7[0] = (uint32_t)thread->CurrentLocalSlot(20);
					bufD7[1] = (uint32_t)(uintptr_t)parent;
					bufD7[2] = pollBcd;
					bufD7[3] = poll698w2;
					bufD7[4] = poll7ebw2;
					bufD7[5] = 0;
					bufD7[6] = 0;
					bufD7[7] = 0;
					bufD7[8] = 0;
					bufD7[9] = 0;
					bufD7[10] = 0;
					if (node)
						node->_86B4B0(0xcf);
					if (node5c)
						node5c->TriggerGlobalScript(0xd7, bufD7);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					uint32_t buf4f1[11];
					buf4f1[0] = (uint32_t)thread->CurrentLocalSlot(23);
					buf4f1[1] = (uint32_t)thread->CurrentLocalSlot(24);
					buf4f1[2] = (uint32_t)thread->CurrentLocalSlot(25);
					buf4f1[3] = (uint32_t)thread->CurrentLocalSlot(26);
					buf4f1[4] = (uint32_t)thread->CurrentLocalSlot(27);
					buf4f1[5] = (uint32_t)thread->CurrentLocalSlot(28);
					buf4f1[6] = (uint32_t)thread->CurrentLocalSlot(29);
					{
						float ndx = -slotF(27), ndy = -slotF(28), ndz = -slotF(29);
						std::memcpy(&buf4f1[7], &ndx, sizeof(ndx));
						std::memcpy(&buf4f1[8], &ndy, sizeof(ndy));
						std::memcpy(&buf4f1[9], &ndz, sizeof(ndz));
					}
					buf4f1[10] = 0;
					if (node24Parent)
						node24Parent->TriggerGlobalScript(0x4f1, buf4f1);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
		}
		{
			Node* const node50 = ParamNode(node, 0x50);
			if (node50)
				node50->TriggerGlobalScript(0x48d, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const cache264node = ParamNode(CacheScriptNode, 0x264);
			Node* const cacheTarget = ParamNode(cache264node, 0x10);
			if (cacheTarget)
				cacheTarget->TriggerGlobalScript(0x497, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const cache254node = ParamNode(CacheScriptNode, 0x254);
			Node* const cache2c = ParamNode(cache254node, 0x2c);
			if (cache2c)
				cache2c->_86B4B0(0x48);
			SetParamWord(cache2c, 0x140, 0);
		}
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x54, 0);
		thread->StoreMethodInformation(&Handler_610E60, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x501050 suspend-mark (GOG body at the
	//  former SecuROM thunk site; verified against TOD-GOG.exe):
	//  ecx = script thread; calls IsThreadExists @0x48CC50; sets
	//  bit 27 (0x8000000, MarkedForSuspend) in the thread flag
	//  word at +0x34 when the thread exists, else bit 26
	//  (0x4000000, Suspended). Precedent: HUD_combo_root.h.
	static void VmCall_501050(ScriptThread* thread)
	{
		if (!thread)
			return;
		uint32_t* const flagWord = reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thread) + 0x34);
		*flagWord |= ScriptThread::IsThreadExists(thread) ? 0x8000000u : 0x4000000u;
	}

	//  Purpose: handler native @0x610900 (thread
	//  handler, 2 stack words, states 0..0x13):
	//  weapon draw timer. State 0 adjusts 2,
	//  slot0 = 1 (params[0x20] set -> 0 unless its
	//  params[0x14] == 0xE; slot0 clear ->
	//  TriggerGlobalScript 0x587 on params[0x68]
	//  node, gate 1). Gate 1 fall-through: marker
	//  0x20 on params[0x5C] node, its params
	//  [0xD0] = 0, send -51 (null) to it. Gate 2:
	//  params[0x5C] params[0xD0] clear -> slot0
	//  clear: Trigger 0x589 on params[0x68] node
	//  gate 0xD -> pop; set: marker 6 on params
	//  [0x5C] node, poll prop 0x13 on its list
	//  element 2. Equal 8 + slot0 clear ->
	//  Trigger 0x589, gate 3, slot0 = 1. Marker
	//  0x20, params[0x8C] = 1, rand roll (@484FA0):
	//  >= 0.4 poll 0x23 on parent + Trigger 0x17C
	//  {3, 2.0f, 0} on node gate 5; else {0, 2.0f,
	//  0} gate 4. Params[0x60] chain present +
	//  VmCall_501050 wake + Suspended bit -> state
	//  6 return. Gate 6: slot1 = params[0x5C]
	//  params[0xA8], marker 0x1A, params[0xA8] = 0,
	//  send -52 (null) to params[0x5C] node. Gate
	//  7: state 8, sleep 0.5. States 8/9 gate 9:
	//  slot0 set -> state 0xB sleep 0.2f; else
	//  Trigger 0x589 on params[0x68] node. State
	//  10 gate 10 (slot0 set -> sleep tail).
	//  States 0xB/0xC gate 0xC: params[0x60] chain
	//  flag-word clear (bits 26-27) -> pop.
	//  State 0xD gate 0xD -> pop. States 0x11..0x13
	//  fall into pop tail. Pop: stack -= 2, pop.
	static void Handler_610900(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x13)
		{
			popTail();
			return;
		}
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
		Node* const parent = ParentNode(node);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node5c = ParamNode(node, 0x5c);
		Node* const node68 = ParamNode(node, 0x68);
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto CommonTail610900;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			thread->CurrentLocalSlot(0) = 1;
			goto RandSeg;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto ChainCheck;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto ChainCheck;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Body;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			thread->SetCurrentStackState(8);
			thread->SetSleepTime(0.5f, false);
			return;
		}
		if (state == 8 || state == 9)
		{
			if (!gate(9))
				return;
			if (thread->CurrentLocalSlot(0) != 0)
				goto SleepTailB;
			if (node68)
				node68->TriggerGlobalScript(0x589, nullptr);
			goto Gate10Seg;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto SleepTailB;
		}
		if (state == 11 || state == 12)
		{
			if (!gate(0xc))
				return;
			goto ChainClearSeg;
		}
		if (state == 13)
		{
			if (!gate(0xd))
				return;
			popTail();
			return;
		}
		if (state == 14 || state == 15 || state == 16 || state == 17 || state == 18 || state == 19)
		{
			popTail();
			return;
		}
		//  state 0
		thread->AdjustStackSize(2);
		thread->CurrentLocalSlot(0) = 1;
		if (node20)
		{
			thread->CurrentLocalSlot(0) = 0;
			if ((int32_t)ParamWord(node20, 0x14) == 0xe)
				thread->CurrentLocalSlot(0) = 1;
			else if (thread->CurrentLocalSlot(0) == 0)
			{
				if (node68)
					node68->TriggerGlobalScript(0x587, nullptr);
				if (!gate(1))
					return;
			}
		}
	CommonTail610900:
		if (node5c)
			node5c->_86B4B0(0x20);
		SetParamWord(node5c, 0xd0, 0);
		SendScript_869E60(node5c, -51, nullptr);
		if (!gate(2))
			return;
	Case2Body:
		if (ParamWord(node5c, 0xd0) == 0)
		{
			if (thread->CurrentLocalSlot(0) == 0)
			{
				if (node68)
					node68->TriggerGlobalScript(0x589, nullptr);
				if (!gate(0xd))
					return;
			}
			popTail();
			return;
		}
		if (node5c)
			node5c->_86B4B0(6);
		{
			const uint32_t list28 = ParamWord(node5c, 0x28);
			Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, list28, 2);
			uint32_t poll13 = 0;
			PollWord_869E80(elemNode, 0x13, poll13);
			if (poll13 == 8 && thread->CurrentLocalSlot(0) == 0)
			{
				if (node68)
					node68->TriggerGlobalScript(0x589, nullptr);
				if (!gate(3))
					return;
				thread->CurrentLocalSlot(0) = 1;
			}
		}
	RandSeg:
		if (node5c)
			node5c->_86B4B0(0x20);
		SetParamWord(node, 0x8c, 1);
		{
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			if (randF >= 0.4f)
			{
				uint32_t poll23 = 0;
				PollWord_869E80(parent, 0x23, poll23);
				uint32_t buf17c[3] = { 3, 0x40000000, 0 };
				if (node)
					node->TriggerGlobalScript(0x17c, buf17c);
				if (!gate(5))
					return;
			}
			else
			{
				uint32_t poll23 = 0;
				PollWord_869E80(parent, 0x23, poll23);
				uint32_t buf17c[3] = { 0, 0x40000000, 0 };
				if (node)
					node->TriggerGlobalScript(0x17c, buf17c);
				if (!gate(4))
					return;
			}
		}
	ChainCheck:
		{
			Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
			Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
			if (inner20)
			{
				Node* const inner4 = *(Node**)((char*)inner20 + 4);
				if (inner4)
				{
					VmCall_501050(thread);
					if (((*reinterpret_cast<const uint32_t*>((const char*)thread + 0x34) >> 26) & 1) != 0)
					{
						thread->SetCurrentStackState(6);
						return;
					}
				}
			}
		}
	Case6Body:
		thread->CurrentLocalSlot(1) = (int)ParamWord(node5c, 0xa8);
		if (node5c)
			node5c->_86B4B0(0x1a);
		SetParamWord(node5c, 0xa8, 0);
		SendScript_869E60(node5c, -52, nullptr);
		if (!gate(7))
			return;
		thread->SetCurrentStackState(8);
		thread->SetSleepTime(0.5f, false);
		return;
	Gate10Seg:
		if (!gate(10))
			return;
	SleepTailB:
		thread->SetCurrentStackState(0xb);
		thread->SetSleepTime(0.2f, false);
		return;
	ChainClearSeg:
		{
			Node* const inner = (Node*)(uintptr_t)ParamWord(node, 0x60);
			Node* const inner20 = inner ? *(Node**)((char*)inner + 0x20) : nullptr;
			if (inner20)
			{
				Node* const inner4 = *(Node**)((char*)inner20 + 4);
				if (inner4)
					*(uint32_t*)((char*)inner4 + 0x34) &= 0xf3ffffffu;
			}
		}
		popTail();
	}

	//  Purpose: handler native @0x619980 (thread
	//  handler, 5 stack words, states 0..0x18):
	//  weapon switch timer. State 0 adjusts 5,
	//  slot0 = params[0x20] params[0x14] == 0xE ? 1
	//  (0 when params[0x20] set), params[0x44] =
	//  rand-lerp of params[0x20] params[0xFC..100]
	//  (or 10000.0), marker 0xE on node, gate 1,
	//  marker 0x20, params[0x8C] = 0, state 2,
	//  PushToCallStack(Handler_610900, 0, node,
	//  GSA[393]). States 2/3 gate 3: slot0 set ->
	//  rand roll (@484FA0): >= 0.1 and (poll 0xA7A
	//  on params[0x68] node != 0x15 or params
	//  [0x8C] set) -> LAB timer arm; else Helper_
	//  616B10 then case 0x12 segment (state 0x13,
	//  sleep 0.2f). Slot0 clear -> Helper_616B10
	//  then case 4. Case 4: rand roll into slot1;
	//  >= 0.5: roll < 0.5 -> poll 0x23 on parent +
	//  Trigger 0x17C {7,1,0} on node, gate 6;
	//  else poll 0x23 + Trigger 0x17C {0,1,0},
	//  gate 5. Arm slot2 = GetSceneTime() +
	//  params[0x44]*-1000; LAB timer: elapsed ->
	//  StoreMethodInformation(self, -1,
	//  Handler_61A230, node, GSA[393]) when the
	//  params[0x58] chain / mode 0x23 / Common
	//  params[0x90]==1 gate passes, gate 7, state
	//  8 frame-wait. Else -12 sends (gate 10),
	//  slot3 = rand lerp 0x104..108, gate 0xB,
	//  slot1 <= 0.3 -> poll 0x23 + Trigger 0x17C
	//  {7,2,0} gate 0xC. Right-hand mode 0x12/0x13/
	//  0xB or empty -> state 0x10 frame-wait;
	//  else arm slot4, LAB: elapsed -> (params
	//  [0x58] params[0x18] clear ->
	//  StoreMethodInformation(self) gate 0xD)
	//  state 0xE frame-wait. States 8/9 gate 9 ->
	//  LAB timer; 0xE/0xF gate 0xF -> LAB;
	//  0x10/0x11 gate 0x11 -> break tail (slot0
	//  recompute SetSleepTime states 0x13/0x16
	//  0.2/0.1f); 0x12 gate 0x12 -> state 0x13
	//  sleep 0.2f; 0x13/0x14 sends + gate 0x15 ->
	//  state 0x16 sleep 0.1f; 0x16/0x17 gate 0x17
	//  poll 0x372 on parent + Trigger 0x58B on
	//  poll node; 0x18 gate 0x18 -> break tail.
	//  Pop tail: stack -= 5, pop.
	static void Handler_619980(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x18)
		{
			popTail();
			return;
		}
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
		Node* const parent = ParentNode(node);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node24 = ParamNode(node, 0x24);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto ArmSlot2;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto ArmSlot2;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			frameWaitTail(8);
			return;
		}
		if (state == 8 || state == 9)
		{
			if (!gate(9))
				return;
			goto LabTimer;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto AfterSends;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto Case11Body;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto ArmSlot4Check;
		}
		if (state == 13)
		{
			if (!gate(0xd))
				return;
			frameWaitTail(0xe);
			return;
		}
		if (state == 14 || state == 15)
		{
			if (!gate(0xf))
				return;
			goto LabEa7;
		}
		if (state == 16 || state == 17)
		{
			if (!gate(0x11))
				return;
			goto BreakTail619980;
		}
		if (state == 18)
		{
			if (!gate(0x12))
				return;
			thread->SetCurrentStackState(0x13);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		if (state == 19 || state == 20)
		{
			if (!gate(0x14))
				return;
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				bool sendSecond = false;
				if (ParamWord(node, 0x28) == 0 || ParamWord(node, 0x20) == 0)
					sendSecond = true;
				else
				{
					SendScript_869E60(node20, -12, nullptr);
					sendSecond = !thread->HasSavedCallStack();
				}
				if (sendSecond && ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
					SendScript_869E60(node24, -12, nullptr);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			goto Case15Seg;
		}
		if (state == 21)
		{
			if (!gate(0x15))
				return;
			goto Sleep02Seg;
		}
		if (state == 22 || state == 23)
		{
			if (!gate(0x17))
				return;
			goto Case22Body;
		}
		if (state == 24)
		{
			if (!gate(0x18))
				return;
			goto BreakTail619980;
		}
		if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			if (thread->CurrentLocalSlot(0) != 0)
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				bool gotoTimer = false;
				if (randF >= 0.1f)
				{
					uint32_t pollA7a = 0;
					PollWord_86A6A0(ParamNode(node, 0x68), 0xa7a, pollA7a);
					gotoTimer = (pollA7a != 0x15 || ParamWord(node, 0x8c) != 0);
				}
				if (gotoTimer)
				{
					slotF(1) = randF;
					goto LabTimerArm2;
				}
				Helper_616B10(thread, 0);
				goto Case12Seg;
			}
			Helper_616B10(thread, 0);
			goto Case4Seg;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto CommonTail;
		}
		//  state 0
		thread->AdjustStackSize(5);
		goto State0Body;
	Case12Seg:
		if (!thread->HasSavedCallStack())
		{
			thread->SetCurrentStackState(0x13);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		thread->SetCurrentStackState(0x13);
		thread->SetSleepTime(0.2f, false);
		return;
	Case4Seg:
		if (!gate(4))
			return;
	Case4Body:
		{
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			slotF(1) = randF;
			if (randF >= 0.3f)
			{
				if (randF < 0.5f)
				{
					uint32_t poll23 = 0;
					PollWord_869E80(parent, 0x23, poll23);
					uint32_t buf17c[3] = { 7, 0x3f800000, 0 };
					if (node)
						node->TriggerGlobalScript(0x17c, buf17c);
					if (!gate(6))
						return;
				}
			}
			else
			{
				uint32_t poll23 = 0;
				PollWord_869E80(parent, 0x23, poll23);
				uint32_t buf17c[3] = { 0, 0x3f800000, 0 };
				if (node)
					node->TriggerGlobalScript(0x17c, buf17c);
				if (!gate(5))
					return;
			}
		}
	ArmSlot2:
		thread->CurrentLocalSlot(2) = thread->GetSceneTime() - (int)(ParamFloat(node, 0x44) * -1000.0f);
	LabTimerArm2:
		goto LabTimer;
	State0Body:
		thread->CurrentLocalSlot(0) = 1;
		if (node20 && (int32_t)ParamWord(node20, 0x14) == 0xe)
			thread->CurrentLocalSlot(0) = 1;
		else if (node20)
			thread->CurrentLocalSlot(0) = 0;
		{
			float lerpF = 10000.0f;
			if (node20 && ParamWord(node20, 0x74) != 0)
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				lerpF = (ParamFloat(node20, 0x100) - ParamFloat(node20, 0xfc)) * randF + ParamFloat(node20, 0xfc);
			}
			if (node)
				node->_86B4B0(0xe);
			SetParamFloat(node, 0x44, lerpF);
		}
		if (!gate(1))
			return;
	CommonTail:
		if (node)
			node->_86B4B0(0x20);
		SetParamWord(node, 0x8c, 0);
		thread->SetCurrentStackState(2);
		thread->PushToCallStack(&Handler_610900, 0, node, (Scriptbaked*)GlobalScriptsArray[393]);
		return;
	Case15Seg:
		(void)0;
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x15);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	Sleep02Seg:
		thread->SetCurrentStackState(0x16);
		thread->SetSleepTime(0.1f, false);
		return;
	Case22Body:
		{
			float poll372 = 0.0f;
			PollFloat_86A6A0(parent, 0x372, poll372);
			Node* const pollNode = (Node*)(uintptr_t)(uint32_t)poll372;
			if (pollNode)
				pollNode->TriggerGlobalScript(0x58b, nullptr);
		}
		if (!gate(0x18))
			return;
	BreakTail619980:
		thread->CurrentLocalSlot(0) = 1;
		if (node20 && (int32_t)ParamWord(node20, 0x14) == 0xe)
			thread->CurrentLocalSlot(0) = 1;
		else if (node20)
			thread->CurrentLocalSlot(0) = 0;
		{
			float lerpF = 10000.0f;
			if (node20 && ParamWord(node20, 0x74) != 0)
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				lerpF = (ParamFloat(node20, 0x100) - ParamFloat(node20, 0xfc)) * randF + ParamFloat(node20, 0xfc);
			}
			if (node)
				node->_86B4B0(0xe);
			SetParamFloat(node, 0x44, lerpF);
		}
		if (!gate(1))
			return;
		goto CommonTail;
	LabTimer:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(2))
		{
			Node* const node58p = ParamNode(node, 0x58);
			const bool installGate = (ParamWord(node58p, 0x18) == 0 || ParamWord(node58p, 0x7c) == 0
				|| (int32_t)ParamWord(ParamNode(node, 0x5c), 0x6c) == 0x23
				|| ParamWord(CommonScriptNode, 0x90) == 1);
			if (installGate)
			{
				thread->StoreMethodInformation(&Handler_619980, -1, &Handler_61A230, node, (Scriptbaked*)GlobalScriptsArray[393]);
				if (!gate(7))
					return;
			}
			frameWaitTail(8);
			return;
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			bool sendSecond = false;
			if (ParamWord(node, 0x28) == 0 || ParamWord(node, 0x20) == 0)
				sendSecond = true;
			else
			{
				SendScript_869E60(node20, -12, nullptr);
				sendSecond = !thread->HasSavedCallStack();
			}
			if (sendSecond && ParamWord(node, 0x2c) != 0 && ParamNode(node, 0x24))
				SendScript_869E60(node24, -12, nullptr);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!sendSecond)
			{
				if (!gate(10))
					return;
			}
		}
	AfterSends:
		{
			float lerpF = 0.0f;
			if (node20 && ParamWord(node20, 0x74) != 0)
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				lerpF = (ParamFloat(node20, 0x108) - ParamFloat(node20, 0x104)) * randF + ParamFloat(node20, 0x104);
			}
			thread->CurrentLocalSlot(3) = (int)lerpF;
		}
		if (!gate(0xb))
			return;
	Case11Body:
		if (slotF(1) <= 0.3f && slotF(1) != 0.3f)
		{
			uint32_t poll23 = 0;
			PollWord_869E80(parent, 0x23, poll23);
			uint32_t buf17c[3] = { 7, 0x40000000, 0 };
			if (node)
				node->TriggerGlobalScript(0x17c, buf17c);
			if (!gate(0xc))
				return;
		}
	ArmSlot4Check:
		if (ParamWord(node, 0x20) == 0 || (int32_t)ParamWord(node20, 0x14) == 0x12
			|| (int32_t)ParamWord(node20, 0x14) == 0x13 || (int32_t)ParamWord(node20, 0x14) == 0xb)
		{
			frameWaitTail(0x10);
			return;
		}
		thread->CurrentLocalSlot(4) = thread->GetSceneTime() - (int)(slotF(3) * -1000.0f);
	LabEa7:
		if ((uint32_t)thread->CurrentLocalSlot(4) <= (uint32_t)thread->GetSceneTime())
		{
			frameWaitTail(0x10);
			return;
		}
		if (ParamWord(ParamNode(node, 0x58), 0x18) == 0)
		{
			thread->StoreMethodInformation(&Handler_619980, -1, &Handler_61A230, node, (Scriptbaked*)GlobalScriptsArray[393]);
			if (!gate(0xd))
				return;
		}
		frameWaitTail(0xe);
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_weapon_ctrl", "Node", false, true);
		
		inst->AddMember(0x14fa, (char*)"false", 0);
		inst->AddMember(0x1157, nullptr, 0);
		inst->AddMember(0x875, nullptr, 0);
		inst->AddMember(0x14fb, nullptr, 0);
		inst->AddMember(0x14fc, nullptr, 0);
		inst->AddMember(0x6bf, nullptr, 0);
		inst->AddMember(0xae9, nullptr, 0);
		inst->AddMember(0x877, nullptr, 0);
		inst->AddMember(0x1158, nullptr, 0);
		inst->AddMember(0x14fd, nullptr, 0);
		inst->AddMember(0x14fe, nullptr, 0);
		inst->AddMember(0x14ff, nullptr, 0);
		inst->AddMember(0xaec, nullptr, 0);
		inst->AddMember(0x1155, nullptr, 0);
		inst->AddMember(0x1500, nullptr, 0);
		inst->AddMember(0x1501, nullptr, 0);
		inst->AddMember(0x1502, nullptr, 0);
		inst->AddMember(0x1503, nullptr, 0);
		inst->AddMember(0x1504, nullptr, 0);
		inst->AddMember(0x1505, nullptr, 0);
		inst->AddMember(0x1506, nullptr, 0);
		inst->AddMember(0x1507, nullptr, 0);
		inst->AddMember(0x1508, nullptr, 0);
		inst->AddMember(0x1509, nullptr, 0);
		inst->AddMember(0x115d, nullptr, 0);
		inst->AddMember(0x150a, nullptr, 0);
		inst->AddMember(0x10f3, nullptr, 0);
		inst->AddMember(0x150b, nullptr, 0);
		inst->AddMember(0x150c, nullptr, 0);
		inst->AddMember(0x150d, nullptr, 0);
		inst->AddMember(0x150e, nullptr, 0);
		inst->AddMember(0x150f, nullptr, 0);
		inst->AddMember(0x1510, nullptr, 0);
		inst->AddMember(0x1511, nullptr, 0);
		inst->AddMember(0x1512, (char*)"false", 0);
		inst->AddMember(0x1513, nullptr, 0);
		
		//  Native ctor 0x61cf40: field_60 0x610020, 67 methods, 55 locals (claim verified).
		inst->SetField60(&Handler_610020);
		inst->AddMethod(0x93, &Handler_611900, &State_611B90);
		inst->AddMethod(0x93, &Handler_616450, &State_611C20);
		inst->AddMethod(0x93, &Handler_611C90, &State_611DB0);
		inst->AddMethod(0x93, &Handler_61CB70, &State_61CE10);
		inst->AddMethod(0x93, &Handler_61A6F0, &State_610DE0);
		inst->AddMethod(0x11e, &Handler_610200, &State_61C990);
		inst->AddMethod(0x11e, &Handler_6191A0, &State_619320);
		inst->AddMethod(0x11f, &Handler_6191A0, &State_619350);
		inst->AddMethod(0x13b, &Handler_610020, &State_6161D0);
		inst->AddMethod(0x13c, &Handler_610020, &State_610090);
		inst->AddMethod(0x1d7, &Handler_610020, &State_610190);
		inst->AddMethod(0x229, &Handler_61A6F0, &State_61B680);
		inst->AddMethod(0x229, &Handler_610830, &State_6195E0);
		inst->AddMethod(0x22a, &Handler_6191A0, &State_6193C0);
		inst->AddMethod(0x22b, &Handler_610020, &State_616250);
		inst->AddMethod(0x22c, &Handler_610020, &State_619160);
		inst->AddMethod(0x22d, &Handler_611900, &State_6163F0);
		inst->AddMethod(0x22d, &Handler_610830, &State_6163A0);
		inst->AddMethod(0x2be, &Handler_610020, &State_61C8B0);
		inst->AddMethod(0x2f7, &Handler_61CB70, &State_61A3B0);
		inst->AddMethod(0x2f7, &Handler_61A6F0, &State_61B5D0);
		inst->AddMethod(0x2f7, &Handler_610830, &State_6194E0);
		inst->AddMethod(0x332, &Handler_6191A0, &State_619380);
		inst->AddMethod(0x408, &Handler_610830, &State_6197D0);
		inst->AddMethod(0x411, &Handler_6191A0, &State_619440);
		inst->AddMethod(0x411, &Handler_610830, &State_6196E0);
		inst->AddMethod(0x412, &Handler_610830, &State_619770);
		inst->AddMethod(0x416, &Handler_61CB70, &State_61CD90);
		inst->AddMethod(0x416, &Handler_610830, &State_61C9C0);
		inst->AddMethod(0x417, &Handler_61CB70, &State_61A410);
		inst->AddMethod(0x417, &Handler_610830, &State_619520);
		inst->AddMethod(0x418, &Handler_61CB70, &State_61A4E0);
		inst->AddMethod(0x418, &Handler_610830, &State_619560);
		inst->AddMethod(0x419, &Handler_610830, &State_6162B0);
		inst->AddMethod(0x41a, &Handler_610E60, &State_611880);
		inst->AddMethod(0x424, &Handler_61CB70, &State_61A670);
		inst->AddMethod(0x424, &Handler_61A6F0, &State_61B610);
		inst->AddMethod(0x424, &Handler_610830, &State_6195A0);
		inst->AddMethod(0x4e2, &Handler_6167D0, &State_61C7E0);
		inst->AddMethod(0x4ef, &Handler_611900, &State_61C350);
		inst->AddMethod(0x585, &Handler_611900, &State_611B60);
		inst->AddMethod(0x585, &Handler_616450, &State_611C00);
		inst->AddMethod(0x585, &Handler_6167D0, &State_611E20);
		inst->AddMethod(0x585, &Handler_610250, &State_6102A0);
		inst->AddMethod(0x58c, &Handler_61A6F0, &State_61B550);
		inst->AddMethod(0x591, &Handler_616450, &State_61C540);
		inst->AddMethod(0x592, &Handler_6191A0, &State_610800);
		inst->AddMethod(0x593, &Handler_610E60, &State_61B820);
		inst->AddMethod(0x593, &Handler_611900, &State_61C500);
		inst->AddMethod(0x593, &Handler_616450, &State_61C720);
		inst->AddMethod(0x593, &Handler_611C90, &State_61C770);
		inst->AddMethod(0x593, &Handler_610830, &State_61CEF0);
		inst->AddMethod(0x594, &Handler_61CB70, &State_61A5B0);
		inst->AddMethod(0x594, &Handler_61A6F0, &State_61B710);
		inst->AddMethod(0x594, &Handler_610830, &State_619660);
		inst->AddMethod(0x595, &Handler_61CB70, &State_61A610);
		inst->AddMethod(0x595, &Handler_61A6F0, &State_61B750);
		inst->AddMethod(0x595, &Handler_610830, &State_6196A0);
		inst->AddMethod(0x596, &Handler_61A6F0, &State_61B790);
		inst->AddMethod(0x596, &Handler_610830, &State_6163C0);
		inst->AddMethod(0x597, &Handler_61A6F0, &State_61B7C0);
		inst->AddMethod(0x597, &Handler_610830, &State_619820);
		inst->AddMethod(0x598, &Handler_61A6F0, &State_61B7F0);
		inst->AddMethod(0x598, &Handler_610830, &State_619850);
		inst->AddMethod(0x599, &Handler_610830, &State_6108D0);
		inst->AddMethod(0x59a, &Handler_619980, &State_61CB40);
		inst->AddMethod(0x59b, &Handler_61A6F0, &State_61CEC0);
		inst->AddLocal(&Handler_610020, nullptr);  // type 0
		inst->AddLocal(&Handler_610200, nullptr);  // type 0
		inst->AddLocal(&Handler_6191A0, nullptr);  // type 0
		inst->AddLocal(&Handler_610830, nullptr);  // type None
		inst->AddLocal(&Handler_61CA10, nullptr);  // type 0
		inst->AddLocal(&Handler_619880, nullptr);  // type 0
		inst->AddLocal(&Handler_610900, nullptr);  // type None
		inst->AddLocal(&Handler_610900, nullptr);  // type None
		inst->AddLocal(&Handler_619980, nullptr);  // type None
		inst->AddLocal(&Handler_619980, nullptr);  // type None
		inst->AddLocal(&Handler_619980, nullptr);  // type None
		inst->AddLocal(&Handler_619980, nullptr);  // type None
		inst->AddLocal(&Handler_619980, nullptr);  // type None
		inst->AddLocal(&Handler_61A230, nullptr);  // type 0
		inst->AddLocal(&Handler_61CB70, nullptr);  // type 0
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_61A6F0, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_610E60, nullptr);  // type None
		inst->AddLocal(&Handler_611900, nullptr);  // type None
		inst->AddLocal(&Handler_611900, nullptr);  // type None
		inst->AddLocal(&Handler_616450, nullptr);  // type None
		inst->AddLocal(&Handler_616450, nullptr);  // type None
		inst->AddLocal(&Handler_616450, nullptr);  // type None
		inst->AddLocal(&Handler_616450, nullptr);  // type None
		inst->AddLocal(&Handler_616450, nullptr);  // type None
		inst->AddLocal(&Handler_611C90, nullptr);  // type None
		inst->AddLocal(&Handler_611C90, nullptr);  // type None
		inst->AddLocal(&Handler_6167D0, nullptr);  // type None
		inst->AddLocal(&Handler_610250, nullptr);  // type 0
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_weapon_ctrl::Create();
