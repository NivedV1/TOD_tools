class database_vehicle_subtype : public Scriptbaked
{
public:
	//  Purpose: database_vehicle_subtype native script class
	//  (ctor @0x656EC0; parent Node; field_60 @0x656B30).
	//  A vehicle-subtype data record: 31 members, 1 method
	//  (0x13A), 5 NUMBER locals, 2 distinct bodies. Its only
	//  state recomputes the subtype's derived float/int member
	//  block (params+0x50..+0x80 and locals slot0..4) from the
	//  current node's script-entity properties.
	//
	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out). Out is
	//  zeroed first (database_mission_specific PollWord_86A6A0
	//  precedent; native passes &temp on the stack).
	static void PollWord_86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: park thread handler for database_vehicle_subtype
	//  (@0x656B30, field_60 / thread handler for method 0x13A;
	//  objdump): state 0 AdjustStackSize(5) @48E6A0 for the five
	//  NUMBER locals then parks; states 1/2 pop via @48E8F0(2)
	//  when a saved callstack ref exists (-1 release via
	//  DecrementStackSize x5 + PopFromCallstack @48E470, 1 resume
	//  return, otherwise park); any other state releases the
	//  same way. Park epilogue: state=1, Sleeping set /
	//  SleepRealTime cleared, scene time read @48CD00, sleep
	//  until -1 (database_pedestrian_group Handler_64A580 shape,
	//  sized 5).
	static void Handler_656B30(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					for (int i = 0; i < 5; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x656BB0,
	//  objdump): recompute this vehicle-subtype record's
	//  derived block from the current node's script-entity
	//  properties (node = CurrentScriptNode; its params are the
	//  record). For each of properties 0x128, 0x129, 0x12A,
	//  0x65C, 0x191, 0x72E, 0x72F, 0x730, 0x731, 0x732, 0x733
	//  (journalled 0x12..0x1C on the current node in order):
	//  params+0x50 = params+0x08 + poll(0x128),
	//  +0x54 = +0x0C + poll(0x129), +0x58 = +0x10 + poll(0x12A),
	//  +0x5C = +0x14 + poll(0x65C), +0x60 = +0x18 + poll(0x191),
	//  +0x64 = +0x1C + poll(0x72E), +0x68 = +0x20 + poll(0x72F),
	//  +0x6C = +0x24 + poll(0x730), +0x70 = +0x70 + poll(0x731)
	//  (native self-add, not params+0x28), +0x74 = +0x2C +
	//  poll(0x732), +0x78 = +0x30 + poll(0x733). Then locals:
	//  slot0(float) = poll(0x71C) - params+0x34,
	//  slot1 = params+0x38 + poll(0x700), slot2 = params+0x3C +
	//  poll(0x701), slot3 = params+0x44 + poll(0x6B2),
	//  slot4 = params+0x40 + poll(0x6B4). Finally (journalled
	//  0x1D, 0x1E): params+0x7C = params+0x48 + poll(0x1242) and
	//  params+0x80 = params+0x4C + poll(0x1355) as integer adds.
	//  Ends DecreaseStateMessageCount @48CD50 on the thread
	//  argument (ebp). Null guards are port-side.
	static void State_656BB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		uint32_t poll = 0;

		PollWord_86A6A0(node, 0x128, poll);
		node->_86B4B0(0x12);
		paramF(0x50) = paramF(0x08) + *(float*)&poll;

		PollWord_86A6A0(node, 0x129, poll);
		node->_86B4B0(0x13);
		paramF(0x54) = paramF(0x0C) + *(float*)&poll;

		PollWord_86A6A0(node, 0x12a, poll);
		node->_86B4B0(0x14);
		paramF(0x58) = paramF(0x10) + *(float*)&poll;

		PollWord_86A6A0(node, 0x65c, poll);
		node->_86B4B0(0x15);
		paramF(0x5c) = paramF(0x14) + *(float*)&poll;

		PollWord_86A6A0(node, 0x191, poll);
		node->_86B4B0(0x16);
		paramF(0x60) = paramF(0x18) + *(float*)&poll;

		PollWord_86A6A0(node, 0x72e, poll);
		node->_86B4B0(0x17);
		paramF(0x64) = paramF(0x1c) + *(float*)&poll;

		PollWord_86A6A0(node, 0x72f, poll);
		node->_86B4B0(0x18);
		paramF(0x68) = paramF(0x20) + *(float*)&poll;

		PollWord_86A6A0(node, 0x730, poll);
		node->_86B4B0(0x19);
		paramF(0x6c) = paramF(0x24) + *(float*)&poll;

		PollWord_86A6A0(node, 0x731, poll);
		node->_86B4B0(0x1a);
		paramF(0x70) = paramF(0x70) + *(float*)&poll;

		PollWord_86A6A0(node, 0x732, poll);
		node->_86B4B0(0x1b);
		paramF(0x74) = paramF(0x2c) + *(float*)&poll;

		PollWord_86A6A0(node, 0x733, poll);
		node->_86B4B0(0x1c);
		paramF(0x78) = paramF(0x30) + *(float*)&poll;

		PollWord_86A6A0(node, 0x71c, poll);
		slotF(0) = *(float*)&poll - paramF(0x34);

		PollWord_86A6A0(node, 0x700, poll);
		slotF(1) = paramF(0x38) + *(float*)&poll;

		PollWord_86A6A0(node, 0x701, poll);
		slotF(2) = paramF(0x3c) + *(float*)&poll;

		PollWord_86A6A0(node, 0x6b2, poll);
		slotF(3) = paramF(0x44) + *(float*)&poll;

		PollWord_86A6A0(node, 0x6b4, poll);
		slotF(4) = paramF(0x40) + *(float*)&poll;

		PollWord_86A6A0(node, 0x1242, poll);
		node->_86B4B0(0x1d);
		parameters[0x7c / sizeof(uint32_t)] =
			parameters[0x48 / sizeof(uint32_t)] + poll;

		PollWord_86A6A0(node, 0x1355, poll);
		node->_86B4B0(0x1e);
		parameters[0x80 / sizeof(uint32_t)] =
			parameters[0x4c / sizeof(uint32_t)] + poll;

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_vehicle_subtype", "Node", false, false);
		inst->AddMember(0x1375, nullptr, 0);
		inst->AddMember(0x1376, nullptr, 0);
		inst->AddMember(0x1377, nullptr, 0);
		inst->AddMember(0x1378, nullptr, 0);
		inst->AddMember(0x1379, nullptr, 0);
		inst->AddMember(0x137a, nullptr, 0);
		inst->AddMember(0x137b, nullptr, 0);
		inst->AddMember(0x137c, nullptr, 0);
		inst->AddMember(0x137d, nullptr, 0);
		inst->AddMember(0x137e, nullptr, 0);
		inst->AddMember(0x137f, nullptr, 0);
		inst->AddMember(0x1380, nullptr, 0);
		inst->AddMember(0x1381, (char*)"5.000000", 0);
		inst->AddMember(0x1382, (char*)"1.000000", 0);
		inst->AddMember(0x1383, (char*)"1.000000", 0);
		inst->AddMember(0x1384, (char*)"1.000000", 0);
		inst->AddMember(0x1371, (char*)"0", 0);
		inst->AddMember(0x1372, (char*)"0", 0);
		inst->AddMember(0x128, nullptr, 0);
		inst->AddMember(0x129, nullptr, 0);
		inst->AddMember(0x12a, nullptr, 0);
		inst->AddMember(0x65c, nullptr, 0);
		inst->AddMember(0x191, nullptr, 0);
		inst->AddMember(0x72e, nullptr, 0);
		inst->AddMember(0x72f, nullptr, 0);
		inst->AddMember(0x730, nullptr, 0);
		inst->AddMember(0x731, nullptr, 0);
		inst->AddMember(0x732, nullptr, 0);
		inst->AddMember(0x733, nullptr, 0);
		inst->AddMember(0x1242, nullptr, 0);
		inst->AddMember(0x1355, nullptr, 0);
		inst->SetField60(&Handler_656B30);
		inst->AddMethod(0x13a, &Handler_656B30, &State_656BB0);
		inst->AddLocal(&Handler_656B30, tNUMBER);
		inst->AddLocal(&Handler_656B30, tNUMBER);
		inst->AddLocal(&Handler_656B30, tNUMBER);
		inst->AddLocal(&Handler_656B30, tNUMBER);
		inst->AddLocal(&Handler_656B30, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

database_vehicle_subtype::Create();
