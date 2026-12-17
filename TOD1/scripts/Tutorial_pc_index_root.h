// Tutorial_pc_index_root script class. Native ctor @0x801F40: Scriptbaked
// ctor 0x48A530 ("Tutorial_pc_index_root", "Node", 0, 0),
// field_60 = 0x801DA0, 2 AddMember calls (native order),
// 1 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x801DA0, state 0x801F20
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x801DA0.
class Tutorial_pc_index_root : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x801DA0 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
	{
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

	//  Purpose: park field_60 and thread handler and local proc @0x801DA0 (methods 0x13a). Native body is the shared park shape; body in ParkHandler.
	static void Handler_801DA0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: paired state for method 0x13A (@0x801F20,
	//  objdump): runs Helper_801E10(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_801F20(ScriptThread* thread, void*)
	{
		Helper_801E10(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: generic no-op placeholder kept from the scaffold.
	//  It has no call site in this file, so no native helper can be
	//  identified for it; left as-is (removing it would be an
	//  unrelated change and implementing it would be guesswork).
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: script-local helper @0x801E10 (called by
	//  State_801F20 with (thread, 0); the second native argument is
	//  never read). Walks this node's children (m_FirstChild @+0x44,
	//  m_NextSibling @+0x34) and, for each child that has the Cache
	//  params+0x1D0 property id (HasPropertyId @0x86A130) and whose
	//  property 0 (poll @0x869E80) is not -1, journals 1 (@0x86B4B0)
	//  and pushes the polled property-0 word onto the integer list
	//  (GlobalScriptsArray[216]) held at this node's params+0x08
	//  (op 9). Then fires global script 0x230 (@0x86A340) on the
	//  Cache params+0x264 node's params+0x48 node with
	//  {CurrentScriptNode, propertyId} and, when the thread has no
	//  saved callstack ref ([thread+0x3C] == 0), journals 1 and
	//  clears that list (op 3).
	static void Helper_801E10(ScriptThread* thread)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		if (!current || !current->m_Parameters)
			return;
		uint32_t* const parameters = current->m_Parameters;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];

		for (Node* child = current->m_FirstChild; child != nullptr;
		     child = child->m_NextSibling)
		{
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x1D0)};
			child->HasPropertyId(ga);
			if (!ga[0])
				continue;

			uint32_t value = 0;
			PollWord_869E80(child, 0, value);
			if ((int)value == -1)
				continue;

			current->_86B4B0(1);
			PollWord_869E80(child, 0, value);
			if (list216)
			{
				//  Native op9 buffer: the element word, then the list
				//  handle word at params+0x08 (ListType case 9 reads
				//  the handle word at p[1]).
				int* pp[2] = {(int*)(uintptr_t)value,
				              (int*)&parameters[2]};
				list216->PerformOperation(9, pp);
			}
		}

		//  Native writes the property word into the args array only
		//  inside the child loop (so it is uninitialised when there is
		//  no child); the port passes the same id deterministically.
		uint32_t args[2] = {
			(uint32_t)(uintptr_t)current,
			ParamWord(CacheScriptNode, 0x1D0)
		};
		Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48),
		           0x230, args);

		if (thread && !thread->HasCallStackRef())
		{
			current->_86B4B0(1);
			if (list216)
			{
				int* pp[1] = {(int*)&parameters[2]};
				list216->PerformOperation(3, pp);
			}
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Tutorial_pc_index_root", "Node", false, false);

		//  *(inst+0x60) = 0x801DA0 (native ctor).
		inst->SetField60(&Handler_801DA0);

		inst->AddMember(0x87e, (char*)"1", 0);
		inst->AddMember(0x884, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_801DA0, &State_801F20);

		inst->AddLocal(&Handler_801DA0, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Tutorial_pc_index_root::Create();
