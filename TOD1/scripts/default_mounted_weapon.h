//  Ported native script class default_mounted_weapon (Model parent):
//    ctor @0x664010 (field_60 = Handler_65FC00); members 38,
//    methods 18, locals 17, distinct bodies 23, plus the
//    unregistered callee sub-bodies Local_65FF30 (@0x65FF30),
//    Helper_660040 (@0x660040), Helper_660620 (@0x660620),
//    Helper_661660 (@0x661660) and Helper_6634C0 (@0x6634C0).
//  Purpose: a turret/mounted weapon that tracks an aim target:
//  Handler_661A50 is its main aiming thread (records slew
//  velocity, triggers 0x267/0x298/0x420/0x21B and the 0xD7
//  spread shot), Handler_662400 sweeps the quad-tree query
//  list for a valid target entity, and the paired states
//  install/uninstall those threads, capture the target node
//  (params+0x3C) and solve the aim angles (params+0x48).
class default_mounted_weapon : public Scriptbaked
{
public:
	//  Purpose: read a parameters word at a byte offset (port guard).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = value;
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		float value; std::memcpy(&value, &bits, sizeof(value)); return value;
	}
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		uint32_t bits; std::memcpy(&bits, &value, sizeof(bits));
		SetParamWord(node, byteOffset, bits);
	}
	//  Purpose: Node* at a parameters byte offset; nullptr when the
	//  slot holds no plausible node pointer (weapon_effects_ctrl copy).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}
	//  Purpose: poll one entity property word (@0x869E80 thunk).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}
	static void PollWord869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		PollWord_869E80(node, propertyIndex, out);
	}
	//  Purpose: read a script-entity property (@0x86A6A0); out zeroed.
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	static float PollFloat_86A6A0(Node* node, int propertyId)
	{
		uint32_t bits = 0;
		PollWord_86A6A0(node, propertyId, bits);
		float value; std::memcpy(&value, &bits, sizeof(value)); return value;
	}
	//  Purpose: TriggerGlobalScript (@0x86A340) with null guard.
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}
	//  Purpose: direct script send (@0x869E60 thunk).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	//  Purpose: AddScriptProperty (@0x869EA0) storing one dword.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
	}
	//  Purpose: element of a params list chain: base = *(*(list+4)+4),
	//  element = *(base + (typeSize*index)*4) (weapon_effects_ctrl copy).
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
	static uint32_t ListBase(uint32_t listWord)
	{
		if (!listWord || listWord < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(mid + 4);
	}
	static uint32_t StructWord(const uint32_t structPtr, const int byteOffset)
	{
		return structPtr >= 0x1000000 ? *(const uint32_t*)(uintptr_t)(structPtr + byteOffset) : 0;
	}
	//  Purpose: gated pop gate: HasCallStackRef ? PopFromStackAndSetCurrent(k) : 0.
	static int GatePop(ScriptThread* thread, int k)
	{
		return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(k) : 0;
	}
	//  Purpose: park tail (native 0x65FC30 block): current=1, sleeping,
	//  scene-time read, sleep-until -1 (HUD_countdown ParkTail shape).
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}
	//  Purpose: find a child node by name (@0x88EB60 FindNode_Impl)
	//  under `parent`; returns found word or 0.
	static uint32_t FindChild(Node* parent, const char* name)
	{
		uint32_t found = 0;
		if (parent)
		{
			int args[2] = { 0, (int)(uintptr_t)name };
			parent->FindNode_Impl(args);
			found = (uint32_t)args[0];
		}
		return found;
	}
	static float* Vec3At(Node* node, int byteOffset)
	{
		return node && node->m_Parameters
			? reinterpret_cast<float*>(&node->m_Parameters[byteOffset / sizeof(uint32_t)]) : nullptr;
	}
	static void CopyVec3Store(float* dst, const float* src)
	{
		if (dst && src) { dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; }
	}

	//  Purpose: park thread handler @0x65FC00 (field_60; thread handler
	//  for methods 0x13A/0x13B/0x13C): state 0 parks, states 1/2 gated
	//  pop(2) (-1 release, 1 return), default release (objdump).
	static void Handler_65FC00(ScriptThread* thread)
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
				if (result == -1) { thread->PopFromCallstack(); return; }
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

	//  Purpose: unregistered local @0x65FF30 (cdecl (thread, uint32_t* out);
	//  called by Handler_661A50 gates 0/14): resolves the current aim
	//  target node. params+0xA0 cached wins; params+0x3C target's
	//  Cache params+0xC8 property must exist (HasPropertyId @0x86A130);
	//  polls prop 6 on it, optionally triggers 0x2D1 {360.0f, params+0x64}
	//  and 0x2DA {params+0xBC} on the poll node (reading prop 0xA13),
	//  then polls prop 9 into *out. Saved-callstack bails leave *out
	//  unwritten (objdump; buf layouts reconstructed as noted).
	static void Local_65FF30(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		const uint32_t cached = ParamWord(node, 0xA0);
		if (cached != 0)
		{
			*out = cached;
			return;
		}
		uint32_t result = 0;
		Node* const target = ParamNode(node, 0x3C);
		if (!target)
		{
			*out = 0;
			return;
		}
		{
			int hasArgs[2] = { 0, (int)ParamWord(CacheScriptNode, 0xC8) };
			((Entity*)target)->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
			{
				*out = 0;
				return;
			}
		}
		uint32_t poll6 = 0;
		PollWord_869E80(target, 6, poll6);
		Node* const pollNode = (Node*)(uintptr_t)poll6;
		{
			const uint32_t buf360 = 0x43B40000u;
			uint32_t trigBuf[2] = { buf360, ParamWord(node, 0x64) };
			Trig86A340(pollNode, 0x2D1, trigBuf);
		}
		if (thread->HasCallStackRef())
			return;
		uint32_t propA13 = 0;
		PollWord_86A6A0(pollNode, 0xA13, propA13);
		if (propA13 == 0)
		{
			*out = 0;
			return;
		}
		{
			uint32_t trigBuf[1] = { ParamWord(node, 0xBC) };
			Trig86A340(pollNode, 0x2DA, trigBuf);
		}
		if (thread->HasCallStackRef())
			return;
		PollWord_869E80(pollNode, 9, result);
		*out = result;
	}

	//  Purpose: unregistered helper @0x661660 (cdecl (thread, uint32_t* out);
	//  called by State_661860): initialises the mounted weapon's joints:
	//  FindNode "CameraCtrl" -> params+0x14 (params+0x0C = 4), sets the
	//  node Disable-adjacent flag via SetFlags(flags+2) when bit 1 is
	//  clear, zeroes params+0x3C/0x7C..0x84, finds "Joint_Horisontal"
	//  -> params+0x30 and "Joint_Vertical01" -> params+0x34, copies the
	//  node's GetOrient quat into params+0x88, finds "Left_Muzzle"/
	//  "Right_Muzzle" under params+0x34 -> params+0x40/+0x44 and
	//  "ActivationBox" -> params+0x18. Journals 0/2/0xC/0x1A/9/0xA/0x1B/
	//  0xD/0xE/3; saved-callstack bails leave *out unwritten; *out = 1
	//  on completion (objdump).
	static void Helper_661660(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		node->_86B4B0(0);
		SetParamWord(node, 0x0C, 4);
		SetParamWord(node, 0x14, FindChild(node, "CameraCtrl"));
		node->_86B4B0(2);
		if (thread->HasCallStackRef())
			return;
		{
			const uint32_t flags = node->m_Flags.m_Flags & 0xFFF;
			if (((flags >> 1) & 1) == 0)
				node->SetFlags((int)(flags + 2));
		}
		node->_86B4B0(0xC);
		node->_86B4B0(0x1A);
		SetParamWord(node, 0x3C, 0);
		SetParamWord(node, 0x7C, 0);
		SetParamWord(node, 0x80, 0);
		SetParamWord(node, 0x84, 0);
		SetParamWord(node, 0x30, FindChild(node, "Joint_Horisontal"));
		node->_86B4B0(9);
		if (thread->HasCallStackRef())
			return;
		SetParamWord(node, 0x34, FindChild(node, "Joint_Vertical01"));
		node->_86B4B0(0xA);
		if (thread->HasCallStackRef())
			return;
		{
			Orientation quat;
			node->GetOrient(quat);
			node->_86B4B0(0x1B);
			SetParamWord(node, 0x88, *(const uint32_t*)&quat.w);
			SetParamWord(node, 0x8C, *(const uint32_t*)&quat.x);
			SetParamWord(node, 0x90, *(const uint32_t*)&quat.y);
			SetParamWord(node, 0x94, *(const uint32_t*)&quat.z);
		}
		SetParamWord(node, 0x40, FindChild(ParamNode(node, 0x34), "Left_Muzzle"));
		node->_86B4B0(0xD);
		if (thread->HasCallStackRef())
			return;
		SetParamWord(node, 0x44, FindChild(ParamNode(node, 0x34), "Right_Muzzle"));
		node->_86B4B0(0xE);
		if (thread->HasCallStackRef())
			return;
		SetParamWord(node, 0x18, FindChild(node, "ActivationBox"));
		node->_86B4B0(3);
		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: paired state for method 0x13C (@0x65FC70, objdump):
	//  resolves params+0x3C, then params+0xA0, then params+0xBC through
	//  the tagged-for-unload pair helper under CommonScriptNode
	//  (journals 0xC/0x1E/0x23 on the current node between slots),
	//  bailing to the Decrease tail when a slot resolves non-zero or
	//  the thread gains a saved callstack ref.
	static void State_65FC70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t pair[2] = { 0, ParamWord(node, 0x3C) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0xC);
		SetParamWord(node, 0x3C, pair[0]);
		if (ParamWord(node, 0x3C) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pair[0] = 0;
		pair[1] = ParamWord(node, 0xA0);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0x1E);
		SetParamWord(node, 0xA0, pair[0]);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pair[0] = 0;
		pair[1] = ParamWord(node, 0xBC);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0x23);
		SetParamWord(node, 0xBC, pair[0]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x661860, objdump):
	//  deg->rad converts params+0x1C (360.0 sentinel -> -1.0f speed)
	//  into params+0x9C and params+0x20 into params+0x98 (journals
	//  0x1D/0x1C), runs Helper_661660, then Decreases.
	static void State_661860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const float fullTurn = 360.0f;
		const float f1c = ParamFloat(node, 0x1C);
		float speed;
		node->_86B4B0(0x1D);
		if (f1c == fullTurn)
			speed = -1.0f;
		else
			speed = f1c * (1.0f / 360.0f) * 3.1415927410125732f;
		node->_86B4B0(0x1C);
		SetParamFloat(node, 0x9C, speed);
		SetParamFloat(node, 0x98, ParamFloat(node, 0x20) * (1.0f / 360.0f) * 3.1415927410125732f);
		uint32_t outWord = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_661660(thread, &outWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x661900 (thread/local for method 0x4D8
	//  and a registered local; objdump): state 0 adjusts the stack by
	//  10, writes the identity quat {0,0,0,1} into slot 0 and parks;
	//  states 1/2 gated pop(2) (-1 release dec10 + pop, 1 return),
	//  default release dec10 + pop.
	static void Handler_661900(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto releaseDec10 = [&]() {
			for (int i = 0; i < 10; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(10);
			{
				const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
				thread->StackSlotAt(slotOffset + 0) = 0;
				thread->StackSlotAt(slotOffset + 1) = 0;
				thread->StackSlotAt(slotOffset + 2) = 0;
				thread->StackSlotAt(slotOffset + 3) = 0x3F800000;
			}
			ParkTail(thread);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1) { releaseDec10(); return; }
				if (result == 1)
					return;
			}
			ParkTail(thread);
			return;
		default:
			releaseDec10();
			return;
		}
	}

	//  Purpose: paired state for method 0x4D8 (@0x661A00, objdump):
	//  journals 0xC, triggers 0x267 {0} on the current node, clears
	//  params+0x3C, and when the thread has no saved callstack ref
	//  installs (Handler_661900, -1, nullptr) via @0x48CDF0; Decrease.
	static void State_661A00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xC);
			uint32_t trigBuf[1] = { 0 };
			node->TriggerGlobalScript(0x267, trigBuf);
			if (node->m_Parameters)
				node->m_Parameters[0x3C / sizeof(uint32_t)] = 0;
		}
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_661900, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x663BC0 (thread/local for methods
	//  0x19F/0x21C; objdump): state 0 journals 0xC on the stack-element
	//  node, zeroes params+0x3C, installs (Handler_663BC0, -1,
	//  Handler_662400) on GlobalScriptsArray[195] (@0xA3BAB0) via
	//  @0x48CDF0, then gated pop(1): -1 release, 1 return, else
	//  release; default state releases directly.
	static void Handler_663BC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (node)
			{
				node->_86B4B0(0xC);
				SetParamWord(node, 0x3C, 0);
			}
			thread->StoreMethodInformation(&Handler_663BC0, -1, &Handler_662400,
				node, (Scriptbaked*)GlobalScriptsArray[195]);
			[[fallthrough]];
		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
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

	//  Purpose: paired state for method 0x21C (@0x663C40, objdump):
	//  installs (Handler_663BC0, -1, Handler_662400) on
	//  GlobalScriptsArray[195] via @0x48CDF0; Decrease.
	static void State_663C40(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_663BC0, -1, &Handler_662400,
			ScriptThread::CurrentScriptNode, (Scriptbaked*)GlobalScriptsArray[195]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21D (@0x663F70, objdump):
	//  installs (Handler_662400, -1, Handler_663BC0) on
	//  GlobalScriptsArray[195] via @0x48CDF0; Decrease.
	static void State_663F70(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_662400, -1, &Handler_663BC0,
			ScriptThread::CurrentScriptNode, (Scriptbaked*)GlobalScriptsArray[195]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired states for methods 0x233/0x51D (@0x663420/
	//  @0x6633F0, objdump; identical bodies): journal 0x1E on the
	//  current node, store *args word into params+0xA0; Decrease.
	static void State_663420(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1E);
		SetParamWord(node, 0xA0, args ? *(const uint32_t*)args : 0);
		thread->DecreaseStateMessageCount();
	}
	static void State_6633F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1E);
		SetParamWord(node, 0xA0, args ? *(const uint32_t*)args : 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4D8 (@0x6623B0, objdump):
	//  journals 0xC, triggers 0x267 {0} on the current node, clears
	//  params+0x3C, and when no saved callstack ref installs
	//  (Handler_661A50, -1, nullptr) via @0x48CDF0; Decrease.
	static void State_6623B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xC);
			uint32_t trigBuf[1] = { 0 };
			node->TriggerGlobalScript(0x267, trigBuf);
			if (node->m_Parameters)
				node->m_Parameters[0x3C / sizeof(uint32_t)] = 0;
		}
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_661A50, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x267 (@0x6633A0, objdump):
	//  triggers 0x4EB {0} on the params+0x40 node and (when no saved
	//  callstack ref) on the params+0x44 node; Decrease.
	static void State_6633A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t trigBuf[1] = { 0 };
		if (Node* const target40 = ParamNode(node, 0x40))
		{
			target40->TriggerGlobalScript(0x4EB, trigBuf);
			if (!thread->HasCallStackRef())
			{
				if (Node* const target44 = ParamNode(node, 0x44))
					target44->TriggerGlobalScript(0x4EB, trigBuf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x298 (@0x663310, objdump):
	//  when params+0x3C is the Common params+0x84 player node, triggers
	//  0x497 {0} on the Cache params+0x264 -> params+0x10 node; then
	//  (saved-gated) triggers 0x4F3 {0} on the params+0x40 node and on
	//  the params+0x44 node; Decrease.
	static void State_663310(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t trigBuf[1] = { 0 };
		if (ParamWord(node, 0x3C) == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const trigNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			Trig86A340(trigNode, 0x497, trigBuf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (Node* const target40 = ParamNode(node, 0x40))
		{
			target40->TriggerGlobalScript(0x4F3, trigBuf);
			if (!thread->HasCallStackRef())
			{
				if (Node* const target44 = ParamNode(node, 0x44))
					target44->TriggerGlobalScript(0x4F3, trigBuf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x320 (@0x663450, objdump):
	//  journals 0xC, stores *args into params+0x3C; installs
	//  (Handler_662400, 0, Handler_661900) when the stored word is the
	//  Common params+0x84 player node, else (Handler_662400, 0,
	//  Handler_661A50), on GlobalScriptsArray[195] via @0x48CE10;
	//  Decrease.
	static void State_663450(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xC);
		const uint32_t stored = args ? *(const uint32_t*)args : 0;
		SetParamWord(node, 0x3C, stored);
		if (stored == ParamWord(CommonScriptNode, 0x84))
			thread->StoreMethodInformation(&Handler_662400, 0, &Handler_661900,
				node, (Scriptbaked*)GlobalScriptsArray[195]);
		else
			thread->StoreMethodInformation(&Handler_662400, 0, &Handler_661A50,
				node, (Scriptbaked*)GlobalScriptsArray[195]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered helper @0x660040 (cdecl (thread, 0); called
	//  by State_662DB0 and Handler_661A50 gate 7): solves the aim
	//  elevation/azimuth from the params+0x48 aim point relative to the
	//  params+0x34 muzzle world position. Converts the offset to the
	//  node's local direction (ConvertDirectionFromWorldSpace @88CA20),
	//  normalises it, takes acos(dir.(0,0,1)) (negated when dir.x > 0)
	//  and -asin(normalised dir.y component), zeroes params+0x7C..0x84
	//  under journal 0x1A, triggers 0x90 on the current node and (when
	//  no saved callstack ref) 0x41F, both with the elevation word
	//  (objdump reconstruction of the dense SSE/x87 shuffling).
	static void Helper_660040(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Vector4f relPos;
		if (Node* const muzzle = ParamNode(node, 0x34))
			muzzle->GetWorldPos(relPos);
		if (thread->HasCallStackRef())
			return;
		float dirX = ParamFloat(node, 0x48) - relPos.x;
		float dirY = ParamFloat(node, 0x4C) - relPos.y;
		float dirZ = ParamFloat(node, 0x50) - relPos.z;
		{
			int conv[4] = {
				(int)*(const uint32_t*)&dirX, (int)*(const uint32_t*)&dirY,
				(int)*(const uint32_t*)&dirZ, 0 };
			node->ConvertDirectionFromWorldSpace(conv);
			dirX = *(const float*)&conv[0];
			dirY = *(const float*)&conv[1];
			dirZ = *(const float*)&conv[2];
		}
		if (thread->HasCallStackRef())
			return;
		const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			dirX *= inv;
			dirY *= inv;
			dirZ *= inv;
		}
		//  acos of the z component (dot with (0,0,1)); negated when
		//  the native comparison (0 < dir.x) holds.
		float angle = acosf(dirZ);
		if (dirX > 0.0f)
			angle = -dirX;
		const float len2b = dirX * dirX + dirY * dirY + dirZ * dirZ;
		float elev = angle;
		if (len2b != 0.0f)
			elev = -asinf(dirY / sqrtf(len2b));
		node->_86B4B0(0x1A);
		SetParamFloat(node, 0x7C, 0.0f);
		SetParamFloat(node, 0x80, 0.0f);
		SetParamFloat(node, 0x84, 0.0f);
		{
			uint32_t trigBuf[1];
			std::memcpy(&trigBuf[0], &elev, sizeof(elev));
			Trig86A340(node, 0x90, trigBuf);
		}
		if (thread->HasCallStackRef())
			return;
		{
			uint32_t trigBuf[1];
			std::memcpy(&trigBuf[0], &elev, sizeof(elev));
			Trig86A340(node, 0x41F, trigBuf);
		}
	}

	//  Purpose: unregistered helper @0x660620 (cdecl (thread, float* out);
	//  called by Handler_661A50 gate 6): mounted-weapon sway step.
	//  Target point = world position of the params+0xBC node when the
	//  Cache params+0xE8 property exists on it (through its prop 0x69F
	//  node) else its own world position. Random offsets
	//  {(r0-0.5)*0.5, (r1-0.4)*2, (r2-0.5)*0.5} (Rand_number @0x484FA0)
	//  and the normalised (target - params+0x48) direction (scaled by
	//  15 * Scene::TimePassed) drive params+0xAC velocity, damped by
	//  (1 - TimePassed*0.7); params+0x48 blends toward params+0xAC.
	//  When the blended point ends farther from the target than
	//  params+0xAC*0.2*dt it is pulled back; each component wraps by
	//  +-1 when it drifts more than 1 from the target. Marker 0x22 sets
	//  params+0xB8 = 1 when |target.x - out.x| >= 1 and
	//  |target.z - out.z| >= 1 (else 0). Writes *out = blended point
	//  (objdump reconstruction of the dense SSE shuffling).
	static void Helper_660620(ScriptThread* thread, float* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		float* const vel = Vec3At(node, 0xAC);
		float savedVel[3] = { vel ? vel[0] : 0.0f, vel ? vel[1] : 0.0f, vel ? vel[2] : 0.0f };
		Vector4f targetWp;
		{
			Node* const targetNode = ParamNode(node, 0xBC);
			int hasArgs[2] = { 0, (int)ParamWord(CacheScriptNode, 0xE8) };
			if (targetNode)
				((Entity*)targetNode)->HasPropertyId(hasArgs);
			if (hasArgs[0] != 0)
			{
				uint32_t prop69F = 0;
				PollWord_86A6A0(targetNode, 0x69F, prop69F);
				if (Node* const wpNode = (Node*)(uintptr_t)prop69F)
					wpNode->GetWorldPos(targetWp);
			}
			else if (targetNode)
				targetNode->GetWorldPos(targetWp);
		}
		if (thread->HasCallStackRef())
			return;
		float randA = 0.0f, randB = 0.0f, randC = 0.0f;
		if (tBuiltin)
		{
			tBuiltin->Rand_number(&randA);
			tBuiltin->Rand_number(&randB);
			tBuiltin->Rand_number(&randC);
		}
		const float offX = (randA - 0.5f) * 0.5f;
		const float offY = (randB - 0.4f) * 2.0f;
		const float offZ = (randC - 0.5f) * 0.5f;
		const float dt = Scene::TimePassed;
		float dirX = targetWp.x - ParamFloat(node, 0x48);
		float dirY = targetWp.y - ParamFloat(node, 0x4C);
		float dirZ = targetWp.z - ParamFloat(node, 0x50);
		{
			const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dirX *= inv; dirY *= inv; dirZ *= inv;
			}
		}
		dirX *= 15.0f; dirY *= 15.0f; dirZ *= 15.0f;
		node->_86B4B0(0x21);
		if (vel)
		{
			const float damp = 1.0f - dt * 0.7f;
			vel[0] *= damp; vel[1] *= damp; vel[2] *= damp;
		}
		node->_86B4B0(0x21);
		float point[3];
		point[0] = ParamFloat(node, 0x48) + offX * 15.0f * dt + dirX * dt + (vel ? vel[0] : 0.0f);
		point[1] = ParamFloat(node, 0x4C) + offY * 15.0f * dt + dirY * dt + (vel ? vel[1] : 0.0f);
		point[2] = ParamFloat(node, 0x50) + offZ * 15.0f * dt + dirZ * dt + (vel ? vel[2] : 0.0f);
		if (vel)
		{
			vel[0] = point[0]; vel[1] = point[1]; vel[2] = point[2];
		}
		float blended[3];
		blended[0] = ParamFloat(node, 0x48) * dt + savedVel[0];
		blended[1] = ParamFloat(node, 0x4C) * dt + savedVel[1];
		blended[2] = ParamFloat(node, 0x50) * dt + savedVel[2];
		{
			const float dOld = (targetWp.x - blended[0]) * (targetWp.x - blended[0])
				+ (targetWp.y - blended[1]) * (targetWp.y - blended[1])
				+ (targetWp.z - blended[2]) * (targetWp.z - blended[2]);
			const float dNew = (savedVel[0] - point[0]) * (savedVel[0] - point[0])
				+ (savedVel[1] - point[1]) * (savedVel[1] - point[1])
				+ (savedVel[2] - point[2]) * (savedVel[2] - point[2]);
			if (dNew > dOld)
			{
				blended[0] = savedVel[0] * 0.2f * dt;
				blended[1] = savedVel[1] * 0.2f * dt;
				blended[2] = savedVel[2] * 0.2f * dt;
			}
		}
		if (fabsf(targetWp.x - blended[0]) > 1.0f)
		{
			if (blended[1] > targetWp.y)
				blended[1] -= 1.0f;
			else
				blended[1] += 1.0f;
		}
		if (fabsf(targetWp.y - blended[1]) > 1.0f)
		{
			if (blended[2] > targetWp.z)
				blended[2] -= 1.0f;
			else
				blended[2] += 1.0f;
		}
		{
			const bool far = fabsf(targetWp.x - blended[0]) >= 1.0f
				&& fabsf(targetWp.z - blended[2]) >= 1.0f;
			node->_86B4B0(0x22);
			SetParamWord(node, 0xB8, far ? 1 : 0);
		}
		out[0] = blended[0];
		out[1] = blended[1];
		out[2] = blended[2];
	}

	//  Purpose: unregistered helper @0x6634C0 (cdecl (thread, uint32_t* out);
	//  called by State_663FA0): weapon-data copy helper. Resolves the
	//  params+0x24-named node in the node's scene into params+0xA0 when
	//  the tSTRING op-2 gate on it is non-zero; copies the Cache
	//  params+0x3C0 list element at params+0x10 (stored to params+0x38)
	//  properties 0x1D9/0x1152/0x111F/0x1153/0xF5D/0xC7C/0xA2C into
	//  params+0x58/0x68/0x6C/0x70/0x5C/0x60/0x64 (journals 0x11/0x15/
	//  0x16/0x17/0x12/0x13/0x14). When params+0x40 exists, writes the
	//  inverted (60/prop) 0x1256..0x125A values and copies props
	//  0xE4D/0x112C/0x1130/0x1132/0x1134 onto it (ports 5/7/0xC/0xE/0xF/
	//  0x10/0x12/0x14/0x16/0x17); when params+0x44 also exists, copies
	//  the same ports/properties from params+0x40 onto it. Finally
	//  resolves the "Weapons" -> "AAChainGun" (params+0x10 == 0) or
	//  "Default" child into params+0x74 and its "Fire" child into
	//  params+0x78 (journal 0x18/0x19); *out = 1 (objdump).
	static void Helper_6634C0(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		node->_86B4B0(6);
		{
			int strBuf[3] = { 0, (int)(uintptr_t)"", (int)ParamWord(node, 0x24) };
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(6);
				SetParamWord(node, 0xA0,
					FindChild((Node*)scene, (const char*)(uintptr_t)ParamWord(node, 0x24)));
				if (thread->HasCallStackRef())
					return;
			}
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD0);
		node->_86B4B0(0xB);
		Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3C0),
			(int32_t)ParamWord(node, 0x10), (DataType*)GlobalScriptsArray[65]);
		SetParamWord(node, 0x38, (uint32_t)(uintptr_t)elem);
		PollFloat_86A6A0(elem, 0x1134);
		node->_86B4B0(0x11);
		SetParamWord(node, 0x58, [&]() { uint32_t v = 0; PollWord_86A6A0(elem, 0x1D9, v); return v; }());
		node->_86B4B0(0x15);
		SetParamFloat(node, 0x68, PollFloat_86A6A0(elem, 0x1152));
		node->_86B4B0(0x16);
		SetParamFloat(node, 0x6C, PollFloat_86A6A0(elem, 0x111F));
		node->_86B4B0(0x17);
		SetParamFloat(node, 0x70, PollFloat_86A6A0(elem, 0x1153));
		node->_86B4B0(0x12);
		SetParamFloat(node, 0x5C, PollFloat_86A6A0(elem, 0xF5D));
		node->_86B4B0(0x13);
		SetParamFloat(node, 0x60, PollFloat_86A6A0(elem, 0xC7C));
		node->_86B4B0(0x14);
		SetParamFloat(node, 0x64, PollFloat_86A6A0(elem, 0xA2C));
		Node* const node40 = ParamNode(node, 0x40);
		if (node40)
		{
			auto inverted = [&](int propId) -> float {
				return 60.0f / PollFloat_86A6A0(elem, propId);
			};
			auto setFloatBits = [&](Node* target, uint32_t propId, float value) {
				uint32_t bits; std::memcpy(&bits, &value, sizeof(bits));
				AddProp869EA0(target, propId, (int)bits);
			};
			setFloatBits(node40, 5, inverted(0x1256));
			uint32_t poll5 = 0;
			PollWord_869E80(node40, 5, poll5);
			AddProp869EA0(node40, 7, (int)poll5);
			{
				uint32_t v = 0;
				PollWord_86A6A0(elem, 0x1257, v);
				float f; std::memcpy(&f, &v, sizeof(f));
				f = 60.0f / f;
				std::memcpy(&v, &f, sizeof(f));
				node40->CallPropertySetter(0xE4D, &v);
			}
			uint32_t readE4D = 0;
			PollWord_86A6A0(node40, 0xE4D, readE4D);
			AddProp869EA0(node40, 0xC, (int)readE4D);
			uint32_t prop112C = 0;
			PollWord_86A6A0(elem, 0x112C, prop112C);
			node40->CallPropertySetter(0x112C, &prop112C);
			AddProp869EA0(node40, 0xE, 0);
			setFloatBits(node40, 0xF, inverted(0x1258));
			uint32_t pollF = 0;
			PollWord_869E80(node40, 0xF, pollF);
			AddProp869EA0(node40, 0x10, (int)pollF);
			uint32_t prop1130 = 0;
			PollWord_86A6A0(elem, 0x1130, prop1130);
			node40->CallPropertySetter(0x1130, &prop1130);
			{
				float zero = 0.0f;
				AddProp869EA0(node40, 0x12, *(const int*)&zero);
			}
			{
				uint32_t v = 0;
				PollWord_86A6A0(elem, 0x1259, v);
				float f; std::memcpy(&f, &v, sizeof(f));
				f = 60.0f / f;
				std::memcpy(&v, &f, sizeof(f));
				node40->CallPropertySetter(0x1132, &v);
			}
			uint32_t read1132 = 0;
			PollWord_86A6A0(node40, 0x1132, read1132);
			AddProp869EA0(node40, 0x14, (int)read1132);
			uint32_t prop1134 = 0;
			PollWord_86A6A0(elem, 0x1134, prop1134);
			node40->CallPropertySetter(0x1134, &prop1134);
			{
				const float f = 100.0f / PollFloat_86A6A0(elem, 0x125A);
				AddProp869EA0(node40, 0x16, (int)f);
			}
			uint32_t poll16 = 0;
			PollWord_869E80(node40, 0x16, poll16);
			AddProp869EA0(node40, 0x17, (int)poll16);
			Node* const node44 = ParamNode(node, 0x44);
			if (node44)
			{
				auto copyPoll = [&](uint32_t propId) {
					uint32_t v = 0;
					PollWord_869E80(node40, propId, v);
					AddProp869EA0(node44, propId, (int)v);
				};
				auto copyRead = [&](uint32_t propId) {
					uint32_t v = 0;
					PollWord_86A6A0(node40, propId, v);
					node44->CallPropertySetter(propId, &v);
				};
				copyPoll(5);
				copyPoll(7);
				copyRead(0xE4D);
				copyPoll(0xC);
				copyRead(0x112C);
				AddProp869EA0(node44, 0xE, 0);
				copyPoll(0xF);
				copyPoll(0x10);
				copyRead(0x1130);
				AddProp869EA0(node44, 0x12, 0);
				copyRead(0x1132);
				copyPoll(0x14);
				copyRead(0x1134);
				copyPoll(0x16);
				copyPoll(0x17);
			}
		}
		if (ParamWord(node, 0x10) == 0)
		{
			const uint32_t weapons = FindChild(ParamNode(CacheScriptNode, 0x344), "Weapons");
			SetParamWord(node, 0x74,
				FindChild((Node*)(uintptr_t)weapons, "AAChainGun"));
			node->_86B4B0(0x18);
			if (thread->HasCallStackRef())
				return;
		}
		else if (ParamWord(node, 0x74) == 0)
		{
			const uint32_t weapons = FindChild(ParamNode(CacheScriptNode, 0x344), "Weapons");
			SetParamWord(node, 0x74,
				FindChild((Node*)(uintptr_t)weapons, "Default"));
			node->_86B4B0(0x18);
			if (thread->HasCallStackRef())
				return;
		}
		if (ParamWord(node, 0x74) != 0)
		{
			SetParamWord(node, 0x78,
				FindChild(ParamNode(node, 0x74), "Fire"));
			node->_86B4B0(0x19);
			if (thread->HasCallStackRef())
				return;
		}
		*out = 1;
	}

	//  Purpose: paired state for method 0x19F (@0x65FD40, objdump):
	//  aim-target capture. Bails when params+0x3C set or args[1] != 2.
	//  Caches the Cache params+0x274 chain word into params+0xC4
	//  (journal 0x25). When args[0] is the Common params+0x84 player
	//  node, probes it via send -8 (@0x869E60) to its params+0x8C node
	//  and requires the Common84->params+0x8C->params+0x20 word to be
	//  6 or 8. Converts (0,1,0,0) to world direction on the current
	//  node (ConvertDirectionToWorldSpace @0x88C9C0); when its y >= 0.5
	//  (journal 0xC) stores args[0] into params+0x3C, sends -9 to the
	//  Cache params+0x280 node (when args[0] is the player) and -14 to
	//  the Cache params+0x254 node; Decrease.
	static void State_65FD40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || ParamWord(node, 0x3C) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		if (!args || argWords[1] != 2)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			const uint32_t word4 = (cache274 && cache274->m_Parameters)
				? cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
			if (word4 != ParamWord(node, 0xC4))
			{
				node->_86B4B0(0x25);
				SetParamWord(node, 0xC4, word4);
			}
		}
		if (argWords[0] == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			Node* const node8C = common84 ? ParamNode(common84, 0x8C) : nullptr;
			uint32_t sendResult = 0;
			SendScript_869E60(node8C, -8, &sendResult);
			if (sendResult != 0)
			{
				Node* const c84b = ParamNode(CommonScriptNode, 0x84);
				Node* const n8c = c84b ? ParamNode(c84b, 0x8C) : nullptr;
				const uint32_t mode = n8c ? ParamWord(n8c, 0x20) : 0;
				if (mode != 8 && mode != 6)
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		{
			int conv[4] = { 0, 0x3F800000, 0, 0 };
			node->ConvertDirectionToWorldSpace(conv);
			const float dirY = *(const float*)&conv[1];
			if (0.5f > dirY)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(0xC);
		SetParamWord(node, 0x3C, argWords[0]);
		if (argWords[0] == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -9, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			int sendBuf = 0;
			SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -14, &sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x663C70, objdump):
	//  dual-branch aim-target capture/release. Entry branch
	//  (params+0x3C clear) is State_65FD40's body. Release branch
	//  (params+0x3C set): requires args == {player, 2} matching
	//  params+0x3C and a changed Cache params+0x274 chain word
	//  (journal 0x25 -> params+0xC4); when params+0xA8 set, triggers
	//  0x4EB {0} on params+0x40/+0x44 (saved-gated), journals 0xC,
	//  clears params+0x3C, sends -7 to the Cache params+0x254 node and
	//  installs (Handler_662400, -1, Handler_663BC0) on
	//  GlobalScriptsArray[195] via @0x48CDF0; Decrease.
	static void State_663C70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = (const uint32_t*)args;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x3C) != 0)
		{
			if (argWords[0] != ParamWord(CommonScriptNode, 0x84)
				|| argWords[0] != ParamWord(node, 0x3C)
				|| argWords[1] != 2)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			const uint32_t chainWord = [&]() {
				Node* const n274 = ParamNode(CacheScriptNode, 0x274);
				return (n274 && n274->m_Parameters)
					? n274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
			}();
			if (chainWord == ParamWord(node, 0xC4))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(0x25);
			SetParamWord(node, 0xC4, chainWord);
			if (ParamWord(node, 0xA8) == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t trigBuf[1] = { 0 };
			if (Node* const target40 = ParamNode(node, 0x40))
			{
				target40->TriggerGlobalScript(0x4EB, trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			if (Node* const target44 = ParamNode(node, 0x44))
			{
				target44->TriggerGlobalScript(0x4EB, trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			node->_86B4B0(0xC);
			SetParamWord(node, 0x3C, 0);
			SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->StoreMethodInformation(&Handler_662400, -1, &Handler_663BC0,
				node, (Scriptbaked*)GlobalScriptsArray[195]);
			thread->DecreaseStateMessageCount();
			return;
		}
		if (argWords[1] != 2)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			const uint32_t chainWord = [&]() {
				Node* const n274 = ParamNode(CacheScriptNode, 0x274);
				return (n274 && n274->m_Parameters)
					? n274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
			}();
			if (chainWord != ParamWord(node, 0xC4))
			{
				node->_86B4B0(0x25);
				SetParamWord(node, 0xC4, chainWord);
			}
		}
		if (argWords[0] == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			Node* const node8C = common84 ? ParamNode(common84, 0x8C) : nullptr;
			uint32_t sendResult = 0;
			SendScript_869E60(node8C, -8, &sendResult);
			if (sendResult != 0)
			{
				Node* const c84b = ParamNode(CommonScriptNode, 0x84);
				Node* const n8c = c84b ? ParamNode(c84b, 0x8C) : nullptr;
				const uint32_t mode = n8c ? ParamWord(n8c, 0x20) : 0;
				if (mode != 8 && mode != 6)
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		{
			int conv[4] = { 0, 0x3F800000, 0, 0 };
			node->ConvertDirectionToWorldSpace(conv);
			const float dirY = *(const float*)&conv[1];
			if (0.5f > dirY)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(0xC);
		SetParamWord(node, 0x3C, argWords[0]);
		if (argWords[0] == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -9, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			int sendBuf = 0;
			SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -14, &sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x43C (@0x662DB0, objdump):
	//  runs Helper_660040 (thread, 0) under the current node; Decrease.
	static void State_662DB0(ScriptThread* thread, void*)
	{
		Helper_660040(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x663FA0, objdump):
	//  journals 0x23, stores the Common params+0x84 player word into
	//  params+0xBC, runs Helper_6634C0 (thread, &out) under the current
	//  node; when out is set installs (Handler_65FC00, 0,
	//  Handler_663BC0) on GlobalScriptsArray[195] via @0x48CE10;
	//  Decrease.
	static void State_663FA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x23);
		SetParamWord(node, 0xBC, ParamWord(CommonScriptNode, 0x84));
		uint32_t outWord = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_6634C0(thread, &outWord);
		if (outWord != 0)
			thread->StoreMethodInformation(&Handler_65FC00, 0, &Handler_663BC0,
				node, (Scriptbaked*)GlobalScriptsArray[195]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x90 (@0x662780, objdump):
	//  yaw slew. step = params+0x9C; arg = *args float. When step > 0:
	//  params+0x80 (vec.y) += arg/step, journal 0x1A, then clamp
	//  vec.y to [-step, step] (slot1); when clamping changed the
	//  value, journal 0x24, params+0xC0 = 1 and vec.y = clamped.
	//  When step == -1: vec.y += arg * (1/pi) with +-2 wrapping at
	//  |vec.y| > 1 (journal 0x1A each wrap). Decrease.
	static void State_662780(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float* const vec = Vec3At(node, 0x7C);
		const float step = ParamFloat(node, 0x9C);
		const float argF = args ? *(const float*)args : 0.0f;
		if (step > 0.0f && vec)
		{
			vec[1] += argF / step;
			node->_86B4B0(0x1A);
			float clamped = vec[1];
			if (clamped < -step)
				clamped = -step;
			else if (clamped > step)
				clamped = step;
			const int slotOffset = thread->GetCurrentStackElement()
				? thread->GetCurrentStackElement()->m_ParameterOffset : 0;
			thread->StackSlotAt(slotOffset + 0) = *(const int*)&step;
			thread->StackSlotAt(slotOffset + 1) = *(const int*)&clamped;
			if (clamped != vec[1])
			{
				node->_86B4B0(0x24);
				SetParamWord(node, 0xC0, 1);
				vec[1] = clamped;
			}
		}
		else if (step == -1.0f && vec)
		{
			vec[1] += argF * 0.31830987334251404f;
			node->_86B4B0(0x1A);
			if (vec[1] < -1.0f)
			{
				vec[1] += 2.0f;
				node->_86B4B0(0x1A);
			}
			if (vec[1] > 1.0f)
			{
				vec[1] -= 2.0f;
				node->_86B4B0(0x1A);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x41F (@0x662BC0, objdump):
	//  pitch slew, the State_662780 body over params+0x98 with the
	//  clamped component vec.x (params+0x7C); Decrease. The
	//  step <= 0 tail decreases directly.
	static void State_662BC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float* const vec = Vec3At(node, 0x7C);
		const float step = ParamFloat(node, 0x98);
		const float argF = args ? *(const float*)args : 0.0f;
		if (step > 0.0f && vec)
		{
			vec[0] += argF / step;
			node->_86B4B0(0x1A);
			float clamped = vec[0];
			if (clamped < -step)
				clamped = -step;
			else if (clamped > step)
				clamped = step;
			const int slotOffset = thread->GetCurrentStackElement()
				? thread->GetCurrentStackElement()->m_ParameterOffset : 0;
			thread->StackSlotAt(slotOffset + 0) = *(const int*)&step;
			thread->StackSlotAt(slotOffset + 1) = *(const int*)&clamped;
			if (clamped != vec[0])
			{
				node->_86B4B0(0x24);
				SetParamWord(node, 0xC0, 1);
				vec[0] = clamped;
				node->_86B4B0(0x1A);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x420 (@0x662DD0, objdump;
	//  dense SSE reconstruction): applies the params+0x7C aim vec
	//  (vec.y scaled by params+0x9C when >= 0, else by pi) via
	//  SetRotationY (@0x88E540) on the params+0x30 node and
	//  SetRotationX (@0x88E530) on the params+0x34 node, composes the
	//  params+0x88 quat with the params+0x34 node's GetOrient quat
	//  and SetOrient (@0x88DB20) back, then (saved-gated, when
	//  params+0x3C is the Common params+0x84 player) stores the aim
	//  point into params+0x48: world position of the poll-6/poll-10
	//  chain node, else the node's in-vector * 20 converted to world
	//  space (@0x88C900); journal 0xF; Decrease.
	static void State_662DD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float* const vec48 = Vec3At(node, 0x48);
		const float step = ParamFloat(node, 0x9C);
		const float scale = (step >= 0.0f) ? step : 3.1415927410125732f;
		{
			const float angleY = ParamFloat(node, 0x80) * scale;
			if (Node* const rotNode = ParamNode(node, 0x30))
				rotNode->SetRotationY(angleY);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			const float angleX = ParamFloat(node, 0x7C) * ParamFloat(node, 0x98);
			if (Node* const rotNode = ParamNode(node, 0x34))
				rotNode->SetRotationX(angleX);
		}
		{
			Orientation orient;
			Orientation outQuat;
			if (Node* const orientNode = ParamNode(node, 0x34))
			{
				orientNode->GetOrient(orient);
				//  Quat words are stored w,x,y,z (Quaternion layout).
				const float aw = ParamFloat(node, 0x88), ax = ParamFloat(node, 0x8C);
				const float ay = ParamFloat(node, 0x90), az = ParamFloat(node, 0x94);
				const float bw = orient.w, bx = orient.x, by = orient.y, bz = orient.z;
				outQuat.x = aw * bx + bw * ax + (by * az - bz * ay);
				outQuat.y = aw * by + bw * ay + (bz * ax - bx * az);
				outQuat.z = bz * aw + az * bw + (bx * ay - ax * by);
				outQuat.w = aw * bw - (ax * bx + ay * by + az * bz);
				orientNode->SetOrient(outQuat);
			}
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x3C) == ParamWord(CommonScriptNode, 0x84) && vec48)
		{
			Node* const player = ParamNode(node, 0x3C);
			uint32_t poll6 = 0;
			PollWord_869E80(player, 6, poll6);
			uint32_t poll10 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll6, 10, poll10);
			SetParamWord(node, 0xB8, poll10);
			if (poll10 != 0)
			{
				Vector4f wp;
				((Node*)(uintptr_t)poll10)->GetWorldPos(wp);
				node->_86B4B0(0xF);
				vec48[0] = wp.x; vec48[1] = wp.y; vec48[2] = wp.z;
			}
			else
			{
				Vector4f inVec;
				if (tBuiltin)
					tBuiltin->GetInVector(inVec);
				inVec.x *= 20.0f; inVec.y *= 20.0f; inVec.z *= 20.0f;
				Vector4f worldVec;
				if (Node* const orientNode = ParamNode(node, 0x34))
					orientNode->ConvertToWorldSpace(worldVec, inVec);
				else
					worldVec = inVec;
				node->_86B4B0(0xF);
				vec48[0] = worldVec.x; vec48[1] = worldVec.y; vec48[2] = worldVec.z;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x662400 (thread/local for most
	//  methods; objdump): quad-tree target sweep. State 0 adjusts by
	//  7, ReturnNew (@0x4C8A50) on GlobalScriptsArray[65] into slot 5,
	//  slot 3 = 64. World-pos query: GetWorldPos on the stack-element
	//  node, QuadTreeQuery (@0x486950) on tBuiltin over
	//  {pos, 1.0, slot3} replaces slot 5 (after Delete @0x8718D0).
	//  States 1/2/4 gated pop(1); state 3 gated pop(4) to the query;
	//  state 2 resume goes to the sleep tail. Loop over the list
	//  (slot 6 index, slot 4 candidate): requires HasPropertyId
	//  (Cache params+0xD4) on the candidate, poll prop 0 == 0 on it,
	//  its prop 0x2A8 list-58 element's first word in {4, 1} (through
	//  the Cache params+0x270 chain, journal 0 on it), candidate !=
	//  Common84, poll prop 0x297 == 0 on the common84-node poll-5
	//  result; accepts by triggering 0x21B {candidate} on the node
	//  and gated pop(2) to the sleep tail (state 3, SetSleepTime
	//  0.25f). Release Deletes slot 5, dec7, pops.
	static void Handler_662400(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto slotI = [&](int index) -> int& {
			return thread->StackSlotAt(slotOffset + index);
		};
		auto popExit = [&]() {
			if (list65)
				list65->Delete((char*)&slotI(5));
			for (int i = 0; i < 7; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int {
			return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(k) : 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2SLEEP;
		case 3:
		case 4: goto GATE4;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(7);
		if (list65)
			list65->ReturnNew(&slotI(5));
		slotI(3) = 0x40;
		goto QUERY;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto QUERY;

	QUERY:
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			int qt[5];
			qt[0] = *(const int*)&wp.x;
			qt[1] = *(const int*)&wp.y;
			qt[2] = *(const int*)&wp.z;
			qt[3] = 0x3F800000;
			qt[4] = slotI(3);
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(qt);
			if (list65)
				list65->Delete((char*)&slotI(5));
			slotI(5) = qt[0];
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotI(6) = -1;
		goto LOOPHEAD;

	LOOPHEAD:
		{
			slotI(6) += 1;
			const int32_t elemSize = list65
				? *(const int32_t*)((const char*)list65 + 0x24) : 0;
			const uint32_t listWord = (uint32_t)slotI(5);
			const uint32_t countWord = StructWord(listWord, 8);
			const int32_t limit = elemSize != 0 ? (int32_t)countWord / elemSize : 0;
			if (slotI(6) >= limit)
				goto SLEEP;
			Node* const candidate = ElemAt(listWord, slotI(6), list65);
			slotI(4) = (int)(uintptr_t)candidate;
		}
		{
			int hasArgs[2] = { 0, (int)ParamWord(CacheScriptNode, 0xD4) };
			Node* const hasNode = ParamNode(CacheScriptNode, 0xD4);
			if (hasNode)
				((Entity*)hasNode)->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				goto LOOPHEAD;
		}
		{
			uint32_t poll0 = 0;
			PollWord_869E80((Node*)(uintptr_t)slotI(4), 0, poll0);
			if (poll0 != 0)
				goto LOOPHEAD;
		}
		{
			Node* const node270 = ParamNode(CacheScriptNode, 0x270);
			const uint32_t chainWord = node270 ? ParamWord(node270, 0x04) : 0;
			bool acceptKind = false;
			for (int pass = 0; pass < 2; ++pass)
			{
				if (node270)
					node270->_86B4B0(0);
				uint32_t prop2A8 = 0;
				PollWord_86A6A0((Node*)(uintptr_t)slotI(4), 0x2A8, prop2A8);
				Node* const elem58 = ElemAt(chainWord, (int)prop2A8,
					(DataType*)GlobalScriptsArray[58]);
				const uint32_t firstWord = elem58 ? StructWord((uint32_t)(uintptr_t)elem58, 0) : 0;
				const uint32_t kindWord = [&]() {
					if (!elem58)
						return 0u;
					const uint32_t inner = StructWord((uint32_t)(uintptr_t)elem58, 4);
					const uint32_t inner4 = StructWord(inner, 4);
					return inner4 ? *(const uint32_t*)(uintptr_t)inner4 : 0u;
				}();
				(void)firstWord;
				if (pass == 0 && kindWord == 4)
				{
					acceptKind = true;
					break;
				}
				if (pass == 1 && kindWord == 1)
				{
					acceptKind = true;
					break;
				}
				if (pass == 1)
					goto LOOPHEAD;
			}
			if (!acceptKind)
				goto LOOPHEAD;
		}
		if ((uint32_t)slotI(4) == ParamWord(CommonScriptNode, 0x84))
			goto LOOPHEAD;
		{
			uint32_t poll5 = 0;
			PollWord_869E80((Node*)(uintptr_t)slotI(4), 5, poll5);
			uint32_t prop297 = 0;
			PollWord_86A6A0((Node*)(uintptr_t)poll5, 0x297, prop297);
			if (prop297 != 0)
				goto LOOPHEAD;
		}
		{
			uint32_t propF5 = 0;
			PollWord_86A6A0((Node*)(uintptr_t)slotI(4), 0xF5, propF5);
			uint32_t trigBuf[1] = { (uint32_t)slotI(4) };
			Trig86A340(node, 0x21B, trigBuf);
		}
	GATE2SLEEP:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP;

	SLEEP:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(0.25f, false);
	}

	//  Purpose: thread handler @0x661A50 (thread/local for method 0x4D8;
	//  objdump, 16-state jump table @0x662370): the mounted weapon's
	//  aiming thread. Locals slot0..3 = {elapsed, limit=2, randRange=2,
	//  accumulator}, slot4 = firing flag. State 0 adjusts by 5, reads
	//  props 0xAD5/0x88B from the params+0x3C node (journal 0x1E and
	//  params+0xA0 = 0x88B word when set), resolves the aim target via
	//  Local_65FF30 into params+0xBC (journal 0x23), gate pop(1).
	//  Body: when a target exists, params+0x48 aim point = its (or its
	//  prop-0x69F node's) world position with y-4 (journal 0xF, gated
	//  pop(2)/(3) by the Cache params+0xE8 HasPropertyId result);
	//  otherwise the fallback in-vector * 20 converted to world space
	//  (gate pop(4)). Identity defaults slot vec = {0,2,2,0}, slot4 = 0.
	//  Common tail: elapsed += Scene::TimePassed; over limit triggers
	//  0x267 {0}, gate pop(5), elapsed = -((randRange-0.5)*Rand + 0.5);
	//  journal 0x24, params+0xC0 = 0, Helper_660620 -> params+0x48
	//  (journal 0xF, gate pop(6)), Helper_660040 (gate pop(7)),
	//  trigger 0x420 {0} (gate pop(8)). When params+0xB8 set,
	//  params+0xC0 clear and elapsed > 0: trigger 0x298 {0} (gate
	//  pop(9)), slot4 = 1. Else elapsed -= 2*TimePassed (target) or
	//  TimePassed (no target), clamped >= 0, trigger 0x267, gated
	//  pop(10)/(11), slot4 = 0. When target, params+0x28 set and
	//  slot4: accumulator += TimePassed; over 1 wraps and fires the
	//  spread shot trigger 0xD7 {worldPos} (prop 0xBCD of the Cache
	//  params+0x3C0 element at params+0x10, journal 0xD0 on Cache)
	//  through gate pop(0xC). Tail: state 0xD + frame-wait.
	//  Release: dec5 + pop. Gates 0xE/0xF re-resolve Local_65FF30.
	static void Handler_661A50(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		const int entryState = (int)thread->GetCurrentStackElement()->m_Current;
		auto slotF = [&](int index) -> float& {
			return *reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + index));
		};
		auto slotI = [&](int index) -> int& {
			return thread->StackSlotAt(slotOffset + index);
		};
		auto popExit = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int {
			return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(k) : 0;
		};
		uint32_t trigBuf0[1] = { 0 };

		switch (entryState)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13:
		case 14: goto GATE14;
		case 15: goto GATE15;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(5);
		{
			Node* const target = ParamNode(node, 0x3C);
			uint32_t ad5 = 0, word88b = 0;
			PollWord_86A6A0(target, 0xAD5, ad5);
			PollWord_86A6A0(target, 0x88B, word88b);
			if (word88b != 0)
			{
				PollWord_86A6A0(target, 0xAD5, ad5);
				PollWord_86A6A0(target, 0x88B, word88b);
				if (node)
					node->_86B4B0(0x1E);
				SetParamWord(node, 0xA0, word88b);
			}
		}
		{
			uint32_t resolved = 0;
			ScriptThread::CurrentScriptNode = node;
			Local_65FF30(thread, &resolved);
			if (node)
				node->_86B4B0(0x23);
			SetParamWord(node, 0xBC, resolved);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (ParamWord(node, 0xBC) == 0)
			goto FALLBACK;
		{
			int hasArgs[2] = { 0, (int)ParamWord(CacheScriptNode, 0xE8) };
			Node* const hasNode = ParamNode(CacheScriptNode, 0xE8);
			if (hasNode)
				((Entity*)hasNode)->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				goto NOPROP;
		}
		{
			uint32_t prop69F = 0;
			PollWord_86A6A0(ParamNode(node, 0xBC), 0x69F, prop69F);
			Vector4f wp;
			if (Node* const wpNode = (Node*)(uintptr_t)prop69F)
				wpNode->GetWorldPos(wp);
			if (node)
				node->_86B4B0(0xF);
			SetParamFloat(node, 0x48, wp.x);
			SetParamFloat(node, 0x4C, wp.y - 4.0f);
			SetParamFloat(node, 0x50, wp.z);
		}
	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto IDENTITY;

	NOPROP:
		{
			Vector4f wp;
			if (ParamNode(node, 0xBC))
				ParamNode(node, 0xBC)->GetWorldPos(wp);
			if (node)
				node->_86B4B0(0xF);
			SetParamFloat(node, 0x48, wp.x);
			SetParamFloat(node, 0x4C, wp.y - 4.0f);
			SetParamFloat(node, 0x50, wp.z);
		}
	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto IDENTITY;

	FALLBACK:
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			inVec.x *= 20.0f; inVec.y *= 20.0f; inVec.z *= 20.0f;
			Vector4f worldVec;
			if (node)
				node->ConvertToWorldSpace(worldVec, Vector4f(inVec.x, inVec.y, inVec.z, inVec.a));
			if (node)
				node->_86B4B0(0xF);
			SetParamFloat(node, 0x48, worldVec.x);
			SetParamFloat(node, 0x4C, worldVec.y);
			SetParamFloat(node, 0x50, worldVec.z);
		}
	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	IDENTITY:
		slotF(0) = 0.0f;
		slotF(1) = 2.0f;
		slotF(2) = 2.0f;
		slotF(3) = 0.0f;
		slotI(4) = 0;
		goto TAIL;

	GATE14:
		{
			const int r = gate(14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t resolved = 0;
			ScriptThread::CurrentScriptNode = node;
			Local_65FF30(thread, &resolved);
			if (node)
				node->_86B4B0(0x23);
			SetParamWord(node, 0xBC, resolved);
		}
	GATE15:
		{
			const int r = gate(15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(0) = 0.0f;
		slotF(1) = 2.0f;
		slotF(2) = 2.0f;
		slotF(3) = 0.0f;
		slotI(4) = 0;

	TAIL:
		if (ParamWord(node, 0xBC) == 0)
			goto TAIL_NOTARGET;
		slotF(0) += Scene::TimePassed;
		if (slotF(0) > slotF(1))
			Trig86A340(node, 0x267, trigBuf0);
		else if (entryState != 5)
			goto TAIL_AFTER5;
	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotI(4) = 0;
		{
			float randVal = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randVal);
			slotF(0) = -((slotF(2) - 0.5f) * randVal + 0.5f);
		}
	TAIL_AFTER5:
		if (node)
			node->_86B4B0(0x24);
		SetParamWord(node, 0xC0, 0);
		{
			float swayVec[3] = { 0.0f, 0.0f, 0.0f };
			ScriptThread::CurrentScriptNode = node;
			Helper_660620(thread, swayVec);
			if (node)
				node->_86B4B0(0xF);
			SetParamFloat(node, 0x48, swayVec[0]);
			SetParamFloat(node, 0x4C, swayVec[1]);
			SetParamFloat(node, 0x50, swayVec[2]);
		}
	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_660040(thread, 0);
	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x420, trigBuf0);
	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (ParamWord(node, 0xB8) == 0 || ParamWord(node, 0xC0) != 0 || slotF(0) <= 0.0f)
			goto DECAY;
		Trig86A340(node, 0x298, trigBuf0);
	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotI(4) = 1;
		goto ENDCHECKS;

	DECAY:
		slotF(0) -= Scene::TimePassed * 2.0f;
		if (slotF(0) < 0.0f)
			slotF(0) = 0.0f;
		Trig86A340(node, 0x267, trigBuf0);
	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotI(4) = 0;
		goto ENDCHECKS;

	TAIL_NOTARGET:
		slotF(0) -= Scene::TimePassed;
		if (slotF(0) < 0.0f)
			slotF(0) = 0.0f;
		Trig86A340(node, 0x267, trigBuf0);
	GATE11:
		{
			const int r = gate(11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotI(4) = 0;

	ENDCHECKS:
		if (ParamWord(node, 0xBC) == 0 || ParamWord(node, 0x28) == 0 || slotI(4) == 0)
			goto FRAMEWAIT;
		slotF(3) += Scene::TimePassed;
		if (slotF(3) <= 1.0f)
			goto FRAMEWAIT;
		slotF(3) -= 1.0f;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD0);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3C0),
				(int32_t)ParamWord(node, 0x10), (DataType*)GlobalScriptsArray[65]);
			uint32_t propBCD = 0;
			PollWord_86A6A0(elem, 0xBCD, propBCD);
			Vector4f wp;
			if (ParamNode(node, 0xBC))
				ParamNode(node, 0xBC)->GetWorldPos(wp);
			uint32_t trigBuf[4];
			trigBuf[0] = *(const uint32_t*)&wp.x;
			trigBuf[1] = *(const uint32_t*)&wp.y;
			trigBuf[2] = *(const uint32_t*)&wp.z;
			trigBuf[3] = 0;
			Trig86A340(ParamNode(node, 0xBC), 0xD7, trigBuf);
		}
	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	FRAMEWAIT:
		thread->GetCurrentStackElement()->m_Current = 0xD;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_mounted_weapon", "Model", false, true);
		inst->AddMember(0x373, (char*)"4", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0x125f, nullptr, 0);
		inst->AddMember(0x1260, (char*)"360.000000", 0);
		inst->AddMember(0x1261, (char*)"75.000000", 0);
		inst->AddMember(0x1262, nullptr, 0);
		inst->AddMember(0x1263, (char*)"false", 0);
		inst->AddMember(0x1264, (char*)"10.000000", 0);
		inst->AddMember(0x1265, nullptr, 0);
		inst->AddMember(0xdeb, nullptr, 0);
		inst->AddMember(0x1234, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0xf5b, nullptr, 0);
		inst->AddMember(0x1266, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xa77, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->AddMember(0x123e, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x1267, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x1268, nullptr, 0);
		inst->AddMember(0x1269, nullptr, 0);
		inst->AddMember(0x126a, nullptr, 0);
		inst->AddMember(0x1159, (char*)"false", 0);
		inst->AddMember(0x83b, (char*)"true", 0);
		inst->AddMember(0x126b, nullptr, 0);
		inst->AddMember(0x126c, (char*)"false", 0);
		inst->AddMember(0x126d, nullptr, 0);
		inst->AddMember(0x126e, (char*)"false", 0);
		inst->AddMember(0x126f, (char*)"0", 0);
		inst->SetField60(&Handler_65FC00);
		inst->AddMethod(0x90, &Handler_662400, &State_662780);
		inst->AddMethod(0x13a, &Handler_65FC00, &State_661860);
		inst->AddMethod(0x13b, &Handler_65FC00, &State_663FA0);
		inst->AddMethod(0x13c, &Handler_65FC00, &State_65FC70);
		inst->AddMethod(0x19f, &Handler_663BC0, &State_65FD40);
		inst->AddMethod(0x19f, &Handler_662400, &State_663C70);
		inst->AddMethod(0x21c, &Handler_663BC0, &State_663C40);
		inst->AddMethod(0x21d, &Handler_662400, &State_663F70);
		inst->AddMethod(0x233, &Handler_662400, &State_663420);
		inst->AddMethod(0x267, &Handler_662400, &State_6633A0);
		inst->AddMethod(0x298, &Handler_662400, &State_663310);
		inst->AddMethod(0x320, &Handler_662400, &State_663450);
		inst->AddMethod(0x41f, &Handler_662400, &State_662BC0);
		inst->AddMethod(0x420, &Handler_662400, &State_662DD0);
		inst->AddMethod(0x43c, &Handler_662400, &State_662DB0);
		inst->AddMethod(0x4d8, &Handler_661900, &State_661A00);
		inst->AddMethod(0x4d8, &Handler_661A50, &State_6623B0);
		inst->AddMethod(0x51d, &Handler_662400, &State_6633F0);
		inst->AddLocal(&Handler_65FC00, nullptr);
		inst->AddLocal(&Handler_663BC0, nullptr);
		inst->AddLocal(&Handler_661900, tVECTOR);
		inst->AddLocal(&Handler_661900, tVECTOR);
		inst->AddLocal(&Handler_661900, tQUATERNION);
		inst->AddLocal(&Handler_661A50, tNUMBER);
		inst->AddLocal(&Handler_661A50, tNUMBER);
		inst->AddLocal(&Handler_661A50, tNUMBER);
		inst->AddLocal(&Handler_661A50, tNUMBER);
		inst->AddLocal(&Handler_661A50, tTRUTH);
		inst->AddLocal(&Handler_662400, tNUMBER);
		inst->AddLocal(&Handler_662400, tNUMBER);
		inst->AddLocal(&Handler_662400, tEntity);
		inst->AddLocal(&Handler_662400, tINTEGER);
		inst->AddLocal(&Handler_662400, tEntity);
		inst->AddLocal(&Handler_662400, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_662400, tINTEGER);
		inst->CalculateSize();
		return inst;
	};




};
