class barrel_respawn_manager : public Scriptbaked
{
public:
	//  Park thread handler @0x495DF0 (field_60; thread handler for method
	//  0x13B; REA observed FUN_00495df0): AdjustStackSize(1) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack size decremented by 1 on the
	//  pop paths, park epilogue (state=1, Sleeping set, scene-time sync,
	//  sleep-until -1).
	static void Handler_495DF0(ScriptThread* thread)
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
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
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

	//  Purpose: VM pair helper @0x62E110 (the @0x44F946 thunk body at
	//  @0x62E115; sibling of Helper_62E140 in bird_root.h, which sets
	//  the Disable bit): clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE), unless the CommonScriptNode parameter
	//  at +0x88 is set. Runs on the pair word built by Handler_495E70's
	//  BODY3 stage (@0x4968BA: pair[0] = element E; pair[1] is an
	//  unwritten stack word this helper never reads); the thread
	//  argument is unused and CurrentScriptNode has already been set
	//  to CommonScriptNode by the caller. Operates on *targetSlot as
	//  a Node*. REA procedure_pseudo_code("0x62E110") timed out on
	//  Ghidra startup (330 s provider deadline), so the semantics
	//  are the objdump-verified VmCall44F946 in init_cache.h, also
	//  modelled as Helper_62E110 in master_control_load_ctrl.h.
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

	//  Purpose: respawn pass over the snapshot lists built by
	//  State_496960. Local proc @0x495E70 (tINTEGER; transition
	//  target stored by State_496960's StoreMethodInformation
	//  pairing @495DF0 -> @495E70): walks the slot-0 index over the
	//  list65 entities (params+0x04); for each entity whose flags
	//  word (E+0x28, m_Flags) has bit 0 (Disable) set, polls script
	//  property 8 (@869E80), recomputes its world position from the
	//  saved list380 position (params+0x08) and the saved list25
	//  orientation (params+0x0C) -- math below -- and applies the
	//  result in three gated stages (SetWorldPos @88E600,
	//  SetWorldOrient @88E660 wrapper, CallPropertySetter(0x2D, 0)
	//  @86A6C0 + Helper_62E110 clearing Disable), then advances to
	//  the next index. Runs once per entry/re-entry of the local.
	//  Jump table @0x496934: state 0 -> AdjustStackSize(1), state=1,
	//  SetSleepTime(1.0f, false), return; 1/2 -> gate pop(2) then
	//  BODY; 3 -> gate pop(3) then BODY2; 4 -> gate pop(4) then
	//  BODY3; 5 -> gate pop(5) then NEXT; 6/7 -> gate pop(7) then
	//  BODY; >7 -> pop exit @0x49691E (DecrementStackSize once +
	//  PopFromCallstack). Every gate first tests [thread+0x3C]
	//  (HasCallStackRef) and only then calls
	//  PopFromStackAndSetCurrent(n): -1 -> pop exit, 1 -> plain RET
	//  @0x496929, anything else falls through to its body.
	//
	//  Math block @0x495FD6-0x49677C (quat components in list25
	//  order x,y,z,w; P = property-8 vec3, B = list380 vec3,
	//  Q = list25 quat):
	//    Qn = Q * (1.0f / sqrt(((Qx^2+Qw^2)+Qz^2)+Qy^2)) [x87 order];
	//    stage A: A = -(conj(Qn) * (P,0)) as quaternions, i.e.
	//      Ax = -(Qnw*Px) + (Pz*Qny - Qnz*Py) (Ay, Az likewise),
	//      Aw = -(Px*Qnx + Pz*Qnz + Py*Qny);
	//    stage B: C = A * Q (raw, unnormalized Q), i.e.
	//      Cx = Aw*Qx + (Qw*Ax + (Ay*Qz - Az*Qy)) (Cy, Cz likewise),
	//      Cw = Aw*Qw - (Ax*Qx + Az*Qz + Ay*Qy);
	//    result vec4 at esp+0x198 = (Cx+Bx, Cy+By, Cz+Bz, unwritten),
	//      passed to Node::SetWorldPos (@88E600, Node.h) on E, which
	//      reads only xyz; Cw lands in a dead stack temp and native
	//      never writes the vec4's fourth word.
	static void Handler_495E70(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		//  Raw list accessors, as in camera_system Helper_4CE0B0:
		//  element size = *(int*)(GlobalScriptsArray[i] type + 0x24);
		//  buffer = *(*(listNode + 4) + 4), element words at
		//  buffer + elemSize * index * 4 bytes.
		auto elemSizeOf = [](int globalIndex) -> int
		{
			return *(int*)((char*)GlobalScriptsArray[globalIndex] + 0x24);
		};
		auto listBufferOf = [](uint32_t listWord) -> char*
		{
			//  Port ListType storage is a std::vector<char>*.
			if (!listWord || listWord < 0x1000000)
				return nullptr;
			auto* list = (std::vector<char>*)(uintptr_t)listWord;
			return list->data();
		};

		int result = 0;
		int index = 0;
		int savedFlags = 0;
		int setterWord = 0;
		int pairWord = 0;
		Node* element = nullptr;
		char* buffer65 = nullptr;
		char* buffer380 = nullptr;
		char* buffer25 = nullptr;
		const float* quatSrc = nullptr;
		const float* posSrc = nullptr;
		int propOut[4] = {0, 0, 0, 0};
		int quatCopy[4] = {0, 0, 0, 0};
		int worldPos[4] = {0, 0, 0, 0};
		float q0 = 0.0f, q1 = 0.0f, q2 = 0.0f, q3 = 0.0f;
		float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
		float p0 = 0.0f, p1 = 0.0f, p2 = 0.0f;
		float lenSq = 0.0f, invLen = 0.0f;
		float qn0 = 0.0f, qn1 = 0.0f, qn2 = 0.0f, qn3 = 0.0f;
		float aX = 0.0f, aY = 0.0f, aZ = 0.0f, aW = 0.0f;
		float cX = 0.0f, cY = 0.0f, cZ = 0.0f, cW = 0.0f;
		float wX = 0.0f, wY = 0.0f, wZ = 0.0f;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		case 3:
			goto GATE3;

		case 4:
			goto GATE4;

		case 5:
			goto GATE5;

		case 6:
		case 7:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(7);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}

		thread->CurrentLocalSlot(0) = 0;

	LOOP_HEAD:
		node->_86B4B0(0);
		{
			uint32_t listNode65 = parameters[0x04 / sizeof(uint32_t)];
			const int count = (listNode65 >= 0x1000000 && elemSizeOf(65) != 0)
				? (int)(((const std::vector<char>*)(uintptr_t)listNode65)->size()
				        / ((size_t)elemSizeOf(65) * 4))
				: 0;
			if (thread->CurrentLocalSlot(0) > count - 1)
				goto END;
		}
		node->_86B4B0(0);

		index = thread->CurrentLocalSlot(0);
		buffer65 = listBufferOf(parameters[0x04 / sizeof(uint32_t)]);
		element = *(Node**)(buffer65 + elemSizeOf(65) * index * 4);
		if (!element)
			goto NEXT;
		savedFlags = (int)(element->m_Flags.m_Flags & 0xFFF);
		if ((savedFlags & 1) == 0)
			goto NEXT;

		node->_86B4B0(0);
		node->_86B4B0(1);
		node->_86B4B0(2);
		node->_86B4B0(0);
		//  @869E80 thunk: E->m_ScriptEntity->Script->
		//  GetEntityPropertyValue(E, 8, out), null-guarded as in
		//  character_sentry_ai.h property polls.
		propOut[0] = propOut[1] = propOut[2] = propOut[3] = 0;
		if (element->m_ScriptEntity && element->m_ScriptEntity->Script)
			element->m_ScriptEntity->Script->PollPropertyWord_869E80(element, 8, propOut);

		//  Native ebp becomes the slot-0 index re-read after the poll.
		index = thread->CurrentLocalSlot(0);
		buffer25 = listBufferOf(parameters[0x0C / sizeof(uint32_t)]);
		quatSrc = (const float*)(buffer25 + elemSizeOf(25) * index * 4);
		q0 = quatSrc[0];
		q1 = quatSrc[1];
		q2 = quatSrc[2];
		q3 = quatSrc[3];
		buffer380 = listBufferOf(parameters[0x08 / sizeof(uint32_t)]);
		posSrc = (const float*)(buffer380 + elemSizeOf(380) * index * 4);
		b0 = posSrc[0];
		b1 = posSrc[1];
		b2 = posSrc[2];
		p0 = *(float*)&propOut[0];
		p1 = *(float*)&propOut[1];
		p2 = *(float*)&propOut[2];

		lenSq = ((q0 * q0 + q3 * q3) + q2 * q2) + q1 * q1;
		invLen = 1.0f / sqrtf(lenSq);
		qn0 = q0 * invLen;
		qn1 = q1 * invLen;
		qn2 = q2 * invLen;
		qn3 = q3 * invLen;

		aX = -(qn3 * p0) + (p2 * qn1 - qn2 * p1);
		aY = -(qn3 * p1) + (p0 * qn2 - p2 * qn0);
		aZ = -(qn3 * p2) + (p1 * qn0 - p0 * qn1);
		aW = 0.0f - ((p0 * qn0 + p2 * qn2) + p1 * qn1);

		cX = aW * q0 + (q3 * aX + (aY * q2 - aZ * q1));
		cY = aW * q1 + (q3 * aY + (aZ * q0 - aX * q2));
		cZ = aW * q2 + (q3 * aZ + (aX * q1 - aY * q0));
		cW = aW * q3 - ((aX * q0 + aZ * q2) + aY * q1);
		(void)cW;

		wX = cX + b0;
		wY = cY + b1;
		wZ = cZ + b2;
		worldPos[0] = *(int*)&wX;
		worldPos[1] = *(int*)&wY;
		worldPos[2] = *(int*)&wZ;
		worldPos[3] = 0;
		element->SetWorldPos(worldPos);

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		node->_86B4B0(0);
		node->_86B4B0(2);
		index = thread->CurrentLocalSlot(0);
		buffer25 = listBufferOf(parameters[0x0C / sizeof(uint32_t)]);
		quatSrc = (const float*)(buffer25 + elemSizeOf(25) * index * 4);
		for (int i = 0; i < 4; ++i)
			quatCopy[i] = *(const int*)&quatSrc[i];
		buffer65 = listBufferOf(parameters[0x04 / sizeof(uint32_t)]);
		element = *(Node**)(buffer65 + elemSizeOf(65) * index * 4);
		if (element)
			element->SetWorldOrient(*reinterpret_cast<Orientation*>(quatCopy));

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		node->_86B4B0(0);
		setterWord = 0;
		index = thread->CurrentLocalSlot(0);
		buffer65 = listBufferOf(parameters[0x04 / sizeof(uint32_t)]);
		element = *(Node**)(buffer65 + elemSizeOf(65) * index * 4);
		if (element)
			element->CallPropertySetter(0x2D, &setterWord);
		node->_86B4B0(0);
		index = thread->CurrentLocalSlot(0);
		buffer65 = listBufferOf(parameters[0x04 / sizeof(uint32_t)]);
		element = *(Node**)(buffer65 + elemSizeOf(65) * index * 4);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		pairWord = (int)(uintptr_t)element;
		Helper_62E110(thread, &pairWord);

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	NEXT:
		thread->CurrentLocalSlot(0)++;
		goto LOOP_HEAD;

	END:
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetSleepTime(1.0f, false);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
		return;
	}

	//  Paired state handler for method 0x13B (@0x496960, objdump):
	//  clears three lists via PerformOperation(3) on
	//  GlobalScriptsArray[65]/[380]/[25] keyed by params+0x04/+0x08/+0x0C
	//  (each preceded by _86B4B0(0/1/2)), then walks the node's
	//  m_FirstChild/m_NextSibling chain in local slot 0: children passing
	//  HasPropertyId(Cache params[0xD4] != 0) and HasPropertyId(3) are
	//  pushed via PerformOperation(9) -- {child, params+0x04} to list 65,
	//  {worldpos xyz, params+0x08} (@88CA80 GetWorldPos) to list 380,
	//  {world orient quat, params+0x0C} (@88CAE0 GetWorldOrient) to
	//  list 25 -- gated on thread+0x3C after the 2nd/3rd pushes. Ends
	//  with StoreMethodInformation(@48CE10: field_4=0) pairing @495DF0 ->
	//  @495E70, then DecreaseStateMessageCount. Registered as method
	//  0x13B in Create() below, now that Handler_495E70 is ported.
	static void State_496960(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		DataType* list380 = (DataType*)GlobalScriptsArray[380];
		DataType* list25 = (DataType*)GlobalScriptsArray[25];

		//  Native @0x496991/@0x4969B3/@0x4969D5 stores each list
		//  handle word on the stack and passes its address to
		//  PerformOperation(3); repo ListType::PerformOperation
		//  dereferences p[0], so the params array must hold
		//  &word (see init_cache/master_control precedent).
		//  Passing &v directly made p[0] the handle itself and
		//  dereferenced it as a list pointer.
		node->_86B4B0(0);
		{
			int* pp[1] = {(int*)&parameters[0x04 / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		node->_86B4B0(1);
		{
			int* pp[1] = {(int*)&parameters[0x08 / sizeof(uint32_t)]};
			if (list380)
				list380->PerformOperation(3, pp);
		}
		node->_86B4B0(2);
		{
			int* pp[1] = {(int*)&parameters[0x0C / sizeof(uint32_t)]};
			if (list25)
				list25->PerformOperation(3, pp);
		}

		Node* child = node->m_FirstChild;
		thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		while (child)
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0xD4 / sizeof(uint32_t)]};
			child->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				int ga2[2] = {0, 3};
				child->HasPropertyId(ga2);
				if (ga2[0] != 0)
				{
					//  Native op9 buffer: element words then a pointer
					//  to the list-handle word at params[elemSize]
					//  (repo ListType case 9 reads the handle word at p[1];
					//  handle slots at byte offsets 0x04/0x08/0x0C).
					node->_86B4B0(0);
					int* buf65[2] = {(int*)(uintptr_t)child, (int*)&parameters[0x04 / sizeof(uint32_t)]};
					if (list65)
						list65->PerformOperation(9, buf65);

					node->_86B4B0(1);
					{
						//  Native @0x496AC4: GetWorldPos (@0x88CA80)
						//  into the buffer, then list380 (vector)
						//  op9 push {pos.x, pos.y, pos.z, &handle}.
						Vector4f pos;
						child->GetWorldPos(pos);
						int buf380[4] = {*(const int*)&pos.x,
						                 (int)&parameters[0x08 / sizeof(uint32_t)],
						                 *(const int*)&pos.y, *(const int*)&pos.z};
						if (list380)
							list380->PerformOperation(9, buf380);
					}

					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}

					node->_86B4B0(2);
					{
						//  Native @0x496B2E: GetWorldOrient
						//  (@0x88CAE0) into the buffer, then list25
						//  (quaternion) op9 push {quat[0..3], &handle}.
						int orientBuf[4] = {0, 0, 0, 0};
						child->GetWorldOrient(orientBuf);
						int buf25[5] = {orientBuf[0],
						                (int)&parameters[0x0C / sizeof(uint32_t)],
						                orientBuf[1], orientBuf[2], orientBuf[3]};
						if (list25)
							list25->PerformOperation(9, buf25);
					}

					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}

			child = child->m_NextSibling;
			thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		}

		thread->StoreMethodInformation(&Handler_495DF0, 0, &Handler_495E70,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("barrel_respawn_manager"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("barrel_respawn_manager", "Node", false, true);

		//  *(inst+0x60) = FUN_00495DF0 (REA @0x496B90, observed).
		inst->SetField60(&Handler_495DF0);

		inst->AddMember(0x132d, nullptr, 0);
		inst->AddMember(0x132e, nullptr, 0);
		inst->AddMember(0x132f, nullptr, 0);
		inst->AddMember(0x1330, (char*)"0", 0);

		//  Method registration in @0x496B90 (observed): 0x13B (thread
		//  @495DF0, state @496960).
		//  Local registrations in @0x496B90 (observed): (@495DF0, tEntity),
		//  (@495E70, tINTEGER).
		inst->AddMethod(0x13b, &Handler_495DF0, &State_496960);
		inst->AddLocal(&Handler_495DF0, tEntity);
		inst->AddLocal(&Handler_495E70, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

barrel_respawn_manager::Create();
