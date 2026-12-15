//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x65D190, Handler_65B9E0 @0x65B9E0 (field_60; methods
//    0x13A/0x161), Handler_65BF00 @0x65BF00 (method 0x275 thread),
//    Handler_65CA90 @0x65CA90 (method 0x276 thread),
//    State_65BA50 @0x65BA50 (0x13A), State_65D130 @0x65D130 (0x161),
//    State_65D160 @0x65D160 (0x275), State_65D100 @0x65D100 (0x276).
//
//  Lever model script (parent Model): fourteen members (0x127C
//  "1.000000", 0x127D "150.000000", 0x127E/0x11B1/0x127F/0x1280/
//  0x7E9/0x1281/0x1210/0x1282 null, 0x5B3 true, 0x1283/0x1284/
//  0x1285 null) and seven locals (one under the park handler, five
//  under Handler_65BF00, one under Handler_65CA90). Method 0x13A
//  is the one-shot lever setup: it resolves the glow/shell nodes,
//  copies world transform pieces onto the glow node, and seeds
//  the lever orientation from the "Lever" node. The two driver
//  threads installed by the 0x161/0x275/0x276 states animate the
//  lever: Handler_65BF00 decays params+0x30 while rotating the
//  params+0x18 node by the accumulated angle, then publishes the
//  Common-params+0x84 distance factor (clamped 0.1..0.45) as
//  property 0x28 on the params+0x44 node; Handler_65CA90 fades the
//  model opacity in and drives params+0x30 up toward params+0x0C
//  with the same rotation. Null guards are port-side (native
//  dereferences directly).
class default_Lever : public Scriptbaked
{
public:
	//  Purpose: default_Lever accessor shims whose headers are not visible in
	//  the script TU (or whose Model methods are private): asm-label
	//  shims to the repo implementations (mangled names verified with
	//  nm on the engine objects; goodie_placeholder precedent), called
	//  with the node as this.
	static void ModelSetActiveTextureSet(Node* target, const unsigned int value)
	{
		((default_Lever*)(void*)target)->ModelSetActiveTextureSet(value);
	}
	void ModelSetActiveTextureSet(const unsigned int value)
		asm("_ZN5Model19SetActiveTextureSetEj");

	static float ModelGetOpacity(Node* target)
	{
		return ((default_Lever*)(void*)target)->ModelGetOpacity();
	}
	float ModelGetOpacity()
		asm("_ZNK5Model10GetOpacityEv");

	static void ModelSetOpacity(Node* target, const float value)
	{
		((default_Lever*)(void*)target)->ModelSetOpacity(value);
	}
	void ModelSetOpacity(const float value)
		asm("_ZN5Model10SetOpacityEf");

	static void ModelSetDynamicallyLit(Node* target, const bool value)
	{
		((default_Lever*)(void*)target)->ModelSetDynamicallyLit(value);
	}
	void ModelSetDynamicallyLit(const bool value)
		asm("_ZN5Model17SetDynamicallyLitEb");

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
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
	//  byteOffset (0 when the node has no parameters).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out), out zeroed first.
	static void PollWord_869E80(Node* node, const int propertyId, int& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyId, &out);
	}

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words (Goodie_Default ListElemWord shape).
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		const int scale = type ? *(const int*)((const char*)type + 0x24) : 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  clear the target node's Disable bit via SetFlags(flags &
	//  0xFFE) unless Common params+0x88 is set.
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

	//  Purpose: native @0x62E140 flag helper (character_root copy):
	//  set the target node's Disable bit via SetFlags((flags &
	//  0xFFE) | 1) unless target is this node's params+0x84,
	//  params+0x88 is set, or target is null.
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

	//  Purpose: axis-X quaternion rotation shared by both driver
	//  threads (objdump @0x65C21F/@0x65CE33): rotates the
	//  params+0x1C quaternion by (sinA, 0, 0, cosA) on the left
	//  (A = params+0x30 * -0.5) using the native float sine
	//  (@0x465AA0) and cosine (@0x4659A0), writing the result for
	//  SetOrient on the params+0x18 node.
	static void RotateLeverQuat(Node* node, uint32_t* params, const float angle)
	{
		if (!node || !params)
			return;
		const float params1C = *(const float*)&params[0x1C / sizeof(uint32_t)];
		const float params20 = *(const float*)&params[0x20 / sizeof(uint32_t)];
		const float params24 = *(const float*)&params[0x24 / sizeof(uint32_t)];
		const float params28 = *(const float*)&params[0x28 / sizeof(uint32_t)];

		//  Native sine polynomial @0x465AA0 (character_action_ctrl
		//  Helper_465AA0 copy) and cosine @0x4659A0 = sin(x + pi/2).
		auto sine465AA0 = [](float x) -> float {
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
		};
		const float sinA = sine465AA0(angle);
		const float cosA = sine465AA0(angle + 1.5707963705062866f);

		//  Native computes in raw word order (params+0x1C..+0x28
		//  as words 0..3, rotation (sin, 0, 0, cos) on the left);
		//  Orientation's memory layout is [w, x, y, z], so copy the
		//  result words back in order.
		float outWords[4];
		outWords[0] = params1C * cosA + params28 * sinA;
		outWords[1] = params20 * cosA - params24 * sinA;
		outWords[2] = params24 * cosA + params20 * sinA;
		outWords[3] = params28 * cosA - params1C * sinA;

		if (Node* const target = ParamNode(node, 0x18))
			target->SetOrient(*reinterpret_cast<Orientation*>(outWords));
	}

	//  Purpose: shared colour-node resolve used by both driver
	//  threads' first segments (objdump @0x65BF47/@0x65CB03):
	//  when params+0x34 is set and the Cache params+0x314 node's
	//  IsDisabled poll is false with Cache params+0x848/+0x84C
	//  clear, poll property 0x12 on the Cache params+0x254 node's
	//  params+0x4C node; on 0, journal 0xD6 on Cache, poll the
	//  parent node's property 2, store the Cache+0x3D8 list
	//  element at that index into slot 0, and fire script 0xE6 on
	//  the params+0x34 node with {slot0, -1}, then gate(1) for
	//  BF00 or gate(2) for CA90. Returns 1 to continue in the
	//  caller, 0 for a plain return, -1 for the release tail; the
	//  gate index is the last argument. Native also writes a 1 to
	//  a dead stack slot on the disabled/poll-nonzero paths; no
	//  observable effect.
	static int ResolveColourNode(ScriptThread* thread, Node* node, uint32_t* params,
	                             int& slot0, const int gateIndex)
	{
		if (!node || !params)
			return 1;
		if (params[0x34 / sizeof(uint32_t)] == 0)
			return 1;
		Node* const cache314 = ParamNode(CacheScriptNode, 0x314);
		if (!cache314)
			return 1;
		bool disabled = false;
		cache314->IsDisabled(&disabled);
		if (disabled)
			return 1;
		if (ParamWord(CacheScriptNode, 0x848) != 0 || ParamWord(CacheScriptNode, 0x84C) != 0)
			return 1;

		int poll = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C), 0x12, poll);
		if (poll != 0)
			return 1;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD6);
		int parentPoll = 0;
		PollWord_869E80(node->m_Parent, 2, parentPoll);
		slot0 = (int)ListElemWord(ParamWord(CacheScriptNode, 0x3D8),
		                          (DataType*)GlobalScriptsArray[65], parentPoll);
		int buf[2] = {slot0, -1};
		if (Node* const t = ParamNode(node, 0x34))
			t->TriggerGlobalScript(0xE6, buf);

		if (thread && thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(gateIndex);
			if (r == -1)
				return -1;
			if (r == 1)
				return 0;
		}
		return 1;
	}

	//  Purpose: park handler @0x65B9E0 (field_60; thread handler for
	//  methods 0x13A/0x161): state 0 falls into the park epilogue,
	//  states 1/2 gate PopFromStackAndSetCurrent(2) when a saved
	//  callstack ref exists (-1 releases, 1 returns), any other
	//  state releases. No AdjustStackSize and no stack-size drop.
	static void Handler_65B9E0(ScriptThread* thread)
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

	//  Purpose: lever driver thread @0x65BF00 (method 0x275 thread;
	//  jump table @0x65CA60, states 0..10): a seven-word frame
	//  (slot 0 entity, slot 1 number, slots 2-4 vector, slots 5-6
	//  numbers). State 0 adjusts by 7 and resolves the colour node
	//  (ResolveColourNode, gate 1). The params+0x2C/0x30 cycle
	//  (gate 3) journals 7/8, decays params+0x30 by 0.1 while it is
	//  positive, rotates the params+0x18 node's orientation by the
	//  remaining angle (RotateLeverQuat) and frame-waits in state
	//  2; at zero it falls through to fire 0x46 on this node with
	//  {params+0x3C}, gate 4 clears the active texture set and
	//  fires 0x516 on the params+0x14 node, gate 5 Helper_62E110s
	//  the params+0x44 node under Common (gate 6). The position
	//  segment (gates 7/8) measures this node against the Common
	//  params+0x84 node: slot 1 gets the squared distance, slots
	//  2-4 the normalized direction, slot 5 |direction.x|, and
	//  when the squared distance is below 100, slot 6 =
	//  distance*0.01*|direction.x| is clamped to [0.1, 0.45] and
	//  published as property 0x28 on the params+0x44 node; then
	//  state 9 frame-waits. Release drops seven stack words.
	static void Handler_65BF00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto slotF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto release = [&]()
		{
			for (int i = 0; i < 7; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto gateDone = [&](int words) -> bool
		{
			const int r = gate(words);
			if (r == 0)
				return false;
			if (r == -1)
				release();
			return true;
		};
		auto frameWait = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)state;
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};

		const int entry = (int)thread->GetCurrentStackElement()->m_Current;
		if (entry == 0) goto L0;
		if (entry == 1) goto L1;
		if (entry == 2) goto L2;
		if (entry == 3) goto L3;
		if (entry == 4) goto L4;
		if (entry == 5) goto L5;
		if (entry == 6) goto L6;
		if (entry == 7) goto L7;
		if (entry == 8) goto L8;
		if (entry == 9) goto L9;
		if (entry == 10) goto L9;
		goto Lrelease;

	L0:
		thread->AdjustStackSize(7);
		{
			const int r = ResolveColourNode(thread, node, params, slot(0), 1);
			if (r == 0)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}
		goto L1body;
	L1:
		if (gateDone(3)) return;
		goto Lc0a3;
	L1body:
		if (params[0x2C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(7);
			params[0x2C / sizeof(uint32_t)] = 1;
			goto Lc0a3;
		}
		goto Lfire46;
	L2:
	L3:
		if (gateDone(3)) return;
	Lc0a3:
		if (*(const float*)&params[0x30 / sizeof(uint32_t)] > 0.0f)
		{
			node->_86B4B0(8);
			float remaining = *(float*)&params[0x30 / sizeof(uint32_t)] - 0.1f;
			*(float*)&params[0x30 / sizeof(uint32_t)] = remaining;
			RotateLeverQuat(node, params, remaining * -0.5f);
			frameWait(2);
			return;
		}
		node->_86B4B0(8);
		params[0x30 / sizeof(uint32_t)] = 0;
	Lfire46:
		{
			int buf = (int)params[0x3C / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x46, &buf);
		}
	L4:
		if (gateDone(4)) return;
		ModelSetActiveTextureSet(node, 0);
		if (Node* const t = ParamNode(node, 0x14))
			t->TriggerGlobalScript(0x516, nullptr);
	L5:
		if (gateDone(5)) return;
		if (params[0x44 / sizeof(uint32_t)] != 0)
		{
			int target = (int)params[0x44 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			goto L6;
		}
		goto Lpos;
	L6:
		if (gateDone(6)) return;
	Lpos:
		{
			Vector4f posCommon;
			Vector4f posNode;
			if (Node* const t = ParamNode(CommonScriptNode, 0x84))
				t->GetWorldPos(posCommon);
			node->GetWorldPos(posNode);
			const float dx = posCommon.x - posNode.x;
			const float dy = posCommon.y - posNode.y;
			const float dz = posCommon.z - posNode.z;
			slotF(1) = dx * dx + dy * dy + dz * dz;
		}
	L7:
		if (gateDone(7)) return;
		{
			Vector4f posNode;
			Vector4f posCommon;
			node->GetWorldPos(posNode);
			if (Node* const t = ParamNode(CommonScriptNode, 0x84))
				t->GetWorldPos(posCommon);
			slotF(2) = posNode.x - posCommon.x;
			slotF(3) = posNode.y - posCommon.y;
			slotF(4) = posNode.z - posCommon.z;
		}
	L8:
		if (gateDone(8)) return;
		{
			float dx = slotF(2);
			float dy = slotF(3);
			float dz = slotF(4);
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 != 0.0f)
			{
				const float invLen = 1.0f / sqrtf(len2);
				dx *= invLen;
				dy *= invLen;
				dz *= invLen;
				slotF(2) = dx;
				slotF(3) = dy;
				slotF(4) = dz;
			}
			slotF(5) = fabsf(dx);
			if (slotF(1) < 100.0f)
			{
				slotF(6) = slotF(1) * 0.01f * slotF(5);
				if (params[0x44 / sizeof(uint32_t)] != 0)
				{
					float clamped = slotF(6);
					if (clamped < 0.1f)
						clamped = 0.1f;
					else if (clamped > 0.45f)
						clamped = 0.45f;
					if (Node* const t = ParamNode(node, 0x44))
						t->CallPropertySetter(0x28, &clamped);
				}
			}
		}
		frameWait(9);
		return;
	L9:
		if (gateDone(10)) return;
		goto Lpos;
	Lrelease:
		release();
		return;
	}

	//  Purpose: lever fade driver thread @0x65CA90 (method 0x276
	//  thread; jump table @0x65D0D4, states 0..10): a one-word
	//  frame. State 0 adjusts by 1 and fires 0x515 on the
	//  params+0x14 node. Gate 1 resolves the colour node
	//  (gate 2), fires 0x46 on this node with {params+0x40}, gate
	//  3 sets the active texture set from params+0x10. The opacity
	//  segment (gate 5) raises the model opacity by 0.1 toward 1.0
	//  and frame-waits in state 4; at full opacity it journals 8
	//  and zeroes params+0x30. The drive segment (gate 7) raises
	//  params+0x30 by 0.1 toward params+0x0C (rotating the
	//  params+0x18 node each frame, state 6 frame-wait); at the
	//  target it journals 8, copies params+0x0C to params+0x30,
	//  Helper_62E140s the params+0x44 node under Common (gate 8),
	//  then sleeps with SetSleepTime(-1.0f) in state 9. Release
	//  drops one stack word.
	static void Handler_65CA90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto release = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto gateDone = [&](int words) -> bool
		{
			const int r = gate(words);
			if (r == 0)
				return false;
			if (r == -1)
				release();
			return true;
		};
		auto frameWait = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)state;
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};

		const int entry = (int)thread->GetCurrentStackElement()->m_Current;
		if (entry == 0) goto M0;
		if (entry == 1) goto M1;
		if (entry == 2) goto Mgate2;
		if (entry == 3) goto M3;
		if (entry == 4) goto M45;
		if (entry == 5) goto M45;
		if (entry == 6) goto M67;
		if (entry == 7) goto M67;
		if (entry == 8) goto M8;
		if (entry == 9) goto M10;
		if (entry == 10) goto M10;
		goto Mrelease;

	M0:
		thread->AdjustStackSize(1);
		if (Node* const t = ParamNode(node, 0x14))
			t->TriggerGlobalScript(0x515, nullptr);
	M1:
		if (gateDone(1)) return;
		{
			const int r = ResolveColourNode(thread, node, params, slot(0), 2);
			if (r == 0)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}
		goto Mfire;
	Mgate2:
		if (gateDone(2)) return;
	Mfire:
		{
			int buf = (int)params[0x40 / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x46, &buf);
		}
	M2:
	M3:
		if (gateDone(3)) return;
		ModelSetActiveTextureSet(node, *(const unsigned int*)&params[0x10 / sizeof(uint32_t)]);
	M45:
		if (gateDone(5)) return;
	Lopacity:
		{
			const float opacity = ModelGetOpacity(node);
			if (opacity < 1.0f)
			{
				const float newOpacity = (opacity < 0.9f) ? (opacity + 0.1f) : 1.0f;
				ModelSetOpacity(node, newOpacity);
				frameWait(4);
				return;
			}
		}
		node->_86B4B0(8);
		params[0x30 / sizeof(uint32_t)] = 0;
	M67:
		if (gateDone(7)) return;
	Ldrive:
		if (*(const float*)&params[0x30 / sizeof(uint32_t)] < *(const float*)&params[0x0C / sizeof(uint32_t)])
		{
			node->_86B4B0(7);
			params[0x2C / sizeof(uint32_t)] = 0;
			node->_86B4B0(8);
			float raised = *(float*)&params[0x30 / sizeof(uint32_t)] + 0.1f;
			*(float*)&params[0x30 / sizeof(uint32_t)] = raised;
			RotateLeverQuat(node, params, raised * -0.5f);
			frameWait(6);
			return;
		}
		node->_86B4B0(8);
		params[0x30 / sizeof(uint32_t)] = params[0x0C / sizeof(uint32_t)];
		if (params[0x44 / sizeof(uint32_t)] != 0)
		{
			int target = (int)params[0x44 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			goto M8;
		}
		goto M10blk;
	M8:
		if (gateDone(8)) return;
	M10blk:
	M10:
		if (gateDone(10)) return;
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(-1.0f, false);
		return;
	Mrelease:
		release();
		return;
	}

	//  Purpose: paired state for method 0x13A (@0x65BA50, objdump):
	//  one-shot lever setup. Resolves "RedGlow" under the parent
	//  (journal 0xD, params+0x44); polls the parent's property 1
	//  and, on 0, resolves "Horizontal_Lever" ->
	//  "Horizontal_Lever_Selflit" under the Cache+0x368 node, else
	//  "Vertical_Lever_Selflit" -> "Vertical_Lever" (journals
	//  0xB/0xC, params+0x3C/+0x40), bailing to the Decrease tail on
	//  any saved callstack ref. Fires 0x46 on the params+0x3C node
	//  with {it}, sets this node dynamically lit (@0x8840B0) with
	//  static lighting off (vtable slot @0x65D3A0). When the glow
	//  node exists, offsets this node's position by (+1.4, +0.15)
	//  onto it (GetPos/SetPos) and copies this node's world
	//  orientation onto it; publishes property 0x28 = 0.45 there.
	//  Journals 7/2, sets params+0x2C = 1 and params+0x0C =
	//  params+0x08 * (pi/180), polls property 0x11B1 into
	//  params+0x10 (journal 3), clears the active texture set,
	//  sizes the glow sprite to {3, 3, 3, 0} (@0x8F3AA0), resolves
	//  "Effect" -> params+0x14 (journal 4) and "Lever" ->
	//  params+0x18 (journal 5), resolves "SoundEmitter" under the
	//  parent -> params+0x34 (journal 9), and copies the params
	//  +0x18 node's orientation (@0x483680, journal 6) into
	//  params+0x1C..+0x28. Decrease tail.
	static void State_65BA50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto saved = [&]() { return thread->HasCallStackRef(); };

		{
			int findArgs[2] = {0, (int)(uintptr_t)"RedGlow"};
			if (node->m_Parent)
				node->m_Parent->FindNode_Impl(findArgs);
			node->_86B4B0(0xD);
			params[0x44 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int parentPoll = 0;
		PollWord_869E80(node->m_Parent, 1, parentPoll);
		const char* const firstName = (parentPoll == 0) ? "Horizontal_Lever" : "Vertical_Lever_Selflit";
		const char* const secondName = (parentPoll == 0) ? "Horizontal_Lever_Selflit" : "Vertical_Lever";
		{
			int findArgs[2] = {0, (int)(uintptr_t)firstName};
			if (Node* const t = ParamNode(CacheScriptNode, 0x368))
				t->FindNode_Impl(findArgs);
			node->_86B4B0(0xB);
			params[0x3C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int findArgs[2] = {0, (int)(uintptr_t)secondName};
			if (Node* const t = ParamNode(CacheScriptNode, 0x368))
				t->FindNode_Impl(findArgs);
			node->_86B4B0(0xC);
			params[0x40 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const t = ParamNode(node, 0x3C))
		{
			int buf = (int)params[0x3C / sizeof(uint32_t)];
			t->TriggerGlobalScript(0x46, &buf);
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ModelSetDynamicallyLit(node, true);
		((Model*)node)->SetStaticLightingEnabled(false);

		if (params[0x44 / sizeof(uint32_t)] != 0)
		{
			Vector4f pos;
			node->GetPos(pos);
			Node* const glow = ParamNode(node, 0x44);
			if (glow)
			{
				Vector4f shifted(pos.x, pos.y + 1.4f, pos.z + 0.15f, pos.a);
				glow->SetPos(shifted);
			}
		}

		if (params[0x44 / sizeof(uint32_t)] != 0)
		{
			uint32_t orientWords[4] = {0, 0, 0, 0};
			node->GetWorldOrient((int*)orientWords);
			if (Node* const glow = ParamNode(node, 0x44))
				glow->SetWorldOrient(*reinterpret_cast<Orientation*>(orientWords));
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const glow = ParamNode(node, 0x44))
		{
			const float angle = 0.45f;
			glow->CallPropertySetter(0x28, &angle);
		}

		node->_86B4B0(7);
		node->_86B4B0(2);
		params[0x2C / sizeof(uint32_t)] = 1;
		*(float*)&params[0x0C / sizeof(uint32_t)] =
			*(const float*)&params[0x08 / sizeof(uint32_t)] * 0.01745329238474369f;
		{
			int poll = 0;
			node->GetScriptEntityPropertyValue(0x11B1, (uint8_t*)&poll);
			node->_86B4B0(3);
			params[0x10 / sizeof(uint32_t)] = (uint32_t)poll;
		}
		ModelSetActiveTextureSet(node, 0);
		if (Node* const glow = ParamNode(node, 0x44))
			((Sprite*)glow)->SetSpriteSize(Vector4f(3.0f, 3.0f, 3.0f, 0.0f));

		{
			int findArgs[2] = {0, (int)(uintptr_t)"Effect"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int findArgs[2] = {0, (int)(uintptr_t)"Lever"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int findArgs[2] = {0, (int)(uintptr_t)"SoundEmitter"};
			if (node->m_Parent)
				node->m_Parent->FindNode_Impl(findArgs);
			node->_86B4B0(9);
			params[0x34 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const lever = ParamNode(node, 0x18))
		{
			uint32_t orientWords[4] = {0, 0, 0, 0};
			lever->GetOrient(*reinterpret_cast<Orientation*>(orientWords));
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = orientWords[0];
			params[0x20 / sizeof(uint32_t)] = orientWords[1];
			params[0x24 / sizeof(uint32_t)] = orientWords[2];
			params[0x28 / sizeof(uint32_t)] = orientWords[3];
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x276 (@0x65D100, objdump):
	//  installs the Handler_65CA90 -> Handler_65BF00 pair in phase
	//  -1 (@0x48CDF0) against GlobalScriptsArray[367] (@0xA3BD60)
	//  on the current node (@0xA3B75C); Decrease tail.
	static void State_65D100(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_65CA90, -1, &Handler_65BF00,
		                               node, (Scriptbaked*)GlobalScriptsArray[367]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x65D130, objdump):
	//  installs the Handler_65B9E0 -> Handler_65BF00 pair in phase
	//  0 (@0x48CE10) against GlobalScriptsArray[367] (@0xA3BD60)
	//  on the current node; Decrease tail.
	static void State_65D130(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_65B9E0, 0, &Handler_65BF00,
		                               node, (Scriptbaked*)GlobalScriptsArray[367]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x275 (@0x65D160, objdump):
	//  installs the Handler_65BF00 -> Handler_65CA90 pair in phase
	//  -1 (@0x48CDF0) against GlobalScriptsArray[367] (@0xA3BD60)
	//  on the current node; Decrease tail.
	static void State_65D160(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_65BF00, -1, &Handler_65CA90,
		                               node, (Scriptbaked*)GlobalScriptsArray[367]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_Lever", "Model", false, true);
		inst->AddMember(0x127c, (char*)"1.000000", 0);
		inst->AddMember(0x127d, (char*)"150.000000", 0);
		inst->AddMember(0x127e, nullptr, 0);
		inst->AddMember(0x11b1, nullptr, 0);
		inst->AddMember(0x127f, nullptr, 0);
		inst->AddMember(0x1280, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x1281, nullptr, 0);
		inst->AddMember(0x1210, nullptr, 0);
		inst->AddMember(0x1282, nullptr, 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x1283, nullptr, 0);
		inst->AddMember(0x1284, nullptr, 0);
		inst->AddMember(0x1285, nullptr, 0);
		inst->SetField60(&Handler_65B9E0);
		inst->AddMethod(0x13a, &Handler_65B9E0, &State_65BA50);
		inst->AddMethod(0x161, &Handler_65B9E0, &State_65D130);
		inst->AddMethod(0x275, &Handler_65BF00, &State_65D160);
		inst->AddMethod(0x276, &Handler_65CA90, &State_65D100);
		inst->AddLocal(&Handler_65B9E0, nullptr);
		inst->AddLocal(&Handler_65BF00, tEntity);
		inst->AddLocal(&Handler_65BF00, tNUMBER);
		inst->AddLocal(&Handler_65BF00, tVECTOR);
		inst->AddLocal(&Handler_65BF00, tNUMBER);
		inst->AddLocal(&Handler_65BF00, tNUMBER);
		inst->AddLocal(&Handler_65CA90, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

default_Lever::Create();
