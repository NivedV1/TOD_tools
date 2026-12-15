//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x709710, Handler_708B20 @0x708B20 (field_60; methods
//    0x13A/0x341/0x45F), Handler_708C20 @0x708C20 (method 0x460
//    sleep/install local), Handler_708CC0 @0x708CC0 (method 0x460
//    bounce local), State_708B90 @0x708B90 (0x341),
//    State_708BE0 @0x708BE0 (0x45F), State_709330 @0x709330 (0x460),
//    State_7095C0 @0x7095C0 (0x13A), State_709650 @0x709650 (0x460).
//
//  HUD text bouncer: Handler_708C20 allocates one s_genericres
//  slot (GlobalScriptsArray[131] @0xA3B9B0); State_709650 fills it
//  with {textbox1, textbox2, duration, start, end, flag} and
//  pushes it onto the GlobalScriptsArray[158] (@0xA3BA1C) list at
//  params+0x08; Handler_708CC0 walks that list each frame,
//  shrinking/growing each textbox pair's text scale toward its
//  start/end values. Install script is GlobalScriptsArray[37]
//  (@0xA3B838). Null guards are port-side; native dereferences
//  directly.
class HUD_text_bouncer : public Scriptbaked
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

	//  Purpose: frame-wait tail (native @0x7092EB block): wait on
	//  Scene::TotalFrames + 1 (@A3DCE4) when scene-time synced,
	//  else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: s_genericres slot ReturnNew (@0x87AE70 on
	//  GlobalScriptsArray[131]): allocate a zeroed buffer for the
	//  bouncer struct {textbox1, textbox2, duration, start, end,
	//  flag} (6 words; repo StructType has no ReturnNew override,
	//  camera_sound_ctrl GenericResReturnNew precedent widened).
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[6]();
	}

	//  Purpose: s_genericres slot Delete (@0x87AE10): free the
	//  buffer; native does not null the slot, the port zeroes it
	//  (frame is dead / slot is reassigned next).
	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: clone one bouncer struct element (@0x87AD80 on
	//  GlobalScriptsArray[131], called with the element struct
	//  pointer in a temp): allocate a fresh 6-word buffer copying
	//  the source struct and return its pointer (delete-then-
	//  assign shape of Handler_708CC0/State_709330).
	static uint32_t* CloneBouncerStruct(const uint32_t* src)
	{
		uint32_t* buf = new uint32_t[6]();
		if (src)
		{
			for (int i = 0; i < 6; ++i)
				buf[i] = src[i];
		}
		return buf;
	}

	//  Purpose: element count of the GlobalScriptsArray[158] list
	//  at listWord (native *(list+8) / *(Global158+0x24) idiv
	//  pattern @0x708D6C): vector byte size word over the type's
	//  stride word.
	static int List158Count(uint32_t listWord)
	{
		if (!GlobalScriptsArray[158] || listWord < 0x1000000)
			return 0;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[158];
		const uint32_t stride = listObject[0x24 / sizeof(uint32_t)];
		if (stride == 0)
			return 0;
		const uint32_t sizeBytes = *(const uint32_t*)((const char*)(uintptr_t)listWord + 8);
		return (int)(sizeBytes / stride);
	}

	//  Purpose: element struct pointer of the GlobalScriptsArray
	//  [158] list at listWord for index (native [[list+4]+4]
	//  [stride*index] pattern @0x708DB8, HUD_reward_power_up
	//  List65PtrElement precedent with global 158).
	static uint32_t* List158Element(uint32_t listWord, int index)
	{
		if (!GlobalScriptsArray[158] || listWord < 0x1000000)
			return nullptr;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[158];
		const uint32_t stride = listObject[0x24 / sizeof(uint32_t)];
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)((const char*)(uintptr_t)listWord + 4);
		if (!p1)
			return nullptr;
		const uint32_t* const base = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if (!base)
			return nullptr;
		return (uint32_t*)(uintptr_t)base[stride * (uint32_t)index];
	}

	//  Purpose: clear the GlobalScriptsArray[158] list at
	//  listWord (native PerformOperation(3) vtable call
	//  @0x708BAB, repo op3 pointer-array convention).
	static void List158Clear(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[158];
		if (!listType)
			return;
		int* pp[1] = { (int*)&listWord };
		listType->PerformOperation(3, pp);
	}

	//  Purpose: push one bouncer struct pointer onto the
	//  GlobalScriptsArray[158] list at listWord (native
	//  PerformOperation(9, {structPtr, list}) @0x7096C9 shape).
	static void List158Push(uint32_t structPtr, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[158];
		if (!listType)
			return;
		int* pp[2] = { (int*)(uintptr_t)structPtr, (int*)&listWord };
		listType->PerformOperation(9, pp);
	}

	//  Purpose: erase index from the GlobalScriptsArray[158] list
	//  at listWord (native PerformOperation(4, {idx, list})
	//  @0x709012 shape, repo op4 pointer-array convention).
	static void List158Erase(int index, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[158];
		if (!listType)
			return;
		int* pp[2] = { &index, (int*)&listWord };
		listType->PerformOperation(4, pp);
	}

	//  Purpose: assign one element of the GlobalScriptsArray[158]
	//  list at listWord (native PerformOperation(11,
	//  {idx, structPtr, list}) @0x7092C3 shape).
	static void List158Assign(int index, uint32_t structPtr, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[158];
		if (!listType)
			return;
		int* pp[3] = { &index, (int*)(uintptr_t)structPtr, (int*)&listWord };
		listType->PerformOperation(11, pp);
	}

	//  Purpose: park thread handler @0x708B20 (field_60; thread
	//  handler for methods 0x13A/0x341/0x45F; objdump): state 0
	//  falls into the park epilogue, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases via PopFromCallstack @0x48E470, 1
	//  returns), any other state releases. Epilogue: state 1,
	//  Sleeping set / SleepRealTime cleared, GetSceneTime read,
	//  sleep deadline -1.
	static void Handler_708B20(ScriptThread* thread)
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

	//  Purpose: sleep/install thread handler @0x708C20 (thread
	//  handler for method 0x460; 1 genericres local; objdump):
	//  state 0 AdjustStackSize(1), ReturnNew slot0 (@0x87AE70),
	//  state 1, SetSleepTime(-1.0f, false) (@0x48F2E0); states 1/2
	//  gate(2) (result 1 plain-returns); gate -1 and any other
	//  state Delete slot0 (@0x87AE10), drop 1 stack word and
	//  PopFromCallstack (@0x48E470).
	static void Handler_708C20(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			GenericResReturnNew(thread->CurrentLocalSlot(0));
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					break;
				if (result == 1)
					return;
			}
			break;
		default:
			break;
		}
		GenericResDelete(thread->CurrentLocalSlot(0));
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: text-bounce thread handler @0x708CC0 (thread
	//  handler for method 0x460; 6 locals: idx, unused, scratch
	//  float, three genericres structs; jump table @0x709320
	//  states 0..3, objdump): state 0 AdjustStackSize(6),
	//  ReturnNew slots 3/4/5, then the count check. Loop head
	//  (states 1/2 gate(2) into it): journal 1 on the node; when
	//  idx < list158 count, clone element idx into slot3
	//  (Delete old, @0x87AD80). Growing (struct+0x14 != 0): scale
	//  = GetTextScale(textbox1) (@0x8FD1C0); scratch =
	//  scale.x + struct.duration*RealTimePassed; SetTextScale
	//  (textbox1, {scratch,scratch,1,0}) (@0x8FD200); mirror to
	//  textbox2 when set; when scale.x >= struct.end, clamp to
	//  {end,end,1,0} (mirrored), clear struct+0x14, journal 1,
	//  List158Assign(idx, slot3). Shrinking: scratch =
	//  scale.x - struct.duration*RealTimePassed, same publish;
	//  when struct.start >= scale.x, clamp to {start,start,1,0}
	//  (mirrored), journal 1, List158Erase(idx) and loop head
	//  without waiting. Next element: idx++, state 1, frame
	//  wait. Exit check (state 0 fallthrough / loop end):
	//  journal 1; count <= 0 installs (Handler_708CC0,
	//  Handler_708C20) phase -1 (@0x48CDF0,
	//  GlobalScriptsArray[37]) then gate(3); else idx = 0 into
	//  loop head. State 3 gates(3). Release: Delete slots
	//  3/4/5, drop 6 stack words, PopFromCallstack.
	static void Handler_708CC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t listWord = parameters[0x08 / sizeof(uint32_t)];
		auto slotF = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(idx));
		};
		auto releaseTail = [&]() {
			GenericResDelete(thread->CurrentLocalSlot(3));
			GenericResDelete(thread->CurrentLocalSlot(4));
			GenericResDelete(thread->CurrentLocalSlot(5));
			for (int i = 0; i < 6; ++i)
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
		auto structWord = [&](int slot) -> uint32_t* {
			return (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(slot);
		};
		auto publishScale = [&](Node* box, float value) {
			if (!box)
				return;
			const float vec[4] = { value, value, 1.0f, 0.0f };
			((TextBox*)box)->SetTextScale(vec);
		};
		auto mirrorScale = [&](uint32_t* bounce) {
			Node* const box1 = (Node*)(uintptr_t)bounce[0];
			Node* const box2 = (Node*)(uintptr_t)bounce[1];
			if (!box1 || !box2)
				return;
			Vector4f scale;
			((TextBox*)box1)->GetTextScale(scale);
			((TextBox*)box2)->SetTextScale((const float*)&scale);
		};
		auto frameParkNext = [&]() {
			thread->CurrentLocalSlot(0) += 1;
			thread->SetCurrentStackState(1);
			FrameWaitTail(thread);
		};

		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(6);
			GenericResReturnNew(thread->CurrentLocalSlot(3));
			GenericResReturnNew(thread->CurrentLocalSlot(4));
			GenericResReturnNew(thread->CurrentLocalSlot(5));
			break;
		case 1:
		case 2:
			if (!gate(2))
				return;
			break;
		case 3:
			if (!gate(3))
				return;
			releaseTail();
			return;
		default:
			releaseTail();
			return;
		}

		for (;;)
		{
			node->_86B4B0(1);
			const int count = List158Count(listWord);
			if (thread->CurrentLocalSlot(0) >= count)
			{
				node->_86B4B0(1);
				if (List158Count(listWord) <= 0)
				{
					thread->StoreMethodInformation(&Handler_708CC0, -1, &Handler_708C20,
					                               node, (Scriptbaked*)GlobalScriptsArray[37]);
					if (!gate(3))
						return;
					releaseTail();
					return;
				}
				thread->CurrentLocalSlot(0) = 0;
				continue;
			}

			node->_86B4B0(1);
			uint32_t* const element = List158Element(listWord, thread->CurrentLocalSlot(0));
			uint32_t* const cloned = CloneBouncerStruct(element);
			GenericResDelete(thread->CurrentLocalSlot(3));
			thread->CurrentLocalSlot(3) = (int)(uintptr_t)cloned;
			uint32_t* const bounce = structWord(3);
			if (!bounce)
			{
				frameParkNext();
				return;
			}
			Node* const box1 = (Node*)(uintptr_t)bounce[0];
			Node* const box2 = (Node*)(uintptr_t)bounce[1];
			Vector4f scale;
			if (box1)
				((TextBox*)box1)->GetTextScale(scale);

			if (bounce[5] != 0)
			{
				//  Growing toward the end value (struct+0x10).
				const float duration = *reinterpret_cast<const float*>(&bounce[2]);
				slotF(2) = scale.x + duration * Scene::RealTimePassed;
				publishScale(box1, slotF(2));
				mirrorScale(bounce);
				Vector4f scale2;
				if (box1)
					((TextBox*)box1)->GetTextScale(scale2);
				if (scale2.x < *reinterpret_cast<const float*>(&bounce[4]))
				{
					frameParkNext();
					return;
				}
				publishScale(box1, *reinterpret_cast<const float*>(&bounce[4]));
				mirrorScale(bounce);
				bounce[5] = 0;
				node->_86B4B0(1);
				List158Assign(thread->CurrentLocalSlot(0),
				              (uint32_t)(uintptr_t)bounce, listWord);
				frameParkNext();
				return;
			}

			//  Shrinking toward the start value (struct+0x0C).
			const float duration = *reinterpret_cast<const float*>(&bounce[2]);
			slotF(2) = scale.x - duration * Scene::RealTimePassed;
			publishScale(box1, slotF(2));
			mirrorScale(bounce);
			Vector4f scale3;
			if (box1)
				((TextBox*)box1)->GetTextScale(scale3);
			if (*reinterpret_cast<const float*>(&bounce[3]) < scale3.x)
			{
				frameParkNext();
				return;
			}
			publishScale(box1, *reinterpret_cast<const float*>(&bounce[3]));
			mirrorScale(bounce);
			node->_86B4B0(1);
			List158Erase(thread->CurrentLocalSlot(0), listWord);
			//  Native loops to the head without a frame wait.
		}
	}

	//  Purpose: paired state for method 0x341 (@0x708B90,
	//  objdump): journals 1 on the node, clears the list158 list
	//  at params+0x08 (@0x87AD70-family PerformOperation(3) on
	//  GlobalScriptsArray[158]), clears params+0x04's text
	//  (SetText("") @0x8FD8F0); tail DecreaseStateMessageCount.
	static void State_708B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(1);
		List158Clear(ParamWord(node, 0x08));
		if (Node* textBox = ParamNode(node, 0x04))
			((TextBox*)textBox)->SetText("");
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x45F (@0x708BE0,
	//  objdump): TriggerGlobalScript(0x45E, args pair)
	//  (@0x86A340) on the params+0x04 node with the two-word
	//  state args copied to a stack pair; tail Decrease.
	static void State_708BE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		uint32_t pair[2] = { argWords ? argWords[0] : 0, argWords ? argWords[1] : 0 };
		if (Node* target = ParamNode(node, 0x04))
			target->TriggerGlobalScript(0x45E, pair);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x460 (@0x709330,
	//  objdump): fills slot1-indexed bounce entry from args
	//  {textbox1, textbox2, duration, start, end}: journals 1,
	//  walks list158 from slot1 (gate-free loop on the current
	//  locals), cloning each element into slot4; when an
	//  element's textbox1 matches args[0], applies the
	//  start/end clamp (SetTextScale {v,v,1,0} on textbox1,
	//  mirrored to textbox2, struct+0x14 = 1, journal 1,
	//  List158Assign); otherwise copies args into slot5
	//  (duration recomputed as (end-start)/duration, flag 1),
	//  journals 1 and List158Push(slot5). Tail Decrease.
	static void State_709330(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t* const argWords = reinterpret_cast<const uint32_t*>(args);
		const uint32_t listWord = parameters[0x08 / sizeof(uint32_t)];

		node->_86B4B0(1);
		thread->CurrentLocalSlot(1) = 0;
		if (thread->CurrentLocalSlot(1) > List158Count(listWord) - 1)
		{
			//  Tail copy into slot5 (native @0x70941D).
			uint32_t* const slot5 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5);
			if (slot5)
			{
				slot5[0] = argWords[0];
				slot5[1] = argWords[1];
				const float start = *reinterpret_cast<const float*>(&argWords[3]);
				const float end = *reinterpret_cast<const float*>(&argWords[4]);
				const float duration = *reinterpret_cast<const float*>(&argWords[2]);
				const float scaled = (duration != 0.0f) ? (end - start) / duration : 0.0f;
				slot5[2] = *reinterpret_cast<const uint32_t*>(&scaled);
				slot5[3] = argWords[3];
				slot5[4] = argWords[4];
				slot5[5] = 1;
			}
			node->_86B4B0(1);
			List158Push((uint32_t)(uintptr_t)slot5, listWord);
			thread->DecreaseStateMessageCount();
			return;
		}

		for (;;)
		{
			node->_86B4B0(1);
			uint32_t* const element = List158Element(listWord, thread->CurrentLocalSlot(1));
			uint32_t* const cloned = CloneBouncerStruct(element);
			GenericResDelete(thread->CurrentLocalSlot(4));
			thread->CurrentLocalSlot(4) = (int)(uintptr_t)cloned;
			if (cloned && cloned[0] == argWords[0])
			{
				const float clonedStart = *reinterpret_cast<const float*>(&cloned[3]);
				const float argStart = *reinterpret_cast<const float*>(&argWords[3]);
				if (clonedStart > argStart)
				{
					const float end = *reinterpret_cast<const float*>(&argWords[4]);
					const float duration = *reinterpret_cast<const float*>(&argWords[2]);
					const float scaled = (duration != 0.0f) ? (end - argStart) / duration : 0.0f;
					cloned[2] = *reinterpret_cast<const uint32_t*>(&scaled);
					Node* const box1 = (Node*)(uintptr_t)cloned[0];
					if (box1)
					{
						const float vec[4] = { argStart, argStart, 1.0f, 0.0f };
						((TextBox*)box1)->SetTextScale(vec);
					}
					cloned[3] = argWords[3];
					cloned[4] = argWords[4];
				}
				else
				{
					Node* const box1 = (Node*)(uintptr_t)cloned[0];
					if (box1)
					{
						const float vec[4] = { clonedStart, clonedStart, 1.0f, 0.0f };
						((TextBox*)box1)->SetTextScale(vec);
					}
				}
				if (Node* box2 = (Node*)(uintptr_t)cloned[1])
				{
					if (Node* box1 = (Node*)(uintptr_t)cloned[0])
					{
						Vector4f scale;
						((TextBox*)box1)->GetTextScale(scale);
						((TextBox*)box2)->SetTextScale((const float*)&scale);
					}
				}
				cloned[5] = 1;
				node->_86B4B0(1);
				List158Assign(thread->CurrentLocalSlot(1),
				              (uint32_t)(uintptr_t)cloned, listWord);
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(1) += 1;
			node->_86B4B0(1);
			if (thread->CurrentLocalSlot(1) > List158Count(listWord) - 1)
			{
				uint32_t* const slot5 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5);
				if (slot5)
				{
					slot5[0] = argWords[0];
					slot5[1] = argWords[1];
					const float start = *reinterpret_cast<const float*>(&argWords[3]);
					const float end = *reinterpret_cast<const float*>(&argWords[4]);
					const float duration = *reinterpret_cast<const float*>(&argWords[2]);
					const float scaled = (duration != 0.0f) ? (end - start) / duration : 0.0f;
					slot5[2] = *reinterpret_cast<const uint32_t*>(&scaled);
					slot5[3] = argWords[3];
					slot5[4] = argWords[4];
					slot5[5] = 1;
				}
				node->_86B4B0(1);
				List158Push((uint32_t)(uintptr_t)slot5, listWord);
				thread->DecreaseStateMessageCount();
				return;
			}
		}
	}

	//  Purpose: paired state for method 0x13A (@0x7095C0,
	//  objdump): resolves "Text_Enlarger" under the current node
	//  (journal 0 -> params+0x04); gated on the thread callstack
	//  ref into the Decrease tail. Journals 1, clears the
	//  list158 list at params+0x08, and when no saved ref
	//  remains pairs Handler_708B20 with Handler_708C20 via
	//  StoreMethodInformation phase 0 (@0x48CE10,
	//  GlobalScriptsArray[37]); tail Decrease.
	static void State_7095C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		int findArgs[2] = { 0, (int)(uintptr_t)"Text_Enlarger" };
		node->FindNode_Impl(findArgs);
		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(1);
		List158Clear(parameters[0x08 / sizeof(uint32_t)]);
		thread->StoreMethodInformation(&Handler_708B20, 0, &Handler_708C20,
		                               node, (Scriptbaked*)GlobalScriptsArray[37]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x460 (@0x709650,
	//  objdump): fills the Handler_708C20 slot0 genericres
	//  struct from args {textbox1, textbox2, duration, start,
	//  end} (field+0x08 = (end-start)/duration, field+0x14 = 1),
	//  journals 1, pushes the struct pointer onto the list158
	//  list at params+0x08, and pairs Handler_708C20 with
	//  Handler_708CC0 via StoreMethodInformation phase -1
	//  (@0x48CDF0, GlobalScriptsArray[37]); tail Decrease.
	static void State_709650(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t* const argWords = reinterpret_cast<const uint32_t*>(args);
		uint32_t* const slot0 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
		if (slot0)
		{
			slot0[0] = argWords[0];
			slot0[1] = argWords[1];
			const float start = *reinterpret_cast<const float*>(&argWords[3]);
			const float end = *reinterpret_cast<const float*>(&argWords[4]);
			const float duration = *reinterpret_cast<const float*>(&argWords[2]);
			const float scaled = (duration != 0.0f) ? (end - start) / duration : 0.0f;
			slot0[2] = *reinterpret_cast<const uint32_t*>(&scaled);
			slot0[3] = argWords[3];
			slot0[4] = argWords[4];
			slot0[5] = 1;
		}
		node->_86B4B0(1);
		List158Push((uint32_t)(uintptr_t)slot0, parameters[0x08 / sizeof(uint32_t)]);
		thread->StoreMethodInformation(&Handler_708C20, -1, &Handler_708CC0,
		                               node, (Scriptbaked*)GlobalScriptsArray[37]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_text_bouncer", "Node", false, true);
		inst->AddMember(0xcb5, nullptr, 0);
		inst->AddMember(0xe48, nullptr, 0);
		inst->SetField60(&Handler_708B20);
		inst->AddMethod(0x13a, &Handler_708B20, &State_7095C0);
		inst->AddMethod(0x341, &Handler_708B20, &State_708B90);
		inst->AddMethod(0x45f, &Handler_708B20, &State_708BE0);
		inst->AddMethod(0x460, &Handler_708CC0, &State_709330);
		inst->AddMethod(0x460, &Handler_708C20, &State_709650);
		inst->AddLocal(&Handler_708B20, nullptr);
		inst->AddLocal(&Handler_708C20, (DataType*)GlobalScriptsArray[131]);
		inst->AddLocal(&Handler_708CC0, tINTEGER);
		inst->AddLocal(&Handler_708CC0, tINTEGER);
		inst->AddLocal(&Handler_708CC0, tNUMBER);
		inst->AddLocal(&Handler_708CC0, (DataType*)GlobalScriptsArray[131]);
		inst->AddLocal(&Handler_708CC0, (DataType*)GlobalScriptsArray[131]);
		inst->AddLocal(&Handler_708CC0, (DataType*)GlobalScriptsArray[131]);
		inst->CalculateSize();
		return inst;
	};
};

HUD_text_bouncer::Create();
