class character_sync_ctrl : public Scriptbaked
{
public:
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	// Native ctor @0x5FD680 (name-string push @0x5FD6AB).
	// Purpose: field_60 park thread for this script. State 0
	// falls straight to the park tail; states 1/2 gate on 2
	// (result 1 = stay); other states pop (@0x48E470, no
	// stack-size decrement: no AdjustStackSize in this body).
	// Park tail: state 1, SetSleepFlags(true,false), scene-time
	// read (@0x48CD00), sleep deadline -1.
	static void Handler_5FC530(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	// Purpose: sync-send helper @0x5FC5C0 (objdump receiver
	// tracking; CurrentScriptNode restored to this node by
	// the caller before each call). When the params[8] node's
	// params[0x50] is 11: send -44 to the params[4] node.
	// Otherwise read the params[4] node's params[0x1D4] sync
	// id: 28 -> send -7 to params[8]; 25 -> send -5 to
	// params[8]; anything else -> send -5 to params[8], then
	// (when no saved callstack) send -27 to params[4].
	static void Helper_5FC5C0(ScriptThread* thread, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const param8Node = ParamNode(node, 8);
		if ((int)ParamWord(param8Node, 0x50) == 0xB)
		{
			SendScript(ParamNode(node, 4), -44, nullptr);
			return;
		}
		Node* const param4Node = ParamNode(node, 4);
		const int syncId = (int)ParamWord(param4Node, 0x1D4);
		if (syncId == 0x1C)
		{
			SendScript(param8Node, -7, nullptr);
			return;
		}
		if (syncId != 0x19)
		{
			SendScript(param8Node, -5, nullptr);
			if (!thread->HasSavedCallStack())
				SendScript(param4Node, -27, nullptr);
			return;
		}
		SendScript(param8Node, -5, nullptr);
	}

	// Purpose: sync setup helper @0x5FC6C0 (called from
	// State_5FD630 with (thread, &flag)). Polls property
	// 0x372 then 0xAD5 on the parent node (@0x86A6A0),
	// journalling marker 0 and storing the first poll at
	// params[4], marker 1 and storing the second at
	// params[8] (each @0x86B4B0 on this node); sets script
	// priority 2 (@0x4A0C40) on this node and *flag = 1.
	static void Helper_5FC6C0(ScriptThread*, int* flag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const parent = node->m_Parent;
		uint32_t buf = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&buf);
		node->_86B4B0(0);
		SetParamWord(node, 4, buf);
		if (parent)
			parent->GetScriptEntityPropertyValue(0xAD5, (uint8_t*)&buf);
		node->_86B4B0(1);
		SetParamWord(node, 8, buf);
		node->SetScriptPriority(2);
		if (flag)
			*flag = 1;
	}

	// Purpose: sync thread driver @0x5FC730 (2 locals,
	// AdjustStackSize(2) @0x48E6A0 in state 0; jump table
	// @0x5FD534 states 0..0x3E). States 0x3D/0x3E re-enter
	// through gate 0x3E into the sync-id dispatch; direct
	// odd states run gate(n), Helper_5FC5C0, then (when a
	// callstack was saved) gate(n+1); direct even states run
	// gate(n) only. Dispatch reads the params[4] node's
	// params[0x1D4] sync id and the params[8] node's
	// params[0x50]: a bail value (per-id table below) goes
	// straight to the tail; sync 0x11 with params[4]
	// params[0xAC] set and params[0x50] == 5 stores 2 to
	// local 0 and tails; sync 0x1D stores 0 to local 1 and
	// tails. Tail: state 0x3D, SetSleepTime(1.0f, false)
	// (@0x48F2E0). Any gate -1 pops the 2-word frame.
	static void Handler_5FC730(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		int firstGate = 0;
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			goto Dispatch;
		}
		if (state == 0x3D || state == 0x3E)
		{
			if (!gate(0x3E))
				return;
			goto Dispatch;
		}
		if (state < 1 || state > 0x3C)
		{
			popTail();
			return;
		}
		if ((state & 1) == 0)
		{
			if (!gate(state))
				return;
			goto Tail;
		}
		firstGate = state;
		goto OddPair;
	Dispatch:
		{
			Node* const param4Node = ParamNode(node, 4);
			const int syncId = (int)ParamWord(param4Node, 0x1D4);
			if (syncId == 0x1D)
			{
				thread->CurrentLocalSlot(1) = 0;
				goto Tail;
			}
			struct SyncStep { int syncId; int firstGate; int bail[3]; int bailCount; };
			static const SyncStep steps[] = {
				{ 7,    1,  { 2, 0, 0 },  1 },
				{ 2,    3,  { 1, 0, 0 },  1 },
				{ 0xD,  5,  { 2, 0, 0 },  1 },
				{ 0x12, 7,  { 5, 0, 0 },  1 },
				{ 0x11, 9,  { 4, 0, 0 },  1 },
				{ 0x1E, 11, { 2, 0, 0 },  1 },
				{ -1,   13, { -1, 0, 0 }, 1 },
				{ 0,    15, { 1, 0, 0 },  1 },
				{ 1,    17, { 2, 0, 0 },  1 },
				{ 3,    19, { 1, 0, 0 },  1 },
				{ 4,    21, { 2, 0, 0 },  1 },
				{ 5,    23, { 2, 0, 0 },  1 },
				{ 6,    25, { 2, 0, 0 },  1 },
				{ 8,    27, { 2, 0, 0 },  1 },
				{ 0xC,  29, { 0xB, 0, 0 }, 1 },
				{ 0xE,  31, { 2, 0, 0 },  1 },
				{ 0xF,  33, { 2, 4, 5 },  3 },
				{ 0x10, 35, { 2, 4, 5 },  3 },
				{ 0x13, 37, { 4, 0, 0 },  1 },
				{ 0x14, 39, { 5, 0, 0 },  1 },
				{ 0x15, 41, { 5, 0, 0 },  1 },
				{ 0x16, 43, { 5, 0, 0 },  1 },
				{ 0x17, 45, { -1, 4, 5 }, 3 },
				{ 0x18, 47, { 2, 0, 0 },  1 },
				{ 0x19, 49, { 1, 0, 0 },  1 },
				{ 0x20, 51, { 1, 0, 0 },  1 },
				{ 0x1A, 53, { 1, 0, 0 },  1 },
				{ 0x1B, 55, { 1, 0, 0 },  1 },
				{ 0x1F, 57, { 2, 0, 0 },  1 },
				{ 0x1C, 59, { -1, 0, 0 }, 1 },
			};
			const SyncStep* found = nullptr;
			for (const SyncStep& step : steps)
			{
				if (step.syncId == syncId)
				{
					found = &step;
					break;
				}
			}
			if (!found)
				goto Tail;
			const int param8Word50 = (int)ParamWord(ParamNode(node, 8), 0x50);
			for (int i = 0; i < found->bailCount; ++i)
			{
				if (param8Word50 == found->bail[i])
					goto Tail;
			}
			if (syncId == 0x11 && ParamWord(param4Node, 0xAC) != 0 && param8Word50 == 5)
			{
				thread->CurrentLocalSlot(0) = 2;
				goto Tail;
			}
			firstGate = found->firstGate;
		}
	OddPair:
		if (!gate(firstGate))
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_5FC5C0(thread, nullptr);
		if (!thread->HasSavedCallStack())
			goto Tail;
		if (!gate(firstGate + 1))
			return;
	Tail:
		thread->SetCurrentStackState(0x3D);
		thread->SetSleepTime(1.0f, false);
		return;
	}

	// Purpose: paired state for method 0x161 (@0x5FD630,
	// objdump). Runs Helper_5FC6C0(thread, &flag) on this
	// node; when the flag comes back set, StoreMethod-
	// Information (@0x48CE10, a2 = 0) from Handler_5FC530
	// to Handler_5FC730 on this node with
	// GlobalScriptsArray[361] ([0xA3BD48]). Decrease tail.
	static void State_5FD630(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int flag = 0;
		Helper_5FC6C0(thread, &flag);
		if (flag != 0)
		{
			thread->StoreMethodInformation(&Handler_5FC530, 0, &Handler_5FC730,
				node,
				(Scriptbaked*)GlobalScriptsArray[361]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_sync_ctrl", "Node", false, true);
		
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xad5, nullptr, 0);
		inst->AddMember(0x1554, (char*)"false", 0);
		//  field_60 = Handler_5FC530 (native ctor store @0x5FD6C8).
		inst->SetField60(&Handler_5FC530);

		//  Method registration extracted from native ctor
		//  @0x5FD680 (1 method; AddLocal types from the
		//  DataType globals the ctor loads:
		//  [0xA3CEB8] = tINTEGER).
		inst->AddMethod(0x161, &Handler_5FC530, &State_5FD630);

		//  Local registration (3 locals in native order).
		inst->AddLocal(&Handler_5FC530, nullptr);
		inst->AddLocal(&Handler_5FC730, tINTEGER);
		inst->AddLocal(&Handler_5FC730, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_sync_ctrl::Create();
