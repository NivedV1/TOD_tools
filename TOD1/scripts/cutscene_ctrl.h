//  cutscene_ctrl script class.
//
//  Native ctor @0x636C50 (field_60 = Handler_635320, parent
//  "Node", a3/a4 = 0/1): 17 members, 8 methods, 7 locals,
//  10 distinct bodies plus three unregistered helpers
//  (Local_635490 @0x635490, Local_635770 @0x635770,
//  Local_635BD0 @0x635BD0) called from the states/handler.
//
//  Purpose: main cutscene controller. Handler_635320 is the
//  park handler for the small methods (0x13C refresh pair slots,
//  0x144 teardown, 0x161 sprite setup via Local_635490, 0x282
//  install). Handler_635FA0 is the long staged driver for
//  methods 0xE5/0x3D9/0x454/0x455: it allocates six locals,
//  resolves "<name>_player", waits for the allocate/finished
//  flags, sends the Cache254/Cache260 companion scripts, mutes
//  SFX, triggers 0xF0/0xF1 on the node, frames-waits, then runs
//  the teardown (Local_635BD0) and the 0x285 finish trigger.
//  Local_635770 is the cutscene-start companion setup and
//  Local_635BD0 the matching teardown (Cache2F8/2FC sprites,
//  Helper_62E110/140 flag clears on Cache264/29C nodes).
//
//  Ported members (decoded from TOD-GOG.exe objdump):
//    Handler_635320 @0x635320, Handler_635FA0 @0x635FA0,
//    State_635390 @0x635390, State_635750 @0x635750,
//    State_635EA0 @0x635EA0, State_636A00 @0x636A00,
//    State_636A50 @0x636A50, State_636AA0 @0x636AA0,
//    State_636B00 @0x636B00, State_636C00 @0x636C00,
//    Local_635490 @0x635490, Local_635770 @0x635770,
//    Local_635BD0 @0x635BD0.
class cutscene_ctrl : public Scriptbaked
{
public:
	//  Purpose: read one raw parameter word by byte offset
	//  (0 when the node or its parameters are absent).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		return word ? (Node*)(uintptr_t)word : nullptr;
	}

	//  Purpose: store one raw parameter word by byte offset.
	static void SetParamWord(Node* node, int byteOffset, uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = value;
	}

	//  Purpose: direct script send (@869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out).
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown
	//  copy): bail when Common params[0x88] is set or target
	//  null; else SetFlags((flags & 0xFFE)) on the target.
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

	//  Purpose: native @0x62E140 flag helper (HUD_mission copy):
	//  bail when target equals CurrentScriptNode params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target. Callers set
	//  CurrentScriptNode = CommonScriptNode first (native dance,
	//  preserved at call sites).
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

	//  Purpose: run Helper_62E110 on a word under
	//  CommonScriptNode (native CurrentScriptNode assignment is
	//  NOT restored, as in every native call site).
	static void CallHelper62E110(ScriptThread* thread, uint32_t word)
	{
		int slot = (int)word;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
	}

	//  Purpose: run Helper_62E140 on a word under
	//  CommonScriptNode (assignment not restored, as native).
	static void CallHelper62E140(ScriptThread* thread, uint32_t word)
	{
		int slot = (int)word;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);
	}

	//  Purpose: owned formatted string model for the native
	//  @485E20 formatter sites ("<name>_sound" @0x9C05B0 in
	//  Local_635490, "<name>_player" via tSTRING ops in
	//  Handler_635FA0): snprintf into a new char[] copy, paired
	//  with ReleaseFormatted4014B0 / plain delete[].
	static uint32_t FormatOwnedString(const char* base, const char* suffix)
	{
		char tmp[512] = {};
		std::snprintf(tmp, sizeof(tmp), "%s%s", base ? base : "", suffix ? suffix : "");
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release an owned formatted/pool string word
	//  (@4014B0 / @4778D0 model: delete[] the char[] copy).
	static void ReleaseOwnedWord(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: raw scene word at +0x5C of the node's scene
	//  (GetScene @88C570 result; 1 selects the forced paths in
	//  Local_635770 / Local_635BD0, database_mission_objective
	//  SceneWord5C precedent).
	static uint32_t SceneWord5C(Node* node)
	{
		Entity* const scene = node ? node->GetScene() : nullptr;
		return scene ? *(const uint32_t*)((const char*)scene + 0x5C) : 0;
	}

	//  Purpose: two-step @86A6A0 poll chain on property 0xB3D
	//  used by Local_635770/Local_635BD0: poll the start node,
	//  then poll the polled word, returning the second word
	//  (a node whose +0x28 flags word drives the @500BE0
	//  SetFlags tweak). Plausibility guards are port-side.
	static uint32_t PollChainB3D(const uint32_t startWord)
	{
		uint32_t w1 = 0;
		PollWord_86A6A0((Node*)(uintptr_t)startWord, 0xB3D, w1);
		uint32_t w2 = 0;
		PollWord_86A6A0((Node*)(uintptr_t)w1, 0xB3D, w2);
		return w2;
	}

	//  Purpose: low flags word at node+0x28 masked to 0xFFF
	//  (@0x635AF6/@0x635D9B addressing in the B3D chains).
	static uint32_t FlagWord28(const uint32_t nodeWord)
	{
		if (nodeWord < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(nodeWord + 0x28) & 0xFFF;
	}

	//  Purpose: Cache params+0x264 node's params+0x0C node
	//  (chain root for the B3D flag tweaks in Local_635770 /
	//  Local_635BD0).
	static Node* Cache264Child()
	{
		return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C);
	}

	//  Purpose: sprite setup helper @0x635490 (cdecl
	//  (thread, outSlot); sole caller State_635750 with
	//  &localOut, objdump): journals 0xA on the current node,
	//  stores the node into params+0x30, resolves params+0x0C
	//  (string word) in the scene (journal 1, then 8 ->
	//  params+0x28), sizes the Cache params+0x2F8 sprite to
	//  {800,90} (@8F3AA0) at {0,0} (@88D6C0) and the +0x2FC
	//  sprite to {800,90} at {0,510}, flag-clears both under
	//  CommonScriptNode (Helper_62E140, saved-ref bails), walks
	//  GameplayEssentials -> Cutscenes -> CutsceneDefault in
	//  the scene, resolves "<name>_sound" (@485E20 model)
	//  under CutsceneDefault into params+0x24 (journal 7),
	//  fires TriggerScript(0x4B,0xF3) @86A2B0 on the current
	//  node with the Cache params+0x300 word when found, and
	//  writes params+0x30 into *outSlot on the fall-through
	//  tail. Saved-ref bails return immediately, as native.
	static void Local_635490(ScriptThread* thread, void* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;

		node->_86B4B0(0xA);
		SetParamWord(node, 0x30, (uint32_t)(uintptr_t)node);

		Entity* const sceneEnt = node->GetScene();
		Node* const scene = sceneEnt ? (Node*)sceneEnt : nullptr;

		node->_86B4B0(1);
		uint32_t foundWord = 0;
		if (scene)
		{
			int fa[2] = {0, (int)ParamWord(node, 0x0C)};
			scene->FindNode_Impl(fa);
			foundWord = (uint32_t)fa[0];
		}
		node->_86B4B0(8);
		SetParamWord(node, 0x28, foundWord);
		if (thread && thread->HasCallStackRef())
			return;

		//  Native: when params+0x08 != 0 and the find missed it
		//  stores 0 into its stack temp pair; no other observable
		//  effect before the sprite setup below.

		if (Node* const spr2F8 = ParamNode(CacheScriptNode, 0x2F8))
		{
			((Sprite*)spr2F8)->SetSpriteSize(Vector4f(800.0f, 90.0f, 0.0f, 0.0f));
			spr2F8->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		}
		CallHelper62E140(thread, ParamWord(CacheScriptNode, 0x2F8));
		if (thread && thread->HasCallStackRef())
			return;

		if (Node* const spr2FC = ParamNode(CacheScriptNode, 0x2FC))
		{
			((Sprite*)spr2FC)->SetSpriteSize(Vector4f(800.0f, 90.0f, 0.0f, 0.0f));
			spr2FC->SetPos(Vector4f(0.0f, 510.0f, 0.0f, 0.0f));
		}
		CallHelper62E140(thread, ParamWord(CacheScriptNode, 0x2FC));
		if (thread && thread->HasCallStackRef())
			return;

		//  Scene chain: GameplayEssentials -> Cutscenes ->
		//  CutsceneDefault -> "<name>_sound".
		uint32_t defaultWord = 0;
		if (scene)
		{
			int fa1[2] = {0, (int)(uintptr_t)"GameplayEssentials"};
			scene->FindNode_Impl(fa1);
			defaultWord = (uint32_t)fa1[0];
			if (defaultWord)
			{
				int fa2[2] = {0, (int)(uintptr_t)"Cutscenes"};
				((Node*)(uintptr_t)defaultWord)->FindNode_Impl(fa2);
				defaultWord = (uint32_t)fa2[0];
			}
			if (defaultWord)
			{
				int fa3[2] = {0, (int)(uintptr_t)"CutsceneDefault"};
				((Node*)(uintptr_t)defaultWord)->FindNode_Impl(fa3);
				defaultWord = (uint32_t)fa3[0];
			}
		}

		uint32_t soundWord = 0;
		if (defaultWord)
		{
			const uint32_t formatted = FormatOwnedString(node->GetName(), "_sound");
			int fa4[2] = {0, (int)formatted};
			((Node*)(uintptr_t)defaultWord)->FindNode_Impl(fa4);
			soundWord = (uint32_t)fa4[0];
			uint32_t rel = formatted;
			ReleaseOwnedWord(rel);
		}

		node->_86B4B0(7);
		SetParamWord(node, 0x24, soundWord);
		if (thread && thread->HasCallStackRef())
			return;

		if (soundWord != 0)
		{
			uint32_t argWord = ParamWord(CacheScriptNode, 0x300);
			node->TriggerScript(0x4B, 0xF3, (const uint8_t*)&argWord);
			if (thread && thread->HasCallStackRef())
				return;
		}

		if (outSlot)
			*(uint32_t*)outSlot = ParamWord(node, 0x30);
	}

	//  Purpose: cutscene-start companion setup @0x635770 (cdecl
	//  (thread, 0); sole caller Handler_635FA0 segment 2,
	//  objdump): positions the Cache params+0x2F8 sprite at
	//  {0,0} and +0x2FC at {0,510} (@88D6C0), fires
	//  TriggerGlobalScript(0x292) @86A340 on both (saved-ref
	//  bails), CallPropertySetter(0x28, 1.0f) @86A6C0 on both,
	//  flag-clears both under CommonScriptNode (Helper_62E110),
	//  journals 0x35 on the Cache params+0x254 params+0x3C node
	//  and sets Cache254 params+0xE8 = 1; when the current
	//  node's params+0x40 is 0 sends -22 @869E60 to that +0x3C
	//  node, else journals 0xE and clears params+0x40; sends
	//  -5 to the Cache params+0x280 node and -31 to Cache254;
	//  when the scene word +0x5C != 1 triggers
	//  TriggerScript(0x46,0x4B, {1}) on the scene (@86A2B0);
	//  flag-clears (Helper_62E140) the Cache params+0x264 node
	//  and its params+0x08 word; when the scene word != 1 and
	//  the B3D-chain flag bit 0 is clear, SetFlags tweaks the
	//  scene ((flags & 0xFFF) + 4 via @500BE0); finally
	//  flag-clears the Cache params+0x29C node. Saved-ref bails
	//  after each send/helper, as native.
	static void Local_635770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;

		Node* const spr2F8 = ParamNode(CacheScriptNode, 0x2F8);
		Node* const spr2FC = ParamNode(CacheScriptNode, 0x2FC);
		if (spr2F8)
			spr2F8->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		if (spr2FC)
			spr2FC->SetPos(Vector4f(0.0f, 510.0f, 0.0f, 0.0f));
		if (spr2F8)
			spr2F8->TriggerGlobalScript(0x292, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		if (spr2FC)
			spr2FC->TriggerGlobalScript(0x292, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		{
			const float one = 1.0f;
			if (spr2FC)
				spr2FC->CallPropertySetter(0x28, &one);
			if (spr2F8)
				spr2F8->CallPropertySetter(0x28, &one);
		}
		CallHelper62E110(thread, ParamWord(CacheScriptNode, 0x2F8));
		if (thread && thread->HasCallStackRef())
			return;
		CallHelper62E110(thread, ParamWord(CacheScriptNode, 0x2FC));
		if (thread && thread->HasCallStackRef())
			return;

		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* const cache254_3C = ParamNode(cache254, 0x3C);
		if (cache254_3C)
			cache254_3C->_86B4B0(0x35);
		SetParamWord(cache254, 0xE8, 1);

		if (ParamWord(node, 0x40) == 0)
		{
			SendScript_869E60(cache254_3C, -22, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
		}
		else
		{
			node->_86B4B0(0xE);
			SetParamWord(node, 0x40, 0);
		}

		SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		SendScript_869E60(cache254, -31, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		Entity* const sceneEnt = node->GetScene();
		Node* const scene = sceneEnt ? (Node*)sceneEnt : nullptr;
		if (SceneWord5C(node) != 1 && scene)
		{
			uint32_t one = 1;
			scene->TriggerScript(0x46, 0x4B, (const uint8_t*)&one);
			if (thread && thread->HasCallStackRef())
				return;
		}

		CallHelper62E140(thread, ParamWord(CacheScriptNode, 0x264));
		if (thread && thread->HasCallStackRef())
			return;
		CallHelper62E140(thread, ParamWord(ParamNode(CacheScriptNode, 0x264), 0x08));
		if (thread && thread->HasCallStackRef())
			return;

		if (SceneWord5C(node) != 1)
		{
			Node* const root = Cache264Child();
			const uint32_t chainNode = PollChainB3D((uint32_t)(uintptr_t)root);
			const uint32_t bit = (FlagWord28(chainNode) >> 2) & 1;
			if (bit == 0 && scene)
			{
				const uint32_t chain2 = PollChainB3D((uint32_t)(uintptr_t)root);
				const uint32_t chain3 = PollChainB3D((uint32_t)(uintptr_t)root);
				const uint32_t flags = FlagWord28(chain3) + 4;
				(void)chain2;
				scene->SetFlags((int)flags);
			}
		}

		CallHelper62E140(thread, ParamWord(CacheScriptNode, 0x29C));
	}

	//  Purpose: cutscene teardown helper @0x635BD0 (cdecl
	//  (thread, 0); callers State_635EA0 and Handler_635FA0
	//  segment 21, objdump): flag-clears (Helper_62E110) the
	//  Cache params+0x29C node under CommonScriptNode
	//  (saved-ref bail), journals 0x35 on the Cache
	//  params+0x254 params+0x3C node and clears Cache254
	//  params+0xE8, sends -58 {0} @869E60 to the +0x3C node,
	//  fires TriggerGlobalScript(0x293) on the Cache
	//  params+0x2F8/+0x2FC sprites, flag-clears the Cache
	//  params+0x264 node and its params+0x08 word, applies the
	//  B3D-chain SetFlags tweak ((flags & 0xFFF) - 4 via
	//  @500BE0 on the Cache29C node) when the chain bit is set,
	//  sends -32 to Cache254, and when the scene word +0x5C
	//  != 1 triggers TriggerScript(0x46,0x4B,{0}) on the scene.
	//  Saved-ref bails after each send/helper, as native.
	static void Local_635BD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		CallHelper62E110(thread, ParamWord(CacheScriptNode, 0x29C));
		if (thread && thread->HasCallStackRef())
			return;

		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* const cache254_3C = ParamNode(cache254, 0x3C);
		if (cache254_3C)
			cache254_3C->_86B4B0(0x35);
		SetParamWord(cache254, 0xE8, 0);

		{
			uint32_t zero = 0;
			SendScript_869E60(cache254_3C, -58, &zero);
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (Node* const spr2F8 = ParamNode(CacheScriptNode, 0x2F8))
			spr2F8->TriggerGlobalScript(0x293, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		if (Node* const spr2FC = ParamNode(CacheScriptNode, 0x2FC))
			spr2FC->TriggerGlobalScript(0x293, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		CallHelper62E110(thread, ParamWord(CacheScriptNode, 0x264));
		if (thread && thread->HasCallStackRef())
			return;
		CallHelper62E110(thread, ParamWord(ParamNode(CacheScriptNode, 0x264), 0x08));
		if (thread && thread->HasCallStackRef())
			return;

		{
			Node* const root = Cache264Child();
			const uint32_t chainNode = PollChainB3D((uint32_t)(uintptr_t)root);
			const uint32_t bit = (FlagWord28(chainNode) >> 2) & 1;
			if (bit != 0)
			{
				const uint32_t chain2 = PollChainB3D((uint32_t)(uintptr_t)root);
				if (Node* const target = ParamNode(CacheScriptNode, 0x29C))
					target->SetFlags((int)(FlagWord28(chain2) - 4));
			}
		}

		SendScript_869E60(cache254, -32, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		if (SceneWord5C(node) != 1)
		{
			if (Entity* const sceneEnt = node->GetScene())
			{
				uint32_t zero = 0;
				((Node*)sceneEnt)->TriggerScript(0x46, 0x4B, (const uint8_t*)&zero);
			}
		}
	}

	//  Purpose: field_60 park handler @0x635320 (thread handler
	//  for methods 0x13C/0x144/0x161/0x282 and the first local;
	//  objdump): state 0 falls straight into the park epilogue,
	//  states 1/2 pop via PopFromStackAndSetCurrent(2) @48E8F0
	//  when a saved callstack ref exists (-1 -> PopFromCallstack
	//  @48E470, 1 -> plain return), any other state pops the
	//  callstack. No AdjustStackSize and no stack-size decrement
	//  (HUD_mission Handler_6D8660 shape). Park: state = 1,
	//  Sleeping set / SleepRealTime cleared, scene time read,
	//  sleep deadline -1.
	static void Handler_635320(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x635390,
	//  objdump): for each pair slot at params+0x20/0x24/0x28/0x30
	//  (journals 6/7/8/0xA), builds pair = {0, slotWord} under
	//  CommonScriptNode (CurrentScriptNode left set to Common,
	//  as native), runs ClearNodePairIfTaggedForUnload @629490,
	//  journals _86B4B0(id) on the saved node, stores pair[0]
	//  back to the slot; a set saved callstack ref
	//  ([thread+0x3C]) after any slot bails to the Decrease
	//  tail. Tail: DecreaseStateMessageCount @48CD50.
	static void State_635390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		const int offsets[4] = {0x20, 0x24, 0x28, 0x30};
		const uint32_t ids[4] = {6, 7, 8, 0xA};
		for (int i = 0; i < 4; ++i)
		{
			uint32_t pair[2] = {0, node->m_Parameters[offsets[i] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(ids[i]);
			node->m_Parameters[offsets[i] / sizeof(uint32_t)] = pair[0];
			if (thread && thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x635750,
	//  objdump): runs the sprite setup Local_635490 with a
	//  local out slot (written by the helper, discarded here
	//  except through params+0x30), then
	//  DecreaseStateMessageCount.
	static void State_635750(ScriptThread* thread, void*)
	{
		uint32_t outWord = 0;
		Local_635490(thread, &outWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x635EA0,
	//  objdump): when params+0x44 is 0, straight to Decrease.
	//  Else SfxMuteAll(0) @485070 on tBuiltin, sends -20
	//  @869E60 to the Cache params+0x260 params+0x14 node and
	//  -15 to the Cache params+0x254 node (saved-ref bails),
	//  runs teardown Local_635BD0 with CurrentScriptNode reset
	//  to this node (saved-ref bail), when params+0x08 != 0
	//  fires TriggerGlobalScript(0x19F, {-1, params+0x30})
	//  @86A340 on the params+0x28 node (saved-ref bail), fires
	//  TriggerGlobalScript(0x285) on the params+0x20 node,
	//  journals _86B4B0(6) and clears params+0x20. Tail:
	//  DecreaseStateMessageCount.
	static void State_635EA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;

		if (ParamWord(node, 0x44) != 0)
		{
			{
				int muteArg = 0;
				if (tBuiltin)
					tBuiltin->SfxMuteAll(&muteArg);
			}
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -20, nullptr);
			if (thread->HasCallStackRef())
				goto TAIL;
			SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
			if (thread->HasCallStackRef())
				goto TAIL;

			ScriptThread::CurrentScriptNode = node;
			Local_635BD0(thread, nullptr);
			if (thread->HasCallStackRef())
				goto TAIL;

			if (ParamWord(node, 0x08) != 0)
			{
				uint32_t buf[2] = {0xFFFFFFFFu, ParamWord(node, 0x30)};
				if (Node* const target = ParamNode(node, 0x28))
					target->TriggerGlobalScript(0x19F, buf);
				if (thread->HasCallStackRef())
					goto TAIL;
			}

			if (Node* const finishNode = ParamNode(node, 0x20))
				finishNode->TriggerGlobalScript(0x285, nullptr);
			if (thread->HasCallStackRef())
				goto TAIL;

			node->_86B4B0(6);
			SetParamWord(node, 0x20, 0);
		}

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xE5 (@0x636A00,
	//  objdump): journals _86B4B0(0xB), sets params+0x34 = 1;
	//  when params+0x2C == 0 and params+0x38 != 0 clears the
	//  Sleeping flag and frame-wait deadline
	//  ([thread+0x34] &= ~bit24, [thread+0x30] = -1). Tail:
	//  DecreaseStateMessageCount (jmp @48CD50).
	static void State_636A00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xB);
			SetParamWord(node, 0x34, 1);
			if (ParamWord(node, 0x2C) == 0 && ParamWord(node, 0x38) != 0 && thread)
				thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x454 (@0x636A50,
	//  objdump): journals _86B4B0(0xC), sets params+0x38 = 1;
	//  when params+0x2C == 0 and params+0x34 != 0 clears
	//  Sleeping / frame-wait. Tail: DecreaseStateMessageCount.
	static void State_636A50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xC);
			SetParamWord(node, 0x38, 1);
			if (ParamWord(node, 0x2C) == 0 && ParamWord(node, 0x34) != 0 && thread)
				thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x455 (@0x636AA0,
	//  objdump): subtracts the Cache params+0x274 params+0x04
	//  word from local slot 0 (native flat-stack slot at
	//  [[thread+8]+4] + CurrentLocalOffset*4); when
	//  params+0x2C == 1 sets slot 1 = 1 and clears Sleeping /
	//  frame-wait. Tail: DecreaseStateMessageCount.
	static void State_636AA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		int& slot0 = thread->CurrentLocalSlot(0);
		slot0 -= (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04);
		if (ParamWord(node, 0x2C) == 1)
		{
			thread->CurrentLocalSlot(1) = 1;
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3D9 (@0x636B00,
	//  objdump): when params+0x44 != 0, clears Sleeping /
	//  frame-wait and Decreases immediately. Else slot 0 = 0
	//  (1 when params+0x2C == 1), fires
	//  TriggerGlobalScript(0x67) @86A340 on the current node
	//  (saved-ref bail), TriggerGlobalScript(0xDF) (saved-ref
	//  bail), when local slot 2 != 0 sends -58 {1} @869E60 to
	//  the Cache params+0x254 params+0x3C node (saved-ref
	//  bail) and, when params+0x24 != 0, fires
	//  TriggerGlobalScript(0x4F7) on the params+0x24 node
	//  (saved-ref bail); finally journals _86B4B0(0xE) and sets
	//  params+0x40 = 1. Tail: DecreaseStateMessageCount.
	static void State_636B00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node)
			return;

		if (ParamWord(node, 0x44) != 0)
		{
			thread->ClearSleepingAndFrameWait();
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->CurrentLocalSlot(0) = (ParamWord(node, 0x2C) == 1) ? 1 : 0;
		node->TriggerGlobalScript(0x67, nullptr);
		if (thread->HasCallStackRef())
			goto TAIL;
		node->TriggerGlobalScript(0xDF, nullptr);
		if (thread->HasCallStackRef())
			goto TAIL;

		if (thread->CurrentLocalSlot(2) != 0)
		{
			uint32_t one = 1;
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -58, &one);
			if (thread->HasCallStackRef())
				goto TAIL;
			if (ParamWord(node, 0x24) != 0)
			{
				if (Node* const target = ParamNode(node, 0x24))
					target->TriggerGlobalScript(0x4F7, nullptr);
				if (thread->HasCallStackRef())
					goto TAIL;
			}
			node->_86B4B0(0xE);
			SetParamWord(node, 0x40, 1);
		}

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x282 (@0x636C00,
	//  objdump): journals _86B4B0(6), stores *args into
	//  params+0x20, installs the staged pair via
	//  StoreMethodInformation @48CE10 (Handler_635320,
	//  Handler_635FA0, current node, GlobalScriptsArray[288]
	//  @0xA3BC24). Tail: DecreaseStateMessageCount.
	static void State_636C00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(6);
			SetParamWord(node, 0x20, args ? *(const uint32_t*)args : 0);
		}
		thread->StoreMethodInformation(&Handler_635320, 0, &Handler_635FA0,
		                               node, (Scriptbaked*)GlobalScriptsArray[288]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: long staged thread handler @0x635FA0 (thread
	//  handler for methods 0xE5/0x3D9/0x454/0x455 and six locals;
	//  jump table @0x63698C, states 0..26, objdump): the cutscene
	//  driver pipeline. Each stage entry first gates through
	//  PopFromStackAndSetCurrent(stage) @48E8F0 when a saved
	//  callstack ref exists (-1 -> release @0x636967, 1 -> plain
	//  return, otherwise fall through). Stage 0:
	//  AdjustStackSize(6), slot1 = slot5 = 0, journal 0xF /
	//  params+0x44 = 0, journal 0xB / slot3 = 1, journal 0xC /
	//  params+0x34 = params+0x38 = 0, send -35 {params+0x30} to
	//  the Cache254 +0x3C node. Stage 2 (gate 2): Local_635770.
	//  When params+0x24 != 0: TriggerGlobalScript(0x67) on it,
	//  TriggerScript(0x4C,0xDD) on it, gate 4, frame-wait tail
	//  (state 5, SceneTotalFrames/NewFrameNumber + 1 by
	//  scene-time-synced flag) and return. Stage 6: builds
	//  slot4 = "<name>_player" (tSTRING ops), releases slot5.
	//  Stages 7/8: send -61 {params+0x24, params+0x30} (or
	//  {0, params+0x30} with journal 0xB / params+0x34 = 1) to
	//  the Cache254 +0x3C node. Stage 9: journal 0xC on Common
	//  (params+0x88 = 1), journal 0x27 on Cache254
	//  (params+0xB0 = 1), TriggerScript(0x4A,0xF2,
	//  {Cache params+0x250}) on this node; when
	//  params+0x34/0x38 are not both set: journal 0xF,
	//  params+0x44 = 1, state 0xA, SetSleepTime(-1.0f) @48F2E0,
	//  return. Stage 11: journal 0xF / params+0x44 = 0.
	//  Stage 12: send -21 to Cache260 +0x14, journal 9,
	//  params+0x2C = 1, SfxMuteAll(1); slot0 = Cache274
	//  params+0x04 word; HasPropertyId(Cache params+0x11C) on
	//  the params+0x30 node selects TriggerScript(0x48,0xF0) vs
	//  (0x49,0xF1) with {Cache params+0x24C}. Stage 15: send
	//  -62 {params+0x24} to Cache254 +0x3C. Stage 16: journal
	//  0x1D on Cache params+0x25C node, its params+0x80 =
	//  params+0x14; when slot1 == 0: state 0x10,
	//  SetSleepTime(-1.0f), return. Stage 18: journal 9,
	//  params+0x2C = 0, TriggerGlobalScript(0xDF). Stage 19:
	//  journal 0xC on Common (params+0x88 = 0), journal 0x27
	//  on Cache254 (params+0xB0 = 0), SfxMuteAll(0), send -20
	//  to Cache260 +0x14. Stage 20: when Cache25C params+0x7C
	//  == 0, send -15 to Cache254. Stage 21: Local_635BD0.
	//  Stage 22: when params+0x08 != 0, TriggerGlobalScript
	//  (0x19F, {-1, params+0x30}) on params+0x28. Stage 23:
	//  send -9 {1} to Cache254 params+0x40. Stage 24: send -4
	//  {params+0x40 word, 17, 3.0f} to Cache254 params+0x50.
	//  Stage 25: TriggerGlobalScript(0x285) on params+0x20.
	//  Stage 26: journal 6, params+0x20 = 0, TriggerScript
	//  (0x45,0x4A,{0}) on the scene. Release @0x636967: free
	//  slot5 (@4778D0), StackSize -= 6, PopFromCallstack.
	//  States > 26 go straight to release. Node/params come
	//  from the current stack element ([thread+0x40] -> node,
	//  +0x18 params), as native.
	static void Handler_635FA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		const int state = thread->GetCurrentStackElement()->m_Current;

		auto gatePop = [&](const int gateIndex) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
				return -1;
			if (result == 1)
				return 1;
			return 0;
		};
		auto slot = [&](const int index) -> int& {
			return thread->CurrentLocalSlot(index);
		};

#define CUTSCENE_CTRL_GATE(n) do { const int gateResult_ = gatePop(n); if (gateResult_ == 1) return; if (gateResult_ == -1) goto RELEASE; } while (0)

		if (state < 0 || state > 26)
			goto RELEASE;

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(6);
			slot(5) = 0;
			slot(1) = 0;
			node->_86B4B0(0xF);
			SetParamWord(node, 0x44, 0);
			node->_86B4B0(0xB);
			slot(3) = 1;
			node->_86B4B0(0xC);
			SetParamWord(node, 0x34, 0);
			SetParamWord(node, 0x38, 0);
			{
				uint32_t buf[2] = {ParamWord(node, 0x30), 0};
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -35, buf);
			}
			[[fallthrough]];
		case 1:
			CUTSCENE_CTRL_GATE(1);
			[[fallthrough]];
		case 2:
			CUTSCENE_CTRL_GATE(2);
			Local_635770(thread, nullptr);
			if (ParamWord(node, 0x24) == 0)
				goto STAGE6;
			if (Node* const target = ParamNode(node, 0x24))
				target->TriggerGlobalScript(0x67, nullptr);
			CUTSCENE_CTRL_GATE(3);
			if (Node* const target2 = ParamNode(node, 0x24))
				target2->TriggerScript(0x4C, 0xDD, nullptr);
			CUTSCENE_CTRL_GATE(4);
			thread->SetCurrentStackState(5);
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
			return;

		case 3:
			CUTSCENE_CTRL_GATE(3);
			if (ParamNode(node, 0x24))
				ParamNode(node, 0x24)->TriggerScript(0x4C, 0xDD, nullptr);
			CUTSCENE_CTRL_GATE(4);
			thread->SetCurrentStackState(5);
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
			return;

		case 4:
			CUTSCENE_CTRL_GATE(4);
			thread->SetCurrentStackState(5);
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
			return;

		case 5:
		case 6:
			CUTSCENE_CTRL_GATE(6);
			goto STAGE6_BODY;

		case 7:
			CUTSCENE_CTRL_GATE(7);
			goto STAGE9;
		case 8:
			CUTSCENE_CTRL_GATE(8);
			node->_86B4B0(0xB);
			SetParamWord(node, 0x34, 1);
			goto STAGE9;
		case 9:
			CUTSCENE_CTRL_GATE(9);
			goto STAGE9_TAIL;
		case 10:
		case 11:
			goto STAGE11_BODY;
		case 12:
			goto STAGE12_GATE;
		case 13:
			CUTSCENE_CTRL_GATE(13);
			goto STAGE15;
		case 14:
			CUTSCENE_CTRL_GATE(14);
			goto STAGE15;
		case 15:
			CUTSCENE_CTRL_GATE(15);
			goto STAGE16;
		case 16:
		case 17:
			goto STAGE18;
		case 18:
			CUTSCENE_CTRL_GATE(18);
			goto STAGE19;
		case 19:
			CUTSCENE_CTRL_GATE(19);
			goto STAGE20;
		case 20:
			CUTSCENE_CTRL_GATE(20);
			goto STAGE21;
		case 21:
			CUTSCENE_CTRL_GATE(21);
			goto STAGE22;
		case 22:
			CUTSCENE_CTRL_GATE(22);
			goto STAGE23;
		case 23:
			CUTSCENE_CTRL_GATE(23);
			goto STAGE24;
		case 24:
			CUTSCENE_CTRL_GATE(24);
			goto STAGE25;
		case 25:
			CUTSCENE_CTRL_GATE(25);
			goto STAGE26;
		case 26:
			CUTSCENE_CTRL_GATE(26);
			goto RELEASE;
		default:
			goto RELEASE;
		}

	STAGE6:
	STAGE6_BODY:
		{
			//  Native tSTRING op11/op10 segment @0x63616A:
			//  slot4 = "<name>_player", slot5 released.
			uint32_t oldSlot5 = (uint32_t)slot(5);
			ReleaseOwnedWord(oldSlot5);
			slot(5) = 0;
			slot(4) = (int)FormatOwnedString(node->GetName(), "_player");
		}
		if (ParamWord(node, 0x24) != 0)
		{
			uint32_t buf[2] = {ParamWord(node, 0x24), ParamWord(node, 0x30)};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -61, buf);
			CUTSCENE_CTRL_GATE(7);
		}
		else
		{
			uint32_t buf[2] = {0, ParamWord(node, 0x30)};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -61, buf);
			CUTSCENE_CTRL_GATE(8);
			node->_86B4B0(0xB);
			SetParamWord(node, 0x34, 1);
		}

	STAGE9:
	STAGE9_BODY:
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(0xC);
		SetParamWord(CommonScriptNode, 0x88, 1);
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x27);
			SetParamWord(cache254, 0xB0, 1);
		}
		{
			uint32_t argWord = ParamWord(CacheScriptNode, 0x250);
			node->TriggerScript(0x4A, 0xF2, (const uint8_t*)&argWord);
		}
		CUTSCENE_CTRL_GATE(9);

	STAGE9_TAIL:
		if (ParamWord(node, 0x34) == 0 || ParamWord(node, 0x38) == 0)
		{
			node->_86B4B0(0xF);
			SetParamWord(node, 0x44, 1);
			thread->SetCurrentStackState(0xA);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

	STAGE11_BODY:
		CUTSCENE_CTRL_GATE(11);
		node->_86B4B0(0xF);
		SetParamWord(node, 0x44, 0);

	STAGE12_BODY:
		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -21, nullptr);
	STAGE12_GATE:
		CUTSCENE_CTRL_GATE(12);

		node->_86B4B0(9);
		SetParamWord(node, 0x2C, 1);
		{
			int muteArg = 1;
			if (tBuiltin)
				tBuiltin->SfxMuteAll(&muteArg);
		}
		slot(0) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04);
		{
			int hasOut = 0;
			if (Node* const target = ParamNode(node, 0x30))
			{
				int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x11C)};
				target->HasPropertyId(ga);
				hasOut = ga[0];
			}
			uint32_t argWord = ParamWord(CacheScriptNode, 0x24C);
			if (hasOut == 0)
			{
				//  Native @0x636490 fall-through stores the
				//  Cache params+0x24C word at slot0 via the
				//  TriggerScript buffer (buf[0]); keep native
				//  order: TriggerScript first, then gate 13.
				node->TriggerScript(0x48, 0xF0, (const uint8_t*)&argWord);
				CUTSCENE_CTRL_GATE(13);
			}
			else
			{
				node->TriggerScript(0x49, 0xF1, (const uint8_t*)&argWord);
				CUTSCENE_CTRL_GATE(14);
			}
		}

	STAGE15:
	STAGE15_BODY:
		if (ParamWord(node, 0x24) != 0)
		{
			uint32_t buf[1] = {ParamWord(node, 0x24)};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -62, buf);
			CUTSCENE_CTRL_GATE(15);
		}

	STAGE16:
		if (Node* const cache25C = ParamNode(CacheScriptNode, 0x25C))
		{
			cache25C->_86B4B0(0x1D);
			SetParamWord(cache25C, 0x80, ParamWord(node, 0x14));
		}
		if (slot(1) == 0)
		{
			thread->SetCurrentStackState(0x10);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

	STAGE18:
		CUTSCENE_CTRL_GATE(17);

	STAGE18_BODY:
		node->_86B4B0(9);
		SetParamWord(node, 0x2C, 0);
		node->TriggerGlobalScript(0xDF, nullptr);
		CUTSCENE_CTRL_GATE(18);

	STAGE19:
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(0xC);
		SetParamWord(CommonScriptNode, 0x88, 0);
		if (Node* const cache254b = ParamNode(CacheScriptNode, 0x254))
		{
			cache254b->_86B4B0(0x27);
			SetParamWord(cache254b, 0xB0, 0);
		}
		{
			int muteArg = 0;
			if (tBuiltin)
				tBuiltin->SfxMuteAll(&muteArg);
		}
		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -20, nullptr);
		CUTSCENE_CTRL_GATE(19);

	STAGE20:
		if (ParamWord(ParamNode(CacheScriptNode, 0x25C), 0x7C) == 0)
		{
			SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
			CUTSCENE_CTRL_GATE(20);
		}

	STAGE21:
	STAGE21_BODY:
		ScriptThread::CurrentScriptNode = node;
		Local_635BD0(thread, nullptr);
		CUTSCENE_CTRL_GATE(21);

	STAGE22:
		if (ParamWord(node, 0x08) != 0)
		{
			uint32_t buf[2] = {0xFFFFFFFFu, ParamWord(node, 0x30)};
			if (Node* const target = ParamNode(node, 0x28))
				target->TriggerGlobalScript(0x19F, buf);
			CUTSCENE_CTRL_GATE(22);
		}

	STAGE23:
		{
			uint32_t one = 1;
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -9, &one);
		}
		CUTSCENE_CTRL_GATE(23);

	STAGE24:
		{
			uint32_t buf[3] = {ParamWord(ParamNode(CacheScriptNode, 0x254), 0x40), 0x11, 0x40400000u};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
		}
		CUTSCENE_CTRL_GATE(24);

	STAGE25:
		if (Node* const finishNode = ParamNode(node, 0x20))
			finishNode->TriggerGlobalScript(0x285, nullptr);
		CUTSCENE_CTRL_GATE(25);

	STAGE26:
		node->_86B4B0(6);
		SetParamWord(node, 0x20, 0);
		if (Entity* const sceneEnt = node->GetScene())
		{
			uint32_t zero = 0;
			((Node*)sceneEnt)->TriggerScript(0x45, 0x4A, (const uint8_t*)&zero);
		}
		CUTSCENE_CTRL_GATE(26);

	RELEASE:
		{
			uint32_t slot5Word = (uint32_t)thread->CurrentLocalSlot(5);
			ReleaseOwnedWord(slot5Word);
		}
		for (int i = 0; i < 6; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}
#undef CUTSCENE_CTRL_GATE

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("cutscene_ctrl", "Node", false, true);
		inst->AddMember(0xe2f, (char*)"false", 0);
		inst->AddMember(0xe30, nullptr, 0);
		inst->AddMember(0x93e, (char*)"true", 0);
		inst->AddMember(0x919, (char*)"true", 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0xe31, nullptr, 0);
		inst->AddMember(0xe32, nullptr, 0);
		inst->AddMember(0x14c6, nullptr, 0);
		inst->AddMember(0xe33, (char*)"false", 0);
		inst->AddMember(0x115f, nullptr, 0);
		inst->AddMember(0xe34, nullptr, 0);
		inst->AddMember(0xe35, nullptr, 0);
		inst->AddMember(0xe36, nullptr, 0);
		inst->AddMember(0x14c7, (char*)"false", 0);
		inst->AddMember(0xe37, (char*)"false", 0);
		inst->AddMember(0x883, (char*)"4", 0);
		inst->SetField60(&Handler_635320);
		inst->AddMethod(0xe5, &Handler_635FA0, &State_636A00);
		inst->AddMethod(0x13c, &Handler_635320, &State_635390);
		inst->AddMethod(0x144, &Handler_635320, &State_635EA0);
		inst->AddMethod(0x161, &Handler_635320, &State_635750);
		inst->AddMethod(0x282, &Handler_635320, &State_636C00);
		inst->AddMethod(0x3d9, &Handler_635FA0, &State_636B00);
		inst->AddMethod(0x454, &Handler_635FA0, &State_636A50);
		inst->AddMethod(0x455, &Handler_635FA0, &State_636AA0);
		inst->AddLocal(&Handler_635320, nullptr);
		inst->AddLocal(&Handler_635FA0, tINTEGER);
		inst->AddLocal(&Handler_635FA0, tTRUTH);
		inst->AddLocal(&Handler_635FA0, tTRUTH);
		inst->AddLocal(&Handler_635FA0, tTRUTH);
		inst->AddLocal(&Handler_635FA0, tINTEGER);
		inst->AddLocal(&Handler_635FA0, tSTRING);
		inst->CalculateSize();
		return inst;
	};
};

cutscene_ctrl::Create();
