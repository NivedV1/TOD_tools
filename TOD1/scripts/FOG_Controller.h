//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x682540, Handler_681550 @0x681550 (field_60; methods
//    0x13A/0x144/0x277/0x517), State_6815D0 @0x6815D0 (0x13A),
//    State_681720 @0x681720 (0x144), State_682050 @0x682050 (0x277),
//    State_681770 @0x681770 (0x517), Local_6817C0 @0x6817C0 (per-frame
//    fog colour/density/start/end blender installed by 0x277).
//
//  Fog controller: registers this Fog node in the Cache record
//  (params+0x2CC, params+0x560 cleared) and copies the Fog fields
//  (raw node offsets: +0x54 start, +0x58 end, +0x5C density,
//  +0x60..0x68 colour RGB; TOD1/Fog.h layout) into params+0x34..
//  +0x48. Method 0x277 seeds a target (args vector/density/start/end)
//  and installs Local_6817C0, which eases the live Fog fields toward
//  the targets at the params velocities. Null guards are port-side
//  (native dereferences directly).
class FOG_Controller : public Scriptbaked
{
public:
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
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: frame-wait tail (native @0x681FEB/@0x681FFF blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when the thread is
	//  scene-time synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: Fog setters @0x6814A0/@0x681460/@0x681480 on the Fog
	//  node. Asm shims to the repo Fog methods (mangled names from
	//  Fog.cpp.o; Fog setters are private in Fog.h), called with the
	//  fog node as this.
	static void FogSetColorRGB_6814A0(Node* target, const ColorRGB& color)
	{
		((FOG_Controller*)(void*)target)->FogSetColorRGB_6814A0(color);
	}
	void FogSetColorRGB_6814A0(const ColorRGB& color)
		asm("_ZN3Fog11SetColorRGBERK8ColorRGB");

	static void FogSetStart_681460(Node* target, const float value)
	{
		((FOG_Controller*)(void*)target)->FogSetStart_681460(value);
	}
	void FogSetStart_681460(const float start)
		asm("_ZN3Fog8SetStartEf");

	static void FogSetEnd_681480(Node* target, const float value)
	{
		((FOG_Controller*)(void*)target)->FogSetEnd_681480(value);
	}
	void FogSetEnd_681480(const float end)
		asm("_ZN3Fog6SetEndEf");

	//  Purpose: park handler @0x681550 (field_60; thread handler for
	//  methods 0x13A/0x144/0x277/0x517): state 0 adjusts by 2 locals;
	//  states 1/2 gate PopFromStackAndSetCurrent(2) when a saved
	//  callstack ref exists, any other state releases. Release drops
	//  two stack words then pops. Park epilogue: state 1, Sleeping
	//  set / SleepRealTime cleared, scene time read (unless already
	//  real-time), sleep until -1.
	static void Handler_681550(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto release = [&]()
		{
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x6815D0, objdump):
	//  journal 0x93 on Cache, Cache params+0x2CC = current node;
	//  journal 0x138 on Cache, Cache params+0x560 = 0; copy the Fog
	//  colour (journals 8/9/0xA/0xB: params+0x34/38/3C = colour RGB,
	//  params+0x40 = density, params+0x44 = start, params+0x48 =
	//  end); resolve "default_skybox" under the parent into
	//  params+0x4C (journal 0xC). Decrease tail.
	static void State_6815D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t* const cacheParams = CacheScriptNode ? CacheScriptNode->m_Parameters : nullptr;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x93);
		if (cacheParams)
			cacheParams[0x2CC / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x138);
		if (cacheParams)
			cacheParams[0x560 / sizeof(uint32_t)] = 0;

		const float* const fogFields = (const float*)((const char*)node + 0x54);
		node->_86B4B0(8);
		params[0x34 / sizeof(uint32_t)] = *(const uint32_t*)(fogFields + 3);
		params[0x38 / sizeof(uint32_t)] = *(const uint32_t*)(fogFields + 4);
		params[0x3C / sizeof(uint32_t)] = *(const uint32_t*)(fogFields + 5);
		node->_86B4B0(9);
		params[0x40 / sizeof(uint32_t)] = *(const uint32_t*)(fogFields + 2);
		node->_86B4B0(0xA);
		params[0x44 / sizeof(uint32_t)] = *(const uint32_t*)(fogFields + 0);
		node->_86B4B0(0xB);
		params[0x48 / sizeof(uint32_t)] = *(const uint32_t*)(fogFields + 1);

		int findArgs[2] = {0, (int)(uintptr_t)"default_skybox"};
		if (node->m_Parent)
			node->m_Parent->FindNode_Impl(findArgs);
		node->_86B4B0(0xC);
		params[0x4C / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x681720, objdump):
	//  journal 0x93 on Cache, Cache params+0x2CC = 0; journal 0x138
	//  on Cache, Cache params+0x560 = 0. Decrease tail.
	static void State_681720(ScriptThread* thread, void*)
	{
		uint32_t* const cacheParams = CacheScriptNode ? CacheScriptNode->m_Parameters : nullptr;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x93);
		if (cacheParams)
			cacheParams[0x2CC / sizeof(uint32_t)] = 0;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x138);
		if (cacheParams)
			cacheParams[0x560 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x517 (@0x681770, objdump):
	//  read Cache params+0x274 node's params+0x04 word, journal 0xE
	//  on the current node, params+0x54 = that word, journal 0xD,
	//  params+0x50 = 1. Decrease tail.
	static void State_681770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		uint32_t word = 0;
		if (Node* const cached = ParamNode(CacheScriptNode, 0x274))
			word = ParamWord(cached, 0x04);
		node->_86B4B0(0xE);
		params[0x54 / sizeof(uint32_t)] = word;
		node->_86B4B0(0xD);
		params[0x50 / sizeof(uint32_t)] = 1;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: one easing step of Local_6817C0 (@0x6817C0 channel
	//  blocks): when the velocity magnitude exceeds 5000.0f
	//  ([0x9B5C78]) snap to the target, else advance by
	//  velocity * Scene::TimePassed (@A3DCC4) and clamp between the
	//  current value and the target.
	static float ApproachChannel(const float current, const float velocity, const float target)
	{
		if (velocity > 5000.0f)
			return target;
		const float stepped = current + velocity * Scene::TimePassed;
		const float lo = (current < target) ? current : target;
		const float hi = (current < target) ? target : current;
		if (stepped < lo)
			return lo;
		if (stepped > hi)
			return hi;
		return stepped;
	}

	//  Purpose: per-frame fog blender @0x6817C0 (installed by
	//  State_682050; jump table states 0..8, locals: 0 = truth
	//  "still moving" flag, 1 = vector current colour). State 0
	//  adjusts by 4 locals, sets the flag, sets script priority 3
	//  (@0x4A0C40); states 7/8 gate pop(8) then, when the flag is
	//  set, ease colour (gates 1/2/3), publish SetColorRGB
	//  (@0x6814A0), zero the colour velocity when arrived (journal
	//  4); ease density (gate 4, journal 5), start via SetStart
	//  (@0x681460, gate 5, journal 6) and end via SetEnd
	//  (@0x681480, gate 6, journal 7), each zeroing its velocity
	//  on arrival and re-setting the moving flag when unfinished.
	//  Parks in state 7 with a frame wait. Release drops four
	//  stack words then pops.
	static void Local_6817C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto localF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto gate = [&](int words) -> int
		{
			//  0 = continue, 1 = plain return, -1 = release.
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto release = [&]()
		{
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			local(0) = 1;
			node->SetScriptPriority(3);
			break;

		case 1:
			break;

		case 7:
		case 8:
			{
				const int r = gate(8);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		default:
			break;
		}

		if (thread->GetCurrentStackElement()->m_Current == 0 ||
		    thread->GetCurrentStackElement()->m_Current == 1)
		{
			//  States 0/1 fall through to the colour easing below
			//  after their gates (native state dispatch shares the
			//  gate-8 entry for 7/8 and the body for 0/1).
		}

		if (local(0) == 0)
		{
			release();
			return;
		}
		local(0) = 0;

		ScriptThread::CurrentScriptNode = node;
		float* const fogColor = (float*)((char*)node + 0x60);
		const float targets[3] = {
			*(const float*)&params[0x04 / sizeof(uint32_t)],
			*(const float*)&params[0x08 / sizeof(uint32_t)],
			*(const float*)&params[0x0C / sizeof(uint32_t)],
		};
		const float velocities[3] = {
			*(const float*)&params[0x1C / sizeof(uint32_t)],
			*(const float*)&params[0x20 / sizeof(uint32_t)],
			*(const float*)&params[0x24 / sizeof(uint32_t)],
		};
		for (int c = 0; c < 3; ++c)
		{
			localF(1 + c) = ApproachChannel(fogColor[c], velocities[c], targets[c]);
			if (c < 2)
			{
				const int r = gate(1 + c);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
		}

		{
			const ColorRGB color(localF(1), localF(2), localF(3), 0.0f);
			FogSetColorRGB_6814A0(node, color);
		}

		if (fogColor[0] != localF(1) || fogColor[1] != localF(2) || fogColor[2] != localF(3))
		{
			local(0) = 1;
		}
		else
		{
			node->_86B4B0(4);
			if (tBuiltin)
			{
				Vector4f zeroVec;
				tBuiltin->GetZeroVector(zeroVec);
				params[0x1C / sizeof(uint32_t)] = *(const uint32_t*)&zeroVec.x;
				params[0x20 / sizeof(uint32_t)] = *(const uint32_t*)&zeroVec.y;
				params[0x24 / sizeof(uint32_t)] = *(const uint32_t*)&zeroVec.z;
			}
		}

		{
			float* const fogDensity = (float*)((char*)node + 0x5C);
			ScriptThread::CurrentScriptNode = node;
			const float target = *(const float*)&params[0x10 / sizeof(uint32_t)];
			const float velocity = *(const float*)&params[0x28 / sizeof(uint32_t)];
			*fogDensity = ApproachChannel(*fogDensity, velocity, target);
			if (*fogDensity != target)
			{
				local(0) = 1;
			}
			else
			{
				node->_86B4B0(5);
				params[0x28 / sizeof(uint32_t)] = 0;
			}
		}
		{
			const int r = gate(4);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

		{
			float* const fogStart = (float*)((char*)node + 0x54);
			ScriptThread::CurrentScriptNode = node;
			const float target = *(const float*)&params[0x14 / sizeof(uint32_t)];
			const float velocity = *(const float*)&params[0x2C / sizeof(uint32_t)];
			const float stepped = ApproachChannel(*fogStart, velocity, target);
			FogSetStart_681460(node, stepped);
			if (*fogStart != target)
			{
				local(0) = 1;
			}
			else
			{
				node->_86B4B0(6);
				params[0x2C / sizeof(uint32_t)] = 0;
			}
		}
		{
			const int r = gate(5);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

		{
			float* const fogEnd = (float*)((char*)node + 0x58);
			ScriptThread::CurrentScriptNode = node;
			const float target = *(const float*)&params[0x18 / sizeof(uint32_t)];
			const float velocity = *(const float*)&params[0x30 / sizeof(uint32_t)];
			const float stepped = ApproachChannel(*fogEnd, velocity, target);
			FogSetEnd_681480(node, stepped);
			if (*fogEnd != target)
			{
				local(0) = 1;
			}
			else
			{
				node->_86B4B0(7);
				params[0x30 / sizeof(uint32_t)] = 0;
			}
		}
		{
			const int r = gate(6);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}

		thread->GetCurrentStackElement()->m_Current = 7;
		FrameWaitTail(thread);
	}

	//  Purpose: paired state for method 0x277 (@0x682050, objdump):
	//  local0 = args+0x18 float (the blend duration); the rate
	//  local1 is 50000.0f ([0x9C250C]) when the Cache params+0x274
	//  word is within 100 of params+0x54 with params+0x50 set, or
	//  when args+0x18 <= 0, else 1/args+0x18 (local0 zeroed in the
	//  snap cases). Target colour = args xyz, or the live Fog
	//  colour when all three are -1.0f ([0x9B3364]): indices 0/4
	//  choose the branch (journals 0/4), params+0x04/08/0C = target,
	//  colour velocity params+0x1C/20/24 = (colour - target)*rate;
	//  density/start/end targets params+0x10/14/18 from args+0x0C/
	//  10/14 with velocities params+0x28/2C/30 =
	//  (target - live field)*rate (journals 1/5, 2/6, 3/7); when an
	//  args component is negative the live field is kept with zero
	//  velocity. Finally journal 0xD, params+0x50 = 0, install the
	//  Local_6817C0 blender pair in phase 0 (@0x48CE10) against
	//  GlobalScriptsArray[145]. Decrease tail.
	static void State_682050(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const float* const argF = (const float*)args;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto localF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };

		localF(0) = argF[0x18 / sizeof(float)];
		float rate = 0.0f;
		{
			uint32_t cacheWord = 0;
			if (Node* const cached = ParamNode(CacheScriptNode, 0x274))
				cacheWord = ParamWord(cached, 0x04);
			const int diff = (int)cacheWord - (int)params[0x54 / sizeof(uint32_t)];
			if (diff < 100 && params[0x50 / sizeof(uint32_t)] != 0)
			{
				localF(0) = 0.0f;
				rate = 50000.0f;
			}
			else if (localF(0) <= 0.0f)
			{
				localF(0) = 0.0f;
				rate = 50000.0f;
			}
			else
			{
				rate = 1.0f / localF(0);
			}
		}

		float* const fogColor = (float*)((char*)node + 0x60);
		const bool useLiveColor = (argF[0] == -1.0f && argF[1] == -1.0f && argF[2] == -1.0f);
		float targetColor[3];
		float velocityColor[3];
		if (useLiveColor)
		{
			node->_86B4B0(0);
			targetColor[0] = fogColor[0];
			targetColor[1] = fogColor[1];
			targetColor[2] = fogColor[2];
			velocityColor[0] = velocityColor[1] = velocityColor[2] = 0.0f;
		}
		else
		{
			node->_86B4B0(0);
			targetColor[0] = argF[0];
			targetColor[1] = argF[1];
			targetColor[2] = argF[2];
			velocityColor[0] = (fogColor[0] - targetColor[0]) * rate;
			velocityColor[1] = (fogColor[1] - targetColor[1]) * rate;
			velocityColor[2] = (fogColor[2] - targetColor[2]) * rate;
		}
		node->_86B4B0(4);
		params[0x04 / sizeof(uint32_t)] = *(const uint32_t*)&targetColor[0];
		params[0x08 / sizeof(uint32_t)] = *(const uint32_t*)&targetColor[1];
		params[0x0C / sizeof(uint32_t)] = *(const uint32_t*)&targetColor[2];
		*(float*)&params[0x1C / sizeof(uint32_t)] = velocityColor[0];
		*(float*)&params[0x20 / sizeof(uint32_t)] = velocityColor[1];
		*(float*)&params[0x24 / sizeof(uint32_t)] = velocityColor[2];

		auto seedChannel = [&](const int argByte, const int targetByte, const int velocityByte,
		                       const int fogByte, const int journalA, const int journalB)
		{
			const float live = *(const float*)((const char*)node + fogByte);
			const float argValue = *argF;
			(void)argValue;
			const float supplied = *(const float*)((const char*)argF + argByte);
			if (supplied >= 0.0f)
			{
				node->_86B4B0((uint32_t)journalA);
				params[targetByte / sizeof(uint32_t)] = *(const uint32_t*)&supplied;
				node->_86B4B0((uint32_t)journalB);
				const float velocity = (supplied - live) * rate;
				params[velocityByte / sizeof(uint32_t)] = *(const uint32_t*)&velocity;
			}
			else
			{
				node->_86B4B0((uint32_t)journalA);
				params[targetByte / sizeof(uint32_t)] = *(const uint32_t*)&live;
				node->_86B4B0((uint32_t)journalB);
				params[velocityByte / sizeof(uint32_t)] = 0;
			}
		};
		seedChannel(0x0C, 0x10, 0x28, 0x5C, 1, 5);
		seedChannel(0x10, 0x14, 0x2C, 0x54, 2, 6);
		seedChannel(0x14, 0x18, 0x30, 0x58, 3, 7);

		node->_86B4B0(0xD);
		params[0x50 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_681550, 0, &Local_6817C0,
		                               node, (Scriptbaked*)GlobalScriptsArray[145]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("FOG_Controller", "Fog", false, true);
		inst->AddMember(0x1228, nullptr, 0);
		inst->AddMember(0x1229, nullptr, 0);
		inst->AddMember(0x122a, nullptr, 0);
		inst->AddMember(0x122b, nullptr, 0);
		inst->AddMember(0x122c, nullptr, 0);
		inst->AddMember(0x122d, nullptr, 0);
		inst->AddMember(0x122e, nullptr, 0);
		inst->AddMember(0x122f, nullptr, 0);
		inst->AddMember(0x8e3, nullptr, 0);
		inst->AddMember(0x8e4, nullptr, 0);
		inst->AddMember(0x8e5, nullptr, 0);
		inst->AddMember(0x8e6, nullptr, 0);
		inst->AddMember(0xd05, nullptr, 0);
		inst->AddMember(0x1230, (char*)"false", 0);
		inst->AddMember(0x1231, nullptr, 0);
		inst->SetField60(&Handler_681550);
		inst->AddMethod(0x13a, &Handler_681550, &State_6815D0);
		inst->AddMethod(0x144, &Handler_681550, &State_681720);
		inst->AddMethod(0x277, &Handler_681550, &State_682050);
		inst->AddMethod(0x517, &Handler_681550, &State_681770);
		inst->AddLocal(&Handler_681550, tNUMBER);
		inst->AddLocal(&Handler_681550, tNUMBER);
		inst->AddLocal(&Local_6817C0, tTRUTH);
		inst->AddLocal(&Local_6817C0, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

FOG_Controller::Create();
