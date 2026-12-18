//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6ED570, Handler_6E81A0 @0x6E81A0 (field_60; methods
//    0x13A/0x13B/0x13D/0x461), Handler_6E8230 @0x6E8230 (method
//    0x11E), Handler_6EB310 @0x6EB310 (methods 0x11F/0x399/0x3E3/
//    0x48F), Handler_6EB420 @0x6EB420 (methods 0x396/0x48E),
//    Local_6ECB30 @0x6ECB30 (installed local), State_6E8210
//    @0x6E8210 (0x13D), State_6E9980 @0x6E9980 (0x13A),
//    State_6E99D0 @0x6E99D0 (0x13B), State_6E9A30 @0x6E9A30
//    (0x396), State_6EB2D0 @0x6EB2D0 (0x461), State_6EB3D0
//    @0x6EB3D0 (0x11F), State_6EB400 @0x6EB400 (0x3E3),
//    State_6EC8F0 @0x6EC8F0 (0x11E), State_6EC920 @0x6EC920
//    (0x399), State_6EC9D0 @0x6EC9D0 (0x48F), State_6ED3F0
//    @0x6ED3F0 (0x48E), plus unregistered callees Helper_6E8280
//    @0x6E8280, Helper_6E8720 @0x6E8720, Helper_6EA2A0 @0x6EA2A0,
//    Helper_6EA3A0 @0x6EA3A0, Helper_6EA580 @0x6EA580,
//    Helper_6EC0A0 @0x6EC0A0.
//
//  HUD power-up bar: Helper_6E8720 builds the icon list
//  (GlobalScriptsArray[118] @0xA3B97C list at params+0x18,
//  structs cloned from the Powerup_Sprite_List children) and
//  Helper_6E8280 initialises the description text lists
//  (GlobalScriptsArray[216] @0xA3BB04 at params+0x4C);
//  Handler_6EB420/Local_6ECB30 animate the selected icon pair
//  (params+0x14 index, params+0x1C/+0x20 timer) and
//  State_6E9A30 interpolates it. Install script is
//  GlobalScriptsArray[264] (@0xA3BBC4). Null guards are
//  port-side; native dereferences directly.
class HUD_power_up : public Scriptbaked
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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: frame-wait tail (native @0x6EBF35-style blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when scene-time
	//  synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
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

	//  Purpose: "%i" formatter (@0x485E20, fmt @0x9C10AC, tINTEGER
	//  @A3CEB8; HUD_combo_root FormatInt_485E20 copy): returns an
	//  owned new char[] copy, released with ReleaseFormatted.
	static uint32_t FormatInt_485E20(int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release a FormatInt_485E20 owned string (native
	//  @0x4778D0 ReleaseMemory call in Helper_6EC0A0).
	static void ReleaseFormatted_4778D0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: s_genericres struct buffer for the icon structs
	//  (GlobalScriptsArray[131] ReturnNew @0x87AE70 model widened
	//  to the 20-word icon struct used by Helper_6E8720 and the
	//  Handler_6EB420 slots; fields are raw word offsets).
	static uint32_t* NewIconStruct()
	{
		return new uint32_t[20]();
	}

	//  Purpose: icon struct Delete (@0x87AE10): free the buffer;
	//  native does not null the slot, the port zeroes pointers
	//  at call sites after deleting.
	static void DeleteIconStruct(uint32_t* buf)
	{
		delete[] buf;
	}

	//  Purpose: clone one icon struct (@0x87AD80 GenericRes
	//  Clone): allocate a fresh 20-word buffer copying src.
	static uint32_t* CloneIconStruct(const uint32_t* src)
	{
		uint32_t* buf = NewIconStruct();
		if (src)
		{
			for (int i = 0; i < 20; ++i)
				buf[i] = src[i];
		}
		return buf;
	}

	//  Purpose: stride word of GlobalScriptsArray[118]
	//  (@0xA3B97C+0x24) scaling the icon list at params+0x18.
	static uint32_t List118Stride()
	{
		if (!GlobalScriptsArray[118])
			return 0;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[118];
		return listObject[0x24 / sizeof(uint32_t)];
	}

	//  Purpose: element count of the list118 list at listWord
	//  (native *(list+8) / stride idiv pattern).
	static int List118Count(uint32_t listWord)
	{
		const uint32_t stride = List118Stride();
		if (stride == 0 || listWord < 0x1000000)
			return 0;
		const uint32_t sizeBytes = *(const uint32_t*)((const char*)(uintptr_t)listWord + 8);
		return (int)(sizeBytes / stride);
	}

	//  Purpose: element struct pointer of the list118 list at
	//  listWord for index (native [[list+4]+4][stride*index]
	//  pattern, HUD_reward_power_up List65PtrElement precedent
	//  with global 118).
	static uint32_t* List118Element(uint32_t listWord, int index)
	{
		if (listWord < 0x1000000)
			return nullptr;
		const uint32_t stride = List118Stride();
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)((const char*)(uintptr_t)listWord + 4);
		if (!p1)
			return nullptr;
		const uint32_t* const base = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if (!base)
			return nullptr;
		return (uint32_t*)(uintptr_t)base[stride * (uint32_t)index];
	}

	//  Purpose: indexed word of a pointer list reached through
	//  two [x+4] indirections from src, stride from the given
	//  global list object's +0x24 word (HUD_pickup_effect
	//  ListPtrWord copy, used with GlobalScriptsArray[216] in
	//  State_6EC9D0).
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

	//  Purpose: clear a list216 list word (native
	//  PerformOperation(3) on GlobalScriptsArray[216];
	//  character_goodie_ctrl op3 pointer-array convention).
	static void List216Clear(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (!listType)
			return;
		int* pp[1] = { (int*)&listWord };
		listType->PerformOperation(3, pp);
	}

	//  Purpose: push one zero placeholder onto a list216 list
	//  (native PerformOperation(9) shape, character_goodie_ctrl
	//  op9 convention).
	static void List216PushZero(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (!listType)
			return;
		uint32_t zero = 0;
		int* pp[2] = { (int*)&zero, (int*)&listWord };
		listType->PerformOperation(9, pp);
	}

	//  Purpose: assign one element of a list216 list (native
	//  PerformOperation(11, {idx, val, list}) shape).
	static void List216Assign(int idx, uint32_t val, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (!listType)
			return;
		//  Native op11 takes {&index, &value, &handle}; passing the value
		//  itself made the element copy dereference a small integer.
		int value = (int)val;
		int* pp[3] = { &idx, &value, (int*)&listWord };
		listType->PerformOperation(11, pp);
	}

	//  Purpose: park thread handler @0x6E81A0 (field_60; thread
	//  handler for methods 0x13A/0x13B/0x13D/0x461; objdump):
	//  state 0 falls into the park epilogue, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases via PopFromCallstack, 1 returns), any
	//  other state releases. Epilogue: state 1, Sleeping set /
	//  SleepRealTime cleared, GetSceneTime read, sleep -1.
	static void Handler_6E81A0(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x6E8230 (thread handler
	//  for method 0x11E; objdump): state 0 sets state 1 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0); states 1/2 gate(2)
	//  (result 1 plain-returns, others release via
	//  PopFromCallstack); any other state releases.
	static void Handler_6E8230(ScriptThread* thread)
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

	//  Purpose: description-text init helper @0x6E8280 (called by
	//  Helper_6E8720 as (thread, 0); objdump/REA): journal 0x11,
	//  clears the list216 list at params+0x4C (op3), pushes
	//  Common params+0x1A4+1 zero placeholders (journal 0x11 +
	//  op9 each), then op11-assigns params+0x50..+0x7C words to
	//  indices 0..0xB (journal 0x11 each). Sizes params+0x44 to
	//  {200,100} (@0x8F3AA0) at {(Cache+0x80-Cache+0x94)-200,
	//  Cache+0x98+92} (@0x88D6C0), copies its size to params+0x48
	//  and offsets params+0x48 by its pos + {1,1}.
	static void Helper_6E8280(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x4C / sizeof(uint32_t)];

		node->_86B4B0(0x11);
		List216Clear(listWord);
		const int count = (int)ParamWord(CommonScriptNode, 0x1A4);
		for (int i = 0; i <= count; ++i)
		{
			node->_86B4B0(0x11);
			List216PushZero(listWord);
		}
		for (int idx = 0; idx < 0xC; ++idx)
		{
			node->_86B4B0(0x11);
			List216Assign(idx, parameters[(0x50 + idx * 4) / sizeof(uint32_t)], listWord);
		}

		Node* const textBox = ParamNode(node, 0x44);
		if (textBox)
		{
			((Sprite*)textBox)->SetSpriteSize(Vector4f(200.0f, 100.0f, 0.0f, 0.0f));
			const float cache80 = ParamFloat(CacheScriptNode, 0x80);
			const float cache94 = ParamFloat(CacheScriptNode, 0x94);
			const float cache98 = ParamFloat(CacheScriptNode, 0x98);
			textBox->SetPos(Vector4f((cache80 - cache94) - 200.0f, cache98 + 32.0f + 60.0f, 0.0f, 0.0f));
			Vector4f size;
			((Sprite*)textBox)->GetSpriteSize(size);
			if (Node* textBoxBg = ParamNode(node, 0x48))
			{
				((Sprite*)textBoxBg)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));
				Vector4f pos;
				textBox->GetPos(pos);
				textBoxBg->SetPos(Vector4f(pos.x + 1.0f, pos.y + 1.0f, pos.z, 0.0f));
			}
		}
	}

	//  Purpose: find-selected-icon helper @0x6EA2A0 (called by
	//  Helper_6EC0A0 / Handler_6EB420 as (thread, &outIdx);
	//  objdump/REA): walks the list118 elements at params+0x18,
	//  polling properties 6 and 4 on params+0x10 (journal 4
	//  around each, the third poll's journal is on the poll
	//  node); first element whose word0 equals poll6 and whose
	//  poll4 node's list216 element at poll6(second) is > 0
	//  wins; *outIdx = index or -1.
	static void Helper_6EA2A0(ScriptThread*, int* outIdx)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int result = -1;
		if (node && node->m_Parameters)
		{
			uint32_t* const parameters = node->m_Parameters;
			const uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
			const int count = List118Count(listWord);
			Node* const pollNode = ParamNode(node, 0x10);
			node->_86B4B0(4);
			if (-1 < count - 1)
			{
				for (int i = 0; i <= count - 1; ++i)
				{
					node->_86B4B0(4);
					uint32_t poll6 = 0, poll4NodeWord = 0, poll6b = 0;
					PollWord_869E80(pollNode, 6, poll6);
					PollWord_869E80(pollNode, 4, poll4NodeWord);
					node->_86B4B0(4);
					PollWord_869E80(pollNode, 6, poll6b);
					uint32_t* const element = List118Element(listWord, i);
					if (element && element[0] == poll6)
					{
						Node* const poll4Node = (Node*)(uintptr_t)poll4NodeWord;
						const uint32_t inner = poll4Node ? ListPtrWord(poll4Node, (int)poll6b, 216) : 0;
						if (inner > 0)
						{
							result = i;
							break;
						}
					}
					node->_86B4B0(4);
				}
			}
		}
		if (outIdx)
			*outIdx = result;
	}

	//  Purpose: disable-all helper @0x6EA3A0 (called by
	//  Handler_6EB310 / State_6EC920 / State_6EB400 as
	//  (thread, 0); objdump/REA): journals 4, walks list118
	//  elements at params+0x18 (journal 4 before each),
	//  disabling element words +0x04/+0x08/+0x48/+0x4C via
	//  Helper_62E140 under CommonScriptNode (gated return on a
	//  saved callstack ref), then disables params+0x44 and
	//  params+0x48 the same way.
	static void Helper_6EA3A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
		const int count = List118Count(listWord);

		node->_86B4B0(4);
		if (-1 < count - 1)
		{
			for (int i = 0; i <= count - 1; ++i)
			{
				uint32_t* const element = List118Element(listWord, i);
				const int offsets[4] = { 0x04, 0x08, 0x48, 0x4C };
				for (int k = 0; k < 4; ++k)
				{
					node->_86B4B0(4);
					int slot = element ? (int)element[offsets[k] / sizeof(uint32_t)] : 0;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
					if (thread->HasCallStackRef())
						return;
				}
				node->_86B4B0(4);
			}
		}
		{
			int slot = (int)parameters[0x44 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (!thread->HasCallStackRef())
		{
			int slot = (int)parameters[0x48 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
	}

	//  Purpose: setup helper @0x6E8720 (called by State_6E9980
	//  as (thread, &outFlag); objdump/REA): ReturnNews one icon
	//  struct buffer, resolves "Powerup_Sprite_List" (saved,
	//  no journal) and "Rewind_Icon_Ctrl" (journal 1 ->
	//  params+0x0C, gated); seeds params+0x1C=1.0 (journal 5),
	//  +0x24=0.1 (journal 7), +0x2C=1.0 (journal 9), +0x30=0.5
	//  (journal 10); journals 4, clears the list118 list at
	//  params+0x18 (op3 on GlobalScriptsArray[118]). Walks the
	//  sprite-list children (node+0x44 chain, +0x34 links):
	//  struct words {0, child, child+0x34, 32,32,0, sizeA=
	//  {24,24,0} (32*0.75), posA, sizeB={40,40,0} (32*1.25),
	//  centred pos, next1, next2}; sizes/positions the child
	//  (SetSpriteSize sizeA @0x8F3AA0, SetPos at
	//  {(Cache80-Cache94)-size.x-counter*29, Cache98+42}
	//  @0x88D6C0), sizes struct+0x08 to {48,48} and pos-12,
	//  text-scales struct+0x48 (0.66 @0x8FD200), copies child
	//  size to it, offsets it by child pos+size.y+5, colours it
	//  from Common params+0x1C8 (@0x8FCFE0), copies text scale
	//  struct+0x48 -> struct+0x4C with its size, offsets
	//  struct+0x4C by its pos+1, blackens it, disables
	//  struct+0x04/+0x08 via Helper_62E140 under Common (gated),
	//  journals 4, op9-pushes the struct onto params+0x18.
	//  Tail: FindNode "PowerUp Descr TB" (journal 0xF ->
	//  params+0x44) and "PowerUp Descr TB BG" (journal 0x10 ->
	//  params+0x48, gated each); GetScene (@0x88C570) ->
	//  FindNode "TextSlots", FindNode "HUD_TextSlot" under it;
	//  TriggerScript(0x48,0xD3,&slotWord) (@0x86A2B0) on
	//  params+0x44, text-scale 0.66 on it, TriggerScript on
	//  params+0x48, copy text scale 44->48, blacken 48; runs
	//  Helper_6E8280; gated, *outFlag = 1. Buffer deleted.
	static void Helper_6E8720(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const icon = NewIconStruct();

		int findArgs[2] = { 0, (int)(uintptr_t)"Powerup_Sprite_List" };
		node->FindNode_Impl(findArgs);
		Node* const spriteList = (Node*)(uintptr_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
		{
			DeleteIconStruct(icon);
			return;
		}
		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Rewind_Icon_Ctrl";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(1);
		parameters[0x0C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
		{
			DeleteIconStruct(icon);
			return;
		}
		node->_86B4B0(5);
		SetParamFloat(node, 0x1C, 1.0f);
		node->_86B4B0(7);
		SetParamFloat(node, 0x24, 0.1f);
		node->_86B4B0(9);
		SetParamFloat(node, 0x2C, 1.0f);
		node->_86B4B0(10);
		SetParamFloat(node, 0x30, 0.5f);

		node->_86B4B0(4);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[118];
			uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
			if (listType)
			{
				int* pp[1] = { (int*)&listWord };
				listType->PerformOperation(3, pp);
			}
		}

		auto rawNode34 = [](Node* n) -> uint32_t {
			return n ? *(const uint32_t*)((const char*)n + 0x34) : 0;
		};
		uint32_t childWord = spriteList ? *(const uint32_t*)((const char*)spriteList + 0x44) : 0;
		float counter = 0.0f;
		while (childWord != 0)
		{
			Node* const child = (Node*)(uintptr_t)childWord;
			icon[0] = 0;
			icon[1] = childWord;
			icon[2] = rawNode34(child);
			*reinterpret_cast<float*>(&icon[3]) = 32.0f;
			*reinterpret_cast<float*>(&icon[4]) = 32.0f;
			icon[5] = 0;
			Vector4f sizeA(32.0f * 0.75f, 32.0f * 0.75f, 0.0f, 0.0f);
			Vector4f sizeB(32.0f * 1.25f, 32.0f * 1.25f, 0.0f, 0.0f);
			*reinterpret_cast<float*>(&icon[6]) = sizeA.x;
			*reinterpret_cast<float*>(&icon[7]) = sizeA.y;
			*reinterpret_cast<float*>(&icon[8]) = sizeA.z;
			*reinterpret_cast<float*>(&icon[12]) = sizeB.x;
			*reinterpret_cast<float*>(&icon[13]) = sizeB.y;
			*reinterpret_cast<float*>(&icon[14]) = sizeB.z;

			((Sprite*)child)->SetSpriteSize(sizeA);
			Vector4f childSize;
			((Sprite*)child)->GetSpriteSize(childSize);
			const float cache80 = ParamFloat(CacheScriptNode, 0x80);
			const float cache94 = ParamFloat(CacheScriptNode, 0x94);
			const float cache98 = ParamFloat(CacheScriptNode, 0x98);
			child->SetPos(Vector4f((cache80 - cache94) - childSize.x - counter * 29.0f,
			                       cache98 + 32.0f + 10.0f, 0.0f, 0.0f));

			Vector4f childPos;
			child->GetPos(childPos);
			*reinterpret_cast<float*>(&icon[9]) = childPos.x;
			*reinterpret_cast<float*>(&icon[10]) = childPos.y;
			*reinterpret_cast<float*>(&icon[11]) = childPos.z;
			*reinterpret_cast<float*>(&icon[15]) = childPos.x;
			*reinterpret_cast<float*>(&icon[16]) = childPos.y;
			*reinterpret_cast<float*>(&icon[17]) = childPos.z;
			float& centredX = *reinterpret_cast<float*>(&icon[15]);
			float& centredY = *reinterpret_cast<float*>(&icon[16]);
			centredX = centredX - (sizeB.x - sizeA.x) * 0.5f;
			centredY = centredY - (sizeB.y - sizeA.y) * 0.5f;

			Node* const node8 = (Node*)(uintptr_t)rawNode34(child);
			//  struct+0x08's node is the word after child in the
			//  struct layout used natively (icon[2] link target's
			//  sibling word is read through the struct below).
			Node* const struct8Node = (Node*)(uintptr_t)icon[2];
			(void)struct8Node;
			if (node8)
				((Sprite*)node8)->SetSpriteSize(Vector4f(48.0f, 48.0f, 0.0f, 0.0f));
			Vector4f posA;
			child->GetPos(posA);
			if (node8)
				node8->SetPos(Vector4f(posA.x - 12.0f, posA.y - 12.0f, posA.z, 0.0f));
			icon[0x12] = rawNode34(node8);

			const float textScale66[4] = { 0.66f, 0.66f, 0.0f, 0.0f };
			Node* const node48 = (Node*)(uintptr_t)icon[0x12];
			(void)node48;
			//  The 0x48/0x4C words are filled from the +0x34
			//  chain by the native loop; read them back raw.
			Node* const box48 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)icon + 0x48);
			//  The +0x48 node is a TextBox only when the fragment built one; a
			//  plain Sprite allocation is smaller, so unchecked TextBox calls
			//  write past its end.
			TextBox* const text48 = box48 ? dynamic_cast<TextBox*>(box48) : nullptr;
			if (text48)
				text48->SetTextScale(textScale66);
			Vector4f size48;
			((Sprite*)child)->GetSpriteSize(size48);
			if (box48)
				((Sprite*)box48)->SetSpriteSize(Vector4f(size48.x, size48.y, size48.z, 0.0f));
			Vector4f pos48;
			child->GetPos(pos48);
			Vector4f sizeChild;
			((Sprite*)child)->GetSpriteSize(sizeChild);
			if (box48)
				box48->SetPos(Vector4f(pos48.x, pos48.y + sizeChild.y + 5.0f, pos48.z, 0.0f));
			if (box48)
			{
				const ColorRGB commonColor(ParamFloat(CommonScriptNode, 0x1C8),
				                           ParamFloat(CommonScriptNode, 0x1CC),
				                           ParamFloat(CommonScriptNode, 0x1D0), 0.0f);
				if (text48)
					text48->SetTextColor(commonColor);
			}
			icon[0x13] = rawNode34((Node*)(uintptr_t)icon[0x12]);
			Node* const box4C = (Node*)(uintptr_t)*(const uint32_t*)((const char*)icon + 0x4C);
			if (box48 && box4C)
			{
				Vector4f scale48;
				TextBox* const text4C = dynamic_cast<TextBox*>(box4C);
				if (text48 && text4C)
				{
					text48->GetTextScale(scale48);
					text4C->SetTextScale((const float*)&scale48);
				}
				Vector4f size4C;
				((Sprite*)box48)->GetSpriteSize(size4C);
				((Sprite*)box4C)->SetSpriteSize(Vector4f(size4C.x, size4C.y, size4C.z, 0.0f));
				Vector4f pos4C;
				box48->GetPos(pos4C);
				box4C->SetPos(Vector4f(pos4C.x + 1.0f, pos4C.y + 1.0f, pos4C.z, 0.0f));
				if (text4C)
					text4C->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
			}

			{
				int slot = (int)icon[1];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (thread && thread->HasCallStackRef())
			{
				DeleteIconStruct(icon);
				return;
			}
			{
				int slot = (int)icon[2];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (thread && thread->HasCallStackRef())
			{
				DeleteIconStruct(icon);
				return;
			}
			node->_86B4B0(4);
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[118];
				uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
				uint32_t structWord = (uint32_t)(uintptr_t)icon;
				if (listType)
				{
					int* pp[2] = { (int*)(uintptr_t)structWord, (int*)&listWord };
					listType->PerformOperation(9, pp);
				}
			}
			counter += 1.0f;
			childWord = rawNode34((Node*)(uintptr_t)icon[0x13]);
		}

		{
			int findArgs2[2] = { 0, (int)(uintptr_t)"PowerUp Descr TB" };
			node->FindNode_Impl(findArgs2);
			node->_86B4B0(0xF);
			parameters[0x44 / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
		}
		if (thread && thread->HasCallStackRef())
		{
			DeleteIconStruct(icon);
			return;
		}
		{
			int findArgs2[2] = { 0, (int)(uintptr_t)"PowerUp Descr TB_BG" };
			node->FindNode_Impl(findArgs2);
			node->_86B4B0(0x10);
			parameters[0x48 / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
		}
		if (thread && thread->HasCallStackRef())
		{
			DeleteIconStruct(icon);
			return;
		}
		if (Node* scene = (Node*)node->GetScene())
		{
			int findArgs2[2] = { 0, (int)(uintptr_t)"TextSlots" };
			scene->FindNode_Impl(findArgs2);
			uint32_t textSlotsWord = (uint32_t)findArgs2[0];
			int findArgs3[2] = { 0, (int)(uintptr_t)"HUD_TextSlot" };
			((Node*)(uintptr_t)textSlotsWord)->FindNode_Impl(findArgs3);
			const uint32_t hudSlotWord = (uint32_t)findArgs3[0];
			if (!thread->HasCallStackRef())
			{
				uint32_t bufWord = hudSlotWord;
				if (Node* textBox = ParamNode(node, 0x44))
					textBox->TriggerScript(0x48, 0xD3, (const uint8_t*)&bufWord);
				if (!thread->HasCallStackRef())
				{
					const float textScale66[4] = { 0.66f, 0.66f, 0.0f, 0.0f };
					if (Node* textBox = ParamNode(node, 0x44))
						((TextBox*)textBox)->SetTextScale(textScale66);
					uint32_t bufWord2 = hudSlotWord;
					if (Node* textBoxBg = ParamNode(node, 0x48))
						textBoxBg->TriggerScript(0x48, 0xD3, (const uint8_t*)&bufWord2);
					if (!thread->HasCallStackRef())
					{
						if (Node* textBox = ParamNode(node, 0x44))
						{
							Vector4f scale;
							((TextBox*)textBox)->GetTextScale(scale);
							if (Node* textBoxBg = ParamNode(node, 0x48))
								((TextBox*)textBoxBg)->SetTextScale((const float*)&scale);
						}
						if (Node* textBoxBg = ParamNode(node, 0x48))
							((TextBox*)textBoxBg)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
						ScriptThread::CurrentScriptNode = node;
						Helper_6E8280(thread, nullptr);
						if (outFlag)
							*outFlag = 1;
					}
				}
			}
		}
		DeleteIconStruct(icon);
	}

	//  Purpose: reposition helper @0x6EA580 (called by
	//  State_6EB2D0 as (thread, 0); objdump/REA): positions
	//  params+0x44 at {(Cache80-Cache94)-200, Cache98+92} and
	//  params+0x48 at its pos + {1,1}; journals 4; walks the
	//  list118 elements at params+0x18 (journal 4 bundled):
	//  repositions each element's struct+0x04 node to
	//  {(Cache80-Cache94)-size.x-i*29, Cache98+42}, refreshes
	//  struct+0x24/+0x3C from its pos, recentres +0x3C by
	//  (sizeB-sizeA)*0.5, offsets struct+0x08 by pos-12 and by
	//  pos+size.y+5, copies params+0x48 pos+1 onto the
	//  struct+0x4C node.
	static void Helper_6EA580(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const float cache80 = ParamFloat(CacheScriptNode, 0x80);
		const float cache94 = ParamFloat(CacheScriptNode, 0x94);
		const float cache98 = ParamFloat(CacheScriptNode, 0x98);

		if (Node* textBox = ParamNode(node, 0x44))
		{
			textBox->SetPos(Vector4f((cache80 - cache94) - 200.0f, cache98 + 32.0f + 60.0f, 0.0f, 0.0f));
			Vector4f pos;
			textBox->GetPos(pos);
			if (Node* textBoxBg = ParamNode(node, 0x48))
				textBoxBg->SetPos(Vector4f(pos.x + 1.0f, pos.y + 1.0f, pos.z, 0.0f));
		}
		node->_86B4B0(4);

		const uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
		const int count = List118Count(listWord);
		if (-1 < count - 1)
		{
			for (int i = 0; i <= count - 1; ++i)
			{
				uint32_t* const element = List118Element(listWord, i);
				if (!element)
					continue;
				node->_86B4B0(4);
				Node* const node04 = (Node*)(uintptr_t)element[1];
				Vector4f size;
				if (node04)
					((Sprite*)node04)->GetSpriteSize(size);
				node->_86B4B0(4);
				if (node04)
					node04->SetPos(Vector4f((cache80 - cache94) - size.x - (float)i * 29.0f,
					                        cache98 + 32.0f + 10.0f, 0.0f, 0.0f));
				node->_86B4B0(4);
				node->_86B4B0(4);
				Vector4f pos;
				if (node04)
					node04->GetPos(pos);
				node->_86B4B0(4);
				node->_86B4B0(4);
				*reinterpret_cast<float*>(&element[9]) = pos.x;
				*reinterpret_cast<float*>(&element[10]) = pos.y;
				*reinterpret_cast<float*>(&element[11]) = pos.z;
				*reinterpret_cast<float*>(&element[15]) = pos.x;
				*reinterpret_cast<float*>(&element[16]) = pos.y;
				*reinterpret_cast<float*>(&element[17]) = pos.z;
				node->_86B4B0(4);
				node->_86B4B0(4);
				node->_86B4B0(4);
				node->_86B4B0(4);
				node->_86B4B0(4);
				float& field3Cx = *reinterpret_cast<float*>(&element[15]);
				float& field40y = *reinterpret_cast<float*>(&element[16]);
				field3Cx = field3Cx - (*reinterpret_cast<const float*>(&element[12]) -
				                       *reinterpret_cast<const float*>(&element[6])) * 0.5f;
				node->_86B4B0(4);
				node->_86B4B0(4);
				node->_86B4B0(4);
				node->_86B4B0(4);
				node->_86B4B0(4);
				field40y = field40y - (*reinterpret_cast<const float*>(&element[13]) -
				                       *reinterpret_cast<const float*>(&element[7])) * 0.5f;
				node->_86B4B0(4);
				node->_86B4B0(4);
				Vector4f pos2;
				if (node04)
					node04->GetPos(pos2);
				Node* const node08 = (Node*)(uintptr_t)element[2];
				if (node08)
					node08->SetPos(Vector4f(pos2.x - 12.0f, pos2.y - 12.0f, pos2.z, 0.0f));
				node->_86B4B0(4);
				node->_86B4B0(4);
				Vector4f pos3;
				Vector4f size3;
				if (node04)
				{
					node04->GetPos(pos3);
					((Sprite*)node04)->GetSpriteSize(size3);
				}
				node->_86B4B0(4);
				if (node08)
					node08->SetPos(Vector4f(pos3.x, pos3.y + size3.y + 5.0f, pos3.z, 0.0f));
				node->_86B4B0(4);
				node->_86B4B0(4);
				if (Node* textBoxBg = ParamNode(node, 0x48))
				{
					Vector4f bgPos;
					textBoxBg->GetPos(bgPos);
					if (Node* node4C = (Node*)(uintptr_t)element[0x13])
						node4C->SetPos(Vector4f(bgPos.x + 1.0f, bgPos.y + 1.0f, bgPos.z, 0.0f));
				}
			}
		}
	}

	//  Purpose: configure-icons helper @0x6EC0A0 (called by
	//  State_6EC920 as (thread, 0); objdump/REA): journals 4;
	//  for slotIdx 2..Common+0x1A4-1: TriggerGlobalScript(0x3CF,
	//  {out, slotIdx}) (@0x86A340) on params+0x10; when out
	//  nonzero, journals 4, stamps element[slotWritten].word0 =
	//  slotIdx, journals 4, Cache journal 0x140, TriggerGlobal
	//  0xD0 with the list65 element of Cache+0x580 at slotIdx on
	//  the struct+0x04 node (gated return), journals 4,
	//  CallPropertySetter(0x1A7, 2) (@0x86A6C0) on it, journal
	//  4 x2, SetPos/SetSpriteSize from struct+0x24/+0x18 vecs,
	//  CallPropertySetter(0x28, params+0x30) x2 (journal 4
	//  bundled), poll prop 4 on params+0x10, format its list216
	//  element at slotIdx with "%i" (@0x485E20), SetText on
	//  struct+0x48 (@0x8FD8F0) then ReleaseFormatted, copy
	//  params+0x44's text to struct+0x4C, CallPropertySetter
	//  (0x28, params+0x30) x2 more, enable struct+0x04/+0x08/
	//  +0x48/+0x4C via Helper_62E110 under Common (gated each),
	//  slotWritten++. Tail: journals 4 running, disables the
	//  remaining elements' four nodes via Helper_62E140 under
	//  Common (gated); Helper_6EA2A0 finds the selected index
	//  (journal 3 -> params+0x14); when selected and no saved
	//  ref: journal 4, CallPropertySetter(0x1A7, 2), journal 4,
	//  CallPropertySetter(0x28, params+0x2C) x4 (journal 4
	//  bundled).
	static void Helper_6EC0A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
		Node* const pollNode = ParamNode(node, 0x10);
		int written = 0;

		node->_86B4B0(4);
		const int commonLimit = (int)ParamWord(CommonScriptNode, 0x1A4);
		if (1 < commonLimit - 1)
		{
			for (int slotIdx = 2; slotIdx <= commonLimit - 1; ++slotIdx)
			{
				uint32_t pair[2] = { 0, (uint32_t)slotIdx };
				if (pollNode)
					pollNode->TriggerGlobalScript(0x3CF, pair);
				if (pair[0] != 0)
				{
					node->_86B4B0(4);
					if (uint32_t* const element = List118Element(listWord, written))
						element[0] = (uint32_t)slotIdx;
					node->_86B4B0(4);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x140);
					uint32_t* const element = List118Element(listWord, written);
					Node* const node04 = element ? (Node*)(uintptr_t)element[1] : nullptr;
					const uint32_t listElem = ListPtrWord(ParamNode(CacheScriptNode, 0x580), slotIdx, 65);
					uint32_t listElemWord = listElem;
					if (node04)
						node04->TriggerGlobalScript(0xD0, &listElemWord);
					if (thread->HasCallStackRef())
						return;
					node->_86B4B0(4);
					{
						const int two = 2;
						if (node04)
							node04->CallPropertySetter(0x1A7, &two);
					}
					node->_86B4B0(4);
					node->_86B4B0(4);
					if (element && node04)
					{
						node04->SetPos(Vector4f(
							*reinterpret_cast<const float*>(&element[9]),
							*reinterpret_cast<const float*>(&element[10]),
							*reinterpret_cast<const float*>(&element[11]), 0.0f));
					}
					node->_86B4B0(4);
					node->_86B4B0(4);
					if (element && node04)
					{
						((Sprite*)node04)->SetSpriteSize(Vector4f(
							*reinterpret_cast<const float*>(&element[6]),
							*reinterpret_cast<const float*>(&element[7]),
							*reinterpret_cast<const float*>(&element[8]), 0.0f));
					}
					node->_86B4B0(4);
					{
						const float value = ParamFloat(node, 0x30);
						if (node04)
							node04->CallPropertySetter(0x28, &value);
					}
					node->_86B4B0(4);
					{
						const float value = ParamFloat(node, 0x30);
						if (node04)
							node04->CallPropertySetter(0x28, &value);
					}
					node->_86B4B0(4);
					uint32_t poll4Word = 0;
					PollWord_869E80(pollNode, 4, poll4Word);
					node->_86B4B0(4);
					const uint32_t listValue = ListPtrWord((Node*)(uintptr_t)poll4Word, slotIdx, 216);
					const uint32_t formatted = FormatInt_485E20((int)listValue);
					if (Node* box48 = element ? (Node*)(uintptr_t)element[0x12] : nullptr)
						((TextBox*)box48)->SetText((const char*)(uintptr_t)formatted);
					ReleaseFormatted_4778D0(formatted);
					node->_86B4B0(4);
					node->_86B4B0(4);
					if (Node* box44 = ParamNode(node, 0x44))
					{
						const char* const text = ((TextBox*)box44)->GetText();
						if (Node* box4C = element ? (Node*)(uintptr_t)element[0x13] : nullptr)
							((TextBox*)box4C)->SetText(text);
					}
					node->_86B4B0(4);
					{
						const float value = ParamFloat(node, 0x30);
						if (Node* box48 = element ? (Node*)(uintptr_t)element[0x12] : nullptr)
							box48->CallPropertySetter(0x28, &value);
					}
					node->_86B4B0(4);
					{
						const float value = ParamFloat(node, 0x30);
						if (Node* box4C = element ? (Node*)(uintptr_t)element[0x13] : nullptr)
							box4C->CallPropertySetter(0x28, &value);
					}
					node->_86B4B0(4);
					const int offsets[4] = { 0x1, 0x2, 0x12, 0x13 };
					for (int k = 0; k < 4; ++k)
					{
						node->_86B4B0(4);
						int slot = element ? (int)element[offsets[k]] : 0;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E110(thread, &slot);
						if (thread->HasCallStackRef())
							return;
					}
					++written;
				}
			}
		}

		node->_86B4B0(4);
		const int total = List118Count(listWord);
		if (written < total - 1)
		{
			for (;;)
			{
				uint32_t* const element = List118Element(listWord, written);
				const int offsets[4] = { 0x1, 0x2, 0x12, 0x13 };
				for (int k = 0; k < 4; ++k)
				{
					node->_86B4B0(4);
					int slot = element ? (int)element[offsets[k]] : 0;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
					if (thread->HasCallStackRef())
						return;
				}
				++written;
				node->_86B4B0(4);
				if (!(written < total - 1))
					break;
			}
		}

		ScriptThread::CurrentScriptNode = node;
		int selected = -1;
		Helper_6EA2A0(thread, &selected);
		node->_86B4B0(3);
		parameters[0x14 / sizeof(uint32_t)] = (uint32_t)selected;
		if (!thread->HasCallStackRef() && selected != -1)
		{
			uint32_t* const element = List118Element(listWord, selected);
			node->_86B4B0(4);
			{
				const int two = 2;
				if (element && (Node*)(uintptr_t)element[1])
					((Node*)(uintptr_t)element[1])->CallPropertySetter(0x1A7, &two);
			}
			node->_86B4B0(4);
			for (int k = 0; k < 4; ++k)
			{
				const float value = ParamFloat(node, 0x2C);
				if (element && (Node*)(uintptr_t)element[1])
					((Node*)(uintptr_t)element[1])->CallPropertySetter(0x28, &value);
				node->_86B4B0(4);
			}
		}
	}

	//  Purpose: paired state for method 0x13D (@0x6E8210,
	//  objdump): TriggerGlobalScript(0x399, nullptr)
	//  (@0x86A340) on the current node; tail Decrease.
	static void State_6E8210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x399, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6E9980,
	//  objdump): runs Helper_6E8720 (thread, &outFlag); when
	//  outFlag == 0 journals 0 and zeroes params+0x08; tail
	//  Decrease.
	static void State_6E9980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Helper_6E8720(thread, &outFlag);
		if (outFlag == 0)
		{
			if (node)
				node->_86B4B0(0);
			if (node && node->m_Parameters)
				node->m_Parameters[0x08 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x6E99D0,
	//  objdump): when params+0x08 is set, copies Common's
	//  params+0x84 node's params+0x8C word to params+0x10
	//  (journal 2 first) and pairs Handler_6E81A0 with
	//  Handler_6E8230 phase 0 (@0x48CE10,
	//  GlobalScriptsArray[264] @0xA3BBC4); tail Decrease.
	static void State_6E99D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x08 / sizeof(uint32_t)] != 0)
		{
			uint32_t* const parameters = node->m_Parameters;
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			const uint32_t word8C = common84 ? ParamWord(common84, 0x8C) : 0;
			node->_86B4B0(2);
			parameters[0x10 / sizeof(uint32_t)] = word8C;
			thread->StoreMethodInformation(&Handler_6E81A0, 0, &Handler_6E8230,
			                               node, (Scriptbaked*)GlobalScriptsArray[264]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x396 (@0x6E9A30,
	//  objdump/REA): Handler_6EB420 locals slot3 = 1 -
	//  (params+0x28+RealTimePassed)/params+0x24 after advancing
	//  params+0x28 (journal 8; skipped past the duration);
	//  interpolates both slot structs' +0x04 nodes (SetPos from
	//  +0x24 vec + delta*slot3, SetSpriteSize from +0x18 vec),
	//  CallPropertySetter(0x28, interpolated params+0x2C..+0x30
	//  value alternating with GetScriptEntityPropertyValue on
	//  the struct+0x04 node over +0x04/+0x08/+0x48/+0x4C nodes);
	//  second struct with slot3 flipped (1-slot3). Tail
	//  Decrease.
	static void State_6E9A30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		auto slotF = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(idx));
		};
		auto structWords = [&](int slot) -> uint32_t* {
			return (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(slot);
		};
		auto vecAt = [](const uint32_t* words, int byteOffset) -> Vector4f {
			const float* f = (const float*)((const char*)words + byteOffset);
			return Vector4f(f[0], f[1], f[2], 0.0f);
		};
		auto interpHalf = [&](uint32_t* words) {
			if (!words)
				return;
			Node* const first = (Node*)(uintptr_t)words[1];
			if (first)
			{
				Vector4f pos;
				first->GetPos(pos);
				const Vector4f base24 = vecAt(words, 0x24);
				first->SetPos(Vector4f(base24.x + ParamFloat(node, 0x3C) * slotF(3),
				                       pos.y + ParamFloat(node, 0x40) * slotF(3), base24.z, 0.0f));
				Vector4f pos2;
				first->GetPos(pos2);
				const Vector4f baseSize = vecAt(words, 0x18);
				first->SetPos(Vector4f(base24.x + ParamFloat(node, 0x3C) * slotF(3),
				                       base24.y + ParamFloat(node, 0x40) * slotF(3), pos2.z, 0.0f));
				Vector4f size;
				((Sprite*)first)->GetSpriteSize(size);
				((Sprite*)first)->SetSpriteSize(Vector4f(baseSize.x + ParamFloat(node, 0x34) * slotF(3),
				                                       size.y, baseSize.z, 0.0f));
				Vector4f size2;
				((Sprite*)first)->GetSpriteSize(size2);
				((Sprite*)first)->SetSpriteSize(Vector4f(size2.x,
				                                       baseSize.y + ParamFloat(node, 0x38) * slotF(3),
				                                       baseSize.z, 0.0f));
			}
			float value = (ParamFloat(node, 0x2C) - ParamFloat(node, 0x30)) * slotF(3) + ParamFloat(node, 0x30);
			const int offsets[4] = { 1, 2, 0x12, 0x13 };
			for (int k = 0; k < 4; ++k)
			{
				Node* const target = (Node*)(uintptr_t)words[offsets[k]];
				if (target)
					target->CallPropertySetter(0x28, &value);
				if (k < 3 && first)
					first->GetScriptEntityPropertyValue(0x28, (uint8_t*)&value);
			}
		};

		node->_86B4B0(8);
		const float advanced = ParamFloat(node, 0x28) + Scene::RealTimePassed;
		SetParamFloat(node, 0x28, advanced);
		if (advanced <= ParamFloat(node, 0x24))
		{
			const float period = ParamFloat(node, 0x24);
			slotF(3) = (period != 0.0f) ? (1.0f - advanced / period) : 0.0f;
			interpHalf(structWords(1));
			slotF(3) = 1.0f - slotF(3);
			interpHalf(structWords(2));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6EB2D0,
	//  objdump): runs Helper_6EA580 (thread, 0); when no saved
	//  callstack ref remains, TriggerGlobalScript(0x461,
	//  nullptr) on params+0x0C; tail Decrease.
	static void State_6EB2D0(ScriptThread* thread, void*)
	{
		Helper_6EA580(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			if (Node* target = ParamNode(ScriptThread::CurrentScriptNode, 0x0C))
				target->TriggerGlobalScript(0x461, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: gate thread handler @0x6EB310 (thread handler
	//  for methods 0x11F/0x399/0x3E3/0x48F; jump table @0x6EB3B4
	//  states 0..3; objdump): state 0 polls property 6
	//  (@0x869E80) on params+0x10; when zero runs Helper_6EA3A0
	//  (thread, 0) then gate(1); states 1 gate(1), 2/3 gate(3);
	//  gate -1 releases via PopFromCallstack, gate 1 returns.
	//  Tail: state 2, SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_6EB310(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		auto gate = [&](const int words) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return false;
			}
			return result != 1;
		};
		auto sleepTail = [&]() {
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->CurrentStackState())
		{
		case 0:
		{
			uint32_t pollWord = 0;
			PollWord_869E80(ParamNode(node, 0x10), 6, pollWord);
			if (pollWord != 0)
			{
				sleepTail();
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_6EA3A0(thread, nullptr);
			if (!gate(1))
				return;
			sleepTail();
			return;
		}
		case 1:
			if (!gate(1))
				return;
			sleepTail();
			return;
		case 2:
		case 3:
			if (!gate(3))
				return;
			sleepTail();
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x11F (@0x6EB3D0,
	//  objdump): installs (Handler_6EB310, Handler_6E8230)
	//  phase -1 (@0x48CDF0, GlobalScriptsArray[264]); tail
	//  Decrease.
	static void State_6EB3D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6EB310, -1, &Handler_6E8230,
		                               node, (Scriptbaked*)GlobalScriptsArray[264]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3E3 (@0x6EB400,
	//  objdump): runs Helper_6EA3A0 (thread, 0); tail Decrease.
	static void State_6EB400(ScriptThread* thread, void*)
	{
		Helper_6EA3A0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: icon animation thread handler @0x6EB420 (thread
	//  handler for methods 0x396/0x48E; 4 locals slot0=int
	//  index, slot1/2=icon structs, slot3=float; states 0..14;
	//  objdump/REA): state 0 AdjustStackSize(4), ReturnNew
	//  slots 1/2; when slot0 != -1 clones element[slot0] into
	//  slot1, SetPos/SetSpriteSize its +0x04 node from
	//  +0x24/+0x18 vecs, CallPropertySetter(0x28, params+0x30)
	//  x4 on its four nodes. slot0 = params+0x14 bits;
	//  Helper_6EA2A0 finds the selected index (journal 3 ->
	//  params+0x14). Gate(1): same index selected -> x4
	//  CallPropertySetter(0x28, params+0x2C) (journal 4 bundled),
	//  Helper_62E140(params+0x44) under Common. Gate(2):
	//  Helper_62E140(params+0x48). Gate(3): install
	//  (Handler_6EB420, nullptr) phase -1. Gate(4) body:
	//  slot0 set -> clone element[slot0] into slot1, x2
	//  setters (params+0x2C), SetPos(+0x3C)/SetSpriteSize
	//  (+0x30), x2 setters (params+0x30), deltas params+0x3C/
	//  +0x40/+0x34/+0x38 = struct (+0x3C-+0x24) /
	//  (+0x40-+0x28) / (+0x30-+0x18) / (+0x34-+0x1C) (journals
	//  0xD/0xE/0xB/0xC). params+0x14 == -1: disable params+0x44/
	//  +0x48 (gates 5/6), install stop pair (gate 7). Else
	//  clones element[params+0x14] into slot2 with the same
	//  SetPos/SetSpriteSize/setters from +0x24/+0x18.
	//  Sends -19 {100, 1.0f} (@0x869E60) to
	//  ParamNode(ParamNode(Cache,0x254),0x3C). Gate(8):
	//  Cache+0x254 chain params+0x38 node params+4 set ->
	//  state 13 + SetSleepTime(-1). Gate(12): TriggerGlobal
	//  0x396 on the node. Gate(9): journal 6, params+0x20 +=
	//  RealTimePassed; timer done (params+0x1C <= elapsed) ->
	//  TriggerGlobal 0x48E, gate(10). State 11 + frame wait.
	//  States 13/14 gate(14) into release; release Deletes
	//  slots 1/2, drops 4 stack words, PopFromCallstack.
	static void Handler_6EB420(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
		auto releaseTail = [&]() {
			DeleteIconStruct((uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1));
			DeleteIconStruct((uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2));
			for (int i = 0; i < 4; ++i)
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
			return (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(slot);
		};
		auto vecAt = [](const uint32_t* words, int byteOffset) -> Vector4f {
			const float* f = (const float*)((const char*)words + byteOffset);
			return Vector4f(f[0], f[1], f[2], 0.0f);
		};
		auto setProp4 = [&](uint32_t* words, float value) {
			const int offsets[4] = { 1, 2, 0x12, 0x13 };
			for (int k = 0; k < 4; ++k)
			{
				if (Node* target = (Node*)(uintptr_t)words[offsets[k]])
					target->CallPropertySetter(0x28, &value);
			}
		};
		auto cloneIntoSlot = [&](int slot, int index) {
			uint32_t* const cloned = CloneIconStruct(List118Element(listWord, index));
			DeleteIconStruct(structAt(slot));
			thread->CurrentLocalSlot(slot) = (int)(uintptr_t)cloned;
		};

		int phase = thread->CurrentStackState();
		if (phase == 0)
		{
			thread->AdjustStackSize(4);
			thread->CurrentLocalSlot(1) = (int)(uintptr_t)NewIconStruct();
			thread->CurrentLocalSlot(2) = (int)(uintptr_t)NewIconStruct();
			if (thread->CurrentLocalSlot(0) != -1)
			{
				node->_86B4B0(4);
				cloneIntoSlot(1, thread->CurrentLocalSlot(0));
				uint32_t* const words = structAt(1);
				if (words)
				{
					if (Node* first = (Node*)(uintptr_t)words[1])
					{
						first->SetPos(vecAt(words, 0x24));
						((Sprite*)first)->SetSpriteSize(vecAt(words, 0x18));
					}
					setProp4(words, ParamFloat(node, 0x30));
				}
			}
			thread->CurrentLocalSlot(0) = (int)parameters[0x14 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = node;
			int selected = -1;
			Helper_6EA2A0(thread, &selected);
			node->_86B4B0(3);
			parameters[0x14 / sizeof(uint32_t)] = (uint32_t)selected;
			phase = 1;
		}

		switch (phase)
		{
		case 1:
			if (!gate(1))
				return;
			if (thread->CurrentLocalSlot(0) == (int)parameters[0x14 / sizeof(uint32_t)] &&
			    parameters[0x14 / sizeof(uint32_t)] != (uint32_t)-1)
			{
				for (int k = 0; k < 4; ++k)
				{
					node->_86B4B0(4);
					const float value = ParamFloat(node, 0x2C);
					if (uint32_t* const words = structAt(1))
					{
						const int offsets[4] = { 1, 2, 0x12, 0x13 };
						if (Node* target = (Node*)(uintptr_t)words[offsets[k]])
							target->CallPropertySetter(0x28, &value);
					}
				}
				int slot = (int)parameters[0x44 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			phase = 2;
			// fallthrough
		case 2:
			if (!gate(2))
				return;
			{
				int slot = (int)parameters[0x48 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			phase = 3;
			// fallthrough
		case 3:
			if (!gate(3))
				return;
			thread->StoreMethodInformation(&Handler_6EB420, -1, nullptr, node, nullptr);
			phase = 4;
			// fallthrough
		case 4:
			if (!gate(4))
				return;
			break;
		case 5:
			if (!gate(5))
				return;
			{
				int slot = (int)parameters[0x48 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			phase = 6;
			// fallthrough
		case 6:
			if (!gate(6))
				return;
			thread->StoreMethodInformation(&Handler_6EB420, -1, nullptr, node, nullptr);
			phase = 7;
			// fallthrough
		case 7:
			if (!gate(7))
				return;
			break;
		case 8:
			if (!gate(8))
				return;
			break;
		case 9:
			if (!gate(9))
				return;
			break;
		case 10:
			if (!gate(10))
				return;
			break;
		case 11:
		case 12:
			if (!gate(12))
				return;
			node->TriggerGlobalScript(0x396, nullptr);
			phase = 9;
			break;
		case 13:
		case 14:
			if (!gate(14))
				return;
			releaseTail();
			return;
		default:
			releaseTail();
			return;
		}

		if (phase == 8 || phase == 9 || phase == 10)
		{
			//  Re-entry at gate 8 falls through to the cache
			//  chain check below; gates 9/10 continue at the
			//  timer section.
			if (phase != 8)
				goto timerSection;
		}
		if (phase == 4 || phase == 7)
		{
			if (thread->CurrentLocalSlot(0) != -1)
			{
				node->_86B4B0(4);
				cloneIntoSlot(1, thread->CurrentLocalSlot(0));
				uint32_t* const words = structAt(1);
				if (words)
				{
					const float topValue = ParamFloat(node, 0x2C);
					if (Node* first = (Node*)(uintptr_t)words[1])
						first->CallPropertySetter(0x28, &topValue);
					if (Node* second = (Node*)(uintptr_t)words[2])
						second->CallPropertySetter(0x28, &topValue);
					if (Node* first = (Node*)(uintptr_t)words[1])
					{
						first->SetPos(vecAt(words, 0x3C));
						((Sprite*)first)->SetSpriteSize(vecAt(words, 0x30));
					}
					const float bottomValue = ParamFloat(node, 0x30);
					if (Node* first = (Node*)(uintptr_t)words[1])
						first->CallPropertySetter(0x28, &bottomValue);
					if (Node* second = (Node*)(uintptr_t)words[2])
						second->CallPropertySetter(0x28, &bottomValue);
					node->_86B4B0(0xD);
					SetParamFloat(node, 0x3C,
					              *reinterpret_cast<const float*>(&words[15]) -
					              *reinterpret_cast<const float*>(&words[9]));
					node->_86B4B0(0xE);
					SetParamFloat(node, 0x40,
					              *reinterpret_cast<const float*>(&words[16]) -
					              *reinterpret_cast<const float*>(&words[10]));
					node->_86B4B0(0xB);
					SetParamFloat(node, 0x34,
					              *reinterpret_cast<const float*>(&words[12]) -
					              *reinterpret_cast<const float*>(&words[6]));
					node->_86B4B0(0xC);
					SetParamFloat(node, 0x38,
					              *reinterpret_cast<const float*>(&words[13]) -
					              *reinterpret_cast<const float*>(&words[7]));
				}
			}
			if ((int)parameters[0x14 / sizeof(uint32_t)] == -1)
			{
				{
					int slot = (int)parameters[0x44 / sizeof(uint32_t)];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (!gate(5))
					return;
				{
					int slot = (int)parameters[0x48 / sizeof(uint32_t)];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (!gate(6))
					return;
				thread->StoreMethodInformation(&Handler_6EB420, -1, nullptr, node, nullptr);
				if (!gate(7))
					return;
			}
			else
			{
				node->_86B4B0(4);
				cloneIntoSlot(2, (int)parameters[0x14 / sizeof(uint32_t)]);
				uint32_t* const words = structAt(2);
				if (words)
				{
					const float value = ParamFloat(node, 0x30);
					if (Node* first = (Node*)(uintptr_t)words[1])
						first->CallPropertySetter(0x28, &value);
					if (Node* second = (Node*)(uintptr_t)words[2])
						second->CallPropertySetter(0x28, &value);
					if (Node* first = (Node*)(uintptr_t)words[1])
					{
						first->SetPos(vecAt(words, 0x24));
						((Sprite*)first)->SetSpriteSize(vecAt(words, 0x18));
					}
					if (Node* first = (Node*)(uintptr_t)words[1])
						first->CallPropertySetter(0x28, &value);
					if (Node* second = (Node*)(uintptr_t)words[2])
						second->CallPropertySetter(0x28, &value);
				}
			}
			{
				const float oneValue = 1.0f;
				uint32_t buf[2] = { 100, *reinterpret_cast<const uint32_t*>(&oneValue) };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -19, buf);
			}
			if (!gate(8))
				return;
		}

		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const chain38 = cache254 ? ParamNode(cache254, 0x38) : nullptr;
			if (chain38 && chain38->m_Parameters &&
			    chain38->m_Parameters[0x04 / sizeof(uint32_t)] != 0)
			{
				thread->SetCurrentStackState(13);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
		node->TriggerGlobalScript(0x396, nullptr);
		if (!gate(9))
			return;

	timerSection:
		node->_86B4B0(6);
		SetParamFloat(node, 0x20, ParamFloat(node, 0x20) + Scene::RealTimePassed);
		if (ParamFloat(node, 0x1C) <= ParamFloat(node, 0x20))
		{
			node->TriggerGlobalScript(0x48E, nullptr);
			if (!gate(10))
				return;
		}
		thread->SetCurrentStackState(11);
		FrameWaitTail(thread);
	}

	//  Purpose: icon zoom local @0x6ECB30 (installed by
	//  State_6ED3F0 with Handler_6EB420; 4 locals slot0=timer
	//  duration 0.1, slot1=countdown, slot2=icon struct,
	//  slot3=ratio; objdump/REA): state 0 AdjustStackSize(4),
	//  ReturnNew slot2, slot0 = 0.1; params+0x14 == -1 runs
	//  Helper_6EC0A0 then gate(1)/StoreMethodInformation
	//  (Local_6ECB30, nullptr) phase -1 / gate(2) into the
	//  clone segment. Clone segment: journal 4, clone
	//  element[params+0x14] into slot2, deltas params+0x3C/
	//  +0x40/+0x34/+0x38 (journals 0xD/0xE/0xB/0xC), slot1 =
	//  slot0. States 1 gate(1), 2 gate(2) into clone, 3/4
	//  gate(4) into the countdown. Countdown > 0: ratio =
	//  slot1/slot0, SetPos/SetSpriteSize the slot2 struct's
	//  +0x04 node interpolated (params deltas from +0x24/+0x18
	//  bases, GetPos @0x483620 / GetSpriteSize @0x5422D0),
	//  slot1 -= RealTimePassed, state 3 + frame wait. Expired:
	//  final SetPos/SetSpriteSize at the struct bases, release
	//  (Delete slot2, drop 4, PopFromCallstack).
	static void Local_6ECB30(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x18 / sizeof(uint32_t)];
		auto slotF = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(idx));
		};
		auto releaseTail = [&]() {
			DeleteIconStruct((uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2));
			for (int i = 0; i < 4; ++i)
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
		auto words2 = [&]() -> uint32_t* {
			return (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2);
		};
		auto vecAt = [](const uint32_t* words, int byteOffset) -> Vector4f {
			const float* f = (const float*)((const char*)words + byteOffset);
			return Vector4f(f[0], f[1], f[2], 0.0f);
		};

		int phase = thread->CurrentStackState();
		if (phase == 0)
		{
			thread->AdjustStackSize(4);
			thread->CurrentLocalSlot(2) = (int)(uintptr_t)NewIconStruct();
			slotF(0) = 0.1f;
			if ((int)parameters[0x14 / sizeof(uint32_t)] == -1)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6EC0A0(thread, nullptr);
				if (!gate(1))
					return;
				thread->StoreMethodInformation(&Local_6ECB30, -1, nullptr, node, nullptr);
				if (!gate(2))
					return;
			}
			phase = 2;
		}
		else if (phase == 1)
		{
			if (!gate(1))
				return;
			thread->StoreMethodInformation(&Local_6ECB30, -1, nullptr, node, nullptr);
			phase = 2;
		}
		else if (phase == 2)
		{
			if (!gate(2))
				return;
		}
		else if (phase == 3 || phase == 4)
		{
			if (!gate(4))
				return;
			phase = 4;
		}
		else
		{
			releaseTail();
			return;
		}

		if (phase == 2)
		{
			node->_86B4B0(4);
			uint32_t* const cloned = CloneIconStruct(
				List118Element(listWord, (int)parameters[0x14 / sizeof(uint32_t)]));
			DeleteIconStruct(words2());
			thread->CurrentLocalSlot(2) = (int)(uintptr_t)cloned;
			uint32_t* const words = words2();
			if (words)
			{
				node->_86B4B0(0xD);
				SetParamFloat(node, 0x3C,
				              *reinterpret_cast<const float*>(&words[15]) -
				              *reinterpret_cast<const float*>(&words[9]));
				node->_86B4B0(0xE);
				SetParamFloat(node, 0x40,
				              *reinterpret_cast<const float*>(&words[16]) -
				              *reinterpret_cast<const float*>(&words[10]));
				node->_86B4B0(0xB);
				SetParamFloat(node, 0x34,
				              *reinterpret_cast<const float*>(&words[12]) -
				              *reinterpret_cast<const float*>(&words[6]));
				node->_86B4B0(0xC);
				SetParamFloat(node, 0x38,
				              *reinterpret_cast<const float*>(&words[13]) -
				              *reinterpret_cast<const float*>(&words[7]));
			}
			slotF(1) = slotF(0);
			phase = 4;
		}

		if (slotF(1) > 0.0f)
		{
			slotF(3) = (slotF(0) != 0.0f) ? slotF(1) / slotF(0) : 0.0f;
			uint32_t* const words = words2();
			if (words)
			{
				Node* const first = (Node*)(uintptr_t)words[1];
				if (first)
				{
					Vector4f pos;
					first->GetPos(pos);
					const Vector4f base24 = vecAt(words, 0x24);
					first->SetPos(Vector4f(base24.x + ParamFloat(node, 0x3C) * slotF(3),
					                       pos.y + ParamFloat(node, 0x40) * slotF(3), base24.z, 0.0f));
					Vector4f pos2;
					first->GetPos(pos2);
					const Vector4f baseSize = vecAt(words, 0x18);
					first->SetPos(Vector4f(base24.x + ParamFloat(node, 0x3C) * slotF(3),
					                       base24.y + ParamFloat(node, 0x40) * slotF(3), pos2.z, 0.0f));
					Vector4f size;
					((Sprite*)first)->GetSpriteSize(size);
					((Sprite*)first)->SetSpriteSize(Vector4f(baseSize.x + ParamFloat(node, 0x34) * slotF(3),
					                                       size.y, baseSize.z, 0.0f));
					Vector4f size2;
					((Sprite*)first)->GetSpriteSize(size2);
					((Sprite*)first)->SetSpriteSize(Vector4f(size2.x,
					                                       baseSize.y + ParamFloat(node, 0x38) * slotF(3),
					                                       baseSize.z, 0.0f));
				}
			}
			slotF(1) = slotF(1) - Scene::RealTimePassed;
			thread->SetCurrentStackState(3);
			FrameWaitTail(thread);
			return;
		}

		if (uint32_t* const words = words2())
		{
			if (Node* first = (Node*)(uintptr_t)words[1])
			{
				first->SetPos(vecAt(words, 0x24));
				((Sprite*)first)->SetSpriteSize(vecAt(words, 0x18));
			}
		}
		releaseTail();
	}

	//  Purpose: paired state for method 0x11E (@0x6EC8F0,
	//  objdump): installs (Handler_6E8230, Handler_6EB310)
	//  phase -1 (@0x48CDF0, GlobalScriptsArray[264]); tail
	//  Decrease.
	static void State_6EC8F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6E8230, -1, &Handler_6EB310,
		                               node, (Scriptbaked*)GlobalScriptsArray[264]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x399 (@0x6EC920,
	//  objdump): TriggerGlobalScript(0x22D, nullptr) on
	//  params+0x0C (gated into the Decrease tail); polls
	//  property 4 on Common params+0x84 node's params+0x58
	//  node (@0x869E80); when zero and Cache params+0x254
	//  node's params+0x2C node's params+0x168 is zero runs
	//  Helper_6EC0A0, otherwise Helper_6EA3A0; tail Decrease.
	static void State_6EC920(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* target = ParamNode(node, 0x0C))
			target->TriggerGlobalScript(0x22D, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58), 4, pollWord);
		bool useConfigure = false;
		if (pollWord == 0)
		{
			Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
			const uint32_t word168 = chain ? ParamWord(chain, 0x168) : 0;
			useConfigure = word168 == 0;
		}
		ScriptThread::CurrentScriptNode = node;
		if (useConfigure)
			Helper_6EC0A0(thread, nullptr);
		else
			Helper_6EA3A0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x48F (@0x6EC9D0,
	//  objdump): journals 6, zeroes params+0x20 (float),
	//  journals 8, zeroes params+0x28; polls prop 0 on the
	//  Cache params+0x264 -> +0x10 chain node, TriggerGlobal
	//  0x48D on its result (gated); when Cache+0x254 chain
	//  params+0x38 node's params+4 is set: journal 0x11, poll
	//  prop 6 on params+0x10, SetTextSlotIndex (@0x60FA50) of
	//  the list216 element of params+0x4C on params+0x44 and
	//  the extracted sign field of params+0x44+0xD8 on
	//  params+0x48, enables both via Helper_62E110 under
	//  Common (gated each); installs (Handler_6EB310,
	//  Handler_6EB420) phase 0 (GlobalScriptsArray[264]);
	//  tail Decrease.
	static void State_6EC9D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(6);
		SetParamFloat(node, 0x20, 0.0f);
		node->_86B4B0(8);
		SetParamFloat(node, 0x28, 0.0f);

		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 0, pollWord);
		if (Node* pollNode = (Node*)(uintptr_t)pollWord)
			pollNode->TriggerGlobalScript(0x48D, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const chain38 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x38);
		const bool chainSet = chain38 && chain38->m_Parameters &&
		                      chain38->m_Parameters[0x04 / sizeof(uint32_t)] != 0;
		if (chainSet)
		{
			node->_86B4B0(0x11);
			uint32_t poll6 = 0;
			PollWord_869E80(ParamNode(node, 0x10), 6, poll6);
			const uint32_t textIndex = ListPtrWord(ParamNode(node, 0x4C), (int)poll6, 216);
			if (Node* textNode = ParamNode(node, 0x44))
				((TextBox*)textNode)->SetTextSlotIndex((int)textIndex);
			int extracted = 0;
			if (Node* textNode44 = ParamNode(node, 0x44))
			{
				const int32_t word = (int32_t)*(const uint32_t*)((const char*)textNode44 + 0xD8);
				extracted = (int)((word << 5) >> 21);
			}
			if (Node* textNode = ParamNode(node, 0x48))
				((TextBox*)textNode)->SetTextSlotIndex(extracted);
			{
				int slot = (int)parameters[0x44 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			{
				int slot = (int)parameters[0x48 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_6EB310, 0, &Handler_6EB420,
		                               node, (Scriptbaked*)GlobalScriptsArray[264]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x48E (@0x6ED3F0,
	//  objdump): Handler_6EB420 locals slot1/slot0 structs --
	//  SetPos of slot1's +0x04 node from its +0x24 vec,
	//  SetSpriteSize from its +0x18 vec, CallPropertySetter
	//  (0x28, params+0x30) on its +0x04/+0x08 nodes,
	//  Helper_62E140(params+0x44/+0x48) under Common (gated
	//  each), install (Handler_6EB420, Local_6ECB30) phase -1
	//  (GlobalScriptsArray[264]); tail Decrease.
	static void State_6ED3F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const words = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		if (words)
		{
			auto vecAt = [](const uint32_t* w, int byteOffset) -> Vector4f {
				const float* f = (const float*)((const char*)w + byteOffset);
				return Vector4f(f[0], f[1], f[2], 0.0f);
			};
			const float value = ParamFloat(node, 0x30);
			if (Node* first = (Node*)(uintptr_t)words[1])
			{
				first->SetPos(vecAt(words, 0x24));
				((Sprite*)first)->SetSpriteSize(vecAt(words, 0x18));
				first->CallPropertySetter(0x28, &value);
			}
			if (Node* second = (Node*)(uintptr_t)words[2])
				second->CallPropertySetter(0x28, &value);
		}
		{
			int slot = (int)parameters[0x44 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int slot = (int)parameters[0x48 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_6EB420, -1, &Local_6ECB30,
			                               node, (Scriptbaked*)GlobalScriptsArray[264]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_power_up", "Node", false, true);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0xef6, nullptr, 0);
		inst->AddMember(0xd67, nullptr, 0);
		inst->AddMember(0xef7, nullptr, 0);
		inst->AddMember(0xef8, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0xefa, nullptr, 0);
		inst->AddMember(0xefb, nullptr, 0);
		inst->AddMember(0xefc, nullptr, 0);
		inst->AddMember(0xefd, nullptr, 0);
		inst->AddMember(0xefe, nullptr, 0);
		inst->AddMember(0xeff, nullptr, 0);
		inst->AddMember(0xf00, nullptr, 0);
		inst->AddMember(0xf01, nullptr, 0);
		inst->AddMember(0xf02, nullptr, 0);
		inst->AddMember(0xf03, nullptr, 0);
		inst->AddMember(0xf04, nullptr, 0);
		inst->AddMember(0xf05, nullptr, 0);
		inst->AddMember(0xf06, (char*)"0", 0);
		inst->AddMember(0xf07, (char*)"0", 0);
		inst->AddMember(0xf08, (char*)"0", 0);
		inst->AddMember(0xf09, (char*)"0", 0);
		inst->AddMember(0xf0a, (char*)"0", 0);
		inst->AddMember(0xf0b, (char*)"0", 0);
		inst->AddMember(0xf0c, (char*)"0", 0);
		inst->AddMember(0xf0d, (char*)"0", 0);
		inst->AddMember(0xf0e, (char*)"0", 0);
		inst->AddMember(0xf0f, (char*)"0", 0);
		inst->AddMember(0xf10, (char*)"0", 0);
		inst->AddMember(0xf11, (char*)"0", 0);
		inst->SetField60(&Handler_6E81A0);
		inst->AddMethod(0x11e, &Handler_6E8230, &State_6EC8F0);
		inst->AddMethod(0x11f, &Handler_6EB310, &State_6EB3D0);
		inst->AddMethod(0x13a, &Handler_6E81A0, &State_6E9980);
		inst->AddMethod(0x13b, &Handler_6E81A0, &State_6E99D0);
		inst->AddMethod(0x13d, &Handler_6E81A0, &State_6E8210);
		inst->AddMethod(0x396, &Handler_6EB420, &State_6E9A30);
		inst->AddMethod(0x399, &Handler_6EB310, &State_6EC920);
		inst->AddMethod(0x3e3, &Handler_6EB310, &State_6EB400);
		inst->AddMethod(0x461, &Handler_6E81A0, &State_6EB2D0);
		inst->AddMethod(0x48e, &Handler_6EB420, &State_6ED3F0);
		inst->AddMethod(0x48f, &Handler_6EB310, &State_6EC9D0);
		inst->AddLocal(&Handler_6E81A0, nullptr);
		inst->AddLocal(&Handler_6E8230, nullptr);
		inst->AddLocal(&Handler_6EB310, nullptr);
		inst->AddLocal(&Handler_6EB420, tINTEGER);
		inst->AddLocal(&Handler_6EB420, (DataType*)GlobalScriptsArray[406]);
		inst->AddLocal(&Handler_6EB420, (DataType*)GlobalScriptsArray[406]);
		inst->AddLocal(&Handler_6EB420, tNUMBER);
		inst->AddLocal(&Local_6ECB30, tNUMBER);
		inst->AddLocal(&Local_6ECB30, tNUMBER);
		inst->AddLocal(&Local_6ECB30, (DataType*)GlobalScriptsArray[406]);
		inst->AddLocal(&Local_6ECB30, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_power_up::Create();
