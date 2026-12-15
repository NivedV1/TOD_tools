//  Destroyable_Object_Move_Ctrl -- native ctor @0x6757F0 (field_60
//  handler @0x6722F0, parent "RigidBody"). Members 19, methods 7
//  (0xC0, 0xC1, 0x11E, 0x13A, 0x528 x2, 0x529), locals 35, distinct
//  bodies 14 (+ unregistered helper @0x6720F0).
//
//  Purpose of the class: physics mover for destructible rigid-body
//  props. Handler_6722F0 parks the thread with a 5-word frame;
//  Handler_672760 is the second park variant (seeds property 0x6ED);
//  Local_672A70 is the main 34-word simulation frame (velocity /
//  position / orientation integration, contact bounces, health
//  0x618/0x619 driven installs of Local_671EC0); State_6757F0 is the
//  per-frame health/random-impulse update. Global slot 78
//  (@0xA3B8DC) is the baked script the method pairs install against.
//  Globals: Cache @0xA3B58C, Common @0xA3B590, Current @0xA3B75C.
//  Null guards are port-side (native dereferences directly).
class Destroyable_Object_Move_Ctrl : public Scriptbaked
{
public:
	//  Purpose: Destroyable_Object_Move_Ctrl accessor shims whose headers are not visible in
	//  the script TU (or whose Model methods are private): asm-label
	//  shims to the repo implementations (mangled names verified with
	//  nm on the engine objects; goodie_placeholder precedent), called
	//  with the node as this.
	static void RigidSetLinearVelocity(Node* target, Vector4f& value)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidSetLinearVelocity(value);
	}
	void RigidSetLinearVelocity(Vector4f& value)
		asm("_ZN9RigidBody17SetLinearVelocityER7Vector4IfE");

	static void RigidSetAngularVelocity(Node* target, const Vector4f& value)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidSetAngularVelocity(value);
	}
	void RigidSetAngularVelocity(const Vector4f& value)
		asm("_ZN9RigidBody18SetAngularVelocityERK7Vector4IfE");

	static void RigidSetCollMass(Node* target, const float value)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidSetCollMass(value);
	}
	void RigidSetCollMass(const float value)
		asm("_ZN9RigidBody11SetCollMassEf");
	static void RigidSetElasticity(Node* target, const float value)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidSetElasticity(value);
	}
	void RigidSetElasticity(const float value)
		asm("_ZN9RigidBody13SetElasticityEf");
	static void RigidSetPositionT(Node* target, const Vector4f& value)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidSetPositionT(value);
	}
	void RigidSetPositionT(const Vector4f& value)
		asm("_ZN9RigidBody12SetPositionTERK7Vector4IfE");
	static void RigidSetOrientationT(Node* target, const Orientation& value)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidSetOrientationT(value);
	}
	void RigidSetOrientationT(const Orientation& value)
		asm("_ZN9RigidBody15SetOrientationTERK10QuaternionIfE");
	static void RigidGetPositionT(Node* target, Vector4f& out)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidGetPositionT(out);
	}
	void RigidGetPositionT(Vector4f& out)
		asm("_ZNK9RigidBody12GetPositionTER7Vector4IfE");
	static void RigidGetOrientationT(Node* target, Orientation& out)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidGetOrientationT(out);
	}
	void RigidGetOrientationT(Orientation& out)
		asm("_ZNK9RigidBody15GetOrientationTER10QuaternionIfE");
	static Vector4f RigidGetLinearVelocity(Node* target)
	{
		return ((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidGetLinearVelocity();
	}
	Vector4f RigidGetLinearVelocity()
		asm("_ZNK9RigidBody17GetLinearVelocityEv");
	static void RigidGetAngularVelocity(Node* target, Vector4f& out)
	{
		((Destroyable_Object_Move_Ctrl*)(void*)target)->RigidGetAngularVelocity(out);
	}
	void RigidGetAngularVelocity(Vector4f& out)
		asm("_ZNK9RigidBody18GetAngularVelocityER7Vector4IfE");

	//  Purpose: read the uint32_t at a node's parameters byteOffset
	//  (0 when node/params are null; native dereferences directly).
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

	//  Purpose: interpret a raw word as a Node* (port guard).
	static Node* WordNode(const uint32_t word)
	{
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out), out zeroed first.
	static void PollWord_869E80(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, (int*)&out);
	}

	//  Purpose: read one script-entity property word via
	//  GetScriptEntityPropertyValue (@0x86A6A0); out zeroed first.
	static void Poll86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: float bits of a value (for int-shaped script buffers).
	static uint32_t FBits(const float value)
	{
		return *(const uint32_t*)&value;
	}

	//  Purpose: one word of the current thread-local frame slot
	//  (native bodies index the flat stack at localOffset + byte/4).
	static uint32_t& FrameWord(ScriptThread* thread, const int byteOffset)
	{
		return (uint32_t&)thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t));
	}

	//  Purpose: float alias of a thread-local frame word.
	static float& FrameFloat(ScriptThread* thread, const int byteOffset)
	{
		return *(float*)&thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t));
	}

	//  Purpose: element word of a list handle at scaled index imm
	//  (type word at +0x24 of `type` times imm, two [+4] indirections;
	//  null chain links return 0, port guard).
	static uint32_t ListElemFromWord(const uint32_t listWord, DataType* type, const uint32_t imm)
	{
		if (!type || listWord < 0x1000000)
			return 0;
		const uint32_t index = ((const uint32_t*)type)[0x24 / sizeof(uint32_t)] * imm;
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)(uintptr_t)(listWord + 4);
		if ((uintptr_t)p1 < 0x1000000)
			return 0;
		const uint32_t* const p2 = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if ((uintptr_t)p2 < 0x1000000)
			return 0;
		return p2[index];
	}

	//  Purpose: pointer to the list element slot at scaled index imm
	//  (native @0x4938F0 shape: [[list+4]+4] + scale*imm words).
	static uint32_t* ListElemPtr(const uint32_t listWord, DataType* type, const uint32_t imm)
	{
		if (!type || listWord < 0x1000000)
			return nullptr;
		const uint32_t index = ((const uint32_t*)type)[0x24 / sizeof(uint32_t)] * imm;
		uint32_t* const p1 = (uint32_t*)(uintptr_t)*(const uint32_t*)(uintptr_t)(listWord + 4);
		if ((uintptr_t)p1 < 0x1000000)
			return nullptr;
		uint32_t* const p2 = (uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if ((uintptr_t)p2 < 0x1000000)
			return nullptr;
		return p2 + index;
	}

	//  Purpose: native @0x48CE10 phase-0 StoreMethodInformation install
	//  of the (threadFn, stateFn) pair against global slot 78.
	static void Install_48CE10(ScriptThread* thread, void (*threadFn)(ScriptThread*),
	                           void (*stateFn)(ScriptThread*), Node* node)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node,
		                               (Scriptbaked*)GlobalScriptsArray[78]);
	}

	//  Purpose: native @0x48CDF0 phase-(-1) StoreMethodInformation
	//  install of the (threadFn, stateFn) pair against global slot 78.
	static void Install_48CDF0(ScriptThread* thread, void (*threadFn)(ScriptThread*),
	                           void (*stateFn)(ScriptThread*), Node* node)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node,
		                               (Scriptbaked*)GlobalScriptsArray[78]);
	}

	//  Purpose: park epilogue shared by Handler_6722F0/Handler_672760:
	//  state=1, Sleeping set / SleepRealTime cleared, scene time read
	//  (native bit-25 test is dead after the flag update), sleep -1.
	static void ParkEpilogue(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->GetSceneTime();
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: frame-wait tail (native [0xA3DCE4]/[0xA3DCE0] selects):
	//  TotalFrames+1 when scene-time synced, else NewFrameNumber+1.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: unregistered helper @0x6720F0 (called by Handler_672260,
	//  State_672800, State_6729D0 with the current node as
	//  CurrentScriptNode): journal 0 on the node, zero params+0x08 vec
	//  and zero the rigid body's linear/angular velocities, then copy
	//  Common params+0x3C vec into params+0x14 (journal 1) and set the
	//  collision mass to 10.0f (@0x4CEF70).
	static void Helper_6720F0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const body = node;

		node->_86B4B0(0);
		params[0x08 / sizeof(uint32_t)] = 0;
		params[0x0C / sizeof(uint32_t)] = 0;
		params[0x10 / sizeof(uint32_t)] = 0;
		Vector4f zero(0.0f, 0.0f, 0.0f, 0.0f);
		RigidSetLinearVelocity(body, zero);
		RigidSetAngularVelocity(body, zero);

		node->_86B4B0(1);
		params[0x14 / sizeof(uint32_t)] = ParamWord(CommonScriptNode, 0x3C);
		params[0x18 / sizeof(uint32_t)] = ParamWord(CommonScriptNode, 0x40);
		params[0x1C / sizeof(uint32_t)] = ParamWord(CommonScriptNode, 0x44);
		RigidSetCollMass(body, 10.0f);
	}

	//  Purpose: thread handler @0x671EC0 (installed by Local_672050 /
	//  Local_672A70 as the completion state of the move frame; objdump
	//  jump table @0x672008): state 0 seeds property 0x6ED=0 on the
	//  element node and fires 0x527 on it; gated pop(1) continues to
	//  fire 0x167 with {0}; gated pop(2) continues to poll property 1
	//  and, unless it is 0x60, send -5 {node script} to the
	//  Cache+0x254 chain node; gated pop(3) (or saved-ref==0) falls
	//  into the sleep block (state=4, SetSleepTime(-1)); states 4/5
	//  gate pop(5): saved-ref==0/-1 releases (PopFromCallstack), 1
	//  returns, 0 falls through to release as native.
	static void Local_671EC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto gate = [&](const int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(words);
		};
		auto release = [&]() { thread->PopFromCallstack(); };

		if (state == 0)
		{
			uint32_t zero = 0;
			if (node)
				node->CallPropertySetter(0x6ED, &zero);
			if (node)
				node->TriggerGlobalScript(0x527, nullptr);
			const int r = gate(1);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		else if (state == 1)
		{
			const int r = gate(1);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		else if (state > 5)
		{
			release();
			return;
		}

		if (state <= 2)
		{
			if (state == 2)
			{
				const int r = gate(2);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			else if (state <= 1)
			{
				uint32_t zero = 0;
				if (node)
					node->TriggerGlobalScript(0x167, &zero);
				const int r = gate(2);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
		}

		if (state <= 3)
		{
			if (node)
			{
				uint32_t polled = 0;
				PollWord_869E80(node, 1, polled);
				if (polled != 0x60)
				{
					Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18);
					uint32_t args[3] = {0, 0, (uint32_t)(uintptr_t)node->m_ScriptEntity};
					SendScript_869E60(chain, -5, args);
				}
			}
			if (state == 3)
			{
				const int r = gate(3);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			else
			{
				const int r = gate(3);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			thread->SetCurrentStackState(4);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		//  States 4/5: gate pop(5) then release (native fallthrough).
		if (state == 4 || state == 5)
		{
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			const int r = gate(5);
			if (r == 1)
				return;
			release();
			return;
		}
		release();
	}

	//  Purpose: thread handler @0x672050 (method 0x529 completion
	//  partner installed by State_6757F0; objdump jump table
	//  @0x6720D8): state 0 sets state=1 and sleeps 0.25s; states 1/2
	//  gate pop(2) (-1 release, 1 returns) then install the
	//  (Local_672050, Local_671EC0) pair phase -1 (@0x48CDF0) on the
	//  element node against global slot 78, then gate pop(3):
	//  saved-ref==0/-1 releases (PopFromCallstack @0x48E470), 1
	//  returns, 0 falls through to release; state 3 enters the
	//  pop(3) gate directly; other states release.
	static void Local_672050(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto release = [&]() { thread->PopFromCallstack(); };
		auto gate3Tail = [&]() {
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			const int r = thread->PopFromStackAndSetCurrent(3);
			if (r == 1)
				return;
			release();
		};

		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(0.25f, false);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			Install_48CDF0(thread, &Local_672050, &Local_671EC0, node);
			gate3Tail();
			return;
		}
		if (state == 3)
		{
			gate3Tail();
			return;
		}
		release();
	}

	//  Purpose: thread handler @0x672260 (method 0x11E thread; objdump
	//  jump table @0x6722E0): state 0 sets CurrentScriptNode to the
	//  element node, runs Helper_6720F0, gates pop(1) (-1 release, 1
	//  returns), then state=2 / SetSleepTime(-1); state 1 enters at
	//  the gate; states 2/3 gate pop(3) then release (PopFromCallstack
	//  @0x48E470); other states release.
	static void Handler_672260(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto release = [&]() { thread->PopFromCallstack(); };
		auto gate1Sleep = [&]() {
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(1);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
		};

		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_6720F0(thread);
			gate1Sleep();
			return;
		}
		if (state == 1)
		{
			gate1Sleep();
			return;
		}
		if (state == 2 || state == 3)
		{
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			const int r = thread->PopFromStackAndSetCurrent(3);
			if (r == 1)
				return;
			release();
			return;
		}
		release();
	}

	//  Purpose: field_60 / shared park handler @0x6722F0 (methods
	//  0xC0/0xC1/0x13A/0x528; objdump): state 0 adjusts by 5 words
	//  (@0x48E6A0) then parks; states 1/2 gate pop(2) (-1 releases
	//  dropping 5 stack words then PopFromCallstack, 1 returns,
	//  otherwise park); any other state releases the same way.
	static void Handler_6722F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto release = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			break;
		default:
			release();
			return;
		}
		ParkEpilogue(thread);
	}

	//  Purpose: paired state for method 0x13A @0x672370 (objdump):
	//  sets user-type bit 0x20 on the current node, journals 0x10,
	//  zeroes params+0x60 vec, stores powf(1,1)=1 into frame
	//  0/4/8, journals 0x12, stores the component averages
	//  (f8+f4)/3, (f0+f8)/3, (f0+f4)/3 ([0x9B6634]) into
	//  params+0x70/0x74/0x78, TriggerScript(0x48, 0xBE,
	//  {1.0f, 0.5f, 2.0f}) on the node; when no saved callstack ref,
	//  installs (Handler_6722F0, Handler_672260) phase 0 against
	//  global slot 78; Decrease tail.
	static void State_672370(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->SetUserType(node->GetUserType() | 0x20);
		node->_86B4B0(0x10);
		node->m_Parameters[0x60 / sizeof(uint32_t)] = 0;
		node->m_Parameters[0x64 / sizeof(uint32_t)] = 0;
		node->m_Parameters[0x68 / sizeof(uint32_t)] = 0;
		FrameFloat(thread, 0x00) = powf(1.0f, 1.0f);
		FrameFloat(thread, 0x04) = powf(1.0f, 1.0f);
		FrameFloat(thread, 0x08) = powf(1.0f, 1.0f);
		node->_86B4B0(0x12);
		const float third = 0.33333334f;
		*(float*)&node->m_Parameters[0x70 / sizeof(uint32_t)] =
			(FrameFloat(thread, 0x08) + FrameFloat(thread, 0x04)) * third;
		*(float*)&node->m_Parameters[0x74 / sizeof(uint32_t)] =
			(FrameFloat(thread, 0x00) + FrameFloat(thread, 0x08)) * third;
		*(float*)&node->m_Parameters[0x78 / sizeof(uint32_t)] =
			(FrameFloat(thread, 0x00) + FrameFloat(thread, 0x04)) * third;
		uint32_t buf[3] = {FBits(1.0f), FBits(0.5f), FBits(2.0f)};
		node->TriggerScript(0x48, 0xBE, (const uint8_t*)buf);
		if (!thread->HasCallStackRef())
			Install_48CE10(thread, &Handler_6722F0, &Handler_672260, node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC1 @0x672500 (objdump):
	//  sends script -2 (@0x869E60) with {out, args[1], node} to the
	//  Cache params+0x2BC node and stores the returned out word to
	//  args[0]; Decrease tail.
	static void State_672500(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const argsW = (uint32_t*)args;
		uint32_t buf[3] = {0, argsW ? argsW[1] : 0,
		                   (uint32_t)(uintptr_t)(node ? node->m_ScriptEntity : nullptr)};
		SendScript_869E60(ParamNode(CacheScriptNode, 0x2BC), -2, buf);
		if (argsW)
			argsW[0] = buf[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC0 @0x672550 (objdump):
	//  sweeps the params+0x38 list (type GlobalScriptsArray[369]
	//  element size at +0x24): count = [list+8]/scale; counter and
	//  count live at frame+0x0C/+0x10. Per element (while counter <=
	//  args[4]-1): journal 6, build the 11-word record buffer
	//  {rec+4, +8, +0xC, +0x10, +0x14[0..2], +0x20[0..2], +0x2C} with
	//  a journal 6 before each field group, TriggerGlobalScript
	//  0xD7 on rec[0] (the element node); a saved callstack ref
	//  bails to the Decrease tail. Counter increments between passes.
	static void State_672550(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}
		DataType* const type369 = (DataType*)GlobalScriptsArray[369];
		const uint32_t listWord = node->m_Parameters[0x38 / sizeof(uint32_t)];
		const uint32_t scale = type369
			? ((const uint32_t*)type369)[0x24 / sizeof(uint32_t)] : 0;
		const uint32_t count = (listWord >= 0x1000000 && scale != 0)
			? *(const uint32_t*)(uintptr_t)(listWord + 8) / scale : 0;
		FrameWord(thread, 0x0C) = 0;
		FrameWord(thread, 0x10) = count;
		const uint32_t* const argsW = (const uint32_t*)args;
		const int maxIndex = argsW ? (int)argsW[4] - 1 : -1;

		while (true)
		{
			const int counter = (int)FrameWord(thread, 0x0C);
			if (counter > maxIndex)
				break;
			node->_86B4B0(6);
			node->_86B4B0(6);
			uint32_t* const elemSlot = ListElemPtr(listWord, type369, (uint32_t)counter);
			const uint32_t recWord = elemSlot ? *elemSlot : 0;
			const uint32_t* const rec = (const uint32_t*)(uintptr_t)recWord;
			uint32_t buf[11] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
			if (recWord >= 0x1000000)
			{
				buf[0] = rec[0x04 / sizeof(uint32_t)];
				node->_86B4B0(6);
				buf[1] = rec[0x08 / sizeof(uint32_t)];
				node->_86B4B0(6);
				buf[2] = rec[0x0C / sizeof(uint32_t)];
				node->_86B4B0(6);
				buf[3] = rec[0x10 / sizeof(uint32_t)];
				node->_86B4B0(6);
				buf[4] = rec[0x14 / sizeof(uint32_t)];
				buf[5] = rec[0x18 / sizeof(uint32_t)];
				buf[6] = rec[0x1C / sizeof(uint32_t)];
				node->_86B4B0(6);
				buf[7] = rec[0x20 / sizeof(uint32_t)];
				buf[8] = rec[0x24 / sizeof(uint32_t)];
				buf[9] = rec[0x28 / sizeof(uint32_t)];
				node->_86B4B0(6);
				buf[10] = rec[0x2C / sizeof(uint32_t)];
			}
			if (Node* elemNode = WordNode(recWord))
				elemNode->TriggerGlobalScript(0xD7, buf);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			FrameWord(thread, 0x0C) = (uint32_t)(counter + 1);
		}
		done();
	}

	//  Purpose: thread handler @0x672760 (methods 0x528 second / 0x529
	//  thread; objdump): state 0 adjusts by 5 words, seeds property
	//  0x6ED=0 on the element node, then parks; states 1/2 gate
	//  pop(2) (-1 releases dropping 5 stack words then
	//  PopFromCallstack, 1 returns, otherwise park); any other state
	//  releases the same way.
	static void Handler_672760(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		auto release = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			if (node)
			{
				uint32_t zero = 0;
				node->CallPropertySetter(0x6ED, &zero);
			}
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			break;
		default:
			release();
			return;
		}
		ParkEpilogue(thread);
	}

	//  Purpose: paired state for the second method 0x528 @0x672800
	//  (objdump): run Helper_6720F0 on the current node; when no
	//  saved callstack ref, install (Handler_672760, Handler_672760)
	//  phase -1 against global slot 78; Decrease tail.
	static void State_672800(ScriptThread* thread, void*)
	{
		Helper_6720F0(thread);
		if (!thread->HasCallStackRef())
			Install_48CDF0(thread, &Handler_672760, &Handler_672760,
			               ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x672840 (registered local with one
	//  VECTOR local; objdump jump table @0x6729BC): state 0 adjusts
	//  by 3 words, seeds property 0x6ED=0 on the element node, zeroes
	//  its linear velocity and the frame vec (words 0/4/8), fires
	//  0x167 with {0}; gate pop(1) (-1 releases dropping 3 stack
	//  words then PopFromCallstack, 1 returns) falls into state=2 /
	//  SetSleepTime(-1); state 1 enters at the gate; states 2/3 gate
	//  pop(3) then release; other states release.
	static void Local_672840(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		auto release = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gateSleep = [&]() {
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(1);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
		};

		if (state == 0)
		{
			thread->AdjustStackSize(3);
			if (node)
			{
				uint32_t zero = 0;
				node->CallPropertySetter(0x6ED, &zero);
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				RigidSetLinearVelocity(node, zeroVec);
				FrameFloat(thread, 0x00) = 0.0f;
				FrameFloat(thread, 0x04) = 0.0f;
				FrameFloat(thread, 0x08) = 0.0f;
				node->TriggerGlobalScript(0x167, &zero);
			}
			gateSleep();
			return;
		}
		if (state == 1)
		{
			gateSleep();
			return;
		}
		if (state == 2 || state == 3)
		{
			if (!thread->HasCallStackRef())
			{
				release();
				return;
			}
			const int r = thread->PopFromStackAndSetCurrent(3);
			if (r == 1)
				return;
			release();
			return;
		}
		release();
	}

	//  Purpose: paired state for the first method 0x528 @0x6729D0
	//  (objdump): CallPropertySetter(0x28, {1.0f}) on the node, run
	//  Helper_6720F0; when no saved callstack ref, install
	//  (Handler_6722F0, Handler_672760) phase 0 against global slot
	//  78; Decrease tail.
	static void State_6729D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			const float one = 1.0f;
			node->CallPropertySetter(0x28, &one);
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6720F0(thread);
		if (!thread->HasCallStackRef())
			Install_48CE10(thread, &Handler_6722F0, &Handler_672760, node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E @0x672A40 (objdump):
	//  installs (Handler_672260, Handler_672760) phase -1 against
	//  global slot 78 on the current node; Decrease tail.
	static void State_672A40(ScriptThread* thread, void*)
	{
		Install_48CDF0(thread, &Handler_672260, &Handler_672760,
		               ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: main simulation thread handler @0x672A70 (registered
	//  local with a 34-word frame; objdump jump table @0x675784,
	//  states 0x00..0x18): state 0 adjusts by 0x22 words, seeds the
	//  identity quaternion {0,0,0,1} ([0x9B70D4]) at frame+0, seeds
	//  property 0x6ED=0 / fires 0x167 {1}, adds params+0x08 vec to
	//  the linear velocity, sets world pos from GetWorldPos +
	//  velocity, stores GetPositionT at frame+0x1C and world
	//  orientation via SetOrientationT; gates pop(1)/pop(2)/pop(3)
	//  bracket the blocks (saved-ref==0 falls through, -1 releases
	//  dropping 0x22 stack words, 1 returns). Block at params+0x30
	//  polls property 5 / 0xAB3 into frame+0x3C then frame-waits
	//  (state 4). States 4/5 (and 0x17/0x18 via pop(0x18)) share the
	//  integrator: frame+0x40 = (frame+0x3C != 0); property 1 == 0x60
	//  writes 0x2E-1 via property 0x2D on the property-0x46 node,
	//  property 1 == 0 writes 0x2D=1; position drift vs frame+0x1C
	//  (length > 0.01 refreshes, else counter++ and elasticity 0
	//  after 5); timers frame+0x10/+0x2C/+0x38 += TimePassed
	//  ([0xA3DCC4]); when frame+0x10 exceeds Common params+0x48 and
	//  frame+0x30 is clear, subtracts it and adds
	//  Common48 * params+0x3C * params+0x14 vec to the velocity;
	//  velocity + world-converted up*params+0x4C is re-set; gate
	//  pop(6). Continuation zeroes frame+0x30, sets position from
	//  node+0xEC vec + velocity*TimePassed; property 1 == 3/4
	//  (re-polled) skips the angular block to the journal block.
	//  Angular block: |angular velocity| to frame+0x4C; when > 0.01
	//  normalizes it, rotates by sin/cos(TimePassed*|ang|*-0.5)
	//  ([0x9B3B50], eps-snapped [0x9C225C]) into frame+0 vec,
	//  Hamilton-multiplies with GetOrientationT and re-sets it
	//  (normalized when > 0.01, else identity {0,0,0,1}).
	//  Journal block (0x6740A6): journal 6, type-369 op 3 on
	//  params+0x38, journal 0x11, type-65 op 3 on params+0x6C,
	//  TriggerScript(0x45, 0xBB, {TimePassed}); result word to
	//  frame+0x54; gate pop(7). Next block: |linear velocity| to
	//  frame+0x58; when frame+0x54 set, damps velocity components
	//  x then y then z and angular velocity by 0.9 ([0x9B38F0]),
	//  polls property 0x62D and fires 0x526 {frame+0x58} on it;
	//  gate pop(8). Health block: polls 0x372/0x618/0x619/property 1;
	//  when 0x619 < 0x618 or property 1 set, skips; else fires 0xD7
	//  on the node with {0, 1.0f, zeroVec, zeroVec, 1}; gate pop(9).
	//  Property 0x12EF gate: when nonzero and frame+0x2C > 0.1
	//  ([0x9B38F4]) and frame+0x3C node user-type-high-bits match the
	//  property-5 node's tier, stores world pos at frame+0x5C, sets
	//  parents both ways and world positions; gate pop(0xA)/(0xB)/
	//  (0xC); installs (Local_672A70, Local_671EC0) phase -1; gate
	//  pop(0xD). Mode block: frame+0x54 in {2,3} increments
	//  frame+0x14 (zeroing velocities + frame+0x18=1 past 5) and
	//  reads Contacts/GetContactNormal into frame+0x6C; otherwise
	//  frame+0x14 = 0 (0x6752D8). Contact loop (gates pop(0xE)/
	//  pop(0xF)): per contact normal with y > -0.1 ([0x9BE54C]),
	//  reflects velocity with up-vector-scaled terms; counter at
	//  frame+0x68; gate pop(0x10). Tail: frame+0x40 gate (world
	//  pos/orient copy to frame+0x3C node, gates 0x11/0x12); when
	//  params+0x30 set, decays property 0x28 by TimePassed, sets
	//  flags Disable on the node, fires type-65 element 0x1D via
	//  TriggerScript(0x49, 0xFB) with TriggerScript(0x45, 0xBB)
	//  semantics from the native buffer (gates 0x13/0x14 with a
	//  phase -1 install); final timer block: frame+0x2C > 8.0
	//  ([0x9B5D9C]) / params+0x4C nonzero sets the poll word,
	//  property 0x33 set -> frame+0x2C = 100, journal 4,
	//  params+0x30 = 1; else phase -1 install (gates 0x15/0x16);
	//  ends state 0x17 + frame-wait. Vector scratch math is ported
	//  semantically from the register shuffles.
	static void Local_672A70(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		Node* const body = node;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		auto PF = [&](const int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto PW = [&](const int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };

		auto gate = [&](const int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(words);
		};
		auto release = [&]() {
			for (int i = 0; i < 0x22; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		if (state > 0x18)
		{
			release();
			return;
		}
		if (!node || !params)
		{
			release();
			return;
		}

		if (state == 0)
		{
			thread->AdjustStackSize(0x22);
			FrameFloat(thread, 0x00) = 0.0f;
			FrameFloat(thread, 0x04) = 0.0f;
			FrameFloat(thread, 0x08) = 0.0f;
			FrameFloat(thread, 0x0C) = 1.0f;
			uint32_t one = 1;
			node->CallPropertySetter(0x6ED, &one);
			node->TriggerGlobalScript(0x167, &one);
		}
		if (state <= 1)
		{
			const int r = gate(1);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 2)
		{
			//  Block 1 (0x672B93): vel += params+0x08 vec, world pos set.
			FrameFloat(thread, 0x10) = 0.0f;
			FrameWord(thread, 0x14) = 0;
			FrameWord(thread, 0x18) = 0;
			Vector4f vel = RigidGetLinearVelocity(body);
			Vector4f wp;
			node->GetWorldPos(wp);
			Vector4f newVel(vel.x + PF(0x08), vel.y + PF(0x0C), vel.z + PF(0x10), 0.0f);
			RigidSetLinearVelocity(body, newVel);
			Vector4f posT;
			RigidGetPositionT(body, posT);
			FrameFloat(thread, 0x1C) = posT.x;
			FrameFloat(thread, 0x20) = posT.y;
			FrameFloat(thread, 0x24) = posT.z;
			FrameWord(thread, 0x28) = 0;
			FrameFloat(thread, 0x2C) = 0.0f;
			FrameWord(thread, 0x30) = 0;
			float orientBuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			node->GetWorldOrient((int*)orientBuf);
			Orientation orient;
			*(float*)&orient = orientBuf[0];
			((float*)&orient)[1] = orientBuf[1];
			((float*)&orient)[2] = orientBuf[2];
			((float*)&orient)[3] = orientBuf[3];
			RigidSetOrientationT(body, orient);
			Vector4f zeroWp(0.0f, 0.0f, 0.0f, 0.0f);
			(void)zeroWp;
			const int r = gate(2);
			if (r == -1) { release(); return; }
			if (r == 1) return;
			//  World-pos set from the block above (native re-reads
			//  GetWorldPos into the SetPositionT buffer).
			Vector4f wp2;
			node->GetWorldPos(wp2);
			RigidSetPositionT(body, wp2);
		}

		if (state <= 3)
		{
			const int r0 = gate(3);
			if (r0 == -1) { release(); return; }
			if (r0 == 1) return;
			node->_86B4B0(4);
			PW(0x30) = 0;
			FrameWord(thread, 0x3C) = 0;
			uint32_t word5 = 0;
			PollWord_869E80(node, 5, word5);
			if (word5 != 0)
			{
				PollWord_869E80(node, 5, word5);
				uint32_t propAB3 = 0;
				Poll86A6A0(WordNode(word5), 0xAB3, propAB3);
				FrameWord(thread, 0x3C) = propAB3;
			}
			thread->SetCurrentStackState(4);
			FrameWaitTail(thread);
			return;
		}

		//  States 4/5 integrator (also entered by 0x17/0x18).
		if (state == 4 || state == 5 || state == 0x17 || state == 0x18)
		{
			if (state == 0x17 || state == 0x18)
			{
				const int r = gate(0x18);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			FrameWord(thread, 0x40) = (FrameWord(thread, 0x3C) != 0) ? 1 : 0;
			uint32_t prop1 = 0;
			PollWord_869E80(node, 1, prop1);
			if (prop1 == 0x60)
			{
				uint32_t v46a = 0, v46b = 0;
				PollWord_869E80(node, 0x46, v46a);
				PollWord_869E80(node, 0x46, v46b);
				uint32_t out2E = 0;
				Poll86A6A0(WordNode(v46b), 0x2E, out2E);
				const int adjusted = (int)out2E - 1;
				if (Node* setter = WordNode(v46a))
					setter->CallPropertySetter(0x2D, &adjusted);
			}
			uint32_t prop1b = 0;
			PollWord_869E80(node, 1, prop1b);
			if (prop1b == 0)
			{
				const int one = 1;
				node->CallPropertySetter(0x2D, &one);
			}

			//  Shared integrator (0x672FFF).
			{
				Vector4f posT;
				RigidGetPositionT(body, posT);
				const float dx = FrameFloat(thread, 0x1C) - posT.x;
				const float dy = FrameFloat(thread, 0x20) - posT.y;
				const float dz = FrameFloat(thread, 0x24) - posT.z;
				const float len = sqrtf(dx * dx + dy * dy + dz * dz);
				FrameFloat(thread, 0x44) = len;
				if (len > 0.01f)
				{
					FrameFloat(thread, 0x1C) = posT.x;
					FrameFloat(thread, 0x20) = posT.y;
					FrameFloat(thread, 0x24) = posT.z;
					FrameWord(thread, 0x28) = 0;
				}
				else
				{
					const int cnt = (int)FrameWord(thread, 0x28) + 1;
					FrameWord(thread, 0x28) = (uint32_t)cnt;
					if (cnt > 5)
					{
						FrameWord(thread, 0x48) = 0;
						RigidSetElasticity(body, 0.0f);
					}
				}
			}
			FrameFloat(thread, 0x10) += Scene::TimePassed;
			FrameFloat(thread, 0x2C) += Scene::TimePassed;
			FrameFloat(thread, 0x38) += Scene::TimePassed;
			const uint32_t common48w = ParamWord(CommonScriptNode, 0x48);
			const float common48 = *(const float*)&common48w;
			if (FrameFloat(thread, 0x10) > common48 && FrameWord(thread, 0x30) == 0)
			{
				FrameFloat(thread, 0x10) -= common48;
				Vector4f vel = RigidGetLinearVelocity(body);
				Vector4f add(common48 * PF(0x3C) * PF(0x14),
				             common48 * PF(0x3C) * PF(0x18),
				             common48 * PF(0x3C) * PF(0x1C), 0.0f);
				Vector4f nv(vel.x + add.x, vel.y + add.y, vel.z + add.z, 0.0f);
				RigidSetLinearVelocity(body, nv);
				Vector4f vel2 = RigidGetLinearVelocity(body);
				Vector4f up;
				if (tBuiltin)
					tBuiltin->GetUpVector(up);
				uint32_t conv[6] = {0, 0, 0, FBits(up.x * PF(0x4C)),
				                    FBits(up.y * PF(0x4C)), FBits(up.z * PF(0x4C))};
				node->ConvertDirectionToWorldSpace((int*)conv);
				Vector4f nv2(vel2.x + *(const float*)&conv[0],
				             vel2.y + *(const float*)&conv[1],
				             vel2.z + *(const float*)&conv[2], 0.0f);
				RigidSetLinearVelocity(body, nv2);
			}
		}

		if (state == 6)
		{
			const int r = gate(6);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 6 || state == 0x17 || state == 0x18)
		{
			FrameWord(thread, 0x30) = 0;
			Vector4f vel = RigidGetLinearVelocity(body);
			const float* const bodyVec = (const float*)((const char*)body + 0xEC);
			Vector4f newPos(vel.x + bodyVec[0] * Scene::TimePassed,
			                vel.y + bodyVec[1] * Scene::TimePassed,
			                vel.z + bodyVec[2] * Scene::TimePassed, 0.0f);
			RigidSetPositionT(body, newPos);
			uint32_t p1a = 0, p1b = 0;
			PollWord_869E80(node, 1, p1a);
			PollWord_869E80(node, 1, p1b);
			if (p1a != 3 && p1b != 4)
			{
				Vector4f angVel;
				RigidGetAngularVelocity(body, angVel);
				const float alen = sqrtf(angVel.x * angVel.x +
				                         angVel.y * angVel.y + angVel.z * angVel.z);
				FrameFloat(thread, 0x4C) = alen;
				if (alen > 0.01f)
				{
					float dx = angVel.x, dy = angVel.y, dz = angVel.z;
					if (!(dx == 0.0f && dy == 0.0f && dz == 0.0f))
					{
						const float inv = 1.0f / alen;
						dx *= inv; dy *= inv; dz *= inv;
					}
					const float angle = Scene::TimePassed * alen * -0.5f;
					float cosV = cosf(angle);
					if (fabsf(cosV) < 1.1920929e-07f)
						cosV = 0.0f;
					const float sinV = (fabsf(angle) >= 1.1920929e-07f) ? sinf(angle) : 0.0f;
					FrameFloat(thread, 0x00) = dx * sinV;
					FrameFloat(thread, 0x04) = dy * sinV;
					FrameFloat(thread, 0x08) = dz * sinV;
					FrameFloat(thread, 0x0C) = cosV;
					Orientation orient;
					RigidGetOrientationT(body, orient);
					float* const of = (float*)&orient;
					const float qx = FrameFloat(thread, 0x00), qy = FrameFloat(thread, 0x04);
					const float qz = FrameFloat(thread, 0x08), qw = FrameFloat(thread, 0x0C);
					Orientation prod;
					float* const pf = (float*)&prod;
					pf[0] = qw * of[0] + qx * of[1] + qy * of[2] + qz * of[3];
					pf[1] = qw * of[1] + qx * of[0] + qy * of[3] - qz * of[2];
					pf[2] = qw * of[2] - qx * of[3] + qy * of[0] + qz * of[1];
					pf[3] = qw * of[3] + qx * of[2] - qy * of[1] + qz * of[0];
					RigidSetOrientationT(body, prod);
					Orientation cur;
					RigidGetOrientationT(body, cur);
					float* const cf = (float*)&cur;
					const float clen = sqrtf(cf[0] * cf[0] + cf[1] * cf[1] +
					                         cf[2] * cf[2] + cf[3] * cf[3]);
					if (clen > 0.01f)
					{
						const float inv = 1.0f / clen;
						pf[0] = cf[0] * inv; pf[1] = cf[1] * inv;
						pf[2] = cf[2] * inv; pf[3] = cf[3] * inv;
					}
					else
					{
						pf[0] = 0.0f; pf[1] = 0.0f; pf[2] = 0.0f; pf[3] = 1.0f;
					}
					RigidSetOrientationT(body, prod);
				}
			}
		}

		//  Journal block (0x6740A6), reached from fallthrough and
		//  from the property-1 == 3/4 skip above.
		if (state <= 6 || state == 0x17 || state == 0x18)
		{
			node->_86B4B0(6);
			{
				uint32_t tmp = PW(0x38);
				DataType* const type369 = (DataType*)GlobalScriptsArray[369];
				if (type369)
					type369->PerformOperation(3, &tmp);
			}
			node->_86B4B0(0x11);
			{
				uint32_t tmp = PW(0x6C);
				DataType* const list65 = (DataType*)GlobalScriptsArray[65];
				if (list65)
					list65->PerformOperation(3, &tmp);
			}
			{
				float buf[4] = {Scene::TimePassed, 0.0f, 0.0f, 0.0f};
				node->TriggerScript(0x45, 0xBB, (const uint8_t*)buf);
			}
			FrameWord(thread, 0x54) = FrameWord(thread, 0x54);
		}

		if (state == 7)
		{
			const int r = gate(7);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 7 || state == 0x17 || state == 0x18)
		{
			Vector4f vel = RigidGetLinearVelocity(body);
			FrameFloat(thread, 0x58) = sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
			if (FrameWord(thread, 0x54) != 0)
			{
				FrameWord(thread, 0x34) = 1;
				FrameWord(thread, 0x38) = 0;
				Vector4f v1 = RigidGetLinearVelocity(body);
				Vector4f b1(v1.x * 0.9f, v1.y, 0.0f, 0.0f);
				RigidSetLinearVelocity(body, b1);
				Vector4f v2 = RigidGetLinearVelocity(body);
				Vector4f b2(v2.x, v2.y * 0.9f, v2.z * 0.0f, 0.0f);
				RigidSetLinearVelocity(body, b2);
				Vector4f av;
				RigidGetAngularVelocity(body, av);
				Vector4f avs(av.x * 0.9f, av.y * 0.9f, av.z * 0.9f, 0.0f);
				RigidSetAngularVelocity(body, avs);
				uint32_t word62D = 0;
				Poll86A6A0(node, 0x62D, word62D);
				if (word62D != 0)
				{
					Poll86A6A0(node, 0x62D, word62D);
					float fbuf[4] = {FrameFloat(thread, 0x58), 0.0f, 0.0f, 0.0f};
					if (Node* n62D = WordNode(word62D))
						n62D->TriggerGlobalScript(0x526, fbuf);
				}
			}
			else
			{
				FrameWord(thread, 0x14) = 0;
			}
		}

		if (state == 8)
		{
			const int r = gate(8);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 8 || state == 0x17 || state == 0x18)
		{
			uint32_t t372a = 0, t618 = 0, t372b = 0, t619 = 0, prop1c = 0;
			Poll86A6A0(node, 0x372, t372a);
			Poll86A6A0(node, 0x618, t618);
			Poll86A6A0(node, 0x372, t372b);
			Poll86A6A0(node, 0x619, t619);
			PollWord_869E80(node, 1, prop1c);
			bool skipHealth = false;
			if (!(*(const float*)&t619 < *(const float*)&t618))
				skipHealth = true;
			if (prop1c != 0)
				skipHealth = true;
			if (!skipHealth)
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				uint32_t argsBuf[8] = {0, FBits(1.0f),
					*(const uint32_t*)&zeroVec.x, *(const uint32_t*)&zeroVec.y,
					*(const uint32_t*)&zeroVec.z,
					*(const uint32_t*)&zeroVec.x, *(const uint32_t*)&zeroVec.y,
					*(const uint32_t*)&zeroVec.z};
				node->TriggerGlobalScript(0xD7, argsBuf);
				uint32_t oneW = 1;
				(void)oneW;
			}
		}

		if (state == 9)
		{
			const int r = gate(9);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 9 || state == 0x17 || state == 0x18)
		{
			uint32_t prop12EF = 0;
			Poll86A6A0(node, 0x12EF, prop12EF);
			if (prop12EF != 0 && FrameFloat(thread, 0x2C) > 0.1f)
			{
				Node* const frameNode = WordNode(FrameWord(thread, 0x3C));
				if (frameNode)
				{
					frameNode->SetUserType(frameNode->GetUserType() | 0x20000);
					uint32_t w5a = 0;
					PollWord_869E80(node, 5, w5a);
					const int tierA = (int)((*(const uint32_t*)((const char*)frameNode + 0x14) >> 28) & 7) - 1;
					uint32_t w5b = 0;
					PollWord_869E80(node, 5, w5b);
					Node* const node5 = WordNode(w5b);
					const int tierB = node5
						? (int)((*(const uint32_t*)((const char*)node5 + 0x14) >> 28) & 7) - 1
						: 0;
					if (tierA == tierB)
					{
						Vector4f wp;
						node->GetWorldPos(wp);
						FrameFloat(thread, 0x5C) = wp.x;
						FrameFloat(thread, 0x60) = wp.y;
						FrameFloat(thread, 0x64) = wp.z;
						const int r = gate(0xA);
						if (r == -1) { release(); return; }
						if (r == 1) return;
						if (node5)
							frameNode->SetParent(node5);
						uint32_t w5c = 0;
						PollWord_869E80(node, 5, w5c);
						if (Node* node5c = WordNode(w5c))
							node5c->SetParent(frameNode);
						float posBuf[4] = {FrameFloat(thread, 0x5C),
						                   FrameFloat(thread, 0x60),
						                   FrameFloat(thread, 0x64), 0.0f};
						frameNode->SetWorldPos((int*)posBuf);
						const int r2 = gate(0xB);
						if (r2 == -1) { release(); return; }
						if (r2 == 1) return;
						float posBuf2[4] = {FrameFloat(thread, 0x5C),
						                    FrameFloat(thread, 0x60),
						                    FrameFloat(thread, 0x64), 0.0f};
						node->SetWorldPos((int*)posBuf2);
						const int r3 = gate(0xC);
						if (r3 == -1) { release(); return; }
						if (r3 == 1) return;
					}
				}
			}
			Install_48CDF0(thread, &Local_672A70, &Local_671EC0, node);
			if (thread->HasCallStackRef())
			{
				const int r = gate(0xD);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
		}

		if (state == 0xE)
		{
			const int r = gate(0xE);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 0xE || state == 0x17 || state == 0x18)
		{
			const uint32_t mode54 = FrameWord(thread, 0x54);
			if (mode54 == 2 || mode54 == 3)
			{
				FrameWord(thread, 0x30) = 1;
				const int cnt14 = (int)FrameWord(thread, 0x14) + 1;
				FrameWord(thread, 0x14) = (uint32_t)cnt14;
				if (cnt14 > 5)
				{
					Vector4f zeroVec;
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					RigidSetAngularVelocity(body, zeroVec);
					Vector4f zeroVec2;
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec2);
					RigidSetLinearVelocity(body, zeroVec2);
					FrameWord(thread, 0x18) = 1;
				}
				int contactBuf[2] = {0, 0};
				node->Contacts(contactBuf);
				const int contactCount = contactBuf[0];
				if (contactCount > 0)
				{
					float normBuf[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
					int normalArgs[7] = {(int)(uintptr_t)node, 0, 0, 0, 0, 0, 0};
					node->GetContactNormal(normalArgs);
					FrameFloat(thread, 0x6C) = *(const float*)&normalArgs[2];
					FrameFloat(thread, 0x70) = *(const float*)&normalArgs[3];
					FrameFloat(thread, 0x74) = *(const float*)&normalArgs[4];
					(void)normBuf;
				}
			}
			else
			{
				FrameWord(thread, 0x14) = 0;
			}
		}

		//  Contact loop (native 0x674DA7..0x6752CC), gates 0xE/0xF/0x10.
		if (state <= 0xF || state == 0x17 || state == 0x18)
		{
			FrameWord(thread, 0x68) = 1;
			while (true)
			{
				int contactBuf[2] = {0, 0};
				node->Contacts(contactBuf);
				const int idx = (int)FrameWord(thread, 0x68);
				if (idx > contactBuf[0] - 1)
					break;
				int normalArgs[7] = {(int)(uintptr_t)node, idx, 0, 0, 0, 0, 0};
				node->GetContactNormal(normalArgs);
				FrameFloat(thread, 0x6C) = *(const float*)&normalArgs[2];
				FrameFloat(thread, 0x70) = *(const float*)&normalArgs[3];
				FrameFloat(thread, 0x74) = *(const float*)&normalArgs[4];
				if (state == 0xF)
				{
					const int r = gate(0xF);
					if (r == -1) { release(); return; }
					if (r == 1) return;
					break;
				}
				if (FrameFloat(thread, 0x6C) > -0.1f)
				{
					Vector4f up;
					if (tBuiltin)
						tBuiltin->GetUpVector(up);
					const float dotY = FrameFloat(thread, 0x6C) * up.x +
					                   FrameFloat(thread, 0x70) * up.y +
					                   FrameFloat(thread, 0x74) * up.z;
					const float sx = up.x * dotY, sy = up.y * dotY, sz = up.z * dotY;
					Vector4f vel = RigidGetLinearVelocity(body);
					Vector4f nv(vel.x + (FrameFloat(thread, 0x6C) - sx * 2.0f),
					            vel.y + (FrameFloat(thread, 0x70) - sy * 2.0f),
					            vel.z + (FrameFloat(thread, 0x74) - sz * 2.0f), 0.0f);
					RigidSetLinearVelocity(body, nv);
				}
				FrameWord(thread, 0x68) = (uint32_t)(idx + 1);
			}
			if (state == 0x10)
			{
				const int r = gate(0x10);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
		}

		if (state == 0x10)
		{
			const int r = gate(0x10);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if (state <= 0x10 || state == 0x17 || state == 0x18)
		{
			if (FrameWord(thread, 0x40) != 0)
			{
				Vector4f wp;
				node->GetWorldPos(wp);
				Node* frameNode = WordNode(FrameWord(thread, 0x3C));
				if (frameNode)
				{
					float posBuf[4] = {wp.x, wp.y, wp.z, 0.0f};
					frameNode->SetWorldPos((int*)posBuf);
				}
				const int r = gate(0x11);
				if (r == -1) { release(); return; }
				if (r == 1) return;
				float orientBuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
				node->GetWorldOrient((int*)orientBuf);
				if (frameNode)
				{
					Orientation orient;
					((float*)&orient)[0] = orientBuf[0];
					((float*)&orient)[1] = orientBuf[1];
					((float*)&orient)[2] = orientBuf[2];
					((float*)&orient)[3] = orientBuf[3];
					frameNode->SetWorldOrient(orient);
				}
				const int r2 = gate(0x12);
				if (r2 == -1) { release(); return; }
				if (r2 == 1) return;
			}
		}

		if (state == 0x11)
		{
			const int r = gate(0x11);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state == 0x12)
		{
			const int r = gate(0x12);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		if ((state >= 0x13 && state <= 0x16) || state == 0x17 || state == 0x18)
		{
			if (PW(0x30) != 0)
			{
				uint32_t prop28 = 0;
				Poll86A6A0(node, 0x28, prop28);
				float remaining = *(const float*)&prop28 - Scene::TimePassed;
				if (remaining < 0.0f)
					remaining = 0.0f;
				FrameFloat(thread, 0x84) = remaining;
				node->CallPropertySetter(0x28, &FrameFloat(thread, 0x84));
				uint32_t prop28b = 0;
				Poll86A6A0(node, 0x28, prop28b);
				if (!(*(const float*)&prop28b < 0.0f))
				{
					const float one = 1.0f;
					node->CallPropertySetter(0x28, &one);
					node->SetFlags((int)((node->m_Flags.m_Flags & 0xFFF) | 1));
					Node* const list3F0 = ParamNode(CacheScriptNode, 0x3F0);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xDC);
					uint32_t* const elemSlot = ListElemPtr(
						(uint32_t)(uintptr_t)list3F0,
						(DataType*)GlobalScriptsArray[65], 0x1D);
					Node* const elem = elemSlot ? WordNode(*elemSlot) : nullptr;
					uint32_t argsBuf[3] = {(uint32_t)(uintptr_t)node->m_ScriptEntity, 0, 0};
					if (elem)
						elem->TriggerScript(0x49, 0xFB, (const uint8_t*)argsBuf);
				}
				if (state == 0x13)
				{
					const int r = gate(0x13);
					if (r == -1) { release(); return; }
					if (r == 1) return;
				}
				if (state == 0x13 || state == 0x14)
				{
					Install_48CDF0(thread, &Local_672A70, &Local_671EC0, node);
					const int r = gate(0x14);
					if (r == -1) { release(); return; }
					if (r == 1) return;
				}
			}
		}

		if (state == 0x13)
		{
			const int r = gate(0x13);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state == 0x14)
		{
			const int r = gate(0x14);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		//  Final timer block (0x6755E7).
		{
			int pollWord = 0;
			if (FrameFloat(thread, 0x2C) > 8.0f && PF(0x4C) != 0.0f)
				pollWord = 1;
			else if (FrameFloat(thread, 0x2C) > 8.0f)
				pollWord = 1;
			else
				pollWord = 0;
			if (FrameWord(thread, 0x18) == 0 && pollWord == 0)
			{
				thread->SetCurrentStackState(0x17);
				FrameWaitTail(thread);
				return;
			}
			uint32_t w618 = 0, w619 = 0, w33 = 0, w1 = 0;
			Poll86A6A0(node, 0x618, w618);
			Poll86A6A0(node, 0x619, w619);
			PollWord_869E80(node, 0x33, w33);
			PollWord_869E80(node, 1, w1);
			if (w33 != 0)
			{
				FrameFloat(thread, 0x2C) = 100.0f;
				node->_86B4B0(4);
				PW(0x30) = 1;
			}
			else
			{
				Install_48CDF0(thread, &Local_672A70, &Local_671EC0, node);
				if (state == 0x15)
				{
					const int r = gate(0x15);
					if (r == -1) { release(); return; }
					if (r == 1) return;
				}
				if (state == 0x16)
				{
					const int r = gate(0x16);
					if (r == -1) { release(); return; }
					if (r == 1) return;
				}
			}
			thread->SetCurrentStackState(0x17);
			FrameWaitTail(thread);
		}
	}

	//  Purpose: paired state for method 0x529 @0x6757F0 (objdump):
	//  health gate (property 0xABA set and 0x12EB clear, else the
	//  phase-0 (Handler_672760, Local_672050) install tail); frame
	//  +0x0C set when 0x618 >= 0x619; property 0xAB9 gate with
	//  property 1 not 3/4: random angular velocity *3
	//  ([0x9B3798]) when frame+0 set, world-converted up dot < 0.98
	//  ([0x9BE940]) journals 0xB and zeroes params+0x4C, then zero
	//  angular velocity when params+0x4C > 0 or frame+0x50 set.
	//  Then params+0x08 vec scaled by 20/params+0x50
	//  ([0x9B3BA0]); property 5 clear -> params vec += (0,1,0) *
	//  property 0x12ED; property 0xAB9 set with frame+0 set ->
	//  random params vec {rand*2, params+0x48 + rand*4, rand*2}
	//  ([0x9B363C]/[0x9B355C]); property 0xAB9 clear -> params vec
	//  += property-0x64E vec * 0.1 ([0x9B38F4], property 5 clear) or
	//  * 10 ([0x9B3BA8], property 5 set), frame+0x10 = 1.0 scaled by
	//  0.02 ([0x9B3BCC], property-0x64C property 0 == 0xE) or 0.1
	//  (otherwise, == 1 skips) when Cache+0xCC HasPropertyId hits,
	//  params vec *= frame+0x10, journal 0. Tail: property 1 clear
	//  and frame+0x0C clear -> Cache+0x458 element 5 property 0x191
	//  scales params vec; installs (Handler_672760, Local_672A70)
	//  phase 0 in all exits; Decrease tail.
	static void State_6757F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			if (node)
				Install_48CE10(thread, &Handler_672760, &Local_672050, node);
			done();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto PF = [&](const int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto PW = [&](const int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		Node* const body = node;

		auto install050 = [&]() {
			Install_48CE10(thread, &Handler_672760, &Local_672050, node);
			done();
		};
		auto installA70 = [&]() {
			Install_48CE10(thread, &Handler_672760, &Local_672A70, node);
			done();
		};

		uint32_t propABA = 0, prop12EB = 0;
		Poll86A6A0(node, 0xABA, propABA);
		Poll86A6A0(node, 0x12EB, prop12EB);
		if (propABA == 0 || prop12EB != 0)
		{
			install050();
			return;
		}

		FrameWord(thread, 0x0C) = 0;
		uint32_t t372 = 0, t618 = 0, t619 = 0;
		Poll86A6A0(node, 0x372, t372);
		Poll86A6A0(node, 0x618, t618);
		Poll86A6A0(node, 0x372, t372);
		Poll86A6A0(node, 0x619, t619);
		if (!(*(const float*)&t618 < *(const float*)&t619))
			FrameWord(thread, 0x0C) = 1;

		uint32_t propAB9 = 0, prop1a = 0, prop1b = 0;
		Poll86A6A0(node, 0xAB9, propAB9);
		PollWord_869E80(node, 1, prop1a);
		PollWord_869E80(node, 1, prop1b);
		if (propAB9 != 0 && prop1a != 3 && prop1b != 4)
		{
			if (FrameWord(thread, 0x00) != 0)
			{
				float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f;
				if (tBuiltin)
				{
					tBuiltin->Rand_number(&r1);
					tBuiltin->Rand_number(&r2);
					tBuiltin->Rand_number(&r3);
				}
				Vector4f av(r1 * 3.0f, r2 * 3.0f, r3 * 3.0f, 0.0f);
				RigidSetAngularVelocity(body, av);
			}
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			uint32_t conv[6] = {0, 0, 0, FBits(up.x), FBits(up.y), FBits(up.z)};
			node->ConvertDirectionToWorldSpace((int*)conv);
			FrameFloat(thread, 0x10) = *(const float*)&conv[0];
			FrameFloat(thread, 0x14) = *(const float*)&conv[1];
			FrameFloat(thread, 0x18) = *(const float*)&conv[2];
			Vector4f up2;
			if (tBuiltin)
				tBuiltin->GetUpVector(up2);
			const float dot = FrameFloat(thread, 0x10) * up2.x +
			                  FrameFloat(thread, 0x14) * up2.y +
			                  FrameFloat(thread, 0x18) * up2.z;
			if (dot < 0.98f)
			{
				node->_86B4B0(0xB);
				PF(0x4C) = 0.0f;
			}
			if (PF(0x4C) > 0.0f || FrameWord(thread, 0x50) != 0)
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				RigidSetAngularVelocity(body, zeroVec);
			}
			//  else: native temp68 = 0 path joins the shared tail.
		}

		node->_86B4B0(0);
		{
			const float scale = (PF(0x50) != 0.0f) ? (20.0f / PF(0x50)) : 0.0f;
			PF(0x08) *= scale;
			PF(0x0C) *= scale;
			PF(0x10) *= scale;
		}

		uint32_t t372b = 0, prop5 = 0;
		Poll86A6A0(node, 0x372, t372b);
		PollWord_869E80(node, 5, prop5);
		if (prop5 == 0)
		{
			uint32_t prop12ED = 0;
			Poll86A6A0(node, 0x12ED, prop12ED);
			node->_86B4B0(0);
			const float s = *(const float*)&prop12ED;
			PF(0x08) += 0.0f * s;
			PF(0x0C) += 1.0f * s;
			PF(0x10) += 0.0f * s;
		}

		uint32_t propAB9b = 0;
		Poll86A6A0(node, 0xAB9, propAB9b);
		if (propAB9b != 0 && FrameWord(thread, 0x00) != 0)
		{
			float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&r1);
				tBuiltin->Rand_number(&r2);
				tBuiltin->Rand_number(&r3);
			}
			node->_86B4B0(0);
			const float old48 = PF(0x48);
			PF(0x08) = r2 * 2.0f;
			PF(0x0C) = old48 + r1 * 4.0f;
			PF(0x10) = r3 * 2.0f;
		}
		else
		{
			uint32_t w372 = 0, w5 = 0, w372b = 0, w64E = 0;
			Poll86A6A0(node, 0x372, w372);
			PollWord_869E80(node, 5, w5);
			Poll86A6A0(node, 0x372, w372b);
			Poll86A6A0(node, 0x64E, w64E);
			node->_86B4B0(0);
			const float* const v64E = (const float*)&w64E;
			//  Native adds the property-0x64E vec (3 words at the
			//  temp) scaled by 0.1 (prop5 clear) or 10 (prop5 set);
			//  only the first word survives in the modelled temp.
			const float scale = (w5 != 0) ? 10.0f : 0.1f;
			PF(0x08) += v64E[0] * scale;
			PF(0x0C) += v64E[0] * scale;
			PF(0x10) += v64E[0] * scale;
			FrameFloat(thread, 0x10) = 1.0f;
			uint32_t w372c = 0, w64C = 0;
			Poll86A6A0(node, 0x372, w372c);
			Poll86A6A0(WordNode(w372c), 0x64C, w64C);
			int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (Node* cacheCC = ParamNode(CacheScriptNode, 0xCC))
				cacheCC->HasPropertyId(hasArgs);
			if (hasArgs[0] != 0)
			{
				uint32_t w372d = 0, w64Cd = 0, w0 = 0;
				Poll86A6A0(node, 0x372, w372d);
				Poll86A6A0(WordNode(w372d), 0x64C, w64Cd);
				PollWord_869E80(WordNode(w64Cd), 0, w0);
				if (w0 == 0xE)
				{
					FrameFloat(thread, 0x10) = 0.02f;
				}
				else
				{
					uint32_t w372e = 0, w64Ce = 0, w0b = 0;
					Poll86A6A0(node, 0x372, w372e);
					Poll86A6A0(WordNode(w372e), 0x64C, w64Ce);
					PollWord_869E80(WordNode(w64Ce), 0, w0b);
					if (w0b != 1)
						FrameFloat(thread, 0x10) = 0.1f;
				}
			}
			node->_86B4B0(0);
			const float fscale = FrameFloat(thread, 0x10);
			PF(0x08) *= fscale;
			PF(0x0C) *= fscale;
			PF(0x10) *= fscale;
		}

		//  Tail (0x676477).
		{
			uint32_t prop1d = 0;
			PollWord_869E80(node, 1, prop1d);
			if (prop1d != 0 || FrameWord(thread, 0x0C) != 0)
			{
				installA70();
				return;
			}
			uint32_t w372f = 0;
			Poll86A6A0(node, 0x372, w372f);
			uint32_t w64E2[3] = {0, 0, 0};
			Poll86A6A0(WordNode(w372f), 0x64E, w64E2[0]);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF6);
			Node* const list458 = ParamNode(CacheScriptNode, 0x458);
			const uint32_t elemWord = ListElemFromWord(
				(uint32_t)(uintptr_t)list458,
				(DataType*)GlobalScriptsArray[65], 5);
			uint32_t prop191 = 0;
			Poll86A6A0(WordNode(elemWord), 0x191, prop191);
			node->_86B4B0(0);
			const float s191 = *(const float*)&prop191;
			PF(0x08) *= s191;
			PF(0x0C) *= s191;
			PF(0x10) *= s191;
			(void)w64E2;
		}
		installA70();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Destroyable_Object_Move_Ctrl", "RigidBody", false, true);
		inst->AddMember(0x12e0, nullptr, 0);
		inst->AddMember(0x12e1, nullptr, 0);
		inst->AddMember(0x12e2, nullptr, 0);
		inst->AddMember(0x5f7, nullptr, 0);
		inst->AddMember(0x12e3, (char*)"false", 0);
		inst->AddMember(0x12e4, nullptr, 0);
		inst->AddMember(0x71a, nullptr, 0);
		inst->AddMember(0x12e5, nullptr, 0);
		inst->AddMember(0xa64, nullptr, 0);
		inst->AddMember(0x12e6, nullptr, 0);
		inst->AddMember(0x12e7, nullptr, 0);
		inst->AddMember(0x12e8, (char*)"0.000000", 0);
		inst->AddMember(0x12e9, (char*)"false", 0);
		inst->AddMember(0x12ea, (char*)"false", 0);
		inst->AddMember(0x6fa, (char*)"5", 0);
		inst->AddMember(0x246, (char*)"0.100000", 0);
		inst->AddMember(0x738, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x71b, nullptr, 0);
		inst->AddMember(0x73e, nullptr, 0);
		inst->SetField60(&Handler_6722F0);
		inst->AddMethod(0xc0, &Handler_6722F0, &State_672550);
		inst->AddMethod(0xc1, &Handler_6722F0, &State_672500);
		inst->AddMethod(0x11e, &Handler_672260, &State_672A40);
		inst->AddMethod(0x13a, &Handler_6722F0, &State_672370);
		inst->AddMethod(0x528, &Handler_6722F0, &State_6729D0);
		inst->AddMethod(0x528, &Handler_672760, &State_672800);
		inst->AddMethod(0x529, &Handler_672760, &State_6757F0);
		inst->AddLocal(&Handler_6722F0, tNUMBER);
		inst->AddLocal(&Handler_6722F0, tNUMBER);
		inst->AddLocal(&Handler_6722F0, tNUMBER);
		inst->AddLocal(&Handler_6722F0, tINTEGER);
		inst->AddLocal(&Handler_6722F0, tINTEGER);
		inst->AddLocal(&Handler_672260, nullptr);
		inst->AddLocal(&Handler_672760, tVECTOR);
		inst->AddLocal(&Handler_672760, tTRUTH);
		inst->AddLocal(&Handler_672760, tNUMBER);
		inst->AddLocal(&Local_672A70, tQUATERNION);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672A70, tINTEGER);
		inst->AddLocal(&Local_672A70, tTRUTH);
		inst->AddLocal(&Local_672A70, tVECTOR);
		inst->AddLocal(&Local_672A70, tINTEGER);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672A70, tTRUTH);
		inst->AddLocal(&Local_672A70, tTRUTH);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672A70, tEntity);
		inst->AddLocal(&Local_672A70, tTRUTH);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672A70, tINTEGER);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672A70, tEntity);
		inst->AddLocal(&Local_672A70, tINTEGER);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672A70, tVECTOR);
		inst->AddLocal(&Local_672A70, tINTEGER);
		inst->AddLocal(&Local_672A70, tVECTOR);
		inst->AddLocal(&Local_672A70, tVECTOR);
		inst->AddLocal(&Local_672A70, tNUMBER);
		inst->AddLocal(&Local_672840, tVECTOR);
		inst->AddLocal(&Local_672050, nullptr);
		inst->AddLocal(&Local_671EC0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

Destroyable_Object_Move_Ctrl::Create();
