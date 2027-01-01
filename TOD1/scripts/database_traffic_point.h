//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x656400, Handler_655480 @0x655480 (field_60; methods
//    0x13B/0x144/0x161/0x1E7), State_656400 @0x656400 (0x13B),
//    State_655690 @0x655690 (0x144), State_655560 @0x655560 (0x161),
//    State_6556D0 @0x6556D0 (0x1E7), and the shared traffic-section
//    builder Local_6556E0 @0x6556E0 (called by State_656400) with
//    its colour-classifier Helper_6550F0 @0x6550F0.
//
//  Traffic point data script (parent NodeSpatial): eleven members
//  (0x1389 null, 0x36E "0", 0x138A null, 0x138B..0x138D "2.500000",
//  0x138E/0x98C/0x6AF/0x7C4/0x98E null) and fourteen locals (two
//  s_traffic_section structs at word offsets 11 and 16 of the
//  18-word frame live in GlobalScriptsArray[152] @0xA3BA04, verified
//  in the ctor and in Handler_655480; the paired list type is
//  GlobalScriptsArray[159] @0xA3BA20). Method 0x13B builds the
//  traffic sections for this point (Local_6556E0) and stamps local 0
//  with 2 when the build reports failure; 0x161 pushes this node
//  into each listed element's property-7 list; 0x144 sends script
//  -17 to the Cache params+0x290 node in mode 4; 0x1E7 is a bare
//  decrease. Null guards are port-side (native dereferences directly).
class database_traffic_point : public Scriptbaked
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
	//  byteOffset (0 when the node has no parameters).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out), out zeroed first.
	static void PollWord_869E80(Node* node, const int propertyId, int& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyId, &out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: element word of a list handle through the checked ListType
	//  accessor (port lists use ListType::ListStorage, not the native header).
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || !type || type->TypeId != DataType::TYPE_LIST || index < 0)
			return 0;
		return static_cast<ListType*>(type)->ReadElementWord(listHandle, index);
	}

	//  Purpose: element count of a list handle through ListType op 5.
	static int ListCount(const uint32_t listHandle, DataType* type)
	{
		if (!listHandle || !type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		int count = 0;
		uint32_t handle = listHandle;
		int* args[] = { &count, (int*)&handle };
		type->PerformOperation(5, args);
		return count;
	}

	//  Purpose: modelled advance step of the native @0x629A10 pair
	//  helper (character_animation_ctrl Helper_629A10 copy): pair[0]
	//  = pair[1], or its next sibling when pair[1] is named
	//  "NodeCursor"; null input yields 0.
	static void Helper_629A10(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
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

	//  Purpose: node radius setter @0x5C1560 (character_root
	//  Helper_5C1560 copy): StoreProperty(10, &field+0x50, tNUMBER),
	//  field = value, refresh the quad tree when present.
	static void Helper_5C1560(Node* target, float value)
	{
		if (!target)
			return;
		float* field = reinterpret_cast<float*>(reinterpret_cast<char*>(target) + 0x50);
		target->StoreProperty(10, field, tNUMBER);
		*field = value;
		if (target->m_QuadTree)
			target->m_QuadTree->Refresh();
	}

	//  Purpose: s_traffic_section buffer allocation (native
	//  StructType::ReturnNew @0x87AE70 on GlobalScriptsArray[152]):
	//  eight words (dist, FromPoint, ToPoint, OneOverLength, Status,
	//  EndStatus, Type, Queue per ScriptDatabase.cpp) default-initialized,
	//  the heap pointer stored in the caller's slot word. The record is a
	//  native handle-in-slot value, so this goes through
	//  StructType::NewRecordHandle (StructType.h) rather than re-deriving
	//  the width from DataType::Size here.
	static void TrafficSectionReturnNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[152];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->NewRecordHandle(slot);
			return;
		}
		slot = (int)(uintptr_t)new uint32_t[8]();
	}

	//  Purpose: paired delete for TrafficSectionReturnNew (native
	//  StructType::Delete @0x87AE10 on GlobalScriptsArray[152] into
	//  the slot's buffer; the slot word is zeroed port-side).
	static void TrafficSectionDelete(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[152];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->DeleteRecordHandle(slot);
			return;
		}
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: tSTRING op-1 equality test used by Helper_6550F0 and
	//  the colour blocks of Local_6556E0: buf = {out, literal,
	//  polledWord}; true when PerformOperation(1) leaves out set.
	static bool StringEquals1(const uint32_t polledWord, const char* literal)
	{
		DataType* const stringType = tSTRING;
		if (!stringType)
			return false;
		int buf[3] = {0, (int)(uintptr_t)literal, (int)polledWord};
		stringType->PerformOperation(1, buf);
		return buf[0] != 0;
	}

	//  Purpose: tSTRING op-2 test used by Local_6556E0's mode-1
	//  cursor loop: buf = {out, params+0x04 word, polledWord}; true
	//  when PerformOperation(2) leaves out set.
	static bool StringTest2(const uint32_t polledWord, const uint32_t paramWord)
	{
		DataType* const stringType = tSTRING;
		if (!stringType)
			return false;
		int buf[3] = {0, (int)paramWord, (int)polledWord};
		stringType->PerformOperation(2, buf);
		return buf[0] != 0;
	}

	//  Purpose: colour-pair classifier @0x6550F0 (cdecl (thread,
	//  outSlot, buf); called by Local_6556E0 with a stack out slot
	//  it discards): buf[1]/buf[2] are the colour-source nodes.
	//  Polls property 1 on buf[1] (== 2 writes result 0 and returns),
	//  then walks the colour cascade on property 0 of both nodes
	//  (each poll followed by journal 0 on the polled node and a
	//  tSTRING op-1 equality against "Green"/"Blue"/"Red"/"Yellow"):
	//  result defaults to 0; buf[1]=Green -> buf[2] Yellow=1, Red=2;
	//  buf[1]=Blue -> buf[2] Red=1, Yellow=2; buf[1]=Red -> buf[2]
	//  Green=1, Blue=2; buf[1]=Yellow -> buf[2] Blue=1, Green=2.
	//  The result (0/1/2) is stored to buf[0] (the section Type).
	static void Helper_6550F0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		auto poll0 = [&](const uint32_t nodeWord, uint32_t& outWord) {
			Node* const n = (Node*)(uintptr_t)nodeWord;
			int polled = 0;
			PollWord_869E80(n, 0, polled);
			if (n)
				n->_86B4B0(0);
			outWord = (uint32_t)polled;
		};

		int result = 0;
		int prop1 = 0;
		PollWord_869E80((Node*)(uintptr_t)buf[1], 1, prop1);
		if (prop1 == 2)
		{
			buf[0] = 0;
			return;
		}

		uint32_t word = 0;
		poll0(buf[1], word);
		if (StringEquals1(word, "Green"))
		{
			poll0(buf[2], word);
			result = StringEquals1(word, "Yellow") ? 1 : 0;
			poll0(buf[2], word);
			if (StringEquals1(word, "Red"))
				result = 2;
		}

		poll0(buf[1], word);
		if (StringEquals1(word, "Blue"))
		{
			poll0(buf[2], word);
			if (StringEquals1(word, "Red"))
				result = 1;
			poll0(buf[2], word);
			if (StringEquals1(word, "Yellow"))
				result = 2;
		}

		poll0(buf[1], word);
		if (StringEquals1(word, "Red"))
		{
			poll0(buf[2], word);
			if (StringEquals1(word, "Green"))
				result = 1;
			poll0(buf[2], word);
			if (StringEquals1(word, "Blue"))
				result = 2;
		}

		poll0(buf[1], word);
		if (StringEquals1(word, "Yellow"))
		{
			poll0(buf[2], word);
			if (StringEquals1(word, "Blue"))
				result = 1;
			poll0(buf[2], word);
			if (StringEquals1(word, "Green"))
				result = 2;
		}

		buf[0] = (uint32_t)result;
	}

	//  Purpose: colour word writer shared by Local_6556E0's mode-1
	//  and mode-2 blocks (objdump @0x6559D7/@0x655BC2): compares
	//  params+0x04 (tSTRING op 1, journal 0 on the node before each
	//  compare) against "Green"/"Blue" (match -> params+0x2C = 0)
	//  then "Red"/"Yellow" (match -> params+0x2C = 1); no match
	//  leaves params+0x2C unchanged. Journal 10 on the node
	//  precedes each write.
	static void WriteColourWord(Node* node, uint32_t* params)
	{
		if (!node || !params)
			return;
		const uint32_t colour = params[0x04 / sizeof(uint32_t)];
		node->_86B4B0(0);
		if (StringEquals1(colour, "Green"))
		{
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = 0;
			return;
		}
		node->_86B4B0(0);
		if (StringEquals1(colour, "Blue"))
		{
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = 0;
			return;
		}
		node->_86B4B0(0);
		if (!StringEquals1(colour, "Red"))
		{
			node->_86B4B0(0);
			if (StringEquals1(colour, "Yellow"))
			{
				node->_86B4B0(10);
				params[0x2C / sizeof(uint32_t)] = 1;
			}
			return;
		}
		node->_86B4B0(10);
		params[0x2C / sizeof(uint32_t)] = 1;
	}

	//  Purpose: shared traffic-section builder @0x6556E0 (cdecl
	//  (thread, out[2]); called by State_656400 with
	//  CurrentScriptNode = this node; objdump + REA pseudocode):
	//  allocates an s_traffic_section buffer on GlobalScriptsArray
	//  [152], sets this node's bound radius to 4.0f, journals 6/8/7
	//  around op-3 passes over the params+0x1C/+0x24/+0x20 lists
	//  (GlobalScriptsArray[65] and [159]), and when mode
	//  params+0x08 is 1/2 and the parent lacks the "UseCustomCurve"
	//  property, promotes it to 3. Mode 1 walks the sibling chain
	//  from the parent under CommonScriptNode (Helper_629A10),
	//  firing script 0x53B on this node the first time when
	//  out[1] == 0, accepting cursors whose property 1 polls 2 or 4
	//  (and, when out[1] == 0, that HasPropertyId the Cache
	//  params+0xD4 word), pushing accepted cursors onto the
	//  params+0x1C list when their property-0 string op-2 test
	//  against params+0x04 passes, then writes the colour word.
	//  Other modes resolve params+0x0C under the grandparent
	//  (FindNode_Impl, journal 2), and when the scene word at +0x5C
	//  is 1 promote mode to 3 if a node was found; push {found or
	//  0 in mode 3, params+0x1C} op 9 (journal 6); mode 4 with
	//  out[1] == 0 sends script -17 to the Cache params+0x290 node;
	//  mode 2 writes the colour word. Finally every element of the
	//  params+0x1C list becomes a traffic section: dist =
	//  |this world pos - element world pos| scaled by the
	//  Cache params+0x290 select (params+0x10/+0x14/+0x18 by the
	//  Helper_6550F0 colour Type, or the Cache word itself for
	//  Type > 2), times 0.13, pushed op 9 onto the params+0x24
	//  list ([159]) with buf[3] = 1/length when the endpoints
	//  differ by more than 0.01 (else 1.0 and Type 0). Success
	//  writes *out = 1; a set saved callstack ref bails to the
	//  Delete tail with *out untouched; the buffer is always
	//  Deleted on the GlobalScriptsArray[152] slot.
	static void Local_6556E0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type152 = (DataType*)GlobalScriptsArray[152];
		DataType* const listTL = (DataType*)GlobalScriptsArray[159];

		int bufSlot = 0;
		TrafficSectionReturnNew(bufSlot);
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)bufSlot;
		auto bail = [&]() { TrafficSectionDelete(bufSlot); };
		if (!buf)
			return;

		Helper_5C1560(node, 4.0f);

		node->_86B4B0(6);
		{
			uint32_t tmp = params[0x1C / sizeof(uint32_t)];
			if (list65)
				list65->PerformOperation(3, &tmp);
		}
		node->_86B4B0(8);
		{
			uint32_t tmp = params[0x24 / sizeof(uint32_t)];
			if (listTL)
				listTL->PerformOperation(3, &tmp);
		}
		node->_86B4B0(7);
		{
			uint32_t tmp = params[0x20 / sizeof(uint32_t)];
			if (list65)
				list65->PerformOperation(3, &tmp);
		}

		if (params[0x08 / sizeof(uint32_t)] == 1 || params[0x08 / sizeof(uint32_t)] == 2)
		{
			int ga[2] = {0, (int)(uintptr_t)"UseCustomCurve"};
			if (Node* const parent = node->m_Parent)
				parent->HasProperty(ga);
			if (ga[0] == 0)
			{
				node->_86B4B0(1);
				params[0x08 / sizeof(uint32_t)] = 3;
			}
		}

		if (params[0x08 / sizeof(uint32_t)] == 1)
		{
			if (params[0x28 / sizeof(uint32_t)] == 0)
			{
				if (out)
					out[0] = 0;
				bail();
				return;
			}

			if (out && out[1] == 0)
			{
				int arg = (int)(uintptr_t)node;
				node->TriggerGlobalScript(0x53B, &arg);
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
			}

			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node->m_Parent};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			if (thread && thread->HasCallStackRef())
			{
				bail();
				return;
			}

			while (pair[0] != 0)
			{
				Node* const cursor = (Node*)(uintptr_t)pair[0];
				bool accepted = false;
				if (!out || out[1] == 0)
				{
					const uint32_t cacheD4 = ParamWord(CacheScriptNode, 0xD4);
					int ga[2] = {0, (int)cacheD4};
					if (cursor)
						cursor->HasPropertyId(ga);
					if (ga[0] == 0)
						goto advance;
					int poll = 0;
					PollWord_869E80(cursor, 1, poll);
					if (poll == 2)
						accepted = true;
					else
					{
						PollWord_869E80(cursor, 1, poll);
						accepted = (poll == 4);
					}
				}
				else
				{
					int poll = 0;
					PollWord_869E80(cursor, 1, poll);
					if (poll == 2)
						accepted = true;
					else
					{
						PollWord_869E80(cursor, 1, poll);
						accepted = (poll == 4);
					}
				}

				{
					int poll0 = 0;
					PollWord_869E80(cursor, 0, poll0);
					if (cursor)
						cursor->_86B4B0(0);
					node->_86B4B0(0);
					if (accepted && StringTest2((uint32_t)poll0, params[0x04 / sizeof(uint32_t)]))
					{
						node->_86B4B0(6);
						int pushBuf[2] = {(int)pair[0], (int)params[0x1C / sizeof(uint32_t)]};
						if (list65)
							list65->PerformOperation(9, pushBuf);
					}
				}

			advance:
				pair[1] = (uint32_t)(uintptr_t)(cursor ? cursor->m_NextSibling : nullptr);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_629A10(thread, pair);
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
			}

			WriteColourWord(node, params);
		}
		else
		{
			Node* const grandparent = node->m_Parent ? node->m_Parent->m_Parent : nullptr;

			node->_86B4B0(2);
			int findArgs[2] = {0, (int)params[0x0C / sizeof(uint32_t)]};
			if (grandparent)
				grandparent->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			if (thread && thread->HasCallStackRef())
			{
				bail();
				return;
			}

			Entity* const scene = node->GetScene();
			const int sceneWord = scene ? *(const int*)((const char*)scene + 0x5C) : 0;
			if (sceneWord == 1 && params[0x08 / sizeof(uint32_t)] != 3 && found != 0)
			{
				node->_86B4B0(1);
				params[0x08 / sizeof(uint32_t)] = 3;
			}

			node->_86B4B0(6);
			{
				int pushBuf[2] = {(params[0x08 / sizeof(uint32_t)] == 3) ? 0 : (int)found,
				                  (int)params[0x1C / sizeof(uint32_t)]};
				if (list65)
					list65->PerformOperation(9, pushBuf);
			}

			if (params[0x08 / sizeof(uint32_t)] == 4 && (!out || out[1] == 0))
			{
				int sendBuf = (int)(uintptr_t)node;
				SendScript869E60(ParamNode(CacheScriptNode, 0x290), -17, &sendBuf);
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
			}

			if (params[0x08 / sizeof(uint32_t)] == 2)
				WriteColourWord(node, params);
		}

		//  Traffic-section list build over the params+0x1C elements.
		node->_86B4B0(6);
		for (int index = 0; index < ListCount(params[0x1C / sizeof(uint32_t)], list65); ++index)
		{
			node->_86B4B0(6);
			const uint32_t elemWord = ListElemWord(params[0x1C / sizeof(uint32_t)], list65, index);
			if (elemWord == 0)
				continue;
			Node* const elem = (Node*)(uintptr_t)elemWord;

			buf[1] = (uint32_t)(uintptr_t)node;
			buf[2] = elemWord;

			Vector4f posA;
			node->GetWorldPos(posA);
			Vector4f posB;
			elem->GetWorldPos(posB);
			const float dx = posB.x - posA.x;
			const float dy = posB.y - posA.y;
			const float dz = posB.z - posA.z;
			const float len2 = dx * dx + dy * dy + dz * dz;

			if (len2 > 0.01f)
			{
				const float len = sqrtf(len2);
				const float invLen = 1.0f / len;
				buf[3] = *(const uint32_t*)&invLen;
				buf[4] = 0;
				{
					uint32_t tmp = params[0x1C / sizeof(uint32_t)];
					if (list65)
						list65->PerformOperation(3, &tmp);
				}
				Helper_6550F0(thread, buf);
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
			}
			else
			{
				const float one = 1.0f;
				buf[3] = *(const uint32_t*)&one;
				buf[4] = 0;
				{
					uint32_t tmp = params[0x1C / sizeof(uint32_t)];
					if (list65)
						list65->PerformOperation(3, &tmp);
				}
				buf[6] = 0;
			}

			float scale = 0.0f;
			{
				Node* const cache290 = ParamNode(CacheScriptNode, 0x290);
				scale = cache290 && cache290->m_Parameters
					? *(const float*)&cache290->m_Parameters[0x30 / sizeof(uint32_t)]
					: 0.0f;
			}
			if (buf[6] == 0)
				scale = *(const float*)&params[0x10 / sizeof(uint32_t)];
			else if (buf[6] == 1)
				scale = *(const float*)&params[0x14 / sizeof(uint32_t)];
			else if (buf[6] == 2)
				scale = *(const float*)&params[0x18 / sizeof(uint32_t)];

			Vector4f posC;
			node->GetWorldPos(posC);
			Vector4f posD;
			elem->GetWorldPos(posD);
			const float ex = posC.x - posD.x;
			const float ey = posC.y - posD.y;
			const float ez = posC.z - posD.z;
			const float dist = sqrtf(ex * ex + ey * ey + ez * ez) * scale;
			if (thread && thread->HasCallStackRef())
			{
				bail();
				return;
			}

			const float distScaled = dist * 0.13f;
			buf[0] = *(const uint32_t*)&distScaled;

			node->_86B4B0(8);
			{
				int pushBuf[2] = {(int)(uintptr_t)buf, (int)params[0x24 / sizeof(uint32_t)]};
				if (listTL)
					listTL->PerformOperation(9, pushBuf);
			}
		}

		if (out)
			out[0] = 1;
		bail();
	}

	//  Purpose: park handler @0x655480 (field_60; thread handler for
	//  all four methods): state 0 adjusts by 18 words, ReturnNews
	//  both s_traffic_section locals (word offsets 11 and 16) on
	//  GlobalScriptsArray[152], then parks; states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns); any other state releases.
	//  Release Deletes both section buffers, drops eighteen stack
	//  words (addw $0xFFEE at +0x34) and pops the callstack. Park
	//  epilogue: state = 1, Sleeping set / SleepRealTime cleared,
	//  scene time read, sleep until -1.
	static void Handler_655480(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;

		auto release = [&]()
		{
			TrafficSectionDelete(thread->StackSlotAt(localOffset + 11));
			TrafficSectionDelete(thread->StackSlotAt(localOffset + 16));
			for (int i = 0; i < 18; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(18);
			TrafficSectionReturnNew(thread->StackSlotAt(localOffset + 11));
			TrafficSectionReturnNew(thread->StackSlotAt(localOffset + 16));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x161 (@0x655560, objdump):
	//  sets user-type bit 0x400000 once (GetUserType @0x48F390 test
	//  bit 22, SetUserType @0x48F3A0), then walks the params+0x1C
	//  list: each element polls property 7 (journal 7 on the element)
	//  and this node is op-9-pushed onto the polled list word
	//  (journal 6 on this node between elements); finally journal 6,
	//  op-3 the params+0x1C list, clear local 3, Decrease tail.
	//  Locals: slot1 = element, slot2 = cursor, slot3 = end flag.
	static void State_655560(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		int& slot1 = thread->CurrentLocalSlot(1);
		int& slot2 = thread->CurrentLocalSlot(2);

		const int userType = node->GetUserType();
		if (((userType >> 22) & 1) == 0)
			node->SetUserType(node->GetUserType() + 0x400000);

		node->_86B4B0(6);
		slot2 = -1;
		slot2++;

		while (slot2 < ListCount(params[0x1C / sizeof(uint32_t)], list65))
		{
			const uint32_t elemWord = ListElemWord(params[0x1C / sizeof(uint32_t)], list65, slot2);
			slot1 = (int)elemWord;
			if (elemWord != 0)
			{
				Node* const elem = (Node*)(uintptr_t)elemWord;
				int polled = 0;
				PollWord_869E80(elem, 7, polled);
				elem->_86B4B0(7);
				int pushBuf[2] = {(int)(uintptr_t)node, polled};
				if (list65)
					list65->PerformOperation(9, pushBuf);
			}
			node->_86B4B0(6);
			slot2++;
		}

		node->_86B4B0(6);
		{
			uint32_t tmp = params[0x1C / sizeof(uint32_t)];
			if (list65)
				list65->PerformOperation(3, &tmp);
		}
		thread->CurrentLocalSlot(3) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x655690, objdump):
	//  when params+0x08 == 4, send script -17 (@0x869E60) to the
	//  Cache params+0x290 node with {this node}; Decrease tail.
	static void State_655690(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x08 / sizeof(uint32_t)] == 4)
		{
			int sendBuf = (int)(uintptr_t)node;
			SendScript869E60(ParamNode(CacheScriptNode, 0x290), -17, &sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x6556D0, objdump):
	//  bare DecreaseStateMessageCount tail jump.
	//  Verified faithful: native @0x6556d0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6556D0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x656400, objdump;
	//  native ctor VA reused as this state — the factory at
	//  0x656460 is separate): enables the aux quad tree on this
	//  node (@0x88C890), runs Local_6556E0(thread, out) under this
	//  node, stamps local 0 = 2 when out[0] comes back 0, then
	//  Decrease tail.
	static void State_656400(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->SetShouldUseAuxQuadTree(true);
		int out[2] = {0, 0};
		ScriptThread::CurrentScriptNode = node;
		Local_6556E0(thread, out);
		if (out[0] == 0)
			thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_traffic_point", "NodeSpatial", false, false);
		inst->AddMember(0x1389, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x138a, nullptr, 0);
		inst->AddMember(0x138b, (char*)"2.500000", 0);
		inst->AddMember(0x138c, (char*)"2.500000", 0);
		inst->AddMember(0x138d, (char*)"2.500000", 0);
		inst->AddMember(0x138e, nullptr, 0);
		inst->AddMember(0x98c, nullptr, 0);
		inst->AddMember(0x6af, nullptr, 0);
		inst->AddMember(0x7c4, nullptr, 0);
		inst->AddMember(0x98e, nullptr, 0);
		inst->SetField60(&Handler_655480);
		inst->AddMethod(0x13b, &Handler_655480, &State_656400);
		inst->AddMethod(0x144, &Handler_655480, &State_655690);
		inst->AddMethod(0x161, &Handler_655480, &State_655560);
		inst->AddMethod(0x1e7, &Handler_655480, &State_6556D0);
		inst->AddLocal(&Handler_655480, tINTEGER);
		inst->AddLocal(&Handler_655480, tEntity);
		inst->AddLocal(&Handler_655480, tINTEGER);
		inst->AddLocal(&Handler_655480, tINTEGER);
		inst->AddLocal(&Handler_655480, tINTEGER);
		inst->AddLocal(&Handler_655480, tNUMBER);
		inst->AddLocal(&Handler_655480, tVECTOR);
		inst->AddLocal(&Handler_655480, tEntity);
		inst->AddLocal(&Handler_655480, tEntity);
		inst->AddLocal(&Handler_655480, (DataType*)GlobalScriptsArray[152]);
		inst->AddLocal(&Handler_655480, tVECTOR);
		inst->AddLocal(&Handler_655480, tINTEGER);
		inst->AddLocal(&Handler_655480, (DataType*)GlobalScriptsArray[152]);
		inst->AddLocal(&Handler_655480, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

database_traffic_point::Create();
