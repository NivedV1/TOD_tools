//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6AB200, Handler_6AA4C0 @0x6AA4C0 (field_60; methods
//    0x13B/0x161/0x461), Handler_6AA530 @0x6AA530 (method 0x4AD),
//    Handler_6AAF40 @0x6AAF40 (methods 0x13E/0x4AD/0x4AE),
//    State_6AAE90 @0x6AAE90 (0x13B), State_6AAEE0 @0x6AAEE0 (0x161),
//    State_6AAF20 @0x6AAF20 (0x461), State_6AB130 @0x6AB130 (0x4AD),
//    State_6AB150 @0x6AB150 (0x13E), State_6AB170 @0x6AB170 (0x4AE),
//    State_6AB1D0 @0x6AB1D0 (0x4AD), Helper_6AA580 @0x6AA580 and
//    Local_6AA9F0 @0x6AA9F0 (unregistered layout helpers).
//
//  HUD health-effects bar: it lays out the bar sprite against two marker
//  sprites (parent properties 0xE52 / 0x1061 and property 7), pulls the
//  temporary health ratio from the cached params+0x258 node and stores
//  the interpolated value at params+0x18 for the effect shader.
//  GlobalScriptsArray[315] (@0xA3BC90) is the baked script the method
//  pairs are installed against. Null guards are port-side (native
//  dereferences directly).
class HUD_health_effects_bar : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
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

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: frame-wait tail (native @0x6AB0DC/@0x6AB0F5 blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when the thread is
	//  scene-time synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy): clear
	//  the target node's Disable bit via SetFlags(flags & 0xFFE) unless
	//  Common params+0x88 is set.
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

	//  Purpose: native @0x62E140 flag helper (character_root copy): set
	//  the target node's Disable bit via SetFlags((flags & 0xFFE) | 1)
	//  unless target is this node's params+0x84, params+0x88 is set, or
	//  target is null.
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

	//  Purpose: sprite layout shared by Helper_6AA580 and
	//  Local_6AA9F0 (objdump + REA): resize the bar sprite to
	//  {size.x+2, size.y, size.z}, then to {size.x,
	//  marker7Size.y-4, size.z}, then position it at
	//  {marker1061Pos.x+7, barPos.y, barPos.z} and finally at
	//  {barPos.x, marker7Pos.y+2, barPos.z}. Marker nodes come from the
	//  parent's properties 7 and 0x1061.
	static void LayoutBarSprite(Node* spriteNode, Node* parent)
	{
		if (!spriteNode || !parent)
			return;
		Sprite* const sprite = (Sprite*)spriteNode;

		Vector4f size;
		sprite->GetSpriteSize(size);
		const float sy = size.y;
		const float sz = size.z;

		uint32_t markerE52 = 0;
		parent->GetScriptEntityPropertyValue(0xE52, (uint8_t*)&markerE52);

		sprite->GetSpriteSize(size);
		sprite->SetSpriteSize(Vector4f(size.x + 2.0f, sy, sz, 0.0f));

		sprite->GetSpriteSize(size);
		const float sx2 = size.x;
		const float sz2 = size.z;

		uint32_t marker7 = 0;
		PollWord_869E80(parent, 7, (int*)&marker7);
		Vector4f marker7Size(0.0f, 0.0f, 0.0f, 0.0f);
		if (marker7)
			((Sprite*)(uintptr_t)marker7)->GetSpriteSize(marker7Size);
		sprite->SetSpriteSize(Vector4f(sx2, marker7Size.y - 4.0f, sz2, 0.0f));

		Vector4f pos;
		sprite->GetPos(pos);

		uint32_t marker1061 = 0;
		parent->GetScriptEntityPropertyValue(0x1061, (uint8_t*)&marker1061);
		Vector4f marker1061Pos(0.0f, 0.0f, 0.0f, 0.0f);
		if (marker1061)
			((Node*)(uintptr_t)marker1061)->GetPos(marker1061Pos);
		sprite->SetPos(Vector4f(marker1061Pos.x + 7.0f, pos.y, pos.z, 0.0f));

		sprite->GetPos(pos);
		uint32_t marker7b = 0;
		PollWord_869E80(parent, 7, (int*)&marker7b);
		Vector4f marker7Pos(0.0f, 0.0f, 0.0f, 0.0f);
		if (marker7b)
			((Node*)(uintptr_t)marker7b)->GetPos(marker7Pos);
		sprite->SetPos(Vector4f(pos.x, marker7Pos.y + 2.0f, pos.z, 0.0f));
	}

	//  Purpose: layout helper @0x6AA580 (called by the 0x4AD/0x461/
	//  0x13E method handlers with a null arg): run LayoutBarSprite on
	//  the params+0x0C sprite, then derive the effect ratio:
	//  params+0x1C = (cache258[7] - cache258[8]) / cache258[7]
	//  (clamped to 0 when <= 0, journal 6 around it) and
	//  params+0x18 = (params+0x1C / parentProp0xC) * params+0x14
	//  + params+0x10 (journal 5). The cached node is Cache
	//  params+0x258; journals are on the current node.
	static void Helper_6AA580(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const parent = node->m_Parent;

		LayoutBarSprite((Node*)(uintptr_t)params[0xC / sizeof(uint32_t)], parent);

		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		float scale = 0.0f;
		float base = 0.0f;
		float range = 0.0f;
		if (cache258 && cache258->m_Parameters)
		{
			base = *(float*)&cache258->m_Parameters[0x1C / sizeof(uint32_t)];
			scale = *(float*)&cache258->m_Parameters[0x20 / sizeof(uint32_t)];
			range = *(float*)&cache258->m_Parameters[0x1C / sizeof(uint32_t)];
		}

		node->_86B4B0(6);
		float ratio = (range != 0.0f) ? (base - scale) / range : 0.0f;
		*(float*)&params[0x1C / sizeof(uint32_t)] = ratio;
		if (ratio <= 0.0f)
		{
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = 0;
		}

		int parentWordC = 0;
		PollWord_869E80(parent, 0xC, &parentWordC);
		node->_86B4B0(5);
		const float divisor = *(const float*)&parentWordC;
		const float current = *(const float*)&params[0x1C / sizeof(uint32_t)];
		const float mul = *(const float*)&params[0x14 / sizeof(uint32_t)];
		const float add = *(const float*)&params[0x10 / sizeof(uint32_t)];
		*(float*)&params[0x18 / sizeof(uint32_t)] =
			(divisor != 0.0f) ? (current / divisor) * mul + add : add;
	}

	//  Purpose: layout helper @0x6AA9F0 (called by State_6AAE90):
	//  resolve the "Crisis_Bar" child of the current node into
	//  params+0x0C (journal 2), run LayoutBarSprite, then disable/flag it
	//  through Helper_62E140 under CommonScriptNode and seed the effect
	//  fields: params+0x04 = 0.1f (journal 3), params+0x08 = 0.4f
	//  (journal 4), params+0x20 = 1.0f (journal 7), params+0x08 =
	//  cache254 params+0x30 (journal 1); the out word is set to 1.
	static void Local_6AA9F0(ScriptThread* thread, void* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		int findArgs[2] = {0, (int)(uintptr_t)"Crisis_Bar"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(2);
		params[0x0C / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread->HasCallStackRef())
			return;

		LayoutBarSprite((Node*)(uintptr_t)params[0x0C / sizeof(uint32_t)], node->m_Parent);

		int target = (int)params[0x0C / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &target);

		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(3);
		*(float*)&params[0x04 / sizeof(uint32_t)] = 0.1f;
		node->_86B4B0(4);
		*(float*)&params[0x08 / sizeof(uint32_t)] = 0.4f;
		node->_86B4B0(7);
		*(float*)&params[0x20 / sizeof(uint32_t)] = 1.0f;

		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t word = cache254 ? ParamWord(cache254, 0x30) : 0;
		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = word;

		if (out)
			*(int*)out = 1;
	}

	//  Purpose: park handler @0x6AA4C0 (field_60; thread handler for
	//  methods 0x13B/0x161/0x461): state 0 falls into the park
	//  epilogue, states 1/2 gate PopFromStackAndSetCurrent(2) when a
	//  saved callstack ref exists (-1 releases, 1 returns), any other
	//  state releases. Epilogue: state = 1, Sleeping set /
	//  SleepRealTime cleared, scene time read (the native bit-25 test
	//  is dead after the flag update), sleep until -1.
	static void Handler_6AA4C0(ScriptThread* thread)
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

	//  Purpose: park handler @0x6AA530 (thread handler of method
	//  0x4AD): state 0 parks with SetSleepTime(-1.0f, false); states
	//  1/2 gate PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 and all other states release, 1 returns).
	static void Handler_6AA530(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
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

	//  Purpose: thread handler @0x6AAF40 (methods 0x13E/0x4AD/0x4AE;
	//  jump table @0x6AB118, states 0..4): state 0 adjusts by 4 locals,
	//  zeroes local 1/3, runs Helper_6AA580, gates pop(1), sets
	//  property 0x28 = 0 on params+0x0C, runs Helper_62E110 under
	//  Common and gates pop(2). State 1 enters after the helper, state 2
	//  after the property set, states 3/4 at the common body:
	//  local2 = clamp((local3 ? local0 : 1 - local0) / params+0x18,
	//  0, 1), published to the params+0x0C node's property 0x28; local0
	//  advances by Scene::RealTimePassed and wraps (toggling local3)
	//  past params+0x18; then state 3 and a one-frame wait.
	static void Handler_6AAF40(ScriptThread* thread)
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
			localF(1) = 0.0f;
			local(3) = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_6AA580(thread, nullptr);
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			{
				const float zero = 0.0f;
				if (Node* const setter = (Node*)(uintptr_t)params[0x0C / sizeof(uint32_t)])
					setter->CallPropertySetter(0x28, &zero);
			}
			{
				int target = (int)params[0x0C / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &target);
			}
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 1:
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			{
				const float zero = 0.0f;
				if (Node* const setter = (Node*)(uintptr_t)params[0x0C / sizeof(uint32_t)])
					setter->CallPropertySetter(0x28, &zero);
			}
			{
				int target = (int)params[0x0C / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &target);
			}
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 3:
		case 4:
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
			break;

		default:
			release();
			return;
		}

		{
			const float duration = *(const float*)&params[0x18 / sizeof(uint32_t)];
			float ratio = (local(3) == 0) ? (1.0f - localF(0) / duration) : (localF(0) / duration);
			if (ratio < 0.0f)
				ratio = 0.0f;
			else if (ratio > 1.0f)
				ratio = 1.0f;
			localF(2) = ratio;

			if (Node* const setter = (Node*)(uintptr_t)params[0x0C / sizeof(uint32_t)])
				setter->CallPropertySetter(0x28, &ratio);

			localF(0) += Scene::RealTimePassed;
			if (localF(0) > duration)
			{
				localF(0) = 0.0f;
				local(3) = (local(3) == 0) ? 1 : 0;
			}

			thread->GetCurrentStackElement()->m_Current = 3;
			FrameWaitTail(thread);
		}
	}

	//  Purpose: paired state for method 0x13B (@0x6AAE90, objdump):
	//  run Local_6AA9F0(thread, &out); when out is 0, journal 0 and
	//  zero params+0x04; Decrease tail.
	static void State_6AAE90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Local_6AA9F0(thread, &out);
		if (out == 0)
		{
			if (node)
				node->_86B4B0(0);
			if (node && node->m_Parameters)
				node->m_Parameters[0x04 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6AAEE0, objdump):
	//  when params+0x04 is non-zero, install the Handler_6AA4C0 ->
	//  Handler_6AA530 pair in phase 0 against GlobalScriptsArray[315];
	//  Decrease tail.
	static void State_6AAEE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x04 / sizeof(uint32_t)] != 0)
			thread->StoreMethodInformation(&Handler_6AA4C0, 0, &Handler_6AA530,
			                               node, (Scriptbaked*)GlobalScriptsArray[315]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6AAF20, objdump):
	//  run Helper_6AA580(thread, nullptr); Decrease tail.
	static void State_6AAF20(ScriptThread* thread, void*)
	{
		Helper_6AA580(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4AD (@0x6AB130,
	//  objdump): run Helper_6AA580(thread, nullptr); Decrease tail.
	static void State_6AB130(ScriptThread* thread, void*)
	{
		Helper_6AA580(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x6AB150,
	//  objdump): run Helper_6AA580(thread, nullptr); Decrease tail.
	static void State_6AB150(ScriptThread* thread, void*)
	{
		Helper_6AA580(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4AE (@0x6AB170,
	//  objdump): target = params+0x0C; Helper_62E140(thread, &target)
	//  under CommonScriptNode; when no saved callstack ref remains,
	//  install the Handler_6AA530 -> Handler_6AAF40 pair in phase -1
	//  against GlobalScriptsArray[315] on the current node; Decrease
	//  tail.
	static void State_6AB170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int target = node ? (int)ParamWord(node, 0x0C) : 0;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &target);

		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6AAF40, -1, &Handler_6AA530,
			                               node, (Scriptbaked*)GlobalScriptsArray[315]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4AD (@0x6AB1D0,
	//  objdump): install the Handler_6AA530 -> Handler_6AAF40 pair in
	//  phase -1 against GlobalScriptsArray[315] on the current node;
	//  Decrease tail.
	static void State_6AB1D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6AA530, -1, &Handler_6AAF40,
		                               node, (Scriptbaked*)GlobalScriptsArray[315]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_health_effects_bar", "Node", false, true);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1069, nullptr, 0);
		inst->AddMember(0x106a, nullptr, 0);
		inst->AddMember(0x106b, nullptr, 0);
		inst->AddMember(0x106c, nullptr, 0);
		inst->AddMember(0xe4d, nullptr, 0);
		inst->AddMember(0x106d, nullptr, 0);
		inst->AddMember(0x106e, nullptr, 0);
		inst->SetField60(&Handler_6AA4C0);
		inst->AddMethod(0x13b, &Handler_6AA4C0, &State_6AAE90);
		inst->AddMethod(0x13e, &Handler_6AAF40, &State_6AB150);
		inst->AddMethod(0x161, &Handler_6AA4C0, &State_6AAEE0);
		inst->AddMethod(0x461, &Handler_6AA4C0, &State_6AAF20);
		inst->AddMethod(0x4ad, &Handler_6AA530, &State_6AB1D0);
		inst->AddMethod(0x4ad, &Handler_6AAF40, &State_6AB130);
		inst->AddMethod(0x4ae, &Handler_6AAF40, &State_6AB170);
		inst->AddLocal(&Handler_6AA4C0, nullptr);
		inst->AddLocal(&Handler_6AA530, nullptr);
		inst->AddLocal(&Handler_6AAF40, tNUMBER);
		inst->AddLocal(&Handler_6AAF40, tNUMBER);
		inst->AddLocal(&Handler_6AAF40, tNUMBER);
		inst->AddLocal(&Handler_6AAF40, tTRUTH);
		inst->CalculateSize();
		return inst;
	};
};

HUD_health_effects_bar::Create();
