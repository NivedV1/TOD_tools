class master_control_LOD_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is zeroed
	//  first (AA_chain_gun PollWord_869E80 precedent). Null guards
	//  are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	struct LodWalkArgs
	{
		uint32_t word0;
		float value;
		Node* node;
	};

	//  Purpose: recursive scene-tree walk @0x74CA10 (hotpatch body
	//  at 0x74CA1B behind the slot-thunk entry; called by
	//  State_74CBF0's per-index blocks): starting from
	//  args->node's first child, visits each node -- when
	//  HasPropertyId (@86A130, ga = {out, Cache params+0xCC word})
	//  hits and property 0 (@869E80) equals args->word0, sets the
	//  node's traverse distance to args->value (@500BF0) --
	//  recursing into children first, bailing when the thread
	//  callstack ref is set, then continuing with siblings.
	static void Helper_74CA10(ScriptThread* thread, LodWalkArgs* args)
	{
		if (!args || !args->node)
			return;
		for (Node* child = args->node->m_FirstChild; child; child = child->m_NextSibling)
		{
			uint32_t propWord = 0;
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
				propWord = CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)];
			int ga[2] = {0, (int)propWord};
			if (child->m_ScriptEntity)
				child->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t prop0 = 0;
				PollWord_869E80(child, 0, prop0);
				if (prop0 == args->word0)
					child->SetTraverseDistance(args->value);
			}

			LodWalkArgs childArgs = {args->word0, args->value, child};
			Helper_74CA10(thread, &childArgs);
			if (thread->HasCallStackRef())
				return;
		}
	}

	struct LodWalkArgs2
	{
		Node* node;
		float value1;
		float value2;
	};

	//  Purpose: recursive scene-tree walk @0x74CAD0 (called by
	//  State_74CBF0's UseForceLOD tail): starting from
	//  args->node's first child, visits each node whose flags
	//  word bit1 (of the low 12 bits at +0x28) is clear and sets
	//  its LOD threshold to args->value1 (@5406A0) and fade
	//  threshold to args->value2 (@540730, called twice as
	//  native), recursing into children first, bailing when the
	//  thread callstack ref is set, then continuing siblings.
	static void Helper_74CAD0(ScriptThread* thread, LodWalkArgs2* args)
	{
		if (!args || !args->node)
			return;
		for (Node* child = args->node->m_FirstChild; child; child = child->m_NextSibling)
		{
			const uint32_t flagsWord = ((Node*)child)->m_Flags.m_Flags;
			if (((flagsWord & 0xFFF) >> 1 & 1) == 0)
			{
				child->SetLodThreshold(args->value1);
				child->SetFadeThreshold(args->value2);
				child->SetFadeThreshold(args->value2);
			}

			LodWalkArgs2 childArgs = {child, args->value1, args->value2};
			Helper_74CAD0(thread, &childArgs);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: park thread handler @0x74CB70 (field_60; thread
	//  handler for method 0x161; objdump): state 0
	//  AdjustStackSize(1) (@48E6A0); states 1/2 gate pop(2)
	//  (-1: StackSize -= 1 then pop callstack, 1 returns, other
	//  falls to park); default StackSize -= 1 + pop. Park
	//  epilogue: state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime, sleep deadline -1 (Handler_4B9E20 shape).
	static void Handler_74CB70(ScriptThread* thread)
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

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x161 (@0x74CBF0,
	//  objdump): runs Helper_74CA10 per LOD index block
	//  {0:100, 1:150, 3:150, 14:100, 5:params+0x14, 6:100,
	//  7:params+0x1C, 8:params+0x20, 9:100, 10:150} (floats
	//  @0x9B39C0=100.0 / @0x9BF1EC=150.0 or current-node params),
	//  bailing to the Decrease tail when the thread callstack
	//  ref is set after any block. Tail: when the Cache
	//  params+0x2A4 node lacks property "UseForceLOD"
	//  (HasProperty @86A0E0), zero thread local slot 0
	//  ([[thread+8]+4][CurrentLocalOffset] = 0) and Decrease;
	//  else poll its properties 0/1/2 (@869E80) -- zero prop 0
	//  Decreases directly -- and run Helper_74CAD0 over the
	//  current node's scene with {prop1, prop2} thresholds,
	//  then Decrease.
	static void State_74CBF0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;
		auto paramFloat = [&](int byteOffset) -> float
		{
			return parameters ? *(float*)&parameters[byteOffset / sizeof(uint32_t)] : 0.0f;
		};
		auto runBlock = [&](uint32_t index, float value) -> bool
		{
			Entity* scene = node ? node->GetScene() : nullptr;
			LodWalkArgs args = {index, value, (Node*)scene};
			Helper_74CA10(thread, &args);
			return !thread->HasCallStackRef();
		};

		if (!runBlock(0, 100.0f) ||
		    !runBlock(1, 150.0f) ||
		    !runBlock(3, 150.0f) ||
		    !runBlock(14, 100.0f) ||
		    !runBlock(5, paramFloat(0x14)) ||
		    !runBlock(6, 100.0f) ||
		    !runBlock(7, paramFloat(0x1C)) ||
		    !runBlock(8, paramFloat(0x20)) ||
		    !runBlock(9, 100.0f) ||
		    !runBlock(10, 150.0f))
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* forceNode = ParamNode(CacheScriptNode, 0x2A4);
		int ga[2] = {0, (int)(uintptr_t)"UseForceLOD"};
		if (forceNode)
			forceNode->HasProperty(ga);
		if (ga[0] == 0)
		{
			thread->CurrentLocalSlot(0) = 0;
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t prop0 = 0;
		PollWord_869E80(forceNode, 0, prop0);
		if (prop0 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Entity* scene = node ? node->GetScene() : nullptr;
		uint32_t prop1 = 0;
		uint32_t prop2 = 0;
		PollWord_869E80(forceNode, 1, prop1);
		PollWord_869E80(forceNode, 2, prop2);
		LodWalkArgs2 args = {(Node*)scene, *(float*)&prop1, *(float*)&prop2};
		Helper_74CAD0(thread, &args);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_LOD_ctrl", "Node", false, false);
		
		inst->AddMember(0xce3, (char*)"50.000000", 0);
		inst->AddMember(0xce4, (char*)"50.000000", 0);
		inst->AddMember(0xce5, (char*)"50.000000", 0);
		inst->AddMember(0xce6, (char*)"50.000000", 0);
		inst->AddMember(0xce7, (char*)"50.000000", 0);
		inst->AddMember(0xce8, (char*)"50.000000", 0);
		inst->AddMember(0xce9, (char*)"50.000000", 0);
		inst->AddMember(0xcea, (char*)"50.000000", 0);
		inst->AddMember(0xceb, (char*)"50.000000", 0);
		inst->AddMember(0xcec, (char*)"50.000000", 0);
		inst->AddMember(0xced, nullptr, 0);

		//  Native ctor @0x74CF80 (objdump): field_60 = 0x74CB70
		//  ([esi+0x60] store at 0x74CFCB); AddMethod @48A690
		//  (state 0x74CBF0, thread 0x74CB70, id 0x161);
		//  AddLocal @48A700 (type = [0xA3CEB8] = tINTEGER,
		//  proc 0x74CB70).
		inst->SetField60(&Handler_74CB70);
		inst->AddMethod(0x161, &Handler_74CB70, &State_74CBF0);
		inst->AddLocal(&Handler_74CB70, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_LOD_ctrl::Create();
