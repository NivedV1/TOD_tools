//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6F5360, Handler_6F0190 @0x6F0190 (method 0x11E sleep),
//    Handler_6F0C80 @0x6F0C80 (field_60; methods 0x13A/0x13C/0x461),
//    Handler_6F3AD0 @0x6F3AD0 (methods 0x1ED/0x200/0x207/0x243/
//    0x244/0x488; 28-word frame), State_6F0D00 @0x6F0D00 (0x13C),
//    State_6F0F00 @0x6F0F00 (0x461), State_6F0F70 @0x6F0F70 (0x488),
//    State_6F0F90 @0x6F0F90 (0x244), State_6F1000 @0x6F1000 (0x243),
//    State_6F38E0 @0x6F38E0 (0x13A), State_6F3930 @0x6F3930 (0x1ED),
//    State_6F3950 @0x6F3950 (0x207), State_6F3990 @0x6F3990 (0x200),
//    State_6F5330 @0x6F5330 (0x11E), plus unregistered callees
//    Helper_6F01E0 @0x6F01E0, Helper_6F0260 @0x6F0260,
//    Helper_6F0B90 @0x6F0B90, Helper_6F1140 @0x6F1140,
//    Helper_6F12C0 @0x6F12C0, Helper_6F1440 @0x6F1440,
//    Helper_6F18B0 @0x6F18B0, Helper_6F1B40 @0x6F1B40,
//    Helper_6F1BE0 @0x6F1BE0, Helper_6F1CA0 @0x6F1CA0,
//    Helper_6F39C0 @0x6F39C0.
//
//  HUD radar: Helper_6F1CA0 builds the radar sprites and the
//  GlobalScriptsArray[65] blip-type lists (params+0x40/+0x44)
//  and pairs them with BlipPool/LocationPool children on the
//  GlobalScriptsArray[169] (@0xA3BB40) list at params+0x34.
//  Handler_6F3AD0 is the per-frame blip placer (distance/angle
//  from Common params+0x84 world pos). Install script is
//  GlobalScriptsArray[22] (@0xA3B7FC). Null guards are
//  port-side; native dereferences directly.
class HUD_radar : public Scriptbaked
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

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: read a float parameter word at a node's parameters
	//  byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}

	//  Purpose: store a float word at a node's parameters
	//  byteOffset.
	static void SetParamFloat(Node* node, int byteOffset, float value)
	{
		if (node && node->m_Parameters)
			*reinterpret_cast<float*>(&node->m_Parameters[byteOffset / sizeof(uint32_t)]) = value;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, (unsigned int)propertyId, (int*)&out);
	}

	//  Purpose: frame-wait tail (native @0x6F3BE9-style blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when scene-time
	//  synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: float sine polynomial (@0x465AA0; bird_aictrl
	//  Helper_465AA0 copy): sign/fold by pi, tiny-angle shortcut,
	//  else sign * r * poly(r^2).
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

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when CommonScriptNode params+0x88 is set or target null;
	//  else SetFlags(flags & 0xFFE).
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when target equals CurrentScriptNode params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: modelled advance step of native @0x629A10 pair
	//  helper (character_animation_ctrl Helper_629A10 copy):
	//  pair[0] = pair[1], or its next sibling when pair[1] is
	//  named "NodeCursor"; null input yields 0.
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

	//  Purpose: radar list169 (GlobalScriptsArray[169]
	//  @0xA3BB40) helpers: stride word at +0x24 scales raw
	//  elements; element struct words {node0, node1, id,
	//  type, data} at byte offsets 0/+4/+8/+0xC/+0x10.
	static uint32_t List169Stride()
	{
		if (!GlobalScriptsArray[169])
			return 0;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[169];
		return listObject[0x24 / sizeof(uint32_t)];
	}
	static int List169Count(uint32_t listWord)
	{
		const uint32_t stride = List169Stride();
		if (stride == 0 || listWord < 0x1000000)
			return 0;
		const uint32_t sizeBytes = *(const uint32_t*)((const char*)(uintptr_t)listWord + 8);
		return (int)(sizeBytes / stride);
	}
	static uint32_t* List169Element(uint32_t listWord, int index)
	{
		if (listWord < 0x1000000)
			return nullptr;
		const uint32_t stride = List169Stride();
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)((const char*)(uintptr_t)listWord + 4);
		if (!p1)
			return nullptr;
		const uint32_t* const base = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if (!base)
			return nullptr;
		return (uint32_t*)(uintptr_t)base[stride * (uint32_t)index];
	}
	static void List169Clear(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[169];
		if (!listType)
			return;
		int* pp[1] = { (int*)&listWord };
		listType->PerformOperation(3, pp);
	}
	static void List169Erase(int index, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[169];
		if (!listType)
			return;
		int* pp[2] = { &index, (int*)&listWord };
		listType->PerformOperation(4, pp);
	}
	static void List169PushStruct(uint32_t structPtr, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[169];
		if (!listType)
			return;
		uint32_t pair[2] = { structPtr, listWord };
		int* pp[2] = { (int*)(uintptr_t)pair[0], (int*)&pair[1] };
		listType->PerformOperation(9, pp);
	}
	static uint32_t ListPtrWord(Node* src, int index, int globalIndex)
	{
		if (!src || !GlobalScriptsArray[globalIndex])
			return 0;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[globalIndex];
		const uint32_t stride = listObject[0x24 / sizeof(uint32_t)];
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)((const char*)src + 4);
		if (!p1)
			return 0;
		const uint32_t* const base = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		return base ? base[stride * (uint32_t)index] : 0;
	}

	//  Purpose: s_genericres clone buffer for one list169
	//  element (GlobalScriptsArray[169] ReturnNew @0x87AE70 /
	//  Clone @0x87AD80 / Delete @0x87AE10 model, 6 words):
	//  NewRadarStruct allocates, CloneRadarStruct copies.
	static uint32_t* NewRadarStruct()
	{
		return new uint32_t[6]();
	}
	static void DeleteRadarStruct(uint32_t* buf)
	{
		delete[] buf;
	}
	static uint32_t* CloneRadarStruct(const uint32_t* src)
	{
		uint32_t* buf = NewRadarStruct();
		if (src)
		{
			for (int i = 0; i < 6; ++i)
				buf[i] = src[i];
		}
		return buf;
	}

	//  Purpose: sleep thread handler @0x6F0190 (thread handler
	//  for method 0x11E; objdump): state 0 sets state 1 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0); states 1/2 gate(2)
	//  (result 1 plain-returns, others release via
	//  PopFromCallstack); any other state releases.
	static void Handler_6F0190(ScriptThread* thread)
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
			break;
		default:
			break;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: park thread handler @0x6F0C80 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x461; objdump): state 0
	//  AdjustStackSize(1) then parks; states 1/2 gate(2) (-1
	//  releases dropping 1 stack word, 1 returns, otherwise
	//  parks); any other state releases the same way. Park:
	//  state 1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime read, sleep deadline -1.
	static void Handler_6F0C80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto releaseTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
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
					releaseTail();
					return;
				}
				if (result == 1)
					return;
			}
			break;
		default:
			releaseTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: radar-mode toggle helper @0x6F01E0 (called by
	//  State_6F0F70 as (thread, 0); objdump): params+0x60 == 0
	//  -> TriggerGlobalScript(0xD0, &params+0x2C word)
	//  (@0x86A340) on the current node, gated, journal 0x16,
	//  params+0x60 = 1; else TriggerGlobalScript(0xD0,
	//  &params+0x30 word), gated, journal 0x16, params+0x60 = 0.
	static void Helper_6F01E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		if (parameters[0x60 / sizeof(uint32_t)] == 0)
		{
			uint32_t word = parameters[0x2C / sizeof(uint32_t)];
			node->TriggerGlobalScript(0xD0, &word);
			if (thread && !thread->HasCallStackRef())
			{
				node->_86B4B0(0x16);
				parameters[0x60 / sizeof(uint32_t)] = 1;
			}
		}
		else
		{
			uint32_t word = parameters[0x30 / sizeof(uint32_t)];
			node->TriggerGlobalScript(0xD0, &word);
			if (thread && !thread->HasCallStackRef())
			{
				node->_86B4B0(0x16);
				parameters[0x60 / sizeof(uint32_t)] = 0;
			}
		}
	}

	//  Purpose: blip-size helper @0x6F0260 (called by
	//  Handler_6F3AD0 as (thread, pair); objdump): pair[1] is
	//  the blip type; type 3 sizes pair[0] to {16,16} and sets
	//  params+0x20/+0x24 = 8.0 (journals 6/7), other types size
	//  {24,24} and set both to 12.0 (@0x8F3AA0 SetSpriteSize).
	static void Helper_6F0260(ScriptThread*, const uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		uint32_t* const parameters = node->m_Parameters;
		Node* const blip = (Node*)(uintptr_t)pair[0];
		const bool small = pair[1] == 3;
		if (blip)
			((Sprite*)blip)->SetSpriteSize(Vector4f(small ? 16.0f : 24.0f, small ? 16.0f : 24.0f, 0.0f, 0.0f));
		node->_86B4B0(6);
		*reinterpret_cast<float*>(&parameters[0x20 / sizeof(uint32_t)]) = small ? 8.0f : 12.0f;
		node->_86B4B0(7);
		*reinterpret_cast<float*>(&parameters[0x24 / sizeof(uint32_t)]) = small ? 8.0f : 12.0f;
	}

	//  Purpose: blip-pool advance helper @0x6F0B90 (called by
	//  Helper_6F1CA0 as (thread, pair); objdump): pair[1] null
	//  -> pair[0] = 0. Else journals 0xC four times interleaved
	//  with writes into the params+0x38 struct (word0 =
	//  pair[1], word1 = 0, word2 = Common params+0x84 word,
	//  word3 = 0xB) and pair[0] = 1.
	static void Helper_6F0B90(ScriptThread* thread, uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!pair)
			return;
		if (pair[1] == 0)
		{
			pair[0] = 0;
			return;
		}
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(0xC);
		uint32_t* const target = (uint32_t*)(uintptr_t)parameters[0x38 / sizeof(uint32_t)];
		if (target)
			target[0] = pair[1];
		node->_86B4B0(0xC);
		if (target)
			target[1] = 0;
		node->_86B4B0(0xC);
		if (target)
			target[2] = ParamWord(CommonScriptNode, 0x84);
		node->_86B4B0(0xC);
		if (target)
			target[3] = 0xB;
		pair[0] = 1;
		(void)thread;
	}

	//  Purpose: clear-all helper @0x6F1140 (called by
	//  State_6F3930 as (thread, 0); objdump/REA): journals 0xB,
	//  walks list169 at params+0x34 (journal 0xB bundled):
	//  zeroes element+0x08, disables element words +0x00/+0x04
	//  via Helper_62E140 under Common (gated return), sets
	//  element+0x10 = -1; journals 0xD, zeroes params+0x3C,
	//  journals 0x17, clears the list169 list at params+0x64
	//  (op3).
	static void Helper_6F1140(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x34 / sizeof(uint32_t)];
		const int count = List169Count(listWord);

		node->_86B4B0(0xB);
		if (-1 < count - 1)
		{
			for (int i = 0; i <= count - 1; ++i)
			{
				uint32_t* const element = List169Element(listWord, i);
				node->_86B4B0(0xB);
				if (element)
					element[2] = 0;
				node->_86B4B0(0xB);
				{
					int slot = element ? (int)element[0] : 0;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0xB);
				{
					int slot = element ? (int)element[1] : 0;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0xB);
				if (element)
					element[4] = (uint32_t)-1;
				node->_86B4B0(0xB);
			}
		}
		node->_86B4B0(0xD);
		parameters[0x3C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x17);
		List169Clear(parameters[0x64 / sizeof(uint32_t)]);
	}

	//  Purpose: remove-by-id helper @0x6F12C0 (called by
	//  State_6F3990 as (thread, &idWord) and Handler_6F3AD0;
	//  objdump/REA): journals 0xB, finds the list169 element
	//  at params+0x34 whose +0x08 word equals *idWord (journal
	//  0xB per step, early return past the end); zeroes +0x08,
	//  disables element words +0x00 then +0x04 via
	//  Helper_62E140 under Common (gated, journals 0xB
	//  bundled), sets +0x10 = -1, journals 0xD, decrements
	//  params+0x3C.
	static void Helper_6F12C0(ScriptThread* thread, const uint32_t* idWord)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !idWord)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x34 / sizeof(uint32_t)];
		const int count = List169Count(listWord);

		node->_86B4B0(0xB);
		if (-1 < count - 1)
		{
			int index = 0;
			for (;;)
			{
				node->_86B4B0(0xB);
				uint32_t* const element = List169Element(listWord, index);
				if (element && element[2] == *idWord)
					break;
				++index;
				node->_86B4B0(0xB);
				if (count - 1 < index)
					return;
			}
			uint32_t* const element = List169Element(listWord, index);
			node->_86B4B0(0xB);
			if (element)
				element[2] = 0;
			node->_86B4B0(0xB);
			{
				int slot = element ? (int)element[0] : 0;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0xB);
				if (element)
					element[4] = (uint32_t)-1;
				node->_86B4B0(0xB);
				int slot = element ? (int)element[1] : 0;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0xD);
					parameters[0x3C / sizeof(uint32_t)] -= 1;
				}
			}
		}
	}

	//  Purpose: add-by-id helper @0x6F1440 (called by
	//  State_6F3950 as (thread, argsCopy) and Helper_6F18B0;
	//  objdump/REA): args = {id, type, data}. ReturnNews one
	//  element buffer; journals 0xB while scanning list169 at
	//  params+0x34 for id (found -> delete buffer, return).
	//  Free slot (word+0x08 == 0): stamps {id, type, data},
	//  journals 0xB/0xE, TriggerGlobalScript(0xD0,
	//  list65 element of params+0x40 at type) (@0x86A340) on
	//  element word0 (gated to tail), journal 0xB,
	//  CallPropertySetter(0x10E, 0.0f) (@0x86A6C0), journal
	//  0xB, stamps +0x10 = data, enables word0 via
	//  Helper_62E110 under Common (gated); data == -1 ->
	//  disable word+0x04 via Helper_62E140; else journal 0x11,
	//  list216 element of params+0x4C at data == -1 ->
	//  disable word+0x04, else journal 0xB, journal 0x10,
	//  TriggerGlobalScript(0xD0, list65 element of
	//  params+0x48) on that node; gated, journal 0xD,
	//  params+0x3C++, added flag. No free slot: stamps the
	//  buffer {id, type, data}, journal 0x17, op9-pushes it
	//  onto params+0x64. Tail: params+0x3C == 1 ->
	//  TriggerGlobalScript(0x244, nullptr) on the node.
	//  Buffer deleted.
	static void Helper_6F1440(ScriptThread* thread, const uint32_t* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x34 / sizeof(uint32_t)];
		uint32_t* const buffer = NewRadarStruct();
		bool found = false;
		bool added = false;

		node->_86B4B0(0xB);
		const int count = List169Count(listWord);
		for (int i = 0; i <= count - 1; ++i)
		{
			node->_86B4B0(0xB);
			uint32_t* const element = List169Element(listWord, i);
			if (element && element[2] == args[0])
			{
				found = true;
				break;
			}
			node->_86B4B0(0xB);
		}

		if (!found)
		{
			for (int i = 0; i <= count - 1 && !added; ++i)
			{
				uint32_t* const element = List169Element(listWord, i);
				node->_86B4B0(0xB);
				if (!element || element[2] != 0)
					continue;
				node->_86B4B0(0xB);
				element[2] = args[0];
				node->_86B4B0(0xB);
				element[3] = args[1];
				node->_86B4B0(0xB);
				node->_86B4B0(0xE);
				const uint32_t elemWord = ListPtrWord(ParamNode(node, 0x40), (int)args[1], 65);
				uint32_t elemWordCopy = elemWord;
				if (Node* first = (Node*)(uintptr_t)element[0])
					first->TriggerGlobalScript(0xD0, &elemWordCopy);
				if (thread->HasCallStackRef())
					break;
				node->_86B4B0(0xB);
				{
					const float zero = 0.0f;
					if (Node* first = (Node*)(uintptr_t)element[0])
						first->CallPropertySetter(0x10E, &zero);
				}
				node->_86B4B0(0xB);
				element[4] = args[2];
				node->_86B4B0(0xB);
				{
					int slot = (int)element[0];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &slot);
				}
				if (thread->HasCallStackRef())
					break;
				if ((int)args[2] == -1)
				{
					node->_86B4B0(0xB);
					int slot = (int)element[1];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				else
				{
					node->_86B4B0(0x11);
					const uint32_t inner = ListPtrWord(ParamNode(node, 0x4C), (int)args[2], 216);
					if ((int)inner == -1)
					{
						node->_86B4B0(0xB);
						int slot = (int)element[1];
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &slot);
					}
					else
					{
						node->_86B4B0(0xB);
						node->_86B4B0(0x10);
						const uint32_t innerElem = ListPtrWord(ParamNode(node, 0x48), (int)inner, 65);
						uint32_t innerWord = innerElem;
						if (Node* second = (Node*)(uintptr_t)element[1])
							second->TriggerGlobalScript(0xD0, &innerWord);
					}
				}
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0xD);
					parameters[0x3C / sizeof(uint32_t)] += 1;
					added = true;
				}
			}
			if (!added && !thread->HasCallStackRef())
			{
				buffer[2] = args[0];
				buffer[3] = args[1];
				buffer[4] = args[2];
				node->_86B4B0(0x17);
				List169PushStruct((uint32_t)(uintptr_t)buffer, parameters[0x64 / sizeof(uint32_t)]);
				if ((int)parameters[0x3C / sizeof(uint32_t)] == 1)
					node->TriggerGlobalScript(0x244, nullptr);
			}
			else if (added && (int)parameters[0x3C / sizeof(uint32_t)] == 1)
			{
				node->TriggerGlobalScript(0x244, nullptr);
			}
		}
		DeleteRadarStruct(buffer);
	}

	//  Purpose: gate-check helper @0x6F1BE0 (called by
	//  Helper_6F39C0 as (thread, &outPair); objdump/REA):
	//  scene = GetScene (@0x88C570) on the current node;
	//  TriggerScript(0x49, 0x4E, {0,1}) (@0x86A2B0) on it;
	//  when no saved ref remains, journals 0xF9 (on the scene
	//  node) over Cache params+0x464 and writes
	//  outPair[0] = (result word == list65 element of
	//  Cache+0x464 at outPair[1]).
	static void Helper_6F1BE0(ScriptThread* thread, uint32_t* outPair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !outPair)
			return;
		Node* const scene = (Node*)node->GetScene();
		uint32_t local8[2] = { 0, 1 };
		if (scene)
			scene->TriggerScript(0x49, 0x4E, (const uint8_t*)local8);
		if (!thread->HasCallStackRef())
		{
			Node* const cache464 = ParamNode(CacheScriptNode, 0x464);
			if (scene)
				scene->_86B4B0(0xF9);
			const uint32_t expected = ListPtrWord(cache464, (int)outPair[1], 65);
			outPair[0] = (local8[0] == expected) ? 1 : 0;
		}
	}

	//  Purpose: blip-gate helper @0x6F39C0 (called by
	//  Handler_6F3AD0 as (thread, pair); objdump/REA): pair =
	//  {data, node4}. Journals 0x11; inner = list216 element
	//  of params+0x4C at data. inner == -1 -> disable node4
	//  via Helper_62E140 under Common. Else Helper_6F1BE0
	//  gate check (journal 0x10): check holds -> TriggerGlobal
	//  0xD0 with list65 element of params+0x48 at inner on
	//  node4, Helper_62E110(node4) under Common when ungated;
	//  check fails -> disable node4. ReleaseMemory tail
	//  (@0x4778D0, null args as native).
	static void Helper_6F39C0(ScriptThread* thread, const uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		node->_86B4B0(0x11);
		const uint32_t inner = ListPtrWord(ParamNode(node, 0x4C), (int)pair[0], 216);
		Node* const node4 = (Node*)(uintptr_t)pair[1];
		if ((int)inner == -1)
		{
			int slot = (int)pair[1];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			return;
		}
		uint32_t gatePair[2] = { 0, pair[0] };
		ScriptThread::CurrentScriptNode = node;
		Helper_6F1BE0(thread, gatePair);
		if (gatePair[0] == 0)
		{
			node->_86B4B0(0x10);
			const uint32_t innerElem = ListPtrWord(ParamNode(node, 0x48), (int)inner, 65);
			uint32_t innerWord = innerElem;
			if (node4)
				node4->TriggerGlobalScript(0xD0, &innerWord);
			if (!thread->HasCallStackRef())
			{
				int slot = (int)pair[1];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
			}
		}
		else
		{
			int slot = (int)pair[1];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
	}

	//  Purpose: blip-opacity helper @0x6F1B40 (called by
	//  Handler_6F3AD0 as (thread, pairFloat); objdump/REA):
	//  pair words are {blipNode, type, ...} with pair[2] the
	//  x-distance float (absed natively); journals 0xE,
	//  TriggerGlobalScript(0xD0, list65 element of
	//  params+0x40 at type) on pair[0] (@0x86A340); ungated:
	//  type != 0xD -> CallPropertySetter(0x28, 1.0f), else
	//  CallPropertySetter(0x28, 0.25f) (@0x86A6C0) on pair[0].
	static void Helper_6F1B40(ScriptThread* thread, const uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		node->_86B4B0(0xE);
		const uint32_t elemWord = ListPtrWord(ParamNode(node, 0x40), (int)pair[1], 65);
		uint32_t elemWordCopy = elemWord;
		if (Node* blip = (Node*)(uintptr_t)pair[0])
			blip->TriggerGlobalScript(0xD0, &elemWordCopy);
		if (!thread->HasCallStackRef() && (Node*)(uintptr_t)pair[0])
		{
			const float value = (pair[1] == 0xD) ? 0.25f : 1.0f;
			((Node*)(uintptr_t)pair[0])->CallPropertySetter(0x28, &value);
		}
	}

	//  Purpose: primary-blip requeue helper @0x6F18B0 (called
	//  by Handler_6F3AD0 as (thread, 0); objdump/REA):
	//  ReturnNews one element buffer; walks list169 at
	//  params+0x64 (journal 0x17 bundled), clones each element
	//  into the buffer. Primary candidate is
	//  HasPropertyId(Cache params+0xCC) (@0x86A130) on its
	//  word0 node with polls 0 == 9, 1 == 0, 3 == 0
	//  (@0x869E80): first non-primary is erased from
	//  params+0x64 (op4, journal 0x17), re-added via
	//  Helper_6F1440 with its {+0x08,+0x0C,+0x10} words under
	//  the entry node (added flag when ungated), and the walk
	//  stops. No requeue: clones element 0, re-adds it the
	//  same way, erases index 0 when ungated. Buffer deleted.
	static void Helper_6F18B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x64 / sizeof(uint32_t)];
		uint32_t* buffer = NewRadarStruct();
		bool requeued = false;

		node->_86B4B0(0x17);
		const int count = List169Count(listWord);
		for (int i = 0; i <= count - 1; ++i)
		{
			bool primary = true;
			node->_86B4B0(0x17);
			uint32_t* const cloned = CloneRadarStruct(List169Element(listWord, i));
			DeleteRadarStruct(buffer);
			buffer = cloned;
			if (buffer)
			{
				Node* const first = (Node*)(uintptr_t)buffer[0];
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
				if (first)
					first->HasPropertyId(ga);
				uint32_t poll0 = 0, poll1 = 0, poll3 = 0;
				const bool hasProp = ga[0] != 0;
				if (hasProp)
				{
					PollWord_869E80(first, 0, poll0);
					PollWord_869E80(first, 1, poll1);
					PollWord_869E80(first, 3, poll3);
				}
				primary = hasProp && poll0 == 9 && poll1 == 0 && poll3 == 0;
			}
			if (!primary)
			{
				node->_86B4B0(0x17);
				List169Erase(i, listWord);
				if (buffer)
				{
					uint32_t readd[3] = { buffer[2], buffer[3], buffer[4] };
					ScriptThread::CurrentScriptNode = node;
					Helper_6F1440(thread, readd);
					if (!thread->HasCallStackRef())
						requeued = true;
				}
				break;
			}
		}
		if (!requeued && !thread->HasCallStackRef())
		{
			node->_86B4B0(0x17);
			uint32_t* const cloned = CloneRadarStruct(List169Element(listWord, 0));
			DeleteRadarStruct(buffer);
			buffer = cloned;
			if (buffer)
			{
				uint32_t readd[3] = { buffer[2], buffer[3], buffer[4] };
				ScriptThread::CurrentScriptNode = node;
				Helper_6F1440(thread, readd);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0x17);
					List169Erase(0, listWord);
				}
			}
		}
		DeleteRadarStruct(buffer);
	}

	//  Purpose: radar setup helper @0x6F1CA0 (called by
	//  State_6F38E0 as (thread, &outFlag); objdump/REA):
	//  ReturnNews one element buffer, resolves "Radar"/
	//  "Radar_BG" (journal 8 -> params+0x28, gated),
	//  "HUDTextures" (journal 0 -> params+0x08), "Radar"/
	//  "Radar_BG" again (journal 9 -> params+0x2C), "Radar"/
	//  "Radar_Red_BG" (journal 0xA -> params+0x30),
	//  "BlipPool"/"LocationPool" (saved), advances both via
	//  Helper_629A10 under CommonScriptNode. While ungated:
	//  blip pool exhausted builds the radar face (sizes/
	//  positions params+0x28 {128,128} at Cache84-98-125,
	//  Cache94-5; TriggerGlobal 0xD0 BG on the node, disable
	//  params+0x28; seeds params+0x3C=0, +0x0C=50.0,
	//  +0x10=1/+0x0C, +0x1C=+0x10*54, +0x14/+0x18/+0x20/+0x24
	//  from params+0x28 size halves (journals 0xD/1/2/5/3/4/
	//  6/7), clears list65 params+0x40/+0x44 (op3, journals
	//  0xE/0xF), pushes Common+0x2B0+1 zero placeholders on
	//  both (op9), op11-assigns blip type nodes (15 names,
	//  indices 0..0xE) and up-variants (names with _Up) under
	//  "Radar" (journal 0xE/0xF each, gated). Tail per blip:
	//  sizes a waypoint blip {24,24}, TriggerGlobal 0xD0 its
	//  "Radar_Blip_Waypoint" node, disables the pool blip;
	//  sizes {32,32}, TriggerGlobal 0xD0 "Bullring" under
	//  Radar/Locations, disables the pool location; journal
	//  0xB, op9-pushes {blip, location, 0, 0, -NaN} onto
	//  list169 params+0x34; advances both pools via
	//  Helper_6F0B90/629A10. Journals 0x14, params+0x58=5.0,
	//  journal 0x17, clears list169 params+0x64 (op3),
	//  *outFlag = 1, buffer deleted.
	static void Helper_6F1CA0(ScriptThread* thread, int* outFlag)
	{
		const ScriptExecutionContext callerContext;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const buffer = NewRadarStruct();
		auto gatedQ = [&]() -> bool { return thread && thread->HasCallStackRef(); };

		auto findUnder = [&](Node* root, const char* name) -> uint32_t {
			int findArgs[2] = { 0, (int)(uintptr_t)name };
			if (root)
				root->FindNode_Impl(findArgs);
			return (uint32_t)findArgs[0];
		};

		//  Radar / Radar_BG (journal 8 -> params+0x28).
		(void)findUnder(node, "Radar");
		const uint32_t radarBg = findUnder(node, "Radar_BG");
		node->_86B4B0(8);
		parameters[0x28 / sizeof(uint32_t)] = radarBg;
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }

		parameters[0x08 / sizeof(uint32_t)] = findUnder(node, "HUDTextures");
		node->_86B4B0(0);
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }

		(void)findUnder(node, "Radar");
		parameters[0x2C / sizeof(uint32_t)] = findUnder(node, "Radar_BG");
		node->_86B4B0(9);
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }

		(void)findUnder(node, "Radar");
		parameters[0x30 / sizeof(uint32_t)] = findUnder(node, "Radar_Red_BG");
		node->_86B4B0(0xA);
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }

		uint32_t blipPool = findUnder(node, "BlipPool");
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }
		uint32_t locationPool = findUnder(node, "LocationPool");
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }

		{
			uint32_t pair[2] = { 0, blipPool ? *(const uint32_t*)((const char*)(uintptr_t)blipPool + 0x44) : 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			blipPool = pair[0];
		}
		if (gatedQ())
			{ DeleteRadarStruct(buffer); return; }
		{
			uint32_t pair[2] = { 0, locationPool ? *(const uint32_t*)((const char*)(uintptr_t)locationPool + 0x44) : 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			locationPool = pair[0];
		}

		int radarLoopCount = 0;
		while (!gatedQ())
		{
			//  Port guard: gatedQ() tests the native VM call stack ref, which
			//  the port never sets on this synchronous dispatch path, so the
			//  loop could never exit (observed: scene-init walk spinning in
			//  Radar_Blip_* FindNode forever). Hard cap as a backstop; the
			//  native yield normally ends the loop via gatedQ().
			if (++radarLoopCount > 4096)
			{
				LogDump::LogA("HUD_radar::Helper_6F1CA0 loop capped at 4096 (blipPool=%x locationPool=%x)\n",
				              blipPool, locationPool);
				break;
			}
			if (blipPool == 0)
			{
				if (Node* face = ParamNode(node, 0x28))
				{
					((Sprite*)face)->SetSpriteSize(Vector4f(128.0f, 128.0f, 0.0f, 0.0f));
					// Anchor to the left margin and bottom edge. The old
					// coordinate order placed the radar near the top center.
					face->SetPos(Vector4f(ParamFloat(CacheScriptNode, 0x94) - 5.0f,
					                      (ParamFloat(CacheScriptNode, 0x84) - ParamFloat(CacheScriptNode, 0x98)) - 125.0f,
					                      0.0f, 0.0f));
				}
				uint32_t bgWord = ParamWord(node, 0x28);
				node->TriggerGlobalScript(0xD0, &bgWord);
				if (gatedQ())
					goto done;
				{
					int slot = (int)parameters[0x28 / sizeof(uint32_t)];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (gatedQ())
					goto done;
				node->_86B4B0(0xD);
				parameters[0x3C / sizeof(uint32_t)] = 0;
				node->_86B4B0(1);
				SetParamFloat(node, 0x0C, 50.0f);
				node->_86B4B0(2);
				SetParamFloat(node, 0x10, (ParamFloat(node, 0x0C) != 0.0f) ? 1.0f / ParamFloat(node, 0x0C) : 0.0f);
				node->_86B4B0(5);
				SetParamFloat(node, 0x1C, ParamFloat(node, 0x10) * 54.0f);
				if (Node* face = ParamNode(node, 0x28))
				{
					Vector4f faceSize;
					node->_86B4B0(3);
					((Sprite*)face)->GetSpriteSize(faceSize);
					SetParamFloat(node, 0x14, faceSize.x * 0.5f);
					node->_86B4B0(4);
					((Sprite*)face)->GetSpriteSize(faceSize);
					SetParamFloat(node, 0x18, faceSize.y * 0.5f + 4.0f);
					node->_86B4B0(6);
					((Sprite*)face)->GetSpriteSize(faceSize);
					SetParamFloat(node, 0x20, faceSize.x * 0.5f);
					node->_86B4B0(7);
					((Sprite*)face)->GetSpriteSize(faceSize);
					SetParamFloat(node, 0x24, faceSize.y * 0.5f);
				}
				node->_86B4B0(0xE);
				{
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					uint32_t listWord = parameters[0x40 / sizeof(uint32_t)];
					if (listType)
					{
						int* pp[1] = { (int*)&listWord };
						listType->PerformOperation(3, pp);
					}
				}
				node->_86B4B0(0xF);
				{
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					uint32_t listWord = parameters[0x44 / sizeof(uint32_t)];
					if (listType)
					{
						int* pp[1] = { (int*)&listWord };
						listType->PerformOperation(3, pp);
					}
				}
				{
					const int count = (int)ParamWord(CommonScriptNode, 0x2B0);
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					for (int i = 0; i <= count; ++i)
					{
						node->_86B4B0(0xE);
						{
							uint32_t zero = 0;
							uint32_t listWord = parameters[0x40 / sizeof(uint32_t)];
							if (listType)
							{
								int* pp[2] = { (int*)&zero, (int*)&listWord };
								listType->PerformOperation(9, pp);
							}
						}
						node->_86B4B0(0xF);
						{
							uint32_t zero = 0;
							uint32_t listWord = parameters[0x44 / sizeof(uint32_t)];
							if (listType)
							{
								int* pp[2] = { (int*)&zero, (int*)&listWord };
								listType->PerformOperation(9, pp);
							}
						}
					}
				}
				{
					const uint32_t radarRoot = findUnder(node, "Radar");
					struct BlipName { const char* name; int journal; int listOffset; };
					const BlipName blips[] = {
						{ "Radar_Blip_SubMission", 0xE, 0x40 }, { "Radar_Blip_StoryMission", 0xE, 0x40 },
						{ "Radar_Blip_Waypoint", 0xE, 0x40 }, { "Radar_Blip_Enemy", 0xE, 0x40 },
						{ "Radar_Blip_Ally", 0xE, 0x40 }, { "Radar_Blip_Neutral", 0xE, 0x40 },
						{ "Radar_Blip_Blowup", 0xE, 0x40 }, { "Radar_Blip_Use", 0xE, 0x40 },
						{ "Radar_Blip_Boss", 0xE, 0x40 }, { "Radar_Blip_Enemy_Obj", 0xE, 0x40 },
						{ "Radar_Blip_Ally_Obj", 0xE, 0x40 }, { "Radar_Blip_Default", 0xE, 0x40 },
						{ "Radar_Blip_Prim_Gate", 0xE, 0x40 }, { "Radar_Blip_Prim_Gate", 0xE, 0x40 },
						{ "Radar_Blip_Tutorial_Area", 0xE, 0x40 },
						{ "Radar_Blip_SubMission", 0xF, 0x44 }, { "Radar_Blip_StoryMission", 0xF, 0x44 },
						{ "Radar_Blip_Waypoint_Up", 0xF, 0x44 }, { "Radar_Blip_Enemy_Up", 0xF, 0x44 },
						{ "Radar_Blip_Ally_Up", 0xF, 0x44 }, { "Radar_Blip_Neutral_Up", 0xF, 0x44 },
						{ "Radar_Blip_Blowup_Up", 0xF, 0x44 }, { "Radar_Blip_Use_Up", 0xF, 0x44 },
						{ "Radar_Blip_Boss_Up", 0xF, 0x44 }, { "Radar_Blip_Enemy_Obj_Up", 0xF, 0x44 },
						{ "Radar_Blip_Ally_Obj_Up", 0xF, 0x44 }, { "Radar_Blip_Default_Up", 0xF, 0x44 },
						{ "Radar_Blip_Prim_Gate_Up", 0xF, 0x44 }, { "Radar_Blip_Prim_Gate", 0xF, 0x44 },
						{ "Radar_Blip_Tutorial_Area_Up", 0xF, 0x44 },
					};
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					int idx40 = 0, idx44 = 0;
					for (const BlipName& blip : blips)
					{
						node->_86B4B0(blip.journal);
						uint32_t blipWord = findUnder((Node*)(uintptr_t)radarRoot, blip.name);
						int idx = (blip.listOffset == 0x40) ? idx40++ : idx44++;
						uint32_t listWord = parameters[blip.listOffset / sizeof(uint32_t)];
						if (listType)
						{
							int* pp[3] = { &idx, (int*)(uintptr_t)blipWord, (int*)&listWord };
							listType->PerformOperation(11, pp);
						}
						if (gatedQ())
							goto done;
					}
				}
			}

			// Pool exhaustion finishes setup; it must not append null
			// blip records and rebuild the radar another 4096 times.
			if (!blipPool)
				break;

			//  Per-blip tail (native break-out segment).
			{
				Node* const blipNode = (Node*)(uintptr_t)blipPool;
				if (blipNode)
					((Sprite*)blipNode)->SetSpriteSize(Vector4f(24.0f, 24.0f, 0.0f, 0.0f));
				const uint32_t waypointNode = findUnder(node, "Radar_Blip_Waypoint");
				uint32_t waypointWord = waypointNode;
				if (blipNode)
					blipNode->TriggerGlobalScript(0xD0, &waypointWord);
				if (gatedQ())
					goto done;
				{
					int slot = (int)blipPool;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (gatedQ())
					goto done;
				Node* const locationNode = (Node*)(uintptr_t)locationPool;
				if (locationNode)
					((Sprite*)locationNode)->SetSpriteSize(Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
				{
					const uint32_t locationsRoot = findUnder(node, "Locations");
					const uint32_t bullring = findUnder((Node*)(uintptr_t)locationsRoot, "Bullring");
					uint32_t bullringWord = bullring;
					if (locationNode)
						locationNode->TriggerGlobalScript(0xD0, &bullringWord);
				}
				if (gatedQ())
					goto done;
				{
					int slot = (int)locationPool;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (gatedQ())
					goto done;
				buffer[0] = blipPool;
				buffer[1] = locationPool;
				buffer[2] = 0;
				buffer[3] = 0;
				buffer[4] = 0xFFC00000u;
				node->_86B4B0(0xB);
				List169PushStruct((uint32_t)(uintptr_t)buffer, parameters[0x34 / sizeof(uint32_t)]);
				{
					uint32_t pair[2] = { 0, blipPool ? *(const uint32_t*)((const char*)(uintptr_t)blipPool + 0x34) : 0 };
					ScriptThread::CurrentScriptNode = node;
					Helper_6F0B90(thread, pair);
					//  Native advances through the +0x34 link
					//  (Helper_6F0B90 writes the params+0x38
					//  struct and reports via pair[0]).
					blipPool = pair[1];
				}
				if (gatedQ())
					goto done;
				{
					uint32_t pair[2] = { 0, locationPool ? *(const uint32_t*)((const char*)(uintptr_t)locationPool + 0x34) : 0 };
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_629A10(thread, pair);
					locationPool = pair[0];
				}
			}
		}

		node->_86B4B0(0x14);
		SetParamFloat(node, 0x58, 5.0f);
		node->_86B4B0(0x17);
		List169Clear(parameters[0x64 / sizeof(uint32_t)]);
		if (outFlag)
			*outFlag = 1;

	done:
		DeleteRadarStruct(buffer);
	}

	//  Purpose: radar blip thread handler @0x6F3AD0 (thread
	//  handler for methods 0x1ED/0x200/0x207/0x243/0x244/0x488;
	//  28-word frame slots 0=idx,1=sub-idx,2=active,5-7=target
	//  world pos,8=distance,9-11=dir,12=dot,13=angle,14=flag,
	//  15/22=cloned structs,16=trigger id,17/18=sin/cos*dist,
	//  19=prev idx,20=timer,21=changed,23/24=cloneB words,
	//  25-27=delta; objdump/REA): state 0 AdjustStackSize(28),
	//  ReturnNew slots 15/22, TriggerGlobal 0x244; gate(1):
	//  slot19=-1, slot20=0. Common: slot21=0; slot2==0 ->
	//  state 16 sleep(-1). Journals 0x12/0x13 seed params+0x50
	//  =1000000, +0x54=-1; GetWorldPos (@0x88CA80) of Common
	//  params+0x84 node -> params+0x68..+0x70 (journal 0x18);
	//  params+0x6C=0. Gate(2): journal 0x19, params+0x74 =
	//  params+0x6C; timer slot20 > 0.25 -> slot21=1, journals
	//  0x17/0xB, Helper_6F18B0 when slots exist, gate(3),
	//  slot20=0. ConvertDirectionToWorldSpace (@0x88C9C0) of
	//  Common84 -> params+0x78.. (journal 0x1A, +0x7C=0).
	//  Gate(4): slot0=0 loop over list169 at params+0x34:
	//  journals 0xB; gone (count-1 < idx) -> state 14 frame
	//  wait. Active element (+0x08 != 0): slot14=1, slot16 =
	//  +0x08, HasPropertyId(Cache+0xCC) + polls 0/1 on it:
	//  primary (9/0) + not disabled (IsDisabled @0x88C8D0) +
	//  poll3==0 -> inner scan of params+0x64 list for a
	//  secondary match (clone into slot15, op9-push when
	//  stamped, Helper_6F12C0 remove, gates 7/8, Helper_6F18B0);
	//  disabled + poll287 < poll288 (@0x86A6A0) -> stamp/push/
	//  remove (gate 6), else remove only (gate 5). Slot14 set:
	//  clone element into slot22 (slot23/24 = words 2/0),
	//  GetWorldPos Common84 -> slots 5-7, gate(9),
	//  Helper_6F0260 size, gate(10), idx-changed ->
	//  Helper_6F1B40 gate(11), cloneB+0x10 set ->
	//  Helper_6F39C0 gate(12), primary-with-poll3 -> refresh
	//  slots 5-7 gate(13). Delta/dist/dir/dot/angle math
	//  (slots 25-27, 8-13, acos @0x465C80 via acosf, sin/cos
	//  @0x465AA0/@0x4659A0 into slots 17/18, sign flip by
	//  ConvertFromWorldSpace (@0x88C960) x), then SetPos/
	//  SetSpriteSize interpolation of the blip node (params
	//  +0x14/+0x18/+0x20/+0x24 offsets by slots 17/18 and
	//  params+0x1C), gated by IsDisabled for the last pair.
	//  idx++ loops. States 14/15 gate(15) add RealTimePassed
	//  to slot20, 16/17 gate(17) into common. Release Deletes
	//  slots 15/22, drops 28, PopFromCallstack.
	static void Handler_6F3AD0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		auto slotI = [&](const int idx) -> int& { return thread->CurrentLocalSlot(idx); };
		auto slotF = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(idx));
		};
		auto releaseTail = [&]() {
			DeleteRadarStruct((uint32_t*)(uintptr_t)(uint32_t)slotI(15));
			DeleteRadarStruct((uint32_t*)(uintptr_t)(uint32_t)slotI(22));
			for (int i = 0; i < 28; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int words) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				releaseTail();
				return false;
			}
			return result != 1;
		};
		auto structAt = [&](int slot) -> uint32_t* {
			return (uint32_t*)(uintptr_t)(uint32_t)slotI(slot);
		};
		const uint32_t listWord = parameters[0x34 / sizeof(uint32_t)];
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);

		auto primaryCheck = [&](Node* triggerNode, bool requirePoll3NonZero) -> bool {
			if (!triggerNode)
				return false;
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
			triggerNode->HasPropertyId(ga);
			if (ga[0] == 0)
				return false;
			uint32_t poll0 = 0, poll1 = 0, poll3 = 0;
			PollWord_869E80(triggerNode, 0, poll0);
			if (poll0 != 9)
				return false;
			PollWord_869E80(triggerNode, 1, poll1);
			if (poll1 != 0)
				return false;
			PollWord_869E80(triggerNode, 3, poll3);
			return requirePoll3NonZero ? (poll3 != 0) : true;
		};

		const int entryPhase = thread->CurrentStackState();
		int phase = entryPhase;
		if (phase == 0)
		{
			thread->AdjustStackSize(28);
			slotI(15) = (int)(uintptr_t)NewRadarStruct();
			slotI(22) = (int)(uintptr_t)NewRadarStruct();
			node->TriggerGlobalScript(0x244, nullptr);
			phase = 1;
		}
		if (phase == 1)
		{
			if (!gate(1))
				return;
			slotI(19) = -1;
			slotF(20) = 0.0f;
		}
		else if (entryPhase == 14 || entryPhase == 15)
		{
			if (!gate(15))
				return;
			slotF(20) = slotF(20) + Scene::RealTimePassed;
		}
		else if (entryPhase == 16 || entryPhase == 17)
		{
			if (!gate(17))
				return;
		}
		else if (entryPhase >= 18)
		{
			releaseTail();
			return;
		}

		//  Native common tail (states 0/1/14/15/16/17 fallthrough):
		//  slot21 = 0, slot2 == 0 sleeps at state 16, then the
		//  seed block. State 2 entry gates(2) first and skips
		//  the seed; mid-body entries (3,5..13) resume in the
		//  loop below with the frame preserved.
		const bool commonEntry = entryPhase == 0 || entryPhase == 1 ||
		                         entryPhase == 14 || entryPhase == 15 ||
		                         entryPhase == 16 || entryPhase == 17;
		if (commonEntry)
		{
			slotI(21) = 0;
			if (slotI(2) == 0)
			{
				thread->SetCurrentStackState(16);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
		if (entryPhase == 2)
		{
			if (!gate(2))
				return;
		}
		if (commonEntry)
		{
			//  Seed block (journals 0x12/0x13, world pos).
			node->_86B4B0(0x12);
			SetParamFloat(node, 0x50, 1000000.0f);
			node->_86B4B0(0x13);
			parameters[0x54 / sizeof(uint32_t)] = (uint32_t)-1;
			if (common84)
			{
				Vector4f worldPos;
				common84->GetWorldPos(worldPos);
				node->_86B4B0(0x18);
				SetParamFloat(node, 0x68, worldPos.x);
				SetParamFloat(node, 0x6C, worldPos.y);
				SetParamFloat(node, 0x70, worldPos.z);
			}
			phase = 4;
		}
		if (entryPhase == 2)
			phase = 4;
		if (phase == 4)
		{
			//  Gate(2) segment and gate(4) fallthrough share the
			//  journal 0x19 / timer / direction block natively;
			//  entry state 4 resumes at gate(4) past it.
			if (entryPhase != 4)
			{
			node->_86B4B0(0x19);
			SetParamFloat(node, 0x74, ParamFloat(node, 0x6C));
			if (slotF(20) > 0.25f)
			{
				slotI(21) = 1;
				node->_86B4B0(0x17);
				node->_86B4B0(0xB);
				if (List169Count(parameters[0x64 / sizeof(uint32_t)]) > 0 &&
				    (int)parameters[0x3C / sizeof(uint32_t)] < List169Count(listWord))
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_6F18B0(thread, nullptr);
					if (!gate(3))
						return;
				}
				slotF(20) = 0.0f;
			}
			parameters[0x6C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x18);
			if (common84 && tBuiltin)
			{
				Vector4f inVec;
				tBuiltin->GetInVector(inVec);
				Vector4f outVec;
				common84->ConvertDirectionToWorldSpace((int*)&inVec);
				outVec = inVec;
				node->_86B4B0(0x1A);
				SetParamFloat(node, 0x78, outVec.x);
				SetParamFloat(node, 0x7C, 0.0f);
				SetParamFloat(node, 0x80, outVec.z);
			}
			}
			if (!gate(4))
				return;
			parameters[0x7C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x1A);
			slotI(0) = 0;
			phase = 5;
		}

		//  Main blip loop.
		for (;;)
		{
			node->_86B4B0(0xB);
			const int count = List169Count(listWord);
			if (count - 1 < slotI(0))
			{
				thread->SetCurrentStackState(14);
				FrameWaitTail(thread);
				return;
			}
			node->_86B4B0(0xB);
			uint32_t* const element = List169Element(listWord, slotI(0));
			if (element && element[2] != 0)
			{
				slotI(14) = 1;
				node->_86B4B0(0xB);
				slotI(16) = (int)element[2];
				Node* const triggerNode = (Node*)(uintptr_t)element[2];
				const bool primary = primaryCheck(triggerNode, false);
				bool isDisabled = false;
				if (triggerNode)
					triggerNode->IsDisabled(&isDisabled);
				if (primary && !isDisabled)
				{
					uint32_t poll3 = 0;
					PollWord_869E80(triggerNode, 3, poll3);
					node->_86B4B0(0x17);
					if (poll3 == 0 && List169Count(parameters[0x64 / sizeof(uint32_t)]) > 0)
					{
						slotI(1) = 0;
						node->_86B4B0(0x17);
						const int count64 = List169Count(parameters[0x64 / sizeof(uint32_t)]);
						bool matched = false;
						while (slotI(1) <= count64 - 1)
						{
							node->_86B4B0(0x17);
							uint32_t* const cloned64 = CloneRadarStruct(
								List169Element(parameters[0x64 / sizeof(uint32_t)], slotI(1)));
							DeleteRadarStruct(structAt(15));
							slotI(15) = (int)(uintptr_t)cloned64;
							uint32_t* const cand = structAt(15);
							Node* const candFirst = cand ? (Node*)(uintptr_t)cand[0] : nullptr;
							const bool candPrimary = primaryCheck(candFirst, false);
							uint32_t candPoll3 = 0;
							if (candPrimary)
								PollWord_869E80(candFirst, 3, candPoll3);
							//  Native breaks when the candidate
							//  fails the primary test
							//  (hasProp==0 || poll0!=9 ||
							//  poll1!=0 || poll3==0).
							if (!candPrimary || candPoll3 == 0)
								break;
							matched = true;
							if (cand)
							{
								cand[2] = (uint32_t)slotI(16);
								node->_86B4B0(0xB);
								cand[3] = element[3];
								node->_86B4B0(0xB);
								cand[4] = element[4];
								node->_86B4B0(0x17);
								List169PushStruct((uint32_t)(uintptr_t)cand,
								                  parameters[0x64 / sizeof(uint32_t)]);
							}
							{
								uint32_t idCopy = (uint32_t)slotI(16);
								ScriptThread::CurrentScriptNode = node;
								Helper_6F12C0(thread, &idCopy);
							}
							if (!gate(7))
								return;
							slotI(14) = 0;
							ScriptThread::CurrentScriptNode = node;
							Helper_6F18B0(thread, nullptr);
							if (!gate(8))
								return;
							break;
						}
						(void)matched;
					}
				}
				else if (primary && isDisabled)
				{
					float prop287 = 0.0f, prop288 = 0.0f;
					uint32_t word287 = 0, word288 = 0;
					if (triggerNode)
					{
						triggerNode->GetScriptEntityPropertyValue(0x287, (uint8_t*)&word287);
						triggerNode->GetScriptEntityPropertyValue(0x288, (uint8_t*)&word288);
					}
					prop287 = *reinterpret_cast<const float*>(&word287);
					prop288 = *reinterpret_cast<const float*>(&word288);
					if (prop287 < prop288 && List169Count(parameters[0x64 / sizeof(uint32_t)]) >= 1)
					{
						uint32_t* const cand = structAt(15);
						if (cand)
						{
							cand[2] = (uint32_t)slotI(16);
							node->_86B4B0(0xB);
							cand[3] = element[3];
							node->_86B4B0(0xB);
							cand[4] = element[4];
							node->_86B4B0(0x17);
							List169PushStruct((uint32_t)(uintptr_t)cand,
							                  parameters[0x64 / sizeof(uint32_t)]);
						}
						{
							uint32_t idCopy = (uint32_t)slotI(16);
							ScriptThread::CurrentScriptNode = node;
							Helper_6F12C0(thread, &idCopy);
						}
						if (!gate(6))
							return;
					}
					else
					{
						uint32_t idCopy = (uint32_t)slotI(16);
						ScriptThread::CurrentScriptNode = node;
						Helper_6F12C0(thread, &idCopy);
						if (!gate(5))
							return;
					}
					slotI(14) = 0;
				}
			}

			if (slotI(14) != 0)
			{
				node->_86B4B0(0xB);
				uint32_t* const clonedB = CloneRadarStruct(element);
				DeleteRadarStruct(structAt(22));
				slotI(22) = (int)(uintptr_t)clonedB;
				slotI(23) = clonedB ? (int)clonedB[2] : 0;
				slotI(24) = clonedB ? (int)clonedB[0] : 0;
				if (common84)
				{
					Vector4f worldPos;
					common84->GetWorldPos(worldPos);
					slotF(5) = worldPos.x;
					slotF(6) = worldPos.y;
					slotF(7) = worldPos.z;
				}
				if (!gate(9))
					return;
				{
					uint32_t pair[2] = { (uint32_t)slotI(24), clonedB ? clonedB[3] : 0 };
					ScriptThread::CurrentScriptNode = node;
					Helper_6F0260(thread, pair);
				}
				if (!gate(10))
					return;
				if (slotI(0) != slotI(19) && slotI(21) != 0)
				{
					uint32_t pair2[3] = { (uint32_t)slotI(24), clonedB ? clonedB[3] : 0, (uint32_t)slotI(5) };
					ScriptThread::CurrentScriptNode = node;
					Helper_6F1B40(thread, pair2);
					if (!gate(11))
						return;
				}
				if (clonedB && (int)clonedB[4] != -1)
				{
					uint32_t pair[2] = { clonedB[4], clonedB[1] };
					ScriptThread::CurrentScriptNode = node;
					Helper_6F39C0(thread, pair);
					if (!gate(12))
						return;
				}
				if (clonedB && primaryCheck((Node*)(uintptr_t)clonedB[0], true))
				{
					ScriptThread::CurrentScriptNode = node;
					Node* const triggerNode = (Node*)(uintptr_t)clonedB[0];
					uint32_t poll3 = 0;
					PollWord_869E80(triggerNode, 3, poll3);
					(void)poll3;
					if (common84)
					{
						Vector4f worldPos;
						common84->GetWorldPos(worldPos);
						slotF(5) = worldPos.x;
						slotF(6) = worldPos.y;
						slotF(7) = worldPos.z;
					}
					if (!gate(13))
						return;
				}

				slotF(6) = 0.0f;
				const float deltaX = slotF(5) - ParamFloat(node, 0x68);
				const float deltaY = slotF(6) - ParamFloat(node, 0x6C);
				const float deltaZ = slotF(7) - ParamFloat(node, 0x70);
				slotF(25) = deltaX;
				slotF(26) = deltaY;
				slotF(27) = deltaZ;
				float dist = sqrtf(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);
				slotF(8) = dist;
				if (dist == 0.0f)
					slotF(8) = 0.001f;
				const float invDist = (slotF(8) != 0.0f) ? 1.0f / slotF(8) : 0.0f;
				slotF(9) = deltaX * invDist;
				slotF(10) = deltaY * invDist;
				slotF(11) = deltaZ * invDist;
				if (ParamFloat(node, 0x0C) <= slotF(8) && slotF(8) != ParamFloat(node, 0x0C))
					slotF(8) = ParamFloat(node, 0x0C);
				float dot = slotF(9) * ParamFloat(node, 0x78) + slotF(10) * ParamFloat(node, 0x7C) +
				            slotF(11) * ParamFloat(node, 0x80);
				if (dot < -1.0f)
					dot = -1.0f;
				else if (dot > 1.0f)
					dot = 1.0f;
				slotF(12) = dot;
				const float angle = acosf(dot);
				slotF(13) = angle;
				slotI(17) = (int)(Helper_465AA0(angle) * slotF(8));
				slotI(18) = (int)(Helper_4659A0(angle) * slotF(8));

				Node* const blipNode = clonedB ? (Node*)(uintptr_t)clonedB[1] : nullptr;
				if (common84)
				{
					Vector4f inVec(slotF(5), slotF(6), slotF(7), 0.0f);
					Vector4f outVec;
					common84->ConvertFromWorldSpace(outVec, inVec);
					if (outVec.x < 0.0f)
						slotF(17) = -slotF(17);
				}
				if (blipNode)
				{
					Vector4f posA;
					node->GetPos(posA);
					Vector4f posB;
					blipNode->GetPos(posB);
					blipNode->SetPos(Vector4f((ParamFloat(node, 0x14) + posB.x) - ParamFloat(node, 0x20), posA.y, posB.z, 0.0f));
					Vector4f posC;
					blipNode->GetPos(posC);
					blipNode->SetPos(Vector4f(posC.x, (ParamFloat(node, 0x18) + posB.y) - ParamFloat(node, 0x24) -
					                                  slotF(18) * ParamFloat(node, 0x1C), posC.z, 0.0f));
				}
				{
					bool nodeDisabled = false;
					node->IsDisabled(&nodeDisabled);
					if (!nodeDisabled && blipNode)
					{
						Vector4f posD;
						blipNode->GetPos(posD);
						Vector4f posE;
						node->GetPos(posE);
						blipNode->SetPos(Vector4f(posE.x + ParamFloat(node, 0x20), posD.y, posD.z, 0.0f));
						Vector4f posF;
						blipNode->GetPos(posF);
						Vector4f sizeF;
						((Sprite*)blipNode)->GetSpriteSize(sizeF);
						blipNode->SetPos(Vector4f(posF.x, (posD.y + ParamFloat(node, 0x24)) - sizeF.y, posF.z, 0.0f));
					}
				}
			}
			slotI(0) += 1;
		}
	}

	//  Purpose: paired state for method 0x13C (@0x6F0D00,
	//  objdump): slot0 (Handler_6F0C80 local) = 0, journal
	//  0xB; walks list169 at params+0x34 (journal 0xB
	//  bundled): tagged elements (word+0x08 set and
	//  GetIsTaggedForUnload @0x88D490) are cleared (+0x08=0),
	//  disabled via Helper_62E140 (word0, then word+0x04,
	//  journals 0xB bundled), stamped +0x10=-1 (journal 0xD),
	//  params+0x3C decremented. Tail: journal 0x17, clears
	//  list169 at params+0x64 (op3); gated exits Decrease.
	static void State_6F0D00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x34 / sizeof(uint32_t)];

		thread->CurrentLocalSlot(0) = 0;
		node->_86B4B0(0xB);
		for (;;)
		{
			if (thread->CurrentLocalSlot(0) > List169Count(listWord) - 1)
				break;
			node->_86B4B0(0xB);
			uint32_t* const element = List169Element(listWord, thread->CurrentLocalSlot(0));
			if (element && element[2] != 0)
			{
				node->_86B4B0(0xB);
				uint32_t* const element2 = List169Element(listWord, thread->CurrentLocalSlot(0));
				Node* const tagged = element2 ? (Node*)(uintptr_t)element2[2] : nullptr;
				bool taggedForUnload = false;
				if (tagged)
					taggedForUnload = tagged->GetIsTaggedForUnload();
				if (taggedForUnload)
				{
					node->_86B4B0(0xB);
					uint32_t* const element3 = List169Element(listWord, thread->CurrentLocalSlot(0));
					if (element3)
						element3[2] = 0;
					node->_86B4B0(0xB);
					uint32_t* const element4 = List169Element(listWord, thread->CurrentLocalSlot(0));
					{
						int slot = element4 ? (int)element4[0] : 0;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &slot);
					}
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(0xB);
					uint32_t* const element5 = List169Element(listWord, thread->CurrentLocalSlot(0));
					{
						int slot = element5 ? (int)element5[1] : 0;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &slot);
					}
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(0xB);
					uint32_t* const element6 = List169Element(listWord, thread->CurrentLocalSlot(0));
					if (element6)
						element6[4] = (uint32_t)-1;
					node->_86B4B0(0xD);
					parameters[0x3C / sizeof(uint32_t)] -= 1;
				}
			}
			thread->CurrentLocalSlot(0) += 1;
			node->_86B4B0(0xB);
		}
		node->_86B4B0(0x17);
		List169Clear(parameters[0x64 / sizeof(uint32_t)]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6F0F00,
	//  objdump): SetPos (@0x88D6C0) the params+0x28 node at
	//  {(Cache+0x84-Cache+0x98)-125.0 (@0x9C3C6C), Cache+0x94-
	//  5.0 (@0x9BBEC8), 0, 0}; tail Decrease.
	static void State_6F0F00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			if (Node* target = ParamNode(node, 0x28))
			{
				target->SetPos(Vector4f(
					(ParamFloat(CacheScriptNode, 0x84) - ParamFloat(CacheScriptNode, 0x98)) - 125.0f,
					ParamFloat(CacheScriptNode, 0x94) - 5.0f, 0.0f, 0.0f));
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x488 (@0x6F0F70,
	//  objdump): runs Helper_6F01E0 (thread, 0); tail Decrease.
	static void State_6F0F70(ScriptThread* thread, void*)
	{
		Helper_6F01E0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x244 (@0x6F0F90,
	//  objdump): Helper_62E110(params+0x28) under
	//  CommonScriptNode; ungated: slot2 (Handler_6F3AD0 flag)
	//  = 1, Sleeping cleared, frame-wait deadline -1
	//  ([thread+0x34] &= ~bit24, [thread+0x30] = -1); tail
	//  Decrease.
	static void State_6F0F90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			int slot = (int)node->m_Parameters[0x28 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		if (!thread->HasCallStackRef())
		{
			thread->CurrentLocalSlot(2) = 1;
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x243 (@0x6F1000,
	//  objdump): Helper_62E140(params+0x28) under Common
	//  (gated); slot0 = 0, journal 0xB, walks list169 at
	//  params+0x34 disabling element word0 via Helper_62E140
	//  under Common (journal 0xB bundled, gated); journal
	//  0xC, Helper_62E140 on *(params+0x38 node) (gated);
	//  ungated: slot2 = 0, Sleeping cleared, frame-wait -1;
	//  tail Decrease.
	static void State_6F1000(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x34 / sizeof(uint32_t)];
		{
			int slot = (int)parameters[0x28 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(0) = 0;
		node->_86B4B0(0xB);
		for (;;)
		{
			if (thread->CurrentLocalSlot(0) > List169Count(listWord) - 1)
				break;
			node->_86B4B0(0xB);
			uint32_t* const element = List169Element(listWord, thread->CurrentLocalSlot(0));
			int slot = element ? (int)element[0] : 0;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(0) += 1;
			node->_86B4B0(0xB);
		}
		node->_86B4B0(0xC);
		{
			Node* const chain38 = ParamNode(node, 0x38);
			int slot = chain38 ? (int)*(const uint32_t*)chain38 : 0;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (!thread->HasCallStackRef())
		{
			thread->CurrentLocalSlot(2) = 0;
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6F38E0,
	//  objdump): runs Helper_6F1CA0 (thread, &outFlag); when
	//  set, pairs Handler_6F0C80 with Handler_6F0190 phase 0
	//  (@0x48CE10, GlobalScriptsArray[22] @0xA3B7FC); tail
	//  Decrease.
	static void State_6F38E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Helper_6F1CA0(thread, &outFlag);
		if (outFlag != 0)
		{
			thread->StoreMethodInformation(&Handler_6F0C80, 0, &Handler_6F0190,
			                               node, (Scriptbaked*)GlobalScriptsArray[22]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1ED (@0x6F3930,
	//  objdump): runs Helper_6F1140 (thread, 0); tail Decrease.
	static void State_6F3930(ScriptThread* thread, void*)
	{
		Helper_6F1140(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x207 (@0x6F3950,
	//  objdump): copies the three state args words to a stack
	//  pair, runs Helper_6F1440 (thread, pair); tail Decrease.
	static void State_6F3950(ScriptThread* thread, void* args)
	{
		const uint32_t* const argWords = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		uint32_t pair[3] = { argWords ? argWords[0] : 0, argWords ? argWords[1] : 0,
		                     argWords ? argWords[2] : 0 };
		Helper_6F1440(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x200 (@0x6F3990,
	//  objdump): runs Helper_6F12C0 (thread, &args0Word) with
	//  the buffer seeded from args[0]; tail Decrease.
	static void State_6F3990(ScriptThread* thread, void* args)
	{
		uint32_t argWord = args ? *reinterpret_cast<const uint32_t*>(args) : 0;
		Helper_6F12C0(thread, &argWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x6F5330,
	//  objdump): installs (Handler_6F0190, Handler_6F3AD0)
	//  phase -1 (@0x48CDF0, GlobalScriptsArray[22]); tail
	//  Decrease.
	static void State_6F5330(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6F0190, -1, &Handler_6F3AD0,
		                               node, (Scriptbaked*)GlobalScriptsArray[22]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_radar", "Node", false, true);
		inst->AddMember(0xecd, nullptr, 0);
		inst->AddMember(0xece, nullptr, 0);
		inst->AddMember(0xecf, nullptr, 0);
		inst->AddMember(0xed0, nullptr, 0);
		inst->AddMember(0xed1, nullptr, 0);
		inst->AddMember(0xed2, nullptr, 0);
		inst->AddMember(0xed3, nullptr, 0);
		inst->AddMember(0xed4, nullptr, 0);
		inst->AddMember(0xed5, nullptr, 0);
		inst->AddMember(0xed6, nullptr, 0);
		inst->AddMember(0xed7, nullptr, 0);
		inst->AddMember(0xed8, nullptr, 0);
		inst->AddMember(0xed9, nullptr, 0);
		inst->AddMember(0xeda, nullptr, 0);
		inst->AddMember(0xedb, nullptr, 0);
		inst->AddMember(0xedc, nullptr, 0);
		inst->AddMember(0xea1, nullptr, 0);
		inst->AddMember(0xea0, nullptr, 0);
		inst->AddMember(0xedd, nullptr, 0);
		inst->AddMember(0xede, nullptr, 0);
		inst->AddMember(0xedf, nullptr, 0);
		inst->AddMember(0xee0, (char*)"false", 0);
		inst->AddMember(0xee1, (char*)"true", 0);
		inst->AddMember(0xee2, nullptr, 0);
		inst->AddMember(0xee3, nullptr, 0);
		inst->AddMember(0xee4, nullptr, 0);
		inst->AddMember(0xee5, nullptr, 0);
		inst->SetField60(&Handler_6F0C80);
		inst->AddMethod(0x11e, &Handler_6F0190, &State_6F5330);
		inst->AddMethod(0x13a, &Handler_6F0C80, &State_6F38E0);
		inst->AddMethod(0x13c, &Handler_6F0C80, &State_6F0D00);
		inst->AddMethod(0x1ed, &Handler_6F3AD0, &State_6F3930);
		inst->AddMethod(0x200, &Handler_6F3AD0, &State_6F3990);
		inst->AddMethod(0x207, &Handler_6F3AD0, &State_6F3950);
		inst->AddMethod(0x243, &Handler_6F3AD0, &State_6F1000);
		inst->AddMethod(0x244, &Handler_6F3AD0, &State_6F0F90);
		inst->AddMethod(0x461, &Handler_6F0C80, &State_6F0F00);
		inst->AddMethod(0x488, &Handler_6F3AD0, &State_6F0F70);
		inst->AddLocal(&Handler_6F0C80, tINTEGER);
		inst->AddLocal(&Handler_6F0190, nullptr);
		inst->AddLocal(&Handler_6F3AD0, tINTEGER);
		inst->AddLocal(&Handler_6F3AD0, tINTEGER);
		inst->AddLocal(&Handler_6F3AD0, tTRUTH);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tVECTOR);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tVECTOR);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tTRUTH);
		inst->AddLocal(&Handler_6F3AD0, (DataType*)GlobalScriptsArray[169]);
		inst->AddLocal(&Handler_6F3AD0, tEntity);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tINTEGER);
		inst->AddLocal(&Handler_6F3AD0, tNUMBER);
		inst->AddLocal(&Handler_6F3AD0, tTRUTH);
		inst->AddLocal(&Handler_6F3AD0, (DataType*)GlobalScriptsArray[169]);
		inst->AddLocal(&Handler_6F3AD0, tEntity);
		inst->AddLocal(&Handler_6F3AD0, tEntity);
		inst->AddLocal(&Handler_6F3AD0, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

HUD_radar::Create();
