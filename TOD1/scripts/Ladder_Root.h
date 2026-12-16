class Ladder_Root : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset from a
	//  node's m_Parameters (native dereferences unchecked; the
	//  null guards here are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: float parameter at a byte offset (ladder member
	//  floats/vectors live at params+0x04 (top-bar world vec),
	//  params+0x10 (bottom height) and params+0x14 (direction
	//  vec) in State_7282A0).
	static float& ParamFloat(Node* node, unsigned byteOffset)
	{
		return *(float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: node-pointer parameter word by byte offset.
	static Node* ParamNode(Node* node, unsigned byteOffset)
	{
		return (Node*)(uintptr_t)ParamWord(node, byteOffset);
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file
	//  copy, HUD_countdown precedent): when pair[0] is
	//  non-null, SetFlags((flags & 0xFFF) | pair[1]) on it.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: modelled advance step of native @0x629A10 pair
	//  helper (character_animation_ctrl Helper_629A10 copy):
	//  pair[0] = pair[1], or its next sibling when pair[1] is
	//  named "NodeCursor"; null input yields 0. Used here to
	//  seed slot3 from the first child and to advance slot3
	//  over m_NextSibling (skipping NodeCursor siblings).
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

	//  Purpose: FindNode_Impl @88EB60 helper: findArgs =
	//  {0, name} on the receiver, returns args[0] (0 on a null
	//  receiver, port-side guard; native dereferences).
	static uint32_t FindChild(Node* receiver, const char* name)
	{
		int findArgs[2] = {0, (int)(uintptr_t)name};
		if (receiver)
			receiver->FindNode_Impl(findArgs);
		return (uint32_t)findArgs[0];
	}

	//  Purpose: name equality for the GetName @48C3E0 +
	//  tSTRING op1 checks in State_7282A0 (native compares via
	//  tSTRING [0xA3CEB0] PerformOperation(1) with buffer
	//  {out, literal, name}; modelled as strcmp per
	//  character_root State_5C3210 precedent, the repo
	//  StringType PerformOperation being a no-op).
	static bool NameIs(Node* node, const char* name)
	{
		if (!node)
			return false;
		const char* const nodeName = node->GetName();
		return nodeName && std::strcmp(nodeName, name) == 0;
	}

	//  Purpose: park thread handler for the Ladder_Root script
	//  (Group ladder record: its single state sweeps the
	//  first-child/sibling chain collecting ladder top/bottom
	//  bars and the JumpOff height). Handler @0x728220
	//  (field_60; thread handler for method 0x13A; objdump):
	//  state 0 AdjustStackSize(11) @48E6A0 (9 locals: tNUMBER,
	//  tTRUTH x2, tEntity x5, tVECTOR occupying 3 words);
	//  states 1/2 gate PopFromStackAndSetCurrent(2) @48E8F0
	//  when a saved callstack ref exists (-1 or any other
	//  state -> release: stack size word -= 11 then
	//  PopFromCallstack @48E470; 1 -> plain return). Park
	//  epilogue: state=1, Sleeping set / SleepRealTime
	//  cleared, scene time read @48CD00, sleep until -1.
	static void Handler_728220(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(11);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					for (int i = 0; i < 11; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			for (int i = 0; i < 11; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x7282A0,
	//  objdump): sweeps the ladder child chain collecting
	//  bar positions into the node's params members.
	//  Locals: slot0 = JumpOff world Y (float), slot1 = found
	//  JumpOff flag (truth), slot2 = first-ladder flag
	//  (truth, cleared after the first "Ladder" child),
	//  slot3 = current child word (tEntity, seeded by
	//  Helper_629A10 @629A10 from m_FirstChild under
	//  CommonScriptNode), slot4 = JumpOff node, slot5 =
	//  top/continue bar node, slot6 = bottom bar node,
	//  slot7 = PlayerPivot node, slot8 = scratch vec3.
	//  Seed: slot1 = 0, slot2 = 1, slot3 =
	//  advance(firstChild); saved-ref bail to Decrease.
	//  FindNode_Impl @88EB60 on the parent (node+0x40) for
	//  "JumpOff" -> slot4 (saved-ref bail); when found its
	//  GetWorldPos @88CA80 Y seeds slot0 and (unless a saved
	//  ref intervenes) slot1 = 1. Main loop over slot3 (name
	//  via GetName @48C3E0):
	//  - "Ladder": pair-flag Helper_62E180 @62E180
	//    {slot3, 2} under CommonScriptNode, then
	//    SetUserType(GetUserType @48F390 | 0x10) @48F3A0 on
	//    slot3; FindNode "ladder_top_bar" on slot3 -> slot5,
	//    falling back to "ladder_continue_bar" when null;
	//    FindNode "Ladder_bottom_bar" -> slot6 (saved-ref
	//    bail after each). When slot2 != 0: FindNode
	//    "PlayerPivot" -> slot7; found -> its GetPos
	//    @483620 ConvertDirectionToWorldSpace @88C9C0 on this
	//    node stored to the params+0x14 vec (journal
	//    _86B4B0(2) on this node; saved-ref bail), null ->
	//    params vec = {0, 0.790215f ([0x9C6238] float bits
	//    0x3F4A4B88), 0.6f ([0x9BE5B4])} (journal 2); then
	//    GetWorldPos(bottom) (journal _86B4B0(1) on this
	//    node) -> params+0x10 float = bottom Y (saved-ref
	//    bail); GetWorldPos(top) (journal 0) -> params+0x04
	//    vec xyz (saved-ref bail); slot2 = 0. When slot2 ==
	//    0: GetWorldPos(bottom) into slot8 vec; when
	//    params+0x10 > bottom Y, journal 1 and
	//    params+0x10 = bottom Y; GetWorldPos(top) into
	//    slot8; when top Y > params+0x08 (the stored top
	//    vec's Y), journal 0 and params+0x04 vec = top pos.
	//  - "JumpOff" (and not "Ladder"): GetWorldPos(slot3)
	//    Y -> slot0 (saved-ref bail), slot1 = 1.
	//  - otherwise: nothing.
	//  Advance (both paths): slot3 = advance over
	//  m_NextSibling @629A10 under CommonScriptNode
	//  (saved-ref bail); loop while slot3 != 0.
	//  Tail: journal _86B4B0(1) on this node; when slot1,
	//  params+0x10 = slot0, else params+0x10 += 2.5f
	//  ([0x9B3794]); DecreaseStateMessageCount @48CD50.
	//  Saved-callstack bails anywhere in the sweep jump
	//  straight to that Decrease tail, skipping the rest.
	static void State_7282A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		auto slot = [&](int index) -> int& { return thread->CurrentLocalSlot(index); };
		float& slot0f = *(float*)&slot(0);
		float* slot8 = (float*)&slot(8);

		slot(1) = 0;
		slot(2) = 1;
		{
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node->m_FirstChild};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			slot(3) = (int)pair[0];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		slot(4) = (int)FindChild(node->m_Parent, "JumpOff");
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (slot(4) != 0)
		{
			Vector4f pos;
			((Node*)(uintptr_t)(uint32_t)slot(4))->GetWorldPos(pos);
			slot0f = pos.y;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			slot(1) = 1;
		}

		while (slot(3) != 0)
		{
			Node* child = (Node*)(uintptr_t)(uint32_t)slot(3);
			if (NameIs(child, "Ladder"))
			{
				uint32_t pair[2] = {(uint32_t)slot(3), 2};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(thread, pair);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				child->SetUserType(child->GetUserType() | 0x10);

				slot(5) = (int)FindChild(child, "ladder_top_bar");
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (slot(5) == 0)
				{
					slot(5) = (int)FindChild(child, "ladder_continue_bar");
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				slot(6) = (int)FindChild(child, "Ladder_bottom_bar");
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				if (slot(2) != 0)
				{
					slot(7) = (int)FindChild(child, "PlayerPivot");
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					if (slot(7) != 0)
					{
						Vector4f pivotPos;
						((Node*)(uintptr_t)(uint32_t)slot(7))->GetPos(pivotPos);
						int conv[6] = {0, 0, 0,
						               *(const int*)&pivotPos.x, *(const int*)&pivotPos.y,
						               *(const int*)&pivotPos.z};
						node->ConvertDirectionToWorldSpace(conv);
						node->_86B4B0(2);
						parameters[0x14 / sizeof(uint32_t)] = (uint32_t)conv[0];
						parameters[0x18 / sizeof(uint32_t)] = (uint32_t)conv[1];
						parameters[0x1C / sizeof(uint32_t)] = (uint32_t)conv[2];
						if (thread->HasCallStackRef())
						{
							thread->DecreaseStateMessageCount();
							return;
						}
					}
					else
					{
						node->_86B4B0(2);
						ParamFloat(node, 0x14) = 0.0f;
						ParamFloat(node, 0x18) = 0.790215f;
						ParamFloat(node, 0x1C) = 0.6f;
					}

					Vector4f bottomPos;
					if (Node* bottom = (Node*)(uintptr_t)(uint32_t)slot(6))
						bottom->GetWorldPos(bottomPos);
					node->_86B4B0(1);
					ParamFloat(node, 0x10) = bottomPos.y;
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}

					Vector4f topPos;
					if (Node* top = (Node*)(uintptr_t)(uint32_t)slot(5))
						top->GetWorldPos(topPos);
					node->_86B4B0(0);
					ParamFloat(node, 0x04) = topPos.x;
					ParamFloat(node, 0x08) = topPos.y;
					ParamFloat(node, 0x0C) = topPos.z;
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					slot(2) = 0;
				}
				else
				{
					Vector4f bottomPos;
					if (Node* bottom = (Node*)(uintptr_t)(uint32_t)slot(6))
						bottom->GetWorldPos(bottomPos);
					slot8[0] = bottomPos.x;
					slot8[1] = bottomPos.y;
					slot8[2] = bottomPos.z;
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					if (ParamFloat(node, 0x10) > slot8[1])
					{
						node->_86B4B0(1);
						ParamFloat(node, 0x10) = slot8[1];
					}

					Vector4f topPos;
					if (Node* top = (Node*)(uintptr_t)(uint32_t)slot(5))
						top->GetWorldPos(topPos);
					slot8[0] = topPos.x;
					slot8[1] = topPos.y;
					slot8[2] = topPos.z;
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					if (slot8[1] > ParamFloat(node, 0x08))
					{
						node->_86B4B0(0);
						ParamFloat(node, 0x04) = slot8[0];
						ParamFloat(node, 0x08) = slot8[1];
						ParamFloat(node, 0x0C) = slot8[2];
					}
				}
			}
			else if (NameIs(child, "JumpOff"))
			{
				Vector4f pos;
				child->GetWorldPos(pos);
				slot0f = pos.y;
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				slot(1) = 1;
			}

			{
				uint32_t pair[2] = {0, (uint32_t)(uintptr_t)child->m_NextSibling};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_629A10(thread, pair);
				slot(3) = (int)pair[0];
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(1);
		if (slot(1) != 0)
		{
			ParamFloat(node, 0x10) = slot0f;
		}
		else
		{
			ParamFloat(node, 0x10) += 2.5f;
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Ladder_Root", "Group", false, false);
		inst->AddMember(0x12bc, nullptr, 0);
		inst->AddMember(0x12bd, nullptr, 0);
		inst->AddMember(0x12be, nullptr, 0);
		inst->AddMember(0x12bf, nullptr, 0);
		inst->SetField60(&Handler_728220);
		inst->AddMethod(0x13a, &Handler_728220, &State_7282A0);
		inst->AddLocal(&Handler_728220, tNUMBER);
		inst->AddLocal(&Handler_728220, tTRUTH);
		inst->AddLocal(&Handler_728220, tTRUTH);
		inst->AddLocal(&Handler_728220, tEntity);
		inst->AddLocal(&Handler_728220, tEntity);
		inst->AddLocal(&Handler_728220, tEntity);
		inst->AddLocal(&Handler_728220, tEntity);
		inst->AddLocal(&Handler_728220, tEntity);
		inst->AddLocal(&Handler_728220, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

Ladder_Root::Create();
