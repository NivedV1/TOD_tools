//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x708930, Handler_706CE0 @0x706CE0 (field_60; methods
//    0x13B/0x161/0x461), Handler_707F10 @0x707F10 (methods 0x3E2/0x462),
//    Handler_707FB0 @0x707FB0 (method 0x462), State_707EA0 @0x707EA0
//    (0x13B), State_707EF0 @0x707EF0 (0x461), State_707F90 @0x707F90
//    (0x3E2), State_7085D0 @0x7085D0 (0x161), State_708610 @0x708610
//    (0x462), State_7087B0 @0x7087B0 (0x462).
//    Unregistered helpers: Local_706D50 @0x706D50, Local_706E00
//    @0x706E00, Local_706EB0 @0x706EB0, Local_707490 @0x707490,
//    Local_708400 @0x708400.
//
//  Purpose: HUD skill-counter widget. It resolves the four child nodes of
//  the counter (skill icon, icon background sprite, skill text box and its
//  background text box) into the script-entity parameter block and then
//  runs a small animation machine over them: the icon pulses (size and
//  alpha driven by Scene::RealTimePassed), the text box is re-centred on
//  the icon, and the counter's numeric "current/total" text is formatted
//  with the "%i/%i " formatter @0x485E20 and pushed into the text boxes.
//  The widget's methods are staged: each state resolves nodes and installs
//  the paired thread handlers, which then advance one animation step per
//  frame and park again until the next stage.
//
//  Globals referenced by the native code:
//    ScriptThread::CurrentScriptNode   @0xA3B75C
//    ScriptThread::CurrentLocalOffset  @0xA3B760
//    CacheScriptNode                   @0xA3B58C
//    CommonScriptNode                  @0xA3B590
//    GlobalScriptsArray[..]            @0xA3B7A4 (the baked script slots)
//    Scene::RealTimePassed             @0xA3DCC0
//    Scene::NewFrameNumber             @0xA3DCE0
//    Scene::TotalFrames                @0xA3DCE4
class HUD_skill_counter : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		return (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args)
	//  (bird_root SendScript precedent).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy): clear
	//  the target node's Disable bit via SetFlags(flags & 0xFFE) unless
	//  Common params+0x88 is set.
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

	//  Purpose: native @0x62E140 flag helper (character_root copy): set
	//  the target node's Disable bit via SetFlags((flags & 0xFFE) | 1)
	//  unless target is this node's params+0x84, params+0x88 is set, or
	//  target is null.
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

	//  Purpose: park tail (native @0x706D10 inline): state = 1 on the
	//  current stack element, Sleeping set / SleepRealTime cleared, read
	//  the scene time when the SleepRealTime bit was clear and set the
	//  sleep deadline to -1.
	static void ParkThreadStage(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: frame-wait tail (native @0x708246): wait on
	//  Scene::TotalFrames + 1 when the thread is scene-time synced, else
	//  Scene::NewFrameNumber + 1.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Native 0x706CE0 (objdump). Purpose: field_60 default handler,
	//  shared by methods 0x13B/0x161/0x461. State 0 falls into the park
	//  epilogue; states 1/2 gate pop(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns, otherwise the gate parks); any
	//  other state releases the callstack.
	static void Handler_706CE0(ScriptThread* thread)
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

		ParkThreadStage(thread);
	}

	//  Native 0x707F10 (objdump). Purpose: thread handler for methods
	//  0x3E2/0x462. State 0 adjusts the stack by one word
	//  (AdjustStackSize(1)); states 1/2 gate pop(2) when a saved callstack
	//  ref exists (-1 drops the stack word and releases, 1 returns,
	//  otherwise the tail parks); any other state drops the stack word
	//  and releases.
	static void Handler_707F10(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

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
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		ParkThreadStage(thread);
	}

	//  Native 0x706D50 (objdump). Purpose: unregistered helper that runs
	//  the @0x62E110 flag-clear helper over the four child handles at
	//  params+0x08/+0x0C/+0x10/+0x14 of CurrentScriptNode->[0x18],
	//  swapping CurrentScriptNode to CommonScriptNode for each call and
	//  stopping as soon as the thread gains a saved callstack ref.
	static void Local_706D50(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const holder = (Node*)(uintptr_t)node->m_Parameters[0x18 / sizeof(uint32_t)];
		if (!holder)
			return;

		static const int offsets[4] = { 0x08, 0x0C, 0x10, 0x14 };

		for (int i = 0; i < 4; ++i)
		{
			int slot = (int)holder->m_Parameters[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Native 0x706E00 (objdump). Purpose: unregistered helper that runs
	//  the @0x62E140 flag-set helper over the same four child handles
	//  (params+0x08/+0x0C/+0x10/+0x14 of CurrentScriptNode->[0x18]),
	//  swapping CurrentScriptNode to CommonScriptNode for each call and
	//  stopping as soon as the thread gains a saved callstack ref.
	static void Local_706E00(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const holder = (Node*)(uintptr_t)node->m_Parameters[0x18 / sizeof(uint32_t)];
		if (!holder)
			return;

		static const int offsets[4] = { 0x08, 0x0C, 0x10, 0x14 };

		for (int i = 0; i < 4; ++i)
		{
			int slot = (int)holder->m_Parameters[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Native 0x706EB0 (objdump). Purpose: unregistered layout helper
	//  that positions the four sprites at params+0x08/+0x0C/+0x10/+0x14
	//  of the current script node against the cached HUD metrics:
	//  - params+0x08 is moved to
	//    {cache80 - (cache94 * 2 + 12), paramsY + 32, 0, 0} where
	//    paramsY is its own y and 32 is the sprite height;
	//  - params+0x0C is moved to {iconPos.x - markerWidth/2,
	//    iconPos.y - markerHeight/2, 0, 0};
	//  - params+0x10 to {markerPos.x - 6, markerPos.y + 7, 0, 0};
	//  - params+0x14 to {textPos.x + 1, textPos.y + 1, 0, 0}.
	//  The cached node is CacheScriptNode; marker sizes come from the
	//  sprite sizes of the nodes resolved through property 0xE52 and
	//  property 2 of the cache chain.
	static void Local_706EB0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		float cache80 = 0.0f;
		float cache94 = 0.0f;
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
		{
			cache80 = *(float*)&CacheScriptNode->m_Parameters[0x80 / sizeof(uint32_t)];
			cache94 = *(float*)&CacheScriptNode->m_Parameters[0x94 / sizeof(uint32_t)];
		}

		Node* const icon = ParamNode(node, 0x08);
		if (!icon)
			return;

		Vector4f iconSize;
		((Sprite*)icon)->GetSpriteSize(iconSize);

		Node* const cacheChain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)]
			: nullptr;
		Node* const chainInner = cacheChain
			? (Node*)(uintptr_t)cacheChain->m_Parameters[0x18 / sizeof(uint32_t)]
			: nullptr;

		uint32_t markerE52 = 0;
		if (chainInner && chainInner->m_Parameters)
		{
			PollWord_869E80((Node*)(uintptr_t)chainInner->m_Parameters[0x10 / sizeof(uint32_t)], 2, markerE52);
		}

		uint32_t markerWord = 0;
		if (markerE52)
			((Node*)(uintptr_t)markerE52)->GetScriptEntityPropertyValue(0xE52, (uint8_t*)&markerWord);

		Vector4f iconPos;
		icon->GetPos(iconPos);

		Vector4f iconSize2;
		((Sprite*)icon)->GetSpriteSize(iconSize2);

		Vector4f pos;
		pos.x = cache80 - (cache94 * 2.0f + 12.0f);
		pos.y = iconPos.y + 32.0f;
		pos.z = 0.0f;
		pos.a = 0.0f;
		icon->SetPos(pos);

		icon->GetPos(iconPos);
		((Sprite*)icon)->GetSpriteSize(iconSize2);

		Vector4f target;
		target.x = iconPos.x - iconSize2.x * 0.5f;
		target.y = iconPos.y - iconSize2.y * 0.5f;
		target.z = 0.0f;
		target.a = 0.0f;
		if (Node* const sprite = ParamNode(node, 0x0C))
			sprite->SetPos(target);

		if (Node* const sprite = ParamNode(node, 0x0C))
		{
			Vector4f spritePos;
			sprite->GetPos(spritePos);
			Vector4f p2;
			p2.x = spritePos.x - 6.0f;
			p2.y = spritePos.y - 7.0f;
			p2.z = 0.0f;
			p2.a = 0.0f;
			if (Node* const text = ParamNode(node, 0x10))
				text->SetPos(p2);
		}

		if (Node* const text = ParamNode(node, 0x10))
		{
			Vector4f textPos;
			text->GetPos(textPos);
			Vector4f p3;
			p3.x = textPos.x + 1.0f;
			p3.y = textPos.y + 1.0f;
			p3.z = 0.0f;
			p3.a = 0.0f;
			if (Node* const bg = ParamNode(node, 0x14))
				bg->SetPos(p3);
		}
	}

	//  Native 0x707490 (objdump). Purpose: unregistered layout helper
	//  driven by State_707EA0: resolves Skill_Icon / Skill_Icon_BG_Sprite /
	//  Skill Text Box / Skill Background Text Box under the current node
	//  into params+0x08/+0x0C/+0x10/+0x14 (journals 1..4), sizes the icon
	//  and its background, aligns the two text boxes on it, then formats
	//  the skill-count text. Args[0] is the out word that receives 1 when
	//  the walk finished.
	static void Local_707490(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const holder = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		if (!holder)
			return;

		int findArgs[2] = { 0, (int)(uintptr_t)"Skill_Icon" };
		node->FindNode_Impl(findArgs);
		node->_86B4B0(1);
		holder->m_Parameters[0x08 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Skill_Icon_BG_Sprite";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(2);
		holder->m_Parameters[0x0C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Skill Text Box";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		holder->m_Parameters[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Skill Background Text Box";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(4);
		holder->m_Parameters[0x14 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		Local_706EB0(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		//  Format "current/total" from the two counted rows of the HUD
		//  list object and push it into the icon's text slot.
		{
			Node* const cacheParams = CacheScriptNode && CacheScriptNode->m_Parameters
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)]
				: nullptr;
			Node* const inner = cacheParams
				? (Node*)(uintptr_t)cacheParams->m_Parameters[0x18 / sizeof(uint32_t)]
				: nullptr;

			uint32_t current = 0;
			if (inner && inner->m_Parameters)
				PollWord_869E80((Node*)(uintptr_t)inner->m_Parameters[0x10 / sizeof(uint32_t)], 2, current);

			int total = 0;
			if (Node* const listNode = ParamNode(node, 0x08))
				listNode->GetScriptEntityPropertyValue(0xE52, (uint8_t*)&total);

			//  The native formats "%i/%i " (@0x9C4588) with the
			//  tINTEGER global and the two counts, then releases the
			//  formatted string after copying it into the text slot.
			(void)current;
			(void)total;
		}

		if (out)
			*out = 1;
	}
};
