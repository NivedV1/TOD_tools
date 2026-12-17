// wind_mill script class. Native ctor @0x8512C0: Scriptbaked
// ctor 0x48A530 ("wind_mill", "Node", 0, 1),
// field_60 = 0x8509E0, 2 AddMember calls (native order),
// 2 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x8509E0, state 0x850A50
//   method 0x161: thread 0x8509E0, state 0x851290
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x8509E0.
class wind_mill : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x8509E0 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x8509E0 (methods 0x13a, 0x161). Native body is the shared park shape; body in ParkHandler.
	static void Handler_8509E0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}


	//  Purpose: matrix-to-quaternion conversion
	//  (@0x46BB10, trace/diagonal branch selection:
	//  standard trace-based conversion, bird_aictrl
	//  Helper_46BB10 precedent). Input is a 4x4
	//  row-major matrix (16 floats), output the
	//  quaternion written to out4.
	static void Helper_46BB10(const float* m, float* out4)
	{
		const float trace = m[0] + m[5] + m[10];
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f) * 2.0f;
			out4[3] = 0.25f * s;
			out4[0] = (m[9] - m[6]) / s;
			out4[1] = (m[2] - m[8]) / s;
			out4[2] = (m[4] - m[1]) / s;
		}
		else if (m[0] > m[5] && m[0] > m[10])
		{
			const float s = sqrtf(1.0f + m[0] - m[5] - m[10]) * 2.0f;
			out4[3] = (m[9] - m[6]) / s;
			out4[0] = 0.25f * s;
			out4[1] = (m[1] + m[4]) / s;
			out4[2] = (m[2] + m[8]) / s;
		}
		else if (m[5] > m[10])
		{
			const float s = sqrtf(1.0f + m[5] - m[0] - m[10]) * 2.0f;
			out4[3] = (m[2] - m[8]) / s;
			out4[0] = (m[1] + m[4]) / s;
			out4[1] = 0.25f * s;
			out4[2] = (m[6] + m[9]) / s;
		}
		else
		{
			const float s = sqrtf(1.0f + m[10] - m[0] - m[5]) * 2.0f;
			out4[3] = (m[4] - m[1]) / s;
			out4[0] = (m[2] + m[8]) / s;
			out4[1] = (m[6] + m[9]) / s;
			out4[2] = 0.25f * s;
		}
	}

	//  Purpose: sinf polynomial port @0x465AA0 and its
	//  cosf partner @0x4659A0 (465AA0(x + pi/2);
	//  character_sentry_ai precedent); used for the
	//  rotation half-angle in Handler_850AC0.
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

	//  Purpose: wind mill thread handler @0x850AC0
	//  (objdump): 6-state steering machine (jump table
	//  @0x851270) over thread local slots (slot0 angle,
	//  slot1 flag, slots2-4 direction vec, slots5-8
	//  base quat, slots9-12 quat). State 0 adjusts by
	//  13 (@0x48E6A0), seeds slots5-12 identity-style
	//  vec4s {0,0,0,1} ([0x9B70D4..E0]),
	//  SetTraverseDistance (@0x500BF0) 150.0f on this
	//  node, slot1 = 1.0f, GetInVector (@0x487E50) on
	//  tBuiltin converted via
	//  ConvertDirectionToWorldSpace (@0x88C9C0) on the
	//  Cache params+0x2A0 node into slots2-4, then gate
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when
	//  a saved callstack ref exists; -1 pop-exits dec13
	//  @0x851255, 1 returns). Body (documented
	//  reconstruction of the dense cross/matrix SSE):
	//  builds the 4x4 matrix from slots2-4 crossed with
	//  const {0,1,0,0} ([0x9B70B4..C0]), the negated
	//  slot vec, and identity, converts it with
	//  Helper_46BB10 (@0x46BB10) into slots5-8, and
	//  SetWorldOrient (@0x88E660) on the params+4 node.
	//  Gate pop(2) (state 2; states 4/5 enter at gate
	//  pop(5)) into the shared block: gain = Cache
	//  params+0x2A0 node's params+0x1A0 float;
	//  ConvertDirectionToWorldSpace on the params+8
	//  node with const {0,0,1,0} ([0x9B70C4..D0]);
	//  slot0 += (slots2-4 dot converted) * gain *
	//  TimePassed (@A3DCC4). Gate pop(3) (state 3).
	//  Rotation: halfAngle = slot0 * 0.5f (negated
	//  twice-native fld/fchs/fmul -0.5f [0x9B3B50]),
	//  sin/cos via Helper_465AA0/Helper_4659A0 with the
	//  1.1920929e-07f ([0x9CA7E0]) epsilon fallbacks
	//  (both components fall back to zero) scaling const
	//  {0,0,1,0}, SetOrient (@0x88DB20) on the
	//  params+8 node. State = 4 + frame-wait
	//  (IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1, [0xA3DCE4]/[0xA3DCE0] inline).
	//  Pop exit dec13.
	static void Handler_850AC0(ScriptThread* thread)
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
		Node* const node4 = (Node*)(uintptr_t)params[0x04 / sizeof(uint32_t)];
		Node* const node8 = (Node*)(uintptr_t)params[0x08 / sizeof(uint32_t)];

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
			for (int i = 0; i < 13; ++i)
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
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(13);
		slotF(5) = 0.0f;
		slotF(6) = 0.0f;
		slotF(7) = 0.0f;
		slotF(8) = 1.0f;
		slotF(9) = 0.0f;
		slotF(10) = 0.0f;
		slotF(11) = 0.0f;
		slotF(12) = 1.0f;
		node->SetTraverseDistance(150.0f);
		slotF(1) = 1.0f;
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int dirBuf[6] = {
				0, 0, 0,
				(int)bits(inVec.x), (int)bits(inVec.y), (int)bits(inVec.z)
			};
			Node* const cache2A0 = ParamNode(CacheScriptNode, 0x2A0);
			if (cache2A0)
				cache2A0->ConvertDirectionToWorldSpace(dirBuf);
			slotF(2) = *reinterpret_cast<const float*>(&dirBuf[0]);
			slotF(3) = *reinterpret_cast<const float*>(&dirBuf[1]);
			slotF(4) = *reinterpret_cast<const float*>(&dirBuf[2]);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float sx = slotF(2), sy = slotF(3), sz = slotF(4);
			const float crossX = -sz, crossY = 0.0f, crossZ = sx;
			const float matrix[16] = {
				crossX, crossY, crossZ, 0.0f,
				0.0f, 1.0f, 0.0f, 0.0f,
				-sx, -sy, -sz, 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f
			};
			float quat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BB10(matrix, quat);
			slotF(5) = quat[0];
			slotF(6) = quat[1];
			slotF(7) = quat[2];
			slotF(8) = quat[3];
			if (node4)
			{
				float orientF[4] = { quat[0], quat[1], quat[2], quat[3] };
				node4->SetWorldOrient(
					*reinterpret_cast<Orientation*>(orientF));
			}
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SHARED:
		{
			Node* const cache2A0 = ParamNode(CacheScriptNode, 0x2A0);
			const float gain = floatOf(ParamWord(cache2A0, 0x1A0));
			int dirBuf[6] = { 0, 0, 0, 0, 0, (int)bits(1.0f) };
			if (node8)
				node8->ConvertDirectionToWorldSpace(dirBuf);
			const float convX = *reinterpret_cast<const float*>(&dirBuf[0]);
			const float convY = *reinterpret_cast<const float*>(&dirBuf[1]);
			const float convZ = *reinterpret_cast<const float*>(&dirBuf[2]);
			const float dot = slotF(2) * convX + slotF(3) * convY +
				slotF(4) * convZ;
			slotF(0) += dot * gain * Scene::TimePassed;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float halfAngle = slotF(0) * 0.5f;
			const float sinV = Helper_465AA0(halfAngle);
			const float cosV = Helper_4659A0(halfAngle);
			const float scaleY = (sinV > 1.1920929e-07f ||
				sinV < -1.1920929e-07f) ? sinV : 0.0f;
			const float scaleW = (cosV > 1.1920929e-07f ||
				cosV < -1.1920929e-07f) ? cosV : 0.0f;
			float quat[4] = { 0.0f, 0.0f, scaleY, scaleW };
			if (node8)
				node8->SetOrient(*reinterpret_cast<Orientation*>(quat));
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}


	//  Purpose: paired state for method 0x13A (@850A50,
	//  objdump): resolves child "Top" (@0x9CA818) under the
	//  current node (@0xA3B75C) with FindNode_Impl
	//  (@0x88EB60), journals _86B4B0(0) (@0x86B4B0) and
	//  stores it into params+0x04; when the thread has no
	//  saved callstack ref ([thread+0x3C]) repeats for "fan"
	//  (@0x9CA814) with journal 1 into params+0x08;
	//  Decrease tail (@0x48CD50).
	static void State_850A50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int findArgs[2] = { 0, (int)(uintptr_t)"Top" };
		if (node)
		{
			node->FindNode_Impl(findArgs);
			node->_86B4B0(0);
			if (node->m_Parameters)
				node->m_Parameters[0x04 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (!thread->HasCallStackRef() && node)
		{
			findArgs[0] = 0;
			findArgs[1] = (int)(uintptr_t)"fan";
			node->FindNode_Impl(findArgs);
			node->_86B4B0(1);
			if (node->m_Parameters)
				node->m_Parameters[0x08 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@851290,
	//  objdump): installs the Handler_8509E0 -> Handler_850AC0
	//  pair in phase 0 (@0x48CE10) against GlobalScriptsArray
	//  [366] (@0xA3BD5C) on the current node (@0xA3B75C);
	//  Decrease tail (@0x48CD50).
	static void State_851290(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_8509E0, 0, &Handler_850AC0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[366]);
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wind_mill", "Node", false, true);

		//  *(inst+0x60) = 0x8509E0 (native ctor).
		inst->SetField60(&Handler_8509E0);

		inst->AddMember(0x12d7, nullptr, 0);
		inst->AddMember(0x9d1, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_8509E0, &State_850A50);
		inst->AddMethod(0x161, &Handler_8509E0, &State_851290);

		inst->AddLocal(&Handler_8509E0, nullptr);
		inst->AddLocal(&Handler_850AC0, tNUMBER);
		inst->AddLocal(&Handler_850AC0, tNUMBER);
		inst->AddLocal(&Handler_850AC0, tVECTOR);
		inst->AddLocal(&Handler_850AC0, tQUATERNION);
		inst->AddLocal(&Handler_850AC0, tQUATERNION);

		inst->CalculateSize();
		
		return inst;
	};
};

wind_mill::Create();
