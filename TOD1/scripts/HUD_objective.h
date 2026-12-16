//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6DAEE0, Handler_6D8F70 @0x6D8F70 (field_60), Handler_6D8FE0
//    @0x6D8FE0, Handler_6D9770 @0x6D9770, State_6D96A0 @0x6D96A0,
//    State_6D96F0 @0x6D96F0, State_6D9DD0 @0x6D9DD0, State_6D9E70 @0x6D9E70,
//    State_6D9F10 @0x6D9F10, State_6D9FC0 @0x6D9FC0, State_6DA2A0 @0x6DA2A0,
//    plus unregistered helpers Helper_6D9050, Helper_6D91E0,
//    Helper_6D9370 and the shared Helper_62C0F0 border layout.
//
//  HUD objective text box: resolves Objective_TB/_Outline and the nine
//  Objective_BG* pieces, sizes/positions the box and its border around
//  the Cache text geometry, then Handler_6D9770 ticks the hold timer
//  (params+0x30) down before fading every piece out through the
//  Cache+0x254 sender (@0x869E60, script -5). StoreMethodInformation
//  pairs install against GlobalScriptsArray[333] (@0xA3BCD8) or with a
//  null script where native passes 0. Null guards are port-side
//  (native dereferences directly).
class HUD_objective : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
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
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: read a float parameter at a node's parameters byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0.0f;
		return *(const float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when Common params+0x88 is set or target null; else
	//  SetFlags(flags & 0xFFE) on the target node.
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
	//  when target == CurrentScriptNode params+0x84, params+0x88 is
	//  set, or target null; else SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: native @0x62C0F0 border layout (HUD_tutorial.h copy):
	//  size the BG piece (buf[0]) to the text piece size (buf[9]) +10,
	//  offset it by {-5,-9}, stamp opacity 0.55, then place the eight
	//  edge/corner pieces at half-size offsets with opacity 1.0 and the
	//  native angles (property 0x10E); straight edges 5..8 take the BG
	//  sprite size. Null pieces are skipped (port guard).
	static void Helper_62C0F0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		auto piece = [&](int i) -> Node* {
			Node* const n = (Node*)(uintptr_t)buf[i];
			return (n && (uintptr_t)n >= 0x1000000 && ((uintptr_t)n & 3) == 0) ? n : nullptr;
		};
		Node* const bg = piece(0);
		Node* const text = piece(9);
		if (!bg || !text)
			return;

		Vector4f textSize;
		((Sprite*)text)->GetSpriteSize(textSize);
		((Sprite*)bg)->SetSpriteSize(Vector4f(textSize.x + 10.0f, textSize.y + 10.0f, textSize.z, 0.0f));

		Vector4f textPos;
		text->GetPos(textPos);
		bg->SetPos(Vector4f(textPos.x - 5.0f, textPos.y - 9.0f, textPos.z, 0.0f));

		const float opacity55 = 0.55f;
		bg->CallPropertySetter(0x28, &opacity55);

		Vector4f bgPos;
		bg->GetPos(bgPos);
		Vector4f bgSize;
		((Sprite*)bg)->GetSpriteSize(bgSize);

		const float one = 1.0f;
		struct PieceAngle { int index; float angle; bool hasAngle; };
		const PieceAngle pieces[] = {
			{2, 0.0f, false}, {1, 90.0f, true}, {4, -90.0f, true}, {3, 180.0f, true},
			{5, 0.0f, false}, {6, 0.0f, false}, {7, 0.0f, false}, {8, 0.0f, false},
		};
		for (const PieceAngle& p : pieces)
		{
			Node* const node = piece(p.index);
			if (!node)
				continue;
			if (p.index >= 5)
				((Sprite*)node)->SetSpriteSize(Vector4f(bgSize.x, bgSize.y, bgSize.z, 0.0f));
			Vector4f pieceSize;
			((Sprite*)node)->GetSpriteSize(pieceSize);
			node->SetPos(Vector4f(bgPos.x - pieceSize.x * 0.5f - 2.0f,
			                      bgPos.y - pieceSize.y * 0.5f - 2.0f,
			                      bgPos.z, 0.0f));
			if (p.hasAngle)
				node->CallPropertySetter(0x10E, &p.angle);
			node->CallPropertySetter(0x28, &one);
		}
	}

	//  Purpose: Cache+0x254 sender (@0x869E60): send `scriptId` with
	//  buffer {targetWord, valueBits} through the Cache params+0x254
	//  node's params+0x60 node script (native this for every
	//  -5/-4 fade send in this file; camera_gfx_ctrl SendScript
	//  precedent, routed through the target node's baked script).
	static void Send254_60(const uint32_t targetWord, const int scriptId, const float value)
	{
		Node* const sender = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60);
		if (!sender || !sender->m_ScriptEntity || !sender->m_ScriptEntity->Script)
			return;
		uint32_t buf[2] = {targetWord, 0};
		*(float*)&buf[1] = value;
		sender->m_ScriptEntity->Script->_48A7E0(sender, scriptId, buf);
	}

	//  Purpose: park epilogue shared by Handler_6D8F70/Handler_6D8FE0
	//  (native blocks @0x6D8FA0/@0x6D9010): state 1, Sleeping set /
	//  SleepRealTime cleared, scene time read (the bit-25 test after
	//  the flag update is dead), sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: frame-wait tail (native @0x6D98xx blocks): wait one
	//  frame on Scene::TotalFrames+1 (@A3DCE4) when scene-time synced,
	//  else Scene::NewFrameNumber+1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: disable sweep @0x6D9050 (called by State_6D96F0,
	//  State_6D9DD0, State_6D9E70, Helper_6D9370 and State_6DA2A0):
	//  run Helper_62E140 under CommonScriptNode on params+0x0C..
	//  +0x2C (nine words, step 4), bailing on a saved callstack ref
	//  after each word but the last.
	static void Helper_6D9050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		for (int off = 0x0C; off <= 0x2C; off += 4)
		{
			int target = (int)node->m_Parameters[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (off != 0x2C && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: enable sweep @0x6D91E0 (called by State_6D9F10 and
	//  State_6DA2A0): same params+0x0C..+0x2C sweep as Helper_6D9050
	//  but through Helper_62E110 under CommonScriptNode.
	static void Helper_6D91E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		for (int off = 0x0C; off <= 0x2C; off += 4)
		{
			int target = (int)node->m_Parameters[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (off != 0x2C && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: objective build helper @0x6D9370 (called by
	//  State_6D96A0 with an out-int slot): resolve Objective_TB/
	//  _Outline, Objective_BG and its eight edge/corner pieces into
	//  params+0x04..+0x2C (journals 0..10, bailing on a saved ref
	//  after each); scale the TB to {0.8,0.8,0.8,0} (@0x8FD200),
	//  disable it under Common, copy that scale onto the outline,
	//  blacken the outline text colour (@0x8FCFE0), disable it, run
	//  Helper_6D9050 under the restored current node and set *out = 1
	//  when no callstack ref remains.
	static void Helper_6D9370(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		struct ResolveStep { const char* name; int offset; int journal; };
		static const ResolveStep steps[] = {
			{"Objective_TB", 0x04, 0}, {"Objective_TB_Outline", 0x08, 1},
			{"Objective_BG", 0x0C, 2}, {"Objective_BG_Top_Right", 0x10, 3},
			{"Objective_BG_Top_Left", 0x14, 4}, {"Objective_BG_Bottom_Right", 0x18, 5},
			{"Objective_BG_Bottom_Left", 0x1C, 6}, {"Objective_BG_Top", 0x20, 7},
			{"Objective_BG_Bottom", 0x24, 8}, {"Objective_BG_Right", 0x28, 9},
			{"Objective_BG_Left", 0x2C, 10},
		};
		for (int i = 0; i < 11; ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)steps[i].name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(steps[i].journal);
			params[steps[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		const float scale[4] = {0.8f, 0.8f, 0.8f, 0.0f};
		if (Node* const tb = ParamNode(node, 0x04))
			((TextBox*)tb)->SetTextScale(scale);
		{
			int target = (int)params[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}
		{
			Vector4f tbScale(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const tb = ParamNode(node, 0x04))
				((TextBox*)tb)->GetTextScale(tbScale);
			if (Node* const outline = ParamNode(node, 0x08))
				((TextBox*)outline)->SetTextScale((const float*)&tbScale);
		}
		if (Node* const outline = ParamNode(node, 0x08))
			((TextBox*)outline)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
		{
			int target = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6D9050(thread, nullptr);
		if (!thread->HasCallStackRef() && out)
			*out = 1;
	}

	//  Purpose: park handler @0x6D8F70 (field_60; thread handler of
	//  method 0x13A): state 0 falls into the park epilogue; states 1/2
	//  gate PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns); any other state releases.
	static void Handler_6D8F70(ScriptThread* thread)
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
		ParkTail(thread);
	}

	//  Purpose: park handler @0x6D8FE0 (thread handler of methods
	//  0x1C9/0x49B): identical shape to Handler_6D8F70 (@0x6D9010 park
	//  block; states 1/2 gate pop(2), default releases).
	static void Handler_6D8FE0(ScriptThread* thread)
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
		ParkTail(thread);
	}

	//  Purpose: objective hold/fade ticker @0x6D9770 (thread handler of
	//  methods 0x1EE/0x3D3/0x457/0x458, 2 locals {truth, frameBase};
	//  switch states 0..17): state 0 adjusts by 2 and, when the hold
	//  timer (params+0x30) is <= 0, jumps to state 0x10 sleeping -1;
	//  otherwise seeds local 1 from the Cache+0x274 node's params+0x04.
	//  States 1/2 gate pop(2); 3/4 gate pop(4) into the frame-threshold
	//  check; 5..15 enter the fade chain at their gates (pop 5..15).
	//  Timer body: while timer >= 0, when local 0 is clear journal 0xB
	//  and decrement the timer by Scene::RealTimePassed, then frame-wait
	//  at state 1. When timer < 0 and the Cache frame word is still
	//  below local1-1+timer*100, frame-wait at state 3; otherwise journal
	//  0xB, send script -5 (0.3) for the TB, zero the timer, then chain
	//  sends for the outline and — gated on each piece's property 0x28
	//  being > 0 — the nine BG pieces. States 16/17 and the chain exits
	//  release (stack -= 2, PopFromCallstack) except pop==1 returns.
	static void Handler_6D9770(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto timerF = [&]() -> float& { return *(float*)&params[0x30 / sizeof(uint32_t)]; };

		auto release = [&]()
		{
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto frameWaitDone = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)state;
			FrameWaitTail(thread);
		};
		auto cacheFrame = [&]() -> int
		{
			return (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04);
		};
		auto belowThreshold = [&]() -> bool
		{
			return cacheFrame() < local(1) - 1 + (int)(timerF() * 100.0f);
		};
		auto sendMinus5 = [&](int offset)
		{
			Send254_60(params[offset / sizeof(uint32_t)], -5, 0.3f);
		};

		bool fromCase7 = false;
		float prop28Top = 0.0f;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			if (timerF() <= 0.0f)
			{
				thread->GetCurrentStackElement()->m_Current = 0x10;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			local(1) = cacheFrame();
			goto commonTimer;

		case 1:
		case 2:
			{
				const int r = gate(2);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			goto commonTimer;

		case 3:
		case 4:
			{
				const int r = gate(4);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			goto thresholdCheck;

		case 5:
			goto case5;
		case 6:
			goto case6;
		case 7:
			fromCase7 = true;
			goto case7gate;
		case 8:
			goto case8;
		case 9:
			goto case9;
		case 10:
			goto case10;
		case 11:
			goto case11;
		case 12:
			goto case12;
		case 13:
			goto case13;
		case 14:
			goto case14;
		case 15:
			goto case15;

		case 16:
		case 17:
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(0x11) == 1)
				return;
			release();
			return;

		default:
			release();
			return;
		}

	commonTimer:
		if (0.0f <= timerF())
		{
			if (local(0) == 0)
			{
				node->_86B4B0(0xB);
				timerF() = timerF() - Scene::RealTimePassed;
			}
			frameWaitDone(1);
			return;
		}
		if (belowThreshold())
			goto thresholdCheck;
		node->_86B4B0(0xB);
		sendMinus5(0x04);
		params[0x30 / sizeof(uint32_t)] = 0;
		goto case5;

	thresholdCheck:
		if (belowThreshold())
		{
			frameWaitDone(3);
			return;
		}
		node->_86B4B0(0xB);
		sendMinus5(0x04);
		params[0x30 / sizeof(uint32_t)] = 0;
		goto case5;

	case5:
		{
			const int r = gate(5);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x08);
	case6:
		{
			const int r = gate(6);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		if (Node* const bg = ParamNode(node, 0x0C))
			bg->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28Top);
		if (prop28Top > 0.0f)
			sendMinus5(0x0C);
	case7gate:
		if (fromCase7 || prop28Top > 0.0f)
		{
			const int r = gate(7);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		{
			float prop28 = 0.0f;
			if (Node* const bg = ParamNode(node, 0x10))
				bg->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28);
			if (!(prop28 > 0.0f))
			{
				release();
				return;
			}
		}
		sendMinus5(0x10);
	case8:
		{
			const int r = gate(8);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x14);
	case9:
		{
			const int r = gate(9);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x18);
	case10:
		{
			const int r = gate(10);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x1C);
	case11:
		{
			const int r = gate(11);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x20);
	case12:
		{
			const int r = gate(12);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x24);
	case13:
		{
			const int r = gate(13);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x28);
	case14:
		{
			const int r = gate(14);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		sendMinus5(0x2C);
	case15:
		if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(0xF) == 1)
			return;
		release();
	}

	//  Purpose: paired state for method 0x13A (@0x6D96A0, objdump):
	//  run Helper_6D9370(thread, &out); when out is set, install the
	//  Handler_6D8F70 -> Handler_6D8FE0 pair in phase 0 against
	//  GlobalScriptsArray[333] on the current node; Decrease tail.
	static void State_6D96A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6D9370(thread, &out);
		if (out != 0)
			thread->StoreMethodInformation(&Handler_6D8F70, 0, &Handler_6D8FE0,
			                               node, (Scriptbaked*)GlobalScriptsArray[333]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x49B (@0x6D96F0, objdump):
	//  Helper_62E140 under CommonScriptNode on params+0x04 then
	//  params+0x08 (each gated on no saved callstack ref), restore
	//  CurrentScriptNode and run Helper_6D9050; Decrease tail.
	static void State_6D96F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int target = (int)params[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &target);
		if (!thread->HasCallStackRef())
		{
			target = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6D9050(thread, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1EE (@0x6D9DD0, objdump):
	//  same Helper_62E140 pair on params+0x04/+0x08 and Helper_6D9050
	//  as State_6D96F0; when no callstack ref remains afterwards,
	//  install Handler_6D9770 with a null second handler in phase -1
	//  (null node script) on the current node; Decrease tail.
	static void State_6D9DD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int target = (int)params[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &target);
		if (!thread->HasCallStackRef())
		{
			target = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6D9050(thread, nullptr);
				if (!thread->HasCallStackRef())
					thread->StoreMethodInformation(&Handler_6D9770, -1, nullptr, node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x458 (@0x6D9E70, objdump):
	//  Helper_62E140 pair on params+0x04/+0x08 and Helper_6D9050 as
	//  State_6D96F0; when no callstack ref remains, set thread local 0
	//  to 1 (re-arms the ticker's decrement gate); Decrease tail.
	static void State_6D9E70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int target = (int)params[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &target);
		if (!thread->HasCallStackRef())
		{
			target = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6D9050(thread, nullptr);
				if (!thread->HasCallStackRef())
					thread->CurrentLocalSlot(0) = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x457 (@0x6D9F10, objdump):
	//  Helper_62E110 pair on params+0x04/+0x08 under CommonScriptNode;
	//  when params+0x34 is set, restore CurrentScriptNode and run
	//  Helper_6D91E0 (bailing to Decrease on a saved ref); otherwise
	//  (or after a clean Helper_6D91E0 pass) set thread local 0 to 0;
	//  Decrease tail.
	static void State_6D9F10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int target = (int)params[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &target);
		if (!thread->HasCallStackRef())
		{
			target = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (!thread->HasCallStackRef())
			{
				bool bail = false;
				if (params[0x34 / sizeof(uint32_t)] != 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_6D91E0(thread, nullptr);
					bail = thread->HasCallStackRef();
				}
				if (!bail)
					thread->CurrentLocalSlot(0) = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3D3 (@0x6D9FC0, objdump):
	//  send script -5 with 0.3f through the Cache+0x254 sender for
	//  params+0x04 and params+0x08 (each gated on no saved callstack
	//  ref); when params+0x34 is set, continue the chain over
	//  params+0x0C..+0x2C the same way; Decrease tail.
	static void State_6D9FC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto send = [&](int offset) { Send254_60(params[offset / sizeof(uint32_t)], -5, 0.3f); };

		send(0x04);
		if (!thread->HasCallStackRef())
		{
			send(0x08);
			if (!thread->HasCallStackRef() && params[0x34 / sizeof(uint32_t)] != 0)
			{
				for (int off = 0x0C; off <= 0x2C; off += 4)
				{
					send(off);
					if (thread->HasCallStackRef())
						break;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1C9 (@0x6DA2A0, objdump):
	//  show/layout the objective box from the 5-word arg block
	//  {slotIndex, timerWord, triggerNodeWord, modeWord, topFlag}.
	//  Journals 12, stores modeWord to params+0x34, triggers
	//  (0x48,0xD3) with triggerNodeWord on the TB (params+0x04); stamps
	//  the text slot, colours the TB {1,1,0.9}, sizes it from Cache
	//  geometry (x = Cache80-Cache94*2-30, or Cache80 when topFlag),
	//  using its actual box height for the middle sizing pass; stamps
	//  opacity 1.0 and positions it (topFlag: {0, Cache84*0.5}, else
	//  {Cache94+15, Cache84*0.1}). Runs Helper_62C0F0 over the nine BG
	//  pieces + TB, re-sizes/re-positions the TB, triggers (0x48,0xD3)
	//  on the outline (params+0x08), copies the TB size/pos+{2,2} and
	//  opacity 1.0 onto it. When the scene word at +0x5C == 1, enables
	//  TB+outline (Helper_62E110) and Helper_6D91E0; otherwise sends
	//  script -4 (0.4) for TB+outline, then either Helper_6D9050
	//  (params+0x34 == 0) or the opacity chain (0.51/0.31 first piece,
	//  then 1.0/0.0) over the BG pieces plus script -4 sends for all
	//  eleven pieces. Finally journals 0xB, stores timerWord to
	//  params+0x30 and installs the Handler_6D8FE0 -> Handler_6D9770
	//  pair in phase 0 against GlobalScriptsArray[333]; Decrease tail.
	//  Saved-callstack-ref bails go straight to the Decrease tail.
	static void State_6DA2A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t* const a = (uint32_t*)args;
		const bool topFlag = a[4] != 0;

		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = a[3];
		{
			int triggerWord = (int)a[2];
			if (Node* const tb = ParamNode(node, 0x04))
				tb->TriggerScript(0x48, 0xD3, (const uint8_t*)&triggerWord);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const tb = ParamNode(node, 0x04))
		{
			((TextBox*)tb)->SetTextSlotIndex((int)a[0]);
			((TextBox*)tb)->SetTextColor(ColorRGB(1.0f, 1.0f, 0.9f, 0.0f));

			Vector4f tbSize(0.0f, 0.0f, 0.0f, 0.0f);
			((Sprite*)tb)->GetSpriteSize(tbSize);
			const float cache80 = ParamFloat(CacheScriptNode, 0x80);
			const float cache94 = ParamFloat(CacheScriptNode, 0x94);
			const float cache84 = ParamFloat(CacheScriptNode, 0x84);
			const float leftX = (cache80 - cache94 * 2.0f) - 30.0f;
			((Sprite*)tb)->SetSpriteSize(Vector4f(leftX, tbSize.y, tbSize.z, 0.0f));

			((Sprite*)tb)->GetSpriteSize(tbSize);
			Vector4f boxSize(0.0f, 0.0f, 0.0f, 0.0f);
			((TextBox*)tb)->GetActualBoxSize(boxSize);
			((Sprite*)tb)->SetSpriteSize(Vector4f(tbSize.x, boxSize.y, tbSize.z, 0.0f));

			((Sprite*)tb)->GetSpriteSize(tbSize);
			const float widthX = topFlag ? cache80 : leftX;
			((Sprite*)tb)->SetSpriteSize(Vector4f(widthX, tbSize.y, tbSize.z, 0.0f));

			const float one = 1.0f;
			tb->CallPropertySetter(0x28, &one);
			if (topFlag)
				tb->SetPos(Vector4f(0.0f, cache84 * 0.5f, 0.0f, 0.0f));
			else
				tb->SetPos(Vector4f(cache94 + 15.0f, cache84 * 0.1f, 0.0f, 0.0f));
		}

		{
			uint32_t corners[10];
			const int offs[9] = {0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x2C};
			for (int i = 0; i < 9; ++i)
				corners[i] = params[offs[i] / sizeof(uint32_t)];
			corners[9] = params[0x04 / sizeof(uint32_t)];
			Helper_62C0F0(thread, corners);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			Node* const tb = ParamNode(node, 0x04);
			Vector4f tbSize(0.0f, 0.0f, 0.0f, 0.0f);
			if (tb)
				((Sprite*)tb)->GetSpriteSize(tbSize);
			const float cache80 = ParamFloat(CacheScriptNode, 0x80);
			const float cache94 = ParamFloat(CacheScriptNode, 0x94);
			const float cache84 = ParamFloat(CacheScriptNode, 0x84);
			const float leftX = (cache80 - cache94 * 2.0f) - 30.0f;
			if (tb)
				((Sprite*)tb)->SetSpriteSize(Vector4f(leftX, tbSize.y, tbSize.z, 0.0f));
			if (tb)
				tb->SetPos(Vector4f(cache94 + 15.0f, cache84 * (topFlag ? 0.5f : 0.1f), 0.0f, 0.0f));
		}

		{
			int triggerWord = (int)a[2];
			if (Node* const outline = ParamNode(node, 0x08))
				outline->TriggerScript(0x48, 0xD3, (const uint8_t*)&triggerWord);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const outline = ParamNode(node, 0x08))
		{
			((TextBox*)outline)->SetTextSlotIndex((int)a[0]);
			Vector4f tbSize(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const tb = ParamNode(node, 0x04))
				((Sprite*)tb)->GetSpriteSize(tbSize);
			((Sprite*)outline)->SetSpriteSize(Vector4f(tbSize.x, tbSize.y, tbSize.z, 0.0f));

			Vector4f tbPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const tb = ParamNode(node, 0x04))
				tb->GetPos(tbPos);
			outline->SetPos(Vector4f(tbPos.x + 2.0f, tbPos.y + 2.0f, tbPos.z, 0.0f));
			const float one = 1.0f;
			outline->CallPropertySetter(0x28, &one);
		}

		Entity* const scene = node->GetScene();
		const bool sceneFlag1 = scene && *(const int*)((const char*)scene + 0x5C) == 1;
		if (sceneFlag1)
		{
			int target = (int)params[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			target = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_6D91E0(thread, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			Send254_60(params[0x04 / sizeof(uint32_t)], -4, 0.4f);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Send254_60(params[0x08 / sizeof(uint32_t)], -4, 0.4f);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (params[0x34 / sizeof(uint32_t)] == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6D9050(thread, nullptr);
			}
			else
			{
				const int chainOffs[8] = {0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28};
				for (int i = 0; i < 8; ++i)
				{
					const float opacity = topFlag ? ((i == 0) ? 0.31f : 0.0f)
					                              : ((i == 0) ? 0.51f : 1.0f);
					if (Node* const piece = ParamNode(node, chainOffs[i]))
						piece->CallPropertySetter(0x28, &opacity);
				}
				{
					const float opacity = topFlag ? 0.0f : 1.0f;
					if (Node* const piece = ParamNode(node, 0x2C))
						piece->CallPropertySetter(0x28, &opacity);
				}
				for (int off = 0x0C; off <= 0x2C; off += 4)
				{
					Send254_60(params[off / sizeof(uint32_t)], -4, 0.4f);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = a[1];
		}

		thread->StoreMethodInformation(&Handler_6D8FE0, 0, &Handler_6D9770,
		                               node, (Scriptbaked*)GlobalScriptsArray[333]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_objective", "Node", false, true);
		inst->AddMember(0xcc1, nullptr, 0);
		inst->AddMember(0xcc2, nullptr, 0);
		inst->AddMember(0xf60, nullptr, 0);
		inst->AddMember(0xf61, nullptr, 0);
		inst->AddMember(0xf62, nullptr, 0);
		inst->AddMember(0xf63, nullptr, 0);
		inst->AddMember(0xf64, nullptr, 0);
		inst->AddMember(0xf65, nullptr, 0);
		inst->AddMember(0xf66, nullptr, 0);
		inst->AddMember(0xf67, nullptr, 0);
		inst->AddMember(0xf68, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xf69, nullptr, 0);
		inst->SetField60(&Handler_6D8F70);
		inst->AddMethod(0x13a, &Handler_6D8F70, &State_6D96A0);
		inst->AddMethod(0x1c9, &Handler_6D8FE0, &State_6DA2A0);
		inst->AddMethod(0x1ee, &Handler_6D9770, &State_6D9DD0);
		inst->AddMethod(0x3d3, &Handler_6D9770, &State_6D9FC0);
		inst->AddMethod(0x457, &Handler_6D9770, &State_6D9F10);
		inst->AddMethod(0x458, &Handler_6D9770, &State_6D9E70);
		inst->AddMethod(0x49b, &Handler_6D8FE0, &State_6D96F0);
		inst->AddLocal(&Handler_6D8F70, nullptr);
		inst->AddLocal(&Handler_6D8FE0, nullptr);
		inst->AddLocal(&Handler_6D9770, tTRUTH);
		inst->AddLocal(&Handler_6D9770, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_objective::Create();
