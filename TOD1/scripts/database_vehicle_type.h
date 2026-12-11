class database_vehicle_type : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_vehicle_type
	//  data script (vehicle type record; its paired state rebuilds
	//  the record's vehicle-part list from the Cache record's parts).
	//  Handler @0x657190 (field_60; thread handler for method
	//  0x53A; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_657190(ScriptThread* thread)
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

	//  Purpose: script-local list builder (@0x657200, cdecl
	//  (thread, 0); sole caller State_657C10 @0x657C48): rebuilds
	//  this record's vehicle-part integer list at params+0xB8
	//  (type GlobalScriptsArray[216] list(integer), [0xA3BB04])
	//  from the part nodes of the Cache record selected by
	//  params+0x0C. Runs when State_657C10 finds the list empty.
	//  node->_86B4B0(0x2B) precedes every operation on the list;
	//  CacheScriptNode->_86B4B0(0xEE), taken after reading Cache
	//  params[0x438], precedes the element fetch:
	//  element = buffer[elemSize65 * params[0x0C]] where
	//  buffer = *(*(cacheListWord+4)+4) and elemSize65 =
	//  *(int*)(GlobalScriptsArray[65]+0x24); a null element
	//  returns straight to the epilogue. Then, while the signed
	//  CommonScriptNode params[0x1B0] bound (re-read after each
	//  push) allows, PerformOperation(9) pushes 0 onto the list
	//  (bound+1 pushes; none when bound < 0). Finally, for each
	//  of the 27 part names below (indices 0..26) in order:
	//  node->_86B4B0(0x2B), element->TriggerScript(0x44, 0x45,
	//  {out, name}) (@86A2B0; the script fills out word 0), then
	//  PerformOperation(0xB) sets list[index] = out; after each
	//  set, a set thread+0x3C saved-callstack word
	//  (HasCallStackRef) returns to the epilogue early.
	//  ListType::PerformOperation takes pointer arrays (repo
	//  convention, bd807ca): op3 gets {&handleWord}, op9 gets
	//  {&value, &handle}, op0xB gets {&index, &value, &handle};
	//  all three are gated on a non-zero handle word port-side
	//  (native passes the handle word value inline and would
	//  dereference a null list). The trigger buffer's out word
	//  is zeroed once before the loop port-side (native leaves
	//  its first-iteration stack slot uninitialized and carries
	//  the previous part's out value into a part whose script
	//  does not fire; the carry-over between iterations is kept).
	static void Helper_657200(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		uint32_t& handleWord = parameters[0xB8 / sizeof(uint32_t)];

		node->_86B4B0(0x2B);
		{
			DataType* list216 = (DataType*)GlobalScriptsArray[216];
			if (list216 && handleWord)
			{
				int* pp[1] = {(int*)&handleWord};
				list216->PerformOperation(3, pp);
			}
		}

		if (!CacheScriptNode || !CacheScriptNode->m_Parameters)
			return;
		const uint32_t cacheListWord =
			CacheScriptNode->m_Parameters[0x438 / sizeof(uint32_t)];
		CacheScriptNode->_86B4B0(0xEE);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65 || !cacheListWord)
			return;
		const int elemSize65 = *(int*)((char*)list65 + 0x24);
		const int index = (int)parameters[0x0C / sizeof(uint32_t)];
		if (cacheListWord < 0x1000000 || elemSize65 == 0 || index < 0)
			return;
		auto* list = (std::vector<char>*)(uintptr_t)cacheListWord;
		const size_t stride = (size_t)elemSize65 * 4;
		if (((size_t)index + 1) * stride > list->size())
			return;
		Node* element = *(Node**)(list->data() + (size_t)index * stride);
		if (!element)
			return;

		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			int bound = (int)CommonScriptNode->m_Parameters[0x1B0 / sizeof(uint32_t)];
			int i = 0;
			if (bound >= 0)
			{
				do
				{
					node->_86B4B0(0x2B);
					{
						DataType* list216 = (DataType*)GlobalScriptsArray[216];
						if (list216 && handleWord)
						{
							int value = 0;
							int* pp[2] = {(int*)(intptr_t)value, (int*)&handleWord};
							list216->PerformOperation(9, pp);
						}
					}
					bound = (int)CommonScriptNode->m_Parameters[0x1B0 / sizeof(uint32_t)];
					++i;
				} while (i <= bound);
			}
		}

		const char* const partNames[27] = {
			"SpecialPivot_01", "SpecialPivot_02", "SpecialPivot_03",
			"SpecialPivot_04", "Window_Side_Left_01", "Window_Side_Right_01",
			"Window_Front", "Door_Back_01", "Door_Back_02",
			"CM_Bumper_Front", "CM_Bumper_Back", "Siren",
			"Light_Head_Right", "Light_Head_Left", "Light_Tail_Right",
			"Light_Tail_Left", "Exhaust_Emitter_01", "Exhaust_Emitter_02",
			"CM_Door_Back_01", "CM_Door_Back_02", "CM_Door_Left_01",
			"CM_Door_Right_01", "CM_EngineHood", "CM_Door_Left_02",
			"CM_Door_Right_02", "Physics_01_ForPlaceholder", "Driver_Player",
		};
		uint32_t trigBuf[2] = {0, 0};
		for (int i = 0; i < 27; ++i)
		{
			node->_86B4B0(0x2B);
			trigBuf[1] = (uint32_t)(uintptr_t)partNames[i];
			if (element->m_ScriptEntity)
				element->TriggerScript(0x44, 0x45, (const uint8_t*)trigBuf);
			{
				DataType* list216 = (DataType*)GlobalScriptsArray[216];
				if (list216 && handleWord)
				{
					int partIndex = i;
					const uint32_t value = trigBuf[0];
					int* pp[3] = {&partIndex, (int*)&value, (int*)&handleWord};
					list216->PerformOperation(0xB, pp);
				}
			}
			if (thread && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: paired state for method 0x53A (@0x657C10, objdump):
	//  when this record's integer list at params+0xB8 (type
	//  GlobalScriptsArray[216] list(integer)) is empty, rebuilds
	//  it from the Cache record's part nodes via Helper_657200;
	//  a non-empty list skips the helper. node->_86B4B0(0x2B)
	//  first; count = *(int*)(params[0xB8]+8) /
	//  *(int*)(GlobalScriptsArray[216]+0x24) (signed idiv);
	//  count == 0 sets CurrentScriptNode = node, calls
	//  Helper_657200(thread, 0), then tail
	//  DecreaseStateMessageCount (@48CD50). The count division
	//  is gated port-side on a non-zero handle word and element
	//  size (native idiv faults on a zero divisor).
	static void State_657C10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x2B);
		const uint32_t handleWord = parameters[0xB8 / sizeof(uint32_t)];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		const int elemSize = list216 ? *(int*)((char*)list216 + 0x24) : 0;
		const int count = (handleWord >= 0x1000000 && elemSize != 0)
			? (int)(((const std::vector<char>*)(uintptr_t)handleWord)->size()
			        / ((size_t)elemSize * 4))
			: 0;
		if (count == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_657200(thread, 0);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_vehicle_type", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x60e, (char*)"0", 0);
		inst->AddMember(0x619, (char*)"700.000000", 0);
		inst->AddMember(0x685, (char*)"250.000000", 0);
		inst->AddMember(0x683, (char*)"500.000000", 0);
		inst->AddMember(0x684, (char*)"10.000000", 0);
		inst->AddMember(0x646, (char*)"5.000000", 0);
		inst->AddMember(0x128, (char*)"15.000000", 0);
		inst->AddMember(0x129, (char*)"0.900000", 0);
		inst->AddMember(0x12a, (char*)"1.400000", 0);
		inst->AddMember(0x65c, (char*)"6.100000", 0);
		inst->AddMember(0x191, (char*)"400.000000", 0);
		inst->AddMember(0x72e, (char*)"0.900000", 0);
		inst->AddMember(0x72f, (char*)"20.000000", 0);
		inst->AddMember(0x730, (char*)"1.050000", 0);
		inst->AddMember(0x731, (char*)"5.000000", 0);
		inst->AddMember(0x732, (char*)"0.400000", 0);
		inst->AddMember(0x733, (char*)"5.000000", 0);
		inst->AddMember(0x71c, (char*)"1.000000", 0);
		inst->AddMember(0x700, (char*)"5.000000", 0);
		inst->AddMember(0x701, (char*)"1.000000", 0);
		inst->AddMember(0x6b4, (char*)"1.000000", 0);
		inst->AddMember(0x6b2, (char*)"1.000000", 0);
		inst->AddMember(0x705, (char*)"1.000000", 0);
		inst->AddMember(0x706, (char*)"1.000000", 0);
		inst->AddMember(0x714, (char*)"1000.000000", 0);
		inst->AddMember(0x7b1, (char*)"12000.000000", 0);
		inst->AddMember(0x1242, (char*)"0", 0);
		inst->AddMember(0x1355, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x7bf, (char*)"2.000000", 0);
		inst->AddMember(0x7bd, (char*)"2.000000", 0);
		inst->AddMember(0x7be, (char*)"2.000000", 0);
		inst->AddMember(0x7b2, (char*)"0.400000", 0);
		inst->AddMember(0x7b3, (char*)"0.150000", 0);
		inst->AddMember(0x7b4, (char*)"4.000000", 0);
		inst->AddMember(0x7b5, (char*)"0.800000", 0);
		inst->AddMember(0x7b6, (char*)"1.000000", 0);
		inst->AddMember(0x7b7, (char*)"2.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.500000", 0);
		inst->AddMember(0x7ba, (char*)"5.000000", 0);
		inst->AddMember(0x7b9, (char*)"2.300000", 0);
		inst->AddMember(0x7bb, (char*)"0.800000", 0);
		inst->AddMember(0x7b0, nullptr, 0);
		inst->AddMember(0x883, (char*)"5", 0);

		//  Method registration in @0x657C60 (observed): 0x53A (thread
		//  @657190, state @657C10).
		inst->AddMethod(0x53a, &Handler_657190, &State_657C10);

		//  Local registration in @0x657C60 (observed): (@657190, null).
		inst->AddLocal(&Handler_657190, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_vehicle_type::Create();