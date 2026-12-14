class character_physic_ctrl : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: true when the pointer is a node currently in the
	//  asset manager's node lists. Guards raw param-slot targets:
	//  template nodes (e.g. EnemyResources/AICharacter1/PhysicCtrl
	//  hit by init_cache's start walk) still carry serialized ids
	//  in Node-valued slots (observed 0x102195) where native holds
	//  an already-resolved pointer; master_mission_ctrl
	//  IsRegisteredNode precedent.
	static bool IsRegisteredNode(Node* node)
	{
		if (!node || !g_AssetManager)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (native passes an uninitialized stack slot; missing
	//  properties leave zero here, master_mission_ctrl precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: VM pair helper @0x62E110 (the @0x44F946 thunk body at
	//  @0x62E115; barrel_respawn_manager Helper_62E110): clear the
	//  target node's Disable bit via SetFlags(flags & 0xFFE), unless
	//  the CommonScriptNode parameter at +0x88 is set. Operates on
	//  *targetSlot as a Node*; the thread argument is unused and
	//  CurrentScriptNode has been set to CommonScriptNode by the
	//  caller (Helper_579EB0).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: CollisionSphere::SetRadius (@0x571980, reached
	//  through the SecuROM thunk at its entry; body @0x571985):
	//  journals property 10 (tNUMBER) at the radius float (+0x64,
	//  CollisionSphere::m_Radius), assigns the incoming float,
	//  then calls the vtable+0x14 slot (Instantiate()). Modelled
	//  via the raw +0x64 offset / Node::Instantiate because
	//  CollisionSphere.h is not included in this translation unit
	//  (native semantics identical to CollisionSphere::SetRadius).
	static void SetRadius_571980(Node* target, float value)
	{
		if (!target)
			return;
		float* radius = reinterpret_cast<float*>((char*)target + 0x64);
		target->StoreProperty(10, radius, tNUMBER);
		*radius = value;
		target->Instantiate();
	}

	//  Purpose: CollisionSphere::SetCollisionFlags (@0x5719B0):
	//  journals property 12 (tINTEGER) with a copy of the current
	//  flags byte (+0x68, CollisionSphere::m_CollisionFlags),
	//  assigns the low byte of the incoming flags word, then
	//  calls Instantiate() (vtable+0x14). Modelled via the raw
	//  +0x68 offset (native semantics identical to
	//  CollisionSphere::SetCollisionFlags).
	static void SetCollisionFlags_5719B0(Node* target, int flags)
	{
		if (!target)
			return;
		uint8_t* flagByte = reinterpret_cast<uint8_t*>((char*)target + 0x68);
		uint8_t current = *flagByte;
		target->StoreProperty(12, &current, tINTEGER);
		*flagByte = (uint8_t)flags;
		target->Instantiate();
	}

	//  Purpose: AnimLayer::SetSpeedMultiplier (@0x5010A0) applied
	//  to a params-stored AnimLayer node: when the multiplier at
	//  +0x8C (AnimLayer::SpeedMultiplier) differs, journals
	//  property 31 (tNUMBER), then assigns. Modelled via the raw
	//  +0x8C offset because AnimLayer.h is not included in this
	//  translation unit (native semantics identical).
	static void SetSpeedMultiplier_5010A0(Node* animLayer, float value)
	{
		if (!animLayer)
			return;
		float* speed = reinterpret_cast<float*>((char*)animLayer + 0x8C);
		if (*speed != value)
			animLayer->StoreProperty(31, speed, tNUMBER);
		*speed = value;
	}

	//  Purpose: read a node's LOD fade factor (@0x571950,
	//  thiscall returning float in ST0): byte at
	//  QuadTree+0x52 (AuxQuadTree::m_LodFade) scaled by
	//  1/255 ([0x9B38E8]); zero when the node has no quad tree.
	//  Used by the large physic helpers stubbed below.
	static float Helper_571950(Node* node)
	{
		if (!node || !node->m_QuadTree)
			return 0.0f;
		const uint8_t fade = *(const uint8_t*)((const char*)node->m_QuadTree + 0x52);
		return (float)fade * 0.0039215689f;
	}

	//  Purpose: seed the params+0x1F0 node's stored word
	//  (@0x578A00, cdecl (thread, 0); thread/arg unused, globals
	//  only): value = Common params+0xC0, plus Common
	//  params+0xD0 when this node's parent is not the node in
	//  Common params+0x84 and params+0x2B4 is set; then += Common
	//  params+0xBC. Stored at *(params+0x1F0 node)+0xE8 (raw
	//  offset; the node is the parent's params+0x78 word found
	//  by Helper_579700).
	static void Helper_578A00(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		uint32_t* cp = CommonScriptNode->m_Parameters;
		uint32_t value;
		if ((uint32_t)(uintptr_t)node->m_Parent == cp[0x84 / sizeof(uint32_t)] ||
		    node->m_Parameters[0x2B4 / sizeof(uint32_t)] == 0)
			value = cp[0xC0 / sizeof(uint32_t)];
		else
			value = cp[0xD0 / sizeof(uint32_t)] + cp[0xC0 / sizeof(uint32_t)];
		value += cp[0xBC / sizeof(uint32_t)];
		Node* target = ParamNode(node, 0x1F0);
		if (target)
			*(uint32_t*)((char*)target + 0xE8) = value;
	}

	//  Purpose: snapshot the MovementCollision node's pose into
	//  parameters (@0x576510, cdecl (thread, 0); reached through
	//  the SecuROM thunk jmp *0x12AECCC at its entry, body
	//  @0x57651B): GetPos of the params+0x20C node journaled
	//  _86B4B0(0x45) into params+0x218 vec3; GetOrient into
	//  params+0x224 vec4 (_86B4B0(0x46)); the node's extrusion
	//  float at +0x58 (CollisionSphere::m_Extrusion.z) into
	//  params+0x234 (_86B4B0(0x47) then _86B4B0(0x48) around the
	//  store); params+0x210 word into params+0x238.
	static void Helper_576510(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = ParamNode(node, 0x20C);

		Vector4f pos;
		target->GetPos(pos);
		node->_86B4B0(0x45);
		*(float*)&parameters[0x218 / sizeof(uint32_t)] = pos.x;
		parameters[0x21C / sizeof(uint32_t)] = *(uint32_t*)&pos.y;
		parameters[0x220 / sizeof(uint32_t)] = *(uint32_t*)&pos.z;

		Orientation orient;
		target->GetOrient(orient);
		const float* of = (const float*)&orient;
		node->_86B4B0(0x46);
		for (int i = 0; i < 4; ++i)
			parameters[(0x224 + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&of[i];

		const float extrusion = *(const float*)((const char*)target + 0x58);
		node->_86B4B0(0x47);
		node->_86B4B0(0x48);
		*(float*)&parameters[0x234 / sizeof(uint32_t)] = extrusion;
		parameters[0x238 / sizeof(uint32_t)] = parameters[0x210 / sizeof(uint32_t)];
	}

	//  Purpose: character physic initialization (@0x579700,
	//  cdecl (thread, 0); called by State_579E70): journals
	//  _86B4B0(0) + params+0x24 = 0.0f; resolves the parent's
	//  params+0x78 node into params+0x1F0 (_86B4B0(0x3B)), clears
	//  its +0xEC word, seeds +0xF0 = 0.49 ([0x9BF6D0]),
	//  +0xB4 = 2.0 ([0x9B363C]), +0xB0 = -1.0 ([0x9B3364]) (raw
	//  offsets on that node); _86A250(0x3A, &parent) on it; then
	//  FindNode lookups (_86B4B0 journaled): self
	//  "MovementCollision"->+0x20C (0x42), "HeadCollision"->
	//  +0x250 (0x4C), "TorsoCollision"->+0x254 (0x4D),
	//  "LegsCollision"->+0x258 (0x4E); parent
	//  "NavigationBlockCollision"->+0x344 (0x7A), "Bip"->+0x25C
	//  (0x4F), "Neck"->+0x260 (0x50), "L Toe0"->+0x268 (0x52),
	//  "R Toe0"->+0x26C (0x53), "Head"->+0x264 (0x51); each step
	//  gated on thread+0x3C. Tail: _86B4B0(0x27), _86B4B0(0x28),
	//  params+0x138 = params+0x13C = 0.
	static void Helper_579700(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		auto findNode = [](Node* context, const char* name) -> Node*
		{
			if (!context)
				return nullptr;
			int args[2] = {0, (int)name};
			context->FindNode_Impl(args);
			return (Node*)(uintptr_t)(uint32_t)args[0];
		};

		node->_86B4B0(0);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = 0.0f;

		Node* parent = node->m_Parent;
		Node* physNode = ParamNode(parent, 0x78);
		if (!IsRegisteredNode(physNode))
			physNode = nullptr; //  unresolved serialized id (template)
		node->_86B4B0(0x3B);
		parameters[0x1F0 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)physNode;
		if (physNode)
			*(uint32_t*)((char*)physNode + 0xEC) = 0;
		if (thread->HasCallStackRef())
			return;

		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.49f;
		if (thread->HasCallStackRef())
			return;

		if (physNode)
		{
			//  Native writes +0xB4/+0xB0 directly (Radius/Angle
			//  in the native layout); the port layout puts
			//  m_IgnoredNodes at +0xB4, so the raw writes
			//  corrupted the vector storage (crash in
			//  IgnoreNode_Impl std::find). Use the setters.
			auto* probe = static_cast<CollisionProbe*>(physNode);
			probe->SetRadius(2.0f);
			probe->SetAngle(-1.0f);
		}

		if (physNode)
		{
			int parentWord = (int)(uintptr_t)parent;
			physNode->_86A250(0x3A, &parentWord);
		}
		if (thread->HasCallStackRef())
			return;

		struct FindStep { const char* name; int paramOffset; int journal; bool onParent; };
		const FindStep steps[10] = {
			{"MovementCollision", 0x20C, 0x42, false},
			{"HeadCollision", 0x250, 0x4C, false},
			{"TorsoCollision", 0x254, 0x4D, false},
			{"LegsCollision", 0x258, 0x4E, false},
			{"NavigationBlockCollision", 0x344, 0x7A, true},
			{"Bip", 0x25C, 0x4F, true},
			{"Neck", 0x260, 0x50, true},
			{"L Toe0", 0x268, 0x52, true},
			{"R Toe0", 0x26C, 0x53, true},
			{"Head", 0x264, 0x51, true},
		};
		for (const FindStep& step : steps)
		{
			Node* found = findNode(step.onParent ? parent : node, step.name);
			node->_86B4B0(step.journal);
			parameters[step.paramOffset / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
			if (thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(0x27);
		node->_86B4B0(0x28);
		parameters[0x138 / sizeof(uint32_t)] = 0;
		parameters[0x13C / sizeof(uint32_t)] = 0;
	}

	//  Purpose: reset/snapshot pass (@0x579EB0, cdecl
	//  (thread, 0); called by Handler_57DCF0 state 0 and by
	//  State_57E7E0): clears params+0x144/+0x1AC/+0x340/+0x140
	//  (journals 0x33/0x79/0x29 after 0x2A); snapshots the
	//  parent's GetPos into params+0x2A4 (_86B4B0(0x61)) and
	//  seeds Helper_578A00; _86A250(0x44, nullptr) on the
	//  params+0x1F0 node; copies params+0x2A4 -> +0xD0 (0x1D)
	//  -> +0xA4 (0x1A) and into parent params+0xBC (parent
	//  _86B4B0(0x2B)); parent GetOrient -> params+0xDC (0x1E)
	//  -> +0xB0 (0x1B, then 0x26); zero vec3 into
	//  params+0x12C (0x23) and +0x108; parent _86B4B0(0x29),
	//  parent params+0xB4 = 0.0f; parent _86B4B0(0x2A), parent
	//  params+0xB8 = 1, params+0x298 = 1 (_86B4B0(0x5E));
	//  _86A250(0x56) and _86A250(0x55) on the params+0x29C node
	//  with zero args words; TriggerGlobalScript(0x31E);
	//  _86B4B0(0x6F/+0x70/+0x71) + params+0x300/+0x304 = 0;
	//  zero-vector (tBuiltin GetZeroVector @487F70) vec3 into
	//  params+0x308; Rand_integer (tBuiltin @484F80, buf[1]=5)
	//  result into params+0x314 (_86B4B0(0x72)/0x75); parent
	//  SetSafePos(params+0xA4 vec3, params+0xB0 vec4) with
	//  params+0x328 = 0.0f; MovementCollision GetWorldPos ->
	//  params+0x31C (_86B4B0(0x74)); SendScript(-3) to the
	//  parent-params+0x60 node when set; Trigger(0x31E) again;
	//  SendScript(-5) to Cache params+0x280 node when parent
	//  params+0x14 == 7; Helper_62E110 on params+0x344 under
	//  CommonScriptNode; Trigger(0x5A9); SendScript(-16) to the
	//  parent. Every step gated on thread+0x3C.
	static void Helper_579EB0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto copyVec3 = [&](int dstOffset, int srcOffset)
		{
			for (int i = 0; i < 3; ++i)
				paramW(dstOffset + i * 4) = paramW(srcOffset + i * 4);
		};

		node->_86B4B0(0x2A);
		node->_86B4B0(0x33);
		paramW(0x144) = 0;
		node->_86B4B0(0x79);
		paramW(0x1AC) = 0;
		node->_86B4B0(0x29);
		paramW(0x340) = 0;
		paramW(0x140) = 0;

		Node* parent = node->m_Parent;
		Vector4f parentPos;
		parent->GetPos(parentPos);
		node->_86B4B0(0x61);
		paramW(0x2A4) = *(uint32_t*)&parentPos.x;
		paramW(0x2A8) = *(uint32_t*)&parentPos.y;
		paramW(0x2AC) = *(uint32_t*)&parentPos.z;

		Helper_578A00(thread, 0);
		if (thread->HasCallStackRef())
			return;

		Node* physNode = ParamNode(node, 0x1F0);
		if (physNode)
			physNode->_86A250(0x44, nullptr);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x1D);
		copyVec3(0xD0, 0x2A4);
		node->_86B4B0(0x1A);
		copyVec3(0xA4, 0xD0);

		parent->_86B4B0(0x2B);
		if (parent->m_Parameters)
		{
			parent->m_Parameters[0xBC / sizeof(uint32_t)] = paramW(0x2A4);
			parent->m_Parameters[0xC0 / sizeof(uint32_t)] = paramW(0x2A8);
			parent->m_Parameters[0xC4 / sizeof(uint32_t)] = paramW(0x2AC);
		}

		Orientation parentOrient;
		parent->GetOrient(parentOrient);
		const float* pof = (const float*)&parentOrient;
		node->_86B4B0(0x1E);
		for (int i = 0; i < 4; ++i)
			paramW(0xDC + i * 4) = *(uint32_t*)&pof[i];
		node->_86B4B0(0x1B);
		for (int i = 0; i < 4; ++i)
			paramW(0xB0 + i * 4) = paramW(0xDC + i * 4);
		node->_86B4B0(0x26);

		node->_86B4B0(0x23);
		paramW(0x12C) = 0;
		paramW(0x130) = 0;
		paramW(0x134) = 0;
		paramW(0x108) = 0;
		paramW(0x10C) = 0;
		paramW(0x110) = 0;

		parent->_86B4B0(0x29);
		if (parent->m_Parameters)
			parent->m_Parameters[0xB4 / sizeof(uint32_t)] = 0;

		parent->_86B4B0(0x2A);
		if (parent->m_Parameters)
			parent->m_Parameters[0xB8 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x5E);
		paramW(0x298) = 1;

		Node* node29C = ParamNode(node, 0x29C);
		if (node29C)
		{
			int zeroBuf[1] = {0};
			node29C->_86A250(0x56, zeroBuf);
		}
		if (thread->HasCallStackRef())
			return;

		if (node29C)
		{
			int zeroBuf[1] = {0};
			node29C->_86A250(0x55, zeroBuf);
		}
		if (thread->HasCallStackRef())
			return;

		node->TriggerGlobalScript(0x31E, nullptr);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x6F);
		node->_86B4B0(0x70);
		paramW(0x300) = 0;
		node->_86B4B0(0x71);
		paramW(0x304) = 0;

		Vector4f zeroVec;
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);
		else
			zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
		paramW(0x308) = *(uint32_t*)&zeroVec.x;
		paramW(0x30C) = *(uint32_t*)&zeroVec.y;
		paramW(0x310) = *(uint32_t*)&zeroVec.z;

		int randBuf[2] = {0, 5};
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		node->_86B4B0(0x72);
		paramW(0x314) = (uint32_t)randBuf[0];
		node->_86B4B0(0x75);

		*(float*)&paramW(0x328) = 0.0f;
		{
			Vector4f safePos(*(float*)&paramW(0xA4), *(float*)&paramW(0xA8),
			                 *(float*)&paramW(0xAC), 0.0f);
			float orientWords[4] = {*(float*)&paramW(0xB0), *(float*)&paramW(0xB4),
			                        *(float*)&paramW(0xB8), *(float*)&paramW(0xBC)};
			parent->SetSafePos(safePos, *reinterpret_cast<Orientation*>(orientWords));
		}
		if (thread->HasCallStackRef())
			return;

		Vector4f worldPos;
		ParamNode(node, 0x20C)->GetWorldPos(worldPos);
		node->_86B4B0(0x74);
		paramW(0x31C) = *(uint32_t*)&worldPos.x;
		paramW(0x320) = *(uint32_t*)&worldPos.y;
		paramW(0x324) = *(uint32_t*)&worldPos.z;
		if (thread->HasCallStackRef())
			return;

		Node* node60 = ParamNode(parent, 0x60);
		if (node60)
		{
			SendScript(node60, -3, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		node->TriggerGlobalScript(0x31E, nullptr);
		if (thread->HasCallStackRef())
			return;

		if (parent->m_Parameters &&
		    (int)parent->m_Parameters[0x14 / sizeof(uint32_t)] == 7)
		{
			SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		{
			int targetWord = (int)paramW(0x344);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &targetWord);
		}
		if (thread->HasCallStackRef())
			return;

		node->TriggerGlobalScript(0x5A9, nullptr);
		if (thread->HasCallStackRef())
			return;

		SendScript(parent, -16, nullptr);
	}

	//  Purpose: DEVIATION (documented stub): large physic pose
	//  helper @0x576730 (cdecl (thread, 0), ~1848 disasm lines;
	//  snapshots the params+0x20C node world/local poses via
	//  GetPos/GetWorldPos/SetPos/SetOrient/SetWorldPos/
	//  SetWorldOrient and the pair helper @0x6294B0, journals
	//  0x79). Called by State_57F820 and State_58CD40. The body
	//  is a long float-math pose-blend sequence not statically
	//  recoverable within this port pass; this no-op stub is
	//  accepted pending a runtime capture (Lever_Root precedent
	//  for documented stubs). Callers still Decrease.
	static void Helper_576730(ScriptThread*, int)
	{
	}

	//  Purpose: DEVIATION (documented stub): SecuROM-thunked
	//  helper @0x5734A0 (cdecl (thread, args2), thunk
	//  jmp *0x12AECA0 at entry, ~696 lines; gates on
	//  params+0x144, journals 0x1A/0x2F/0x30/0x33, world-pos /
	//  world-orient snapshot helpers @88CA80/@88CAE0 and
	//  ConvertToWorldSpace @88C960). Called by State_57E800
	//  with a 2-word args copy. No-op stub, see Helper_576730.
	static void Helper_5734A0(ScriptThread*, int*)
	{
	}

	//  Purpose: DEVIATION (documented stub): large helper
	//  @0x57C220 (cdecl (thread, buf), ~1461 lines; buf[2] =
	//  Scene::TimePassed on entry, journals 0x1E/0x17/0x58/0xA,
	//  quat helpers @4659A0/@465AA0/@46BA10/@46BB10, sends and
	//  polls on Cache/Common chain nodes). Called by
	//  State_57E840. No-op stub, see Helper_576730.
	static void Helper_57C220(ScriptThread*, int*)
	{
	}

	//  Purpose: DEVIATION (documented stub): SecuROM-thunked
	//  helper @0x578A60 (cdecl (thread, out), thunk
	//  jmp *0x12AE828 at entry, ~735 lines; Cache-chain sends/
	//  polls, journals 0x6D/0x84, ConvertDirectionToWorldSpace,
	//  world-pos snapshot). Called by State_57E910 on its
	//  non-Trigger path. No-op stub, see Helper_576730.
	static void Helper_578A60(ScriptThread*, int*)
	{
	}

	//  Purpose: DEVIATION (documented stub): SecuROM-thunked
	//  physic step helper @0x58ABA0 (cdecl (thread, buf),
	//  thunk jmp *0x12AEA90 at entry, ~1013 lines, recursive;
	//  gates on params+0x35C, journals 0x3/0x43/0x7E/0x78/0x2,
	//  @586CE0 sub-step, SetPos/SetOrient). Called by
	//  State_58CD40 with buf[0] = params+0x294. No-op stub,
	//  see Helper_576730.
	static void Helper_58ABA0(ScriptThread*, int*)
	{
	}

	//  Purpose: park thread handler @0x571A70 (field_60;
	//  thread handler for methods 0x13A/0x13B/0x13C/0x13D/0x1D7):
	//  no AdjustStackSize on state 0, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) @48E8F0 (-1 pops the
	//  callstack, 1 returns), every other path parks:
	//  state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime @48CD00, sleep deadline -1. No stack-size
	//  decrement on the pop paths (Lever_Root Handler_728D10
	//  shape).
	static void Handler_571A70(ScriptThread* thread)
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

	//  Purpose: thread handler @0x571DF0 (thread handler for
	//  method 0x11E; transition target stored by State_57E6A0):
	//  state 0 journals _86B4B0(0x3D) on this node and clears
	//  params+0x1F8, then parks like Handler_571A70 (states 1/2
	//  gate pop(2), default pops, state=1 + sleep epilogue).
	static void Handler_571DF0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			node->_86B4B0(0x3D);
			node->m_Parameters[0x1F8 / sizeof(uint32_t)] = 0;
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

	//  Purpose: main thread handler @0x57DCF0 (jump table
	//  @0x57DFBC; thread handler for the 0x57DCF0 methods):
	//  state 0 AdjustStackSize(0x5A), seeds five quaternion
	//  locals (0,0,0,1) at local byte offsets 0x00/0x54/0x7C/
	//  0x108/0x124, journals _86B4B0(0x5D), params+0x294 = 0,
	//  runs Helper_579EB0 (reset pass above); gate pop(1);
	//  Helper_576510 (MovementCollision snapshot); gate
	//  pop(2); _86B4B0(0x3D) + params+0x1F8 = 1. States 1/2
	//  enter at the pop(1)/pop(2) gates, 3/4 at pop(4);
	//  success epilogue state=3 + SetSleepTime(-1.0f, false)
	//  @48F2E0; pop paths decrement the stack size by 0x5A
	//  and PopFromCallstack.
	static void Handler_57DCF0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(0x5A);
			const int quatOffsets[5] = {0x00, 0x54, 0x7C, 0x108, 0x124};
			for (int g = 0; g < 5; ++g)
			{
				const int base = quatOffsets[g] / 4;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 0)) = 0.0f;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 1)) = 0.0f;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 2)) = 0.0f;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 3)) = 1.0f;
			}
			node->_86B4B0(0x5D);
			parameters[0x294 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_579EB0(thread, 0);
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}
		goto EPILOGUE;

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_576510(thread, 0);

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x3D);
		parameters[0x1F8 / sizeof(uint32_t)] = 1;

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
		return;

	POP_EXIT:
		for (int i = 0; i < 0x5A; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x11E (@0x588360,
	//  objdump): StoreMethodInformation (@48CDF0: field_4=-1)
	//  pairing @571DF0 -> @57DCF0 on CurrentScriptNode with
	//  this script (GlobalScriptsArray[399] @[0xA3BDE0]);
	//  tail DecreaseStateMessageCount.
	static void State_588360(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_571DF0, -1, &Handler_57DCF0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("character_physic_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x57E6A0,
	//  objdump): StoreMethodInformation (@48CDF0: field_4=-1)
	//  pairing @57DCF0 -> @571DF0 on CurrentScriptNode with
	//  this script (GlobalScriptsArray[399]); tail decrease.
	static void State_57E6A0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_57DCF0, -1, &Handler_571DF0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("character_physic_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x579E70,
	//  objdump): runs Helper_579700 (collision-node resolution
	//  above); when no callstack ref: StoreMethodInformation
	//  (@48CE10: field_4=0) pairing @571A70 -> @571DF0 on
	//  CurrentScriptNode with this script; tail decrease.
	static void State_579E70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Helper_579700(thread, 0);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_571A70, 0, &Handler_571DF0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("character_physic_ctrl"));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x571C80,
	//  objdump): _86B4B0(0x6F) + params+0x300 = 0;
	//  _86B4B0(0x70) + params+0x304 = 0; _86B4B0(0x71) + zero
	//  vec3 into params+0x308..0x310 (constants
	//  [0x9B7084..8C]); Rand_integer (tBuiltin @484F80,
	//  buf[1]=5) result into params+0x314 (_86B4B0(0x72));
	//  _86B4B0(0x5F) + params+0x29C =
	//  parent-params+0x48 word; _86B4B0(0x60) + params+0x2A0 =
	//  grandparent node (parent+0x40); tail decrease.
	static void State_571C80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x6F);
		parameters[0x300 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x70);
		parameters[0x304 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x71);
		parameters[0x308 / sizeof(uint32_t)] = 0;
		parameters[0x30C / sizeof(uint32_t)] = 0;
		parameters[0x310 / sizeof(uint32_t)] = 0;

		int randBuf[4] = {0, 5, 0, 0};
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		node->_86B4B0(0x72);
		parameters[0x314 / sizeof(uint32_t)] = (uint32_t)randBuf[0];

		Node* parent = node->m_Parent;
		node->_86B4B0(0x5F);
		parameters[0x29C / sizeof(uint32_t)] = ParamNode(parent, 0x48)
			? (uint32_t)(uintptr_t)ParamNode(parent, 0x48) : 0;
		node->_86B4B0(0x60);
		parameters[0x2A0 / sizeof(uint32_t)] = parent
			? (uint32_t)(uintptr_t)parent->m_Parent : 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x571AE0,
	//  objdump): three ClearNodePairIfTaggedForUnload steps
	//  (@629490 under CommonScriptNode, journaled _86B4B0(5)/
	//  (8)/(0x38)) refreshing params+0x38/+0x54/+0x1DC, each
	//  gated on thread+0x3C; then _86B4B0(0x6F) +
	//  params+0x300 = 0; when params+0x144 is set and tagged
	//  for unload (@88D490): SendScript(-6, &parentWord) to
	//  Cache params+0x254 node's params+0x54 node, gate, then
	//  _86B4B0(0x2A) + params+0x144 = 0, _86B4B0(0x33) +
	//  params+0x1AC = 0, _86B4B0(0x29) + params+0x140 = 0;
	//  common tail _86B4B0(0x2C) + params+0x154 = 1; decrease.
	static void State_571AE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const int pairOffsets[3] = {0x38, 0x54, 0x1DC};
		const int pairJournals[3] = {5, 8, 0x38};
		for (int step = 0; step < 3; ++step)
		{
			uint32_t pair[2] = {0, parameters[pairOffsets[step] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(pairJournals[step]);
			parameters[pairOffsets[step] / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(0x6F);
		parameters[0x300 / sizeof(uint32_t)] = 0;

		Node* taggedNode = ParamNode(node, 0x144);
		bool tagged = false;
		if (taggedNode)
			tagged = taggedNode->GetIsTaggedForUnload();
		if (tagged)
		{
			int parentWord = (int)(uintptr_t)node->m_Parent;
			Node* cacheNode = ParamNode(CacheScriptNode, 0x254);
			SendScript(ParamNode(cacheNode, 0x54), -6, &parentWord);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			node->_86B4B0(0x2A);
			parameters[0x144 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x33);
			parameters[0x1AC / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x29);
			parameters[0x140 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(0x2C);
		parameters[0x154 / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x571C50,
	//  objdump): _86B4B0(0x6F) on CurrentScriptNode,
	//  params+0x300 = 0; tail DecreaseStateMessageCount.
	static void State_571C50(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x6F);
		node->m_Parameters[0x300 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: DEVIATION (documented stub): paired state for
	//  method 0x1A0 (@0x57DFD0, ~461 lines; entered right after
	//  Handler_57DCF0's jump table): when args[0] != 12 it only
	//  decreases; otherwise SendScript(-5) to Cache
	//  params+0x280 node, PollWord property 4 of the parent's
	//  params+0x58 node, TriggerGlobalScript(0x176) on it when
	//  set, a Cache params+0x264/+0x2E0-node TriggerGlobalScript
	//  (0x1C9) sequence, then a GetOrient/sin-cos
	//  (@4659A0/@465AA0) quat-tilt/SetOrient block (journals
	//  0x6D/0x1E/0x1C/0x1B/0x1F). The args==12 guard below is
	//  faithful; the body is stubbed (see Helper_576730).
	static void State_57DFD0(ScriptThread* thread, void* args)
	{
		if (*(const int*)args != 12)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x571D70,
	//  objdump): SendScript(-5, {CurrentScriptNode, 12}) to
	//  Cache params+0x254 node's params+0x50 node; gate; then
	//  AnimLayer::SetSpeedMultiplier(0.95f) (@5010A0) on the
	//  parent's params+0x48 and params+0x4C words; tail decrease.
	static void State_571D70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int sendBuf[2] = {(int)(uintptr_t)node, 12};
		Node* cacheNode = ParamNode(CacheScriptNode, 0x254);
		SendScript(ParamNode(cacheNode, 0x50), -5, sendBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* parent = node->m_Parent;
		SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		SetSpeedMultiplier_5010A0(ParamNode(parent, 0x4C), 0.95f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24F (@0x57E910,
	//  objdump): when params+0x2F8 nonzero, only decrease.
	//  Else SendScript(-5) to Cache params+0x280 node; poll
	//  property 4 of the parent's params+0x58 node into local
	//  slot 7; flag slot 8 = (Cache params+0x258 node's
	//  params+0x24 word set, and Common params+0x84 node's
	//  params+0x48 node's params+0x6C != 0x18); when flagged,
	//  TriggerGlobalScript(0x1DB, {0}) on the slot-7 node's
	//  property-0xF5 node; else Helper_578A60 (stubbed above).
	//  Tail decrease.
	static void State_57E910(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		if (parameters[0x2F8 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* parent = node->m_Parent;
		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(parent, 0x58), 4, pollWord);
		thread->CurrentLocalSlot(7) = (int)pollWord;

		int flag = 0;
		Node* cache258 = ParamNode(CacheScriptNode, 0x258);
		uint32_t word24 = cache258 && cache258->m_Parameters
			? cache258->m_Parameters[0x24 / sizeof(uint32_t)] : 0;
		if (word24 != 0)
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* node48 = ParamNode(common84, 0x48);
			uint32_t word6C = node48 && node48->m_Parameters
				? node48->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
			if (word6C != 0x18)
				flag = 1;
		}
		thread->CurrentLocalSlot(8) = flag;

		if (flag != 0)
		{
			Node* slot7Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(7);
			uint32_t propWord = 0;
			if (slot7Node)
				slot7Node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propWord);
			int zeroArg[1] = {0};
			Node* propNode = (Node*)(uintptr_t)propWord;
			if (propNode)
				propNode->TriggerGlobalScript(0x1DB, zeroArg);
		}
		else
		{
			int outBuf[1] = {0};
			Helper_578A60(thread, outBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x31E (@0x57E710,
	//  objdump): _86B4B0(0x10), params+0x7C = 0; then
	//  CollisionSphere::SetCollisionFlags (@5719B0) on the
	//  params+0x20C node with Common params+0xD8 + +0xC0 +
	//  +0xBC; tail decrease.
	static void State_57E710(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0x10);
		parameters[0x7C / sizeof(uint32_t)] = 0;
		uint32_t flags = 0;
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			uint32_t* cp = CommonScriptNode->m_Parameters;
			flags = cp[0xD8 / sizeof(uint32_t)] + cp[0xC0 / sizeof(uint32_t)] +
			        cp[0xBC / sizeof(uint32_t)];
		}
		SetCollisionFlags_5719B0(ParamNode(node, 0x20C), (int)flags);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x334 (@0x57F820,
	//  objdump): runs Helper_576730 (stubbed above), then tail
	//  DecreaseStateMessageCount.
	static void State_57F820(ScriptThread* thread, void*)
	{
		Helper_576730(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: DEVIATION (documented stub): paired state for
	//  method 0x523 (@0x57EA20, ~758 lines): gates on the
	//  parent node's params+0x14 == 7, polls/sends on
	//  Cache/Common chain nodes, GetWorldPos /
	//  ConvertDirectionToWorldSpace (@88CA80/@88C9C0) and
	//  contact helpers (@88CD10/@88CD30/@88CED0/@88D0A0),
	//  journal 0xF6. No-op stub + decrease (see Helper_576730).
	static void State_57EA20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: DEVIATION (documented stub): paired state for
	//  method 0x5A2 (@0x595F90, ~5650 lines, the per-frame
	//  physic update for all body-part systems; journals
	//  0x79/0x1F/0x1C/0x1D/0x61/0x76/0x12/0x49/0x2A/0x24/0x54/
	//  0x5D/0x1/0x2/0x5E/0x1E/0x20/0x64..., calls
	//  Helper_576510/576730/58ABA0/592860, sin/cos/acos leaves
	//  and SetPos/SetOrient/SetWorldPos family). No-op stub +
	//  decrease (see Helper_576730).
	static void State_595F90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5A9 (@0x57E7A0,
	//  objdump): CollisionSphere::SetRadius(0.3f) (@571980)
	//  on the params+0x258 node, then on params+0x254; tail
	//  DecreaseStateMessageCount.
	static void State_57E7A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		SetRadius_571980(ParamNode(node, 0x258), 0.3f);
		SetRadius_571980(ParamNode(node, 0x254), 0.3f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5AB (@0x57E760,
	//  objdump): CollisionSphere::SetRadius(0.1f) (@571980)
	//  on the params+0x254 node, then on params+0x258; tail
	//  DecreaseStateMessageCount.
	static void State_57E760(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		SetRadius_571980(ParamNode(node, 0x254), 0.1f);
		SetRadius_571980(ParamNode(node, 0x258), 0.1f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5AC (@0x57E6D0,
	//  objdump): _86B4B0(0x10), params+0x7C = 1; then
	//  CollisionSphere::SetCollisionFlags (@5719B0) on the
	//  params+0x20C node with Common params+0xD8; tail decrease.
	static void State_57E6D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0x10);
		parameters[0x7C / sizeof(uint32_t)] = 1;
		uint32_t flags = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0xD8 / sizeof(uint32_t)] : 0;
		SetCollisionFlags_5719B0(ParamNode(node, 0x20C), (int)flags);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: DEVIATION (documented stub): paired state for
	//  method 0x5B7 (@0x58DAD0, ~1015 lines): local-slot
	//  indexed dispatch (CurrentLocalOffset), quat slerp
	//  (@46C070), Helper_578A60/5799F0/57DBD0/58ABA0/58BD20
	//  calls, journals 0x33/0x82/0x6B/0x6A/0x22/0x20/0x43/0x61/
	//  0x5/0x6/0x8/0x2A/0x49. No-op stub + decrease (see
	//  Helper_576730).
	static void State_58DAD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5F1 (@0x57E840,
	//  objdump): runs Helper_57C220 (stubbed above) with a
	//  buffer seeded with Scene::TimePassed (@A3DCC4) at word 2;
	//  gate thread+0x3C; _86B4B0(0x1B) + copy params+0xDC vec4
	//  into params+0xB0; parent SetOrient (@88DB20) with the
	//  params+0xDC vec4; tail decrease.
	static void State_57E840(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int buf[4] = {0, 0, *(int*)&Scene::TimePassed, 0};
		Helper_57C220(thread, buf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x1B);
		for (int i = 0; i < 4; ++i)
			parameters[(0xB0 + i * 4) / sizeof(uint32_t)] =
				parameters[(0xDC + i * 4) / sizeof(uint32_t)];

		float orientWords[4];
		for (int i = 0; i < 4; ++i)
			orientWords[i] = *(float*)&parameters[(0xDC + i * 4) / sizeof(uint32_t)];
		if (node->m_Parent)
			node->m_Parent->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: DEVIATION (documented stub): paired state for
	//  method 0x60E (@0x59C740, ~3716 lines): local-slot
	//  indexed physic step dispatching Helper_571E80/572B60/
	//  5734A0/575FA0/576730/57B4E0/57C220/588390/58ABA0/592860/
	//  59BC70, sin/cos/acos leaves, journals 0x44/0x43/0x1A/
	//  0x23/0x26/0x1D/0x25/0x1B/0x1E/0x17/0x59/0xA/0x54...
	//  No-op stub + decrease (see Helper_576730).
	static void State_59C740(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x610 (@0x58CD40,
	//  objdump): _86B4B0(3) on this node, params+0x30 = 0;
	//  Helper_58ABA0 (stubbed above) with buf[0] =
	//  params+0x294 under CurrentScriptNode; when no callstack
	//  ref, Helper_576730 (stubbed above); tail decrease.
	static void State_58CD40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(3);
		uint32_t word294 = node->m_Parameters[0x294 / sizeof(uint32_t)];
		node->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		int buf[1] = {(int)word294};
		Helper_58ABA0(thread, buf);
		if (!thread->HasCallStackRef())
			Helper_576730(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x63E (@0x57E7E0,
	//  objdump): runs Helper_579EB0 (reset pass) with
	//  CurrentScriptNode set, then tail
	//  DecreaseStateMessageCount.
	static void State_57E7E0(ScriptThread* thread, void*)
	{
		Helper_579EB0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x63F (@0x57E800,
	//  objdump): copies args[0..1] into a 2-word buffer, runs
	//  Helper_5734A0 (stubbed above) on it, tail decrease.
	static void State_57E800(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		int buf[2] = {data[0], data[1]};
		Helper_5734A0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: DEVIATION (documented stub): paired state for
	//  method 0x640 (@0x58CDB0, ~788 lines): copies
	//  params+0xDC vec3 into a stack buffer, sin/cos/acos
	//  leaves (@4659A0/@465AA0/@465C80), Helper_58ABA0 call,
	//  GetOrient/SetOrient (@483680/@88DB20),
	//  ConvertDirectionToWorldSpace (@88C9C0), journal 0x43.
	//  No-op stub + decrease (see Helper_576730).
	static void State_58CDB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_physic_ctrl", "Node", false, true);
		
		inst->AddMember(0xd51, nullptr, 0);
		inst->AddMember(0x1549, nullptr, 0);
		inst->AddMember(0x1601, (char*)"0.000000", 0);
		inst->AddMember(0x1602, nullptr, 0);
		inst->AddMember(0x156d, (char*)"false", 0);
		inst->AddMember(0x1543, nullptr, 0);
		inst->AddMember(0x1545, nullptr, 0);
		inst->AddMember(0x1548, nullptr, 0);
		inst->AddMember(0x1546, nullptr, 0);
		inst->AddMember(0x1603, nullptr, 0);
		inst->AddMember(0x1604, nullptr, 0);
		inst->AddMember(0x157b, nullptr, 0);
		inst->AddMember(0x1605, nullptr, 0);
		inst->AddMember(0x1606, nullptr, 0);
		inst->AddMember(0x1607, nullptr, 0);
		inst->AddMember(0x1608, nullptr, 0);
		inst->AddMember(0x1609, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0xa64, (char*)"0.040000", 0);
		inst->AddMember(0xadc, (char*)"0", 0);
		inst->AddMember(0x15b7, (char*)"false", 0);
		inst->AddMember(0x15f7, (char*)"false", 0);
		inst->AddMember(0x160a, (char*)"0.000000", 0);
		inst->AddMember(0x15bd, (char*)"0.000000", 0);
		inst->AddMember(0x15bf, (char*)"false", 0);
		inst->AddMember(0x160b, (char*)"false", 0);
		inst->AddMember(0xadf, nullptr, 0);
		inst->AddMember(0xae3, nullptr, 0);
		inst->AddMember(0xbee, nullptr, 0);
		inst->AddMember(0xae1, nullptr, 0);
		inst->AddMember(0xae5, nullptr, 0);
		inst->AddMember(0x160c, nullptr, 0);
		inst->AddMember(0x160d, (char*)"false", 0);
		inst->AddMember(0x160e, (char*)"0.300000", 0);
		inst->AddMember(0x160f, (char*)"0.000000", 0);
		inst->AddMember(0x69c, nullptr, 0);
		inst->AddMember(0x1547, nullptr, 0);
		inst->AddMember(0x1544, nullptr, 0);
		inst->AddMember(0x1565, nullptr, 0);
		inst->AddMember(0x1610, nullptr, 0);
		inst->AddMember(0x1611, nullptr, 0);
		inst->AddMember(0x69a, nullptr, 0);
		inst->AddMember(0x699, nullptr, 0);
		inst->AddMember(0x1612, nullptr, 0);
		inst->AddMember(0xade, (char*)"true", 0);
		inst->AddMember(0x15da, nullptr, 0);
		inst->AddMember(0x15db, nullptr, 0);
		inst->AddMember(0xae0, nullptr, 0);
		inst->AddMember(0xae2, nullptr, 0);
		inst->AddMember(0xae4, nullptr, 0);
		inst->AddMember(0xae6, nullptr, 0);
		inst->AddMember(0xadd, nullptr, 0);
		inst->AddMember(0x1613, nullptr, 0);
		inst->AddMember(0x1614, nullptr, 0);
		inst->AddMember(0x154b, nullptr, 0);
		inst->AddMember(0x1615, nullptr, 0);
		inst->AddMember(0x1553, nullptr, 0);
		inst->AddMember(0x156a, nullptr, 0);
		inst->AddMember(0x8bb, nullptr, 0);
		inst->AddMember(0x69b, nullptr, 0);
		inst->AddMember(0x1616, nullptr, 0);
		inst->AddMember(0x15d6, (char*)"false", 0);
		inst->AddMember(0x1617, (char*)"100.000000", 0);
		inst->AddMember(0x1618, (char*)"false", 0);
		inst->AddMember(0x1619, nullptr, 0);
		inst->AddMember(0x161a, (char*)"0", 0);
		inst->AddMember(0x161b, nullptr, 0);
		inst->AddMember(0x161c, (char*)"0.500000", 0);
		inst->AddMember(0x161d, (char*)"0.500000", 0);
		inst->AddMember(0x161e, nullptr, 0);
		inst->AddMember(0x161f, nullptr, 0);
		inst->AddMember(0x1620, nullptr, 0);
		inst->AddMember(0x1621, nullptr, 0);
		inst->AddMember(0x1622, nullptr, 0);
		inst->AddMember(0x1623, (char*)"false", 0);
		inst->AddMember(0x1624, (char*)"false", 0);
		inst->AddMember(0x7eb, nullptr, 0);
		inst->AddMember(0x69d, nullptr, 0);
		inst->AddMember(0xaf4, nullptr, 0);
		inst->AddMember(0x1625, nullptr, 0);
		inst->AddMember(0x1626, nullptr, 0);
		inst->AddMember(0xa2a, nullptr, 0);
		inst->AddMember(0x1627, nullptr, 0);
		inst->AddMember(0x1628, nullptr, 0);
		inst->AddMember(0x1629, (char*)"5", 0);
		inst->AddMember(0x162a, (char*)"0.000000", 0);
		inst->AddMember(0x162b, (char*)"2", 0);
		inst->AddMember(0x162c, (char*)"0", 0);
		inst->AddMember(0x15c0, (char*)"false", 0);
		inst->AddMember(0x15be, (char*)"true", 0);
		inst->AddMember(0x162d, (char*)"false", 0);
		inst->AddMember(0x162e, (char*)"false", 0);
		inst->AddMember(0xbd2, (char*)"2.000000", 0);
		inst->AddMember(0xaf6, (char*)"0", 0);
		inst->AddMember(0x1552, (char*)"true", 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x162f, nullptr, 0);
		inst->AddMember(0x11ac, nullptr, 0);
		inst->AddMember(0x1630, nullptr, 0);
		inst->AddMember(0x1542, (char*)"true", 0);
		inst->AddMember(0xcdb, (char*)"false", 0);
		inst->AddMember(0x1631, (char*)"0", 0);
		inst->AddMember(0x1632, (char*)"false", 0);
		inst->AddMember(0x1633, (char*)"false", 0);
		inst->AddMember(0x144, (char*)"false", 0);
		inst->AddMember(0x798, nullptr, 0);
		inst->AddMember(0x799, nullptr, 0);
		inst->AddMember(0x79a, nullptr, 0);
		inst->AddMember(0x79b, nullptr, 0);
		inst->AddMember(0x79d, (char*)"false", 0);
		inst->AddMember(0x1566, (char*)"false", 0);
		inst->AddMember(0x1634, nullptr, 0);
		inst->AddMember(0x1635, nullptr, 0);
		inst->AddMember(0x1636, nullptr, 0);
		inst->AddMember(0x1637, (char*)"0", 0);
		inst->AddMember(0x9ab, nullptr, 0);
		inst->AddMember(0x1638, nullptr, 0);
		inst->AddMember(0x15d9, nullptr, 0);
		inst->AddMember(0x1541, (char*)"false", 0);
		inst->AddMember(0x1639, nullptr, 0);
		inst->AddMember(0x163a, (char*)"5", 0);
		inst->AddMember(0x163b, (char*)"false", 0);
		inst->AddMember(0x154c, nullptr, 0);
		inst->AddMember(0x163c, nullptr, 0);
		inst->AddMember(0x163d, (char*)"0", 0);
		inst->AddMember(0x163e, (char*)"0", 0);
		inst->AddMember(0x163f, (char*)"false", 0);
		inst->AddMember(0x1640, (char*)"false", 0);
		inst->AddMember(0x1641, (char*)"false", 0);
		inst->AddMember(0x1642, (char*)"false", 0);
		inst->AddMember(0x1643, nullptr, 0);
		inst->AddMember(0x1644, (char*)"0", 0);
		inst->AddMember(0x7a6, (char*)"false", 0);
		inst->AddMember(0x1645, (char*)"false", 0);
		inst->AddMember(0x1646, (char*)"false", 0);
		inst->AddMember(0xaea, (char*)"false", 0);
		//  *(inst+0x60) = FUN_00571A70 (field_60, objdump @0x5A0838:
		//  movl $0x571a70,0x60(%esi) interleaved with the first AddMember).
		inst->SetField60(&Handler_571A70);

		//  Method registrations in @0x5A07F0 (objdump; AddMethod @48A690):
		//  0x11E (@571DF0/@588360), 0x11F (@57DCF0/@57E6A0),
		//  0x13A (@571A70/@579E70), 0x13B (@571A70/@571C80),
		//  0x13C (@571A70/@571AE0), 0x13D (@571A70/@571C50),
		//  0x1A0 (@57DCF0/@57DFD0), 0x1D7 (@571A70/@571D70),
		//  0x24F (@57DCF0/@57E910), 0x31E (@57DCF0/@57E710),
		//  0x334 (@57DCF0/@57F820), 0x523 (@57DCF0/@57EA20),
		//  0x5A2 (@57DCF0/@595F90), 0x5A9 (@57DCF0/@57E7A0),
		//  0x5AB (@57DCF0/@57E760), 0x5AC (@57DCF0/@57E6D0),
		//  0x5B7 (@57DCF0/@58DAD0), 0x5F1 (@57DCF0/@57E840),
		//  0x60E (@57DCF0/@59C740), 0x610 (@57DCF0/@58CD40),
		//  0x63E (@57DCF0/@57E7E0), 0x63F (@57DCF0/@57E800),
		//  0x640 (@57DCF0/@58CDB0). All 23 method registrations
		//  are ported here (large states @57DFD0/@57EA20/@595F90/
		//  @58DAD0/@59C740/@58CDB0 are documented stubs).
		inst->AddMethod(0x11e, &Handler_571DF0, &State_588360);
		inst->AddMethod(0x11f, &Handler_57DCF0, &State_57E6A0);
		inst->AddMethod(0x13a, &Handler_571A70, &State_579E70);
		inst->AddMethod(0x13b, &Handler_571A70, &State_571C80);
		inst->AddMethod(0x13c, &Handler_571A70, &State_571AE0);
		inst->AddMethod(0x13d, &Handler_571A70, &State_571C50);
		inst->AddMethod(0x1a0, &Handler_57DCF0, &State_57DFD0);
		inst->AddMethod(0x1d7, &Handler_571A70, &State_571D70);
		inst->AddMethod(0x24f, &Handler_57DCF0, &State_57E910);
		inst->AddMethod(0x31e, &Handler_57DCF0, &State_57E710);
		inst->AddMethod(0x334, &Handler_57DCF0, &State_57F820);
		inst->AddMethod(0x523, &Handler_57DCF0, &State_57EA20);
		inst->AddMethod(0x5a2, &Handler_57DCF0, &State_595F90);
		inst->AddMethod(0x5a9, &Handler_57DCF0, &State_57E7A0);
		inst->AddMethod(0x5ab, &Handler_57DCF0, &State_57E760);
		inst->AddMethod(0x5ac, &Handler_57DCF0, &State_57E6D0);
		inst->AddMethod(0x5b7, &Handler_57DCF0, &State_58DAD0);
		inst->AddMethod(0x5f1, &Handler_57DCF0, &State_57E840);
		inst->AddMethod(0x60e, &Handler_57DCF0, &State_59C740);
		inst->AddMethod(0x610, &Handler_57DCF0, &State_58CD40);
		inst->AddMethod(0x63e, &Handler_57DCF0, &State_57E7E0);
		inst->AddMethod(0x63f, &Handler_57DCF0, &State_57E800);
		inst->AddMethod(0x640, &Handler_57DCF0, &State_58CDB0);

		//  Local registrations in @0x5A07F0 (objdump; AddLocal
		//  @48A700, 47 pushes after the last AddMethod):
		//  (@571A70, null), (@571DF0, null), then 45 typed
		//  @57DCF0 locals in push order: tQUATERNION
		//  (A3CE98), tVECTOR (A3CEB4), tEntity (A3CEE0),
		//  tTRUTH (A3CEC4), tINTEGER (A3CEB8), tEntity,
		//  tEntity, tVECTOR x3, tQUATERNION, tTRUTH,
		//  tNUMBER, tTRUTH, tVECTOR, tQUATERNION, tVECTOR,
		//  tNUMBER x2, tVECTOR, tNUMBER, tTRUTH, tNUMBER
		//  x2, tINTEGER, tTRUTH x2, tNUMBER, tVECTOR x3,
		//  tINTEGER, tNUMBER x2, tVECTOR, tQUATERNION,
		//  tVECTOR, tQUATERNION, tVECTOR x2, tNUMBER,
		//  tTRUTH, tVECTOR, tTRUTH x2.
		inst->AddLocal(&Handler_571A70, nullptr);
		inst->AddLocal(&Handler_571DF0, nullptr);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tEntity);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tINTEGER);
		inst->AddLocal(&Handler_57DCF0, tEntity);
		inst->AddLocal(&Handler_57DCF0, tEntity);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tINTEGER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tINTEGER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_physic_ctrl::Create();