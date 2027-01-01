// database_mission_objective script class.
//
// Native ctor @0x6485B0 in TOD-GOG.exe (objdump): Scriptbaked ctor
// @48A530 ("database_mission_objective" @0x9C10B0, "Node" @0x9BDE64,
// 0, 0), field_60 = 0x647EA0 stored at @0x6485FB, then the 12
// AddMember calls below (unchanged), 8 AddMethod calls (@48A690;
// push order per triple is state, thread, id) all with thread proc
// 0x647EA0 -- 0x13E state 0x6484C0, 0x161 state 0x647F10, 0x261
// state 0x6483C0, 0x262 state 0x648400, 0x263 state 0x648440,
// 0x264 state 0x648480, 0x265 state 0x647F40, 0x2BE state
// 0x647F70 -- and 1 AddLocal (@48A700: type 0, proc 0x647EA0).
// Script-local helpers (cdecl (thread, buf), never registered):
// 0x647F90 (mode sender), 0x648010 (advance/notify), 0x6480D0
// (counter step); the 0x261/0x262/0x263/0x264 states are thin
// wrappers copying their argument words into a helper buffer.
// No StoreMethodInformation (@48CE10/@48CDF0) occurs in any of
// these bodies; every state ends in DecreaseStateMessageCount
// (@48CD50). All registered handlers are ported below; no stubs
// remain (the "%i" formatter @485E20 is plaintext in GOG and is
// modelled by FormatInt_485E20).
class database_mission_objective : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one raw parameter word by byte offset
	//  (0 when the node or its parameters are absent).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is
	//  zeroed first (HUD_SettingsMenu PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: format an integer with the native "%i" formatter
	//  (@485E20, called here as (fmt "%i" @0x9C10AC, tINTEGER
	//  [0xA3CEB8], value); plaintext in GOG). Returns an owned
	//  new char[] copy, paired with ReleaseFormatted_4014B0
	//  (native @4014B0 ReleaseMemory wrapper over @4778D0), the
	//  same allocation model as master_control_load_ctrl's
	//  PoolStrdup_488290. Used by Helper_6480D0's counter text
	//  sends, where the native string is freed right after the
	//  TriggerScript call.
	static uint32_t FormatInt_485E20(int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release a FormatInt_485E20 owned string (@4014B0).
	static void ReleaseFormatted_4014B0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: raw scene word at +0x5C of the current node's
	//  scene (GetScene @88C570 result), the mode flag the
	//  advance helpers branch on (== 1 selects the forced-1
	//  path; Trigger_Activate_Objective Helper_7E9330 precedent).
	static uint32_t SceneWord5C(Node* node)
	{
		Entity* const scene = node ? node->GetScene() : nullptr;
		return scene ? *(const uint32_t*)((const char*)scene + 0x5C) : 0;
	}

	//  Purpose: park thread handler @0x647EA0 (field_60; thread
	//  handler for all 8 methods and the single AddLocal proc;
	//  objdump, identical shape to HUD_mission Handler_6D8660):
	//  state 0 falls straight into the park epilogue, states 1/2
	//  pop via @48E8F0(2) when a saved callstack ref exists, any
	//  other state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement. In-game this is the idle park for a
	//  mission-objective database node between script sends.
	static void Handler_647EA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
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

		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: mode sender helper @0x647F90 (cdecl (thread, buf);
	//  called by State_6483C0 (0x261), State_6484C0 (0x13E) and
	//  Helper_6480D0's completion tail): journals _86B4B0(3) on
	//  the current node, stores buf[0] to params+0x10 (the
	//  objective mode), maps it 0->3 / 1->4 / 2->2 (any other
	//  value just returns after the store), and sends -4
	//  (@869E60) {mapped, current node} to the node at
	//  Cache params+0x254 -> params+0x1C. Only buf[0] is read.
	static void Helper_647F90(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;

		node->_86B4B0(3);
		node->m_Parameters[0x10 / sizeof(uint32_t)] = buf[0];

		uint32_t mapped = 0;
		if (buf[0] == 2)
			mapped = 2;
		else if (buf[0] == 0)
			mapped = 3;
		else if (buf[0] == 1)
			mapped = 4;
		else
			return;

		uint32_t sendBuf[2] = { mapped, (uint32_t)(uintptr_t)node };
		SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C), -4, sendBuf);
		(void)thread;
	}

	//  Purpose: advance/notify helper @0x648010 (cdecl
	//  (thread, buf); called by State_648400 (0x262) and
	//  State_6484C0 (0x13E)): when the scene word at +0x5C is 1,
	//  journals _86B4B0(1) and forces params+0x08 = 1 (flag 1);
	//  otherwise journals _86B4B0(1), sets params+0x08 = buf[0]
	//  and flags whether the previous params+0x08 was 0. Then,
	//  only when buf[1] != 0, the flag is set, params+0x08 and
	//  params+0x28 are nonzero, triggers script 0x1C9
	//  (@86A340) on Cache params+0x264 -> params+0x24 with
	//  {params+0x04, buf[2] float, Cache params+0x2F0, 1, 1} --
	//  the "objective changed" notification carrying the linked
	//  counter node and its progress amount.
	static void Helper_648010(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;

		bool flag = false;
		if (SceneWord5C(node) == 1)
		{
			node->_86B4B0(1);
			params[0x08 / sizeof(uint32_t)] = 1;
			flag = true;
		}
		else
		{
			flag = params[0x08 / sizeof(uint32_t)] == 0;
			node->_86B4B0(1);
			params[0x08 / sizeof(uint32_t)] = buf[0];
		}

		if (buf[1] == 0 || !flag)
			return;
		if (params[0x08 / sizeof(uint32_t)] == 0 || params[0x28 / sizeof(uint32_t)] == 0)
			return;

		uint32_t trigBuf[5] = {
			params[0x04 / sizeof(uint32_t)], buf[2],
			ParamWord(CacheScriptNode, 0x2F0), 1, 1
		};
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1C9, trigBuf);
		(void)thread;
	}

	//  Purpose: counter-step helper @0x6480D0 (cdecl
	//  (thread, buf); called by State_648440 (0x263, buf[0]=1)
	//  and State_648480 (0x264, buf[0]=-1)): bails immediately
	//  when params+0x08 == 0 or params+0x10 == 2. Journals
	//  _86B4B0(6), adds buf[0] to params+0x1C (the current
	//  count), clamping to [0, params+0x20] with a fresh
	//  _86B4B0(6) journal per clamp. When buf[1] != 0 and
	//  params+0x2C/params+0x14 are nonzero, polls properties
	//  0/0/1/1 on the Cache params+0x264 -> params+0x24 node
	//  (@869E80) and TriggerScript(0x46, 0xD1, {flag, "%i"})
	//  (@86A2B0) on the polled node for (0,params+0x1C),
	//  (1,params+0x20), (0,params+0x1C), (1,params+0x20),
	//  freeing each formatted string (@4014B0) and bailing when
	//  the thread gains a saved callstack ref; then triggers
	//  0x1C9 on that chain node with {params+0x14, buf[2]
	//  float, Cache params+0x2F0, 0, 1}. Completion tail
	//  (also the buf[1]/params+0x2C/params+0x14 skip path):
	//  when the scene word +0x5C != 1, params+0x1C reached
	//  params+0x20 and params+0x24 != 0, runs Helper_647F90
	//  with {2, 0, 0.0f} -- marking the objective complete.
	static void Helper_6480D0(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !buf)
			return;
		uint32_t* const params = node->m_Parameters;

		if (params[0x08 / sizeof(uint32_t)] == 0)
			return;
		if (params[0x10 / sizeof(uint32_t)] == 2)
			return;

		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] =
			(uint32_t)((int)params[0x1C / sizeof(uint32_t)] + (int)buf[0]);
		if ((int)params[0x1C / sizeof(uint32_t)] < 0)
		{
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = 0;
		}
		if ((int)params[0x1C / sizeof(uint32_t)] > (int)params[0x20 / sizeof(uint32_t)])
		{
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = params[0x20 / sizeof(uint32_t)];
		}

		if (buf[1] != 0 && params[0x2C / sizeof(uint32_t)] != 0 &&
		    params[0x14 / sizeof(uint32_t)] != 0)
		{
			auto triggerStep = [&](uint32_t propertyIndex, bool useMax, uint32_t flag) -> bool {
				uint32_t pollWord = 0;
				PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24),
				                propertyIndex, pollWord);
				//  Native re-reads the counter word after the poll.
				const int value = (int)(useMax
					? params[0x20 / sizeof(uint32_t)]
					: params[0x1C / sizeof(uint32_t)]);
				const uint32_t formatted = FormatInt_485E20(value);
				uint32_t trigBuf[2] = { flag, formatted };
				Node* const target = (Node*)(uintptr_t)pollWord;
				if (target)
					target->TriggerScript(0x46, 0xD1, (const uint8_t*)trigBuf);
				ReleaseFormatted_4014B0(formatted);
				return thread->HasCallStackRef();
			};

			if (triggerStep(0, false, 0))
				return;
			if (triggerStep(0, true, 1))
				return;
			if (triggerStep(1, false, 0))
				return;
			if (triggerStep(1, true, 1))
				return;

			uint32_t trigBuf[5] = {
				params[0x14 / sizeof(uint32_t)], buf[2],
				ParamWord(CacheScriptNode, 0x2F0), 0, 1
			};
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1C9, trigBuf);
			if (thread->HasCallStackRef())
				return;
		}

		if (SceneWord5C(node) == 1)
			return;
		if (params[0x1C / sizeof(uint32_t)] != params[0x20 / sizeof(uint32_t)])
			return;
		if (params[0x24 / sizeof(uint32_t)] == 0)
			return;

		uint32_t callBuf[3] = { 2, 0, 0 };
		ScriptThread::CurrentScriptNode = node;
		Helper_647F90(thread, callBuf);
	}

	//  Purpose: state for method 0x13E (@0x6484C0): reset/
	//  re-initialise the objective -- sends -17 {current node}
	//  (@869E60) to Cache params+0x25C, runs Helper_647F90 with
	//  {0, 1, 0.0f} (mode 0), journals _86B4B0(6), zeroes
	//  params+0x1C (the count), runs Helper_648010 with
	//  {0, 1, 0.0f}, journals _86B4B0(0xB), and clears the
	//  params+0x30 list(entity) via GlobalScriptsArray[65]
	//  PerformOperation(3). Bails to the Decrease tail whenever
	//  the thread gains a saved callstack ref.
	static void State_6484C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		uint32_t sendBuf[2] = { (uint32_t)(uintptr_t)node, 0 };
		SendScript869E60(ParamNode(CacheScriptNode, 0x25C), -17, sendBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t callBuf[3] = { 0, 1, 0 };
		ScriptThread::CurrentScriptNode = node;
		Helper_647F90(thread, callBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 0;

		ScriptThread::CurrentScriptNode = node;
		Helper_648010(thread, callBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xB);
		uint32_t listWord = params[0x30 / sizeof(uint32_t)];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
		{
			int* pp[1] = { (int*)&listWord };
			listType->PerformOperation(3, pp);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x161 (@0x647F10): sends -17
	//  {current node} (@869E60) to the Cache params+0x25C node,
	//  then Decreases. Announces this database node to the
	//  mission controller.
	static void State_647F10(ScriptThread* thread, void*)
	{
		uint32_t sendBuf[1] = { (uint32_t)(uintptr_t)ScriptThread::CurrentScriptNode };
		SendScript869E60(ParamNode(CacheScriptNode, 0x25C), -17, sendBuf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x261 (@0x6483C0): copies the
	//  three argument words {mode, notify flag, float} and runs
	//  the mode sender Helper_647F90, then Decreases.
	static void State_6483C0(ScriptThread* thread, void* args)
	{
		uint32_t buf[3] = {};
		if (args)
			std::memcpy(buf, args, sizeof(buf));
		Helper_647F90(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x262 (@0x648400): copies the
	//  three argument words {value, notify flag, float} and
	//  runs the advance helper Helper_648010, then Decreases.
	static void State_648400(ScriptThread* thread, void* args)
	{
		uint32_t buf[3] = {};
		if (args)
			std::memcpy(buf, args, sizeof(buf));
		Helper_648010(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x263 (@0x648440): builds
	//  {+1, arg0, arg1 float} from the two argument words and
	//  runs the counter-step helper Helper_6480D0 (increment),
	//  then Decreases.
	static void State_648440(ScriptThread* thread, void* args)
	{
		uint32_t inBuf[2] = {};
		if (args)
			std::memcpy(inBuf, args, sizeof(inBuf));
		uint32_t buf[3] = { 1, inBuf[0], inBuf[1] };
		Helper_6480D0(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x264 (@0x648480): builds
	//  {-1, arg0, arg1 float} from the two argument words and
	//  runs the counter-step helper Helper_6480D0 (decrement),
	//  then Decreases.
	static void State_648480(ScriptThread* thread, void* args)
	{
		uint32_t inBuf[2] = {};
		if (args)
			std::memcpy(inBuf, args, sizeof(inBuf));
		uint32_t buf[3] = { 0xFFFFFFFFu, inBuf[0], inBuf[1] };
		Helper_6480D0(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x265 (@0x647F40): journals
	//  _86B4B0(6) on the current node, zeroes params+0x1C (the
	//  count), then Decreases.
	static void State_647F40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(6);
			if (node->m_Parameters)
				node->m_Parameters[0x1C / sizeof(uint32_t)] = 0;
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x2BE (@0x647F70): triggers
	//  global script 0x13E (@86A340, null args) on the current
	//  node -- the full reset in State_6484C0 -- then Decreases.
	static void State_647F70(ScriptThread* thread, void*)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
			node->TriggerGlobalScript(0x13E, nullptr);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_mission_objective", "Node", false, false);
		
		inst->AddMember(0x1054, (char*)"0", 0);
		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0x1055, (char*)"false", 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0x1057, nullptr, 0);
		inst->AddMember(0x1464, (char*)"true", 0);
		inst->AddMember(0x7d2, (char*)"0", 0);
		inst->AddMember(0x1056, (char*)"3", 0);
		inst->AddMember(0x1465, (char*)"true", 0);
		inst->AddMember(0x1347, (char*)"true", 0);
		inst->AddMember(0x1346, (char*)"true", 0);
		inst->AddMember(0x8c9, nullptr, 0);

		//  Native ctor @0x6485B0: field_60 = 0x647EA0; AddMethod
		//  (@48A690, state/thread/id) in native order below, all
		//  thread 0x647EA0; AddLocal (@48A700, type 0, proc
		//  0x647EA0) x1.
		inst->SetField60(&Handler_647EA0);
		inst->AddMethod(0x13e, &Handler_647EA0, &State_6484C0);
		inst->AddMethod(0x161, &Handler_647EA0, &State_647F10);
		inst->AddMethod(0x261, &Handler_647EA0, &State_6483C0);
		inst->AddMethod(0x262, &Handler_647EA0, &State_648400);
		inst->AddMethod(0x263, &Handler_647EA0, &State_648440);
		inst->AddMethod(0x264, &Handler_647EA0, &State_648480);
		inst->AddMethod(0x265, &Handler_647EA0, &State_647F40);
		inst->AddMethod(0x2be, &Handler_647EA0, &State_647F70);
		inst->AddLocal(&Handler_647EA0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_objective::Create();
