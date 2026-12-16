//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x688960, Handler_686DD0 @0x686DD0 (field_60; methods
//    0x13A/0x13B/0x13D/0x161), Handler_6870F0 @0x6870F0 (the 0x36F+
//    method family), State_686E40 @0x686E40 (0x13A), State_686F90
//    @0x686F90 (0x13D), State_686FB0 @0x686FB0 (0x13B),
//    State_687C90 @0x687C90 (0x50E), State_687D50 @0x687D50 (0x50F),
//    State_687DA0 @0x687DA0 (0x510), State_687E60 @0x687E60 (0x3D6),
//    State_687F20 @0x687F20 (0x511), State_687F70 @0x687F70 (0x3D5),
//    State_688030 @0x688030 (0x36F), State_688110 @0x688110 (0x512),
//    State_6881D0 @0x6881D0 (0x513), State_688260 @0x688260 (0x3DD),
//    State_6882D0 @0x6882D0 (0x3DE), State_6883B0 @0x6883B0 (0x48A),
//    State_688430 @0x688430 (0x3DF), State_688510 @0x688510 (0x48B),
//    State_688580 @0x688580 (0x3DB), State_688660 @0x688660 (0x514),
//    State_6886D0 @0x6886D0 (0x489), State_6888F0 @0x6888F0 (0x161).
//
//  GFX controller: a GFXEffect node whose baked parameters describe
//  eight timed interpolation channels (saturation, the +0x60/+0x5C
//  fields, light bleeding, vignette intensity/shape/size) driven by
//  Handler_6870F0. The 0x50x/0x3Dx states load a channel's
//  {timer, from, to, delay} quadruples into the parameters (journals
//  0xA..0x32), the 0x48x states apply a single clamped value at once,
//  0x13A resolves the Vignette_Noise/DamageVignette children, 0x13B
//  applies the cached vignette/noise textures, 0x161/0x489 restore
//  the full effect. Null guards are port-side (native dereferences
//  directly).
class GFX_controller : public Scriptbaked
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

	//  Purpose: poll one script-entity property word (@0x86A6A0,
	//  GetScriptEntityPropertyValue); out zeroed first.
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: element word of the list(entity) at index, as native
	//  reads it inline: buffer = *(*(listWord+4)+4), element =
	//  *(buffer + (scale*index)*4) with scale from
	//  GlobalScriptsArray[65] (@0xA3B8A8) +0x24. Null chain links
	//  return 0 (port guard; native dereferences).
	static uint32_t ListElem65(const uint32_t listWord, const int32_t index)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const int32_t scale = listType ? *(const int32_t*)((const char*)listType + 0x24) : 1;
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
	}

	//  Purpose: GFXEffect float-field setters @0x659E20/+0x64,
	//  @0x686DB0/+0x60, @0x659E40/+0x68, @0x659E60/+0x6C,
	//  @0x659EB0/+0x80, @0x659ED0/+0x84, @0x659EF0/+0x90 (objdump):
	//  each or's 8 into the byte at [this+0x14] and stores the float
	//  (default_GFX GfxSetFloatField precedent; GFXEffect.h is not
	//  included in this TU). The target node is the GFXEffect this.
	static void GfxSetFloatField(Node* target, const int byteOffset, const float value)
	{
		if (!target)
			return;
		((uint8_t*)target)[0x14] |= 8;
		*(float*)((char*)target + byteOffset) = value;
	}

	//  Purpose: GFXEffect field setter @0x8E2BA0 (objdump): stores
	//  the float at [this+0x5C] with no dirty-bit update.
	static void GfxSetField5C(Node* target, const float value)
	{
		if (!target)
			return;
		*(float*)((char*)target + 0x5C) = value;
	}

	//  Purpose: GFXEffect vignette colour setter @0x659E80
	//  (objdump): or's 8 into [this+0x14] and copies the 4-float
	//  colour to [this+0x70] (default_GFX precedent).
	static void GfxSetVignetteColor(Node* target, const float color[4])
	{
		if (!target)
			return;
		((uint8_t*)target)[0x14] |= 8;
		float* const dst = (float*)((char*)target + 0x70);
		dst[0] = color[0];
		dst[1] = color[1];
		dst[2] = color[2];
		dst[3] = color[3];
	}

	//  Purpose: read a GFXEffect float field on the node object.
	static float GfxField(Node* target, const int byteOffset)
	{
		return target ? *(const float*)((const char*)target + byteOffset) : 0.0f;
	}

	//  GFXEffect texture setters (asm shims to the repo GFXEffect
	//  methods, mangled names from GFXEffect.cpp.o; GFXEffect.h is
	//  not included in this TU; default_GFX precedent). Called on
	//  the target node cast to this class.
	void SetVignetteTexture_8E3070(const char* texturepath)
		asm("_ZN9GFXEffect18SetVignetteTextureEPKc");
	void SetNoiseTexture_8E3140(const char* texturepath)
		asm("_ZN9GFXEffect15SetNoiseTextureEPKc");

	//  Purpose: clamp a float to [0, hi] exactly as the native
	//  channel states do (above hi -> hi, below 0 -> 0).
	static float ClampRange(float value, const float hi)
	{
		if (value > hi)
			return hi;
		if (value < 0.0f)
			return 0.0f;
		return value;
	}

	//  Purpose: frame-wait tail (native @0x687C35/@0x687C49 blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when scene-time
	//  synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: park handler @0x686DD0 (field_60; thread handler for
	//  methods 0x13A/0x13B/0x13D/0x161): state 0 falls into the park
	//  epilogue, states 1/2 gate PopFromStackAndSetCurrent(2) when a
	//  saved callstack ref exists (-1 releases, 1 returns), any other
	//  state releases. Epilogue: state = 1, Sleeping set /
	//  SleepRealTime cleared, scene time read (the native bit-25
	//  test is dead after the flag update), sleep until -1.
	static void Handler_686DD0(ScriptThread* thread)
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

	//  Purpose: interpolation thread handler @0x6870F0 (thread handler
	//  for methods 0x36F/0x3D5/0x3D6/0x3DB/0x3DD/0x3DE/0x3DF/0x489/
	//  0x48A/0x48B/0x50E/0x50F/0x510/0x511/0x512/0x513/0x514; jump
	//  table @0x687C74, states 0..5): state 0 adjusts by 4 locals,
	//  sets script priority 3 on the node (@0x4A0C40) and enters the
	//  common body; states 2/3 gate pop(3), states 4/5 gate pop(5),
	//  state 1 gates pop(1) into the sleep tail. The common body
	//  clears local 1 (the "active" flag), then runs eight timed
	//  channels in native order -- saturation (+0x64, clamp 2),
	//  field +0x60 (clamp 2), field +0x5C (clamp 1), light bleeding
	//  (+0x68, clamp 1), vignette intensity (+0x6C, clamp 1),
	//  vignette shape (+0x80, clamp 1), vignette size (+0x84,
	//  clamp 1). Each channel: a forward timer interpolates the
	//  GFXEffect field toward its target by (target-current)/timer
	//  per Scene::TimePassed (@A3DCC4) tick; a delay timer counts
	//  down (journalled twice, zeroed when it expires still
	//  positive); a reverse timer interpolates toward the stored
	//  start value or snaps it. When no channel is active and
	//  params+0xE0 is set, journal 0x32, clear it and fire script
	//  0x489 on the node, then park sleeping forever (state 2,
	//  SetSleepTime(-1)); an active channel parks one frame
	//  (state 4). Release drops four stack words then pops.
	static void Handler_6870F0(ScriptThread* thread)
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
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		auto release = [&]()
		{
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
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
		auto sleepTail = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
		};
		auto setField = [&](int fieldOff, float value, bool dirty)
		{
			if (dirty)
				((uint8_t*)node)[0x14] |= 8;
			*(float*)((char*)node + fieldOff) = value;
		};
		//  One forward interpolation step: local2 = target-current,
		//  local3 = local2/timer*dt, field += local3 (clamped),
		//  journal, timer -= dt. The caller jumps to the next group.
		auto interp = [&](int timerOff, int targetOff, int fieldOff, bool dirty, float hi, int journalId)
		{
			local(1) = 1;
			const float current = GfxField(node, fieldOff);
			localF(2) = PF(targetOff) - current;
			localF(3) = localF(2) / PF(timerOff) * Scene::TimePassed;
			float value = current + localF(3);
			if (value > hi)
				value = hi;
			else if (value < 0.0f)
				value = 0.0f;
			setField(fieldOff, value, dirty);
			node->_86B4B0(journalId);
			PF(timerOff) = PF(timerOff) - Scene::TimePassed;
		};
		//  Delay countdown: journal, tick down; when the result is
		//  still positive, journal again and zero it (native shape).
		auto delayStep = [&](int delayOff, int journalId)
		{
			node->_86B4B0(journalId);
			local(1) = 1;
			PF(delayOff) = PF(delayOff) - Scene::TimePassed;
			if (PF(delayOff) > 0.0f)
			{
				node->_86B4B0(journalId);
				PF(delayOff) = 0.0f;
			}
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			if (node)
				node->SetScriptPriority(3);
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
			sleepTail();
			return;

		case 2:
		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 4:
		case 5:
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
			break;

		default:
			release();
			return;
		}

		local(1) = 0;

		//  Saturation channel (field +0x64, clamp 2).
		if (PF(0x50) >= 0.0f)
		{
			if (PF(0x44) > 0.0f)
			{
				interp(0x44, 0x4C, 0x64, true, 2.0f, 0xB);
				goto group_field60;
			}
			node->_86B4B0(0xB);
			PF(0x44) = 0.0f;
			if (PF(0x50) > 0.0f)
			{
				delayStep(0x50, 0xE);
				goto group_field60;
			}
			if (PF(0x48) > 0.0f)
			{
				interp(0x48, 0x40, 0x64, true, 2.0f, 0xC);
				goto group_field60;
			}
			node->_86B4B0(0xC);
			PF(0x48) = 0.0f;
		}

	group_field60:
		//  Field +0x60 channel (clamp 2).
		if (PF(0x5C) > 0.0f)
		{
			interp(0x5C, 0x64, 0x60, true, 2.0f, 0x11);
			goto group_field5c;
		}
		node->_86B4B0(0x11);
		PF(0x5C) = 0.0f;
		if (PF(0x68) > 0.0f)
		{
			delayStep(0x68, 0x14);
			goto group_field5c;
		}
		if (PF(0x60) > 0.0f)
		{
			interp(0x60, 0x58, 0x60, true, 2.0f, 0x12);
			goto group_field5c;
		}
		node->_86B4B0(0x12);
		setField(0x60, PF(0x58), true);
		PF(0x60) = 0.0f;

	group_field5c:
		//  Field +0x5C channel (clamp 1, no dirty bit).
		if (PF(0x70) > 0.0f)
		{
			interp(0x70, 0x78, 0x5C, false, 1.0f, 0x16);
			goto group_light;
		}
		node->_86B4B0(0x16);
		PF(0x70) = 0.0f;
		if (PF(0x7C) > 0.0f)
		{
			delayStep(0x7C, 0x19);
			goto group_light;
		}
		if (PF(0x74) > 0.0f)
		{
			interp(0x74, 0x6C, 0x5C, false, 1.0f, 0x17);
			goto group_light;
		}
		node->_86B4B0(0x17);
		setField(0x5C, PF(0x6C), false);
		PF(0x74) = 0.0f;

	group_light:
		//  Light-bleeding channel (field +0x68, clamp 1).
		if (PF(0x80) > 0.0f)
		{
			interp(0x80, 0x88, 0x68, true, 1.0f, 0x1A);
			goto group_vigint;
		}
		if (PF(0x8C) > 0.0f)
		{
			node->_86B4B0(0x1D);
			local(1) = 1;
			PF(0x8C) = PF(0x8C) - Scene::TimePassed;
			goto group_vigint;
		}
		if (PF(0x84) > 0.0f)
			interp(0x84, 0x90, 0x68, true, 1.0f, 0x1B);

	group_vigint:
		//  Vignette-intensity channel (field +0x6C, clamp 1).
		if (PF(0x98) > 0.0f)
		{
			interp(0x98, 0xA0, 0x6C, true, 1.0f, 0x20);
			goto group_shape;
		}
		if (PF(0xA4) > 0.0f)
		{
			node->_86B4B0(0x23);
			local(1) = 1;
			PF(0xA4) = PF(0xA4) - Scene::TimePassed;
			goto group_shape;
		}
		if (PF(0x9C) > 0.0f)
			interp(0x9C, 0xA8, 0x6C, true, 1.0f, 0x21);

	group_shape:
		//  Vignette-shape channel (field +0x80, clamp 1).
		if (PF(0xC0) > 0.0f)
		{
			interp(0xC0, 0xC8, 0x80, true, 1.0f, 0x2A);
			goto group_size;
		}
		if (PF(0xCC) > 0.0f)
		{
			node->_86B4B0(0x2D);
			local(1) = 1;
			PF(0xCC) = PF(0xCC) - Scene::TimePassed;
			goto group_size;
		}
		if (PF(0xC4) > 0.0f)
			interp(0xC4, 0xD0, 0x80, true, 1.0f, 0x2B);

	group_size:
		//  Vignette-size channel (field +0x84, clamp 1).
		if (PF(0xAC) > 0.0f)
		{
			interp(0xAC, 0xB4, 0x84, true, 1.0f, 0x25);
			goto end_channels;
		}
		if (PF(0xB8) > 0.0f)
		{
			node->_86B4B0(0x28);
			local(1) = 1;
			PF(0xB8) = PF(0xB8) - Scene::TimePassed;
			goto end_channels;
		}
		if (PF(0xB0) > 0.0f)
			interp(0xB0, 0xBC, 0x84, true, 1.0f, 0x26);

	end_channels:
		if (local(1) != 0)
		{
			thread->GetCurrentStackElement()->m_Current = 4;
			FrameWaitTail(thread);
			return;
		}

		if (PF(0xE0) != 0.0f)
		{
			node->_86B4B0(0x32);
			params[0xE0 / sizeof(uint32_t)] = 0;
			node->TriggerGlobalScript(0x489, nullptr);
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
		}

		sleepTail();
	}

	//  Purpose: paired state for method 0x13A (@0x686E40, objdump):
	//  seed params+0x10/+0x14 = 1.0f and params+0x18 = 0 (journals
	//  0/1/2), resolve "Vignette_Noise" under the Cache params+0x34C
	//  node, then "DamageVignette" under it (journal 0x2F) into
	//  params+0xD4; bail to the Decrease tail on a saved callstack
	//  ref after each FindNode stage. Then resolve "Red" (journal
	//  0x30) into params+0xD8 and "DefaultNoise" (journal 0x31) into
	//  params+0xDC. Decrease tail.
	static void State_686E40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		node->_86B4B0(0);
		PF(0x10) = 1.0f;
		node->_86B4B0(1);
		PF(0x14) = 1.0f;
		node->_86B4B0(2);
		PF(0x18) = 0.0f;

		Node* const vigNoise = ParamNode(CacheScriptNode, 0x34C);
		int findArgs[2] = {0, (int)(uintptr_t)"Vignette_Noise"};
		if (vigNoise)
			vigNoise->FindNode_Impl(findArgs);
		Node* found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"DamageVignette";
		if (found)
			found->FindNode_Impl(findArgs);
		node->_86B4B0(0x2F);
		params[0xD4 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const vigNoise2 = ParamNode(CacheScriptNode, 0x34C);
		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Vignette_Noise";
		if (vigNoise2)
			vigNoise2->FindNode_Impl(findArgs);
		found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Red";
		if (found)
			found->FindNode_Impl(findArgs);
		node->_86B4B0(0x30);
		params[0xD8 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const vigNoise3 = ParamNode(CacheScriptNode, 0x34C);
		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Vignette_Noise";
		if (vigNoise3)
			vigNoise3->FindNode_Impl(findArgs);
		found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"DefaultNoise";
		if (found)
			found->FindNode_Impl(findArgs);
		node->_86B4B0(0x31);
		params[0xDC / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x686F90, objdump):
	//  fire script 0x489 on the current node with a null argument
	//  (@0x86A340); Decrease tail.
	static void State_686F90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x489, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x686FB0, objdump):
	//  apply the vignette/noise textures. When params+0x34 is set,
	//  journal 0x141 on the Cache node and take the Cache
	//  params+0x584 list element at that index, poll its property
	//  0x46 (@0x86A6A0), store it back (@0x86BB80) and set it as the
	//  vignette texture (@0x8E3070); otherwise do the same from the
	//  params+0xD4 node. Symmetric for the noise texture from the
	//  Cache params+0x588 list at params+0x3C (journal 0x142), or ""
	//  (@0x9B3356) when unset. Decrease tail.
	static void State_686FB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (params[0x34 / sizeof(uint32_t)] != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x141);
			Node* const elem = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x584), (int32_t)params[0x34 / sizeof(uint32_t)]);
			uint32_t nameWord = 0;
			PollWord_86A6A0(elem, 0x46, nameWord);
			Node* const elem2 = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x584), (int32_t)params[0x34 / sizeof(uint32_t)]);
			if (elem2)
				elem2->_86BB80(0x46, &nameWord);
			((GFX_controller*)(void*)node)->SetVignetteTexture_8E3070(
				(const char*)(uintptr_t)nameWord);
		}
		else
		{
			Node* const dmg = ParamNode(node, 0xD4);
			uint32_t nameWord = 0;
			PollWord_86A6A0(dmg, 0x46, nameWord);
			if (dmg)
				dmg->_86BB80(0x46, &nameWord);
			((GFX_controller*)(void*)node)->SetVignetteTexture_8E3070(
				(const char*)(uintptr_t)nameWord);
		}

		if (params[0x3C / sizeof(uint32_t)] != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x142);
			Node* const elem = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x588), (int32_t)params[0x3C / sizeof(uint32_t)]);
			uint32_t nameWord = 0;
			PollWord_86A6A0(elem, 0x46, nameWord);
			Node* const elem2 = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x588), (int32_t)params[0x3C / sizeof(uint32_t)]);
			if (elem2)
				elem2->_86BB80(0x46, &nameWord);
			((GFX_controller*)(void*)node)->SetNoiseTexture_8E3140(
				(const char*)(uintptr_t)nameWord);
		}
		else
		{
			((GFX_controller*)(void*)node)->SetNoiseTexture_8E3140("");
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x50E (@0x687C90, objdump):
	//  load the saturation channel: local 0 = args[2], journal 0xB,
	//  params+0x44 = args[0], journal 0xC, params+0x48 = args[1],
	//  clamp local 0 to [0,2], journal 0xD, params+0x4C = local 0,
	//  journal 0xA, params+0x40 = local 0, journal 0xE,
	//  params+0x50 = -1.0f. Decrease tail.
	static void State_687C90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		thread->CurrentLocalSlot(0) = (int)argWords[2];
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);
		node->_86B4B0(0xB);
		params[0x44 / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0xC);
		params[0x48 / sizeof(uint32_t)] = argWords[1];
		local0 = ClampRange(local0, 2.0f);
		node->_86B4B0(0xD);
		PF(0x4C) = local0;
		node->_86B4B0(0xA);
		PF(0x40) = local0;
		node->_86B4B0(0xE);
		PF(0x50) = -1.0f;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x50F (@0x687D50, objdump):
	//  short saturation preset: local 0 = args[1] (slot at
	//  CurrentLocalOffset), journal 0xB, params+0x44 = args[0].
	//  Decrease tail.
	static void State_687D50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		thread->CurrentLocalSlot(0) = (int)argWords[1];
		node->_86B4B0(0xB);
		node->m_Parameters[0x44 / sizeof(uint32_t)] = argWords[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x510 (@0x687DA0, objdump):
	//  load the saturation reverse channel: local 0 = args[0],
	//  journal 0xB, params+0x44 = 0, journal 0xC, params+0x48 = 0,
	//  clamp local 0 to [0,2], journal 0xD, params+0x4C = local 0,
	//  journal 0xA, params+0x40 = local 0, journal 0xE,
	//  params+0x50 = -1.0f. Decrease tail.
	static void State_687DA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		thread->CurrentLocalSlot(0) = (int)argWords[0];
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);
		node->_86B4B0(0xB);
		PF(0x44) = 0.0f;
		node->_86B4B0(0xC);
		PF(0x48) = 0.0f;
		local0 = ClampRange(local0, 2.0f);
		node->_86B4B0(0xD);
		PF(0x4C) = local0;
		node->_86B4B0(0xA);
		PF(0x40) = local0;
		node->_86B4B0(0xE);
		PF(0x50) = -1.0f;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3D6 (@0x687E60, objdump):
	//  load the field-+0x60 channel: local 0 = args[2], journal
	//  0x11, params+0x5C = args[0], journal 0x12, params+0x60 =
	//  args[1], clamp local 0 to [0,2], journal 0x13, params+0x64 =
	//  local 0, journal 0x10, params+0x58 = local 0, journal 0x14,
	//  params+0x68 = -1.0f. Decrease tail.
	static void State_687E60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		thread->CurrentLocalSlot(0) = (int)argWords[2];
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);
		node->_86B4B0(0x11);
		params[0x5C / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x12);
		params[0x60 / sizeof(uint32_t)] = argWords[1];
		local0 = ClampRange(local0, 2.0f);
		node->_86B4B0(0x13);
		PF(0x64) = local0;
		node->_86B4B0(0x10);
		PF(0x58) = local0;
		node->_86B4B0(0x14);
		PF(0x68) = -1.0f;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x511 (@0x687F20, objdump):
	//  short field-+0x60 preset: local 0 = args[1], journal 0x11,
	//  params+0x5C = args[0]. Decrease tail.
	static void State_687F20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		thread->CurrentLocalSlot(0) = (int)argWords[1];
		node->_86B4B0(0x11);
		node->m_Parameters[0x5C / sizeof(uint32_t)] = argWords[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3D5 (@0x687F70, objdump):
	//  load the field-+0x60 reverse channel: local 0 = args[0],
	//  journal 0x10, params+0x58 = local 0, journal 0x11,
	//  params+0x5C = 0, journal 0x12, params+0x60 = 0, clamp local 0
	//  to [0,2], journal 0x13, params+0x64 = local 0, journal 0x14,
	//  params+0x68 = -1.0f. Decrease tail.
	static void State_687F70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		thread->CurrentLocalSlot(0) = (int)argWords[0];
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);
		node->_86B4B0(0x10);
		PF(0x58) = local0;
		node->_86B4B0(0x11);
		PF(0x5C) = 0.0f;
		node->_86B4B0(0x12);
		PF(0x60) = 0.0f;
		local0 = ClampRange(local0, 2.0f);
		node->_86B4B0(0x13);
		PF(0x64) = local0;
		node->_86B4B0(0x14);
		PF(0x68) = -1.0f;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x36F (@0x688030, objdump):
	//  load the field-+0x5C channel: local 0 = args[2]; when
	//  args[3] == -1.0f take params+0x6C = local 0 (journal 0x15),
	//  otherwise params+0x6C = the node's current +0x5C field
	//  (the native ucomiss/lahf sentinel test). Journal 0x16,
	//  params+0x70 = args[0]; journal 0x17, params+0x74 = args[1];
	//  clamp local 0 to [0,2]; journal 0x18, params+0x78 = local 0;
	//  journal 0x19, params+0x7C = args[3]. Decrease tail.
	static void State_688030(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		thread->CurrentLocalSlot(0) = (int)argWords[2];
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);
		const float arg3 = *(const float*)&argWords[3];
		node->_86B4B0(0x15);
		if (arg3 == -1.0f)
			PF(0x6C) = local0;
		else
			PF(0x6C) = GfxField(node, 0x5C);
		node->_86B4B0(0x16);
		params[0x70 / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x17);
		params[0x74 / sizeof(uint32_t)] = argWords[1];
		local0 = ClampRange(local0, 2.0f);
		node->_86B4B0(0x18);
		PF(0x78) = local0;
		node->_86B4B0(0x19);
		params[0x7C / sizeof(uint32_t)] = argWords[3];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x512 (@0x688110, objdump):
	//  load the field-+0x5C reverse channel: journal 0x15,
	//  params+0x6C = args[0]; journal 0x16, params+0x70 = 0;
	//  journal 0x17, params+0x74 = 0; when args[0] > 2 journal 0x18
	//  and params+0x78 = 2, then (native shape, applied
	//  unconditionally after) when args[0] > 0 journal 0x18 and
	//  params+0x78 = 0; journal 0x19, params+0x7C = -1.0f.
	//  Decrease tail.
	static void State_688110(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		node->_86B4B0(0x15);
		params[0x6C / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x16);
		PF(0x70) = 0.0f;
		node->_86B4B0(0x17);
		PF(0x74) = 0.0f;
		const float arg0 = *(const float*)argWords;
		if (arg0 > 2.0f)
		{
			node->_86B4B0(0x18);
			PF(0x78) = 2.0f;
		}
		if (arg0 > 0.0f)
		{
			node->_86B4B0(0x18);
			PF(0x78) = 0.0f;
		}
		node->_86B4B0(0x19);
		PF(0x7C) = -1.0f;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x513 (@0x6881D0, objdump):
	//  load the light-bleeding words: journal 0x1A, params+0x80 =
	//  args[0]; journal 0x1B, params+0x84 = args[1]; journal 0x1C,
	//  params+0x88 = args[2]; journal 0x1D, params+0x8C = args[3];
	//  journal 0x1E, params+0x90 = params+0x18. Decrease tail.
	static void State_6881D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;

		node->_86B4B0(0x1A);
		params[0x80 / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x1B);
		params[0x84 / sizeof(uint32_t)] = argWords[1];
		node->_86B4B0(0x1C);
		params[0x88 / sizeof(uint32_t)] = argWords[2];
		node->_86B4B0(0x1D);
		params[0x8C / sizeof(uint32_t)] = argWords[3];
		node->_86B4B0(0x1E);
		params[0x90 / sizeof(uint32_t)] = params[0x18 / sizeof(uint32_t)];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3DD (@0x688260, objdump):
	//  when params+0x94 is clear, apply the vignette colour
	//  {args[0], args[1], args[2], 0} to the node immediately
	//  (@0x659E80, field +0x70). Decrease tail either way.
	static void State_688260(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    node->m_Parameters[0x94 / sizeof(uint32_t)] == 0)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			float color[4] = {
				*(const float*)&argWords[0],
				*(const float*)&argWords[1],
				*(const float*)&argWords[2],
				0.0f};
			GfxSetVignetteColor(node, color);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3DE (@0x6882D0, objdump):
	//  when params+0x94 is clear, load the vignette-shape channel:
	//  journal 0x2A, params+0xC0 = args[0]; journal 0x2B,
	//  params+0xC4 = args[1]; clamp args[2] to [0.1, 10], journal
	//  0x2C, params+0xC8 = clamped; journal 0x2D, params+0xCC =
	//  args[3]; journal 0x2E, params+0xD0 = params+0x1C. Decrease
	//  tail either way.
	static void State_6882D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args ||
		    node->m_Parameters[0x94 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		node->_86B4B0(0x2A);
		params[0xC0 / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x2B);
		params[0xC4 / sizeof(uint32_t)] = argWords[1];
		float clamped = *(const float*)&argWords[2];
		if (clamped < 0.1f)
			clamped = 0.1f;
		else if (clamped > 10.0f)
			clamped = 10.0f;
		node->_86B4B0(0x2C);
		PF(0xC8) = clamped;
		node->_86B4B0(0x2D);
		params[0xCC / sizeof(uint32_t)] = argWords[3];
		node->_86B4B0(0x2E);
		params[0xD0 / sizeof(uint32_t)] = params[0x1C / sizeof(uint32_t)];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x48A (@0x6883B0, objdump):
	//  when params+0x94 is clear, set the vignette shape field
	//  (+0x80) to args[0] clamped to [0.1, 10] (@0x659EB0).
	//  Decrease tail either way.
	static void State_6883B0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    node->m_Parameters[0x94 / sizeof(uint32_t)] == 0)
		{
			float value = *(const float*)args;
			if (value < 0.1f)
				value = 0.1f;
			else if (value > 10.0f)
				value = 10.0f;
			GfxSetFloatField(node, 0x80, value);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3DF (@0x688430, objdump):
	//  when params+0x94 is clear, load the vignette-size channel:
	//  journal 0x25, params+0xAC = args[0]; journal 0x26,
	//  params+0xB0 = args[1]; clamp args[2] to [0,1], journal 0x27,
	//  params+0xB4 = clamped; journal 0x28, params+0xB8 = args[3];
	//  journal 0x29, params+0xBC = params+0x30. Decrease tail
	//  either way.
	static void State_688430(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args ||
		    node->m_Parameters[0x94 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		node->_86B4B0(0x25);
		params[0xAC / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x26);
		params[0xB0 / sizeof(uint32_t)] = argWords[1];
		const float clamped = ClampRange(*(const float*)&argWords[2], 1.0f);
		node->_86B4B0(0x27);
		PF(0xB4) = clamped;
		node->_86B4B0(0x28);
		params[0xB8 / sizeof(uint32_t)] = argWords[3];
		node->_86B4B0(0x29);
		params[0xBC / sizeof(uint32_t)] = params[0x30 / sizeof(uint32_t)];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x48B (@0x688510, objdump):
	//  when params+0x94 is clear, set the vignette size field
	//  (+0x84) to args[0] clamped to [0,1] (@0x659ED0). Decrease
	//  tail either way.
	static void State_688510(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    node->m_Parameters[0x94 / sizeof(uint32_t)] == 0)
		{
			const float value = ClampRange(*(const float*)args, 1.0f);
			GfxSetFloatField(node, 0x84, value);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3DB (@0x688580, objdump):
	//  when params+0x94 is clear, load the vignette-intensity
	//  channel: journal 0x20, params+0x98 = args[0]; journal 0x21,
	//  params+0x9C = args[1]; clamp args[2] to [0,1], journal 0x22,
	//  params+0xA0 = clamped; journal 0x23, params+0xA4 = args[3];
	//  journal 0x24, params+0xA8 = params+0x20. Decrease tail
	//  either way.
	static void State_688580(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args ||
		    node->m_Parameters[0x94 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		node->_86B4B0(0x20);
		params[0x98 / sizeof(uint32_t)] = argWords[0];
		node->_86B4B0(0x21);
		params[0x9C / sizeof(uint32_t)] = argWords[1];
		const float clamped = ClampRange(*(const float*)&argWords[2], 1.0f);
		node->_86B4B0(0x22);
		PF(0xA0) = clamped;
		node->_86B4B0(0x23);
		params[0xA4 / sizeof(uint32_t)] = argWords[3];
		node->_86B4B0(0x24);
		params[0xA8 / sizeof(uint32_t)] = params[0x20 / sizeof(uint32_t)];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x514 (@0x688660, objdump):
	//  when params+0x94 is clear, journal 0x22 and store args[0]
	//  clamped to [0,1] into params+0xA0. Decrease tail either way.
	static void State_688660(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    node->m_Parameters[0x94 / sizeof(uint32_t)] == 0)
		{
			const float clamped = ClampRange(*(const float*)args, 1.0f);
			node->_86B4B0(0x22);
			*(float*)&node->m_Parameters[0xA0 / sizeof(uint32_t)] = clamped;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x489 (@0x6886D0, objdump):
	//  apply every parameter to the effect fields in native order
	//  -- size (+0x84) params+0x30, shape (+0x80) params+0x1C,
	//  colour {params+0x24..0x2C, 0} (+0x70), intensity (+0x6C)
	//  params+0x20, field +0x60 params+0x10, saturation (+0x64)
	//  params+0x14, light bleeding (+0x68) params+0x18, noise
	//  intensity (+0x90) params+0x38, field +0x5C = 0.15f. Then
	//  journal 0xA and copy the saturation field back to
	//  params+0x40, journal 0x10 and copy field +0x60 to
	//  params+0x58, journal 0x15 and copy field +0x5C to
	//  params+0x6C. When params+0x34 is set, apply the Cache
	//  params+0x584 list texture at that index (journal 0x141,
	//  property 0x46 poll/store); when params+0x3C is set, the
	//  Cache params+0x588 noise texture (journal 0x142), else "".
	//  Decrease tail.
	static void State_6886D0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		GfxSetFloatField(node, 0x84, PF(0x30));
		GfxSetFloatField(node, 0x80, PF(0x1C));
		{
			float color[4] = {PF(0x24), PF(0x28), PF(0x2C), 0.0f};
			GfxSetVignetteColor(node, color);
		}
		GfxSetFloatField(node, 0x6C, PF(0x20));
		GfxSetFloatField(node, 0x60, PF(0x10));
		GfxSetFloatField(node, 0x64, PF(0x14));
		GfxSetFloatField(node, 0x68, PF(0x18));
		GfxSetFloatField(node, 0x90, PF(0x38));
		GfxSetField5C(node, 0.15f);

		node->_86B4B0(0xA);
		PF(0x40) = GfxField(node, 0x64);
		node->_86B4B0(0x10);
		PF(0x58) = GfxField(node, 0x60);
		node->_86B4B0(0x15);
		PF(0x6C) = GfxField(node, 0x5C);

		if (params[0x34 / sizeof(uint32_t)] != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x141);
			Node* const elem = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x584), (int32_t)params[0x34 / sizeof(uint32_t)]);
			uint32_t nameWord = 0;
			PollWord_86A6A0(elem, 0x46, nameWord);
			Node* const elem2 = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x584), (int32_t)params[0x34 / sizeof(uint32_t)]);
			if (elem2)
				elem2->_86BB80(0x46, &nameWord);
			((GFX_controller*)(void*)node)->SetVignetteTexture_8E3070(
				(const char*)(uintptr_t)nameWord);
		}

		if (params[0x3C / sizeof(uint32_t)] != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x142);
			Node* const elem = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x588), (int32_t)params[0x3C / sizeof(uint32_t)]);
			uint32_t nameWord = 0;
			PollWord_86A6A0(elem, 0x46, nameWord);
			Node* const elem2 = (Node*)(uintptr_t)ListElem65(
				ParamWord(CacheScriptNode, 0x588), (int32_t)params[0x3C / sizeof(uint32_t)]);
			if (elem2)
				elem2->_86BB80(0x46, &nameWord);
			((GFX_controller*)(void*)node)->SetNoiseTexture_8E3140(
				(const char*)(uintptr_t)nameWord);
		}
		else
		{
			((GFX_controller*)(void*)node)->SetNoiseTexture_8E3140("");
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6888F0, objdump):
	//  set field +0x5C = 0.15f (@0x8E2BA0), field +0x60 =
	//  params+0x10 (@0x686DB0), journal 0x10, params+0x58 =
	//  params+0x10, saturation = params+0x14 (@0x659E20), light
	//  bleeding = params+0x18 (@0x659E40); then install the
	//  Handler_686DD0 -> Handler_6870F0 pair in phase 0 against
	//  GlobalScriptsArray[34] (@0xA3B82C) via @0x48CE10. Decrease
	//  tail.
	static void State_6888F0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		GfxSetField5C(node, 0.15f);
		GfxSetFloatField(node, 0x60, PF(0x10));
		node->_86B4B0(0x10);
		PF(0x58) = PF(0x10);
		GfxSetFloatField(node, 0x64, PF(0x14));
		GfxSetFloatField(node, 0x68, PF(0x18));

		thread->StoreMethodInformation(&Handler_686DD0, 0, &Handler_6870F0,
		                               node, (Scriptbaked*)GlobalScriptsArray[34]);

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("GFX_controller", "GFXEffect", false, true);
		inst->AddMember(0x11c8, (char*)"1.000000", 0);
		inst->AddMember(0x11c9, (char*)"1.000000", 0);
		inst->AddMember(0x11ca, (char*)"0.000000", 0);
		inst->AddMember(0x11cb, nullptr, 0);
		inst->AddMember(0x11cc, nullptr, 0);
		inst->AddMember(0x11cd, nullptr, 0);
		inst->AddMember(0x11ce, nullptr, 0);
		inst->AddMember(0x11cf, nullptr, 0);
		inst->AddMember(0x11d0, nullptr, 0);
		inst->AddMember(0x11d1, nullptr, 0);
		inst->AddMember(0x11d2, (char*)"1.000000", 0);
		inst->AddMember(0x11d3, (char*)"0.000000", 0);
		inst->AddMember(0x11d4, (char*)"0.000000", 0);
		inst->AddMember(0x11d5, (char*)"0.000000", 0);
		inst->AddMember(0x11d6, (char*)"-1.000000", 0);
		inst->AddMember(0x11d7, nullptr, 0);
		inst->AddMember(0x11d8, (char*)"1.000000", 0);
		inst->AddMember(0x11d9, (char*)"0.000000", 0);
		inst->AddMember(0x11da, (char*)"0.000000", 0);
		inst->AddMember(0x11db, (char*)"0.000000", 0);
		inst->AddMember(0x11dc, (char*)"-1.000000", 0);
		inst->AddMember(0x11dd, (char*)"0.150000", 0);
		inst->AddMember(0x11de, (char*)"0.000000", 0);
		inst->AddMember(0x11df, (char*)"0.000000", 0);
		inst->AddMember(0x11e0, (char*)"0.150000", 0);
		inst->AddMember(0x11e1, (char*)"-1.000000", 0);
		inst->AddMember(0x11e2, nullptr, 0);
		inst->AddMember(0x11e3, nullptr, 0);
		inst->AddMember(0x11e4, nullptr, 0);
		inst->AddMember(0x11e5, nullptr, 0);
		inst->AddMember(0x11e6, nullptr, 0);
		inst->AddMember(0xcbb, (char*)"false", 0);
		inst->AddMember(0xeee, nullptr, 0);
		inst->AddMember(0xeef, nullptr, 0);
		inst->AddMember(0x11e7, nullptr, 0);
		inst->AddMember(0x11e8, nullptr, 0);
		inst->AddMember(0x11e9, nullptr, 0);
		inst->AddMember(0xef0, nullptr, 0);
		inst->AddMember(0xef1, nullptr, 0);
		inst->AddMember(0x11ea, nullptr, 0);
		inst->AddMember(0x11eb, nullptr, 0);
		inst->AddMember(0x11ec, nullptr, 0);
		inst->AddMember(0xef2, nullptr, 0);
		inst->AddMember(0xef3, nullptr, 0);
		inst->AddMember(0x11ed, nullptr, 0);
		inst->AddMember(0x11ee, nullptr, 0);
		inst->AddMember(0x11ef, nullptr, 0);
		inst->AddMember(0xcbd, nullptr, 0);
		inst->AddMember(0xef4, nullptr, 0);
		inst->AddMember(0xcbe, nullptr, 0);
		inst->AddMember(0xef5, nullptr, 0);
		inst->SetField60(&Handler_686DD0);
		inst->AddMethod(0x13a, &Handler_686DD0, &State_686E40);
		inst->AddMethod(0x13b, &Handler_686DD0, &State_686FB0);
		inst->AddMethod(0x13d, &Handler_686DD0, &State_686F90);
		inst->AddMethod(0x161, &Handler_686DD0, &State_6888F0);
		inst->AddMethod(0x36f, &Handler_6870F0, &State_688030);
		inst->AddMethod(0x3d5, &Handler_6870F0, &State_687F70);
		inst->AddMethod(0x3d6, &Handler_6870F0, &State_687E60);
		inst->AddMethod(0x3db, &Handler_6870F0, &State_688580);
		inst->AddMethod(0x3dd, &Handler_6870F0, &State_688260);
		inst->AddMethod(0x3de, &Handler_6870F0, &State_6882D0);
		inst->AddMethod(0x3df, &Handler_6870F0, &State_688430);
		inst->AddMethod(0x489, &Handler_6870F0, &State_6886D0);
		inst->AddMethod(0x48a, &Handler_6870F0, &State_6883B0);
		inst->AddMethod(0x48b, &Handler_6870F0, &State_688510);
		inst->AddMethod(0x50e, &Handler_6870F0, &State_687C90);
		inst->AddMethod(0x50f, &Handler_6870F0, &State_687D50);
		inst->AddMethod(0x510, &Handler_6870F0, &State_687DA0);
		inst->AddMethod(0x511, &Handler_6870F0, &State_687F20);
		inst->AddMethod(0x512, &Handler_6870F0, &State_688110);
		inst->AddMethod(0x513, &Handler_6870F0, &State_6881D0);
		inst->AddMethod(0x514, &Handler_6870F0, &State_688660);
		inst->AddLocal(&Handler_686DD0, nullptr);
		inst->AddLocal(&Handler_6870F0, tNUMBER);
		inst->AddLocal(&Handler_6870F0, tTRUTH);
		inst->AddLocal(&Handler_6870F0, tNUMBER);
		inst->AddLocal(&Handler_6870F0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

GFX_controller::Create();
