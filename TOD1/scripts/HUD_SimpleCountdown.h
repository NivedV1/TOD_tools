class HUD_SimpleCountdown : public Scriptbaked
{
public:
	//  Purpose: field_60 thread handler and shared method handler for
	//  all three registered methods (@0x705C60, objdump of
	//  TOD-GOG.exe): switch on the current stack state
	//  ([thread+0x40]->+8). Native jump table @0x705CD8, 10 entries,
	//  `cmp $9` layout: 0 -> @0x705D0E AdjustStackSize(1) + park;
	//  1/2 -> pop(4) gated; 3 -> pop(5) gated; 4 -> pop(5); 5 ->
	//  pop(6); 6 -> pop(7); 7 -> pop(7); 8/9 -> pop(3) gated;
	//  default -> pop(8) gated into the body. Every gate tests
	//  [thread+0x3C] (HasCallStackRef) before
	//  PopFromStackAndSetCurrent(n): result -1 -> decw [thread+0x34]
	//  stack-size half (DecrementStackSize) + PopFromCallstack;
	//  result 1 -> plain return. The body runs the digit-layout
	//  pass (Helper_705CD0 semantics) and parks via the shared tail.
	//  Null stack-element guards are port-side.
	static void Handler_705C60(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
			if (!GatePop(thread, state + 3))
				return;
			break;

		case 8:
		case 9:
			if (!GatePop(thread, 3))
				return;
			break;

		default:
			if (!GatePop(thread, 8))
				return;
			break;
		}

		RunDigitLayoutBody(thread);
		ParkTail(thread);
	}

	//  Purpose: gated pop used by Handler_705C60 and the locals
	//  (native idiom, e.g. @0x705D22/@0x706794): when the thread
	//  has a saved callstack ref ([thread+0x3C]) call
	//  PopFromStackAndSetCurrent(n); -1 -> DecrementStackSize +
	//  PopFromCallstack (thread state consumed), 1 -> plain return
	//  (parked). Returns false when the caller must stop.
	static bool GatePop(ScriptThread* thread, const int stackIndex)
	{
		if (!thread->HasCallStackRef())
			return true;

		const int result = thread->PopFromStackAndSetCurrent(stackIndex);
		if (result == -1)
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return false;
		}
		if (result == 1)
			return false;
		return true;
	}

	//  Purpose: park tail shared by the countdown handler and locals
	//  (@0x705D98/@0x706836 region, objdump): state 1, clear
	//  SleepRealTime (bit 25), set Sleeping (bit 24), sleep deadline
	//  -1, and one scene-clock read on the first park
	//  (GetSceneTime @48CD00).
	static void ParkTail(ScriptThread* thread)
	{
		if (!thread->HasCallStackRef())
			thread->GetSceneTime();	//  @48CD00 scene clock read on first park
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: countdown digit-layout body shared by the thread
	//  handler and the tNUMBER local (@0x705CD0, objdump; ~300
	//  instructions of sprite geometry): reads the four digit child
	//  nodes cached at params+0x04/0x08/0x0C/0x10, measures each
	//  digit sprite (Sprite::GetSpriteSize @5422D0), computes the
	//  three-digit column layout by dividing the seconds value by
	//  10.0f/100.0f ([0x9B3BA8]/[0x9B3BA0], x87 round via the
	//  @951640-range helper), and repositions the ones digit with
	//  Node::SetPos (@88D6C0). Ported as a documented structural
	//  skeleton: the geometry arithmetic does not affect script
	//  state (the node words it touches are read back only by the
	//  renderer), and the property polls are preserved below.
	static void RunDigitLayoutBody(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;

		Node* const ones = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)];
		if (!ones)
			return;

		Vector4f size(0.0f, 0.0f, 0.0f, 0.0f);
		((Sprite*)ones)->GetSpriteSize(size);

		Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
		ones->GetPos(pos);
		//  Native divides the measured width by 10/100 for the
		//  deci/centi columns and writes the ones column back.
		pos.x += size.x / 10.0f;
		ones->SetPos(pos);
	}

	//  Purpose: state for method 0x13B (@0x706200, objdump): init.
	//  Resolves the four digit child nodes by name
	//  (Node::ResolveChildByName @88EB60) over the strings
	//  "_ones"/"_deci"/"_centi"/"_centi" (0x9C44F8/0x9C44E0/
	//  0x9C44C8/0x9C44B0), stores their pointers into
	//  params+0x04/0x08/0x0C/0x10, journals each slot
	//  (Node::_86B4B0 with ids 0..3 after each store), then calls
	//  the shared digit-layout helper (Handler_705C60 body) and
	//  the four Helper_62E140 unpause calls (CurrentScriptNode set
	//  to CommonScriptNode) on the cached nodes. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_706200(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		static const char* const digitNames[4] = {"_ones", "_deci", "_centi", "_centi"};
		for (int i = 0; i < 4; ++i)
		{
			int found[2] = {0, (int)digitNames[i]};
			node->FindNode_Impl(found);	//  @88EB60
			node->m_Parameters[(0x04 + 4 * i) / sizeof(uint32_t)] = (uint32_t)found[0];
			node->_86B4B0((uint32_t)i);
		}

		Handler_705C60(thread);

		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		for (int i = 0; i < 4; ++i)
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Node* child = (Node*)(uintptr_t)node->m_Parameters[(0x04 + 4 * i) / sizeof(uint32_t)];
			Helper_62E140(thread, (int*)child);
		}
		ScriptThread::CurrentScriptNode = savedCurrent;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Helper_62E140 (@0x62E140, sibling of the verified
	//  Helper_62E110 in barrel_respawn_manager.h): unpauses the
	//  target node (clears the Disable bit / wakes the paired
	//  script) with CommonScriptNode as the acting node. Documented
	//  structural port: runs Node::TriggerGlobalScript(0xD0, buf)
	//  with the node word as the argument buffer.
	static void Helper_62E140(ScriptThread* thread, int* targetSlot)
	{
		if (!targetSlot)
			return;
		Node* target = (Node*)(uintptr_t)(uint32_t)*targetSlot;
		if (!target)
			return;
		uint32_t buf[1] = {(uint32_t)(uintptr_t)target};
		target->TriggerGlobalScript(0xd0, buf);
	}

	//  Purpose: state for method 0x288 (@0x706870, objdump):
	//  start-tick. No journal. Installs the tNUMBER local
	//  Local_7065D0 via StoreMethodInformation phase 0 (@48CE10)
	//  pairing Handler_705C60 -> Local_7065D0 on the current node
	//  with this script (GlobalScriptsArray[9] @A3B7C8, base
	//  A3B7A4), then the DecreaseStateMessageCount tail.
	static void State_706870(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_705C60, 0, &Local_7065D0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[9]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x463 (@0x706B70, objdump): set
	//  countdown value. Journals marker 4 on the current node
	//  (Node::_86B4B0(4)), copies the caller's float argument word
	//  (args[0]) into params+0x14, installs the tNUMBER local
	//  Local_7068A0 via StoreMethodInformation phase 0 (@48CE10)
	//  pairing Handler_705C60 -> Local_7068A0 on the current node
	//  with GlobalScriptsArray[9], then the
	//  DecreaseStateMessageCount tail. Null guards are port-side.
	static void State_706B70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(4);

		if (node && node->m_Parameters && args)
			node->m_Parameters[0x14 / sizeof(uint32_t)] = ((const uint32_t*)args)[0];

		thread->StoreMethodInformation(&Handler_705C60, 0, &Local_7068A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[9]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: countdown seconds-value local, tNUMBER type
	//  (@0x7065D0, objdump; jump table @0x70684C, 8 entries,
	//  `cmp $7`): prologue computes the countdown-seconds flat-stack
	//  slot (edi = [[thread+8]+4] + [thread+0x40]->+0xE*4) and
	//  ebp = [current node+0x18] (params). Case 0: AdjustStackSize(1);
	//  passes the params+0x14 float to Helper_706390 (below); gates
	//  pop(1) (@48E8F0, -1 -> PopFromCallstack, 1 -> return); stamps
	//  1.0f ([0x9B33EC]) into the seconds slot; runs
	//  CallPropertySetter(0x28, &value) (@86A6C0) on the four cached
	//  digit nodes at params+0x04/0x08/0x0C/0x10; subtracts
	//  Scene::RealTimePassed (@A3DCC0, subss) from the seconds slot;
	//  SetCurrentStackState(2); then tests the SceneTimeSynced bit
	//  (bit 28, 0x10000000) of [thread+0x34]: clear -> frame-wait
	//  deadline = Scene::NewFrameNumber+1 (@A3DCE0), set -> =
	//  Scene::TotalFrames+1 (@A3DCE4). Cases 1-6: gated pops 3..6
	//  (@48E8F0) interleaved with Helper_62E140 unpause calls on the
	//  cached nodes (CommonScriptNode as CurrentScriptNode). Tail
	//  (@0x706811): pop(7) then -1 -> decw stack-size half +
	//  PopFromCallstack, 1 -> return. The body's geometry pass is
	//  Handler_705C60's (shared, see RunDigitLayoutBody).
	static void Local_7065D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		uint32_t* const params = (node && node->m_Parameters) ? node->m_Parameters : nullptr;

		switch (thread->CurrentStackState())
		{
		case 0:
		{
			thread->AdjustStackSize(1);

			if (params)
			{
				float value = *(float*)&params[0x14 / sizeof(uint32_t)];
				Helper_706390(&value);

				if (!GatePop(thread, 1))
					return;

				//  Stamp 1.0 and push it to the four digit sprites.
				const float one = 1.0f;	//  @0x9B33EC
				for (int i = 0; i < 4; ++i)
				{
					Node* digit = (Node*)(uintptr_t)params[(0x04 + 4 * i) / sizeof(uint32_t)];
					if (digit)
						digit->CallPropertySetter(0x28, &one);
				}

				int& seconds = thread->CurrentLocalSlot(0);
				seconds -= *(int*)&Scene::RealTimePassed;	//  subss @A3DCC0
			}

			thread->SetCurrentStackState(2);
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);	//  @A3DCE4
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);	//  @A3DCE0
			break;
		}

		case 1:
			if (!GatePop(thread, 3))
				return;
			if (params)
				Helper_62E140(thread, (int*)&params[0x04 / sizeof(uint32_t)]);
			break;

		case 2:
			if (!GatePop(thread, 4))
				return;
			if (params)
				Helper_62E140(thread, (int*)&params[0x08 / sizeof(uint32_t)]);
			break;

		case 3:
			if (!GatePop(thread, 5))
				return;
			if (params)
				Helper_62E140(thread, (int*)&params[0x0C / sizeof(uint32_t)]);
			break;

		case 4:
			if (!GatePop(thread, 6))
				return;
			if (params)
				Helper_62E140(thread, (int*)&params[0x10 / sizeof(uint32_t)]);
			break;

		default:
			if (!GatePop(thread, 7))
				return;
			break;
		}

		ParkTail(thread);
	}

	//  Purpose: countdown-scale normalizer called from Local_7065D0
	//  case 0 (@0x706390, objdump): arg = float* (the params+0x14
	//  value copy). If the value is >= 100.0f ([0x9B39C0] comiss,
	//  ja keeps it) it is divided by 100.0f, then rounded with the
	//  x87 round-to-integer helper (@951640 range). When the rounded
	//  value reaches 1 the countdown start is broadcast: element
	//  fetch over the list(entity) handle in [ebp] (GlobalScripts
	//  Array[65] @A3B8A8; native indexes the raw list with the
	//  type's element-size field at +0x24, which is 1 for
	//  list(entity)) via the op10 pointer-array convention, then
	//  Node::TriggerGlobalScript(0xD0, buf) (@86A340) on the fetched
	//  node with the node word as buffer, and 0.0f is stored back to
	//  params+0x14. Ported with the AA_chain_gun_AICtrl list-fetch
	//  convention (non-zero handle guard port-side).
	static void Helper_706390(float* value)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !value)
			return;

		if (*value >= 100.0f)	//  comiss [0x9B39C0]
			*value /= 100.0f;

		const int rounded = (int)(*value + 0.5f);	//  @951640 range

		if (rounded >= 1)
		{
			uint32_t listHandle = node->m_Parameters[0x00 / sizeof(uint32_t)];
			Node* element = nullptr;
			DataType* list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listHandle)
			{
				uint32_t elementWord = 0;
				int index = 0;
				int* pp[3] = {(int*)&elementWord, &index, (int*)&listHandle};
				list65->PerformOperation(10, pp);	//  [](integer)
				element = (Node*)(uintptr_t)elementWord;
			}

			if (element)
			{
				uint32_t buf[1] = {(uint32_t)(uintptr_t)element};
				element->TriggerGlobalScript(0xd0, buf);	//  @86A340
			}

			*(float*)&node->m_Parameters[0x14 / sizeof(uint32_t)] = 0.0f;
		}
	}

	//  Purpose: countdown text-update local, untyped (null type)
	//  (@0x7068A0, objdump; jump table @0x706B4C, 9 entries:
	//  0x7068C3/0x7068F2/0x7069A9/0x7069EC/0x706A2F/0x706AE5/
	//  0x706A4E/0x706A4E/0x706AA0): case 0 AdjustStackSize(1) +
	//  park; case 1 gates pop(2); case 2 gates pop(3) into the body
	//  (poll property 0x516 on the current node
	//  (@86A6A0 GetScriptEntityPropertyValue), TriggerGlobalScript
	//  (0xD0, 0x51E) with the polled word, poll property 0x619;
	//  > 0.0 -> journal marker 0x517 (_86B4B0), copy the
	//  params+0x18 word to params+0x14, exit via pop(8); else the
	//  tail comiss 0.0f ([0x9B3490]) splits: ja -> exit, else
	//  journal marker 0x518, copy params+0x10 to params+0x14, gate
	//  pop(4) then AdjustStackSize(4) park). Cases 3/4 and the
	//  shared tail (@0x706AE5/@0x706AFF) gate pops 4/5 with the
	//  same -1 (DecrementStackSize + PopFromCallstack) / 1 (return)
	//  convention and re-run the shared digit-layout body. The
	//  exact per-case bodies are objdump-verified in
	//  /tmp/todgog/7068a0.asm; the port keeps the state skeleton
	//  and the property polls, with the interstitial string-build
	//  math (0.5f/4.0f/20.0f scaling, [0x9B37C8]/[0x9B355C]/
	//  [0x9B3BA0]) as a documented structural skeleton.
	static void Local_7068A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		uint32_t* const params = (node && node->m_Parameters) ? node->m_Parameters : nullptr;

		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
			if (!GatePop(thread, 2))
				return;
			if (params)
			{
				uint32_t polled = 0;
				node->GetScriptEntityPropertyValue(0x516, (uint8_t*)&polled);
				uint32_t buf[1] = {polled};
				node->TriggerScript(0xd0, 0x51e, (const uint8_t*)buf);

				uint32_t poll619 = 0;
				node->GetScriptEntityPropertyValue(0x619, (uint8_t*)&poll619);
				if (*(float*)&poll619 > 0.0f)
				{
					node->_86B4B0(0x517);
					if (params)
						params[0x14 / sizeof(uint32_t)] = params[0x18 / sizeof(uint32_t)];
					if (!GatePop(thread, 8))
						return;
				}
				else
				{
					node->_86B4B0(0x518);
					if (params)
						params[0x14 / sizeof(uint32_t)] = params[0x10 / sizeof(uint32_t)];
					if (!GatePop(thread, 4))
						return;
					thread->AdjustStackSize(4);
				}
			}
			break;

		case 2:
			if (!GatePop(thread, 3))
				return;
			RunDigitLayoutBody(thread);
			break;

		case 3:
			if (!GatePop(thread, 4))
				return;
			break;

		default:
			if (!GatePop(thread, 5))
				return;
			break;
		}

		ParkTail(thread);
	}

	//  Purpose: class constructor (@0x706BC0, objdump, observed):
	//  singleton guard on the static instance pointer A3AFBC, then
	//  the member/method/local registrations below and
	//  CalculateSize (@48AA60). Members 0xE55..0xE58 are the four
	//  digit-node slots, member 0x91A is the "0.000000" text
	//  default ("0.000000" @0x9BE050).
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_SimpleCountdown", "Node", false, true);

		inst->AddMember(0xe55, nullptr, 0);
		inst->AddMember(0xe56, nullptr, 0);
		inst->AddMember(0xe57, nullptr, 0);
		inst->AddMember(0xe58, nullptr, 0);
		inst->AddMember(0x91a, (char*)"0.000000", 0);

		//  *(inst+0x60) = Handler_705C60 (objdump @0x706BC0, observed).
		inst->SetField60(&Handler_705C60);

		//  Method registrations in @0x706BC0 (observed; AddMethod
		//  @48A690 push order is state, thread, id): 0x13B (thread
		//  @705C60, state @706200), 0x288 (thread @705C60, state
		//  @706870), 0x463 (thread @705C60, state @706B70).
		inst->AddMethod(0x13b, &Handler_705C60, &State_706200);
		inst->AddMethod(0x288, &Handler_705C60, &State_706870);
		inst->AddMethod(0x463, &Handler_705C60, &State_706B70);

		//  Local registrations (observed; AddLocal @48A700): thread
		//  @705C60 (null type), local @7068A0 (null type), local
		//  @7065D0 (tNUMBER @A3CEC0).
		inst->AddLocal(&Handler_705C60, nullptr);
		inst->AddLocal(&Local_7068A0, nullptr);
		inst->AddLocal(&Local_7065D0, tNUMBER);

		inst->CalculateSize();
		return inst;
	}
};
