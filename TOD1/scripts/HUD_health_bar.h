//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6AA1C0, Handler_6A6780 @0x6A6780 (field_60; methods
//    0x13A/0x13D/0x161/0x2BE/0x461), Handler_6A8790 @0x6A8790
//    (0x11E), Handler_6A8820 @0x6A8820 (0x11F/0x22D/0x4AF),
//    State_6A67F0 @0x6A67F0 (0x13D), State_6A86E0 @0x6A86E0 (0x13A),
//    State_6A8730 @0x6A8730 (0x461), State_6A88E0 @0x6A88E0 (0x11F),
//    Local_6A8910 @0x6A8910 (registered local, 3 locals),
//    Local_6A8B70 @0x6A8B70 (registered local, 2 locals),
//    State_6A9DE0 @0x6A9DE0 (0x2BE), State_6A9E30 @0x6A9E30 (0x161),
//    State_6A9E70 @0x6A9E70 (0x11E), State_6A9EA0 @0x6A9EA0 (0x4AF),
//    State_6AA030 @0x6AA030 (0x22D), plus the unregistered helpers
//    Helper_6A6820, Helper_6A6900, Helper_6A6A70, Helper_6A6EB0 and
//    Helper_6A78A0 in the same cluster.
//
//  HUD health bar: resolves Left_Bracket/Right_Bracket/Mid_Section/
//  Healthbar_fill_sprite/Healthbar_god sprites (Helper_6A78A0),
//  lays them out against the Cache anchor points (Helper_6A6EB0),
//  and drives the fill width from the Cache params+0x258 health
//  values (Helper_6A6A70, atan-scaled). Local_6A8B70 animates the
//  bar toward its target, Local_6A8910 fades it through property
//  0x28. The method pairs are installed against
//  GlobalScriptsArray[121] (@0xA3B988). Null guards are port-side
//  (native dereferences directly).
class HUD_health_bar : public Scriptbaked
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
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0,
	//  GetScriptEntityPropertyValue); out zeroed first.
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_health_effects_bar
	//  copy): clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless Common params+0x88 is set.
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

	//  Purpose: native @0x62E140 flag helper (HUD_health_effects_bar
	//  copy): set the target node's Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) unless target is this node's
	//  params+0x84, params+0x88 is set, or target is null.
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

	//  Purpose: frame-wait tail: wait on Scene::TotalFrames + 1
	//  (@A3DCE4) when scene-time synced, else
	//  Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: disable helper @0x6A6820 (cdecl (thread, 0); called
	//  by Handler_6A8790, Helper_6A78A0 and Local_6A8910): run
	//  Helper_62E140 under CommonScriptNode on params+0x1C, +0x18,
	//  +0x20, +0x24 and +0x28 in order, bailing to the return on a
	//  saved callstack ref after each except the last.
	static void Helper_6A6820(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const int offsets[5] = {0x1C, 0x18, 0x20, 0x24, 0x28};
		for (int i = 0; i < 5; ++i)
		{
			int slot = (int)params[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (i != 4 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: enable helper @0x6A6900 (cdecl (thread, 0); called
	//  by Handler_6A8820, Local_6A8B70 and State_6AA030): set
	//  property 0x28 (@0x86A6C0) to params+0x2C on params+0x1C,
	//  +0x18 and +0x20, and to 1.0f on params+0x24 and +0x28; then
	//  run Helper_62E110 under CommonScriptNode on the same five
	//  nodes in order, bailing on a saved callstack ref after each
	//  except the last.
	static void Helper_6A6900(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float { return *(const float*)&params[off / sizeof(uint32_t)]; };

		const float level = PF(0x2C);
		const int levelNodes[3] = {0x1C, 0x18, 0x20};
		for (int i = 0; i < 3; ++i)
		{
			if (Node* const target = ParamNode(node, levelNodes[i]))
				target->CallPropertySetter(0x28, &level);
		}
		const float one = 1.0f;
		const int oneNodes[2] = {0x24, 0x28};
		for (int i = 0; i < 2; ++i)
		{
			if (Node* const target = ParamNode(node, oneNodes[i]))
				target->CallPropertySetter(0x28, &one);
		}

		const int offsets[5] = {0x1C, 0x18, 0x20, 0x24, 0x28};
		for (int i = 0; i < 5; ++i)
		{
			int slot = (int)params[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			if (i != 4 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: fill-width helper @0x6A6A70 (cdecl (thread, 0);
	//  called by State_6A8730/State_6A9EA0/State_6AA030): ratio =
	//  clamped Cache params+0x258 health fraction -- when
	//  params+0x08 is set, max(0, p38-p3C)/p38, else
	//  max(0, p1C-p20)/p1C. Resize the params+0x24 sprite to
	//  {floor(params+0x40 * ratio) (CRT floor @0x951150 on the
	//  double), size.y, size.z}, then position it at
	//  {params+0x1C pos.x - newSize.x + 2, own pos.y, own pos.z}.
	//  Finally fire script 0x4AE on the params+0x14 node when
	//  params+0x38 < ratio (@0x86A340), else 0x4AD.
	static void Helper_6A6A70(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float { return *(const float*)&params[off / sizeof(uint32_t)]; };
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		auto CPF = [&](int off) -> float
		{
			return cache258 && cache258->m_Parameters
				? *(const float*)&cache258->m_Parameters[off / sizeof(uint32_t)] : 0.0f;
		};

		float ratio;
		if (params[0x08 / sizeof(uint32_t)] != 0)
		{
			float diff = CPF(0x38) - CPF(0x3C);
			if (diff < 0.0f)
				diff = 0.0f;
			ratio = (CPF(0x38) != 0.0f) ? diff / CPF(0x38) : 0.0f;
		}
		else
		{
			float diff = CPF(0x1C) - CPF(0x20);
			if (diff < 0.0f)
				diff = 0.0f;
			ratio = (CPF(0x1C) != 0.0f) ? diff / CPF(0x1C) : 0.0f;
		}

		Node* const sprite = ParamNode(node, 0x24);
		if (!sprite)
			return;
		Vector4f size;
		((Sprite*)sprite)->GetSpriteSize(size);
		const float scaled = floorf(PF(0x40) * std::clamp(ratio, 0.0f, 1.0f));
		((Sprite*)sprite)->SetSpriteSize(Vector4f(scaled, size.y, size.z, 0.0f));

		Vector4f spritePos;
		sprite->GetPos(spritePos);
		Vector4f markerPos;
		if (Node* const marker = ParamNode(node, 0x1C))
			marker->GetPos(markerPos);
		Vector4f newSize;
		((Sprite*)sprite)->GetSpriteSize(newSize);
		sprite->SetPos(Vector4f(markerPos.x - newSize.x + 2.0f, spritePos.y, spritePos.z, 0.0f));

		if (PF(0x38) < ratio)
		{
			if (Node* const target = ParamNode(node, 0x14))
				target->TriggerGlobalScript(0x4AE, nullptr);
		}
		else
		{
			if (Node* const target = ParamNode(node, 0x14))
				target->TriggerGlobalScript(0x4AD, nullptr);
		}
	}

	//  Purpose: bar layout helper @0x6A6EB0 (cdecl (thread, 0);
	//  called by State_6A8730): lay out the bar sprites against
	//  the Cache anchor points (params+0x80/+0x94 = x anchors,
	//  +0x84/+0x98 = y anchors) -- both branches (params+0x08 set
	//  or clear, at @0x6A7378) run the same steps:
	//  SetPos(params+0x1C, {cache80-cache94-size.x+2,
	//  cache84-cache98-size.y-20, 0}); copy that position to
	//  params+0x18; shift params+0x18 left by params+0x40+5;
	//  place params+0x20 at params+0x1C pos - its own width;
	//  place params+0x24 at params+0x18 pos + {7, 4 (params+0x08
	//  set) or 8}; copy params+0x24's position to params+0x28.
	static void Helper_6A6EB0(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float { return *(const float*)&params[off / sizeof(uint32_t)]; };
		auto CPF = [&](int off) -> float
		{
			return CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[off / sizeof(uint32_t)] : 0.0f;
		};
		const bool branchA = params[0x08 / sizeof(uint32_t)] != 0;

		Node* const left = ParamNode(node, 0x1C);
		Node* const mid = ParamNode(node, 0x18);
		Node* const fill = ParamNode(node, 0x20);
		Node* const god = ParamNode(node, 0x24);
		Node* const tail = ParamNode(node, 0x28);
		if (!left)
			return;

		Vector4f leftSize;
		((Sprite*)left)->GetSpriteSize(leftSize);
		const float xCalc = CPF(0x80) - CPF(0x94) - leftSize.x + 2.0f;
		const float yCalc = CPF(0x84) - CPF(0x98) - leftSize.y - 20.0f;
		// The output belongs in screen X/Y, not Y/Z. The shifted
		// components put the entire health bar below the viewport.
		left->SetPos(Vector4f(xCalc, yCalc, 0.0f, 0.0f));

		Vector4f leftPos;
		left->GetPos(leftPos);
		if (mid)
			mid->SetPos(Vector4f(leftPos.x, leftPos.y, leftPos.z, 0.0f));

		if (mid)
		{
			Vector4f midPosA, midPosB;
			mid->GetPos(midPosA);
			mid->GetPos(midPosB);
			mid->SetPos(Vector4f(midPosB.x - (PF(0x40) + 5.0f), midPosB.y, midPosB.z, 0.0f));
		}

		if (fill)
		{
			Vector4f leftPos2;
			left->GetPos(leftPos2);
			Vector4f fillSize;
			((Sprite*)fill)->GetSpriteSize(fillSize);
			fill->SetPos(Vector4f(leftPos2.x - fillSize.x, leftPos2.y, leftPos2.z, 0.0f));
		}

		if (god && mid)
		{
			Vector4f midPos;
			mid->GetPos(midPos);
			god->SetPos(Vector4f(midPos.x + 7.0f,
			                     midPos.y + (branchA ? 4.0f : 8.0f),
			                     midPos.z, 0.0f));
		}

		if (tail && god)
		{
			Vector4f godPos;
			god->GetPos(godPos);
			tail->SetPos(Vector4f(godPos.x, godPos.y, godPos.z, 0.0f));
		}
	}

	//  Purpose: bar resolve/layout helper @0x6A78A0 (cdecl
	//  (thread, &out); called by State_6A86E0/State_6A9DE0):
	//  resolve "Health_Effects_Bar" (journal 3) into params+0x14,
	//  bail on a saved callstack ref; seed params+0x3C = 90 (journal
	//  0xD), params+0x40 = params+0x3C (journal 0xE), params+0x34 =
	//  100 (journal 0xB), params+0x4C = 3 (journal 0x11), params+0x50
	//  = 7 (journal 0x12); resolve "Left_Bracket" (journal 4,
	//  params+0x18), "Right_Bracket" (journal 5, params+0x1C),
	//  "Mid_Section" (journal 6, params+0x20),
	//  "Healthbar_fill_sprite" (journal 7, params+0x24) and
	//  "Healthbar_god" (journal 8, params+0x28), bailing on a saved
	//  ref after each. Size the four sprites -- params+0x08 set:
	//  1C {32,32}, 18 {8,16}, 20 {p3C-3,16}, 24 {p3C,8}; clear:
	//  1C {32,32}, 18 {8,32}, 20 {p3C-3,32}, 24 {p3C,16} (@0x8F3AA0).
	//  Lay them out as Helper_6A6EB0 (with params+0x3C as the width
	//  word; the params+0x24 y offset is 4 when params+0x08 is set,
	//  else 8). Set V3U/V4U = 0.01f on params+0x24 and +0x28
	//  (@0x8F3EA0/@0x8F3F20), copy params+0x24's position to
	//  params+0x28 and its size to params+0x28, then zero
	//  params+0x28's size.x. Helper_6A6820 (bail on ref), journal
	//  0xF, params+0x44 = 5; journal 0x10, params+0x48 = 0.25;
	//  journal 2, params+0x10 = 0; journal 9, params+0x2C = 1;
	//  journal 0xC, params+0x38 = 0.2; *out = 1.
	static void Helper_6A78A0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto CPF = [&](int off) -> float
		{
			return CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[off / sizeof(uint32_t)] : 0.0f;
		};

		auto findInto = [&](const char* name, int journalId, int paramOff) -> bool
		{
			int findArgs[2] = {0, (int)(uintptr_t)name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(journalId);
			params[paramOff / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			return !thread->HasCallStackRef();
		};

		if (!findInto("Health_Effects_Bar", 3, 0x14))
			return;

		node->_86B4B0(0xD);
		PF(0x3C) = 90.0f;
		node->_86B4B0(0xE);
		params[0x40 / sizeof(uint32_t)] = params[0x3C / sizeof(uint32_t)];
		node->_86B4B0(0xB);
		PF(0x34) = 100.0f;
		node->_86B4B0(0x11);
		PF(0x4C) = 3.0f;
		node->_86B4B0(0x12);
		PF(0x50) = 7.0f;

		if (!findInto("Left_Bracket", 4, 0x18))
			return;
		if (!findInto("Right_Bracket", 5, 0x1C))
			return;
		if (!findInto("Mid_Section", 6, 0x20))
			return;
		if (!findInto("Healthbar_fill_sprite", 7, 0x24))
			return;
		if (!findInto("Healthbar_god", 8, 0x28))
			return;

		Node* const leftBracket = ParamNode(node, 0x18);
		Node* const rightBracket = ParamNode(node, 0x1C);
		Node* const midSection = ParamNode(node, 0x20);
		Node* const fill = ParamNode(node, 0x24);
		Node* const god = ParamNode(node, 0x28);
		const bool branchA = params[0x08 / sizeof(uint32_t)] != 0;

		auto setSize = [](Node* sprite, float x, float y)
		{
			if (sprite)
				((Sprite*)sprite)->SetSpriteSize(Vector4f(x, y, 0.0f, 0.0f));
		};
		setSize(rightBracket, 32.0f, 32.0f);
		setSize(leftBracket, 8.0f, branchA ? 16.0f : 32.0f);
		setSize(midSection, PF(0x3C) - 3.0f, branchA ? 16.0f : 32.0f);
		setSize(fill, PF(0x3C), branchA ? 8.0f : 16.0f);

		//  Layout (Helper_6A6EB0 shape with params+0x3C as width).
		if (rightBracket)
		{
			Vector4f size, size2;
			((Sprite*)rightBracket)->GetSpriteSize(size);
			((Sprite*)rightBracket)->GetSpriteSize(size2);
			const float xCalc = CPF(0x80) - CPF(0x94) - size2.x + 2.0f;
			const float yCalc = CPF(0x84) - CPF(0x98) - size2.y - 20.0f;
			rightBracket->SetPos(Vector4f(xCalc, yCalc, 0.0f, 0.0f));

			Vector4f pos;
			rightBracket->GetPos(pos);
			if (leftBracket)
				leftBracket->SetPos(Vector4f(pos.x, pos.y, pos.z, 0.0f));
			if (leftBracket)
			{
				Vector4f midPosA, midPosB;
				leftBracket->GetPos(midPosA);
				leftBracket->GetPos(midPosB);
				leftBracket->SetPos(Vector4f(midPosB.x - (PF(0x3C) + 5.0f),
				                             midPosB.y, midPosB.z, 0.0f));
			}
			if (midSection)
			{
				Vector4f rightPos;
				rightBracket->GetPos(rightPos);
				Vector4f midSize;
				((Sprite*)midSection)->GetSpriteSize(midSize);
				midSection->SetPos(Vector4f(rightPos.x - midSize.x,
				                            rightPos.y, rightPos.z, 0.0f));
			}
			if (fill && leftBracket)
			{
				Vector4f midPos;
				leftBracket->GetPos(midPos);
				fill->SetPos(Vector4f(midPos.x + 7.0f,
				                      midPos.y + (branchA ? 4.0f : 8.0f),
				                      midPos.z, 0.0f));
			}
		}

		if (fill)
		{
			((Sprite*)fill)->SetV3U(0.01f);
			((Sprite*)fill)->SetV4U(0.01f);
		}
		if (god)
		{
			((Sprite*)god)->SetV3U(0.01f);
			((Sprite*)god)->SetV4U(0.01f);
		}
		if (fill && god)
		{
			Vector4f fillPos, fillSize, godSize;
			fill->GetPos(fillPos);
			god->SetPos(Vector4f(fillPos.x, fillPos.y, fillPos.z, 0.0f));
			((Sprite*)fill)->GetSpriteSize(fillSize);
			((Sprite*)god)->SetSpriteSize(Vector4f(fillSize.x, fillSize.y, fillSize.z, 0.0f));
			((Sprite*)god)->GetSpriteSize(godSize);
			((Sprite*)god)->SetSpriteSize(Vector4f(0.0f, godSize.y, godSize.z, 0.0f));
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_6A6820(thread, 0);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0xF);
		PF(0x44) = 5.0f;
		node->_86B4B0(0x10);
		PF(0x48) = 0.25f;
		node->_86B4B0(2);
		params[0x10 / sizeof(uint32_t)] = 0;
		node->_86B4B0(9);
		PF(0x2C) = 1.0f;
		node->_86B4B0(0xC);
		PF(0x38) = 0.2f;
		if (out)
			*out = 1;
	}

	//  Purpose: park handler @0x6A6780 (field_60; thread handler for
	//  methods 0x13A/0x13D/0x161/0x2BE/0x461): state 0 falls into
	//  the park epilogue, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns), any other state releases.
	//  Epilogue: state = 1, Sleeping set / SleepRealTime cleared,
	//  scene time read, sleep until -1.
	static void Handler_6A6780(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13D (@0x6A67F0, objdump):
	//  when args[0] != 1, fire script 0x461 on the current node
	//  with a null argument (@0x86A340). Decrease tail.
	static void State_6A67F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int* const argInts = (const int*)args;
		if (!args || argInts[0] != 1)
		{
			if (node)
				node->TriggerGlobalScript(0x461, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6A86E0, objdump):
	//  run Helper_6A78A0(thread, &out); when out is 0, journal 1
	//  and clear params+0x0C. Decrease tail.
	static void State_6A86E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6A78A0(thread, &out);
		if (out == 0)
		{
			if (node)
				node->_86B4B0(1);
			if (node && node->m_Parameters)
				node->m_Parameters[0x0C / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6A8730, objdump):
	//  run Helper_6A6EB0(thread, 0); bail to the Decrease tail on
	//  a saved callstack ref; otherwise Helper_6A6A70(thread, 0)
	//  under the current node (bail on ref), then fire script
	//  0x461 on the params+0x14 node. Decrease tail.
	static void State_6A8730(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_6A6EB0(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6A6A70(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const target = ParamNode(node, 0x14))
			target->TriggerGlobalScript(0x461, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x6A8790 (thread handler of method
	//  0x11E; jump table @0x6A8810, states 0..3): state 0 runs
	//  Helper_6A6820(thread, 0) under the element node, gates
	//  pop(1), then sets state 2 and SetSleepTime(-1.0f, false).
	//  State 1 gates pop(1) into the same sleep tail; states 2/3
	//  gate pop(3), and any non-1/non-(-1) result (or no saved ref)
	//  releases via PopFromCallstack. Any other state releases.
	//  No stack-size adjustment.
	static void Handler_6A8790(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		auto sleepTail = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			ScriptThread::CurrentScriptNode = node;
			Helper_6A6820(thread, 0);
			if (thread->HasCallStackRef())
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
			sleepTail();
			return;

		case 1:
			if (thread->HasCallStackRef())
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
			sleepTail();
			return;

		case 2:
		case 3:
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: enable thread handler @0x6A8820 (thread handler of
	//  methods 0x11F/0x22D/0x4AF; jump table @0x6A88C4, states
	//  0..3): state 0 adjusts by 3 locals; when params+0x08 is
	//  clear, run Helper_6A6900(thread, 0) under the element node
	//  and gate pop(1); then set state 2 and
	//  SetSleepTime(-1.0f, false). State 1 gates pop(1) into the
	//  sleep tail; states 2/3 gate pop(3) into it (-1 releases
	//  with stack size -= 3). Any other state releases the same
	//  way.
	static void Handler_6A8820(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto release = [&]()
		{
			for (int i = 0; i < 3; ++i)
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
		auto sleepTail = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			if (params[0x08 / sizeof(uint32_t)] == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6A6900(thread, 0);
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			sleepTail();
			return;

		case 1:
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			sleepTail();
			return;

		case 2:
		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			sleepTail();
			return;

		default:
			release();
			return;
		}
	}

	//  Purpose: paired state for method 0x11F (@0x6A88E0, objdump):
	//  install the Handler_6A8820 -> Handler_6A8790 pair in phase
	//  -1 against GlobalScriptsArray[121] (@0xA3B988) via
	//  @0x48CDF0. Decrease tail.
	static void State_6A88E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6A8820, -1, &Handler_6A8790,
		                               node, (Scriptbaked*)GlobalScriptsArray[121]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: fade thread handler @0x6A8910 (registered local;
	//  jump table @0x6A8B4C, states 0..6; 3 locals): state 0
	//  adjusts by 3, local 1 = params+0x48, local 0 = 0. States
	//  1/2 gate pop(2) into the delay check: while params+0x44 >=
	//  local 0, local 0 += Scene::RealTimePassed (@A3DCC0), state
	//  1 and a frame wait. Below it, fire script 0x4AE on the
	//  params+0x14 node (gate pop(3) for state 3), then state 4/5
	//  gate pop(5) into the fade: when local 1 < 0 run
	//  Helper_6A6820 (gate pop(6) for state 6, into the release
	//  with stack size -= 3); else local 2 = max(0, local1 /
	//  params+0x48), CallPropertySetter(0x28, local2) on
	//  params+0x24 and CallPropertySetter(0x28, local2 *
	//  params+0x2C) on params+0x18/+0x1C/+0x20, local 1 -=
	//  RealTimePassed, state 4 and a frame wait.
	static void Local_6A8910(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto localF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		auto release = [&]()
		{
			for (int i = 0; i < 3; ++i)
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			localF(1) = PF(0x48);
			localF(0) = 0.0f;
			break;

		case 1:
		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto fade_check;

		case 4:
		case 5:
			{
				const int r = gate(5);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto fade_check;

		case 6:
			{
				const int r = gate(6);
				if (r == 1)
					return;
			}
			release();
			return;

		default:
			release();
			return;
		}

		//  Delay check (states 0/1/2 fallthrough).
		if (PF(0x44) >= localF(0))
		{
			localF(0) = localF(0) + Scene::RealTimePassed;
			thread->GetCurrentStackElement()->m_Current = 1;
			FrameWaitTail(thread);
			return;
		}
		if (Node* const target = ParamNode(node, 0x14))
			target->TriggerGlobalScript(0x4AE, nullptr);
		{
			const int r = gate(3);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	fade_check:
		if (localF(1) < 0.0f)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_6A6820(thread, 0);
			const int r = gate(6);
			if (r == 1)
				return;
			release();
			return;
		}
		{
			float ratio = localF(1) / PF(0x48);
			if (ratio < 0.0f)
				ratio = 0.0f;
			localF(2) = ratio;
			if (Node* const target = ParamNode(node, 0x24))
				target->CallPropertySetter(0x28, &ratio);
			const float scaled = ratio * PF(0x2C);
			const int scaledNodes[3] = {0x18, 0x1C, 0x20};
			for (int i = 0; i < 3; ++i)
			{
				if (Node* const target = ParamNode(node, scaledNodes[i]))
					target->CallPropertySetter(0x28, &scaled);
			}
			localF(1) = localF(1) - Scene::RealTimePassed;
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		FrameWaitTail(thread);
	}

	//  Purpose: bar animation thread handler @0x6A8B70 (registered
	//  local; jump table @0x6A9DB0, states 0..8; 2 locals): state
	//  0 adjusts by 2, journals 2, sets params+0x10 = 1 and runs
	//  Helper_6A6900 (gate pop(1) for state 1, into state 2 and a
	//  frame wait). States 2/3 gate pop(3) into the common body:
	//  params+0x40 = (float)(int)(params+0x3C * params+0x34 *
	//  0.01f) (journal 0xE), local 0 = 1.0f, poll property 2 on
	//  params+0x14 and CallPropertySetter(0x1A7, 4) on the result,
	//  fire 0x4AD on params+0x14 (gate pop(4) for state 4, gate
	//  pop(6) for states 5/6) into the layout: when
	//  params+0x40 - params+0x4C <= params+0x20 size.x, place the
	//  brackets/fill/god sprites (params+0x1C position copied to
	//  params+0x18, shifted left by params+0x50+params+0x40-2;
	//  params+0x20 resized to {params+0x40-params+0x4C, size.y,
	//  size.z} and placed at params+0x18 pos + its width;
	//  params+0x24 resized to {params+0x40, size.y, size.z} and
	//  placed at params+0x18 pos.x + params+0x50; params+0x28
	//  copies params+0x24's position), fire 0x4AE on params+0x14
	//  (gate pop(7) for state 7), CallPropertySetter(0x1A7, 1) on
	//  the property-2 poll result, fire 0x13E on params+0x14
	//  (gate pop(8) for state 8), journal 2, clear params+0x10,
	//  release (stack size -= 2). When the width exceeds the
	//  params+0x20 sprite size (moving branch @0x6A935C): local 1
	//  = local 0 * RealTimePassed; params+0x18 x = floor(pos.x -
	//  local 1); params+0x20 width = pos1C.x - pos18.x -
	//  size18.x, placed at pos18.x + size18.x; params+0x24 width
	//  = size20.x + params+0x4C, placed at pos18.x + params+0x50;
	//  the params+0x14 property-2 node's size.x = params+0x24
	//  size.x and its position = params+0x24's; when the Common
	//  params+0x84 -> +0x88 chain word at +0x08 is set,
	//  params+0x08 is clear and that node's params+0x10 float ==
	//  0.0f (native lahf sentinel), copy params+0x24's size.x and
	//  position to params+0x28; state 5 and a frame wait.
	static void Local_6A8B70(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto localF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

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
		auto frameWait = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = state;
			FrameWaitTail(thread);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			node->_86B4B0(2);
			params[0x10 / sizeof(uint32_t)] = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_6A6900(thread, 0);
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			frameWait(2);
			return;

		case 1:
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			frameWait(2);
			return;

		case 2:
		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 4:
			{
				const int r = gate(4);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto layout;

		case 5:
		case 6:
			{
				const int r = gate(6);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto layout;

		case 7:
			{
				const int r = gate(7);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto finish_anim;

		case 8:
			{
				const int r = gate(8);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			goto journal_finish;

		default:
			release();
			return;
		}

		//  Common body (states 2/3 fallthrough).
		{
			const float scaled = PF(0x3C) * PF(0x34) * 0.01f;
			const int intVal = (int)scaled;
			node->_86B4B0(0xE);
			PF(0x40) = (float)intVal;
			localF(0) = 1.0f;
			int pollWord = 0;
			PollWord_869E80(ParamNode(node, 0x14), 2, &pollWord);
			{
				const int four = 4;
				if (Node* const target = (Node*)(uintptr_t)(uint32_t)pollWord)
					target->CallPropertySetter(0x1A7, &four);
			}
			if (Node* const target = ParamNode(node, 0x14))
				target->TriggerGlobalScript(0x4AD, nullptr);
			const int r = gate(4);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	layout:
		{
			Node* const spr20 = ParamNode(node, 0x20);
			Vector4f size20;
			if (spr20)
				((Sprite*)spr20)->GetSpriteSize(size20);
			if (PF(0x40) - PF(0x4C) > size20.x)
				goto moving;

			Node* const spr1C = ParamNode(node, 0x1C);
			Node* const spr18 = ParamNode(node, 0x18);
			Node* const spr24 = ParamNode(node, 0x24);
			Node* const spr28 = ParamNode(node, 0x28);

			Vector4f pos1C;
			if (spr1C)
				spr1C->GetPos(pos1C);
			if (spr18)
				spr18->SetPos(Vector4f(pos1C.x, pos1C.y, pos1C.z, 0.0f));

			if (spr18)
			{
				Vector4f posA, posB;
				spr18->GetPos(posA);
				spr18->GetPos(posB);
				const float shift = PF(0x50) + PF(0x40) - 2.0f;
				spr18->SetPos(Vector4f(posB.x - shift, posB.y, posB.z, 0.0f));
			}
			if (spr20)
			{
				Vector4f sz;
				((Sprite*)spr20)->GetSpriteSize(sz);
				((Sprite*)spr20)->SetSpriteSize(
					Vector4f(PF(0x40) - PF(0x4C), sz.y, sz.z, 0.0f));
			}
			if (spr20 && spr18)
			{
				Vector4f pos20, pos18, size18;
				spr20->GetPos(pos20);
				spr18->GetPos(pos18);
				((Sprite*)spr18)->GetSpriteSize(size18);
				spr20->SetPos(Vector4f(pos18.x + size18.x, pos20.y, pos20.z, 0.0f));
			}
			if (spr24)
			{
				Vector4f sz;
				((Sprite*)spr24)->GetSpriteSize(sz);
				((Sprite*)spr24)->SetSpriteSize(Vector4f(PF(0x40), sz.y, sz.z, 0.0f));
			}
			if (spr24 && spr18)
			{
				Vector4f pos24, pos18;
				spr24->GetPos(pos24);
				spr18->GetPos(pos18);
				spr24->SetPos(Vector4f(pos18.x + PF(0x50), pos24.y, pos24.z, 0.0f));
			}
			if (spr28 && spr24)
			{
				Vector4f pos28, pos24;
				spr28->GetPos(pos28);
				spr24->GetPos(pos24);
				spr28->SetPos(Vector4f(pos24.x, pos24.y, pos24.z, 0.0f));
			}

			if (Node* const target = ParamNode(node, 0x14))
				target->TriggerGlobalScript(0x4AE, nullptr);
			{
				const int r = gate(7);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		}

	finish_anim:
		{
			int pollWord = 0;
			PollWord_869E80(ParamNode(node, 0x14), 2, &pollWord);
			const int one = 1;
			if (Node* const target = (Node*)(uintptr_t)(uint32_t)pollWord)
				target->CallPropertySetter(0x1A7, &one);
			if (Node* const target = ParamNode(node, 0x14))
				target->TriggerGlobalScript(0x13E, nullptr);
			const int r = gate(8);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

	journal_finish:
		node->_86B4B0(2);
		params[0x10 / sizeof(uint32_t)] = 0;
		release();
		return;

	moving:
		{
			Node* const spr18 = ParamNode(node, 0x18);
			Node* const spr1C = ParamNode(node, 0x1C);
			Node* const spr20 = ParamNode(node, 0x20);
			Node* const spr24 = ParamNode(node, 0x24);
			Node* const spr28 = ParamNode(node, 0x28);

			localF(1) = localF(0) * Scene::RealTimePassed;

			Vector4f pos18a, pos18b;
			if (spr18)
				spr18->GetPos(pos18a);
			if (spr18)
				spr18->GetPos(pos18b);
			const float atanVal = floorf(pos18b.x - localF(1));
			if (spr18)
				spr18->SetPos(Vector4f(atanVal, pos18a.y, pos18a.z, 0.0f));

			Vector4f size20;
			if (spr20)
				((Sprite*)spr20)->GetSpriteSize(size20);
			Vector4f pos1C, pos18c, size18;
			if (spr1C)
				spr1C->GetPos(pos1C);
			if (spr18)
				spr18->GetPos(pos18c);
			if (spr18)
				((Sprite*)spr18)->GetSpriteSize(size18);
			if (spr20)
			{
				const float width = pos1C.x - pos18c.x - size18.x;
				((Sprite*)spr20)->SetSpriteSize(Vector4f(width, size20.y, size20.z, 0.0f));
			}

			if (spr20 && spr18)
			{
				Vector4f pos20, pos18d, size18b;
				spr20->GetPos(pos20);
				spr18->GetPos(pos18d);
				((Sprite*)spr18)->GetSpriteSize(size18b);
				spr20->SetPos(Vector4f(pos18d.x + size18b.x, pos20.y, pos20.z, 0.0f));
			}

			if (spr24 && spr20)
			{
				Vector4f size24, size20b;
				((Sprite*)spr24)->GetSpriteSize(size24);
				((Sprite*)spr20)->GetSpriteSize(size20b);
				((Sprite*)spr24)->SetSpriteSize(
					Vector4f(size20b.x + PF(0x4C), size24.y, size24.z, 0.0f));
			}
			if (spr24 && spr18)
			{
				Vector4f pos24, pos18e;
				spr24->GetPos(pos24);
				spr18->GetPos(pos18e);
				spr24->SetPos(Vector4f(pos18e.x + PF(0x50), pos24.y, pos24.z, 0.0f));
			}

			{
				int wordA = 0, wordB = 0;
				PollWord_869E80(ParamNode(node, 0x14), 2, &wordA);
				PollWord_869E80(ParamNode(node, 0x14), 2, &wordB);
				Node* const pollA = (Node*)(uintptr_t)(uint32_t)wordA;
				Node* const pollB = (Node*)(uintptr_t)(uint32_t)wordB;
				Vector4f pollSize, size24b;
				if (pollB)
					((Sprite*)pollB)->GetSpriteSize(pollSize);
				if (spr24)
					((Sprite*)spr24)->GetSpriteSize(size24b);
				if (pollA)
					((Sprite*)pollA)->SetSpriteSize(
						Vector4f(size24b.x, pollSize.y, pollSize.z, 0.0f));

				int wordC = 0, wordD = 0;
				PollWord_869E80(ParamNode(node, 0x14), 2, &wordC);
				PollWord_869E80(ParamNode(node, 0x14), 2, &wordD);
				Node* const pollC = (Node*)(uintptr_t)(uint32_t)wordC;
				Node* const pollD = (Node*)(uintptr_t)(uint32_t)wordD;
				Vector4f pollPos, pos24b;
				if (pollD)
					pollD->GetPos(pollPos);
				if (spr24)
					spr24->GetPos(pos24b);
				if (pollC)
					pollC->SetPos(Vector4f(pos24b.x, pos24b.y, pos24b.z, 0.0f));
			}

			{
				Node* const chain84 = ParamNode(CommonScriptNode, 0x84);
				Node* const chain88 = chain84 ? ParamNode(chain84, 0x88) : nullptr;
				const uint32_t chainWord8 = chain88 && chain88->m_Parameters
					? chain88->m_Parameters[0x08 / sizeof(uint32_t)] : 0;
				if (chain88 && chainWord8 != 0 &&
				    params[0x08 / sizeof(uint32_t)] == 0)
				{
					Node* const chain84b = ParamNode(CommonScriptNode, 0x84);
					Node* const chain88b = chain84b ? ParamNode(chain84b, 0x88) : nullptr;
					const float sentinel = chain88b && chain88b->m_Parameters
						? *(const float*)&chain88b->m_Parameters[0x10 / sizeof(uint32_t)]
						: 0.0f;
					if (sentinel == 0.0f && spr28 && spr24)
					{
						Vector4f size28, size24c;
						((Sprite*)spr28)->GetSpriteSize(size28);
						((Sprite*)spr24)->GetSpriteSize(size24c);
						((Sprite*)spr28)->SetSpriteSize(
							Vector4f(size24c.x, size28.y, size28.z, 0.0f));
						Vector4f pos28, pos24c;
						spr28->GetPos(pos28);
						spr24->GetPos(pos24c);
						spr28->SetPos(Vector4f(pos24c.x, pos24c.y, pos24c.z, 0.0f));
					}
				}
			}
		}
		frameWait(5);
	}

	//  Purpose: paired state for method 0x2BE (@0x6A9DE0, objdump):
	//  run Helper_6A78A0(thread, &out); when no saved callstack
	//  ref remains, install the Handler_6A6780 -> Handler_6A8820
	//  pair in phase 0 against GlobalScriptsArray[121] (@0x48CE10).
	//  Decrease tail.
	static void State_6A9DE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6A78A0(thread, &out);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6A6780, 0, &Handler_6A8820,
			                               node, (Scriptbaked*)GlobalScriptsArray[121]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6A9E30, objdump):
	//  when params+0x0C is set, install the Handler_6A6780 ->
	//  Handler_6A8820 pair in phase 0 against
	//  GlobalScriptsArray[121]. Decrease tail.
	static void State_6A9E30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x0C / sizeof(uint32_t)] != 0)
			thread->StoreMethodInformation(&Handler_6A6780, 0, &Handler_6A8820,
			                               node, (Scriptbaked*)GlobalScriptsArray[121]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x6A9E70, objdump):
	//  install the Handler_6A8790 -> Handler_6A8820 pair in phase
	//  -1 against GlobalScriptsArray[121]. Decrease tail.
	static void State_6A9E70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6A8790, -1, &Handler_6A8820,
		                               node, (Scriptbaked*)GlobalScriptsArray[121]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4AF (@0x6A9EA0, objdump):
	//  damage/heal adjustment. When params+0x08 is set: journal
	//  0xA on the Cache params+0x258 node, clear its params+0x3C,
	//  Helper_6A6A70 (bail on ref), then its params+0x38 +=
	//  params+0x38 * args[0] * 0.01f (journal 9 on it). When clear:
	//  journal 3 on it, clear its params+0x20, Helper_6A6A70 (bail
	//  on ref), then its params+0x1C += params+0x1C * args[0] *
	//  0.01f (journal 2 on it). Common: journal 0xB on the current
	//  node, params+0x34 += args[0] clamped at 200 (second journal
	//  0xB when clamped), install the Handler_6A8820 ->
	//  Local_6A8B70 pair in phase 0 against
	//  GlobalScriptsArray[121]. Decrease tail.
	static void State_6A9EA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const float argF = *(const float*)args;
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);

		if (params[0x08 / sizeof(uint32_t)] != 0)
		{
			if (cache258)
				cache258->_86B4B0(0xA);
			if (cache258 && cache258->m_Parameters)
				*(float*)&cache258->m_Parameters[0x3C / sizeof(uint32_t)] = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_6A6A70(thread, 0);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (cache258 && cache258->m_Parameters)
			{
				float& slot = *(float*)&cache258->m_Parameters[0x38 / sizeof(uint32_t)];
				const float value = slot + slot * argF * 0.01f;
				cache258->_86B4B0(9);
				slot = value;
			}
		}
		else
		{
			if (cache258)
				cache258->_86B4B0(3);
			if (cache258 && cache258->m_Parameters)
				*(float*)&cache258->m_Parameters[0x20 / sizeof(uint32_t)] = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_6A6A70(thread, 0);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (cache258 && cache258->m_Parameters)
			{
				float& slot = *(float*)&cache258->m_Parameters[0x1C / sizeof(uint32_t)];
				const float value = slot + slot * argF * 0.01f;
				cache258->_86B4B0(2);
				slot = value;
			}
		}

		node->_86B4B0(0xB);
		{
			float& p34 = *(float*)&params[0x34 / sizeof(uint32_t)];
			p34 = p34 + argF;
			if (p34 > 200.0f)
			{
				node->_86B4B0(0xB);
				p34 = 200.0f;
			}
		}
		thread->StoreMethodInformation(&Handler_6A8820, 0, &Local_6A8B70,
		                               node, (Scriptbaked*)GlobalScriptsArray[121]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x22D (@0x6AA030,
	//  objdump): when params+0x10 is set, bare Decrease tail.
	//  When params+0x08 is clear, Helper_6A6A70(thread, 0) and the
	//  Decrease tail. Otherwise read the params+0x24 sprite size
	//  twice into locals 0/1 (at CurrentLocalOffset), local 2 =
	//  local1 - local0; when the difference is 0.0f (the native
	//  ucomiss/lahf test), bare Decrease tail. Else
	//  Helper_6A6900(thread, 0) under the current node (bail on
	//  ref), install the Handler_6A8820 -> Local_6A8910 pair in
	//  phase 0 against GlobalScriptsArray[121]. Decrease tail.
	static void State_6AA030(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (params[0x10 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (params[0x08 / sizeof(uint32_t)] == 0)
		{
			Helper_6A6A70(thread, 0);
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const sprite = ParamNode(node, 0x24);
		Vector4f size;
		if (sprite)
			((Sprite*)sprite)->GetSpriteSize(size);
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);
		local0 = size.x;
		Vector4f size2;
		if (sprite)
			((Sprite*)sprite)->GetSpriteSize(size2);
		float& local1 = *(float*)&thread->CurrentLocalSlot(1);
		local1 = size2.x;
		float& local2 = *(float*)&thread->CurrentLocalSlot(2);
		local2 = local1 - local0;

		if (local2 == 0.0f)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_6A6900(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_6A8820, 0, &Local_6A8910,
		                               node, (Scriptbaked*)GlobalScriptsArray[121]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_health_bar", "Node", false, true);
		inst->AddMember(0x1071, (char*)"false", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1072, nullptr, 0);
		inst->AddMember(0x1073, nullptr, 0);
		inst->AddMember(0x1061, nullptr, 0);
		inst->AddMember(0xdc9, nullptr, 0);
		inst->AddMember(0xe52, nullptr, 0);
		inst->AddMember(0x106f, nullptr, 0);
		inst->AddMember(0xb4e, nullptr, 0);
		inst->AddMember(0x1062, nullptr, 0);
		inst->AddMember(0x1074, nullptr, 0);
		inst->AddMember(0x1075, nullptr, 0);
		inst->AddMember(0x1070, nullptr, 0);
		inst->AddMember(0x1076, nullptr, 0);
		inst->AddMember(0xb4d, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0x1078, nullptr, 0);
		inst->AddMember(0x1079, nullptr, 0);
		inst->SetField60(&Handler_6A6780);
		inst->AddMethod(0x11e, &Handler_6A8790, &State_6A9E70);
		inst->AddMethod(0x11f, &Handler_6A8820, &State_6A88E0);
		inst->AddMethod(0x13a, &Handler_6A6780, &State_6A86E0);
		inst->AddMethod(0x13d, &Handler_6A6780, &State_6A67F0);
		inst->AddMethod(0x161, &Handler_6A6780, &State_6A9E30);
		inst->AddMethod(0x22d, &Handler_6A8820, &State_6AA030);
		inst->AddMethod(0x2be, &Handler_6A6780, &State_6A9DE0);
		inst->AddMethod(0x461, &Handler_6A6780, &State_6A8730);
		inst->AddMethod(0x4af, &Handler_6A8820, &State_6A9EA0);
		inst->AddLocal(&Handler_6A6780, nullptr);
		inst->AddLocal(&Handler_6A8790, nullptr);
		inst->AddLocal(&Handler_6A8820, tNUMBER);
		inst->AddLocal(&Handler_6A8820, tNUMBER);
		inst->AddLocal(&Handler_6A8820, tNUMBER);
		inst->AddLocal(&Local_6A8910, tNUMBER);
		inst->AddLocal(&Local_6A8910, tNUMBER);
		inst->AddLocal(&Local_6A8910, tNUMBER);
		inst->AddLocal(&Local_6A8B70, tNUMBER);
		inst->AddLocal(&Local_6A8B70, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_health_bar::Create();
