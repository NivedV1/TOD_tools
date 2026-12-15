//  Destroyable_Objects_AI_Ctrl -- native ctor @0x67A380 (field_60
//  handler @0x676CE0, parent "Node"). Members 10 (0x64A, 0x64B, 0x64C,
//  0x64E, 0x12FA, 0x12EC, 0x12FB="0", 0x619="100.000000", 0x618="0.000000",
//  0x676), methods 10 (0x11E, 0x13A, 0x13C, 0x52D, 0x52E, 0x52F, 0x532,
//  0x533 x2, 0x534), locals 18 (14x Handler_676CE0 typed slots, plus
//  Handler_676B50, Handler_677FF0, Local_678C00, Handler_676BA0), distinct
//  bodies 15 registered + 1 unregistered callee (Local_676C30).
//
//  Purpose of the class: AI state controller for destructible props.
//  The shared thread handler Handler_676CE0 parks the thread and
//  initialises its 25-word local frame (empty list(entity) local plus
//  the identity quaternion {0,0,0,1} @0x9B70D4). Method states then
//  poll the script entity's type/property words and, per type, pick a
//  spawn/template element from the Cache params+0x3F0 list(entity)
//  (GlobalScriptsArray[65] @0xA3B8A8), build a position + orientation
//  pair in the frame (offsets +0x40/+0x4C), and fire global script
//  0xF6 on the chosen element. State_678050 is the per-frame update
//  (health properties 0x618/0x619, damage triggers 0x52C..0x52F, and
//  the death/disable branches); State_676ED0 sweeps a QuadTreeQuery
//  result list and fires 0xD7 on elements whose direction projects
//  upward. Method 0x534 pairs Handler_677FF0 with State_678050, and
//  its completion installs Handler_676BA0 (reverse pair) via
//  StoreMethodInformation process @0x48CDF0 against global slot
//  GlobalScriptsArray[89] (@0xA3B908).
class Destroyable_Objects_AI_Ctrl : public Scriptbaked
{
public:
	//  Purpose: read the uint32_t at a node's parameters byteOffset
	//  (0 when the node/params are null; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null when the slot is 0 or unaligned; port guard).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: interpret a raw params/list word as a Node* (null
	//  guards are port-side; native dereferences directly).
	static Node* WordNode(const uint32_t word)
	{
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out), out zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: read one script-entity property word via
	//  GetScriptEntityPropertyValue (@0x86A6A0, this = node script
	//  entity); out zeroed first. Used for the 0xF5/0x618/0x619/
	//  0x12xx float/node properties in State_678050.
	static void Poll86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (database_mission_specific SendScript_869E60 precedent).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: float bits of a value (for the int-shaped native
	//  script buffers).
	static uint32_t FBits(const float value)
	{
		return *(const uint32_t*)&value;
	}

	//  Purpose: one word of a thread-local frame slot (native
	//  bodies index the flat stack at CurrentLocalOffset + byte/4).
	static uint32_t& FrameWord(ScriptThread* thread, const int byteOffset)
	{
		return (uint32_t&)thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t));
	}

	//  Purpose: float alias of a thread-local frame word.
	static float& FrameFloat(ScriptThread* thread, const int byteOffset)
	{
		return *(float*)&thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t));
	}

	//  Purpose: element word of a list(entity) handle at native
	//  scaled index `imm`: index = GlobalScriptsArray[65] type word
	//  at +0x24 times imm, walked through two [+4] indirections
	//  from the list word (animal_placeholder Cache448Elem shape;
	//  null chain links return 0, port guard).
	static uint32_t List65ElemFromWord(const uint32_t listWord, const uint32_t imm)
	{
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65 || listWord < 0x1000000)
			return 0;
		const uint32_t index = ((const uint32_t*)list65)[0x24 / sizeof(uint32_t)] * imm;
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)(uintptr_t)(listWord + 4);
		if ((uintptr_t)p1 < 0x1000000)
			return 0;
		const uint32_t* const p2 = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if ((uintptr_t)p2 < 0x1000000)
			return 0;
		return p2[index];
	}

	//  Purpose: Cache params+0x3F0 list element at scaled index
	//  `imm`, journaling marker 0xDC on CacheScriptNode first
	//  (@0x86B4B0 on CacheScriptNode, as every native type case
	//  does before reading the element into frame+0x3C).
	static uint32_t Cache3F0Elem(const uint32_t imm)
	{
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		return List65ElemFromWord(ParamWord(CacheScriptNode, 0x3F0), imm);
	}

	//  Purpose: Cache params+0x3D8 list element at scaled index
	//  `imm`, journaling marker 0xD6 on CacheScriptNode first
	//  (State_678D40 type-0x30 death-send path).
	static uint32_t Cache3D8Elem(const uint32_t imm)
	{
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD6);
		return List65ElemFromWord(ParamWord(CacheScriptNode, 0x3D8), imm);
	}

	//  Purpose: native @0x62E110 enable-flag helper (per-file copy,
	//  HUD_countdown precedent): bail when Common params+0x88 is
	//  set or target null; else SetFlags(flags & 0xFFE) on target.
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

	//  Purpose: native @0x62E140 disable-flag helper (per-file
	//  copy): bail when target equals the current node's
	//  params+0x84, params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target. Callers set
	//  CurrentScriptNode = CommonScriptNode first, as native.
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

	//  Purpose: quaternion-from-direction helper @0x629AD0
	//  (character_sentry_ai Helper_629AD0 copy): direction at
	//  buf[4..6], builds an orthonormal basis, converts the
	//  rotation matrix rows to a quaternion into buf[0..3].
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		const float vx = buf[4], vy = buf[5], vz = buf[6];
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			cx = vz;
			cy = 0.0f;
			cz = -vx;
			len2 = cx * cx + cy * cy + cz * cz;
		}
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			cx *= invLen;
			cy *= invLen;
			cz *= invLen;
		}
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;
		const float m00 = nx, m01 = ny, m02 = nz;
		const float m10 = cx, m11 = cy, m12 = cz;
		const float m20 = vx, m21 = vy, m22 = vz;
		float qx, qy, qz, qw;
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float invS = 0.5f / s;
			qx = (m21 - m12) * invS;
			qy = (m02 - m20) * invS;
			qz = (m10 - m01) * invS;
			qw = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(1.0f + m00 - m11 - m22);
			const float invS = 0.5f / s;
			qw = (m21 - m12) * invS;
			qx = 0.5f * s;
			qy = (m01 + m10) * invS;
			qz = (m02 + m20) * invS;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(1.0f + m11 - m00 - m22);
			const float invS = 0.5f / s;
			qw = (m02 - m20) * invS;
			qx = (m01 + m10) * invS;
			qy = 0.5f * s;
			qz = (m12 + m21) * invS;
		}
		else
		{
			const float s = sqrtf(1.0f + m22 - m00 - m11);
			const float invS = 0.5f / s;
			qw = (m10 - m01) * invS;
			qx = (m02 + m20) * invS;
			qy = (m12 + m21) * invS;
			qz = 0.5f * s;
		}
		buf[0] = qx;
		buf[1] = qy;
		buf[2] = qz;
		buf[3] = qw;
	}

	//  Purpose: convert a direction into `node`'s world space
	//  (@0x88C9C0 ConvertDirectionToWorldSpace, buffer {out[3],
	//  in[3]}), then build its quaternion via Helper_629AD0 under
	//  CommonScriptNode (native sets CurrentScriptNode =
	//  CommonScriptNode @0xA3B590 before each @0x629AD0 call and
	//  leaves it there). Returns the quaternion in outQuat[0..3].
	static void QuatFromConvertedDir(Node* node, const float dx, const float dy,
	                                 const float dz, float outQuat[4])
	{
		uint32_t conv[6] = {0, 0, 0, FBits(dx), FBits(dy), FBits(dz)};
		if (node)
			node->ConvertDirectionToWorldSpace((int*)conv);
		float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f,
		                *(const float*)&conv[0], *(const float*)&conv[1],
		                *(const float*)&conv[2]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629AD0(nullptr, buf);
		outQuat[0] = buf[0];
		outQuat[1] = buf[1];
		outQuat[2] = buf[2];
		outQuat[3] = buf[3];
	}

	//  Purpose: quaternion directly from an already-world
	//  direction (Helper_629AD0 under CommonScriptNode, as the
	//  native GetUpVector/GetInVector cases do).
	static void QuatFromDir(const float dx, const float dy, const float dz,
	                        float outQuat[4])
	{
		float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f, dx, dy, dz};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629AD0(nullptr, buf);
		outQuat[0] = buf[0];
		outQuat[1] = buf[1];
		outQuat[2] = buf[2];
		outQuat[3] = buf[3];
	}

	//  Purpose: fire global script 0xF6 (@0x86A340) on the frame
	//  element word (+0x3C) with args {frame+0x40 pos xyz,
	//  frame+0x4C quat xyzw} (the shared tail of State_6777A0 /
	//  State_678D40 type cases), gated on frame+0x38/+0x3C.
	static void FireFrameTriggerF6(ScriptThread* thread)
	{
		if (FrameWord(thread, 0x38) == 0 || FrameWord(thread, 0x3C) == 0)
			return;
		float args[7];
		for (int i = 0; i < 3; ++i)
			args[i] = FrameFloat(thread, 0x40 + 4 * i);
		for (int i = 0; i < 4; ++i)
			args[3 + i] = FrameFloat(thread, 0x4C + 4 * i);
		if (Node* target = WordNode(FrameWord(thread, 0x3C)))
			target->TriggerGlobalScript(0xF6, args);
	}

	//  Purpose: native @0x48CE10 phase-0 StoreMethodInformation
	//  install of the (threadFn, stateFn) pair for the current
	//  node against global slot 89 (@0xA3B908).
	static void Install_48CE10(ScriptThread* thread,
	                           void (*threadFn)(ScriptThread*),
	                           void (*stateFn)(ScriptThread*), Node* node)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node,
		                               (Scriptbaked*)GlobalScriptsArray[89]);
	}

	//  Purpose: native @0x48CDF0 phase-(-1) StoreMethodInformation
	//  install of the (threadFn, stateFn) pair for the current
	//  node against global slot 89 (@0xA3B908).
	static void Install_48CDF0(ScriptThread* thread,
	                           void (*threadFn)(ScriptThread*),
	                           void (*stateFn)(ScriptThread*), Node* node)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node,
		                               (Scriptbaked*)GlobalScriptsArray[89]);
	}

	//  Purpose: thread handler @0x676B50 (method 0x11E thread,
	//  objdump): state 0 sets state=1 and sleeps -1.0s via
	//  SetSleepTime (@0x48F2E0); states 1/2 gated pop(2)
	//  (@0x48E8F0) when a saved callstack ref exists (-1 ->
	//  release, 1 -> parked return, otherwise release); any other
	//  state releases (PopFromCallstack tail @0x48E470).
	static void Handler_676B50(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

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
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: thread handler @0x676BA0 (second 0x533 method
	//  thread, objdump; jump table @0x676C20 0x676BB7/0x676BC8/
	//  0x676BFC/0x676BFC): state 0 fires global script 0x531
	//  (@0x86A340) on the stack element's node ([elem+0]->[+0x40]),
	//  then states 0/1 gated pop(1) fall through to the sleep
	//  block (state=2, SetSleepTime(-1.0s)); states 2/3 gated
	//  pop(3) fall through to release; states >3 release.
	static void Handler_676BA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		//  Gated pop(1) shared tail: returns false when the thread
		//  parked (-1 released, 1 plain return), true to sleep.
		auto gatedSleep = [&]() -> bool {
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return false;
				}
				if (result == 1)
					return false;
			}
			return true;
		};

		if (state == 0)
		{
			if (Node* elemNode = WordNode((uint32_t)(uintptr_t)thread->GetCurrentStackElement()->m_NodePtr))
				elemNode->TriggerGlobalScript(0x531, nullptr);
			if (gatedSleep())
			{
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(-1.0f, false);
			}
			return;
		}
		if (state == 1)
		{
			if (gatedSleep())
			{
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(-1.0f, false);
			}
			return;
		}
		if (state == 2 || state == 3)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
			thread->PopFromCallstack();
			return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 / shared thread handler @0x676CE0
	//  (methods 0x13A/0x13C/0x52D/0x52E/0x52F/0x532/0x533,
	//  objdump): state 0 adjusts the stack by 25 words
	//  (@0x48E6A0), ReturnNews an empty list(entity) local at
	//  frame+8 (@0x4C8A50 on GlobalScriptsArray[65]), stores the
	//  identity quaternion {0,0,0,1} ([0x9B70D4]) at frame+0x4C,
	//  then parks (state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime @0x48CD00, sleep deadline -1). States 1/2
	//  gate pop(2): -1 -> special release (Delete the frame+8
	//  list @0x8718D0, stack size -= 25, PopFromCallstack
	//  @0x48E470), 1 -> parked return, no-ref/0 -> park. Any
	//  other state takes the special release directly.
	static void Handler_676CE0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto& elem = *thread->GetCurrentStackElement();
		const int state = (int)elem.m_Current;
		const int paramOff = elem.m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto slot = [&](const int index) -> int& {
			return thread->StackSlotAt((unsigned int)(paramOff + index));
		};
		auto releaseSpecial = [&]() {
			if (list65)
				list65->Delete((char*)&slot(2));
			for (int i = 0; i < 25; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto park = [&]() {
			thread->SetCurrentStackState(1);
			thread->GetSceneTime();
			thread->MarkSleepingNoFrameWait();
		};

		if (state == 0)
		{
			thread->AdjustStackSize(25);
			if (list65)
				list65->ReturnNew((void*)&slot(2));
			*(float*)&slot(0x4C / sizeof(uint32_t)) = 0.0f;
			*(float*)&slot(0x50 / sizeof(uint32_t)) = 0.0f;
			*(float*)&slot(0x54 / sizeof(uint32_t)) = 0.0f;
			*(float*)&slot(0x58 / sizeof(uint32_t)) = 1.0f;
			park();
			return;
		}
		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				park();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
			{
				releaseSpecial();
				return;
			}
			if (result == 1)
				return;
			park();
			return;
		}
		releaseSpecial();
	}

	//  Purpose: thread handler @0x677FF0 (method 0x534 thread,
	//  objdump): state 0 adjusts the stack by 1 word, sets
	//  state=1 and sleeps -1.0s; states 1/2 gated pop(2)
	//  (-1 -> release, 1 -> parked return, otherwise release);
	//  any other state releases. The release tail here drops one
	//  stack word first (DecrementStackSize + PopFromCallstack
	//  @0x48E470), unlike Handler_676B50.
	static void Handler_677FF0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto release = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				release();
				return;
			}

		default:
			release();
			return;
		}
	}

	//  Purpose: unregistered local @0x676C30 (called by
	//  State_678050 with (thread, &outFlag); objdump @0x676C31):
	//  switches on the current node's params+0x28 word and polls
	//  the matching node property via GetScriptEntityPropertyValue
	//  (@0x86A6A0 on [node+0x40]): 0 -> prop 0x12FC, 1 -> 0x12FD,
	//  2 -> 0x12FE, other -> no poll; writes 1 to *outFlag when
	//  the polled word is non-zero, else 0. Not registered (the
	//  shared tail of Handler_676BA0's jump table in the binary).
	static void Local_676C30(ScriptThread*, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int result = 0;
		if (node)
		{
			const uint32_t selector = ParamWord(node, 0x28);
			const int property = (selector == 0) ? 0x12FC
				: (selector == 1) ? 0x12FD
				: (selector == 2) ? 0x12FE : 0;
			if (property != 0)
			{
				uint32_t polled = 0;
				Poll86A6A0(node, property, polled);
				result = (polled != 0) ? 1 : 0;
			}
		}
		if (outFlag)
			*outFlag = result;
	}

	//  Purpose: registered local @0x678C00 (objdump; jump table
	//  @0x678CC4 0x678C1E/0x678C36/0x678C36/0x678C5F/0x678C9C/
	//  0x678C9C): state 0 sets state=1 and sleeps 0.15s
	//  ([0x3E19999A]); states 1/2 gated pop(2) fall through to
	//  firing global script 0x530 (@0x86A340) on the stack
	//  element node, then gated pop(3) falls through to the push
	//  block; state 3 enters the gated pop(3) directly; the
	//  push block sets state=4 and PushToCallStack (@0x48E700)
	//  Handler_677FF0 with arg 0 on the element node against
	//  global slot 89. States 4/5 gated pop(5) fall through to
	//  release; states >5 release (PopFromCallstack @0x48E470).
	static void Local_678C00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		Node* const elemNode = WordNode((uint32_t)(uintptr_t)thread->GetCurrentStackElement()->m_NodePtr);

		auto pushBlock = [&]() {
			thread->SetCurrentStackState(4);
			thread->PushToCallStack(&Handler_677FF0, 0, elemNode,
			                        (void*)GlobalScriptsArray[89]);
		};
		//  Returns false when done (released or parked return).
		auto gatedPop = [&](const int words) -> bool {
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return false;
			}
			if (result == 1)
				return false;
			return true;
		};

		switch (state)
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(0.15f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef() && !gatedPop(2))
				return;
			if (elemNode)
				elemNode->TriggerGlobalScript(0x530, nullptr);
			if (thread->HasCallStackRef() && !gatedPop(3))
				return;
			pushBlock();
			return;

		case 3:
			if (thread->HasCallStackRef() && !gatedPop(3))
				return;
			pushBlock();
			return;

		case 4:
		case 5:
			if (!thread->HasCallStackRef() || gatedPop(5))
				thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x13A @0x676E00 (objdump):
	//  installs the (Handler_676CE0, Handler_676B50) pair in
	//  phase 0 (@0x48CE10) for the current node against global
	//  slot 89, then DecreaseStateMessageCount (@0x48CD50).
	static void State_676E00(ScriptThread* thread, void*)
	{
		Install_48CE10(thread, &Handler_676CE0, &Handler_676B50,
		               ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C @0x676E30 (objdump):
	//  builds pair {0, params+0x08} under CommonScriptNode
	//  ([0xA3B590]), clears pair[0] if the pair[1] node is tagged
	//  for unload (ClearNodePairIfTaggedForUnload @0x629490),
	//  journals _86B4B0(1) on the original node and stores
	//  pair[0] back to params+0x08; when the thread has no saved
	//  callstack ref ([thread+0x3C] == 0) repeats with
	//  params+0x0C (journal 2); then DecreaseStateMessageCount.
	static void State_676E30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x08 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = pair[0];

		if (!thread->HasCallStackRef())
		{
			pair[1] = parameters[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = pair[0];
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x532 @0x676EC0 (objdump):
	//  empty body, tail-jumps to DecreaseStateMessageCount.
	//  Verified faithful: native @0x676ec0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_676EC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x52F @0x676ED0 (objdump):
	//  seeds frame+0x04 = 0x400, takes the current node's world
	//  position (@0x88CA80), runs QuadTreeQuery (@0x486950 on
	//  tBuiltin @0xA3B578, buf {out, wp, 1.0f, 0x400, 1}), Deletes
	//  the frame+8 list local (@0x8718D0) and stores the query
	//  out word there; then sweeps the result list (counter at
	//  frame+0x34, count = [list+8] / list65size): element word
	//  into frame+0x00, frame+0x0C = 1.0f, HasPropertyId
	//  (@0x86A130) with Cache params+0xE8. When the element has
	//  the property: frame+0x0C = 15.0f ([0x9BEE9C]), poll its
	//  property 0x69F (@0x86A6A0) node, dir = wp(that node) -
	//  wp(element). Else dir = wp(element) - wp(current node).
	//  dir is stored at frame+0x10 (w 0); when dir.y (its
	//  projection onto (0,1,0) @0x9B70B4) is positive, stores
	//  the identity quat at frame+0x28, takes wp(element) and
	//  fires global script 0xD7 (@0x86A340) on the element with
	//  {wp, identity quat, 1}; a set callstack ref bails to the
	//  Decrease tail at every gate, as native.
	static void State_676ED0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };

		FrameWord(thread, 0x04) = 0x400;
		Vector4f wp;
		if (node)
			node->GetWorldPos(wp);

		int query[8];
		query[0] = 0;
		query[1] = (int)FBits(wp.x);
		query[2] = (int)FBits(wp.y);
		query[3] = (int)FBits(wp.z);
		query[4] = (int)FBits(1.0f);
		query[5] = 0x400;
		query[6] = 1;
		query[7] = 0;
		if (tBuiltin)
			tBuiltin->QuadTreeQuery(query);

		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (list65)
			list65->Delete((char*)&FrameWord(thread, 0x08));
		FrameWord(thread, 0x08) = (uint32_t)query[0];

		if (thread->HasCallStackRef())
		{
			done();
			return;
		}

		FrameWord(thread, 0x34) = (uint32_t)-1;
		const uint32_t listWord = FrameWord(thread, 0x08);
		const uint32_t elemSize = list65
			? ((const uint32_t*)list65)[0x24 / sizeof(uint32_t)] : 0;
		const int count = (listWord >= 0x1000000 && elemSize != 0)
			? (int)(*(const uint32_t*)(uintptr_t)(listWord + 8) / elemSize) : 0;

		while (true)
		{
			const int counter = (int)FrameWord(thread, 0x34) + 1;
			FrameWord(thread, 0x34) = (uint32_t)counter;
			if (counter >= count)
				break;

			const uint32_t elemWord = List65ElemFromWord(listWord, (uint32_t)counter);
			FrameWord(thread, 0x00) = elemWord;
			FrameFloat(thread, 0x0C) = 1.0f;
			Node* const elem = WordNode(elemWord);

			int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xE8)};
			if (elem)
				elem->HasPropertyId(hasArgs);

			Vector4f vecA, vecB;
			if (hasArgs[0] != 0)
			{
				FrameFloat(thread, 0x0C) = 15.0f;
				uint32_t word69F = 0;
				if (elem)
					elem->GetScriptEntityPropertyValue(0x69F, (uint8_t*)&word69F);
				if (Node* node69F = WordNode(word69F))
					node69F->GetWorldPos(vecA);
				if (elem)
					elem->GetWorldPos(vecB);
			}
			else
			{
				if (elem)
					elem->GetWorldPos(vecA);
				if (node)
					node->GetWorldPos(vecB);
			}

			FrameFloat(thread, 0x10) = vecA.x - vecB.x;
			FrameFloat(thread, 0x14) = vecA.y - vecB.y;
			FrameFloat(thread, 0x18) = vecA.z - vecB.z;
			FrameFloat(thread, 0x1C) = 0.0f;

			if (thread->HasCallStackRef())
			{
				done();
				return;
			}

			//  Projection of dir onto (0,1,0) ([0x9B70B4]): the
			//  native stores {0, dir.y, 0} at frame+0x1C..0x24 and
			//  branches on frame+0x20 (dir.y) > 0.
			FrameFloat(thread, 0x20) = FrameFloat(thread, 0x14);
			FrameFloat(thread, 0x24) = 0.0f;
			if (FrameFloat(thread, 0x20) > 0.0f)
			{
				FrameFloat(thread, 0x28) = 0.0f;
				FrameFloat(thread, 0x2C) = 0.0f;
				FrameFloat(thread, 0x30) = 0.0f;
				FrameFloat(thread, 0x34) = 1.0f;

				Vector4f elemPos;
				if (elem)
					elem->GetWorldPos(elemPos);
				float args[8] = {elemPos.x, elemPos.y, elemPos.z, 0.0f,
				                 0.0f, 0.0f, 1.0f, 1.0f};
				if (elem)
					elem->TriggerGlobalScript(0xD7, args);

				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
			}
		}

		done();
	}

	//  Purpose: paired state for method 0x52D @0x6777A0 (objdump):
	//  initialises on the first pass: compares params+0x2C with
	//  Cache params+0x274 node's params+0x04 minus 50 (exits when
	//  params+0x2C >= that), journals 6, stores that word into
	//  params+0x2C; polls property 5 (@0x869E80) -- node present
	//  with flag bits 14/15 set ([node+0x114] & 0xC000) fires
	//  global script 0x31B on it. Then frame+0x38 = 1,
	//  frame+0x3C = 0, frame+0x40 = params+0x1C vec,
	//  frame+0x4C = node world orient (@0x88CAE0). Switches on
	//  property 1 (re-polled per check): 0x42/0x43/0x44 ->
	//  element Cache3F0[0x1D8], quat from world-converted (0,1,0);
	//  0x32 -> [0x34C]; 0x54 -> [0x358]; 0x24/0x33 -> [0x1D8],
	//  frame+0x40 = wp(poll-0x48 node) + GetPos(poll-0x48 node2),
	//  quat from the up vector (@0x487F10); 0x21 -> [0x1D4],
	//  frame+0x40 = wp(poll-0x48 node), quat from up vector;
	//  0x28/0x29 -> [0x350]. Common tail fires 0xF6 on the
	//  frame element (see FireFrameTriggerF6). Callstack-ref
	//  gates bail to Decrease exactly as native.
	static void State_6777A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}

		Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
		const uint32_t cacheWord = ParamWord(cache274, 0x04);
		if ((int)ParamWord(node, 0x2C) >= (int)cacheWord - 50)
		{
			done();
			return;
		}
		node->_86B4B0(6);
		node->m_Parameters[0x2C / sizeof(uint32_t)] = cacheWord;

		//  Property-5 node gate (fires 0x31B when its flag bits
		//  14/15 are set), before the frame/exit checks.
		{
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 != 0)
			{
				PollWord_869E80(node, 5, word5);
				if (Node* node5 = WordNode(word5))
				{
					const uint32_t flags = *(const uint32_t*)((const char*)node5 + 0x114);
					if (((flags >> 8) & 0xC0) != 0)
					{
						node5->TriggerGlobalScript(0x31B, nullptr);
						if (thread->HasCallStackRef())
						{
							done();
							return;
						}
					}
				}
			}
		}

		FrameWord(thread, 0x38) = 1;
		FrameWord(thread, 0x3C) = 0;
		for (int i = 0; i < 3; ++i)
			FrameWord(thread, 0x40 + 4 * i) = ParamWord(node, 0x1C + 4 * i);

		{
			float orient[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			node->GetWorldOrient((int*)orient);
			for (int i = 0; i < 4; ++i)
				FrameFloat(thread, 0x4C + 4 * i) = orient[i];
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}

		auto poll1Is = [&](const uint32_t value) -> bool {
			uint32_t polled = 0;
			PollWord_869E80(node, 1, polled);
			return polled == value;
		};
		auto quatIntoFrame = [&](const float quat[4]) {
			for (int i = 0; i < 4; ++i)
				FrameFloat(thread, 0x4C + 4 * i) = quat[i];
		};

		if (poll1Is(0x42) || poll1Is(0x43) || poll1Is(0x44))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x1D8);
			float quat[4];
			QuatFromConvertedDir(node, 0.0f, 1.0f, 0.0f, quat);
			quatIntoFrame(quat);
		}
		else if (poll1Is(0x32))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x34C);
		}
		else if (poll1Is(0x54))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x358);
		}
		else if (poll1Is(0x24) || poll1Is(0x33))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x1D8);
			uint32_t word48 = 0;
			PollWord_869E80(node, 0x48, word48);
			Vector4f wp;
			if (Node* node48 = WordNode(word48))
				node48->GetWorldPos(wp);
			PollWord_869E80(node, 0x48, word48);
			Node* const node48b = WordNode(word48);
			PollWord_869E80(node, 0x48, word48);
			Vector4f gp;
			if (Node* node48c = WordNode(word48))
				node48c->GetPos(gp);
			FrameFloat(thread, 0x40) = wp.x + gp.x;
			FrameFloat(thread, 0x44) = wp.y + gp.y;
			FrameFloat(thread, 0x48) = wp.z + gp.z;
			float convQuat[4];
			QuatFromConvertedDir(node48b, gp.x, gp.y, gp.z, convQuat);
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			float quat[4];
			QuatFromDir(up.x, up.y, up.z, quat);
			quatIntoFrame(quat);
		}
		else if (poll1Is(0x21))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x1D4);
			uint32_t word48 = 0;
			PollWord_869E80(node, 0x48, word48);
			Vector4f wp;
			if (Node* node48 = WordNode(word48))
				node48->GetWorldPos(wp);
			FrameFloat(thread, 0x40) = wp.x;
			FrameFloat(thread, 0x44) = wp.y;
			FrameFloat(thread, 0x48) = wp.z;
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			float quat[4];
			QuatFromDir(up.x, up.y, up.z, quat);
			quatIntoFrame(quat);
		}
		else if (poll1Is(0x28) || poll1Is(0x29))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x350);
		}

		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		FireFrameTriggerF6(thread);
		done();
	}

	//  Purpose: paired state for method 0x534 @0x678050 (objdump):
	//  per-frame destructible update. Polls property 1: while
	//  params+0x04 (health) < 1.0 ([0x9B33EC]) and the type is not
	//  4, journals 0 and sets params+0x04 = 1.0. Sets frame word
	//  0 = 1, runs HasPropertyId (@0x86A130, Cache params+0xCC
	//  word) on the params+0x0C node; when present and its
	//  property 0 == 0x14 clears the frame slot ([result]),
	//  else when that frame slot is set polls property 0x62D
	//  (@0x86A6A0) and fires 0x52C on the polled node. Then
	//  polls 0x12DC (@0x86A6A0) and property 0x14: either gate
	//  exits. Local_676C30 gates the rest (0 -> fire 0x52D and
	//  exit); params+0x28 == 2 journals 0/3, scales
	//  params+0x04 by 0.1 ([0x9B38F4]) and params+0x10 vec by
	//  0.05 ([0x9B3BE8]). A non-zero params+0x10 vec is pushed
	//  via AddScriptProperty (@0x869EA0 prop 0) and
	//  CallPropertySetter (@0x86A6C0 prop 0x5F7) on the
	//  property-0xF5 node. Health accumulation: property 1 == 1
	//  (or property 0x1300 == 0) adds the 0x618 float to the
	//  0x618 property (x0.1-scaled when the params+0x0C node
	//  exists with property 0 != 1); journals 7/8 copy
	//  properties 0x619/0x618 into params+0x30/+0x34. Property 5
	//  node present -> fire 0x17B on it, else fire 0x225 with
	//  {1 - params+0x34/params+0x30} on this node; then fire
	//  0x52D. When 0x618 < 0x619 and property 0x12EB == 0: low
	//  branch (poll 0xABA + property 5, fire 0x52F, AddScript
	//  Property of params+0x10 vec on the 0xF5 node, fire 0x529
	//  on it). Otherwise: property-5 node -> fire 0x184;
	//  AddScriptProperty props 2/3 (params+0x0C/+0x08 words);
	//  property 0x1303 branch (disable-flag sweeps via
	//  Helper_62E110/@Helper_62E140 under CommonScriptNode,
	//  fires 0x31D/0x31C/0x52E/0x52F), property 0x1304 branch
	//  (set 0x12DE=1, fire 0x31D, set 0x2D=2, fire 0x52E), else
	//  set 0x12DE=1, poll 0x12EB, property-0x48 node ->
	//  Helper_62E140, then install (Handler_677FF0,
	//  Handler_676BA0) phase -1 (@0x48CDF0, slot 89). Native
	//  callstack-ref gates bail to Decrease throughout.
	static void State_678050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		auto PF = [&](const int off) -> float& {
			return *(float*)&parameters[off / sizeof(uint32_t)];
		};
		auto PW = [&](const int off) -> uint32_t& {
			return parameters[off / sizeof(uint32_t)];
		};

		uint32_t typeWord = 0;
		PollWord_869E80(node, 1, typeWord);
		if (1.0f > PF(0x04) && typeWord != 4)
		{
			node->_86B4B0(0);
			PF(0x04) = 1.0f;
		}

		FrameWord(thread, 0x00) = 1;
		Node* const paramCNode = ParamNode(node, 0x0C);
		int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
		if (paramCNode)
			paramCNode->HasPropertyId(hasArgs);
		const int slotIndex = (hasArgs[0] != 0) ? 1 : 0;
		bool clearedSlot = false;
		if (hasArgs[0] != 0)
		{
			uint32_t prop0 = 0;
			PollWord_869E80(paramCNode, 0, prop0);
			if (prop0 == 0x14)
			{
				FrameWord(thread, slotIndex * 4) = 0;
				clearedSlot = true;
			}
		}
		if (!clearedSlot && FrameWord(thread, slotIndex * 4) != 0)
		{
			uint32_t word62D = 0;
			Poll86A6A0(node, 0x62D, word62D);
			if (Node* node62D = WordNode(word62D))
				node62D->TriggerGlobalScript(0x52C, nullptr);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
		}

		uint32_t word12DC = 0;
		Poll86A6A0(node, 0x12DC, word12DC);
		uint32_t word14 = 0;
		PollWord_869E80(node, 0x14, word14);
		if (word12DC == 0 || word14 != 0)
		{
			done();
			return;
		}

		int localOut = 0;
		Local_676C30(thread, &localOut);
		if (localOut == 0)
		{
			node->TriggerGlobalScript(0x52D, nullptr);
			done();
			return;
		}
		if (PW(0x28) == 2)
		{
			node->_86B4B0(0);
			PF(0x04) *= 0.1f;
			node->_86B4B0(3);
			PF(0x10) *= 0.05f;
			PF(0x14) *= 0.05f;
			PF(0x18) *= 0.05f;
		}

		if (!(PF(0x10) == 0.0f && PF(0x14) == 0.0f && PF(0x18) == 0.0f))
		{
			uint32_t wordF5 = 0;
			Poll86A6A0(node, 0xF5, wordF5);
			if (Node* nodeF5 = WordNode(wordF5))
			{
				uint32_t vecWords[4] = {PW(0x10), PW(0x14), PW(0x18), 0};
				if (nodeF5->m_ScriptEntity)
					nodeF5->AddScriptProperty(0, vecWords);
			}
			Poll86A6A0(node, 0xF5, wordF5);
			if (Node* nodeF5b = WordNode(wordF5))
				nodeF5b->CallPropertySetter(0x5F7, &PF(0x1C));
		}

		//  Health accumulation into property 0x618.
		{
			uint32_t stateWord = 0;
			PollWord_869E80(node, 1, stateWord);
			auto accumulate618 = [&](const float scale) {
				uint32_t word618 = 0;
				Poll86A6A0(node, 0x618, word618);
				const float sum = *(float*)&word618 + PF(0x04) * scale;
				node->CallPropertySetter(0x618, &sum);
			};
			if (stateWord == 1)
			{
				int hasArgs2[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				if (paramCNode)
					paramCNode->HasPropertyId(hasArgs2);
				if (hasArgs2[0] != 0)
				{
					uint32_t prop0 = 0;
					PollWord_869E80(paramCNode, 0, prop0);
					if (prop0 == 1)
						accumulate618(1.0f);
					else
						accumulate618(0.1f);
				}
				else
				{
					accumulate618(1.0f);
				}
			}
			else
			{
				uint32_t word1300 = 0;
				Poll86A6A0(node, 0x1300, word1300);
				if (word1300 == 0)
					accumulate618(1.0f);
			}
		}

		node->_86B4B0(7);
		{
			uint32_t word619 = 0;
			Poll86A6A0(node, 0x619, word619);
			PF(0x30) = *(float*)&word619;
		}
		node->_86B4B0(8);
		{
			uint32_t word618 = 0;
			Poll86A6A0(node, 0x618, word618);
			PF(0x34) = *(float*)&word618;
		}

		{
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 != 0)
			{
				PollWord_869E80(node, 5, word5);
				if (Node* node5 = WordNode(word5))
					node5->TriggerGlobalScript(0x17B, nullptr);
			}
			else
			{
				const float ratio = (PF(0x30) != 0.0f) ? PF(0x34) / PF(0x30) : 0.0f;
				float buf[4] = {1.0f - ratio, 0.0f, 0.0f, 0.0f};
				node->TriggerGlobalScript(0x225, buf);
			}
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}

		node->TriggerGlobalScript(0x52D, nullptr);
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}

		uint32_t float618 = 0, float619 = 0;
		Poll86A6A0(node, 0x618, float618);
		Poll86A6A0(node, 0x619, float619);
		if (!(*(float*)&float618 < *(float*)&float619))
		{
			done();
			return;
		}

		uint32_t word12EB = 0;
		Poll86A6A0(node, 0x12EB, word12EB);
		if (word12EB == 0)
		{
			//  Low-health branch (@0x678789).
			uint32_t wordABA = 0;
			Poll86A6A0(node, 0xABA, wordABA);
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (wordABA == 0 || word5 == 0)
			{
				done();
				return;
			}
			node->TriggerGlobalScript(0x52F, nullptr);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			uint32_t wordF5 = 0;
			Poll86A6A0(node, 0xF5, wordF5);
			if (Node* nodeF5 = WordNode(wordF5))
			{
				uint32_t vecWords[4] = {PW(0x10), PW(0x14), PW(0x18), 0};
				if (nodeF5->m_ScriptEntity)
					nodeF5->AddScriptProperty(0, vecWords);
			}
			Poll86A6A0(node, 0xF5, wordF5);
			if (Node* nodeF5b = WordNode(wordF5))
				nodeF5b->TriggerGlobalScript(0x529, nullptr);
			done();
			return;
		}

		//  Healthy branch (@0x678627...).
		{
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 != 0)
			{
				PollWord_869E80(node, 5, word5);
				if (Node* node5 = WordNode(word5))
					node5->TriggerGlobalScript(0x184, nullptr);
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
			}
		}
		{
			uint32_t value = PW(0x0C);
			if (node->m_ScriptEntity)
				node->AddScriptProperty(2, &value);
			value = PW(0x08);
			if (node->m_ScriptEntity)
				node->AddScriptProperty(3, &value);
		}

		uint32_t word1303 = 0;
		Poll86A6A0(node, 0x1303, word1303);
		if (word1303 != 0)
		{
			//  Property-0x1303 branch (@0x6788F6).
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 == 0)
			{
				done();
				return;
			}
			bool useSlowPath = true;
			if (PW(0x28) != 0)
			{
				uint32_t word1305 = 0;
				Poll86A6A0(node, 0x1305, word1305);
				if (word1305 == 0)
					useSlowPath = false;
			}
			if (!useSlowPath)
			{
				//  @0x678A70 slow path.
				uint32_t value = PW(0x0C);
				if (node->m_ScriptEntity)
					node->AddScriptProperty(2, &value);
				value = PW(0x08);
				if (node->m_ScriptEntity)
					node->AddScriptProperty(3, &value);

				uint32_t propNode = 0;
				PollWord_869E80(node, 0x49, propNode);
				{
					int slot = (int)propNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				PollWord_869E80(node, 0x48, propNode);
				{
					int slot = (int)propNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				{
					const int one = 1;
					node->CallPropertySetter(0x12DE, &one);
				}
				uint32_t wordF5 = 0;
				Poll86A6A0(node, 0xF5, wordF5);
				if (Node* nodeF5 = WordNode(wordF5))
				{
					uint32_t vecWords[4] = {PW(0x10), PW(0x14), PW(0x18), 0};
					if (nodeF5->m_ScriptEntity)
						nodeF5->AddScriptProperty(0, vecWords);
				}
				Poll86A6A0(node, 0xF5, wordF5);
				if (Node* nodeF5b = WordNode(wordF5))
				{
					int flagArgs[2] = {1, 0};
					nodeF5b->TriggerGlobalScript(0x529, flagArgs);
				}
			}
			else
			{
				//  @0x67893B fast path.
				uint32_t word5 = 0;
				PollWord_869E80(node, 5, word5);
				Node* const node5 = WordNode(word5);
				const int flagBit = node5
					? (*(const uint8_t*)((const char*)node5 + 0x11F) & 1) : 0;
				if (flagBit != 0)
				{
					done();
					return;
				}
				uint32_t propNode = 0;
				PollWord_869E80(node, 0x49, propNode);
				{
					int slot = (int)propNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &slot);
				}
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				PollWord_869E80(node, 0x48, propNode);
				{
					int slot = (int)propNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				PollWord_869E80(node, 5, propNode);
				if (Node* trigNode = WordNode(propNode))
					trigNode->TriggerGlobalScript(0x31D, nullptr);
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				PollWord_869E80(node, 5, propNode);
				if (Node* trigNode = WordNode(propNode))
					trigNode->TriggerGlobalScript(0x31C, nullptr);
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				node->TriggerGlobalScript(0x52E, nullptr);
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				node->TriggerGlobalScript(0x52F, nullptr);
				done();
				return;
			}
		}
		else
		{
			uint32_t word1304 = 0;
			Poll86A6A0(node, 0x1304, word1304);
			if (word1304 != 0)
			{
				//  Property-0x1304 branch (@0x678868).
				uint32_t word12DE = 0;
				Poll86A6A0(node, 0x12DE, word12DE);
				if (word12DE != 0)
				{
					done();
					return;
				}
				{
					const int one = 1;
					node->CallPropertySetter(0x12DE, &one);
				}
				uint32_t word5 = 0;
				PollWord_869E80(node, 5, word5);
				if (Node* node5 = WordNode(word5))
					node5->TriggerGlobalScript(0x31D, nullptr);
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
				{
					const int two = 2;
					node->CallPropertySetter(0x2D, &two);
				}
				node->TriggerGlobalScript(0x52E, nullptr);
				done();
				return;
			}

			{
				const int one = 1;
				node->CallPropertySetter(0x12DE, &one);
			}
			uint32_t word12EBb = 0;
			Poll86A6A0(node, 0x12EB, word12EBb);
			if (word12EBb != 0)
			{
				uint32_t propNode = 0;
				PollWord_869E80(node, 0x48, propNode);
				if (propNode != 0)
				{
					PollWord_869E80(node, 0x48, propNode);
					int slot = (int)propNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
					if (thread->HasCallStackRef())
					{
						done();
						return;
					}
				}
			}
		}

		//  Install tail (@0x678BBA): phase -1 pair
		//  (Handler_677FF0 thread, Handler_676BA0 state).
		if (!thread->HasCallStackRef())
			Install_48CDF0(thread, &Handler_677FF0, &Handler_676BA0, node);
		done();
	}

	//  Purpose: paired state for the second 0x533 method
	//  @0x678CE0 (objdump): installs the (Handler_676BA0,
	//  Handler_677FF0) pair in phase -1 (@0x48CDF0) for the
	//  current node against global slot 89, then
	//  DecreaseStateMessageCount.
	static void State_678CE0(ScriptThread* thread, void*)
	{
		Install_48CDF0(thread, &Handler_676BA0, &Handler_677FF0,
		               ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x533 @0x678D10 (objdump):
	//  installs the (Handler_676CE0, Handler_677FF0) pair in
	//  phase 0 (@0x48CE10) for the current node against global
	//  slot 89, then DecreaseStateMessageCount.
	static void State_678D10(ScriptThread* thread, void*)
	{
		Install_48CE10(thread, &Handler_676CE0, &Handler_677FF0,
		               ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x52E @0x678D40 (objdump):
	//  frame+0x38 = 1, frame+0x5C = 0. Polls property 0x48
	//  (@0x869E80); takes that node's world position (or this
	//  node's when absent) into frame+0x40. Builds the quat at
	//  frame+0x4C from the world-converted direction (0,0,-1)
	//  ([0x9B70C4..D0]). Property-5 gate fires 0x31B like
	//  State_6777A0. frame+0x3C = 0, then switches on property 1
	//  (re-polled per check): 0x30 -> element Cache3F0[0xC8],
	//  world orient @0x88CAE0 into frame+0x4C, up-vector
	//  (@0x487F10) converted/scaled 0.3 ([0x9B74EC]) into
	//  frame+0x40 offset, sends script -3 (@0x869E60) to the
	//  Cache params+0x254->+0x18 chain node twice with
	//  Cache3D8 elements [0xF0]/[0x204] (journal 0xD6);
	//  0x0E/0x0F -> converted (0,1,0) scaled 6.0 ([0x9B6B84])
	//  minus old frame+0x40, quat = world orient, element
	//  [0x234]; 0x4D/0x4E/0x4F -> [0x344];
	//  0x50 -> up quat, element [0x320];
	//  0x63 -> up quat, element [0x388];
	//  0x0D -> world orient quat, [0x154], converted up into
	//  frame+0x40; 0x4B -> [0x270], negated in-vector
	//  (@0x487E50) converted into frame+0x40/quat;
	//  0x58 -> up quat, [0x324]; 0x55 -> world orient, [0x348];
	//  0x56/0x57 -> world orient, [0x310];
	//  0x11/0x12/0x14/0x13/0x1A/0x39/0x45/0x46 -> frame+0x60 = 1,
	//  frame+0x38 = 0, element [0x6C], world orient of the
	//  Common params+0x84 node into frame+0x4C, fires 0xF6 on
	//  it, then element [0x2C] fires 0xF6, then send -3 with a
	//  zero-vector (@0x487F70) buffer. Shared tail fires 0xF6
	//  (when frame+0x38/+0x3C set); when frame+0x60 is set,
	//  polls property 0x62D and fires 0x52B on that node, then
	//  installs (Handler_676CE0, Local_678C00) phase 0; always
	//  ends with DecreaseStateMessageCount (callstack-ref gates
	//  bail early, as native).
	static void State_678D40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}

		FrameWord(thread, 0x38) = 1;
		FrameWord(thread, 0x5C) = 0;

		//  Initial position: property-0x48 node's world pos, or
		//  this node's when that property is absent.
		{
			Vector4f wp;
			uint32_t word48 = 0;
			PollWord_869E80(node, 0x48, word48);
			if (word48 != 0)
			{
				PollWord_869E80(node, 0x48, word48);
				if (Node* node48 = WordNode(word48))
					node48->GetWorldPos(wp);
			}
			else
			{
				node->GetWorldPos(wp);
			}
			FrameFloat(thread, 0x40) = wp.x;
			FrameFloat(thread, 0x44) = wp.y;
			FrameFloat(thread, 0x48) = wp.z;
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}

		auto quatIntoFrame = [&](const float quat[4]) {
			for (int i = 0; i < 4; ++i)
				FrameFloat(thread, 0x4C + 4 * i) = quat[i];
		};
		{
			float quat[4];
			QuatFromConvertedDir(node, 0.0f, 0.0f, -1.0f, quat);
			quatIntoFrame(quat);
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}

		//  Property-5 gate (fire 0x31B).
		{
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 != 0)
			{
				PollWord_869E80(node, 5, word5);
				if (Node* node5 = WordNode(word5))
				{
					const uint32_t flags = *(const uint32_t*)((const char*)node5 + 0x114);
					if (((flags >> 8) & 0xC0) != 0)
					{
						node5->TriggerGlobalScript(0x31B, nullptr);
						if (thread->HasCallStackRef())
						{
							done();
							return;
						}
					}
				}
			}
		}

		FrameWord(thread, 0x3C) = 0;

		auto poll1Is = [&](const uint32_t value) -> bool {
			uint32_t polled = 0;
			PollWord_869E80(node, 1, polled);
			return polled == value;
		};
		auto worldOrientIntoFrame = [&](Node* source) {
			float orient[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			if (source)
				source->GetWorldOrient((int*)orient);
			quatIntoFrame(orient);
		};
		auto convertedUpIntoFrame = [&]() {
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			float quat[4];
			QuatFromConvertedDir(node, up.x, up.y, up.z, quat);
			quatIntoFrame(quat);
		};

		if (poll1Is(0x30))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0xC8);
			worldOrientIntoFrame(node);
			{
				Vector4f up;
				if (tBuiltin)
					tBuiltin->GetUpVector(up);
				uint32_t conv[6] = {0, 0, 0, FBits(up.x), FBits(up.y), FBits(up.z)};
				node->ConvertDirectionToWorldSpace((int*)conv);
				const float cx = *(const float*)&conv[0];
				const float cy = *(const float*)&conv[1];
				const float cz = *(const float*)&conv[2];
				float quat[4];
				QuatFromDir(cx, cy, cz, quat);
				quatIntoFrame(quat);
				FrameFloat(thread, 0x40) += cx * 0.3f;
				FrameFloat(thread, 0x44) += cy * 0.3f;
				FrameFloat(thread, 0x48) += cz * 0.3f;
			}
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 != 0)
			{
				Node* const chainNode = ParamNode(
					ParamNode(CacheScriptNode, 0x254), 0x18);
				const uint32_t elemF0 = Cache3D8Elem(0xF0);
				uint32_t sendWord5 = 0;
				PollWord_869E80(node, 5, sendWord5);
				{
					uint32_t args[8] = {elemF0, sendWord5, 0, 0, 0, 0, 0, 0};
					SendScript_869E60(chainNode, -3, args);
				}
				const uint32_t elem204 = Cache3D8Elem(0x204);
				PollWord_869E80(node, 5, sendWord5);
				{
					uint32_t args[8] = {elem204, sendWord5, 0, 0, 0, 0, 0, 0};
					SendScript_869E60(chainNode, -3, args);
				}
			}
		}
		else if (poll1Is(0x0E) || poll1Is(0x0F))
		{
			{
				uint32_t conv[6] = {0, 0, 0, FBits(0.0f), FBits(1.0f), FBits(0.0f)};
				node->ConvertDirectionToWorldSpace((int*)conv);
				FrameFloat(thread, 0x40) = *(const float*)&conv[0] * 6.0f - FrameFloat(thread, 0x40);
				FrameFloat(thread, 0x44) = *(const float*)&conv[1] * 6.0f - FrameFloat(thread, 0x44);
				FrameFloat(thread, 0x48) = *(const float*)&conv[2] * 6.0f - FrameFloat(thread, 0x48);
			}
			worldOrientIntoFrame(node);
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x234);
		}
		else if (poll1Is(0x4D) || poll1Is(0x4E) || poll1Is(0x4F))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x344);
		}
		else if (poll1Is(0x50))
		{
			convertedUpIntoFrame();
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x320);
		}
		else if (poll1Is(0x63))
		{
			convertedUpIntoFrame();
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x388);
		}
		else if (poll1Is(0x0D))
		{
			worldOrientIntoFrame(node);
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x154);
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			uint32_t conv[6] = {0, 0, 0, FBits(up.x), FBits(up.y), FBits(up.z)};
			node->ConvertDirectionToWorldSpace((int*)conv);
			FrameFloat(thread, 0x40) = *(const float*)&conv[0];
			FrameFloat(thread, 0x44) = *(const float*)&conv[1];
			FrameFloat(thread, 0x48) = *(const float*)&conv[2];
			float quat[4];
			QuatFromDir(up.x, up.y, up.z, quat);
			quatIntoFrame(quat);
		}
		else if (poll1Is(0x4B))
		{
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x270);
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			uint32_t conv[6] = {0, 0, 0, FBits(-inVec.x), FBits(-inVec.y), FBits(-inVec.z)};
			node->ConvertDirectionToWorldSpace((int*)conv);
			FrameFloat(thread, 0x40) = *(const float*)&conv[0];
			FrameFloat(thread, 0x44) = *(const float*)&conv[1];
			FrameFloat(thread, 0x48) = *(const float*)&conv[2];
			float quat[4];
			QuatFromDir(-inVec.x, -inVec.y, -inVec.z, quat);
			quatIntoFrame(quat);
		}
		else if (poll1Is(0x58))
		{
			convertedUpIntoFrame();
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x324);
		}
		else if (poll1Is(0x55))
		{
			worldOrientIntoFrame(node);
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x348);
		}
		else if (poll1Is(0x56) || poll1Is(0x57))
		{
			worldOrientIntoFrame(node);
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x310);
		}
		else if (poll1Is(0x11) || poll1Is(0x12) || poll1Is(0x14) ||
		         poll1Is(0x39) || poll1Is(0x45) || poll1Is(0x46) ||
		         poll1Is(0x13) || poll1Is(0x1A))
		{
			FrameWord(thread, 0x60) = 1;
			FrameWord(thread, 0x38) = 0;
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x6C);
			worldOrientIntoFrame(ParamNode(CommonScriptNode, 0x84));

			auto fireF6OnFrameElem = [&]() {
				if (FrameWord(thread, 0x3C) == 0)
					return;
				float args[7];
				for (int i = 0; i < 3; ++i)
					args[i] = FrameFloat(thread, 0x40 + 4 * i);
				for (int i = 0; i < 4; ++i)
					args[3 + i] = FrameFloat(thread, 0x4C + 4 * i);
				if (Node* target = WordNode(FrameWord(thread, 0x3C)))
					target->TriggerGlobalScript(0xF6, args);
			};
			fireF6OnFrameElem();
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			FrameWord(thread, 0x3C) = Cache3F0Elem(0x2C);
			fireF6OnFrameElem();
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}

			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			Node* const chainNode = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x18);
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			float args[8] = {zeroVec.x, zeroVec.y, zeroVec.z, 0.0f,
			                 -1.0f, 5.0f, 0.0f, 0.0f};
			SendScript_869E60(chainNode, -3, args);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
		}

		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		FireFrameTriggerF6(thread);

		if (FrameWord(thread, 0x60) != 0)
		{
			uint32_t word62D = 0;
			Poll86A6A0(node, 0x62D, word62D);
			if (Node* node62D = WordNode(word62D))
				node62D->TriggerGlobalScript(0x52B, nullptr);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			Install_48CE10(thread, &Handler_676CE0, &Local_678C00, node);
		}

		done();
	}

	//  Purpose: paired state for method 0x11E @0x67A350 (objdump):
	//  installs the (Handler_676B50, Handler_677FF0) pair in
	//  phase -1 (@0x48CDF0) for the current node against global
	//  slot 89, then DecreaseStateMessageCount.
	static void State_67A350(ScriptThread* thread, void*)
	{
		Install_48CDF0(thread, &Handler_676B50, &Handler_677FF0,
		               ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Destroyable_Objects_AI_Ctrl", "Node", false, true);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x64b, nullptr, 0);
		inst->AddMember(0x64c, nullptr, 0);
		inst->AddMember(0x64e, nullptr, 0);
		inst->AddMember(0x12fa, nullptr, 0);
		inst->AddMember(0x12ec, nullptr, 0);
		inst->AddMember(0x12fb, (char*)"0", 0);
		inst->AddMember(0x619, (char*)"100.000000", 0);
		inst->AddMember(0x618, (char*)"0.000000", 0);
		inst->AddMember(0x676, nullptr, 0);
		inst->SetField60(&Handler_676CE0);
		inst->AddMethod(0x11e, &Handler_676B50, &State_67A350);
		inst->AddMethod(0x13a, &Handler_676CE0, &State_676E00);
		inst->AddMethod(0x13c, &Handler_676CE0, &State_676E30);
		inst->AddMethod(0x52d, &Handler_676CE0, &State_6777A0);
		inst->AddMethod(0x52e, &Handler_676CE0, &State_678D40);
		inst->AddMethod(0x52f, &Handler_676CE0, &State_676ED0);
		inst->AddMethod(0x532, &Handler_676CE0, &State_676EC0);
		inst->AddMethod(0x533, &Handler_676CE0, &State_678D10);
		inst->AddMethod(0x533, &Handler_676BA0, &State_678CE0);
		inst->AddMethod(0x534, &Handler_677FF0, &State_678050);
		inst->AddLocal(&Handler_676CE0, tEntity);
		inst->AddLocal(&Handler_676CE0, tINTEGER);
		inst->AddLocal(&Handler_676CE0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_676CE0, tNUMBER);
		inst->AddLocal(&Handler_676CE0, tVECTOR);
		inst->AddLocal(&Handler_676CE0, tVECTOR);
		inst->AddLocal(&Handler_676CE0, tVECTOR);
		inst->AddLocal(&Handler_676CE0, tINTEGER);
		inst->AddLocal(&Handler_676CE0, tTRUTH);
		inst->AddLocal(&Handler_676CE0, tEntity);
		inst->AddLocal(&Handler_676CE0, tVECTOR);
		inst->AddLocal(&Handler_676CE0, tQUATERNION);
		inst->AddLocal(&Handler_676CE0, tTRUTH);
		inst->AddLocal(&Handler_676CE0, tTRUTH);
		inst->AddLocal(&Handler_676B50, nullptr);
		inst->AddLocal(&Handler_677FF0, tTRUTH);
		inst->AddLocal(&Local_678C00, nullptr);
		inst->AddLocal(&Handler_676BA0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

Destroyable_Objects_AI_Ctrl::Create();
