//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6E4EF0, Handler_6DF1F0 @0x6DF1F0 (field_60), Handler_6DF260
//    @0x6DF260, State_6DF2D0 @0x6DF2D0, State_6DFEF0 @0x6DFEF0,
//    State_6E0D50 @0x6E0D50, State_6E4EA0 @0x6E4EA0, plus unregistered
//    helpers Helper_6DF9B0, Helper_6DFBD0, Helper_6E0230, Helper_6E1880
//    and the shared Helper_62C0F0 border layout.
//
//  HUD pause statistics screen: resolves the Statistics_BG_TB banner,
//  its nine BG pieces and the TB/BG pairs for GlobalScore, NextAward,
//  Award/Health/Stamina/Weapon sprites and text boxes, lays them out
//  against the Cache geometry, then State_6E0D50 refreshes the score
//  text (Cache+0x2B0 ints through the "%i" formatter @0x485E20) and
//  fades every piece in/out through the Cache+0x254 sender
//  (@0x869E60, scripts -5/-4). The build pair installs against
//  GlobalScriptsArray[10] (@0xA3B7CC). Null guards are port-side
//  (native dereferences directly).
class HUD_Pause_Statistics : public Scriptbaked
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
	//  node's params+0x60 node script (native this for every -5/-4
	//  fade send in this file; HUD_objective Send254_60 precedent).
	static void Send254_60(const uint32_t targetWord, const int scriptId, const float value)
	{
		Node* const sender = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60);
		if (!sender || !sender->m_ScriptEntity || !sender->m_ScriptEntity->Script)
			return;
		uint32_t buf[2] = {targetWord, 0};
		*(float*)&buf[1] = value;
		sender->m_ScriptEntity->Script->_48A7E0(sender, scriptId, buf);
	}

	//  Purpose: "%i" formatter (@0x485E20, tINTEGER @A3CEB8): format
	//  one int into a heap-owned string copy (database_mission_
	//  objective FormatInt_485E20 precedent); freed with
	//  ReleaseFormatted below (@0x4014B0 / @0x4778D0 models).
	static uint32_t FormatInt_485E20(int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: " %i/%i" formatter (@0x485E20 with two int args):
	//  heap-owned " cur/max" copy (State_6E0D50 precedent shape).
	static uint32_t FormatPair_485E20(int first, int second)
	{
		char tmp[64] = {};
		std::snprintf(tmp, sizeof(tmp), " %i/%i", first, second);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release a FormatInt/FormatPair owned string
	//  (@0x4014B0 / @0x4778D0 both modelled as delete[]; native uses
	//  4778D0 after the first sends and 4014B0 after the rest).
	static void ReleaseFormatted(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: Cache+0x57C list float at byte offset scale*K
	//  (@0x4938F0 on GlobalScriptsArray[65]: base = [[list+4]+4],
	//  word = *(base + scale*K), returned as float bits; K is the
	//  native imul/index constant 8, 9, 0x12, 0x13 or 0x48).
	static float List57CFloatAt(const int byteScaleK)
	{
		const uint32_t listWord = ParamWord(CacheScriptNode, 0x57C);
		DataType* const type65 = (DataType*)GlobalScriptsArray[65];
		if (!listWord || listWord < 0x1000000 || !type65)
			return 0.0f;
		const int scale = *(const int*)((const char*)type65 + 0x24);
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid || mid < 0x1000000)
			return 0.0f;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0.0f;
		const uint32_t word = *(const uint32_t*)(uintptr_t)(base + scale * byteScaleK);
		return *(const float*)&word;
	}

	//  Purpose: park epilogue shared by Handler_6DF1F0/Handler_6DF260
	//  (native blocks @0x6DF220/@0x6DF290): state 1, Sleeping set /
	//  SleepRealTime cleared, scene time read (the bit-25 test after
	//  the flag update is dead), sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: opacity sweep @0x6DF9B0 (called by State_6E0D50):
	//  CallPropertySetter(0x28, 1.0f) on params+0x08..+0x4C (18
	//  words, step 4) in order.
	static void Helper_6DF9B0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		const float one = 1.0f;
		for (int off = 0x08; off <= 0x4C; off += 4)
		{
			if (Node* const target = ParamNode(node, off))
				target->CallPropertySetter(0x28, &one);
		}
	}

	//  Purpose: BG disable sweep @0x6DFBD0 (called by State_6DFEF0
	//  and Helper_6E1880): Helper_62E140 under CommonScriptNode on
	//  params+0x54..+0x74 (nine words, step 4), bailing on a saved
	//  callstack ref after each word but the last.
	static void Helper_6DFBD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		for (int off = 0x54; off <= 0x74; off += 4)
		{
			int target = (int)node->m_Parameters[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (off != 0x74 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: next-award refresh @0x6E0230 (called by
	//  State_6E0D50): allocate a temp element via
	//  GlobalScriptsArray[72] ReturnNew (@0x87AE70). Read the
	//  Cache+0x2B0 node's params+0x28 list and params+0x2C index
	//  (journal 2 on that node); when index >= count (byte size /
	//  GlobalScriptsArray[368] scale), disable params+0x10/+0x14/
	//  +0x18/+0x1C under Common, journal 0x1C and zero params+0x78,
	//  then delete the temp (@0x87AE10) and return. Otherwise journal
	//  0x1C, set params+0x78 = 1, journal 2 on the list node, clone
	//  the indexed element into the temp slot (self-Clone @0x87AD80
	//  on GlobalScriptsArray[72], Delete previous, store pointer);
	//  format its word 0 with "%i" (@0x485E20) and TriggerScript
	//  (0x46,0xD1,{0,formatted}) on params+0x10 then params+0x14
	//  (freeing via @0x4778D0, bailing on a saved ref). By element
	//  word 1 (0..5): format 5 or 10 twice (freeing via @0x4014B0,
	//  alternating which TriggerScript recipient order native uses
	//  per mode as decoded) and read the Cache+0x57C list float at
	//  scale*8 (modes 0/1), scale*9 (2/3) or scale*0x4C (4/5) after
	//  journaling 0x13F on the Cache node; trigger script 0xD0 with
	//  that float on params+0x18. Finally size params+0x10 to its
	//  actual box height, copy its height onto params+0x14, place
	//  params+0x18 at {box10.x+pos10.x, pos10.y, pos18.z}, place
	//  params+0x1C at params+0x18 pos + {2,0}; the temp element is
	//  deleted on every path.
	static void Helper_6E0230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const elemType72 = (DataType*)GlobalScriptsArray[72];
		DataType* const listType368 = (DataType*)GlobalScriptsArray[368];
		uint32_t elemSlot = 0;
		if (elemType72)
			elemType72->ReturnNew(&elemSlot);

		Node* const cache2B0 = ParamNode(CacheScriptNode, 0x2B0);
		const int index = (int)ParamWord(cache2B0, 0x2C);
		const uint32_t listWord28 = ParamWord(cache2B0, 0x28);
		if (cache2B0)
			cache2B0->_86B4B0(2);

		int count = 0;
		const int scale368 = listType368 ? *(const int*)((const char*)listType368 + 0x24) : 0;
		if (listWord28 && listWord28 >= 0x1000000 && scale368 != 0)
			count = *(const int*)(uintptr_t)(listWord28 + 8) / scale368;

		auto finish = [&]()
		{
			if (elemType72)
				elemType72->Delete((char*)&elemSlot);
		};

		if (count <= index)
		{
			static const int offs[] = {0x10, 0x14, 0x18, 0x1C};
			for (int i = 0; i < 4; ++i)
			{
				int target = (int)params[offs[i] / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &target);
				if (thread->HasCallStackRef())
				{
					finish();
					return;
				}
			}
			node->_86B4B0(0x1C);
			params[0x78 / sizeof(uint32_t)] = 0;
			finish();
			return;
		}

		node->_86B4B0(0x1C);
		params[0x78 / sizeof(uint32_t)] = 1;
		Node* const listNode28 = (listWord28 && listWord28 >= 0x1000000)
			? (Node*)(uintptr_t)listWord28 : nullptr;
		if (listNode28)
			listNode28->_86B4B0(2);

		uint32_t elemWord = 0;
		if (listWord28 && listWord28 >= 0x1000000 && scale368 != 0)
		{
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord28 + 4);
			const uint32_t base = mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
			if (base && base >= 0x1000000)
				elemWord = *(const uint32_t*)(uintptr_t)(base + 4 * index * scale368);
		}
		uint32_t tmpWord = elemWord;
		if (elemType72)
			elemType72->Clone((const int*)&tmpWord, (int*)&tmpWord);
		if (elemType72)
			elemType72->Delete((char*)&elemSlot);
		elemSlot = tmpWord;
		uint32_t* const elem = (uint32_t*)(uintptr_t)elemSlot;

		auto triggerFormatted = [&](Node* target, const int value, const bool release4778) -> bool
		{
			//  Returns true when the thread gained a callstack ref.
			if (!target)
				return thread->HasCallStackRef();
			const uint32_t formatted = FormatInt_485E20(value);
			uint32_t buf[2] = {0, formatted};
			target->TriggerScript(0x46, 0xD1, (const uint8_t*)buf);
			ReleaseFormatted(formatted);
			(void)release4778;
			return thread->HasCallStackRef();
		};

		if (triggerFormatted(ParamNode(node, 0x10), elem ? (int)elem[0] : 0, true))
		{
			finish();
			return;
		}
		if (triggerFormatted(ParamNode(node, 0x14), elem ? (int)elem[0] : 0, true))
		{
			finish();
			return;
		}

		const int mode = elem ? (int)elem[1] : -1;
		int listK = -1;
		int fixedValue = 0;
		bool haveFixed = true;
		switch (mode)
		{
		case 0: listK = 8; fixedValue = 5; break;
		case 1: listK = 8; fixedValue = 10; break;
		case 2: listK = 9; fixedValue = 5; break;
		case 3: listK = 9; fixedValue = 10; break;
		case 4: listK = 0x4C; fixedValue = 5; break;
		case 5: listK = 0x4C; fixedValue = 10; break;
		default: haveFixed = false; break;
		}
		if (haveFixed)
		{
			//  Native mode 0 frees the first string via @0x4778D0 and
			//  the second via @0x4014B0; modes 1..5 free both via
			//  @0x4014B0 — both are ReleaseFormatted in the port.
			if (triggerFormatted(ParamNode(node, 0x10), fixedValue, mode != 0))
			{
				finish();
				return;
			}
			if (triggerFormatted(ParamNode(node, 0x14), fixedValue, false))
			{
				finish();
				return;
			}
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x13F);
			float listFloat = List57CFloatAt(listK);
			if (Node* const award = ParamNode(node, 0x18))
				award->TriggerGlobalScript(0xD0, &listFloat);
			if (thread->HasCallStackRef())
			{
				finish();
				return;
			}
		}

		if (Node* const tb10 = ParamNode(node, 0x10))
		{
			Vector4f size10;
			((Sprite*)tb10)->GetSpriteSize(size10);
			Vector4f box10;
			((TextBox*)tb10)->GetActualBoxSize(box10);
			((Sprite*)tb10)->SetSpriteSize(Vector4f(size10.x, box10.y, size10.z, 0.0f));
		}
		if (Node* const tb14 = ParamNode(node, 0x14))
		{
			Vector4f size14;
			((Sprite*)tb14)->GetSpriteSize(size14);
			Vector4f size10b;
			if (Node* const tb10 = ParamNode(node, 0x10))
				((Sprite*)tb10)->GetSpriteSize(size10b);
			((Sprite*)tb14)->SetSpriteSize(Vector4f(size14.x, size10b.y, size14.z, 0.0f));
		}
		{
			Vector4f pos18(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f pos10(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f box10(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const n18 = ParamNode(node, 0x18))
				n18->GetPos(pos18);
			if (Node* const n10 = ParamNode(node, 0x10))
			{
				n10->GetPos(pos10);
				((TextBox*)n10)->GetActualBoxSize(box10);
			}
			if (Node* const n18 = ParamNode(node, 0x18))
				n18->SetPos(Vector4f(box10.x + pos10.x, pos10.y, pos18.z, 0.0f));
		}
		{
			Vector4f pos1c(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f pos18(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const n1c = ParamNode(node, 0x1C))
				n1c->GetPos(pos1c);
			if (Node* const n18 = ParamNode(node, 0x18))
				n18->GetPos(pos18);
			if (Node* const n1c = ParamNode(node, 0x1C))
				n1c->SetPos(Vector4f(pos18.x + 2.0f, pos18.y, pos18.z, 0.0f));
		}
		{
			static const int offs[] = {0x10, 0x14, 0x18, 0x1C};
			for (int i = 0; i < 4; ++i)
			{
				int target = (int)params[offs[i] / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &target);
			}
			node->_86B4B0(0x1C);
		}
		finish();
	}

	//  Purpose: statistics build helper @0x6E1880 (called by
	//  State_6E4EA0 with an out-int slot): resolve Statistics_BG_TB
	//  (params+0x50, journal 0x12), its nine BG pieces (+0x54..+0x74,
	//  journals 0x13..0x1B) and the fourteen sprite/TB/BG nodes
	//  (+0x08..+0x4C, journals 0..0x11), bailing on a saved ref after
	//  each; size/centre the BG_TB banner from Cache geometry
	//  ({Cache80-Cache94*2-30, Cache84*0.2} at
	//  {Cache80*0.5-size.x*0.5, Cache84*0.7}), disable it and the BG
	//  pieces; then style each TB/BG pair in order (GlobalScore,
	//  NextAward, AwardSprite, HealthSprite/HealthTB, StaminaSprite/
	//  StaminaTB, WeaponSprite/WeaponTB): TriggerScript (0x48,0xD3)
	//  with the Cache params+0x2D4 word, text-slot indices from the
	//  Cache+0x390 property 0x42/0x43 polls (or the fg box's +0xD8
	//  bitfield for BG boxes), text scale {0.8,0.8,0.8} and colour
	//  {1,1,0.9} on fg boxes (black on BG boxes, scale copied fg->bg),
	//  sprite sizing from the anchored neighbours ({32,32} sprites,
	//  width-40 TBs, BG copies of fg sizes), positions chained from
	//  the previous pair (+20/+5, +box height, +2/+2 offsets), and
	//  Helper_62E140 disables; Cache+0x57C list floats (scale*8 /
	//  scale*0x48 / scale*0x12 / scale*0x13 after journaling 0x13F on
	//  the Cache node) are triggered as script 0xD0 on the sprite
	//  nodes. Ends with *out = 1 when no callstack ref remains.
	static void Helper_6E1880(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		struct ResolveStep { const char* name; int offset; int journal; };
		static const ResolveStep steps[] = {
			{"Statistics_BG_TB", 0x50, 0x12}, {"Statistics_BG", 0x54, 0x13},
			{"Statistics_BG_Top_Right", 0x58, 0x14}, {"Statistics_BG_Top_Left", 0x5C, 0x15},
			{"Statistics_BG_Bottom_Right", 0x60, 0x16}, {"Statistics_BG_Bottom_Left", 0x64, 0x17},
			{"Statistics_BG_Top", 0x68, 0x18}, {"Statistics_BG_Bottom", 0x6C, 0x19},
			{"Statistics_BG_Right", 0x70, 0x1A}, {"Statistics_BG_Left", 0x74, 0x1B},
			{"GlobalScoreTB", 0x08, 0}, {"GlobalScoreTB_BG", 0x0C, 1},
			{"NextAwardTB", 0x10, 2}, {"NextAwardTB_BG", 0x14, 3},
			{"AwardSprite", 0x18, 4}, {"AwardSprite_BG", 0x1C, 5},
			{"HealthSprite", 0x20, 6}, {"HealthSprite_BG", 0x24, 7},
			{"HealthTB", 0x28, 8}, {"HealthTB_BG", 0x2C, 9},
			{"StaminaSprite", 0x30, 10}, {"StaminaSprite_BG", 0x34, 0xB},
			{"StaminaTB", 0x38, 0xC}, {"StaminaTB_BG", 0x3C, 0xD},
			{"WeaponSprite", 0x40, 0xE}, {"WeaponSprite_BG", 0x44, 0xF},
			{"WeaponTB", 0x48, 0x10}, {"WeaponTB_BG", 0x4C, 0x11},
		};
		for (int i = 0; i < 28; ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)steps[i].name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(steps[i].journal);
			params[steps[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		auto bail = [&]() -> bool { return thread->HasCallStackRef(); };
		auto disable140 = [&](int offset)
		{
			int target = (int)params[offset / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		};
		auto triggerD3 = [&](Node* target)
		{
			if (!target)
				return;
			int cacheWord = (int)ParamWord(CacheScriptNode, 0x2D4);
			target->TriggerScript(0x48, 0xD3, (const uint8_t*)&cacheWord);
		};
		auto slotFromD8 = [&](Node* fgNode) -> int
		{
			if (!fgNode)
				return 0;
			const uint32_t w = *(const uint32_t*)((const char*)fgNode + 0xD8);
			return (int)(((int32_t)(w << 5)) >> 21);
		};
		auto styleFg = [&](Node* tb)
		{
			if (!tb)
				return;
			const float scale[4] = {0.8f, 0.8f, 0.8f, 0.0f};
			((TextBox*)tb)->SetTextScale(scale);
			((TextBox*)tb)->SetTextColor(ColorRGB(1.0f, 1.0f, 0.9f, 0.0f));
		};
		auto styleBgFromFg = [&](Node* fg, Node* bg)
		{
			if (!fg || !bg)
				return;
			Vector4f fgScale;
			((TextBox*)fg)->GetTextScale(fgScale);
			((TextBox*)bg)->SetTextScale((const float*)&fgScale);
			((TextBox*)bg)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
		};
		auto posOf = [&](int offset) -> Vector4f
		{
			Vector4f p(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const n = ParamNode(node, offset))
				n->GetPos(p);
			return p;
		};
		auto sizeOf = [&](int offset) -> Vector4f
		{
			Vector4f s(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const n = ParamNode(node, offset))
				((Sprite*)n)->GetSpriteSize(s);
			return s;
		};
		auto setPos = [&](int offset, const Vector4f& p)
		{
			if (Node* const n = ParamNode(node, offset))
				n->SetPos(p);
		};
		auto setSize = [&](int offset, const Vector4f& s)
		{
			if (Node* const n = ParamNode(node, offset))
				((Sprite*)n)->SetSpriteSize(s);
		};
		auto triggerD0From57C = [&](int targetOffset, int byteK)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x13F);
			float v = List57CFloatAt(byteK);
			if (Node* const target = ParamNode(node, targetOffset))
				target->TriggerGlobalScript(0xD0, &v);
		};

		//  Statistics_BG_TB banner.
		{
			const float cache80 = ParamFloat(CacheScriptNode, 0x80);
			const float cache84 = ParamFloat(CacheScriptNode, 0x84);
			const float cache94 = ParamFloat(CacheScriptNode, 0x94);
			setSize(0x50, Vector4f((cache80 - cache94 * 2.0f) - 30.0f, cache84 * 0.2f, 0.0f, 0.0f));
			const Vector4f s50 = sizeOf(0x50);
			setPos(0x50, Vector4f(cache80 * 0.5f - s50.x * 0.5f, cache84 * 0.7f, 0.0f, 0.0f));
		}
		disable140(0x50);
		if (bail()) return;
		ScriptThread::CurrentScriptNode = node;
		Helper_6DFBD0(thread, nullptr);
		if (bail()) return;

		//  GlobalScoreTB (+0x08) / _BG (+0x0C).
		{
			Node* const tb = ParamNode(node, 0x08);
			triggerD3(tb);
			if (bail()) return;
			int slot = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x390), 0x42, &slot);
			if (tb)
				((TextBox*)tb)->SetTextSlotIndex(slot);
			styleFg(tb);
			const Vector4f p50 = posOf(0x50);
			setPos(0x08, Vector4f(p50.x + 20.0f, p50.y + 5.0f, p50.z, 0.0f));
			const Vector4f sTb = sizeOf(0x08);
			const Vector4f s50 = sizeOf(0x50);
			setSize(0x08, Vector4f(s50.x - 40.0f, sTb.y, sTb.z, 0.0f));
			disable140(0x08);
			if (bail()) return;
			Node* const bg = ParamNode(node, 0x0C);
			triggerD3(bg);
			if (bail()) return;
			if (bg)
				((TextBox*)bg)->SetTextSlotIndex(slotFromD8(tb));
			styleBgFromFg(tb, bg);
			const Vector4f pTb = posOf(0x08);
			setPos(0x0C, Vector4f(pTb.x + 2.0f, pTb.y + 2.0f, pTb.z, 0.0f));
			const Vector4f sTb2 = sizeOf(0x08);
			setSize(0x0C, Vector4f(sTb2.x, s50.y, s50.z, 0.0f));
			disable140(0x0C);
			if (bail()) return;
		}

		//  NextAwardTB (+0x10) / _BG (+0x14).
		{
			Node* const tb = ParamNode(node, 0x10);
			triggerD3(tb);
			if (bail()) return;
			int slot = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x390), 0x43, &slot);
			if (tb)
				((TextBox*)tb)->SetTextSlotIndex(slot);
			styleFg(tb);
			const Vector4f p8 = posOf(0x08);
			Vector4f box8(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const n8 = ParamNode(node, 0x08))
				((TextBox*)n8)->GetActualBoxSize(box8);
			setPos(0x10, Vector4f(p8.x, p8.y + box8.y, p8.z, 0.0f));
			const Vector4f sTb = sizeOf(0x10);
			const Vector4f s8 = sizeOf(0x08);
			setSize(0x10, Vector4f(s8.x - 40.0f, sTb.y, sTb.z, 0.0f));
			disable140(0x10);
			if (bail()) return;
			Node* const bg = ParamNode(node, 0x14);
			triggerD3(bg);
			if (bail()) return;
			if (bg)
				((TextBox*)bg)->SetTextSlotIndex(slotFromD8(tb));
			styleBgFromFg(tb, bg);
			const Vector4f pTb = posOf(0x10);
			setPos(0x14, Vector4f(pTb.x + 2.0f, pTb.y + 2.0f, pTb.z, 0.0f));
			const Vector4f sTb2 = sizeOf(0x10);
			setSize(0x14, Vector4f(sTb2.x, s8.y, s8.z, 0.0f));
			disable140(0x14);
			if (bail()) return;
		}

		//  AwardSprite (+0x18) / _BG (+0x1C), then HealthSprite (+0x20)
		//  seeded from the Cache+0x57C list at scale*8.
		{
			setSize(0x18, Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
			const Vector4f p18 = posOf(0x18);
			const Vector4f p10 = posOf(0x10);
			setPos(0x18, Vector4f(p18.x, p10.y - 10.0f, p18.z, 0.0f));
			disable140(0x18);
			if (bail()) return;
			const Vector4f s18 = sizeOf(0x18);
			setSize(0x1C, s18);
			const Vector4f p18b = posOf(0x18);
			setPos(0x1C, Vector4f(p18b.x, p18b.y + 2.0f, p18b.z, 0.0f));
			disable140(0x1C);
			if (bail()) return;

			triggerD0From57C(0x20, 8);
			if (bail()) return;
			setSize(0x20, s18);
			const Vector4f p20 = posOf(0x20);
			const Vector4f p8 = posOf(0x08);
			setPos(0x20, Vector4f(p8.x - 1.0f, p20.y, p20.z, 0.0f));
		}

		//  HealthSprite_BG (+0x24) under the HealthSprite.
		{
			const Vector4f s20 = sizeOf(0x20);
			setSize(0x24, s20);
			const Vector4f p20 = posOf(0x20);
			setPos(0x24, Vector4f(p20.x + 2.0f, p20.y + 2.0f, p20.z, 0.0f));
			disable140(0x20);
			if (bail()) return;
			disable140(0x24);
			if (bail()) return;
		}

		//  HealthTB (+0x28) / _BG (+0x2C).
		{
			Node* const tb = ParamNode(node, 0x28);
			styleFg(tb);
			const Vector4f p20 = posOf(0x20);
			const Vector4f s20 = sizeOf(0x20);
			setPos(0x28, Vector4f(p20.x + s20.x + 5.0f, p20.y + 10.0f, p20.z, 0.0f));
			const Vector4f sTb = sizeOf(0x28);
			setSize(0x28, Vector4f(sTb.x * 0.25f, sTb.y, sTb.z, 0.0f));
			const Vector4f sTb2 = sizeOf(0x28);
			const Vector4f s50 = sizeOf(0x50);
			setSize(0x28, Vector4f(sTb2.x, s50.y, s50.z, 0.0f));
			disable140(0x28);
			if (bail()) return;
			Node* const bg = ParamNode(node, 0x2C);
			styleBgFromFg(tb, bg);
			const Vector4f pTb = posOf(0x28);
			setPos(0x2C, Vector4f(pTb.x + 2.0f, pTb.y + 2.0f, pTb.z, 0.0f));
			const Vector4f sTb3 = sizeOf(0x28);
			setSize(0x2C, sTb3);
			disable140(0x2C);
			if (bail()) return;
		}

		//  StaminaSprite (+0x30) / _BG (+0x34).
		{
			triggerD0From57C(0x30, 0x48);
			if (bail()) return;
			const Vector4f s20 = sizeOf(0x20);
			setSize(0x30, s20);
			const Vector4f p30 = posOf(0x30);
			const Vector4f p28 = posOf(0x28);
			const Vector4f s28 = sizeOf(0x28);
			setPos(0x30, Vector4f(s28.x + p28.x + 8.0f, p28.y, p30.z, 0.0f));
			const Vector4f p30b = posOf(0x30);
			setPos(0x30, Vector4f(p30b.x, p28.y, p30b.z, 0.0f));
			triggerD0From57C(0x34, 0x12);
			if (bail()) return;
			const Vector4f s30 = sizeOf(0x30);
			setSize(0x34, s30);
			const Vector4f p20 = posOf(0x20);
			setPos(0x34, Vector4f(p20.x + 2.0f, p28.y + 2.0f, p20.z, 0.0f));
			disable140(0x30);
			if (bail()) return;
			disable140(0x34);
			if (bail()) return;
		}

		//  StaminaTB (+0x38) / _BG (+0x3C).
		{
			Node* const tb = ParamNode(node, 0x38);
			styleFg(tb);
			const Vector4f p30 = posOf(0x30);
			const Vector4f s30 = sizeOf(0x30);
			setPos(0x38, Vector4f(p30.x + s30.x + 5.0f, p30.y + 10.0f, p30.z, 0.0f));
			const Vector4f sTb = sizeOf(0x38);
			setSize(0x38, Vector4f(sTb.x, s30.y, s30.z, 0.0f));
			disable140(0x38);
			if (bail()) return;
			Node* const bg = ParamNode(node, 0x3C);
			styleBgFromFg(tb, bg);
			const Vector4f pTb = posOf(0x38);
			setPos(0x3C, Vector4f(pTb.x + 2.0f, pTb.y + 2.0f, pTb.z, 0.0f));
			const Vector4f sTb2 = sizeOf(0x38);
			setSize(0x3C, sTb2);
			disable140(0x3C);
			if (bail()) return;
		}

		//  WeaponSprite (+0x40) / _BG (+0x44).
		{
			triggerD0From57C(0x40, 0x13);
			if (bail()) return;
			const Vector4f s20 = sizeOf(0x20);
			setSize(0x40, s20);
			const Vector4f p40 = posOf(0x40);
			const Vector4f p38 = posOf(0x38);
			const Vector4f s38 = sizeOf(0x38);
			setPos(0x40, Vector4f(s38.x + p38.x + 8.0f, p38.y, p40.z, 0.0f));
			const Vector4f p40b = posOf(0x40);
			setPos(0x40, Vector4f(p40b.x, p38.y, p40b.z, 0.0f));
			triggerD0From57C(0x44, 0x13);
			if (bail()) return;
			const Vector4f s40 = sizeOf(0x40);
			setSize(0x44, s40);
			const Vector4f p40c = posOf(0x40);
			setPos(0x44, Vector4f(p40c.x + 2.0f, p40c.y + 2.0f, p40c.z, 0.0f));
			disable140(0x40);
			if (bail()) return;
			disable140(0x44);
			if (bail()) return;
		}

		//  WeaponTB (+0x48) / _BG (+0x4C).
		{
			Node* const tb = ParamNode(node, 0x48);
			styleFg(tb);
			const Vector4f p40 = posOf(0x40);
			const Vector4f s40 = sizeOf(0x40);
			setPos(0x48, Vector4f(p40.x + s40.x + 5.0f, p40.y + 10.0f, p40.z, 0.0f));
			const Vector4f sTb = sizeOf(0x48);
			setSize(0x48, Vector4f(sTb.x, s40.y, s40.z, 0.0f));
			disable140(0x48);
			if (bail()) return;
			Node* const bg = ParamNode(node, 0x4C);
			styleBgFromFg(tb, bg);
			const Vector4f pTb = posOf(0x48);
			setPos(0x4C, Vector4f(pTb.x + 2.0f, pTb.y + 2.0f, pTb.z, 0.0f));
			const Vector4f sTb2 = sizeOf(0x48);
			setSize(0x4C, sTb2);
			disable140(0x4C);
			if (bail()) return;
		}

		if (!thread->HasCallStackRef() && out)
			*out = 1;
	}

	//  Purpose: park handler @0x6DF1F0 (field_60; thread handler of
	//  method 0x13A): state 0 parks; states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref exists
	//  (-1 releases, 1 returns); any other state releases.
	static void Handler_6DF1F0(ScriptThread* thread)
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

	//  Purpose: park handler @0x6DF260 (thread handler of methods
	//  0x1EE/0x3D4/0x3D7): identical shape to Handler_6DF1F0
	//  (@0x6DF290 park block; states 1/2 gate pop(2), default releases).
	static void Handler_6DF260(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x3D4 (@0x6DF2D0, objdump):
	//  fade-out chain: send script -5 with 0.3f through the
	//  Cache+0x254 sender for params+0x08 and +0x0C (gated on no
	//  saved callstack ref); when params+0x78 is set, continue over
	//  params+0x10..+0x1C; then over params+0x20..+0x4C and
	//  +0x54..+0x74, each gated; Decrease tail.
	static void State_6DF2D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto send = [&](int offset) { Send254_60(params[offset / sizeof(uint32_t)], -5, 0.3f); };

		send(0x08);
		if (!thread->HasCallStackRef())
		{
			send(0x0C);
			if (!thread->HasCallStackRef())
			{
				if (params[0x78 / sizeof(uint32_t)] != 0)
				{
					for (int off = 0x10; off <= 0x1C && !thread->HasCallStackRef(); off += 4)
						send(off);
				}
				if (!thread->HasCallStackRef())
				{
					for (int off = 0x20; off <= 0x4C && !thread->HasCallStackRef(); off += 4)
						send(off);
					for (int off = 0x54; off <= 0x74 && !thread->HasCallStackRef(); off += 4)
						send(off);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1EE (@0x6DFEF0, objdump):
	//  Helper_62E140 under CommonScriptNode on params+0x08..+0x4C
	//  (step 4, gated on no saved callstack ref between words),
	//  restore CurrentScriptNode and run Helper_6DFBD0 (BG sweep);
	//  Decrease tail.
	static void State_6DFEF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		for (int off = 0x08; off <= 0x4C; off += 4)
		{
			int target = (int)params[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				break;
		}
		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_6DFBD0(thread, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3D7 (@0x6E0D50, objdump):
	//  refresh/show the statistics screen. Format the Cache+0x2B0
	//  params+0x24 int with "%i" and TriggerScript (0x46,0xD1,
	//  {0,formatted}) on params+0x08 (freed via @0x4778D0); size
	//  params+0x08 to its actual box height; repeat the trigger on
	//  params+0x0C and copy the +0x08 height onto it; run
	//  Helper_6E0230 (next-award block). Then set the three score
	//  text boxes from Cache+0x2B0 pairs with " %i/%i"
	//  (params+0x1C4/+0x1B4 -> +0x28, +0x1C8/+0x1B8 -> +0x38,
	//  +0x1CC/+0x1BC -> +0x48), copying each text onto its BG box
	//  (+0x2C/+0x3C/+0x4C via GetText). Run Helper_62C0F0 over the
	//  BG pieces {+0x54,+0x58,+0x5C,+0x60,+0x64,+0x68,+0x6C,+0x74,
	//  +0x70,+0x50}, then Helper_6DF9B0 (opacity 1.0 sweep), and
	//  finally send script -4 with 0.4f through the Cache+0x254
	//  sender for params+0x08/+0x0C, (+0x10..+0x1C when params+0x78
	//  is set), +0x20..+0x4C and +0x54..+0x74, each gated on no
	//  saved callstack ref; Decrease tail.
	static void State_6E0D50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const cache2B0 = ParamNode(CacheScriptNode, 0x2B0);

		auto triggerInt = [&](Node* target, int value) -> bool
		{
			if (!target)
				return thread->HasCallStackRef();
			const uint32_t formatted = FormatInt_485E20(value);
			uint32_t buf[2] = {0, formatted};
			target->TriggerScript(0x46, 0xD1, (const uint8_t*)buf);
			ReleaseFormatted(formatted);
			return thread->HasCallStackRef();
		};

		if (triggerInt(ParamNode(node, 0x08), (int)ParamWord(cache2B0, 0x24)))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const tb8 = ParamNode(node, 0x08))
		{
			Vector4f size8;
			((Sprite*)tb8)->GetSpriteSize(size8);
			Vector4f box8;
			((TextBox*)tb8)->GetActualBoxSize(box8);
			((Sprite*)tb8)->SetSpriteSize(Vector4f(size8.x, box8.y, size8.z, 0.0f));
		}
		if (triggerInt(ParamNode(node, 0x0C), (int)ParamWord(cache2B0, 0x24)))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const bgC = ParamNode(node, 0x0C))
		{
			Vector4f sizeC;
			((Sprite*)bgC)->GetSpriteSize(sizeC);
			Vector4f size8;
			if (Node* const tb8 = ParamNode(node, 0x08))
				((Sprite*)tb8)->GetSpriteSize(size8);
			((Sprite*)bgC)->SetSpriteSize(Vector4f(sizeC.x, size8.y, sizeC.z, 0.0f));
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_6E0230(thread, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		struct ScorePair { int tb; int bg; int cur; int max; };
		static const ScorePair pairs[] = {
			{0x28, 0x2C, 0x1C4, 0x1B4}, {0x38, 0x3C, 0x1C8, 0x1B8}, {0x48, 0x4C, 0x1CC, 0x1BC},
		};
		for (int i = 0; i < 3; ++i)
		{
			if (Node* const tb = ParamNode(node, pairs[i].tb))
			{
				const uint32_t formatted = FormatPair_485E20(
					(int)ParamWord(cache2B0, pairs[i].cur), (int)ParamWord(cache2B0, pairs[i].max));
				((TextBox*)tb)->SetText((const char*)(uintptr_t)formatted);
				ReleaseFormatted(formatted);
				if (Node* const bg = ParamNode(node, pairs[i].bg))
					((TextBox*)bg)->SetText(((TextBox*)tb)->GetText());
			}
		}

		{
			uint32_t corners[10] = {
				params[0x54 / sizeof(uint32_t)], params[0x58 / sizeof(uint32_t)],
				params[0x5C / sizeof(uint32_t)], params[0x60 / sizeof(uint32_t)],
				params[0x64 / sizeof(uint32_t)], params[0x68 / sizeof(uint32_t)],
				params[0x6C / sizeof(uint32_t)], params[0x74 / sizeof(uint32_t)],
				params[0x70 / sizeof(uint32_t)], params[0x50 / sizeof(uint32_t)],
			};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62C0F0(thread, corners);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6DF9B0(thread, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto send4 = [&](int offset) { Send254_60(params[offset / sizeof(uint32_t)], -4, 0.4f); };
		send4(0x08);
		if (!thread->HasCallStackRef())
		{
			send4(0x0C);
			if (!thread->HasCallStackRef())
			{
				if (params[0x78 / sizeof(uint32_t)] != 0)
				{
					for (int off = 0x10; off <= 0x1C && !thread->HasCallStackRef(); off += 4)
						send4(off);
				}
				if (!thread->HasCallStackRef())
				{
					for (int off = 0x20; off <= 0x4C && !thread->HasCallStackRef(); off += 4)
						send4(off);
					for (int off = 0x54; off <= 0x74 && !thread->HasCallStackRef(); off += 4)
						send4(off);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6E4EA0, objdump):
	//  run Helper_6E1880(thread, &out); when out is set, install the
	//  Handler_6DF1F0 -> Handler_6DF260 pair in phase 0 against
	//  GlobalScriptsArray[10] on the current node; Decrease tail.
	static void State_6E4EA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6E1880(thread, &out);
		if (out != 0)
			thread->StoreMethodInformation(&Handler_6DF1F0, 0, &Handler_6DF260,
			                               node, (Scriptbaked*)GlobalScriptsArray[10]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_Pause_Statistics", "Node", false, true);
		inst->AddMember(0xf20, nullptr, 0);
		inst->AddMember(0xf21, nullptr, 0);
		inst->AddMember(0xf22, nullptr, 0);
		inst->AddMember(0xf23, nullptr, 0);
		inst->AddMember(0xf24, nullptr, 0);
		inst->AddMember(0xf25, nullptr, 0);
		inst->AddMember(0xf26, nullptr, 0);
		inst->AddMember(0xf27, nullptr, 0);
		inst->AddMember(0xf28, nullptr, 0);
		inst->AddMember(0xf29, nullptr, 0);
		inst->AddMember(0xf2a, nullptr, 0);
		inst->AddMember(0xf2b, nullptr, 0);
		inst->AddMember(0xf2c, nullptr, 0);
		inst->AddMember(0xf2d, nullptr, 0);
		inst->AddMember(0xf2e, nullptr, 0);
		inst->AddMember(0xf2f, nullptr, 0);
		inst->AddMember(0xf30, nullptr, 0);
		inst->AddMember(0xf31, nullptr, 0);
		inst->AddMember(0xf32, nullptr, 0);
		inst->AddMember(0xf33, nullptr, 0);
		inst->AddMember(0xf34, nullptr, 0);
		inst->AddMember(0xf35, nullptr, 0);
		inst->AddMember(0xf36, nullptr, 0);
		inst->AddMember(0xf37, nullptr, 0);
		inst->AddMember(0xf38, nullptr, 0);
		inst->AddMember(0xf39, nullptr, 0);
		inst->AddMember(0xf3a, nullptr, 0);
		inst->AddMember(0xf3b, nullptr, 0);
		inst->AddMember(0xf3c, nullptr, 0);
		inst->SetField60(&Handler_6DF1F0);
		inst->AddMethod(0x13a, &Handler_6DF1F0, &State_6E4EA0);
		inst->AddMethod(0x1ee, &Handler_6DF260, &State_6DFEF0);
		inst->AddMethod(0x3d4, &Handler_6DF260, &State_6DF2D0);
		inst->AddMethod(0x3d7, &Handler_6DF260, &State_6E0D50);
		inst->AddLocal(&Handler_6DF1F0, nullptr);
		inst->AddLocal(&Handler_6DF260, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

HUD_Pause_Statistics::Create();
