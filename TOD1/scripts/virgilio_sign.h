// virgilio_sign script class. Native ctor @0x8343A0: Scriptbaked
// ctor 0x48A530 ("virgilio_sign", "Node", 0, 1),
// field_60 = 0x833390, 5 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 11 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xd7: thread 0x834310, state 0x833350
//   method 0x13a: thread 0x833390, state 0x833410
//   method 0x13b: thread 0x833390, state 0x833490
//   method 0x161: thread 0x833390, state 0x834370
//   method 0x525: thread 0x8334C0, state 0x8341A0
class virgilio_sign : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @833390
	//  (thread handler for method(s) 0x13A/0x13B/0x161, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 1 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 1 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_833390(ScriptThread* thread)
	{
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
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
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

	//  Purpose: thread handler @834310
	//  (thread handler for method(s) 0xD7, objdump):
	//  State 0 sets the current state word to 1 and pushes
	//  Handler_8334C0 onto the callstack (@0x48E700, arg number 0,
	//  node = current stack element's node, dummy =
	//  GlobalScriptsArray[130] @0xA3B9AC), then returns; the pushed
	//  handler does the steering work. States 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (result 1
	//  returns, any other result pops the callstack with no
	//  stack-size decrement); other states and the no-ref case pop
	//  the callstack.
	static void Handler_834310(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_8334C0, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[130]);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			break;

		default:
			break;
		}

		thread->PopFromCallstack();
	}


	//  Purpose: virgilio thread handler @0x8334C0
	//  (thread handler for method 0x525, objdump):
	//  5-state steering machine (jump table @0x834188)
	//  over thread local slots (slot0 angle, slot1
	//  angular velocity, slot2 input, slot3 gain 50.0f,
	//  slot4 damping 0.99f, slot5 limit 1.0f, slots6-8
	//  direction vec, slots9-12 base quat, slots13-16
	//  rotation quat). State 0 adjusts by 17
	//  (@0x48E6A0), seeds slots9-16 identity-style vec4s
	//  {0,0,0,1} ([0x9B70D4..E0]), SetTraverseDistance
	//  (@0x500BF0) 150.0f (0x43160000 bits) on this node,
	//  slot3 = 50.0f ([0x9B3968]), slot4 = 0.99f
	//  ([0x9B3BE4]), slot5 = 1.0f, converts const vec
	//  {0,0,1,0} ([0x9B70C4..D0]) via
	//  ConvertDirectionToWorldSpace (@0x88C9C0) on the
	//  Cache params+0x2A0 node into slots6-8, then gate
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when
	//  a saved callstack ref exists; -1 pop-exits dec17
	//  @0x834170, 1 returns). Body: GetOrient (@0x483680)
	//  on the params+0xC node copied into slots9-12,
	//  slot0 = 1.0f, into the shared steering block
	//  (states 3/4 enter at gate pop(4)). Shared block:
	//  ConvertDirectionToWorldSpace on params+0xC node
	//  with const {1,0,0,0} ([0x9B70A4..B0]); slot2 +=
	//  (slot6*conv.x + slot7*conv.y + slot8*conv.z) *
	//  Cache params+0x2A0 node's params+0x1A0 float *
	//  5.0f ([0x9BBEC8]) (dense SSE dot, documented
	//  reconstruction). Gate pop(2) (state 2). Steering:
	//  slot1 = slot4 * ((slot2 - slot3*slot0) *
	//  TimePassed (@A3DCC4) + slot1); slot2 = 0;
	//  slot0 = clamp(slot0 + slot1*TimePassed, -slot5,
	//  slot5) with slot1 zeroed at either limit
	//  (documented reconstruction of the compare
	//  chain). Orientation block (documented
	//  reconstruction of the dense quat SSE): GetOrient
	//  on params+0xC node, normalize, axis = const
	//  {0,0,1} - normalized xyz, halfAngle = slot0 *
	//  -0.5f ([0x9B3B50]), sin/cos via
	//  Helper_465AA0/Helper_4659A0 with the
	//  1.1920929e-07f ([0x9CA570]) epsilon fallbacks
	//  (zero / raw half-angle), slots13-16 = axis-quat,
	//  final = Hamilton product, SetOrient (@0x88DB20)
	//  on params+0xC node. State = 3 + frame-wait
	//  (IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1, [0xA3DCE4]/[0xA3DCE0] inline).
	//  Pop exit dec17.
	static void Handler_8334C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + index));
		};
		auto bits = [](float v) -> uint32_t
		{
			return *reinterpret_cast<const uint32_t*>(&v);
		};
		auto floatOf = [](uint32_t v) -> float
		{
			return *reinterpret_cast<const float*>(&v);
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 17; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(17);
		slotF(9) = 0.0f;
		slotF(10) = 0.0f;
		slotF(11) = 0.0f;
		slotF(12) = 1.0f;
		slotF(13) = 0.0f;
		slotF(14) = 0.0f;
		slotF(15) = 0.0f;
		slotF(16) = 1.0f;
		node->SetTraverseDistance(150.0f);
		slotF(3) = 50.0f;
		slotF(4) = 0.99f;
		slotF(5) = 1.0f;
		{
			int dirBuf[4] = { 0, 0, (int)bits(1.0f), 0 };
			Node* const cache2A0 = ParamNode(CacheScriptNode, 0x2A0);
			if (cache2A0)
				cache2A0->ConvertDirectionToWorldSpace(dirBuf);
			slotF(6) = *reinterpret_cast<const float*>(&dirBuf[0]);
			slotF(7) = *reinterpret_cast<const float*>(&dirBuf[1]);
			slotF(8) = *reinterpret_cast<const float*>(&dirBuf[2]);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Orientation orient;
			if (nodeC)
				nodeC->GetOrient(orient);
			const float* orientF = reinterpret_cast<const float*>(&orient);
			slotF(9) = orientF[0];
			slotF(10) = orientF[1];
			slotF(11) = orientF[2];
			slotF(12) = orientF[3];
			slotF(0) = 1.0f;
		}
		goto SHARED;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SHARED:
		{
			int dirBuf[4] = { (int)bits(1.0f), 0, 0, 0 };
			if (nodeC)
				nodeC->ConvertDirectionToWorldSpace(dirBuf);
			const float convX = *reinterpret_cast<const float*>(&dirBuf[0]);
			const float convY = *reinterpret_cast<const float*>(&dirBuf[1]);
			const float convZ = *reinterpret_cast<const float*>(&dirBuf[2]);
			Node* const cache2A0 = ParamNode(CacheScriptNode, 0x2A0);
			const float gain = floatOf(ParamWord(cache2A0, 0x1A0));
			const float dot = slotF(6) * convX + slotF(7) * convY +
				slotF(8) * convZ;
			slotF(2) += dot * gain * 5.0f;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(1) = slotF(4) * ((slotF(2) - slotF(3) * slotF(0)) *
			Scene::TimePassed + slotF(1));
		slotF(2) = 0.0f;
		{
			float value = slotF(0) + slotF(1) * Scene::TimePassed;
			if (value < -slotF(5))
				value = -slotF(5);
			else if (value > slotF(5))
				value = slotF(5);
			slotF(0) = value;
			if (value == slotF(5) || value == -slotF(5))
				slotF(1) = 0.0f;
		}
		{
			Orientation orient;
			if (nodeC)
				nodeC->GetOrient(orient);
			float q[4];
			const float* orientF = reinterpret_cast<const float*>(&orient);
			q[0] = orientF[0];
			q[1] = orientF[1];
			q[2] = orientF[2];
			q[3] = orientF[3];
			const float len2 = q[0] * q[0] + q[1] * q[1] +
				q[2] * q[2] + q[3] * q[3];
			if (len2 != 0.0f)
			{
				const float invLen = 1.0f / sqrtf(len2);
				q[0] *= invLen;
				q[1] *= invLen;
				q[2] *= invLen;
				q[3] *= invLen;
			}
			const float axisX = -q[0];
			const float axisY = -q[1];
			const float axisZ = 1.0f - q[2];
			const float halfAngle = slotF(0) * -0.5f;
			const float sinV = Helper_465AA0(halfAngle);
			const float cosV = Helper_4659A0(halfAngle);
			const float scaleZ = (sinV > 1.1920929e-07f ||
				sinV < -1.1920929e-07f) ? sinV : 0.0f;
			const float scaleW = (cosV > 1.1920929e-07f ||
				cosV < -1.1920929e-07f) ? cosV : halfAngle;
			slotF(13) = axisX * scaleZ;
			slotF(14) = axisY * scaleZ;
			slotF(15) = axisZ * scaleZ;
			slotF(16) = scaleW;
			const float aw = slotF(13), ax = slotF(14);
			const float ay = slotF(15), az = slotF(16);
			float result[4];
			result[0] = aw * q[0] - ax * q[1] - ay * q[2] - az * q[3];
			result[1] = aw * q[1] + ax * q[0] + ay * q[3] - az * q[2];
			result[2] = aw * q[2] - ax * q[3] + ay * q[0] + az * q[1];
			result[3] = aw * q[3] + ax * q[2] - ay * q[1] + az * q[0];
			if (nodeC)
				nodeC->SetOrient(*reinterpret_cast<Orientation*>(result));
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}


	//  Purpose: paired state for method 0xD7 (@833350,
	//  objdump): copies the three argument words at args+0x10/
	//  0x14/0x18 into a local buffer and triggers global script
	//  0x525 (@0x86A340, pointer to that buffer) on
	//  CurrentScriptNode; tail decrease (@0x48CD50).
	static void State_833350(ScriptThread* thread, void* args)
	{
		int callArgs[3] = { 0, 0, 0 };
		const uint32_t* const data = (const uint32_t*)args;
		if (data)
		{
			callArgs[0] = (int)data[0x10 / sizeof(uint32_t)];
			callArgs[1] = (int)data[0x14 / sizeof(uint32_t)];
			callArgs[2] = (int)data[0x18 / sizeof(uint32_t)];
		}
		Trig86A340(ScriptThread::CurrentScriptNode, 0x525,
		           data ? (void*)callArgs : nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@833410,
	//  objdump): FindNode_Impl (@0x88EB60) "TargetCtrl"
	//  (0x9BDE34) on CurrentScriptNode into local slot 0
	//  (@0xA3B760); when the thread has no saved callstack ref,
	//  FindNode_Impl "Dummy02" (0x9CA5A4), journal _86B4B0(2) and
	//  store the found node into CurrentScriptNode params+0xC;
	//  tail decrease (@0x48CD50).
	static void State_833410(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		int found[2] = { 0, (int)(uintptr_t)"TargetCtrl" };
		if (node)
			node->FindNode_Impl(found);
		thread->CurrentLocalSlot(0) = found[0];

		if (!thread->HasCallStackRef())
		{
			int dummy[2] = { 0, (int)(uintptr_t)"Dummy02" };
			if (node)
			{
				node->FindNode_Impl(dummy);
				node->_86B4B0(2);
				if (node->m_Parameters)
					node->m_Parameters[0xC / sizeof(uint32_t)] = (uint32_t)dummy[0];
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@833490,
	//  objdump): triggers global script 0x11E (@0x86A340, null
	//  args) on the node held in local slot 0 (@0xA3B760) when it
	//  is non-null; tail decrease (@0x48CD50).
	static void State_833490(ScriptThread* thread, void*)
	{
		Node* const node = (Node*)(uintptr_t)thread->CurrentLocalSlot(0);
		if (node)
			node->TriggerGlobalScript(0x11E, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x834370,
	//  objdump): stores method information pairing
	//  Handler_833390 -> Handler_834310 with
	//  GlobalScriptsArray[130] (@0xA3B9AC) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_834370(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_833390, 0, &Handler_834310,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[130]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x525 (@8341A0,
	//  objdump): ConvertDirectionToWorldSpace (@0x88C9C0) of
	//  {1,0,0,0} (0x9B70A4..B0) on CurrentScriptNode params+0xC;
	//  local slot 2 += dot(args vec3, converted) * 100.0f
	//  (0x9B39C0), the native SSE accumulation order being
	//  (b2*d2 + b1*d1) + b0*d0; tail decrease (@0x48CD50).
	static void State_8341A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		Node* const nodeC = params
			? (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)]
			: nullptr;

		int dir[4] = { (int)0x3F800000u, 0, 0, 0 };
		if (nodeC)
			nodeC->ConvertDirectionToWorldSpace(dir);

		const float* const vec = (const float*)args;
		const float d0 = *reinterpret_cast<const float*>(&dir[0]);
		const float d1 = *reinterpret_cast<const float*>(&dir[1]);
		const float d2 = *reinterpret_cast<const float*>(&dir[2]);
		const float b0 = vec ? vec[0] : 0.0f;
		const float b1 = vec ? vec[1] : 0.0f;
		const float b2 = vec ? vec[2] : 0.0f;

		float& slot2 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(2));
		slot2 += ((b2 * d2 + b1 * d1) + b0 * d0) * 100.0f;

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

	//  Purpose: leftover no-op helper. None of the decoded handlers
	//  above call it and it has no documented native VA, so there is
	//  no native body to port; kept only so existing references stay
	//  valid.
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: sinf polynomial port @0x465AA0 (leaf
	//  helper; character_sentry_ai Helper_465AA0
	//  precedent) and its cosf partner @0x4659A0
	//  (465AA0(x + pi/2)); used for the orientation
	//  half-angle in Handler_8334C0.
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}

	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("virgilio_sign", "Node", false, true);

		//  *(inst+0x60) = 0x833390 (native ctor).
		inst->SetField60(&Handler_833390);

		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x12d8, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x6ed, (char*)"false", 0);

		inst->AddMethod(0xd7, &Handler_834310, &State_833350);
		inst->AddMethod(0x13a, &Handler_833390, &State_833410);
		inst->AddMethod(0x13b, &Handler_833390, &State_833490);
		inst->AddMethod(0x161, &Handler_833390, &State_834370);
		inst->AddMethod(0x525, &Handler_8334C0, &State_8341A0);

		inst->AddLocal(&Handler_833390, nullptr);
		inst->AddLocal(&Handler_834310, nullptr);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tNUMBER);
		inst->AddLocal(&Handler_8334C0, tVECTOR);
		inst->AddLocal(&Handler_8334C0, tQUATERNION);
		inst->AddLocal(&Handler_8334C0, tQUATERNION);

		inst->CalculateSize();
		
		return inst;
	};
};

virgilio_sign::Create();
