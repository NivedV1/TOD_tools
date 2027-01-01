class database_weapon_subtype : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_weapon_subtype
	//  data script (weapon subtype record; its paired state accumulates
	//  parent weapon properties into the record). Handler @0x6580F0
	//  (field_60; thread handler for method 0x13A; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 pop via @48E8F0(2),
	//  stack size decremented by 1 on the pop paths, park epilogue.
	static void Handler_6580F0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x658170, objdump):
	//  accumulates this record's parent weapon properties
	//  (@86A6A0 polls on m_Parent) onto its stored base values into
	//  effective parameter fields, each journaled _86B4B0(id) between
	//  poll and store; property 0 (@869E80) seeds params+0x18, the
	//  0x1DD poll lands in local slot 0. Tail: re-polls property 0 --
	//  value 6 or params+0x1C == 0x11 ends early -- else resolves
	//  "BulletManager", stores it at params+0x98 (_86B4B0(0x20)), and
	//  CallPropertySetter(0x1A1, &slotValue) (@86A6C0) on it with the
	//  slot-0 accumulated value. Ends DecreaseStateMessageCount.
	//  (Null guards on the parent chain are port-side.)
	static void State_658170(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;

		auto pollF = [&](int propertyId) -> float
		{
			float value = 0.0f;
			parent->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&value);
			return value;
		};
		auto pollI = [&](int propertyId) -> int
		{
			int value = 0;
			parent->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&value);
			return value;
		};
		auto poll0 = [&]() -> int
		{
			int value = 0;
			if (parent->m_ScriptEntity && parent->m_ScriptEntity->Script)
				parent->m_ScriptEntity->Script->PollPropertyWord_869E80(parent, 0, &value);
			return value;
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		{
			const int prop0 = poll0();
			node->_86B4B0(0);
			parameters[0x18 / sizeof(uint32_t)] = (uint32_t)prop0;
		}

		struct Accum { int journal; int dest; int src; int prop; };
		const Accum accumF[] = {
			{0xC, 0x48, 0xD0, 0x1152}, {0xD, 0x4C, 0xD4, 0x111F},
			{0xE, 0x50, 0xD8, 0x1153}, {0xF, 0x54, 0xDC, 0xF5D},
			{0x10, 0x58, 0xE0, 0xC7C}, {0x11, 0x5C, 0xE4, 0xA2C},
		};
		for (const Accum& a : accumF)
		{
			const float value = pollF(a.prop);
			node->_86B4B0(a.journal);
			paramF(a.dest) = paramF(a.src) + value;
		}

		float slotValue = paramF(0xE8) + pollF(0x1DD);
		thread->CurrentLocalSlot(0) = *(int*)&slotValue;

		const Accum accumF2[] = {
			{0x12, 0x60, 0xF0, 0x1253}, {0x13, 0x64, 0xF4, 0x1254},
			{0x14, 0x68, 0x15C, 0xAEE}, {0x15, 0x6C, 0x160, 0xAF0},
			{3, 0x24, 0xA8, 0x78},
		};
		for (const Accum& a : accumF2)
		{
			const float value = pollF(a.prop);
			node->_86B4B0(a.journal);
			paramF(a.dest) = paramF(a.src) + value;
		}

		const Accum accumI[] = {
			{4, 0x28, 0xAC, 0x1134}, {5, 0x2C, 0xB0, 0xA76},
		};
		for (const Accum& a : accumI)
		{
			const int value = pollI(a.prop);
			node->_86B4B0(a.journal);
			parameters[a.dest / sizeof(uint32_t)] =
				parameters[a.src / sizeof(uint32_t)] + (uint32_t)value;
		}

		const Accum accumF3b[] = {
			{6, 0x30, 0xB4, 0x114C}, {7, 0x34, 0xB8, 0x114D},
			{8, 0x38, 0xBC, 0x114E}, {9, 0x3C, 0xC0, 0x115B},
			{0x19, 0x7C, 0xFC, 0x1255}, {0x18, 0x78, 0x100, 0x1256},
			{0x1A, 0x80, 0x104, 0x1257}, {0x1B, 0x84, 0x108, 0x112C},
			{0x1C, 0x88, 0x10C, 0x1258}, {0x1D, 0x8C, 0x110, 0x1130},
			{0x1E, 0x90, 0x114, 0x1259}, {0x1F, 0x94, 0x118, 0x125A},
		};
		for (const Accum& a : accumF3b)
		{
			const float value = pollF(a.prop);
			node->_86B4B0(a.journal);
			paramF(a.dest) = paramF(a.src) + value;
		}
		{
			const float v1 = pollF(0x1236);
			node->_86B4B0(0xA);
			paramF(0x40) = paramF(0xC4) + v1;
			const float v2 = pollF(0x1238);
			node->_86B4B0(0xB);
			paramF(0x44) = paramF(0xC8) + v2;
		}
		{
			const int v1 = pollI(0x1242);
			node->_86B4B0(0x21);
			parameters[0x9C / sizeof(uint32_t)] =
				parameters[0x138 / sizeof(uint32_t)] + (uint32_t)v1;
			const int v2 = pollI(0x1355);
			node->_86B4B0(0x22);
			parameters[0xA0 / sizeof(uint32_t)] =
				parameters[0x13C / sizeof(uint32_t)] + (uint32_t)v2;
		}

		if (poll0() != 6 && parameters[0x1C / sizeof(uint32_t)] != 0x11)
		{
			int args[2] = {0, (int)"BulletManager"};
			node->FindNode_Impl(args);
			node->_86B4B0(0x20);
			parameters[0x98 / sizeof(uint32_t)] = (uint32_t)args[0];
			if (!thread->HasCallStackRef() && args[0] != 0)
			{
				float value = *(float*)&thread->CurrentLocalSlot(0);
				((Node*)(uintptr_t)(uint32_t)args[0])->CallPropertySetter(0x1A1, &value);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_weapon_subtype", "Node", false, false);
		
		inst->AddMember(0x1252, nullptr, 0);
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x78, nullptr, 0);
		inst->AddMember(0x1134, nullptr, 0);
		inst->AddMember(0xa76, nullptr, 0);
		inst->AddMember(0x114c, nullptr, 0);
		inst->AddMember(0x114d, nullptr, 0);
		inst->AddMember(0x114e, nullptr, 0);
		inst->AddMember(0x115b, nullptr, 0);
		inst->AddMember(0x1236, nullptr, 0);
		inst->AddMember(0x1238, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1253, nullptr, 0);
		inst->AddMember(0x1254, nullptr, 0);
		inst->AddMember(0xaee, nullptr, 0);
		inst->AddMember(0xaf0, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1237, (char*)"true", 0);
		inst->AddMember(0x1256, nullptr, 0);
		inst->AddMember(0x1255, nullptr, 0);
		inst->AddMember(0x1257, nullptr, 0);
		inst->AddMember(0x112c, nullptr, 0);
		inst->AddMember(0x1258, nullptr, 0);
		inst->AddMember(0x1130, nullptr, 0);
		inst->AddMember(0x1259, nullptr, 0);
		inst->AddMember(0x125a, nullptr, 0);
		inst->AddMember(0xbcd, nullptr, 0);
		inst->AddMember(0x1242, nullptr, 0);
		inst->AddMember(0x1355, nullptr, 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x1356, (char*)"0.000000", 0);
		inst->AddMember(0x1357, (char*)"0", 0);
		inst->AddMember(0x1358, (char*)"0", 0);
		inst->AddMember(0x1359, nullptr, 0);
		inst->AddMember(0x135a, nullptr, 0);
		inst->AddMember(0x135b, nullptr, 0);
		inst->AddMember(0x135c, nullptr, 0);
		inst->AddMember(0x135d, (char*)"0.000000", 0);
		inst->AddMember(0x135e, (char*)"1.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x135f, (char*)"0.000000", 0);
		inst->AddMember(0x1360, (char*)"0.000000", 0);
		inst->AddMember(0x1361, (char*)"0.000000", 0);
		inst->AddMember(0x1362, (char*)"0.000000", 0);
		inst->AddMember(0x1363, (char*)"0.000000", 0);
		inst->AddMember(0x1364, (char*)"0.000000", 0);
		inst->AddMember(0x1365, (char*)"0.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1366, (char*)"0.000000", 0);
		inst->AddMember(0x1367, (char*)"0.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1368, (char*)"0.000000", 0);
		inst->AddMember(0x1369, (char*)"0.000000", 0);
		inst->AddMember(0x136a, (char*)"0.000000", 0);
		inst->AddMember(0x136b, nullptr, 0);
		inst->AddMember(0x136c, nullptr, 0);
		inst->AddMember(0x136d, nullptr, 0);
		inst->AddMember(0x136e, nullptr, 0);
		inst->AddMember(0x136f, nullptr, 0);
		inst->AddMember(0xaf2, (char*)"false", 0);
		inst->AddMember(0x1235, (char*)"false", 0);
		inst->AddMember(0xd5a, (char*)"false", 0);
		inst->AddMember(0x10fa, (char*)"false", 0);
		inst->AddMember(0xd5b, (char*)"false", 0);
		inst->AddMember(0x1370, (char*)"false", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x1371, (char*)"0", 0);
		inst->AddMember(0x1372, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0xab, nullptr, 0);
		inst->AddMember(0x1243, (char*)"0.500000", 0);
		inst->AddMember(0x1244, (char*)"2.000000", 0);
		inst->AddMember(0x1245, (char*)"0.250000", 0);
		inst->AddMember(0x1246, (char*)"1.000000", 0);
		inst->AddMember(0xaed, nullptr, 0);
		inst->AddMember(0x1373, (char*)"0.000000", 0);
		inst->AddMember(0x1374, (char*)"0.000000", 0);
		inst->AddMember(0x291, (char*)"1", 0);
		inst->AddMember(0xb3, nullptr, 0);
		inst->AddMember(0x10f4, (char*)"0", 0);
		//  *(inst+0x60) = FUN_006580F0 (objdump @0x6587A0, observed).
		inst->SetField60(&Handler_6580F0);

		//  Method registration in @0x6587A0 (observed): 0x13A (thread
		//  @6580F0, state @658170).
		inst->AddMethod(0x13a, &Handler_6580F0, &State_658170);

		//  Local registration in @0x6587A0 (observed): (@6580F0, tNUMBER)
		//  (DAT_00A3CEC0 = tNUMBER).
		inst->AddLocal(&Handler_6580F0, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_weapon_subtype::Create();