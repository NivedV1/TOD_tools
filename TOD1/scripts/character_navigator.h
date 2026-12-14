class character_navigator : public Scriptbaked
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

	//  Purpose: Navigator::SetMoveCtrl (@0x55A4C0 helper, ECX = the
	//  Navigator node): StoreProperty(10, &m_MoveCtrl, tEntity), then
	//  m_MoveCtrl (node+0x78) = value word. Field addressed by offset
	//  because Navigator.h is not included in the script TU
	//  (character_face_ctrl offset precedent).
	static void Helper_55A4C0(Node* node, const uint32_t value)
	{
		if (!node)
			return;
		uint32_t* const field = reinterpret_cast<uint32_t*>((char*)node + 0x78);
		node->StoreProperty(10, field, tEntity);
		*field = value;
	}

	//  Purpose: Navigator::SetMoveCtrlCommand (@0x55A4E0 helper):
	//  StoreProperty(13, &m_MoveCtrlCommand, tINTEGER), then the
	//  command word at node+0xD8 = value.
	static void Helper_55A4E0(Node* node, const uint32_t value)
	{
		if (!node)
			return;
		uint32_t* const field = reinterpret_cast<uint32_t*>((char*)node + 0xd8);
		node->StoreProperty(13, field, tINTEGER);
		*field = value;
	}

	//  Purpose: Navigator::SetPathFinishedEvent (@0x55A500 helper):
	//  StoreProperty(21, &m_PathFinishedEvent, tINTEGER), then the
	//  event word at node+0xD4 = value.
	static void Helper_55A500(Node* node, const uint32_t value)
	{
		if (!node)
			return;
		uint32_t* const field = reinterpret_cast<uint32_t*>((char*)node + 0xd4);
		node->StoreProperty(21, field, tINTEGER);
		*field = value;
	}

	//  Purpose: Navigator::SetIsActive (@91D250) on this Navigator
	//  node (starts/stops its MoveCtrl commands; already ported in
	//  Navigator.cpp). Requires Navigator.h in the script TU.
	static void NavSetIsActive(Node* node, const bool active)
	{
		if (auto* const nav = dynamic_cast<Navigator*>(node))
			nav->SetIsActive(active);
	}

	//  Purpose: Navigator::SetMaxLookAhead (@91D2F0) on this
	//  Navigator node (already ported in Navigator.cpp).
	static void NavSetMaxLookAhead(Node* node, const float value)
	{
		if (auto* const nav = dynamic_cast<Navigator*>(node))
			nav->SetMaxLookAhead(value);
	}

	//  Purpose: count of the params[0x18] list(entity) word, as the
	//  native handlers compute it inline: *(list+8) / elemSize where
	//  elemSize = *(GlobalScriptsArray[65] (@0xA3B8A8) + 0x24).
	static int EntityListCount65(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return 0;
		const int scale = *(const int32_t*)((const char*)listType + 0x24);
		if (scale == 0)
			return 0;
		return *(const int32_t*)((const char*)(uintptr_t)listWord + 8) / scale;
	}

	//  Purpose: element word of that list at index, as the native
	//  handlers read it inline: buffer = *(*(list+4)+4), element =
	//  *(buffer + scale*index*4) with scale as above.
	static uint32_t EntityListElem65(const uint32_t listWord, const int index)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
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

	//  Purpose: world position of list element index (native
	//  GetWorldPos @88CA80 on the element node read from the
	//  params[0x18] list), written to out. Returns false when the
	//  element word is not a registered node (port-side guard).
	static bool ListElemWorldPos(Node* node, const int index, Vector4f& out)
	{
		out = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
		Node* const elem = (Node*)(uintptr_t)EntityListElem65(ParamWord(node, 0x18), index);
		if (!elem || !IsRegisteredNode(elem))
			return false;
		elem->GetWorldPos(out);
		return true;
	}

	//  Purpose: park thread handler @0x55A520 (thread handler for
	//  method 0x11E; objdump + REA). State 0 sets state=1 and
	//  SetSleepTime(-1.0f,false) (@48F2E0); states 1/2 gate on 2
	//  with result 1 staying, every other outcome pops the
	//  callstack (@48E470, no stack-size decrement: no Adjust in
	//  native); any other state pops. No self-push in native.
	static void Handler_55A520(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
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
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		popTail();
	}

	//  Purpose: park thread handler @0x55A570 (thread handler for
	//  methods 0x93/0x3BA/0x5DC/0x5E4/0x654/0x655; objdump + REA).
	//  State 0 (and a passing gate 2 from states 1/2) falls into
	//  the park tail: state=1, sleep flags (bit24 set / bit25
	//  clear), scene-time read (@48CD00), sleep deadline -1. Any
	//  gate result -1 (or any other state) pops (@48E470, no
	//  stack-size decrement). No AdjustStackSize in native.
	static void Handler_55A570(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 1 || state == 2)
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
		else if (state != 0)
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: thread handler @0x55A680 (thread handler for
	//  method 0x656; objdump + REA). State 0: SetMaxLookAhead
	//  (2.0f) on this Navigator, SetMoveCtrlCommand(params[0x1C]),
	//  TriggerScript(0x44,0x8B,{params[0x04/08/0C],
	//  Cache params[0x1E8]}) on this node, then gate 1 into the
	//  tail: state=2, SetSleepTime(-1.0f,false). State 1 enters at
	//  gate 1; states 2/3 gate on 3 and a passing gate pops
	//  (@48E470, no stack-size work); any gate result -1 pops.
	static void Handler_55A680(ScriptThread* thread)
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
		if (state < 0 || state > 3)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2:
		case 3:
			if (!gate(3))
				return;
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		NavSetMaxLookAhead(node, 2.0f);
		Helper_55A4E0(node, ParamWord(node, 0x1c));
		{
			uint32_t buf[4] = {
				ParamWord(node, 0x04),
				ParamWord(node, 0x08),
				ParamWord(node, 0x0c),
				ParamWord(CacheScriptNode, 0x1e8),
			};
			if (node)
				node->TriggerScript(0x44, 0x8b, (const uint8_t*)buf);
		}
	Gate1:
		if (!gate(1))
			return;
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: park thread handler @0x55A860 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x607; objdump + REA).
	//  State 0 AdjustStackSize(1) (@48E6A0); states 1/2 gate on 2
	//  (result 1 = stay), passing gates and state 0 fall into the
	//  park tail (state=1, sleep flags, scene-time read, deadline
	//  -1); gate result -1 and any other state drop the 1-word
	//  frame and pop (@48E470).
	static void Handler_55A860(ScriptThread* thread)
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

	//  Purpose: path-walk thread handler @0x55AAD0 (thread handler
	//  for method 0x606; objdump + REA, jump table @55AD4C).
	//  State 0: AdjustStackSize(3), slot2 is not touched here,
	//  SetMoveCtrlCommand(params[0x1C]), slot0 (index) = 0, marker
	//  3 on this node; while slot0 < count(params[0x18] list):
	//  marker 3, TriggerScript(0x44,0x8B,{elem world pos,
	//  Cache params[0x1F0]}) on this node, gate 1, slot0++.
	//  Tail: marker 3; slot0 > count -> send -111 to the
	//  params[0x34] node, gate 3 into the park tail; slot0 <=
	//  count enters the loop check (marker 3; slot0 >= count ->
	//  park; else marker 3, TriggerScript(0x45,0x8C,{elem world
	//  pos}) on this node, gate 2, slot0++, repeat). State 1 =
	//  gate 1; state 2 = gate 2 (into the loop-increment);
	//  state 3 = gate 3 into the park tail; states 4/5 = gate 5
	//  with a passing gate popping. Park tail: state=4, sleep
	//  flags, scene-time read, deadline -1. Any gate result -1
	//  drops the 3-word frame and pops.
	static void Handler_55AAD0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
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
		auto parkTail = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetSleepFlags(true, false);
			thread->GetSceneTime();
			thread->SetSleepUntil(-1);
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
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(3);
		Helper_55A4E0(node, ParamWord(node, 0x1c));
		thread->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(3);
		if (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)))
		{
			if (node)
				node->_86B4B0(3);
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			ListElemWorldPos(node, thread->CurrentLocalSlot(0), wp);
			uint32_t buf[4] = {
				*reinterpret_cast<const uint32_t*>(&wp.x),
				*reinterpret_cast<const uint32_t*>(&wp.y),
				*reinterpret_cast<const uint32_t*>(&wp.z),
				ParamWord(CacheScriptNode, 0x1f0),
			};
			if (node)
				node->TriggerScript(0x44, 0x8b, (const uint8_t*)buf);
			goto Gate1;
		}
		goto Tail;
	Gate1:
		if (!gate(1))
			return;
		++thread->CurrentLocalSlot(0);
		goto Tail;
	Gate2:
		if (!gate(2))
			return;
		++thread->CurrentLocalSlot(0);
		goto LoopCheck;
	Gate3:
		if (!gate(3))
			return;
		parkTail();
		return;
	Tail:
		if (node)
			node->_86B4B0(3);
		if (thread->CurrentLocalSlot(0) <= EntityListCount65(ParamWord(node, 0x18)))
			goto LoopCheck;
		SendScript(ParamNode(node, 0x34), -111, nullptr);
		goto Gate3;
	LoopCheck:
		if (node)
			node->_86B4B0(3);
		if (thread->CurrentLocalSlot(0) >= EntityListCount65(ParamWord(node, 0x18)))
		{
			parkTail();
			return;
		}
		if (node)
			node->_86B4B0(3);
		{
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			ListElemWorldPos(node, thread->CurrentLocalSlot(0), wp);
			uint32_t buf[3] = {
				*reinterpret_cast<const uint32_t*>(&wp.x),
				*reinterpret_cast<const uint32_t*>(&wp.y),
				*reinterpret_cast<const uint32_t*>(&wp.z),
			};
			if (node)
				node->TriggerScript(0x45, 0x8c, (const uint8_t*)buf);
		}
		goto Gate2;
	}

	//  Purpose: path-walk thread handler @0x55AE40 (thread handler
	//  for method 0x606; objdump + REA, jump table @55B0C0).
	//  Same shape as Handler_55AAD0 with AdjustStackSize(2),
	//  slot1 = 1 on state 0, Cache params[0x1E8] as the 4th word
	//  of the first trigger buffer, and the tail sending -111
	//  when slot0 >= count (instead of only when slot0 > count).
	//  Park tail state=4; gate -1 drops the 2-word frame.
	static void Handler_55AE40(ScriptThread* thread)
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
		auto parkTail = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetSleepFlags(true, false);
			thread->GetSceneTime();
			thread->SetSleepUntil(-1);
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
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(2);
		thread->CurrentLocalSlot(1) = 1;
		Helper_55A4E0(node, ParamWord(node, 0x1c));
		thread->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(3);
		if (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)))
		{
			if (node)
				node->_86B4B0(3);
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			ListElemWorldPos(node, thread->CurrentLocalSlot(0), wp);
			uint32_t buf[4] = {
				*reinterpret_cast<const uint32_t*>(&wp.x),
				*reinterpret_cast<const uint32_t*>(&wp.y),
				*reinterpret_cast<const uint32_t*>(&wp.z),
				ParamWord(CacheScriptNode, 0x1e8),
			};
			if (node)
				node->TriggerScript(0x44, 0x8b, (const uint8_t*)buf);
			goto Gate1;
		}
		goto Tail;
	Gate1:
		if (!gate(1))
			return;
		++thread->CurrentLocalSlot(0);
		goto Tail;
	Gate2:
		if (!gate(2))
			return;
		++thread->CurrentLocalSlot(0);
		goto LoopCheck;
	Gate3:
		if (!gate(3))
			return;
		parkTail();
		return;
	Tail:
		if (node)
			node->_86B4B0(3);
		if (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)))
			goto LoopCheck;
		SendScript(ParamNode(node, 0x34), -111, nullptr);
		goto Gate3;
	LoopCheck:
		if (node)
			node->_86B4B0(3);
		if (thread->CurrentLocalSlot(0) >= EntityListCount65(ParamWord(node, 0x18)))
		{
			parkTail();
			return;
		}
		if (node)
			node->_86B4B0(3);
		{
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			ListElemWorldPos(node, thread->CurrentLocalSlot(0), wp);
			uint32_t buf[3] = {
				*reinterpret_cast<const uint32_t*>(&wp.x),
				*reinterpret_cast<const uint32_t*>(&wp.y),
				*reinterpret_cast<const uint32_t*>(&wp.z),
			};
			if (node)
				node->TriggerScript(0x45, 0x8c, (const uint8_t*)buf);
		}
		goto Gate2;
	}

	//  Native 0x55A610 (method id 0x93, thread Handler_55A570),
	//  objdump + REA. Purpose: deactivate this Navigator:
	//  marker 5, params[0x20] = 0, SetIsActive(false), then
	//  StoreMethodInformation (@48CDF0, phase -1) to
	//  Handler_55A570 on this node (script
	//  GlobalScriptsArray[351] @0xA3BD20). Decrease tail.
	static void State_55A610(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x20, 0);
		NavSetIsActive(node, false);
		thread->StoreMethodInformation(&Handler_55A570, -1, &Handler_55A570,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A660 (method id 0x3BA, thread Handler_55A570),
	//  objdump + REA. Purpose: activate this Navigator:
	//  SetIsActive(true). Decrease tail.
	static void State_55A660(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		NavSetIsActive(node, true);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A5E0 (method id 0x654, thread Handler_55A570),
	//  objdump + REA. Purpose: StoreMethodInformation
	//  (@48CDF0, phase -1) to Handler_55A520 on this node
	//  (GlobalScriptsArray[351]). Decrease tail.
	static void State_55A5E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_55A570, -1, &Handler_55A520,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A7B0 (method id 0x11E, thread Handler_55A520),
	//  objdump + REA. Purpose: StoreMethodInformation
	//  (@48CDF0, phase -1) to Handler_55A570 on this node
	//  (GlobalScriptsArray[351]). Decrease tail.
	static void State_55A7B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_55A520, -1, &Handler_55A570,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A770 (method id 0x656, thread Handler_55A680),
	//  objdump + REA. Purpose: send -107 to the params[0x34] node;
	//  when no saved callstack, StoreMethodInformation
	//  (@48CDF0, phase -1, target null, script null) to
	//  Handler_55A680 on this node. Decrease tail either way.
	static void State_55A770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x34), -107, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_55A680, -1, nullptr,
			                               node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A7E0 (method id 0x5E4, thread Handler_55A570),
	//  objdump + REA. Purpose: install a path packet from the
	//  args words: marker 5, params[0x20] = 0, marker 0,
	//  params[0x04/08/0C] = args[0..2], marker 4,
	//  params[0x1C] = args[3], SetIsActive(true), then
	//  StoreMethodInformation (@48CE10, phase 0) to
	//  Handler_55A680 on this node (GlobalScriptsArray[351]).
	//  Decrease tail.
	static void State_55A7E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const w = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		auto argAt = [&](const int i) -> uint32_t { return w ? w[i] : 0; };
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x20, 0);
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x04, argAt(0));
		SetParamWord(node, 0x08, argAt(1));
		SetParamWord(node, 0x0c, argAt(2));
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, argAt(3));
		NavSetIsActive(node, true);
		thread->StoreMethodInformation(&Handler_55A570, 0, &Handler_55A680,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A8E0 (method id 0x13A, thread Handler_55A860),
	//  objdump + REA. Purpose: Navigator setup from its parent
	//  chain: SetMaxLookAhead(2.0f), marker 5, params[0x20] = 0,
	//  SetIsActive(false); marker 0xB, params[0x38] = the
	//  grandparent node (parent->m_Parent at +0x40 twice);
	//  marker 9, params[0x30] = that node's params[0x48];
	//  marker 0xA, params[0x34] = params[0x38] node's
	//  params[0x58]; SetMoveCtrl(params[0x30]);
	//  marker 4, params[0x1C] = Cache params[0x1E0];
	//  SetMoveCtrlCommand(same Cache word);
	//  SetPathFinishedEvent(-1); StoreMethodInformation
	//  (@48CE10, phase 0) to Handler_55A520 on this node
	//  (GlobalScriptsArray[351]). Decrease tail.
	static void State_55A8E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		NavSetMaxLookAhead(node, 2.0f);
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x20, 0);
		NavSetIsActive(node, false);
		Node* const parent = node ? node->m_Parent : nullptr;
		Node* const grand = parent ? parent->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, (uint32_t)(uintptr_t)grand);
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x30, ParamWord(grand, 0x48));
		if (node)
			node->_86B4B0(10);
		SetParamWord(node, 0x34, ParamWord(ParamNode(node, 0x38), 0x58));
		Helper_55A4C0(node, ParamWord(node, 0x30));
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, ParamWord(CacheScriptNode, 0x1e0));
		Helper_55A4E0(node, ParamWord(CacheScriptNode, 0x1e0));
		Helper_55A500(node, 0xffffffffu);
		thread->StoreMethodInformation(&Handler_55A860, 0, &Handler_55A520,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55A9C0 (method id 0x13C, thread Handler_55A860),
	//  objdump + REA. Purpose: clear stale pair/list params left
	//  by unloaded nodes (character_root State_5C30E0 shape):
	//  pair block on params[0x24] (helper @629490 under the
	//  Common node, marker 6 on this node, params[0x24] =
	//  pair[0]); when no saved callstack, pair block on
	//  params[0x14] (marker 2); when still unsaved, list block
	//  on params[0x18] (marker 3, helper @62F310 under Common,
	//  marker 3, Global[65] ListType::Delete of the old list,
	//  params[0x18] = filtered). Decrease tail.
	static void State_55A9C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto clearWord = [&](const int byteOffset, const uint32_t marker) -> bool {
			uint32_t tmp[2] = { 0, ParamWord(node, byteOffset) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, tmp);
			if (node)
				node->_86B4B0(marker);
			SetParamWord(node, byteOffset, tmp[0]);
			return !thread->HasSavedCallStack();
		};
		if (!clearWord(0x24, 6))
			goto tail;
		if (!clearWord(0x14, 2))
			goto tail;
		{
			uint32_t tmp[2] = { 0, ParamWord(node, 0x18) };
			if (node)
				node->_86B4B0(3);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, tmp);
			if (node)
				node->_86B4B0(3);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && node && node->m_Parameters)
				listType->Delete((char*)&node->m_Parameters[0x18 / 4]);
			SetParamWord(node, 0x18, tmp[0]);
		}
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55AAB0 (method id 0x607, thread Handler_55A860),
	//  objdump + REA. Purpose: zero local slot0 of the current
	//  frame. Decrease tail.
	static void State_55AAB0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55AD70 (method id 0x606, thread Handler_55AAD0),
	//  objdump + REA. Purpose: slot0 = 0; send -107 to the
	//  params[0x34] node; when no saved callstack: marker 3 and,
	//  while slot0 < count(params[0x18] list) - 1 (slot0 is not
	//  advanced in this loop), slot2 = 1, StoreMethodInformation
	//  (@48CDF0, phase -1) to Handler_55AAD0 on this node
	//  (GlobalScriptsArray[351]), bailing to the Decrease tail
	//  when a saved callstack appears, else marker 3. Decrease
	//  tail.
	static void State_55AD70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(0) = 0;
		SendScript(ParamNode(node, 0x34), -107, nullptr);
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(3);
			if (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)) - 1)
			{
				do
				{
					thread->CurrentLocalSlot(2) = 1;
					thread->StoreMethodInformation(&Handler_55AAD0, -1, &Handler_55AAD0,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[351]);
					if (thread->HasSavedCallStack())
						break;
					if (node)
						node->_86B4B0(3);
				} while (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)) - 1);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55B0E0 (method id 0x606, thread Handler_55AE40),
	//  objdump + REA. Purpose: two-phase path replay over the
	//  params[0x18] list using frame slots 0 (index) and 1 (flag).
	//  slot1 == -1: slot0 = 0, marker 3; while slot0 <
	//  count - 1 (slot0 is not advanced here): StoreMethodInformation
	//  (@48CDF0, phase -1) to Handler_55AE40 on this node
	//  (GlobalScriptsArray[351]), bailing to the Decrease tail on
	//  a saved callstack, else marker 3. Otherwise: marker 3,
	//  slot0 = count - 1; when slot0 > -1: marker 3,
	//  TriggerScript(0x44,0x8B,{elem[slot0] world pos, Cache
	//  params[0x1E8]}) on this node (saved bail to the tail),
	//  slot0--; while slot0 > 0: marker 3,
	//  TriggerScript(0x45,0x8C,{elem[slot0] world pos}) on this
	//  node (saved bail), slot0--; finally slot1 = -1. Decrease
	//  tail.
	static void State_55B0E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(1) == -1)
		{
			thread->CurrentLocalSlot(0) = 0;
			if (node)
				node->_86B4B0(3);
			if (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)) - 1)
			{
				do
				{
					thread->StoreMethodInformation(&Handler_55AE40, -1, &Handler_55AE40,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[351]);
					if (thread->HasSavedCallStack())
						goto tail;
					if (node)
						node->_86B4B0(3);
				} while (thread->CurrentLocalSlot(0) < EntityListCount65(ParamWord(node, 0x18)) - 1);
			}
		}
		else
		{
			if (node)
				node->_86B4B0(3);
			thread->CurrentLocalSlot(0) = EntityListCount65(ParamWord(node, 0x18)) - 1;
			if (thread->CurrentLocalSlot(0) > -1)
			{
				if (node)
					node->_86B4B0(3);
				Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
				ListElemWorldPos(node, thread->CurrentLocalSlot(0), wp);
				uint32_t buf[4] = {
					*reinterpret_cast<const uint32_t*>(&wp.x),
					*reinterpret_cast<const uint32_t*>(&wp.y),
					*reinterpret_cast<const uint32_t*>(&wp.z),
					ParamWord(CacheScriptNode, 0x1e8),
				};
				if (node)
					node->TriggerScript(0x44, 0x8b, (const uint8_t*)buf);
				if (thread->HasSavedCallStack())
					goto tail;
				--thread->CurrentLocalSlot(0);
			}
			if (thread->CurrentLocalSlot(0) > -1 && thread->CurrentLocalSlot(0) > 0)
			{
				while (thread->CurrentLocalSlot(0) > 0)
				{
					if (node)
						node->_86B4B0(3);
					Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
					ListElemWorldPos(node, thread->CurrentLocalSlot(0), wp);
					uint32_t buf[3] = {
						*reinterpret_cast<const uint32_t*>(&wp.x),
						*reinterpret_cast<const uint32_t*>(&wp.y),
						*reinterpret_cast<const uint32_t*>(&wp.z),
					};
					if (node)
						node->TriggerScript(0x45, 0x8c, (const uint8_t*)buf);
					if (thread->HasSavedCallStack())
						goto tail;
					--thread->CurrentLocalSlot(0);
				}
			}
			thread->CurrentLocalSlot(1) = -1;
		}
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55B2C0 (method id 0x655, thread Handler_55A570),
	//  objdump + REA. Purpose: install args[0] as the new
	//  params[0x18] list clone: marker 5, params[0x20] = 1,
	//  marker 4, params[0x1C] = args[1]; clone the args[0] word
	//  through Global[65] (@8717D0); marker 3, Delete the old
	//  params[0x18] list (@8718D0), params[0x18] = clone;
	//  SetIsActive(true); StoreMethodInformation (@48CE10,
	//  phase 0) to Handler_55AAD0 on this node
	//  (GlobalScriptsArray[351]). Decrease tail.
	static void State_55B2C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x20, 1);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, ArgWord(args) ? reinterpret_cast<const uint32_t*>(args)[1] : 0);
		uint32_t tmp = ArgWord(args);
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Clone((const int*)&tmp, (int*)&tmp);
		if (node)
			node->_86B4B0(3);
		if (listType && node && node->m_Parameters)
			listType->Delete((char*)&node->m_Parameters[0x18 / 4]);
		SetParamWord(node, 0x18, tmp);
		NavSetIsActive(node, true);
		thread->StoreMethodInformation(&Handler_55A570, 0, &Handler_55AAD0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x55B360 (method id 0x5DC, thread Handler_55A570),
	//  objdump + REA. Purpose: as State_55B2C0 but the
	//  params[0x1C] store (args[1], after marker 4) follows the
	//  list clone/delete, and the StoreMethodInformation
	//  (@48CE10, phase 0) targets Handler_55AE40. Decrease tail.
	static void State_55B360(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const w = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x20, 1);
		uint32_t tmp = w ? w[0] : 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Clone((const int*)&tmp, (int*)&tmp);
		if (node)
			node->_86B4B0(3);
		if (listType && node && node->m_Parameters)
			listType->Delete((char*)&node->m_Parameters[0x18 / 4]);
		SetParamWord(node, 0x18, tmp);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, w ? w[1] : 0);
		NavSetIsActive(node, true);
		thread->StoreMethodInformation(&Handler_55A570, 0, &Handler_55AE40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[351]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_navigator", "Navigator", false, true);

		inst->AddMember(0x165c, nullptr, 0);
		inst->AddMember(0xf3, nullptr, 0);
		inst->AddMember(0x15d8, nullptr, 0);
		inst->AddMember(0x8a5, nullptr, 0);
		inst->AddMember(0x165d, (char*)"-1", 0);
		inst->AddMember(0x165e, nullptr, 0);
		inst->AddMember(0x165f, nullptr, 0);
		inst->AddMember(0x1660, (char*)"false", 0);
		inst->AddMember(0x1661, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		//	field_60 = Handler_55A860 (@0x55B448 store in ctor @0x55B400).
		inst->SetField60(&Handler_55A860);

		//	Method registration (@0x55B50A-@0x55B623, objdump
		//	census 2026-12-14; 13 methods): (id, handler, state).
		inst->AddMethod(0x93, &Handler_55A570, &State_55A610);
		inst->AddMethod(0x11E, &Handler_55A520, &State_55A7B0);
		inst->AddMethod(0x13A, &Handler_55A860, &State_55A8E0);
		inst->AddMethod(0x13C, &Handler_55A860, &State_55A9C0);
		inst->AddMethod(0x3BA, &Handler_55A570, &State_55A660);
		inst->AddMethod(0x5DC, &Handler_55A570, &State_55B360);
		inst->AddMethod(0x5E4, &Handler_55A570, &State_55A7E0);
		inst->AddMethod(0x606, &Handler_55AE40, &State_55B0E0);
		inst->AddMethod(0x606, &Handler_55AAD0, &State_55AD70);
		inst->AddMethod(0x607, &Handler_55A860, &State_55AAB0);
		inst->AddMethod(0x654, &Handler_55A570, &State_55A5E0);
		inst->AddMethod(0x655, &Handler_55A570, &State_55B2C0);
		inst->AddMethod(0x656, &Handler_55A680, &State_55A770);

		//	Local registration (@0x55B628-@0x55B6BD, objdump
		//	census 2026-12-14; 9 locals; globals: A3CEB8=tINTEGER,
		//	A3CEE0=tEntity, A3CEC4=tTRUTH, 0=nullptr).
		inst->AddLocal(&Handler_55A860, tINTEGER);
		inst->AddLocal(&Handler_55A520, nullptr);
		inst->AddLocal(&Handler_55A570, nullptr);
		inst->AddLocal(&Handler_55A680, nullptr);
		inst->AddLocal(&Handler_55AAD0, tINTEGER);
		inst->AddLocal(&Handler_55AAD0, tEntity);
		inst->AddLocal(&Handler_55AAD0, tTRUTH);
		inst->AddLocal(&Handler_55AE40, tINTEGER);
		inst->AddLocal(&Handler_55AE40, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

character_navigator::Create();
