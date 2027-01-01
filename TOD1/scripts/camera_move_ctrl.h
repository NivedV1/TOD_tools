class camera_move_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	//  Used by the Cache-chain lookups in the states below. Stores
	//  that are not yet filled hold small ints (e.g. master_control
	//  params+0x64 == 0x23e at Scene::Start init_cache walks), so
	//  implausible words read as nullptr (bird_aictrl sanity-guard
	//  precedent; dereferencing 0x23e segfaulted in SendScript).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		const uintptr_t word = (uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		return (word >= 0x1000000 && (word & 3) == 0) ? (Node*)word : nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null/plausibility guards are port-side (bird_root SendScript
	//  precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Color PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one entity property into three words (@0x869E80
	//  thunk, Script->PollPropertyWord_869E80(node, id, out)); out
	//  zeroed first (native passes a reused stack slot).
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, uint32_t out[3])
	{
		out[0] = out[1] = out[2] = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out);
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property id
	//  word on a node, returning args[0] (0 for a null node,
	//  port-side guard; Trig_disabler precedent).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: camera_move_ctrl initialization @0x4B43D0
	//  (cdecl (thread, out); called by State_4B84A0): finds the
	//  "CamProbe" (@0x9BE598) node on this node's parent
	//  ([node+0x40]) via FindNode_Impl (@88EB60), journals it into
	//  params+0x1C (_86B4B0(4)); bails (out left 0) when
	//  thread+0x3C is set. Seeds the probe node via
	//  CallPropertySetter (@86A6C0): property 0xF3 = 5.0f
	//  ([0x9BBEC8]), property 0x10E = -1.0f ([0x9B3364]); journals
	//  _86B4B0(0x20), stores 0.75f ([0x9B397C]) into probe
	//  params+0xF0 and this node's params+0xB4; bails when gated.
	//  Copies CommonScriptNode ([0xA3B590]) params+0xC8 into probe
	//  params+0xE8; bails when gated. Snapshots the parent's world
	//  position (GetWorldPos @88CA80) into params+0x64..0x6C
	//  (_86B4B0(0x12)); bails when gated. Then (native execution
	//  order): _86B4B0(7), params+0x28 = params+0x24, _86B4B0(0x17),
	//  params+0x88 = 0.0f, _86B4B0(0x19), params+0x98 = 1.0f,
	//  _86B4B0(0x23), the up vector (tBuiltin GetUpVector
	//  @487F10) into params+0xC8..0xD0, _86B4B0(0x27), the zero
	//  vector (GetZeroVector @487F70) into params+0xF0..0xF8, and
	//  *out = 1. Null guards are port-side.
	static void Helper_4B43D0(ScriptThread* thread, int* out)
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

		Node* probe = findNode(node->m_Parent, "CamProbe");
		node->_86B4B0(4);
		parameters[0x1C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)probe;
		if (thread->HasCallStackRef())
			return;

		if (probe)
		{
			float five = 5.0f;
			probe->CallPropertySetter(0xF3, &five);
			float negOne = -1.0f;
			probe->CallPropertySetter(0x10E, &negOne);
		}
		node->_86B4B0(0x20);
		*(float*)&parameters[0xB4 / sizeof(uint32_t)] = 0.75f;
		if (probe && probe->m_Parameters)
			*(float*)&probe->m_Parameters[0xF0 / sizeof(uint32_t)] = 0.75f;
		if (thread->HasCallStackRef())
			return;

		if (probe && probe->m_Parameters && CommonScriptNode && CommonScriptNode->m_Parameters)
			probe->m_Parameters[0xE8 / sizeof(uint32_t)] =
				CommonScriptNode->m_Parameters[0xC8 / sizeof(uint32_t)];
		if (thread->HasCallStackRef())
			return;

		if (node->m_Parent)
		{
			Vector4f parentPos;
			node->m_Parent->GetWorldPos(parentPos);
			node->_86B4B0(0x12);
			const float* pf = (const float*)&parentPos;
			for (int i = 0; i < 3; ++i)
				parameters[(0x64 + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&pf[i];
		}
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(7);
		parameters[0x28 / sizeof(uint32_t)] = parameters[0x24 / sizeof(uint32_t)];
		node->_86B4B0(0x17);
		*(float*)&parameters[0x88 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x19);
		*(float*)&parameters[0x98 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x23);

		Vector4f upVec;
		if (tBuiltin)
			tBuiltin->GetUpVector(upVec);
		else
			upVec = Vector4f(0.0f, 1.0f, 0.0f, 0.0f);
		const float* uf = (const float*)&upVec;
		parameters[0xC8 / sizeof(uint32_t)] = *(uint32_t*)&uf[0];
		parameters[0xCC / sizeof(uint32_t)] = *(uint32_t*)&uf[1];
		parameters[0xD0 / sizeof(uint32_t)] = *(uint32_t*)&uf[2];
		node->_86B4B0(0x27);

		Vector4f zeroVec;
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);
		else
			zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
		const float* zf = (const float*)&zeroVec;
		parameters[0xF0 / sizeof(uint32_t)] = *(uint32_t*)&zf[0];
		parameters[0xF4 / sizeof(uint32_t)] = *(uint32_t*)&zf[1];
		parameters[0xF8 / sizeof(uint32_t)] = *(uint32_t*)&zf[2];

		if (out)
			*out = 1;
	}

	//  Purpose: float sine polynomial (@0x465AA0) and its cosine
	//  partner @0x4659A0 (sin(x + pi/2)); same verified leaf copies as
	//  master_control_realtime_input_ctrl. Used by Helper_4B4590.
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

	//  Purpose: world snapshot helper @0x4B6F40 (cdecl (thread, 0);
	//  called by Helper_4B74E0): stores the parent's world position
	//  into params+0x8C..0x94 (after _86B4B0(0x18)), then copies the
	//  params+0x18 node's world position/orientation onto the parent
	//  (SetWorldPos @88E600, SetWorldOrient @88E660 -> @87F240),
	//  bailing after each step while thread+0x3C is set. Finally
	//  normalizes the parent's orientation (all four components, x87
	//  order w*w+z*z+y*y+x*x, sqrt then reciprocal) and stores it
	//  back (SetOrient @88DB20).
	static void Helper_4B6F40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;

		Vector4f worldPos;
		if (parent)
			parent->GetWorldPos(worldPos);
		node->_86B4B0(0x18);
		parameters[0x8C / sizeof(uint32_t)] = *(uint32_t*)&worldPos.x;
		parameters[0x90 / sizeof(uint32_t)] = *(uint32_t*)&worldPos.y;
		parameters[0x94 / sizeof(uint32_t)] = *(uint32_t*)&worldPos.z;
		if (thread->HasCallStackRef())
			return;

		Node* source = ParamNode(node, 0x18);
		if (source)
		{
			Vector4f pos;
			source->GetWorldPos(pos);
			int wpWords[4] = {0, 0, 0, 0};
			for (int i = 0; i < 4; ++i)
				wpWords[i] = *(int*)&reinterpret_cast<const float*>(&pos)[i];
			if (parent)
				parent->SetWorldPos(wpWords);
		}
		if (thread->HasCallStackRef())
			return;

		if (source && parent)
		{
			int woWords[4] = {0, 0, 0, 0};
			source->GetWorldOrient(woWords);
			parent->SetWorldOrient(*reinterpret_cast<Orientation*>(woWords));
		}
		if (thread->HasCallStackRef())
			return;

		if (parent)
		{
			Orientation orient;
			parent->GetOrient(orient);
			const float len = sqrtf(orient.w * orient.w + orient.z * orient.z +
			                        orient.y * orient.y + orient.x * orient.x);
			const float inv = 1.0f / len;
			orient.w *= inv;
			orient.x *= inv;
			orient.y *= inv;
			orient.z *= inv;
			parent->SetOrient(orient);
		}
	}

	//  Purpose: random shake vector @0x4B49C0 (cdecl (thread,
	//  float* amplitude); called by Helper_4B7130): for each of the
	//  three components stores (Rand_number()*2.0f - 1.0f) *
	//  amplitude * 0.1f into params+0x30/+0x34/+0x38, journaling
	//  _86B4B0(9) after each store (native also copies the 3-word
	//  vector out and back around every journal - a no-op there).
	static void Helper_4B49C0(ScriptThread*, float* amplitude)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const float amp = amplitude ? *amplitude : 0.0f;

		for (int i = 0; i < 3; ++i)
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			*(float*)&parameters[(0x30 + i * 4) / sizeof(uint32_t)] =
				(r * 2.0f - 1.0f) * amp * 0.1f;
			node->_86B4B0(9);
		}
	}

	//  Purpose: random drift offsets @0x4B4590 (cdecl (thread,
	//  float* amplitude); called by Helper_4B7130 mode 1): dt =
	//  Scene::TimePassed * params+0x50; advances the three phases
	//  params+0x16/0x17/0x18 by (Rand_number()*0.2f + 0.9f/0.2f/0.7f)
	//  * dt, journaling _86B4B0(0x11) after each; then writes
	//  params+0x30 = cos(params+0x16), +0x34 = cos(2*params+0x17),
	//  +0x38 = sin(params+0x18 + 3*pi/2), each * amplitude * 0.1f,
	//  journaling (9) after each store.
	static void Helper_4B4590(ScriptThread*, float* amplitude)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto pF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		const float amp = amplitude ? *amplitude : 0.0f;
		const float dt = Scene::TimePassed * pF(0x50);

		float r = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&r);
		pF(0x58) += (r * 0.2f + 0.9f) * dt;
		node->_86B4B0(0x11);
		if (tBuiltin)
			tBuiltin->Rand_number(&r);
		pF(0x5C) += (r * 0.2f + 0.2f) * dt;
		node->_86B4B0(0x11);
		if (tBuiltin)
			tBuiltin->Rand_number(&r);
		pF(0x60) += (r * 0.2f + 0.7f) * dt;
		node->_86B4B0(0x11);

		pF(0x30) = Helper_465AA0(pF(0x58) + 1.5707964f) * amp * 0.1f;
		node->_86B4B0(9);
		pF(0x34) = Helper_4659A0(pF(0x5C) * 2.0f) * amp * 0.1f;
		node->_86B4B0(9);
		pF(0x38) = Helper_465AA0(pF(0x60) + 4.712389f) * amp * 0.1f;
		node->_86B4B0(9);
	}

	//  Purpose: camera-tween timer @0x4B4B20 (cdecl (thread, 0);
	//  called by Helper_4B74E0): while params+0x9C > 0, journals
	//  _86B4B0(0x1A) and subtracts Scene::TimePassed from it; when it
	//  has run out, triggers script 0x44/0xAE (null args) on the
	//  params+0x1C node, then (only when this node's +0x3C, its
	//  m_Position, is null) journals _86B4B0(0x1A) and reloads
	//  params+0x9C = 0.2f.
	static void Helper_4B4B20(ScriptThread*, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		float& timer = *reinterpret_cast<float*>(&parameters[0x9C / sizeof(uint32_t)]);

		if (timer > 0.0f)
		{
			node->_86B4B0(0x1A);
			timer -= Scene::TimePassed;
			return;
		}

		Node* target = ParamNode(node, 0x1C);
		if (target)
			target->TriggerScript(0x44, 0xAE, nullptr);
		if (node->m_Position)
			return;
		node->_86B4B0(0x1A);
		timer = 0.2f;
	}

	//  Purpose: camera state reset @0x4B4BA0 (cdecl (thread, 0);
	//  called by Helper_4B74E0): _86B4B0(0x1C) then clears
	//  params+0xA4, _86B4B0(0x1D) then clears params+0xA8,
	//  _86B4B0(0x20) then sets params+0xB4 = 0.125f
	//  ([0x9B3648]). Then commits the parent's +0xB8 word through
	//  StoreProperty(0xC, &parent+0xB8, tNUMBER) and writes 0.125f
	//  there. The parent is the camera node: +0xB8 is
	//  Camera::m_NearClip (the same field SetNearClip @4B3FD0 writes).
	static void Helper_4B4BA0(ScriptThread*, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x1C);
		parameters[0xA4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1D);
		parameters[0xA8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x20);
		*(float*)&parameters[0xB4 / sizeof(uint32_t)] = 0.125f;

		Camera* camera = (Camera*)(void*)node->m_Parent;
		if (camera)
		{
			camera->StoreProperty(0xC, &camera->m_NearClip, tNUMBER);
			camera->m_NearClip = 0.125f;
		}
	}

	//  Purpose: camera-target resolver @0x4B4C10 (cdecl
	//  (thread, int* out)): polls property 0x1D of the params+0x10
	//  node twice; normalizes the orientation of the last polled node
	//  and writes it to the previous one (GetOrient @483680 /
	//  SetOrient @88DB20). Snapshots the parent's and the target's
	//  world positions (GetWorldPos @88CA80). Then journals
	//  _86B4B0(0x21), stores targetWorld + 0.5 * the parent's world up
	//  direction (ConvertDirectionToWorldSpace @88C9C0 of (0,1,0)) into
	//  params+0xB8..0xC0, journals 0x26, and when params+0x84 is set
	//  compares two Cache params+0x260-chain words, flagging
	//  params+0xEC when the parent barely moved (< 0.03f). Journals
	//  0x25 and stores the parent world position into params+0xE0..0xE8.
	//  Copies params+0xB4 to the params+0x1C node's +0xF0 field, then
	//  TriggerScript(0x47, 0xB1, buf) (@86A2B0) on that node with
	//  buf = {up.x, -1, params+0xB8..0xC0, parentWorld}. When buf[0]
	//  is non-zero it walks the params+0x1C node's +0x84 node and its
	//  parents checking HasPropertyId (@86A130) with the Cache
	//  params+0xCC word; a matching node whose polled word 0 (or word
	//  1 when params+0x100) is 0xD/1 or 0x13 clears the result.
	//  Finally journals _86B4B0(0x16), stores the 0/1 result into
	//  params+0x84 and *out.
	static void Helper_4B4C10(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto pF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto probeFieldF = [](Node* probe, int byteOffset) -> float
		{
			if (!probe || !probe->m_Parameters)
				return 0.0f;
			return *reinterpret_cast<float*>(&probe->m_Parameters[byteOffset / sizeof(uint32_t)]);
		};
		//  Native writes the result through both params+0x84 and *out.
		auto finish = [&](int value)
		{
			node->_86B4B0(0x16);
			parameters[0x84 / sizeof(uint32_t)] = (uint32_t)value;
			if (out)
				*out = value;
		};

		Node* target = ParamNode(node, 0x10);

		uint32_t polled = 0;
		PollWord_869E80(target, 0x1D, polled);
		if (polled == 0)
		{
			finish(0);
			return;
		}

		PollWord_869E80(target, 0x1D, polled);
		Node* orientReceiver = (Node*)(uintptr_t)polled;
		uint32_t polledSecond = 0;
		PollWord_869E80(target, 0x1D, polledSecond);
		Node* orientSource = (Node*)(uintptr_t)polledSecond;

		if (orientSource)
		{
			Orientation orient;
			orientSource->GetOrient(orient);
			const float len = sqrtf(orient.w * orient.w + orient.x * orient.x +
			                        orient.y * orient.y + orient.z * orient.z);
			const float inv = 1.0f / len;
			orient.w *= inv;
			orient.x *= inv;
			orient.y *= inv;
			orient.z *= inv;
			if (orientReceiver)
				orientReceiver->SetOrient(orient);
		}

		Node* parent = node->m_Parent;
		Vector4f parentWorld;
		if (parent)
			parent->GetWorldPos(parentWorld);
		if (thread->HasCallStackRef())
			return;

		Vector4f targetWorld;
		if (target)
			target->GetWorldPos(targetWorld);

		//  args[0..2] are the output direction, args[3..5] the input
		//  (0,1,0): the parent's world-space up direction.
		int upArgs[6] = {0, 0, 0, 0, 0x3f800000, 0};
		if (target && target->m_Parent)
			target->m_Parent->ConvertDirectionToWorldSpace(upArgs);
		const float worldUpX = *reinterpret_cast<float*>(&upArgs[0]);
		const float worldUpY = *reinterpret_cast<float*>(&upArgs[1]);
		const float worldUpZ = *reinterpret_cast<float*>(&upArgs[2]);

		node->_86B4B0(0x21);
		pF(0xB8) = worldUpX * 0.5f + targetWorld.x;
		pF(0xBC) = worldUpY * 0.5f + targetWorld.y;
		pF(0xC0) = worldUpZ * 0.5f + targetWorld.z;
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x26);
		parameters[0xEC / sizeof(uint32_t)] = 0;
		if (parameters[0x84 / sizeof(uint32_t)] != 0)
		{
			Node* cache260 = ParamNode(CacheScriptNode, 0x260);
			Node* cache14 = ParamNode(cache260, 0x14);
			const uint32_t a = (cache14 && cache14->m_Parameters) ? cache14->m_Parameters[0xC / sizeof(uint32_t)] : 0;
			const uint32_t b = (cache14 && cache14->m_Parameters) ? cache14->m_Parameters[0x18 / sizeof(uint32_t)] : 0;
			if (a != b)
			{
				const float dx = parentWorld.x - pF(0xE0);
				const float dy = parentWorld.y - pF(0xE4);
				const float dz = parentWorld.z - pF(0xE8);
				if (sqrtf(dy * dy + dz * dz + dx * dx) < 0.03f)
				{
					node->_86B4B0(0x26);
					parameters[0xEC / sizeof(uint32_t)] = 1;
				}
			}
		}

		node->_86B4B0(0x25);
		pF(0xE0) = parentWorld.x;
		pF(0xE4) = parentWorld.y;
		pF(0xE8) = parentWorld.z;

		Node* probe = ParamNode(node, 0x1C);
		if (probe && probe->m_Parameters)
			probe->m_Parameters[0xF0 / sizeof(uint32_t)] = parameters[0xB4 / sizeof(uint32_t)];
		if (thread->HasCallStackRef())
			return;

		int trigBuf[8];
		trigBuf[0] = upArgs[0];
		trigBuf[1] = -1;
		trigBuf[2] = (int)parameters[0xB8 / sizeof(uint32_t)];
		trigBuf[3] = (int)parameters[0xBC / sizeof(uint32_t)];
		trigBuf[4] = (int)parameters[0xC0 / sizeof(uint32_t)];
		trigBuf[5] = *(int*)&parentWorld.x;
		trigBuf[6] = *(int*)&parentWorld.y;
		trigBuf[7] = *(int*)&parentWorld.z;
		if (probe)
			probe->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);

		int result = 0;
		if (*reinterpret_cast<float*>(&trigBuf[0]) != 0.0f)
		{
			Node* probe2 = ParamNode(node, 0x1C);
			const float nx = probeFieldF(probe2, 0x50);
			const float ny = probeFieldF(probe2, 0x54);
			const float nz = probeFieldF(probe2, 0x58);
			node->_86B4B0(0x24);
			pF(0xD4) = nx;
			pF(0xD8) = ny;
			pF(0xDC) = nz;

			result = 1;
			Node* walk = (probe2 && probe2->m_Parameters)
				? ParamNode(probe2, 0x84) : nullptr;
			const uint32_t cacheProp = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] : 0;
			if (HasPropId_86A130(walk, cacheProp) == 0)
			{
				walk = walk ? walk->m_Parent : nullptr;
				if (!walk)
				{
					finish(result);
					return;
				}
				if (HasPropId_86A130(walk, cacheProp) == 0)
					walk = walk->m_Parent;
			}
			if (walk && HasPropId_86A130(walk, cacheProp) != 0)
			{
				uint32_t value = 0;
				PollWord_869E80(walk, 0, value);
				bool match;
				if (parameters[0x100 / sizeof(uint32_t)] != 0 && value == 0xD)
				{
					PollWord_869E80(walk, 1, value);
					match = (value == 1);
				}
				else
				{
					PollWord_869E80(walk, 0, value);
					match = (value == 0x13);
				}
				if (match)
					result = 0;
			}
		}

		finish(result);
	}

	//  Purpose: camera update core @0x4B5300 (cdecl (thread, 0)):
	//  the per-frame move-camera transform. Reads the Cache/Common
	//  params+0x84 probe chain, sets up the params+0xD4..0xDC camera
	//  position from the params+0x1C probe (converted through the
	//  params+0x18 node), clamps its height against the params+0x10
	//  target's collision property 8, and rebuilds the camera basis
	//  from the probe's forward vector blended by RealTimePassed.
	//  Then projects the position onto a sphere, triggers script
	//  0x47/0xB1 on the probe, smooths params+0xF0..0xF8 toward it,
	//  converts back through params+0x18, manages the near clip
	//  (SetNearClip @4B3FD0) and the params+0xB0 hit timer, raises
	//  params+0xA8 on a >1.8f hit, and finally blends the camera
	//  position toward the params+0x10 target's position and writes
	//  the resulting height into params+0xAC. Journals are
	//  _86B4B0 on the current node; every thread+0x3C gate returns
	//  immediately (port guards for null nodes are port-side).
	static void Helper_4B5300(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto pF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto pW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto probeF = [](Node* probe, int byteOffset) -> float
		{
			if (!probe || !probe->m_Parameters)
				return 0.0f;
			return *reinterpret_cast<float*>(&probe->m_Parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto clamp01 = [](float value) -> float
		{
			if (value < 0.0f)
				return 0.0f;
			if (value > 1.0f)
				return 1.0f;
			return value;
		};

		//  Probe-state gate: local_58 = (chain word 0x144 != 0 &&
		//  polled word 4 == 0).
		Node* common84 = ParamNode(CommonScriptNode, 0x84);
		Node* chain68 = ParamNode(common84, 0x68);
		const uint32_t chain144 = (chain68 && chain68->m_Parameters)
			? chain68->m_Parameters[0x144 / sizeof(uint32_t)] : 0;
		uint32_t polled4 = 0;
		PollWord_869E80(ParamNode(common84, 0x58), 4, polled4);
		const bool flag58 = (chain144 != 0 && polled4 == 0);

		if (pF(0xB0) > 0.0f)
		{
			node->_86B4B0(0x1F);
			pF(0xB0) -= Scene::RealTimePassed;
		}

		//  Camera source position: probe's +0x50 vector, stored raw
		//  into params+0xD4..0xDC, then converted from world space
		//  through the params+0x18 node.
		Node* probe = ParamNode(node, 0x1C);
		const float srcX = probeF(probe, 0x50);
		const float srcY = probeF(probe, 0x54);
		const float srcZ = probeF(probe, 0x58);
		node->_86B4B0(0x24);
		pF(0xD4) = srcX;
		pF(0xD8) = srcY;
		pF(0xDC) = srcZ;

		Node* source18 = ParamNode(node, 0x18);
		Vector4f camLocal;
		if (source18)
			source18->ConvertFromWorldSpace(camLocal, Vector4f(srcX, srcY, srcZ, 0.0f));
		else
			camLocal = Vector4f();
		if (thread->HasCallStackRef())
			return;

		//  Collision clamp of the local height against target property 8.
		float clampedZ = camLocal.z;
		if (pW(0xA8) != 0)
		{
			uint32_t polled8[3] = {0, 0, 0};
			PollVec3_869E80(ParamNode(node, 0x10), 8, polled8);
			float zLimit = (0.0f - *reinterpret_cast<float*>(&polled8[2])) + 0.2f;
			if (camLocal.z >= 1.8f)
			{
				if (camLocal.z <= zLimit)
					zLimit = camLocal.z;
			}
			else
			{
				zLimit = 1.8f;
			}
			clampedZ = zLimit;
		}

		Vector4f camWorld;
		if (source18)
			source18->ConvertToWorldSpace(camWorld, Vector4f(camLocal.x, camLocal.y, clampedZ, 0.0f));
		else
			camWorld = Vector4f();
		node->_86B4B0(0x24);
		pF(0xD4) = camWorld.x;
		pF(0xD8) = camWorld.y;
		pF(0xDC) = camWorld.z;
		if (thread->HasCallStackRef())
			return;

		//  Rebuild the camera basis from the probe's forward vector
		//  (+0x70..0x78), blended in by RealTimePassed * 2.
		probe = ParamNode(node, 0x1C);
		const float fwdX = probeF(probe, 0x70);
		const float fwdY = probeF(probe, 0x74);
		const float fwdZ = probeF(probe, 0x78);
		const float rightX = fwdY * 0.0f - fwdZ * 1.0f;
		const float rightY = fwdZ * 0.0f - fwdX * 0.0f;
		const float rightZ = fwdX * 1.0f - fwdY * 0.0f;
		const float binX = fwdZ * rightY - fwdY * rightZ;
		const float binZ = fwdY * rightX - rightY * fwdX;
		const float binY = rightZ * fwdX - fwdZ * rightX;
		const float basisW = clamp01(Scene::RealTimePassed * 2.0f);
		node->_86B4B0(0x23);
		const float basisInv = 1.0f - basisW;
		pF(0xC8) = binX * basisW + pF(0xC8) * basisInv;
		pF(0xCC) = binY * basisW + pF(0xCC) * basisInv;
		pF(0xD0) = binZ * basisW + pF(0xD0) * basisInv;

		//  Sphere projection of the camera position around params+0xB8.
		const float baseX = pF(0xB8);
		const float baseY = pF(0xBC);
		const float baseZ = pF(0xC0);
		const float span = pF(0xBC) - pF(0xD8);
		const float ax = pF(0xC8) * span;
		const float az = span * pF(0xD0);
		const float ay = span * pF(0xCC);
		const float projX = ax + pF(0xD4);
		const float projY = ay + pF(0xD8);
		const float projZ = az + pF(0xDC);
		const float dx = projX - baseX;
		const float dy = projY - baseY;
		const float dz = projZ - baseZ;
		const float dist = sqrtf(dy * dy + dz * dz + dx * dx);
		float projT = clamp01((dist - 0.39f) * 0.4149378f);
		projT = 1.0f - projT;
		node->_86B4B0(0x24);
		{
			const float nx = pF(0xC8);
			const float ny = pF(0xCC);
			const float nz = pF(0xD0);
			const float ex = pF(0xD4);
			const float ey = pF(0xD8);
			const float ez = pF(0xDC);
			const float bx = nx * span + 0.0f;
			const float by = span * ny + 0.6f;
			const float bz = span * nz + 0.0f;
			pF(0xD4) = bx * projT + ex;
			pF(0xD8) = by * projT + ey;
			pF(0xDC) = bz * projT + ez;
		}

		//  Script 0x47/0xB1 on the probe with the current camera state;
		//  a non-zero first buffer word copies the probe's +0x50
		//  vector back into the camera position.
		{
			Node* probe2 = ParamNode(node, 0x1C);
			int trigBuf[8];
			trigBuf[0] = (int)pW(0xD4);
			trigBuf[1] = -1;
			trigBuf[2] = (int)pW(0xB8);
			trigBuf[3] = (int)pW(0xBC);
			trigBuf[4] = (int)pW(0xC0);
			trigBuf[5] = (int)pW(0xD4);
			trigBuf[6] = (int)pW(0xD8);
			trigBuf[7] = (int)pW(0xDC);
			if (probe2)
				probe2->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
			if (*reinterpret_cast<float*>(&trigBuf[0]) != 0.0f)
			{
				Node* probe3 = ParamNode(node, 0x1C);
				const float nx = probeF(probe3, 0x50);
				const float ny = probeF(probe3, 0x54);
				const float nz = probeF(probe3, 0x58);
				node->_86B4B0(0x24);
				pF(0xD4) = nx;
				pF(0xD8) = ny;
				pF(0xDC) = nz;
			}
		}

		//  World position of the params+0x10 target.
		uint32_t pollTarget = 0;
		PollWord_869E80(ParamNode(node, 0x10), 0x1D, pollTarget);
		Vector4f targetWorld;
		Node* targetNode = (Node*)(uintptr_t)pollTarget;
		if (targetNode)
			targetNode->GetWorldPos(targetWorld);
		else
			targetWorld = Vector4f();
		if (thread->HasCallStackRef())
			return;

		//  Smooth params+0xF0..0xF8 toward params+0xD4..0xDC, or snap
		//  when the distance is at least 0.2f (or params+0xEC is clear).
		bool snapF0 = true;
		if (!flag58 && pW(0xEC) != 0)
		{
			const float ddx = targetWorld.x - pF(0xF0);
			const float ddy = targetWorld.y - pF(0xF4);
			const float ddz = targetWorld.z - pF(0xF8);
			if (sqrtf(ddx * ddx + ddy * ddy + ddz * ddz) < 0.2f)
			{
				snapF0 = false;
				const float smoothW = clamp01(Scene::RealTimePassed * 2.0f);
				node->_86B4B0(0x27);
				const float oldX = pF(0xF0);
				const float oldY = pF(0xF4);
				const float oldZ = pF(0xF8);
				const float inv = 1.0f - smoothW;
				pF(0xF0) = pF(0xD4) * smoothW + oldX * inv;
				pF(0xF4) = pF(0xD8) * smoothW + oldY * inv;
				pF(0xF8) = pF(0xDC) * smoothW + oldZ * inv;
			}
		}
		if (snapF0)
		{
			node->_86B4B0(0x27);
			pF(0xF0) = pF(0xD4);
			pF(0xF4) = pF(0xD8);
			pF(0xF8) = pF(0xDC);
		}

		//  Convert params+0xF0..0xF8 into the params+0x18 node's space.
		Vector4f localF;
		{
			Vector4f inF(pF(0xF0), pF(0xF4), pF(0xF8), 0.0f);
			if (source18)
				source18->ConvertFromWorldSpace(localF, inF);
		}
		if (thread->HasCallStackRef())
			return;

		//  Near-clip / hit timer.
		if (pF(0xAC) + 0.01f < localF.z)
		{
			node->_86B4B0(0x1F);
			pF(0xB0) = 0.1f;
			node->_86B4B0(0x1E);
			pF(0xAC) = localF.z;
		}
		if (pF(0xB0) <= 0.0f)
		{
			Camera* camera = (Camera*)(void*)node->m_Parent;
			if (camera)
				camera->SetNearClip(0.125f);
		}
		if (pW(0xA8) == 0)
		{
			if (1.8f < localF.z)
			{
				node->_86B4B0(0x1D);
				pW(0xA8) = 1;
				node->_86B4B0(0x15);
				pW(0x78) = 0;
				pW(0x7C) = 0x3e3851ec;
				pW(0x80) = 0x3fe66666;
			}
		}

		//  Collision dot test: direction from params+0xF0 to the target,
		//  rotated by the parent, dotted with the probe's forward
		//  vector; a close alignment (< 0.25) and a short distance
		//  (< 1.5f) force the blend below.
		float deltaX = targetWorld.x - pF(0xF0);
		float deltaY = targetWorld.y - pF(0xF4);
		float deltaZ = targetWorld.z - pF(0xF8);
		Node* probe4 = ParamNode(node, 0x1C);
		Node* parent = node->m_Parent;
		const float m70 = probeF(probe4, 0x70);
		const float m74 = probeF(probe4, 0x74);
		const float m78 = probeF(probe4, 0x78);
		const float collisionLen = sqrtf(deltaY * deltaY + deltaZ * deltaZ + deltaX * deltaX) + 0.7f;
		Vector4f inVector;
		if (tBuiltin)
			tBuiltin->GetInVector(inVector);
		else
			inVector = Vector4f();
		int dirArgs[6];
		dirArgs[0] = *(int*)&deltaX;
		dirArgs[1] = *(int*)&deltaY;
		dirArgs[2] = *(int*)&deltaZ;
		dirArgs[3] = *(int*)&inVector.x;
		dirArgs[4] = *(int*)&inVector.y;
		dirArgs[5] = *(int*)&inVector.z;
		if (parent)
			parent->ConvertDirectionToWorldSpace(dirArgs);
		const float convX = *reinterpret_cast<float*>(&dirArgs[0]);
		const float convY = *reinterpret_cast<float*>(&dirArgs[1]);
		const float convZ = *reinterpret_cast<float*>(&dirArgs[2]);
		const float dot = fabsf(convY * m74 + convZ * m78 + m70 * convX);
		if (thread->HasCallStackRef())
			return;

		bool closeHit = false;
		if (dot < 0.25f)
		{
			const float ex = targetWorld.x - pF(0xF0);
			const float ey = targetWorld.y - pF(0xF4);
			const float ez = targetWorld.z - pF(0xF8);
			if (sqrtf(ey * ey + ez * ez + ex * ex) < 1.5f)
				closeHit = true;
		}

		//  Blend factor for the final position.
		float blend;
		if (flag58 || closeHit)
		{
			blend = 1.0f;
			node->_86B4B0(0x22);
			pW(0xC4) = 5;
		}
		else if ((int32_t)pW(0xC4) < 1)
		{
			if (pF(0xAC) + 0.01f < localF.z)
				blend = clamp01(Scene::RealTimePassed);
			else
				blend = clamp01((25.0f / collisionLen) * Scene::RealTimePassed);
		}
		else
		{
			node->_86B4B0(0x22);
			blend = 1.0f;
			pW(0xC4) = pW(0xC4) - 1;
		}

		//  Final blend of localF with the target node's position, applied
		//  to the target and re-read for params+0xAC.
		uint32_t pollA = 0;
		PollWord_869E80(ParamNode(node, 0x10), 0x1D, pollA);
		uint32_t pollB = 0;
		PollWord_869E80(ParamNode(node, 0x10), 0x1D, pollB);
		Vector4f basePos;
		Node* nodeB = (Node*)(uintptr_t)pollB;
		if (nodeB)
			nodeB->GetPos(basePos);
		else
			basePos = Vector4f();
		const float blendInv = 1.0f - blend;
		Vector4f finalPos(
			localF.x * blend + basePos.x * blendInv,
			localF.y * blend + basePos.y * blendInv,
			localF.z * blend + basePos.z * blendInv,
			0.0f);
		Node* nodeA = (Node*)(uintptr_t)pollA;
		if (nodeA)
			nodeA->SetPos(finalPos);

		uint32_t pollC = 0;
		PollWord_869E80(ParamNode(node, 0x10), 0x1D, pollC);
		Vector4f finalPos2;
		Node* nodeC = (Node*)(uintptr_t)pollC;
		if (nodeC)
			nodeC->GetPos(finalPos2);
		else
			finalPos2 = Vector4f();
		node->_86B4B0(0x1E);
		pF(0xAC) = finalPos2.z;
	}

	//  Purpose: camera-position shaker @0x4B7130 (cdecl (thread,
	//  float*)); called by Helper_4B74E0. When params+0x3C > 0 it
	//  journals _86B4B0(0xA), subtracts *arg from params+0x3C and
	//  runs Helper_4B49C0 with params+0x40 as amplitude. Otherwise:
	//  params+0x44 == 0 zeroes the shake tail (_86B4B0(0xA),
	//  params+0x3C = 0, _86B4B0(9), params+0x30..0x38 = 0) and
	//  returns; params+0x48 selects Helper_4B49C0 (0) or
	//  Helper_4B4590 (1) with params+0x4C as amplitude. In every
	//  non-zeroed path it then adds params+0x30..0x38 to the parent's
	//  position (GetPos @483620 / SetPos @88D6C0), bailing when
	//  thread+0x3C is set.
	static void Helper_4B7130(ScriptThread* thread, float* arg)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto pF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		if (pF(0x3C) > 0.0f)
		{
			node->_86B4B0(0xA);
			pF(0x3C) -= arg ? *arg : 0.0f;
			float amplitude = pF(0x40);
			Helper_4B49C0(thread, &amplitude);
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			if (parameters[0x44 / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0xA);
				pF(0x3C) = 0.0f;
				node->_86B4B0(9);
				pF(0x30) = 0.0f;
				pF(0x34) = 0.0f;
				pF(0x38) = 0.0f;
				return;
			}

			const int mode = (int)parameters[0x48 / sizeof(uint32_t)];
			if (mode == 0 || mode == 1)
			{
				float amplitude = pF(0x4C);
				if (mode == 0)
					Helper_4B49C0(thread, &amplitude);
				else
					Helper_4B4590(thread, &amplitude);
				if (thread->HasCallStackRef())
					return;
			}
		}

		Node* parent = node->m_Parent;
		if (parent)
		{
			Vector4f pos;
			parent->GetPos(pos);
			pos.x += pF(0x30);
			pos.y += pF(0x34);
			pos.z += pF(0x38);
			pos.a = 0.0f;
			parent->SetPos(pos);
		}
	}

	//  Purpose: per-frame camera-move update @0x4B74E0
	//  (cdecl (thread, &float); called by State_4B83C0): drives the
	//  move camera from the float argument. Returns immediately when
	//  params+0x0C is 0, snapshots via Helper_4B6F40, then either
	//  (params+0x28 set) runs the Helper_4B4B20/4B4C10/4B4BA0/
	//  4B5300 state block with the params+0x22 countdown and the
	//  position lerp into the params+0x10 target, or (params+0x28
	//  clear) refreshes the parent's world position and, when the
	//  scene is fixed-framerate and playing, calls Helper_4B7130
	//  with the argument. Journals are _86B4B0 on the current node.
	static void Helper_4B74E0(ScriptThread* thread, float* arg)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto pF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		if (parameters[0x0C / sizeof(uint32_t)] == 0)
			return;

		Helper_4B6F40(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		if (parameters[0xA0 / sizeof(uint32_t)] != 0)
		{
			int out = 0;
			Helper_4B4B20(thread, nullptr);
			if (thread->HasCallStackRef())
				return;

			Helper_4B4C10(thread, &out);
			if (out != 0)
			{
				node->_86B4B0(0x17);
				pF(0x88) = 3.0f;
				if (parameters[0xA4 / sizeof(uint32_t)] != 0)
				{
					Helper_4B4BA0(thread, nullptr);
					if (thread->HasCallStackRef())
						return;

					Helper_4B4C10(thread, &out);
					if (out != 0)
					{
						Helper_4B5300(thread, nullptr);
						if (thread->HasCallStackRef())
							return;
					}
				}
				else
				{
					Helper_4B5300(thread, nullptr);
					if (thread->HasCallStackRef())
						return;
				}
				goto WORLD_REFRESH;
			}

			if (pF(0x88) > 0.0f)
			{
				node->_86B4B0(0x17);
				pF(0x88) -= Scene::TimePassed;
				if (pF(0x88) <= 0.0f)
				{
					node->_86B4B0(0x17);
					pF(0x88) = 0.0f;
					node->_86B4B0(0x20);
					pF(0xB4) = 0.75f;
					node->_86B4B0(0x1C);
					parameters[0xA4 / sizeof(uint32_t)] = 1;
					node->_86B4B0(0x15);

					Vector4f zero;
					if (tBuiltin)
						tBuiltin->GetZeroVector(zero);
					else
						zero = Vector4f();
					parameters[0x78 / sizeof(uint32_t)] = *(uint32_t*)&zero.x;
					parameters[0x7C / sizeof(uint32_t)] = *(uint32_t*)&zero.y;
					parameters[0x80 / sizeof(uint32_t)] = *(uint32_t*)&zero.z;

					Helper_4B4C10(thread, &out);
					if (out != 0)
					{
						node->_86B4B0(0x17);
						pF(0x88) = 3.0f;
						Helper_4B4BA0(thread, nullptr);
						if (thread->HasCallStackRef())
							return;
					}
					else
					{
						Camera* camera = (Camera*)(void*)node->m_Parent;
						if (camera)
							camera->SetNearClip(1.0f);
					}
				}
			}

			node->_86B4B0(0x27);
			{
				Vector4f zero;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zero);
				else
					zero = Vector4f();
				parameters[0xF0 / sizeof(uint32_t)] = *(uint32_t*)&zero.x;
				parameters[0xF4 / sizeof(uint32_t)] = *(uint32_t*)&zero.y;
				parameters[0xF8 / sizeof(uint32_t)] = *(uint32_t*)&zero.z;
			}

			float t = pF(0x98) * Scene::TimePassed;
			if (t < 0.0f)
				t = 0.0f;
			else if (t > 1.0f)
				t = 1.0f;

			Node* target = ParamNode(node, 0x10);
			int nodeA = 0;
			int nodeB = 0;
			if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
			{
				target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, 0x1D, &nodeA);
				target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, 0x1D, &nodeB);
			}

			Node* A = (Node*)(uintptr_t)(uint32_t)nodeA;
			Node* B = (Node*)(uintptr_t)(uint32_t)nodeB;
			Vector4f targetPos;
			if (B)
				B->GetPos(targetPos);
			Vector4f result;
			result.x = targetPos.x * (1.0f - t) + pF(0x78) * t;
			result.y = targetPos.y * (1.0f - t) + pF(0x7C) * t;
			result.z = targetPos.z * (1.0f - t) + pF(0x80) * t;
			result.a = 0.0f;
			if (A)
				A->SetPos(result);
		}

	WORLD_REFRESH:
		{
			Node* parent = node->m_Parent;
			Node* target = ParamNode(node, 0x10);
			int polled = 0;
			if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, 0x1D, &polled);
			Node* polledNode = (Node*)(uintptr_t)(uint32_t)polled;
			if (polledNode)
			{
				Vector4f worldPos;
				polledNode->GetWorldPos(worldPos);
				if (parent)
				{
					int wpWords[4] = {0, 0, 0, 0};
					for (int i = 0; i < 4; ++i)
						wpWords[i] = *(int*)&reinterpret_cast<const float*>(&worldPos)[i];
					parent->SetWorldPos(wpWords);
				}
			}
			if (thread->HasCallStackRef())
				return;
		}

		{
			Scene* scene = (Scene*)(void*)node->GetScene();
			if (!scene)
				return;
			if (scene->m_FixedFramerateVal <= 0.01f)
				return;
			if (scene->m_PlayMode != 0)
				return;
			float value = arg ? *arg : 0.0f;
			Helper_4B7130(thread, &value);
		}
	}

	//  Purpose: park thread handler @0x4B4000 (field_60; thread
	//  handler for methods 0x13A/0x13B/0x13C/0x1A0/0x1D7): like
	//  camera_gfx_ctrl's Handler_4B29B0, with NO AdjustStackSize
	//  on state 0 and NO stack-size decrement on the pop paths.
	//  States 1/2 gate PopFromStackAndSetCurrent(2) @48E8F0
	//  (-1 pops the callstack, 1 returns); every other path parks:
	//  state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime, sleep deadline -1.
	static void Handler_4B4000(ScriptThread* thread)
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

	//  Purpose: timed-wait thread handler @0x4B7A40 (thread
	//  handler for methods 0x26B/0x26C/0x359/0x35C/0x68F; jump
	//  table @0x4B7E5C, states 0..16): state 0 AdjustStackSize(5)
	//  (@48E6A0) then falls into the body. The paired blocks
	//  (4,5), (7,8), (10,11), (13,14) gate a pop, then (except
	//  13/14) SendScript -2 (@869E60) buf {5, 0.14f, 0.07f} to the
	//  Cache params[0x254] node's params+0x64 node, then a second
	//  gate pop and a SetSleepTime epilogue (@48F2E0): (4,5)->6->
	//  state 7/0.4f, (7,8)->9->state 10/0.2f, (10,11)->12->state
	//  13/0.5f, (13,14)->state 15/0.5f. States 1/2/3 are the
	//  re-entry gates of the body branches (pop 1/2 consume the
	//  delta branches into epilogue 15/0.5f, pop 3 into epilogue
	//  4/0.2f). States 15/16 gate pop(0x10) into the body: if
	//  params+0x44 == 0, epilogue 15; else if params+0x48 != 0,
	//  branch C (params+0x50 <= 2.5f -> epilogue 15, else send
	//  {5,...} then gate pop3); else branch B: slot0 =
	//  Cache params[0x274] node's params+0x04 - params+0x54,
	//  >= 200 -> epilogue 15, >= 130 -> send {8, 0.6f, 1.0f} then
	//  gate pop2, else send {7, 0.6f, 1.0f} then gate pop1.
	//  Pop-exit decrements the stack size by 5 (addw -5 to
	//  [+0x34]) and pops the callstack.
	static void Handler_4B7A40(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto f2w = [](float f) -> int { return *(int*)&f; };
		auto sendBuf5 = [&]()
		{
			int buf[3] = {5, f2w(0.14f), f2w(0.07f)};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -2, buf);
		};
		auto sendBuf78 = [&](int id)
		{
			int buf[3] = {id, f2w(0.6f), f2w(1.0f)};
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -2, buf);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			goto BODY;

		case 1:
			goto GATE1;
		case 2:
			goto GATE2;
		case 3:
			goto GATE3;
		case 4:
		case 5:
			goto BLOCK45;
		case 6:
			goto GATE6;
		case 7:
		case 8:
			goto BLOCK78;
		case 9:
			goto GATE9;
		case 10:
		case 11:
			goto BLOCK1011;
		case 12:
			goto GATE12;
		case 13:
		case 14:
			goto GATE14;
		case 15:
		case 16:
			goto GATE16;

		default:
			goto POP_EXIT;
		}

	BLOCK45:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		sendBuf5();
	GATE6:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 7;
		thread->SetSleepTime(0.4f, false);
		return;

	BLOCK78:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		sendBuf5();
	GATE9:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 10;
		thread->SetSleepTime(0.2f, false);
		return;

	BLOCK1011:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xB);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		sendBuf5();
	GATE12:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xC);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 13;
		thread->SetSleepTime(0.5f, false);
		return;

	GATE14:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xE);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPI15;

	GATE16:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
	BODY:
		if ((int)paramW(0x44) == 0)
			goto EPI15;
		if ((int)paramW(0x48) != 0)
			goto BRANCH_C;
		{
			Node* cache274Node = ParamNode(CacheScriptNode, 0x274);
			const int cacheVal = (cache274Node && cache274Node->m_Parameters)
				? (int)cache274Node->m_Parameters[0x04 / sizeof(uint32_t)]
				: 0;
			const int delta = cacheVal - (int)paramW(0x54);
			thread->CurrentLocalSlot(0) = delta;
			if (delta >= 200)
				goto EPI15;
			if (delta >= 130)
			{
				sendBuf78(8);
				goto GATE2;
			}
			sendBuf78(7);
			goto GATE1;
		}

	BRANCH_C:
		if (paramF(0x50) <= 2.5f)
			goto EPI15;
		sendBuf5();
	GATE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(0.2f, false);
		return;

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPI15;

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
	EPI15:
		thread->GetCurrentStackElement()->m_Current = 15;
		thread->SetSleepTime(0.5f, false);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: dispatcher local @0x4B83F0 (pure local handler;
	//  thread handler for methods 0x43B/0x5B5/0x690; jump table
	//  @0x4B8480, states 0..4): state 0 sets state=1 and
	//  PushToCallStack (@48E700) Handler_4B7A40 with argNumber 0,
	//  the current element's node and dummy = GlobalScriptsArray
	//  [394] ([0xA3BDCC]). States 1/2 gate pop(2), states 3/4 gate
	//  pop(4) (-1 pops the callstack, 1 is a plain return); both
	//  fall through to the epilogue: state=3 and
	//  SetSleepTime(-1.0f, false) (@48F2E0). Default pops.
	static void Handler_4B83F0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_4B7A40, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[394]);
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
			break;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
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

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: paired state handler for method 0x13A (@0x4B84A0,
	//  objdump): script-start init -- runs Helper_4B43D0(thread,
	//  &out) (the CamProbe setup above); when out != 0, pairs
	//  this node's park handler @4B4000 with the dispatcher local
	//  @4B83F0 via StoreMethodInformation (@48CE10: field_4=0) on
	//  the node with this script (native pushes the script global
	//  [0xA3BDCC], GlobalScriptsArray[394], resolved here by name
	//  as in camera_system). Always ends with
	//  DecreaseStateMessageCount.
	static void State_4B84A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;

		int out = 0;
		Helper_4B43D0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_4B4000, 0, &Handler_4B83F0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("camera_move_ctrl"));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x13B (@0x4B4070,
	//  objdump): reads property 0x372 (@86A6A0
	//  GetScriptEntityPropertyValue) on the node's parent
	//  ([node+0x40]), journals _86B4B0(5) on the node, stores the
	//  property word into params+0x20, then Decreases. Runs when
	//  the 0x13B message arrives on the node.
	static void State_4B4070(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int out = 0;
		if (node->m_Parent)
			node->m_Parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out);
		node->_86B4B0(5);
		parameters[0x20 / sizeof(uint32_t)] = (uint32_t)out;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x13C (@0x4B40B0,
	//  objdump): for each of params+0x0C/+0x10/+0x14/+0x18 (in
	//  order), builds pair = {0, word} under CommonScriptNode
	//  ([0xA3B590], CurrentScriptNode left set as native), clears
	//  pair[0] if the pair[1] node is tagged for unload
	//  (ScriptThread::ClearNodePairIfTaggedForUnload @629490),
	//  journals _86B4B0(0/1/2/3) on the node, stores pair[0] back;
	//  gated on thread+0x3C after each store (bails to the
	//  Decrease tail). Always ends with DecreaseStateMessageCount.
	static void State_4B40B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const int offsets[4] = {0x0C, 0x10, 0x14, 0x18};
		for (int k = 0; k < 4; ++k)
		{
			uint32_t pair[2] = {0, parameters[offsets[k] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0((uint32_t)k);
			parameters[offsets[k] / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x1A0 (@0x4B4200,
	//  objdump): when the incoming word args[0] == 0x19, resolves
	//  the Cache params[0x260] node's params+0x0C node, journals
	//  _86B4B0(0x29) on it and clears its params+0x100. Always ends
	//  with DecreaseStateMessageCount (thread = first argument).
	static void State_4B4200(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		if (data && data[0] == 0x19)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x0C);
			if (target)
			{
				target->_86B4B0(0x29);
				if (target->m_Parameters)
					target->m_Parameters[0x100 / sizeof(uint32_t)] = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x1D7 (@0x4B41B0,
	//  objdump): journals _86B4B0(0x13A) on CacheScriptNode
	//  ([0xA3B58C]) and clears Cache params+0x568, then journals
	//  _86B4B0(0xC) on this node and clears params+0x44. Always
	//  ends with DecreaseStateMessageCount.
	static void State_4B41B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x13A);
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
			CacheScriptNode->m_Parameters[0x568 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xC);
		parameters[0x44 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x26B (@0x4B8270,
	//  objdump): stores the incoming words args[2]/args[0]/args[1]
	//  into params+0x48/+0x4C/+0x50 (native execution order around
	//  the journals: _86B4B0(0xC), params+0x44 = 1, _86B4B0(0xD),
	//  params+0x48, _86B4B0(0xE), params+0x4C, _86B4B0(0xF),
	//  params+0x50, _86B4B0(0x10), params+0x54 = the Cache
	//  params[0x274] node's params+0x04 word). When params+0x48
	//  == 1: _86B4B0(0x11) and params+0x58..0x60 = (0,0,0)
	//  ([0x9B7084..8C]); else clears Sleeping and sets the
	//  frame-wait deadline -1 ([thread+0x34] &= ~bit24,
	//  [thread+0x30] = -1). Always ends with
	//  DecreaseStateMessageCount. Runs on the 0x26B message
	//  (thread handler @4B7A40).
	static void State_4B8270(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int* data = (const int*)args;

		node->_86B4B0(0xC);
		parameters[0x44 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0xD);
		parameters[0x48 / sizeof(uint32_t)] = (uint32_t)data[2];
		node->_86B4B0(0xE);
		parameters[0x4C / sizeof(uint32_t)] = (uint32_t)data[0];
		node->_86B4B0(0xF);
		parameters[0x50 / sizeof(uint32_t)] = (uint32_t)data[1];

		Node* cache274Node = ParamNode(CacheScriptNode, 0x274);
		const uint32_t cacheVal = (cache274Node && cache274Node->m_Parameters)
			? cache274Node->m_Parameters[0x04 / sizeof(uint32_t)]
			: 0;
		node->_86B4B0(0x10);
		parameters[0x54 / sizeof(uint32_t)] = cacheVal;

		if ((int)parameters[0x48 / sizeof(uint32_t)] == 1)
		{
			node->_86B4B0(0x11);
			parameters[0x58 / sizeof(uint32_t)] = 0;
			parameters[0x5C / sizeof(uint32_t)] = 0;
			parameters[0x60 / sizeof(uint32_t)] = 0;
		}
		else
		{
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x26C (@0x4B8370,
	//  objdump): SendScript -3 (@869E60, null args) to the Cache
	//  params[0x254] node's params+0x64 node; when no callstack
	//  ref is pending, journals _86B4B0(0xC) on this node and
	//  clears params+0x44. Always ends with
	//  DecreaseStateMessageCount.
	static void State_4B8370(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -3, nullptr);
		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(0xC);
			parameters[0x44 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x359 (@0x4B7EA0,
	//  objdump): journals _86B4B0(0xA) on the node, zeroes the
	//  float at params+0x3C, journals _86B4B0(9), stores (0,0,0)
	//  ([0x9B7084..8C]) into params+0x30..0x38, then Decreases.
	//  Runs when the 0x359 message arrives on the node (thread
	//  handler @4B7A40).
	static void State_4B7EA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0xA);
		*(float*)&parameters[0x3C / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(9);
		parameters[0x30 / sizeof(uint32_t)] = 0;
		parameters[0x34 / sizeof(uint32_t)] = 0;
		parameters[0x38 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x35C (@0x4B83C0,
	//  objdump): copies the incoming float argument into a stack
	//  buffer, calls Helper_4B74E0(thread, &buf) (the per-frame
	//  camera-move update, see its comment), then
	//  tail-Decreases the state message count (@48CD50).
	static void State_4B83C0(ScriptThread* thread, void* args)
	{
		float buf = args ? *(const float*)args : 0.0f;
		Helper_4B74E0(thread, &buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x68F (@0x4B7F20,
	//  objdump): snapshots this node's world position
	//  (GetWorldPos @88CA80) and the args[2] node's world
	//  position into buffers, stores delta = nodePos - targetPos
	//  into thread local slots 0..2 and its length into slot 3
	//  (x87 order dz*dz+dy*dy+dx*dx, sqrt). Gated on
	//  thread+0x3C (bails to Decrease) and on length < 50.0f
	//  ([0x9B3968]; fcomip jbe tails at >= 50). Then journals
	//  _86B4B0(0xA), params+0x3C = args[0], _86B4B0(0xB),
	//  params+0x40 = (1.0f - length * 0.02f ([0x9B3BCC])) *
	//  args[1] float, _86B4B0(9) (store executes before the
	//  journal call natively), params+0x30..0x38 = (0,0,0).
	//  Selects a send id: params+0x40 < 0.6f ([0x9BE5B4]) -> 7;
	//  else Rand_number (@484FA0 on tBuiltin) < 0.4f ([0x9B74F0])
	//  -> 1, else 0 (native relies on the zeroed scratch word at
	//  buf+0). Sends SendScript -2 (@869E60) to the Cache
	//  params[0x254] node's params+0x64 node with buf =
	//  {id, params+0x3C * 0.7f ([0x9B3B98]), 0.2f ([0x9B3B90]), 0},
	//  then Decreases. Runs on the 0x68F message (thread handler
	//  @4B7A40).
	static void State_4B7F20(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		const int* data = (const int*)args;

		Vector4f nodePos;
		node->GetWorldPos(nodePos);
		Node* targetNode = (Node*)(uintptr_t)(uint32_t)data[2];
		Vector4f targetPos;
		if (targetNode)
			targetNode->GetWorldPos(targetPos);
		const float* nf = (const float*)&nodePos;
		const float* tf = (const float*)&targetPos;
		slotF(0) = nf[0] - tf[0];
		slotF(1) = nf[1] - tf[1];
		slotF(2) = nf[2] - tf[2];

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const float length = sqrtf(slotF(2) * slotF(2) + slotF(1) * slotF(1) +
		                           slotF(0) * slotF(0));
		slotF(3) = length;
		if (length >= 50.0f)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xA);
		parameters[0x3C / sizeof(uint32_t)] = (uint32_t)data[0];
		node->_86B4B0(0xB);
		paramF(0x40) = (1.0f - length * 0.02f) * *(const float*)&data[1];
		node->_86B4B0(9);
		parameters[0x30 / sizeof(uint32_t)] = 0;
		parameters[0x34 / sizeof(uint32_t)] = 0;
		parameters[0x38 / sizeof(uint32_t)] = 0;

		int sendId;
		if (paramF(0x40) < 0.6f)
		{
			sendId = 7;
		}
		else
		{
			float randFloat = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randFloat);
			sendId = (randFloat < 0.4f) ? 1 : 0;
		}
		int sendBuf[4] = {sendId, 0, 0, 0};
		*(float*)&sendBuf[1] = paramF(0x3C) * 0.7f;
		*(float*)&sendBuf[2] = 0.2f;
		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -2, sendBuf);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x43B (@0x4B42B0,
	//  objdump): when args[0] != CommonScriptNode ([0xA3B590])
	//  params+0x84, TriggerScript(0x3A, 0x3A, &args0) (@86A2B0)
	//  on the params+0x1C node; gated on thread+0x3C, journals
	//  _86B4B0(0x1A) on this node and zeroes params+0x9C float.
	//  Always ends with DecreaseStateMessageCount (thread =
	//  first argument). Runs on the 0x43B message (thread handler
	//  @4B83F0).
	static void State_4B42B0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int* data = (const int*)args;
		//  Port guard: character_special_Move_ctrl sends -12 with a null
		//  argument (native @0x5F8DAC), so the native body can only run when
		//  the target thread resolves a different method; never dereference
		//  a null argument here.
		if (!data)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t common84 = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)]
			: 0;
		if ((uint32_t)data[0] == common84)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* target = ParamNode(node, 0x1C);
		int buf = data[0];
		if (target)
			target->TriggerScript(0x3A, 0x3A, (const uint8_t*)&buf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x1A);
		*(float*)&parameters[0x9C / sizeof(uint32_t)] = 0.0f;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x5B5 (@0x4B4320,
	//  objdump): resets this node's camera offsets -- native
	//  execution order: _86B4B0(0x16), params+0x84 = 0,
	//  _86B4B0(0x17), params+0x88 = 0.0f, _86B4B0(0x15),
	//  params+0x78..0x80 = (0,0,0) ([0x9B7084..8C]; fourth zero
	//  loaded but never stored), _86B4B0(0x19), params+0x98 =
	//  3.0f ([0x9B3798]). Always ends with
	//  DecreaseStateMessageCount. Runs on the 0x5B5 message
	//  (thread handler @4B83F0).
	static void State_4B4320(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x16);
		parameters[0x84 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x17);
		*(float*)&parameters[0x88 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x15);
		parameters[0x78 / sizeof(uint32_t)] = 0;
		parameters[0x7C / sizeof(uint32_t)] = 0;
		parameters[0x80 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x19);
		*(float*)&parameters[0x98 / sizeof(uint32_t)] = 3.0f;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x690 (@0x4B4240,
	//  objdump): TriggerScript(0x3C, 0x3C, null) (@86A2B0) on the
	//  params+0x1C node; gated on thread+0x3C, then
	//  TriggerScript(0x3A, 0x3A, &common84) on the same node with
	//  common84 = CommonScriptNode ([0xA3B590]) params+0x84; gated
	//  again, journals _86B4B0(0x1A) on this node and zeroes
	//  params+0x9C float. Always ends with
	//  DecreaseStateMessageCount. Runs on the 0x690 message
	//  (thread handler @4B83F0).
	static void State_4B4240(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		Node* target = ParamNode(node, 0x1C);
		if (target)
			target->TriggerScript(0x3C, 0x3C, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t common84 = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)]
			: 0;
		int buf = (int)common84;
		target = ParamNode(node, 0x1C);
		if (target)
			target->TriggerScript(0x3A, 0x3A, (const uint8_t*)&buf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x1A);
		*(float*)&parameters[0x9C / sizeof(uint32_t)] = 0.0f;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_move_ctrl", "Node", false, true);
		
		inst->AddMember(0xbe9, nullptr, 0);
		inst->AddMember(0x949, nullptr, 0);
		inst->AddMember(0xbe8, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x1719, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x171a, (char*)"0.600000", 0);
		inst->AddMember(0x176, nullptr, 0);
		inst->AddMember(0x171b, (char*)"0.100000", 0);
		inst->AddMember(0x171c, nullptr, 0);
		inst->AddMember(0x171d, (char*)"0.000000", 0);
		inst->AddMember(0x8cd, (char*)"0.000000", 0);
		inst->AddMember(0x171e, (char*)"false", 0);
		inst->AddMember(0x171f, (char*)"0", 0);
		inst->AddMember(0x1720, (char*)"0.000000", 0);
		inst->AddMember(0x1721, (char*)"0.000000", 0);
		inst->AddMember(0x1722, (char*)"0", 0);
		inst->AddMember(0x1723, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x1240, nullptr, 0);
		inst->AddMember(0x1724, nullptr, 0);
		inst->AddMember(0x1725, nullptr, 0);
		inst->AddMember(0x1726, nullptr, 0);
		inst->AddMember(0x16d9, (char*)"false", 0);
		inst->AddMember(0x1727, nullptr, 0);
		inst->AddMember(0x1226, nullptr, 0);
		inst->AddMember(0x1728, nullptr, 0);
		inst->AddMember(0x1729, (char*)"0.000000", 0);
		inst->AddMember(0x172a, (char*)"true", 0);
		inst->AddMember(0x172b, (char*)"true", 0);
		inst->AddMember(0x172c, (char*)"false", 0);
		inst->AddMember(0x172d, (char*)"0.000000", 0);
		inst->AddMember(0x172e, (char*)"0.000000", 0);
		inst->AddMember(0x172f, (char*)"0.750000", 0);
		inst->AddMember(0x1140, nullptr, 0);
		inst->AddMember(0x1730, (char*)"0", 0);
		inst->AddMember(0x1731, nullptr, 0);
		inst->AddMember(0x1732, nullptr, 0);
		inst->AddMember(0x1733, nullptr, 0);
		inst->AddMember(0x1734, (char*)"false", 0);
		inst->AddMember(0xadf, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x1668, (char*)"false", 0);
		//  Method/local registration in @0x4B84F0 (objdump-verified:
		//  *(inst+0x60) = @4B4000; AddMethod pushes state/thread/id;
		//  AddLocal pushes (handler, type) with tVECTOR=[0xA3CEB4],
		//  tNUMBER=[0xA3CEC0], tINTEGER=[0xA3CEB8]).
		inst->SetField60(&Handler_4B4000);
		inst->AddMethod(0x13a, &Handler_4B4000, &State_4B84A0);
		inst->AddMethod(0x13b, &Handler_4B4000, &State_4B4070);
		inst->AddMethod(0x13c, &Handler_4B4000, &State_4B40B0);
		inst->AddMethod(0x1a0, &Handler_4B4000, &State_4B4200);
		inst->AddMethod(0x1d7, &Handler_4B4000, &State_4B41B0);
		inst->AddMethod(0x26b, &Handler_4B7A40, &State_4B8270);
		inst->AddMethod(0x26c, &Handler_4B7A40, &State_4B8370);
		inst->AddMethod(0x359, &Handler_4B7A40, &State_4B7EA0);
		inst->AddMethod(0x35c, &Handler_4B7A40, &State_4B83C0);
		inst->AddMethod(0x68f, &Handler_4B7A40, &State_4B7F20);
		inst->AddMethod(0x43b, &Handler_4B83F0, &State_4B42B0);
		inst->AddMethod(0x5b5, &Handler_4B83F0, &State_4B4320);
		inst->AddMethod(0x690, &Handler_4B83F0, &State_4B4240);
		inst->AddLocal(&Handler_4B4000, nullptr);
		inst->AddLocal(&Handler_4B7A40, tVECTOR);
		inst->AddLocal(&Handler_4B7A40, tNUMBER);
		inst->AddLocal(&Handler_4B7A40, tINTEGER);
		inst->AddLocal(&Handler_4B83F0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_move_ctrl::Create();