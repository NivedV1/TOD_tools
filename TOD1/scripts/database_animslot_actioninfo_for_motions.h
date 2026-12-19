class database_animslot_actioninfo_for_motions : public Scriptbaked
{
public:
	//  Purpose: native @0x630590 name resolver (pair = {out, name1,
	//  node, name2, suffix}): when node is set, find name1 under it,
	//  then name2 under that result, and when suffix is non-empty find
	//  it under the second result. Stores the resolved node in pair[0].
	//  Each Find bails when the thread gains a saved callstack.
	static void NameResolve_630590(ScriptThread* thread, int* pair)
	{
		if (!pair)
			return;
		int result = 0;
		if (pair[2] != 0)
		{
			int args[2] = { 0, pair[1] };
			((Node*)(uintptr_t)(uint32_t)pair[2])->FindNode_Impl(args);
			if (thread->HasCallStackRef())
				return;
			result = args[0];
			if (result != 0)
			{
				int args2[2] = { 0, pair[3] };
				((Node*)(uintptr_t)(uint32_t)result)->FindNode_Impl(args2);
				if (thread->HasCallStackRef())
					return;
				result = args2[0];
				if (result != 0)
				{
					const char* const suffix = (const char*)(uintptr_t)(uint32_t)pair[4];
					if (suffix && suffix[0] != '\0')
					{
						int args3[2] = { 0, pair[4] };
						((Node*)(uintptr_t)(uint32_t)result)->FindNode_Impl(args3);
						if (thread->HasCallStackRef())
							return;
						result = args3[0];
					}
				}
			}
		}
		pair[0] = result;
	}

	//  Purpose: shared animslot parameter mirror (@0x6306D0; real
	//  body in TOD-GOG.exe, 0x6306D0..0x631539): called by
	//  State_640A40 with (thread, &pair{node,...}) under
	//  CommonAnimSlotScriptNode. It journals CurrentScriptNode
	//  (@86B4B0), stores pair[0] into CurrentScriptNode params+0x4,
	//  re-runs the CommonScriptNode entry scripts on that node
	//  (@86A2B0, ids 0x47/0x62), mirrors the slot's per-weapon flag
	//  words into its ActionAnimInfoList entries (@631560.. setters),
	//  then for each entry resolves the animation folder hierarchy
	//  through the @630590 name resolver and fills the ActionAnimList
	//  entries (@6317A0.. accessors).
	static void VmCall_6306D0(ScriptThread* thread, int* arg)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters || !arg)
			return;
		uint32_t* const params = cur->m_Parameters;
		MotionAnimSlot* const slot = (MotionAnimSlot*)(uintptr_t)params[1];
		auto saved = [&]() { return thread && thread->HasCallStackRef(); };
		auto entryCount = [&]() -> int
		{
			return (CommonScriptNode && CommonScriptNode->m_Parameters)
				? (int)CommonScriptNode->m_Parameters[0x268 / sizeof(uint32_t)] : 0;
		};

		cur->_86B4B0(0);
		params[1] = (uint32_t)(uintptr_t)arg[0];

		for (int i = 0; i < entryCount(); ++i)
		{
			slot->TriggerScript(0x47, 0x62, nullptr);
			if (saved()) return;
			slot->TriggerScript(0x48, 99, nullptr);
			if (saved()) return;
		}

		ScriptThread::CurrentScriptNode = cur;
		if (!slot) return;

		//  Weapon-class names by ActionAnimList index (0x9C04A8 =
		//  "Gun", 0x9C0494 = "Dual", rodata).
		static const char* const kWeaponClass[7] = {
			"Melee", "Gun", "AutoLong", "Dual", "HandGrenade", "Shield", "Mariachi" };
		for (int k = 0; k < 7; ++k)
		{
			slot->SetCurrAnimListIndex((char)k);
			slot->SetActionAnimListWeaponClass(kWeaponClass[k]);
			if (saved()) return;
		}

		//  Mirror one weapon class's flag fields into the info-list entry.
		auto setInfo = [&](int index,
		                   ePassiveActionAnimType passive, eAimActionAnimType aim,
		                   eShootActionAnimType shoot, eDefaultAnimDictType def,
		                   eDefaultAnimDictType shootAim, bool aimAllowed, bool aimHighLow)
		{
			if (index < 0 || index >= slot->GetActionAnimInfoListCount())
				return;
			slot->SetCurrAnimInfoListIndex((char)index);
			slot->SetActionAnimInfoListPassiveAnimType(passive);
			slot->SetActionAnimInfoListAimAnimType(aim);
			slot->SetActionAnimInfoListShootAnimType(shoot);
			slot->SetActionAnimInfoListDefaultAnimDict(def);
			slot->SetActionAnimInfoListShootAndAimDict((eShootActionAnimType)shootAim);
			slot->SetActionAnimInfoListAimAllowed(aimAllowed);
			slot->SetActionAnimInfoListAimHighLow(aimHighLow);
		};

		setInfo(0, slot->GetMeleePassiveAnimType(), slot->GetMeleeAimAnimType(),
		        slot->GetMeleeShootAnimType(), slot->GetMeleeDefaultAnimDict(),
		        slot->GetMeleeShootAndAimDict(), slot->MeleeAimAllowed(), slot->MeleeAimHighLow());
		setInfo(1, slot->GetGunPassiveAnimType(), slot->GetGunAimAnimType(),
		        slot->GetGunShootAnimType(), slot->GetGunDefaultAnimDict(),
		        slot->GetGunShootAndAimDict(), slot->GunAimAllowed(), slot->GunAimHighLow());
		setInfo(2, slot->GetAutoLongPassiveAnimType(), slot->GetAutoLongAimAnimType(),
		        slot->GetAutoLongShootAnimType(), slot->GetAutoLongDefaultAnimDict(),
		        slot->GetAutoLongShootAndAimDict(), slot->AutoLongAimAllowed(), slot->AutoLongAimHighLow());
		setInfo(3, slot->GetDualPassiveAnimType(), slot->GetDualAimAnimType(),
		        slot->GetDualShootAnimType(), slot->GetDualDefaultAnimDict(),
		        slot->GetDualShootAndAimDict(), slot->DualAimAllowed(), slot->DualAimHighLow());
		setInfo(4, slot->GetThrowablePassiveAnimType(), slot->GetThrowableAimAnimType(),
		        slot->GetThrowableShootAnimType(), slot->GetThrowableDefaultAnimDict(),
		        slot->GetThrowableShootAndAimDict(), slot->ThrowableAimAllowed(), slot->ThrowableAimHighLow());
		setInfo(5, slot->GetShieldPassiveAnimType(), slot->GetShieldAimAnimType(),
		        slot->GetShieldShootAnimType(), slot->GetShieldDefaultAnimDict(),
		        slot->GetShieldShootAndAimDict(), slot->ShieldAimAllowed(), slot->ShieldAimHighLow());
		setInfo(6, slot->GetGuitarPassiveAnimType(), slot->GetGuitarAimAnimType(),
		        slot->GetGuitarShootAnimType(), slot->GetGuitarDefaultAnimDict(),
		        slot->GetGuitarShootAndAimDict(), slot->GuitarAimAllowed(), slot->GuitarAimHighLow());

		auto S = [](const char* s) { return (uint32_t)(uintptr_t)s; };
		auto findName = [&](uint32_t base, uint32_t name) -> uint32_t
		{
			if (!base) return 0;
			int a[2] = { 0, (int)name };
			((Node*)(uintptr_t)base)->FindNode_Impl(a);
			return (uint32_t)a[0];
		};
		auto resolve = [&](uint32_t name1, uint32_t node, uint32_t name2, uint32_t suffix) -> uint32_t
		{
			int pair[5] = { 0, (int)name1, (int)node, (int)name2, (int)suffix };
			ScriptThread::CurrentScriptNode = cur;
			NameResolve_630590(thread, pair);
			return (uint32_t)pair[0];
		};

		uint32_t animBase = 0, infoBase = 0;
		for (int idx = 0; idx < entryCount() && idx < slot->GetActionAnimInfoListCount(); ++idx)
		{
			slot->SetCurrAnimInfoListIndex((char)idx);
			slot->SetCurrAnimListIndex((char)idx);

			const uint32_t root = (CommonScriptNode && CommonScriptNode->m_Parameters)
				? (uint32_t)(uintptr_t)CommonScriptNode->m_Parameters[0x9C / sizeof(uint32_t)] : 0;
			if ((int)slot->GetActionAnimInfoListDefaultAnimDict() == 0)
			{
				animBase = findName(findName(root, S("CommonAnims")), S("actions"));
				if (saved()) return;
			}
			else if ((int)slot->GetActionAnimInfoListDefaultAnimDict() == 1)
			{
				animBase = findName(findName(root, S("PlayerAnims")), S("actions"));
				if (saved()) return;
			}
			if ((int)slot->GetActionAnimInfoListShootAndAimDict() == 0)
			{
				infoBase = findName(findName(root, S("CommonAnims")), S("actions"));
				if (saved()) return;
			}
			else if ((int)slot->GetActionAnimInfoListShootAndAimDict() == 1)
			{
				infoBase = findName(findName(root, S("PlayerAnims")), S("actions"));
				if (saved()) return;
			}

			const uint32_t wc = S(slot->GetActionAnimListWeaponClass());

			//  Passive entity.
			if ((int)slot->GetActionAnimInfoListPassiveAnimType() == 0)
			{
				slot->SetActionAnimListPassive((Entity*)(uintptr_t)resolve(wc, animBase, S("Passive"), S("")));
				if (saved()) return;
			}
			else if ((int)slot->GetActionAnimInfoListPassiveAnimType() == 1)
			{
				slot->SetActionAnimListPassive((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Passive"), S("")));
				if (saved()) return;
			}

			if (slot->ActionAnimInfoListAimAllowed())
			{
				//  Aim entities.
				if ((int)slot->GetActionAnimInfoListAimAnimType() == 0)
				{
					if (!slot->ActionAnimInfoListAimHighLow())
					{
						slot->SetActionAnimListAimLow((Entity*)(uintptr_t)resolve(wc, infoBase, S("High"), S("Aim")));
						if (saved()) return;
						slot->SetActionAnimListAimHigh((Entity*)(uintptr_t)resolve(wc, infoBase, S("High"), S("Aim")));
						if (saved()) return;
					}
					else
					{
						slot->SetActionAnimListAimLow((Entity*)(uintptr_t)resolve(wc, infoBase, S("Low"), S("Aim")));
						if (saved()) return;
						slot->SetActionAnimListAimHigh((Entity*)(uintptr_t)resolve(wc, infoBase, S("High"), S("Aim")));
						if (saved()) return;
					}
				}
				else if ((int)slot->GetActionAnimInfoListAimAnimType() == 1)
				{
					if (slot->ActionAnimInfoListAimHighLow())
					{
						slot->SetActionAnimListAimLow((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Low"), S("Aim")));
						if (saved()) return;
						slot->SetActionAnimListAimHigh((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("High"), S("Aim")));
						if (saved()) return;
					}
					else
					{
						slot->SetActionAnimListAimLow((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Aim"), S("")));
						if (saved()) return;
						slot->SetActionAnimListAimHigh((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Aim"), S("")));
						if (saved()) return;
					}
				}

				//  Shoot entities.
				if ((int)slot->GetActionAnimInfoListShootAnimType() == 0)
				{
					if (!slot->ActionAnimInfoListAimHighLow())
					{
						slot->SetActionAnimListShootLow((Entity*)(uintptr_t)resolve(wc, infoBase, S("High"), S("Shoot")));
						if (saved()) return;
						slot->SetActionAnimListShootHigh((Entity*)(uintptr_t)resolve(wc, infoBase, S("High"), S("Shoot")));
						if (saved()) return;
					}
					else
					{
						slot->SetActionAnimListShootLow((Entity*)(uintptr_t)resolve(wc, infoBase, S("Low"), S("Shoot")));
						if (saved()) return;
						slot->SetActionAnimListShootHigh((Entity*)(uintptr_t)resolve(wc, infoBase, S("High"), S("Shoot")));
						if (saved()) return;
					}
				}
				else if ((int)slot->GetActionAnimInfoListShootAnimType() == 1)
				{
					if (slot->ActionAnimInfoListAimHighLow())
					{
						slot->SetActionAnimListShootLow((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Low"), S("Shoot")));
						if (saved()) return;
						slot->SetActionAnimListShootHigh((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("High"), S("Shoot")));
						if (saved()) return;
					}
					else
					{
						slot->SetActionAnimListShootLow((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Shoot"), S("")));
						if (saved()) return;
						slot->SetActionAnimListShootHigh((Entity*)(uintptr_t)resolve(wc, (uint32_t)(uintptr_t)slot, S("Shoot"), S("")));
						if (saved()) return;
					}
				}
			}
		}
	}

	//  Purpose: park thread handler for the animslot action-info data
	//  script (motion action info record). Handler @0x6409D0
	//  (field_60; thread handler for method 0x13A; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_6409D0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x640A40, objdump):
	//  builds pair {CurrentScriptNode}, sets CurrentScriptNode to
	//  CommonAnimSlotScriptNode (@A3B594, left set as native), calls
	//  VmCall_6306D0(thread, &pair) (stub above), then
	//  DecreaseStateMessageCount (regular call).
	static void State_640A40(ScriptThread* thread, void*)
	{
		int pair[2] = {(int)(uintptr_t)ScriptThread::CurrentScriptNode, 0};
		ScriptThread::CurrentScriptNode = CommonAnimSlotScriptNode;
		VmCall_6306D0(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot_actioninfo_for_motions", "MotionAnimSlot", false, false);

		//  *(inst+0x60) = FUN_006409D0 (objdump @0x640A80, observed).
		inst->SetField60(&Handler_6409D0);

		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);

		//  Method registration in @0x640A80 (observed): 0x13A (thread
		//  @6409D0, state @640A40).
		inst->AddMethod(0x13a, &Handler_6409D0, &State_640A40);

		//  Local registration in @0x640A80 (observed): (@6409D0, null).
		inst->AddLocal(&Handler_6409D0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_animslot_actioninfo_for_motions::Create();
