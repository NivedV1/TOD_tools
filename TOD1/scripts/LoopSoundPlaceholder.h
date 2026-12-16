//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x72A3A0, Handler_729A50 @0x729A50 (field_60; methods
//    0x7E/0xDB/0xE6/0x13A/0x13C/0x144/0x309), Handler_729600
//    @0x729600 (methods 0x67/0x312), Handler_7297B0 @0x7297B0
//    (method 0x67), Handler_729D60 @0x729D60 (methods
//    0x67/0x313/0x314), State_729720 @0x729720, State_7299D0
//    @0x7299D0, State_729AD0 @0x729AD0, State_729B10 @0x729B10,
//    State_729B90 @0x729B90, State_729C00 @0x729C00,
//    State_729C90 @0x729C90, State_729CD0 @0x729CD0,
//    State_729D10 @0x729D10, State_72A160 @0x72A160,
//    State_72A220 @0x72A220, State_72A2C0 @0x72A2C0,
//    State_72A2F0 @0x72A2F0.
//
//  Loop-sound placeholder: tracks a sound node (params+0x08) and
//  its emitter (params+0x0C), stopping/restarting the loop via
//  direct sends -4/-5 to the Cache params+0x2A8 node and indexed
//  script dispatches (_86A250 slots 0x44/0x45/0x47/0x48) on the
//  emitter. Handler_729D60 is the distance-gated watcher
//  (property 0x1DD lod distance, property 0xE2 mode).
//  Install script is GlobalScriptsArray[302] (@0xA3BC5C).
//  Null guards are port-side; native dereferences directly.
class LoopSoundPlaceholder : public Scriptbaked
{
public:
	//  Purpose: SoundEmitter::IsPlaying asm shim (@0x89AE70,
	//  mangled name from SoundEmitter.cpp.o; SoundEmitter.h is
	//  not relied on in this TU, HUD_power_up_effects_ctrl
	//  GFXEffect shim precedent). Called on the params+0x0C
	//  emitter node.
	bool IsPlaying_89AE70() const
		asm("_ZNK12SoundEmitter9IsPlayingEv");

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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args)
	//  (HUD_power_up_effects_ctrl SendScript_869E60 precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: send scriptId with a one-word {node} buffer to the
	//  Cache params+0x2A8 node (native SendScript -4/-5 idiom used
	//  throughout: buffer word is the current node, target is
	//  ParamNode(CacheScriptNode, 0x2A8)).
	static void SendToCache2A8(Node* node, int scriptId)
	{
		uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
		SendScript_869E60(ParamNode(CacheScriptNode, 0x2A8), scriptId, buf);
	}

	//  Purpose: frame-wait tail (native @0x72977F-style blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when scene-time
	//  synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: park thread handler @0x729A50 (field_60; thread
	//  handler for methods 0x7E/0xDB/0xE6/0x13A/0x13C/0x144/0x309;
	//  objdump): state 0 AdjustStackSize(1) then parks; states 1/2
	//  gate PopFromStackAndSetCurrent(2) when a saved callstack
	//  ref exists (-1 releases dropping 1 stack word, 1 returns,
	//  otherwise parks), any other state releases the same way.
	//  Park epilogue: state 1, Sleeping set / SleepRealTime
	//  cleared, GetSceneTime read, sleep deadline -1.
	static void Handler_729A50(ScriptThread* thread)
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

	//  Purpose: stop thread handler @0x729600 (thread handler for
	//  methods 0x67/0x312; jump table @0x729700 states 0..4;
	//  objdump): state 0 sends -4 to Cache+0x2A8; gate(1) then
	//  journals 2, zeroes params+0x0C, sends -5; gate(2) then
	//  journals 4, sets params+0x14 = 1, state 3 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0). States 3/4 gate(4)
	//  into the sleep tail. Gate -1 releases via PopFromCallstack
	//  (no stack-size decrement), gate 1 plain-returns, any other
	//  state releases.
	static void Handler_729600(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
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
			thread->SetCurrentStackState(3);
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->CurrentStackState())
		{
		case 0:
			SendToCache2A8(node, -4);
			if (!gate(1))
				return;
			break;
		case 1:
			if (!gate(1))
				return;
			break;
		case 2:
			if (!gate(2))
				return;
			break;
		case 3:
		case 4:
			if (!gate(4))
				return;
			sleepTail();
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		SendToCache2A8(node, -5);
		if (!gate(2))
			return;
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 1;
		sleepTail();
	}

	//  Purpose: lod-gate thread handler @0x7297B0 (thread handler
	//  for method 0x67; jump table @0x7299AC states 0..8;
	//  objdump): state 0 journals 2, zeroes params+0x0C,
	//  journals 4, sets params+0x14 = 3, state 1 + frame wait.
	//  States 1/2 gate(2) into the body: no sound node
	//  (params+0x08 == 0) triggers global script 0x67 with a zero
	//  word on the node (@0x86A340), gate(3), state 1 + frame
	//  wait; params+0x18 set also frame-waits at state 1.
	//  Otherwise polls property 0x1DD (@0x86A6A0) on the sound
	//  node between two GetLodDistance reads (@0x493F70): when
	//  lod > prop (native lahf/parity idiom, ordered-float test),
	//  installs (Handler_7297B0, Handler_729600) phase -1
	//  (@0x48CDF0, GlobalScriptsArray[302]), gate(4). Tail:
	//  params+0x04 set -> state 5 + frame wait, else state 7 +
	//  SetSleepTime(0.5f, false). States 3 gate(3), 4 gate(4),
	//  5/6 gate(6), 7/8 gate(8) into state 1 + frame wait (or the
	//  tail for gate 4). Gate -1 releases via PopFromCallstack
	//  (no decrement), gate 1 plain-returns.
	static void Handler_7297B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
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
		auto framePark1 = [&]() {
			thread->SetCurrentStackState(1);
			FrameWaitTail(thread);
		};

		switch (thread->CurrentStackState())
		{
		case 0:
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
			node->_86B4B0(4);
			parameters[0x14 / sizeof(uint32_t)] = 3;
			framePark1();
			return;
		case 3:
			if (!gate(3))
				return;
			framePark1();
			return;
		case 4:
			if (!gate(4))
				return;
			if (parameters[0x04 / sizeof(uint32_t)] != 0)
			{
				thread->SetCurrentStackState(5);
				FrameWaitTail(thread);
			}
			else
			{
				thread->SetCurrentStackState(7);
				thread->SetSleepTime(0.5f, false);
			}
			return;
		case 5:
		case 6:
			if (!gate(6))
				return;
			framePark1();
			return;
		case 7:
		case 8:
			if (!gate(8))
				return;
			framePark1();
			return;
		case 1:
		case 2:
			if (!gate(2))
				return;
			break;
		default:
			thread->PopFromCallstack();
			return;
		}

		//  Tail entered from state 4 (gate 4 passed) and from the
		//  body below when the lod check does not install.
		auto tailSleep = [&]() {
			if (parameters[0x04 / sizeof(uint32_t)] != 0)
			{
				thread->SetCurrentStackState(5);
				FrameWaitTail(thread);
			}
			else
			{
				thread->SetCurrentStackState(7);
				thread->SetSleepTime(0.5f, false);
			}
		};
		auto body = [&]() {
			Node* const soundNode = ParamNode(node, 0x08);
			if (!soundNode)
			{
				node->TriggerGlobalScript(0x67, nullptr);
				if (!gate(3))
					return;
				framePark1();
				return;
			}
			if (parameters[0x18 / sizeof(uint32_t)] != 0)
			{
				framePark1();
				return;
			}
			(void)node->GetLodDistance();
			uint32_t propWord = 0;
			soundNode->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&propWord);
			const float lod = node->GetLodDistance();
			const float prop = *reinterpret_cast<const float*>(&propWord);
			if (lod > prop)
			{
				thread->StoreMethodInformation(&Handler_7297B0, -1, &Handler_729600,
				                               node, (Scriptbaked*)GlobalScriptsArray[302]);
				if (!gate(4))
					return;
			}
			tailSleep();
		};
		body();
	}

	//  Purpose: distance-gated watcher thread handler @0x729D60
	//  (thread handler for methods 0x67/0x313/0x314; 2 truth
	//  locals, jump table @0x72A120 states 0..14; objdump):
	//  state 0 AdjustStackSize(2), slot0 = 1, journal 4,
	//  params+0x14 = 2; no sound node (params+0x08 == 0) sends -4
	//  to Cache+0x2A8, gate(4), journals 2, zeroes params+0x0C
	//  into the common tail; with a sound node: _86A250 slot
	//  0x47 (@0x86A250) on params+0x0C, gate(1), _86A250 slot
	//  0x48 with pair {params+0x08, Cache params+0x1FC}, gate(2),
	//  ForceLodCalculation (@0x88D0F0), gate(3) into common.
	//  Common: sound node gone -> journal 4, params+0x14 = 0,
	//  install (Handler_729D60, nullptr) phase -1, gate(5) back
	//  to common; sound node present -> lod branch: poll
	//  property 0xE2 (@0x86A6A0) on params+0x08; != 1 goes to the
	//  sleep tail; params+0x0C == 0 sends -4, gate(6), installs
	//  (Handler_729D60, Handler_7297B0) phase -1 against
	//  GlobalScriptsArray[302], gate(7) into the lod check.
	//  Lod check: GetLodDistance vs property 0x1DD poll on
	//  params+0x08; lod > prop (ordered test) or emitter not
	//  playing (IsPlaying @0x89AE70 on params+0x0C) goes to
	//  _86A250 slot 0x44, gate(8), send -4, gate(9), journal 2,
	//  params+0x0C = 0, reinstall (Handler_729D60,
	//  Handler_7297B0), gate(10); playing with
	//  emitter+0x40 == this node skips to the sleep tail.
	//  Sleep tail: params+0x04 set -> state 11 + frame wait,
	//  else state 13 + SetSleepTime(0.5f, false). States 11/12
	//  gate(12), 13/14 gate(14) into common. Release drops 2
	//  stack words + PopFromCallstack.
	static void Handler_729D60(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		auto releaseTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  Returns false when the caller must stop (gate 1 plain
		//  return, gate -1 released into releaseTail); a missing
		//  saved ref falls through as native.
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
		auto sleepTail = [&]() {
			if (parameters[0x04 / sizeof(uint32_t)] != 0)
			{
				thread->SetCurrentStackState(11);
				FrameWaitTail(thread);
			}
			else
			{
				thread->SetCurrentStackState(13);
				thread->SetSleepTime(0.5f, false);
			}
		};
		auto lodCheck = [&]() -> bool {
			Node* const emitter = ParamNode(node, 0x0C);
			if (!emitter)
				return true;
			(void)node->GetLodDistance();
			uint32_t propWord = 0;
			if (Node* soundNode = ParamNode(node, 0x08))
				soundNode->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&propWord);
			const float lod = node->GetLodDistance();
			const float prop = *reinterpret_cast<const float*>(&propWord);
			if (lod > prop)
				return true;
			const bool playing = ((const LoopSoundPlaceholder*)(const void*)emitter)->IsPlaying_89AE70();
			if (!playing)
				return true;
			const Node* const emitterParent =
				(Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x40);
			return emitterParent != node;
		};

		int phase = thread->CurrentStackState();
		if (phase == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 1;
			node->_86B4B0(4);
			parameters[0x14 / sizeof(uint32_t)] = 2;
			if (parameters[0x08 / sizeof(uint32_t)] == 0)
			{
				SendToCache2A8(node, -4);
				if (!gate(4))
					return;
				node->_86B4B0(2);
				parameters[0x0C / sizeof(uint32_t)] = 0;
				phase = 5;
			}
			else
			{
				if (Node* emitter = ParamNode(node, 0x0C))
					emitter->_86A250(0x47, nullptr);
				phase = 1;
			}
		}

		switch (phase)
		{
		case 1:
			if (!gate(1))
				return;
			break;
		case 2:
			if (!gate(2))
				return;
			break;
		case 3:
			if (!gate(3))
				return;
			phase = 5;
			break;
		case 4:
			if (!gate(4))
				return;
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
			phase = 5;
			break;
		case 6:
			if (!gate(6))
				return;
			break;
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
			sleepTail();
			return;
		case 11:
		case 12:
			if (!gate(12))
				return;
			phase = 5;
			break;
		case 13:
		case 14:
			if (!gate(14))
				return;
			phase = 5;
			break;
		case 5:
			break;
		default:
			releaseTail();
			return;
		}

		if (phase == 1 || phase == 2 || phase == 3)
		{
			//  Post-_86A250 (0x47) segments: gate(1)/gate(2) above
			//  land here on re-entry at states 1/2; state 0 above
			//  falls through gate(1) directly.
			if (phase == 1)
			{
				uint32_t pair[2] = { parameters[0x08 / sizeof(uint32_t)],
				                     ParamWord(CacheScriptNode, 0x1FC) };
				if (Node* emitter = ParamNode(node, 0x0C))
					emitter->_86A250(0x48, pair);
				if (!gate(2))
					return;
			}
			node->ForceLodCalculation();
			if (!gate(3))
				return;
			phase = 5;
		}
		else if (phase == 6 || phase == 7)
		{
			if (phase == 6)
			{
				thread->StoreMethodInformation(&Handler_729D60, -1, &Handler_7297B0,
				                               node, (Scriptbaked*)GlobalScriptsArray[302]);
				if (!gate(7))
					return;
			}
			//  Lod check fallthrough (phase 7).
			if (!lodCheck())
			{
				sleepTail();
				return;
			}
			if (Node* emitter = ParamNode(node, 0x0C))
				emitter->_86A250(0x44, nullptr);
			if (!gate(8))
				return;
			phase = 8;
		}

		if (phase == 8)
		{
			SendToCache2A8(node, -4);
			if (!gate(9))
				return;
			phase = 9;
		}
		if (phase == 9)
		{
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
			thread->StoreMethodInformation(&Handler_729D60, -1, &Handler_7297B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[302]);
			if (!gate(10))
				return;
			sleepTail();
			return;
		}

		//  Common tail (phase 5): no sound node installs the stop
		//  pair and re-gates; with a sound node, the lod branch.
		for (;;)
		{
			if (parameters[0x08 / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(4);
				parameters[0x14 / sizeof(uint32_t)] = 0;
				thread->StoreMethodInformation(&Handler_729D60, -1, nullptr, node, nullptr);
				if (!thread->HasCallStackRef())
					continue;
				if (!gate(5))
					return;
				continue;
			}
			uint32_t modeWord = 0;
			if (Node* soundNode = ParamNode(node, 0x08))
				soundNode->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&modeWord);
			if (modeWord != 1)
			{
				sleepTail();
				return;
			}
			if (parameters[0x0C / sizeof(uint32_t)] == 0)
			{
				SendToCache2A8(node, -4);
				if (!gate(6))
					return;
				thread->StoreMethodInformation(&Handler_729D60, -1, &Handler_7297B0,
				                               node, (Scriptbaked*)GlobalScriptsArray[302]);
				if (!gate(7))
					return;
			}
			if (!lodCheck())
			{
				sleepTail();
				return;
			}
			if (Node* emitter = ParamNode(node, 0x0C))
				emitter->_86A250(0x44, nullptr);
			if (!gate(8))
				return;
			SendToCache2A8(node, -4);
			if (!gate(9))
				return;
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
			thread->StoreMethodInformation(&Handler_729D60, -1, &Handler_7297B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[302]);
			if (!gate(10))
				return;
			sleepTail();
			return;
		}
	}

	//  Purpose: paired state for method 0x67 (@0x729720,
	//  objdump): stops the emitter (params+0x0C _86A250 slot
	//  0x44) when set (gated into the Decrease tail), sends -4
	//  to Cache+0x2A8 (gated), journals 2 and 4, zeroes
	//  params+0x0C/+0x14, installs (Handler_729600, nullptr)
	//  phase -1; tail DecreaseStateMessageCount.
	static void State_729720(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		if (Node* emitter = ParamNode(node, 0x0C))
		{
			emitter->_86A250(0x44, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendToCache2A8(node, -4);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_729600, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x67 (@0x7299D0,
	//  objdump): sends -4 to Cache+0x2A8 (gated into the
	//  Decrease tail), journals 2 and 4, zeroes
	//  params+0x0C/+0x14, installs (Handler_7297B0, nullptr)
	//  phase -1; tail Decrease.
	static void State_7299D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		SendToCache2A8(node, -4);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_7297B0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x729AD0,
	//  objdump): journals 1, zeroes params+0x08, journals 2,
	//  zeroes params+0x0C; tail Decrease (via jmp @0x48CD50).
	static void State_729AD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = 0;
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xE6 (@0x729B10,
	//  objdump): journals 1, stores args[0] to params+0x08;
	//  when args[0] is set and HasPropertyId(Cache params+0x17C)
	//  (@0x86A130) on it holds, pairs Handler_729A50 with
	//  Handler_729600 phase 0 (@0x48CE10, GlobalScriptsArray[302]);
	//  tail Decrease.
	static void State_729B10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t argWord = args ? *reinterpret_cast<const uint32_t*>(args) : 0;
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = argWord;
		if (argWord != 0)
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x17C) };
			Node* const argNode = (Node*)(uintptr_t)argWord;
			argNode->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				thread->StoreMethodInformation(&Handler_729A50, 0, &Handler_729600,
				                               node, (Scriptbaked*)GlobalScriptsArray[302]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x729B90,
	//  objdump): journals 1, zeroes params+0x08, sends -4 to
	//  Cache+0x2A8; when no saved callstack ref remains,
	//  journals 2 and zeroes params+0x0C; tail Decrease.
	static void State_729B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = 0;
		SendToCache2A8(node, -4);
		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x729C00,
	//  objdump): ClearNodePairIfTaggedForUnload (@0x629490)
	//  under CommonScriptNode on params+0x08 (journal 1, store
	//  back, gated), then the same on params+0x0C (journal 2,
	//  store back); tail Decrease (HUD_mission State_6D86D0
	//  shape, CurrentScriptNode left at CommonScriptNode).
	static void State_729C00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		uint32_t pair[2] = { 0, parameters[0x08 / sizeof(uint32_t)] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t pair2[2] = { 0, parameters[0x0C / sizeof(uint32_t)] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair2);
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = pair2[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x7E (@0x729C90,
	//  objdump): journals 5, sets params+0x18 = 1, and when the
	//  params+0x0C emitter is set dispatches _86A250 slot 0x45
	//  (@0x86A250, null args) on it; tail Decrease.
	static void State_729C90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = 1;
		if (Node* emitter = ParamNode(node, 0x0C))
			emitter->_86A250(0x45, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xDB (@0x729CD0,
	//  objdump): journals 5, clears params+0x18, and when the
	//  params+0x0C emitter is set dispatches _86A250 slot 0x47
	//  on it; tail Decrease.
	static void State_729CD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = 0;
		if (Node* emitter = ParamNode(node, 0x0C))
			emitter->_86A250(0x47, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x309 (@0x729D10,
	//  objdump): writes slot0 (Handler_729A50's truth local) =
	//  IsPlaying (@0x89AE70) of the params+0x0C emitter (0 when
	//  unset) into *args; tail Decrease.
	static void State_729D10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int32_t slot0 = 0;
		if (Node* emitter = ParamNode(node, 0x0C))
		{
			slot0 = ((const LoopSoundPlaceholder*)(const void*)emitter)->IsPlaying_89AE70() ? 1 : 0;
		}
		thread->CurrentLocalSlot(0) = slot0;
		if (args)
			*reinterpret_cast<int32_t*>(args) = slot0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x313 (@0x72A160,
	//  objdump): slot1 (Handler_729D60's second truth local) =
	//  (poll property 0xE2 (@0x86A6A0) on params+0x08 == 1);
	//  when slot1 == 0: journal 1, params+0x08 = 0, send -4 to
	//  Cache+0x2A8 (gated), journal 2, journal 4, params+0x0C/
	//  +0x14 = 0, install (Handler_729D60, nullptr) phase -1;
	//  tail Decrease.
	static void State_72A160(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		thread->CurrentLocalSlot(1) = 0;
		if (Node* soundNode = ParamNode(node, 0x08))
		{
			uint32_t modeWord = 0;
			soundNode->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&modeWord);
			if (modeWord == 1)
				thread->CurrentLocalSlot(1) = 1;
		}
		if (thread->CurrentLocalSlot(1) == 0)
		{
			node->_86B4B0(1);
			parameters[0x08 / sizeof(uint32_t)] = 0;
			SendToCache2A8(node, -4);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(2);
				node->_86B4B0(4);
				parameters[0x0C / sizeof(uint32_t)] = 0;
				parameters[0x14 / sizeof(uint32_t)] = 0;
				thread->StoreMethodInformation(&Handler_729D60, -1, nullptr, node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x67 (@0x72A220,
	//  objdump): journals 1, zeroes params+0x08; stops the
	//  params+0x0C emitter (_86A250 slot 0x44, gated), sends -4
	//  to Cache+0x2A8 (gated), journals 2 and 4, zeroes
	//  params+0x0C/+0x14, installs (Handler_729D60, nullptr)
	//  phase -1; tail Decrease.
	static void State_72A220(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = 0;
		if (Node* emitter = ParamNode(node, 0x0C))
		{
			emitter->_86A250(0x44, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendToCache2A8(node, -4);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_729D60, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x314 (@0x72A2C0,
	//  objdump): installs (Handler_729D60, Handler_7297B0)
	//  phase -1 (@0x48CDF0, GlobalScriptsArray[302]) on the
	//  current node; tail Decrease.
	static void State_72A2C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_729D60, -1, &Handler_7297B0,
		                               node, (Scriptbaked*)GlobalScriptsArray[302]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x312 (@0x72A2F0,
	//  objdump): journals 2, stores args[0] to params+0x0C.
	//  params+0x18 == 0: installs (Handler_729600,
	//  Handler_729D60) phase -1 (GlobalScriptsArray[302]),
	//  tail Decrease. Otherwise: sends -4 to Cache+0x2A8
	//  (gated), journals 2, zeroes params+0x0C, installs
	//  (Handler_729600, Handler_7297B0) phase -1; tail Decrease.
	static void State_72A2F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const uint32_t argWord = args ? *reinterpret_cast<const uint32_t*>(args) : 0;
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = argWord;
		if (parameters[0x18 / sizeof(uint32_t)] == 0)
		{
			thread->StoreMethodInformation(&Handler_729600, -1, &Handler_729D60,
			                               node, (Scriptbaked*)GlobalScriptsArray[302]);
			thread->DecreaseStateMessageCount();
			return;
		}
		SendToCache2A8(node, -4);
		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
			thread->StoreMethodInformation(&Handler_729600, -1, &Handler_7297B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[302]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("LoopSoundPlaceholder", "NodeSpatial", false, true);
		inst->AddMember(0xaa5, (char*)"false", 0);
		inst->AddMember(0xaa6, nullptr, 0);
		inst->AddMember(0xaa7, nullptr, 0);
		inst->AddMember(0xaa8, nullptr, 0);
		inst->AddMember(0xaa4, (char*)"0", 0);
		inst->AddMember(0xaa9, (char*)"false", 0);
		inst->SetField60(&Handler_729A50);
		inst->AddMethod(0x67, &Handler_7297B0, &State_7299D0);
		inst->AddMethod(0x67, &Handler_729600, &State_729720);
		inst->AddMethod(0x67, &Handler_729D60, &State_72A220);
		inst->AddMethod(0x7e, &Handler_729A50, &State_729C90);
		inst->AddMethod(0xdb, &Handler_729A50, &State_729CD0);
		inst->AddMethod(0xe6, &Handler_729A50, &State_729B10);
		inst->AddMethod(0x13a, &Handler_729A50, &State_729AD0);
		inst->AddMethod(0x13c, &Handler_729A50, &State_729C00);
		inst->AddMethod(0x144, &Handler_729A50, &State_729B90);
		inst->AddMethod(0x309, &Handler_729A50, &State_729D10);
		inst->AddMethod(0x312, &Handler_729600, &State_72A2F0);
		inst->AddMethod(0x313, &Handler_729D60, &State_72A160);
		inst->AddMethod(0x314, &Handler_729D60, &State_72A2C0);
		inst->AddLocal(&Handler_729A50, tTRUTH);
		inst->AddLocal(&Handler_729600, nullptr);
		inst->AddLocal(&Handler_729D60, tTRUTH);
		inst->AddLocal(&Handler_729D60, tTRUTH);
		inst->AddLocal(&Handler_7297B0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

LoopSoundPlaceholder::Create();
