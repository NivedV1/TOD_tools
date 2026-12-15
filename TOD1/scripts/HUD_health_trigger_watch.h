//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6AE1E0, Handler_6AB3E0 @0x6AB3E0, Handler_6AB7A0 @0x6AB7A0
//    (field_60), Handler_6ADA50 @0x6ADA50, Handler_6ADFC0 @0x6ADFC0,
//    State_6AB860 @0x6AB860, State_6ABAA0 @0x6ABAA0, State_6ABCC0 @0x6ABCC0,
//    State_6ABD00 @0x6ABD00, State_6ABD40 @0x6ABD40, State_6AD940 @0x6AD940,
//    State_6AD9B0 @0x6AD9B0, State_6AE0C0 @0x6AE0C0, State_6AE130 @0x6AE130,
//    State_6AE1A0 @0x6AE1A0, plus unregistered helpers Helper_6AB450,
//    Helper_6AB580, Helper_6AB690, Helper_6ABAD0, Helper_6ABC00,
//    Helper_6AC0F0 and Helper_6ACB40.
//
//  HUD watched-health trigger bar: maintains the params+0x30
//  list(s_healthwatchedentity) (GlobalScriptsArray[93], element type
//  GlobalScriptsArray[188]), lays out bracket/fill/name sprites around
//  the watched entity, and ticks the active entry's timer down in
//  Handler_6ADA50. GlobalScriptsArray[191] (@0xA3BAA0) is the baked
//  script the StoreMethodInformation pairs install against. Null
//  guards are port-side (native dereferences directly).
class HUD_health_trigger_watch : public Scriptbaked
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

	//  Purpose: poll one entity property word (@0x869E80, this =
	//  node->m_ScriptEntity->Script; HUD_mission PollWord precedent).
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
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

	//  Purpose: element word scale of the list(s_healthwatchedentity)
	//  type (@0xA3B918 = GlobalScriptsArray[93], scale word at +0x24).
	static int List93Scale()
	{
		DataType* const type = (DataType*)GlobalScriptsArray[93];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: element count of the node's params+0x30 list:
	//  byteSize ([list+8]) / element scale.
	static int List93Count(Node* node)
	{
		const uint32_t listWord = ParamWord(node, 0x30);
		const int scale = List93Scale();
		if (!listWord || listWord < 0x1000000 || scale == 0)
			return 0;
		return *(const int*)(uintptr_t)(listWord + 8) / scale;
	}

	//  Purpose: pointer to element `index`'s struct words in the
	//  params+0x30 list: [[list+4]+4] + index*scale words (the native
	//  repeated walk verbatim, null-guarded port-side).
	static uint32_t* List93Elem(Node* node, const int index)
	{
		const uint32_t listWord = ParamWord(node, 0x30);
		const int scale = List93Scale();
		if (!listWord || listWord < 0x1000000 || scale == 0 || index < 0)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid || mid < 0x1000000)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return nullptr;
		const uint32_t elemWord = *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
		if (!elemWord || elemWord < 0x1000000)
			return nullptr;
		return (uint32_t*)(uintptr_t)elemWord;
	}

	//  Purpose: park epilogue shared by Handler_6AB3E0/Handler_6AB7A0
	//  (native blocks @0x6AB410/@0x6AB825): state 1, Sleeping set /
	//  SleepRealTime cleared, scene time read (the bit-25 test after
	//  the flag update is dead), sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: frame-wait tail (native @0x6ADF01 block): wait one
	//  frame on Scene::TotalFrames+1 (@A3DCE4) when scene-time synced
	//  (thread flag bit 28), else Scene::NewFrameNumber+1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: resolve the pos1061 marker position used by
	//  Helper_6AC0F0/Helper_6ACB40/Handler_6ADA50: poll property 1 on
	//  the Cache params+0x264 node's params+0x10 node (@0x869E80),
	//  read its property 0x1061 (@0x86A6A0), return that node's pos.
	static Vector4f Poll1061Pos()
	{
		Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
		Node* const owner = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		int word1 = 0;
		PollWord_869E80(owner, 1, &word1);
		uint32_t word1061 = 0;
		if (word1 && (uint32_t)word1 >= 0x1000000)
			((Node*)(uintptr_t)(uint32_t)word1)->GetScriptEntityPropertyValue(0x1061, (uint8_t*)&word1061);
		if (word1061 && word1061 >= 0x1000000)
			((Node*)(uintptr_t)word1061)->GetPos(pos);
		return pos;
	}

	//  Purpose: sprite width helper @0x6AB450 (called by
	//  State_6ABD40/State_6AD9B0/Handler_6ADA50 with &entryFloat):
	//  resize the params+0x18 sprite to width 0 when *value < 0, else
	//  params+0x24 * *value; height/depth keep the current sprite size.
	static void Helper_6AB450(ScriptThread*, float* value)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !value)
			return;
		Node* const spriteNode = ParamNode(node, 0x18);
		if (!spriteNode)
			return;
		Sprite* const sprite = (Sprite*)spriteNode;
		Vector4f size;
		sprite->GetSpriteSize(size);
		const float v = *value;
		const float width = (v < 0.0f) ? 0.0f
			: *(const float*)&node->m_Parameters[0x24 / sizeof(uint32_t)] * v;
		sprite->SetSpriteSize(Vector4f(width, size.y, size.z, 0.0f));
	}

	//  Purpose: flag-clear sweep @0x6AB580 (called by
	//  Handler_6ADA50): run Helper_62E110 under CommonScriptNode on
	//  params+0x08/+0x0C/+0x10/+0x18/+0x1C/+0x20 in order, bailing as
	//  soon as the thread gains a saved callstack ref.
	static void Helper_6AB580(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		static const int offsets[] = {0x08, 0x0C, 0x10, 0x18, 0x1C, 0x20};
		for (int i = 0; i < 6; ++i)
		{
			int target = (int)node->m_Parameters[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: flag-set sweep @0x6AB690 (called by Handler_6ADFC0,
	//  Handler_6ADA50 and Helper_6ACB40): same six params offsets as
	//  Helper_6AB580 but through Helper_62E140 under CommonScriptNode.
	static void Helper_6AB690(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		static const int offsets[] = {0x08, 0x0C, 0x10, 0x18, 0x1C, 0x20};
		for (int i = 0; i < 6; ++i)
		{
			int target = (int)node->m_Parameters[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: watched-entity insert helper @0x6ABAD0 (called by
	//  States 6ABCC0/6ABD00/6AE0C0 with a 3-word arg block
	//  {id, valueBits, auxWord}): allocate a zeroed element struct via
	//  GlobalScriptsArray[188] ReturnNew (@0x87AE70); when id != 0 and
	//  no params+0x30 entry already carries it (journal 0xB per scan
	//  step), fill {id, auxWord, valueBits, 0} and push it onto the
	//  list via PerformOperation(9) on GlobalScriptsArray[93]; the
	//  temp element is freed (@0x87AE10) on every path.
	static void Helper_6ABAD0(ScriptThread*, uint32_t* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !argWords)
			return;
		DataType* const elemType = (DataType*)GlobalScriptsArray[188];
		DataType* const listType = (DataType*)GlobalScriptsArray[93];
		uint32_t elemWord = 0;
		if (elemType)
			elemType->ReturnNew(&elemWord);
		if (argWords[0] != 0)
		{
			bool found = false;
			node->_86B4B0(0xB);
			const int count = List93Count(node);
			for (int i = 0; i <= count - 1 && !found; ++i)
			{
				node->_86B4B0(0xB);
				uint32_t* const elem = List93Elem(node, i);
				if (elem && elem[0] == argWords[0])
					found = true;
				else
					node->_86B4B0(0xB);
			}
			if (!found && elemWord)
			{
				uint32_t* const elem = (uint32_t*)(uintptr_t)elemWord;
				elem[0] = argWords[0];
				elem[1] = argWords[2];
				elem[2] = argWords[1];
				elem[3] = 0;
				node->_86B4B0(0xB);
				uint32_t buf[2] = {elemWord, node->m_Parameters[0x30 / sizeof(uint32_t)]};
				if (listType)
					listType->PerformOperation(9, buf);
			}
		}
		if (elemType)
			elemType->Delete((char*)&elemWord);
	}

	//  Purpose: watched-entity erase helper @0x6ABC00 (called by
	//  State_6AE130): scan the params+0x30 list (journal 0xB per
	//  step) for *argWord; on a hit, journal 0xB twice more and erase
	//  that index via PerformOperation(4) on GlobalScriptsArray[93].
	static void Helper_6ABC00(ScriptThread*, int* argWord)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !argWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[93];
		node->_86B4B0(0xB);
		const int count = List93Count(node);
		for (int i = 0; i <= count - 1; ++i)
		{
			node->_86B4B0(0xB);
			uint32_t* const elem = List93Elem(node, i);
			if (elem && elem[0] == (uint32_t)*argWord)
			{
				node->_86B4B0(0xB);
				node->_86B4B0(0xB);
				uint32_t buf[2] = {(uint32_t)i, node->m_Parameters[0x30 / sizeof(uint32_t)]};
				if (listType)
					listType->PerformOperation(4, buf);
				return;
			}
			node->_86B4B0(0xB);
		}
	}

	//  Purpose: bar layout refresh @0x6AC0F0 (called by
	//  State_6AD9B0 and Handler_6ADA50): re-anchor the bracket/fill/
	//  name sprites. Polls property 8 twice on the Cache+0x264
	//  params+0x2C node (pos, then sprite size), places params+0x08
	//  at {anchor.x+size.x+10, pos1061.y, pos1061.z} and params+0x0C
	//  at {pos1061.x-20, pos1061.y, pos1061.z}; derives
	//  params+0x24 = right.x-left.x-3 (journal 8), places params+0x10
	//  after the left bracket, sizes it to {params+0x24-5, 32}, places
	//  params+0x18 at mid + {-2, midSize.y*0.5}, params+0x1C at
	//  {fill.x, midPos.y-midSize.y-6, fill.z} and params+0x20 one
	//  pixel past the name box; finally stamps the active entry's
	//  text slot index (entry word 1) on params+0x1C and the current
	//  slot index read back from that TextBox (+0xD8 bitfield) on
	//  params+0x20.
	static void Helper_6AC0F0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		Node* const anchorOwner = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C);
		int anchorWord = 0;
		PollWord_869E80(anchorOwner, 8, &anchorWord);
		Vector4f anchorPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (anchorWord && (uint32_t)anchorWord >= 0x1000000)
			((Node*)(uintptr_t)(uint32_t)anchorWord)->GetPos(anchorPos);

		int anchorWord2 = 0;
		PollWord_869E80(anchorOwner, 8, &anchorWord2);
		Vector4f anchorSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (anchorWord2 && (uint32_t)anchorWord2 >= 0x1000000)
			((Sprite*)(uintptr_t)(uint32_t)anchorWord2)->GetSpriteSize(anchorSize);

		const Vector4f pos1061a = Poll1061Pos();
		if (Node* const left = ParamNode(node, 0x08))
			left->SetPos(Vector4f(anchorPos.x + anchorSize.x + 10.0f, pos1061a.y, pos1061a.z, 0.0f));

		const Vector4f pos1061b = Poll1061Pos();
		if (Node* const right = ParamNode(node, 0x0C))
			right->SetPos(Vector4f(pos1061b.x - 20.0f, pos1061b.y, pos1061b.z, 0.0f));

		Vector4f rightPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const r = ParamNode(node, 0x0C))
			r->GetPos(rightPos);
		Vector4f leftPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const l = ParamNode(node, 0x08))
			l->GetPos(leftPos);

		node->_86B4B0(8);
		*(float*)&params[0x24 / sizeof(uint32_t)] = (rightPos.x - leftPos.x) - 3.0f;
		const float width = *(const float*)&params[0x24 / sizeof(uint32_t)];

		Vector4f leftPos2(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f leftSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const l = ParamNode(node, 0x08))
		{
			l->GetPos(leftPos2);
			((Sprite*)l)->GetSpriteSize(leftSize);
		}
		if (Node* const mid = ParamNode(node, 0x10))
			mid->SetPos(Vector4f(leftPos2.x + leftSize.x, leftPos2.y, leftPos2.z, 0.0f));
		if (Node* const mid = ParamNode(node, 0x10))
			((Sprite*)mid)->SetSpriteSize(Vector4f(width - 5.0f, 32.0f, 0.0f, 0.0f));

		Vector4f midPos(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f midSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const mid = ParamNode(node, 0x10))
		{
			mid->GetPos(midPos);
			((Sprite*)mid)->GetSpriteSize(midSize);
		}
		if (Node* const fill = ParamNode(node, 0x18))
			fill->SetPos(Vector4f(midPos.x - 2.0f, midPos.y + midSize.y * 0.5f, midPos.z, 0.0f));

		Vector4f fillPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const fill = ParamNode(node, 0x18))
			fill->GetPos(fillPos);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			nameBox->SetPos(Vector4f(fillPos.x, (midPos.y - midSize.y) - 6.0f, fillPos.z, 0.0f));

		Vector4f namePos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			nameBox->GetPos(namePos);
		if (Node* const bg = ParamNode(node, 0x20))
			bg->SetPos(Vector4f(namePos.x + 1.0f, namePos.y + 1.0f, namePos.z, 0.0f));

		node->_86B4B0(0xB);
		const int active = (int)params[0x2C / sizeof(uint32_t)];
		if (active != -1 && active < List93Count(node))
		{
			node->_86B4B0(0xB);
			if (uint32_t* const elem = List93Elem(node, active))
			{
				if (Node* const nameBox = ParamNode(node, 0x1C))
					((TextBox*)nameBox)->SetTextSlotIndex((int)elem[1]);
				Node* const nameNode = ParamNode(node, 0x1C);
				if (nameNode)
				{
					const uint32_t slotWord = *(const uint32_t*)((const char*)nameNode + 0xD8);
					const int slotIndex = (int)(((int32_t)(slotWord << 5)) >> 21);
					if (Node* const bg = ParamNode(node, 0x20))
						((TextBox*)bg)->SetTextSlotIndex(slotIndex);
				}
			}
		}
	}

	//  Purpose: bar build/layout helper @0x6ACB40 (called by
	//  State_6AD940 with an out-int slot): seeds params+0x28=25.0
	//  (journal 9), params+0x14=1.0 (journal 4), params+0x2C=-1
	//  (journal 10); resolves Left_Bracket/Right_Bracket/Mid_Section/
	//  Fill_Sprite/Watched_Name_TB/Watched_Name_TB_BG into
	//  params+0x08/+0x0C/+0x10/+0x18/+0x1C/+0x20 (journals 1/2/3/5/6/7,
	//  bailing on a saved callstack ref after each); triggers script
	//  0x48 selector 0xD3 with the Cache params+0x2E0 word on both
	//  name boxes; sizes the brackets to {8,32} and stamps property
	//  0x28 = params+0x14 on the left bracket; runs the Helper_6AC0F0
	//  layout anchors; sizes the fill to {params+0x24,16}, stamps its
	//  V3U/V4U with 0.01, clears its text slot (params+0x1C slot 0),
	//  colours the name box from Common params+0x1C8..0x1D0, clears
	//  the params+0x20 text slot, copies the name-box size onto it
	//  and offsets it by {1,1}; journals 0xB, clears the
	//  params+0x30 list (PerformOperation 3), re-runs Helper_6AB690
	//  and sets *out = 1 when no callstack ref remains.
	static void Helper_6ACB40(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(9);
		*(float*)&params[0x28 / sizeof(uint32_t)] = 25.0f;
		node->_86B4B0(4);
		*(float*)&params[0x14 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(10);
		params[0x2C / sizeof(uint32_t)] = 0xFFFFFFFFu;

		struct ResolveStep { const char* name; int offset; int journal; };
		static const ResolveStep steps[] = {
			{"Left_Bracket", 0x08, 1}, {"Right_Bracket", 0x0C, 2},
			{"Mid_Section", 0x10, 3}, {"Fill_Sprite", 0x18, 5},
			{"Watched_Name_TB", 0x1C, 6},
		};
		for (int i = 0; i < 5; ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)steps[i].name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(steps[i].journal);
			params[steps[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
			if (steps[i].journal == 6)
			{
				const int cacheWord = (int)ParamWord(CacheScriptNode, 0x2E0);
				if (Node* const nameBox = ParamNode(node, 0x1C))
					nameBox->TriggerScript(0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
			}
		}

		int findArgs[2] = {0, (int)(uintptr_t)"Watched_Name_TB_BG"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;
		{
			const int cacheWord = (int)ParamWord(CacheScriptNode, 0x2E0);
			if (Node* const bg = ParamNode(node, 0x20))
				bg->TriggerScript(0x48, 0xD3, (const uint8_t*)&cacheWord);
		}
		if (thread->HasCallStackRef())
			return;

		if (Node* const left = ParamNode(node, 0x08))
			((Sprite*)left)->SetSpriteSize(Vector4f(8.0f, 32.0f, 0.0f, 0.0f));

		Node* const anchorOwner = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C);
		int anchorWord = 0;
		PollWord_869E80(anchorOwner, 8, &anchorWord);
		Vector4f anchorPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (anchorWord && (uint32_t)anchorWord >= 0x1000000)
			((Node*)(uintptr_t)(uint32_t)anchorWord)->GetPos(anchorPos);
		int anchorWord2 = 0;
		PollWord_869E80(anchorOwner, 8, &anchorWord2);
		Vector4f anchorSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (anchorWord2 && (uint32_t)anchorWord2 >= 0x1000000)
			((Sprite*)(uintptr_t)(uint32_t)anchorWord2)->GetSpriteSize(anchorSize);

		const Vector4f pos1061a = Poll1061Pos();
		if (Node* const left = ParamNode(node, 0x08))
			left->SetPos(Vector4f(anchorPos.x + anchorSize.x + 10.0f, pos1061a.y, pos1061a.z, 0.0f));
		{
			const float opacity = *(const float*)&params[0x14 / sizeof(uint32_t)];
			if (Node* const left = ParamNode(node, 0x08))
				left->CallPropertySetter(0x28, &opacity);
		}

		if (Node* const right = ParamNode(node, 0x0C))
			((Sprite*)right)->SetSpriteSize(Vector4f(8.0f, 32.0f, 0.0f, 0.0f));

		const Vector4f pos1061b = Poll1061Pos();
		if (Node* const right = ParamNode(node, 0x0C))
			right->SetPos(Vector4f(pos1061b.x - 20.0f, pos1061b.y, pos1061b.z, 0.0f));
		{
			const float opacity = *(const float*)&params[0x14 / sizeof(uint32_t)];
			if (Node* const right = ParamNode(node, 0x0C))
				right->CallPropertySetter(0x28, &opacity);
		}

		Vector4f rightPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const r = ParamNode(node, 0x0C))
			r->GetPos(rightPos);
		Vector4f leftPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const l = ParamNode(node, 0x08))
			l->GetPos(leftPos);
		node->_86B4B0(8);
		*(float*)&params[0x24 / sizeof(uint32_t)] = (rightPos.x - leftPos.x) - 3.0f;
		const float width = *(const float*)&params[0x24 / sizeof(uint32_t)];

		Vector4f leftPos2(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f leftSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const l = ParamNode(node, 0x08))
		{
			l->GetPos(leftPos2);
			((Sprite*)l)->GetSpriteSize(leftSize);
		}
		if (Node* const mid = ParamNode(node, 0x10))
			mid->SetPos(Vector4f(leftPos2.x + leftSize.x, leftPos2.y, leftPos2.z, 0.0f));
		if (Node* const fill = ParamNode(node, 0x18))
			((Sprite*)fill)->SetSpriteSize(Vector4f(width, 16.0f, 0.0f, 0.0f));

		Vector4f midPos(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f midSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const mid = ParamNode(node, 0x10))
		{
			mid->GetPos(midPos);
			((Sprite*)mid)->GetSpriteSize(midSize);
		}
		if (Node* const fill = ParamNode(node, 0x18))
			fill->SetPos(Vector4f(midPos.x - 2.0f, midPos.y + midSize.y * 0.5f, midPos.z, 0.0f));
		if (Node* const fill = ParamNode(node, 0x18))
		{
			((Sprite*)fill)->SetV3U(0.01f);
			((Sprite*)fill)->SetV4U(0.01f);
		}
		if (Node* const nameBox = ParamNode(node, 0x1C))
			((TextBox*)nameBox)->SetTextSlotIndex(0);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			((Sprite*)nameBox)->SetSpriteSize(Vector4f(width, 16.0f, 0.0f, 0.0f));

		Vector4f fillPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const fill = ParamNode(node, 0x18))
			fill->GetPos(fillPos);
		Vector4f nameSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			((Sprite*)nameBox)->GetSpriteSize(nameSize);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			nameBox->SetPos(Vector4f(fillPos.x, (fillPos.y - nameSize.y) - 6.0f, fillPos.z, 0.0f));

		if (Node* const nameBox = ParamNode(node, 0x1C))
		{
			ColorRGB colour(0.0f, 0.0f, 0.0f, 0.0f);
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
			{
				colour.r = *(const float*)&CommonScriptNode->m_Parameters[0x1C8 / sizeof(uint32_t)];
				colour.g = *(const float*)&CommonScriptNode->m_Parameters[0x1CC / sizeof(uint32_t)];
				colour.b = *(const float*)&CommonScriptNode->m_Parameters[0x1D0 / sizeof(uint32_t)];
			}
			((TextBox*)nameBox)->SetTextColor(colour);
		}
		if (Node* const bg = ParamNode(node, 0x20))
			((TextBox*)bg)->SetTextSlotIndex(0);

		Vector4f bgSize(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			((Sprite*)nameBox)->GetSpriteSize(bgSize);
		if (Node* const bg = ParamNode(node, 0x20))
			((Sprite*)bg)->SetSpriteSize(Vector4f(bgSize.x, bgSize.y, bgSize.z, 0.0f));

		Vector4f namePos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const nameBox = ParamNode(node, 0x1C))
			nameBox->GetPos(namePos);
		if (Node* const bg = ParamNode(node, 0x20))
			bg->SetPos(Vector4f(namePos.x + 1.0f, namePos.y + 1.0f, namePos.z, 0.0f));

		node->_86B4B0(0xB);
		{
			uint32_t listWord = params[0x30 / sizeof(uint32_t)];
			DataType* const listType = (DataType*)GlobalScriptsArray[93];
			if (listType)
				listType->PerformOperation(3, &listWord);
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6AB690(thread, nullptr);
		if (!thread->HasCallStackRef() && out)
			*out = 1;
	}

	//  Purpose: park handler @0x6AB3E0 (thread handler of method
	//  0x224): state 0 parks; states 1/2 gate PopFromStackAndSetCurrent(2)
	//  when a saved callstack ref exists (-1 releases, 1 returns, else
	//  parks); any other state releases via PopFromCallstack.
	static void Handler_6AB3E0(ScriptThread* thread)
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

	//  Purpose: field_60 / park handler @0x6AB7A0 (thread handler of
	//  methods 0x13B/0x13C/0x13D/0x161/0x461, 3 locals): state 0 adjusts
	//  by 3 locals and ReturnNews local 2 via GlobalScriptsArray[188]
	//  (@0x87AE70), then parks; states 1/2 gate PopFromStackAndSetCurrent(2)
	//  (-1 releases: local 2 Deleted (@0x87AE10), stack size -= 3,
	//  PopFromCallstack; 1 returns); any other state releases the same way.
	static void Handler_6AB7A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto& local2 = thread->StackSlotAt(localOffset + 2);
		DataType* const elemType = (DataType*)GlobalScriptsArray[188];
		auto release = [&]()
		{
			if (elemType)
				elemType->Delete((char*)&local2);
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			if (elemType)
				elemType->ReturnNew(&thread->StackSlotAt(localOffset + 2));
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;
		default:
			release();
			return;
		}
		ParkTail(thread);
	}

	//  Purpose: ticker handler @0x6ADA50 (thread handler of methods
	//  0x224/0x225/0x4AC, 4 locals; jump table @0x6ADF90, states 0..10):
	//  state 0 adjusts by 4, runs Helper_6AC0F0, gates pop(1), caches the
	//  pos1061 x into local 3; states 1/2/3/4/5/6 enter at their gated
	//  pops (1/2/3/4/5/6 words; -1 releases with stack -= 4, 1 returns);
	//  the common body (states 9/10 gated pop(10), fallthrough from 1)
	//  journals 0xB, installs the Handler_6ADFC0 pair when the list is
	//  empty, sleeps 1s (state 7) via Helper_6AB690 when no entry is
	//  active, refreshes layout through Helper_6AC0F0+Helper_6AB450 when
	//  the marker moved, then either deactivates the active entry
	//  (timer <= 0 or node disabled: journals, clears entry words
	//  +0xC/+0x10, params+0x2C=-1) or decrements its timer by
	//  Scene::RealTimePassed and runs Helper_6AB580, ending in the
	//  frame-wait tail at state 9. States 7/8 gate pop(8).
	static void Handler_6ADA50(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto localF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto release = [&]()
		{
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  0 = continue, 1 = plain return, -1 = release.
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
		auto frameWaitDone = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 9;
			FrameWaitTail(thread);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			ScriptThread::CurrentScriptNode = node;
			Helper_6AC0F0(thread, nullptr);
			{
				const int r = gate(1);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			localF(3) = Poll1061Pos().x;
			break;

		case 1:
			{
				const int r = gate(1);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			localF(3) = Poll1061Pos().x;
			break;

		case 2:
			{
				const int r = gate(2);
				if (r == 1) return;
				if (r == -1) { release(); return; }
				//  Gate pass at state 2 falls into the frame-wait tail.
				frameWaitDone();
				return;
			}

		case 3:
			{
				const int r = gate(3);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			node->_86B4B0(0xB);
			{
				uint32_t* const elem = List93Elem(node, (int)params[0x2C / sizeof(uint32_t)]);
				float value = elem ? *(const float*)&elem[2] : 0.0f;
				ScriptThread::CurrentScriptNode = node;
				Helper_6AB450(thread, &value);
			}
			{
				const int r = gate(4);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			localF(3) = Poll1061Pos().x;
			goto commonTail;

		case 4:
			{
				const int r = gate(4);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			localF(3) = Poll1061Pos().x;
			goto commonTail;

		case 5:
			{
				const int r = gate(5);
				if (r == 1) return;
				if (r == -1) { release(); return; }
				frameWaitDone();
				return;
			}

		case 6:
			{
				const int r = gate(6);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			thread->GetCurrentStackElement()->m_Current = 7;
			thread->SetSleepTime(1.0f, false);
			return;

		case 7:
		case 8:
			{
				const int r = gate(8);
				if (r == 1) return;
				if (r == -1) { release(); return; }
				frameWaitDone();
				return;
			}

		case 9:
		case 10:
			{
				const int r = gate(10);
				if (r == 1) return;
				if (r == -1) { release(); return; }
			}
			break;

		default:
			release();
			return;
		}

		//  Common body entered from states 0/1 (fallthrough) and 9/10.
		node->_86B4B0(0xB);
		if (List93Count(node) == 0)
		{
			thread->StoreMethodInformation(&Handler_6ADA50, -1, &Handler_6ADFC0,
			                               node, (Scriptbaked*)GlobalScriptsArray[191]);
			const int r = gate(2);
			if (r == 1) return;
			if (r == -1) { release(); return; }
			frameWaitDone();
			return;
		}

		if ((int)params[0x2C / sizeof(uint32_t)] == -1)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_6AB690(thread, nullptr);
			const int r = gate(6);
			if (r == 1) return;
			if (r == -1) { release(); return; }
			thread->GetCurrentStackElement()->m_Current = 7;
			thread->SetSleepTime(1.0f, false);
			return;
		}

		{
			const Vector4f pos1061 = Poll1061Pos();
			if (pos1061.x != localF(3))
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6AC0F0(thread, nullptr);
				const int r3 = gate(3);
				if (r3 == 1) return;
				if (r3 == -1) { release(); return; }
				node->_86B4B0(0xB);
				uint32_t* const elem = List93Elem(node, (int)params[0x2C / sizeof(uint32_t)]);
				float value = elem ? *(const float*)&elem[2] : 0.0f;
				ScriptThread::CurrentScriptNode = node;
				Helper_6AB450(thread, &value);
				const int r4 = gate(4);
				if (r4 == 1) return;
				if (r4 == -1) { release(); return; }
				localF(3) = Poll1061Pos().x;
			}
		}

	commonTail:
		node->_86B4B0(0xB);
		node->_86B4B0(0xB);
		bool disabled = false;
		uint32_t* const activeElem = List93Elem(node, (int)params[0x2C / sizeof(uint32_t)]);
		if (activeElem && activeElem[0] && activeElem[0] >= 0x1000000)
			((Node*)(uintptr_t)activeElem[0])->IsDisabled(&disabled);

		if (!activeElem || *(const float*)&activeElem[4] <= 0.0f || disabled)
		{
			node->_86B4B0(0xB);
			if (activeElem)
				activeElem[3] = 0;
			node->_86B4B0(0xB);
			if (activeElem)
				activeElem[4] = 0;
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = 0xFFFFFFFFu;
			frameWaitDone();
			return;
		}

		node->_86B4B0(0xB);
		node->_86B4B0(0xB);
		*(float*)&activeElem[4] = *(const float*)&activeElem[4] - Scene::RealTimePassed;
		ScriptThread::CurrentScriptNode = node;
		Helper_6AB580(thread, nullptr);
		{
			const int r = gate(5);
			if (r == 1) return;
			if (r == -1) { release(); return; }
		}
		frameWaitDone();
	}

	//  Purpose: paired handler @0x6ADFC0 (thread handler of method
	//  0x224; jump table @0x6AE0A0, states 0..4): state 0 journals 0xB
	//  and, when the watched list is non-empty, installs the
	//  Handler_6ADFC0 -> Handler_6ADA50 pair in phase -1 against
	//  GlobalScriptsArray[191] then gates pop(1); the common path runs
	//  Helper_6AB690 and gates pop(2) into state 3 with
	//  SetSleepTime(-1.0f, false). State 2 enters at the pop(2) gate,
	//  states 3/4 gate pop(4) and otherwise release; all releases are
	//  a plain PopFromCallstack (no stack decrement).
	static void Handler_6ADFC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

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
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			node->_86B4B0(0xB);
			if (List93Count(node) > 0)
			{
				thread->StoreMethodInformation(&Handler_6ADFC0, -1, &Handler_6ADA50,
				                               node, (Scriptbaked*)GlobalScriptsArray[191]);
				const int r = gate(1);
				if (r == 1) return;
				if (r == -1) { thread->PopFromCallstack(); return; }
			}
			break;

		case 1:
			{
				const int r = gate(1);
				if (r == 1) return;
				if (r == -1) { thread->PopFromCallstack(); return; }
			}
			break;

		case 2:
			{
				const int r = gate(2);
				if (r == 1) return;
				if (r == -1) { thread->PopFromCallstack(); return; }
			}
			sleepTail();
			return;

		case 3:
		case 4:
			{
				if (thread->HasCallStackRef())
				{
					const int r = thread->PopFromStackAndSetCurrent(4);
					if (r == 1)
						return;
				}
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_6AB690(thread, nullptr);
		{
			const int r = gate(2);
			if (r == 1) return;
			if (r == -1) { thread->PopFromCallstack(); return; }
		}
		sleepTail();
	}

	//  Purpose: paired state for method 0x13C (@0x6AB860, objdump):
	//  purge pass over the params+0x30 list using thread locals
	//  {index, foundId, cloneSlot}: seed foundId from the active
	//  entry (params+0x2C) when its node is not tagged for unload
	//  (@0x88D490); scan entries, self-cloning each element pointer
	//  (@0x87AD80 on GlobalScriptsArray[188]), deleting the previous
	//  clone slot (@0x87AE10) and storing the element pointer there;
	//  entries whose first word is null or untagged advance, tagged
	//  entries are zeroed and erased via PerformOperation(4). When no
	//  id was found, params+0x2C is reset to -1 (journal 10) and the
	//  thread decreases; otherwise the scan finds foundId's index and
	//  stores it to params+0x2C (journal 10). Decrease tail.
	static void State_6AB860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const elemType = (DataType*)GlobalScriptsArray[188];
		DataType* const listType = (DataType*)GlobalScriptsArray[93];
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		node->_86B4B0(0xB);
		const int active = (int)params[0x2C / sizeof(uint32_t)];
		if (active != -1 && active < List93Count(node))
		{
			node->_86B4B0(0xB);
			uint32_t* const elem = List93Elem(node, active);
			if (elem && elem[0] && elem[0] >= 0x1000000 &&
			    !((Node*)(uintptr_t)elem[0])->GetIsTaggedForUnload())
			{
				node->_86B4B0(0xB);
				local(1) = (int)elem[0];
			}
		}

		local(0) = 0;
		node->_86B4B0(0xB);
		while (local(0) < List93Count(node))
		{
			node->_86B4B0(0xB);
			uint32_t* const elem = List93Elem(node, local(0));
			uint32_t tmp = elem ? (uint32_t)(uintptr_t)elem : 0;
			if (elemType)
				elemType->Clone((const int*)&tmp, (int*)&tmp);
			if (elemType)
				elemType->Delete((char*)&local(2));
			local(2) = (int)tmp;
			uint32_t* const cloneElem = (uint32_t*)(uintptr_t)tmp;
			if (!cloneElem || cloneElem[0] == 0)
			{
				local(0) += 1;
			}
			else if (cloneElem[0] < 0x1000000 || !((Node*)(uintptr_t)cloneElem[0])->GetIsTaggedForUnload())
			{
				local(0) += 1;
			}
			else
			{
				cloneElem[0] = 0;
				node->_86B4B0(0xB);
				uint32_t buf[2] = {(uint32_t)local(0), params[0x30 / sizeof(uint32_t)]};
				if (listType)
					listType->PerformOperation(4, buf);
			}
			node->_86B4B0(0xB);
		}

		if (local(1) == 0)
		{
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = 0xFFFFFFFFu;
			thread->DecreaseStateMessageCount();
			return;
		}

		local(0) = 0;
		node->_86B4B0(0xB);
		if (local(0) < List93Count(node))
		{
			while (true)
			{
				node->_86B4B0(0xB);
				uint32_t* const elem = List93Elem(node, local(0));
				if (elem && elem[0] == (uint32_t)local(1))
					break;
				local(0) += 1;
				node->_86B4B0(0xB);
				if (List93Count(node) <= local(0))
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = (uint32_t)local(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x6ABAA0, objdump):
	//  when *args != 1, trigger script 0x461 on the current node
	//  (@0x86A340, null args); Decrease tail.
	static void State_6ABAA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!args || *(const int*)args != 1)
		{
			if (node)
				node->TriggerGlobalScript(0x461, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x224 (@0x6ABCC0, objdump):
	//  build the 3-word block {args[0], args[1], args[2]} on the stack,
	//  run Helper_6ABAD0(thread, &block) (watched-entity insert);
	//  Decrease tail.
	static void State_6ABCC0(ScriptThread* thread, void* args)
	{
		uint32_t* const a = (uint32_t*)args;
		uint32_t block[3] = {a ? a[0] : 0, a ? a[1] : 0, a ? a[2] : 0};
		Helper_6ABAD0(thread, block);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x224 (@0x6ABD00, objdump):
	//  identical shape to State_6ABCC0 — build {args[0], args[1],
	//  args[2]}, run Helper_6ABAD0(thread, &block); Decrease tail.
	static void State_6ABD00(ScriptThread* thread, void* args)
	{
		uint32_t* const a = (uint32_t*)args;
		uint32_t block[3] = {a ? a[0] : 0, a ? a[1] : 0, a ? a[2] : 0};
		Helper_6ABAD0(thread, block);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x225 (@0x6ABD40, objdump):
	//  watched-entity value update over thread locals
	//  {index, scan, wasInactive}. Finds the entry whose word 0 equals
	//  args[0] (journal 0xB per step); stores args[1] (float bits) to
	//  entry+8. When the value is > 0: if the entry was inactive
	//  (+0xC == 0), deactivates every other active entry (zeroing
	//  +0xC/+0x10), marks params+0x2C = index when it was -1 (setting
	//  local 2 so the thread wakes), activates this entry (+0xC=1,
	//  +0x10=params+0x28), stamps text slot indices from entry+4 and
	//  the params+0x1C TextBox +0xD8 bitfield, then runs
	//  Helper_6AB450 on the new value; if already active, just copies
	//  params+0x28 to +0x10 and runs Helper_6AB450. When the value is
	//  <= 0, erases the entry (PerformOperation 4), journals 10 and
	//  resets params+0x2C to -1. A set callstack ref after
	//  Helper_6AB450 bails to Decrease; local 2 set clears Sleeping
	//  and the frame wait. Decrease tail.
	static void State_6ABD40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[93];
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		uint32_t* const argWords = (uint32_t*)args;

		local(2) = 0;
		local(0) = 0;
		node->_86B4B0(0xB);
		uint32_t* foundElem = nullptr;
		if (local(0) <= List93Count(node) - 1)
		{
			while (true)
			{
				node->_86B4B0(0xB);
				uint32_t* const elem = List93Elem(node, local(0));
				if (elem && elem[0] == argWords[0])
				{
					foundElem = elem;
					break;
				}
				local(0) += 1;
				node->_86B4B0(0xB);
				if (local(0) > List93Count(node) - 1)
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if (!foundElem)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xB);
		foundElem[2] = argWords[1];

		bool bailAfterHelper = false;
		if (*(const float*)&argWords[1] > 0.0f)
		{
			node->_86B4B0(0xB);
			if (foundElem[3] == 0)
			{
				local(1) = 0;
				node->_86B4B0(0xB);
				if (local(1) <= List93Count(node) - 1)
				{
					do
					{
						uint32_t* const other = List93Elem(node, local(1));
						if (other && local(1) != local(0))
						{
							node->_86B4B0(0xB);
							if (other[3] != 0)
							{
								node->_86B4B0(0xB);
								other[3] = 0;
								node->_86B4B0(0xB);
								other[4] = 0;
							}
						}
						local(1) += 1;
						node->_86B4B0(0xB);
					} while (local(1) <= List93Count(node) - 1);
				}
				if ((int)params[0x2C / sizeof(uint32_t)] == -1)
					local(2) = 1;
				node->_86B4B0(10);
				params[0x2C / sizeof(uint32_t)] = (uint32_t)local(0);
				node->_86B4B0(0xB);
				foundElem[3] = 1;
				node->_86B4B0(0xB);
				foundElem[4] = params[0x28 / sizeof(uint32_t)];
				node->_86B4B0(0xB);
				if (Node* const nameBox = ParamNode(node, 0x1C))
					((TextBox*)nameBox)->SetTextSlotIndex((int)foundElem[1]);
				{
					Node* const nameNode = ParamNode(node, 0x1C);
					if (nameNode)
					{
						const uint32_t slotWord = *(const uint32_t*)((const char*)nameNode + 0xD8);
						const int slotIndex = (int)(((int32_t)(slotWord << 5)) >> 21);
						if (Node* const bg = ParamNode(node, 0x20))
							((TextBox*)bg)->SetTextSlotIndex(slotIndex);
					}
				}
				node->_86B4B0(0xB);
				{
					float value = *(const float*)&foundElem[2];
					ScriptThread::CurrentScriptNode = node;
					Helper_6AB450(thread, &value);
				}
				bailAfterHelper = thread->HasCallStackRef();
			}
			else
			{
				node->_86B4B0(0xB);
				foundElem[4] = params[0x28 / sizeof(uint32_t)];
				node->_86B4B0(0xB);
				{
					float value = *(const float*)&foundElem[2];
					ScriptThread::CurrentScriptNode = node;
					Helper_6AB450(thread, &value);
				}
				bailAfterHelper = thread->HasCallStackRef();
			}
			if (bailAfterHelper)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			node->_86B4B0(0xB);
			uint32_t buf[2] = {(uint32_t)local(0), params[0x30 / sizeof(uint32_t)]};
			if (listType)
				listType->PerformOperation(4, buf);
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = 0xFFFFFFFFu;
		}

		if (local(2) != 0)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x6AD940, objdump):
	//  run Helper_6ACB40(thread, &out); when out is 0, journal 0 and
	//  zero params+0x04 and decrease; otherwise install the
	//  Handler_6AB7A0 -> Handler_6AB3E0 pair in phase 0 against
	//  GlobalScriptsArray[191] on the current node; Decrease tail.
	static void State_6AD940(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6ACB40(thread, &out);
		if (out == 0)
		{
			if (node)
			{
				node->_86B4B0(0);
				if (node->m_Parameters)
					node->m_Parameters[0x04 / sizeof(uint32_t)] = 0;
			}
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_6AB7A0, 0, &Handler_6AB3E0,
		                               node, (Scriptbaked*)GlobalScriptsArray[191]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6AD9B0, objdump):
	//  run Helper_6AC0F0(thread, nullptr); when no callstack ref
	//  remains, journal 0xB and, if the active index (params+0x2C) is
	//  valid, run Helper_6AB450 on that entry's +8 float with
	//  CurrentScriptNode restored to the current node; Decrease tail.
	static void State_6AD9B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_6AC0F0(thread, nullptr);
		if (!thread->HasCallStackRef() && node && node->m_Parameters)
		{
			node->_86B4B0(0xB);
			const int active = (int)node->m_Parameters[0x2C / sizeof(uint32_t)];
			if (active != -1 && active < List93Count(node))
			{
				node->_86B4B0(0xB);
				uint32_t* const elem = List93Elem(node, active);
				float value = elem ? *(const float*)&elem[2] : 0.0f;
				ScriptThread::CurrentScriptNode = node;
				Helper_6AB450(thread, &value);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x224 (@0x6AE0C0, objdump):
	//  build {args[0], args[1], args[2]}, run Helper_6ABAD0; when no
	//  callstack ref remains, install the Handler_6ADFC0 ->
	//  Handler_6ADA50 pair in phase -1 against
	//  GlobalScriptsArray[191] on the current node; Decrease tail.
	static void State_6AE0C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const a = (uint32_t*)args;
		uint32_t block[3] = {a ? a[0] : 0, a ? a[1] : 0, a ? a[2] : 0};
		Helper_6ABAD0(thread, block);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6ADFC0, -1, &Handler_6ADA50,
			                               node, (Scriptbaked*)GlobalScriptsArray[191]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4AC (@0x6AE130, objdump):
	//  run Helper_6ABC00(thread, &args[0]copy) (watched-entity erase);
	//  when no callstack ref remains, journal 0xB and, when the
	//  params+0x30 list is empty, install the Handler_6ADA50 ->
	//  Handler_6ADFC0 pair in phase -1 against
	//  GlobalScriptsArray[191]; Decrease tail.
	static void State_6AE130(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int argCopy = args ? *(const int*)args : 0;
		Helper_6ABC00(thread, &argCopy);
		if (!thread->HasCallStackRef() && node && node->m_Parameters)
		{
			node->_86B4B0(0xB);
			if (List93Count(node) == 0)
				thread->StoreMethodInformation(&Handler_6ADA50, -1, &Handler_6ADFC0,
				                               node, (Scriptbaked*)GlobalScriptsArray[191]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6AE1A0, objdump):
	//  when params+0x04 is non-zero, install the Handler_6AB7A0 ->
	//  Handler_6ADFC0 pair in phase 0 against GlobalScriptsArray[191]
	//  on the current node; Decrease tail.
	static void State_6AE1A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x04 / sizeof(uint32_t)] != 0)
			thread->StoreMethodInformation(&Handler_6AB7A0, 0, &Handler_6ADFC0,
			                               node, (Scriptbaked*)GlobalScriptsArray[191]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_health_trigger_watch", "Node", false, true);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1061, nullptr, 0);
		inst->AddMember(0xdc9, nullptr, 0);
		inst->AddMember(0xe52, nullptr, 0);
		inst->AddMember(0x1062, nullptr, 0);
		inst->AddMember(0x1063, nullptr, 0);
		inst->AddMember(0x1064, nullptr, 0);
		inst->AddMember(0x1065, nullptr, 0);
		inst->AddMember(0x1066, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1067, nullptr, 0);
		inst->AddMember(0x1068, nullptr, 0);
		inst->SetField60(&Handler_6AB7A0);
		inst->AddMethod(0x13b, &Handler_6AB7A0, &State_6AD940);
		inst->AddMethod(0x13c, &Handler_6AB7A0, &State_6AB860);
		inst->AddMethod(0x13d, &Handler_6AB7A0, &State_6ABAA0);
		inst->AddMethod(0x161, &Handler_6AB7A0, &State_6AE1A0);
		inst->AddMethod(0x224, &Handler_6AB3E0, &State_6ABCC0);
		inst->AddMethod(0x224, &Handler_6ADA50, &State_6ABD00);
		inst->AddMethod(0x224, &Handler_6ADFC0, &State_6AE0C0);
		inst->AddMethod(0x225, &Handler_6ADA50, &State_6ABD40);
		inst->AddMethod(0x461, &Handler_6AB7A0, &State_6AD9B0);
		inst->AddMethod(0x4ac, &Handler_6ADA50, &State_6AE130);
		inst->AddLocal(&Handler_6AB7A0, tINTEGER);
		inst->AddLocal(&Handler_6AB7A0, tEntity);
		inst->AddLocal(&Handler_6AB7A0, (DataType*)GlobalScriptsArray[188]);
		inst->AddLocal(&Handler_6AB3E0, nullptr);
		inst->AddLocal(&Handler_6ADFC0, nullptr);
		inst->AddLocal(&Handler_6ADA50, tINTEGER);
		inst->AddLocal(&Handler_6ADA50, tINTEGER);
		inst->AddLocal(&Handler_6ADA50, tTRUTH);
		inst->AddLocal(&Handler_6ADA50, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_health_trigger_watch::Create();
