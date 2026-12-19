class database_animslot_crossblend : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset from a
	//  node's m_Parameters (native dereferences unchecked; the
	//  null guards here are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: mechanism-word float at node+0x60 (the
	//  MotionAnimSlot instance field read by State_640C70 into
	//  params+0x14 and written by State_6418C0 from
	//  params+0x10/+0x14; raw offset, native movss [node+0x60]).
	static float& AnimSlotMechanismFloat(Node* node)
	{
		return *(float*)((char*)node + 0x60);
	}

	//  Purpose: Global[138] (list of the Global[1] two-word
	//  struct {float, word}) op5 (size) on a list word
	//  (database_mission_specific ListCountOf precedent).
	static int ListCountOf(DataType* type, const uint32_t listWord)
	{
		int count = 0;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int* pp[2] = {&count, (int*)&list};
			type->PerformOperation(5, pp);
		}
		return count;
	}

	//  Purpose: Global[138] op10 ([] integer) element words
	//  (the two struct words copied into outWords; native
	//  Clones the element into a ReturnNew temp buffer).
	static void ListElemWordsOf(DataType* type, const uint32_t listWord, const int index,
	                            uint32_t outWords[2])
	{
		outWords[0] = outWords[1] = 0;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int idx = index;
			int* pp[3] = {(int*)outWords, &idx, (int*)&list};
			type->PerformOperation(10, pp);
		}
	}

	//  Purpose: Global[138] op3 (clear) on a copy of a list
	//  word (native PerformOperation(3) via vtable+0x44 on
	//  &stackCopy of params+0xA4 in State_640C70).
	static void ListClearOf(DataType* type, const uint32_t listWord)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[1] = {(int*)&list};
		type->PerformOperation(3, pp);
	}

	//  Purpose: script-local modelling of the native
	//  StructType::ReturnNew @87AE70 for the Global[1] struct
	//  (two scalar words {float, word}; the repo StructType
	//  has no ReturnNew override, so the heap buffer is a
	//  zeroed new uint32_t[Size] whose address is stored in
	//  the slot -- master_control_trigger_ctrl
	//  PendingStructNew precedent). Size falls back to the
	//  two words the native bodies access.
	static void Struct1New(uint32_t& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[1];
		const unsigned int size = (type && type->Size) ? type->Size : 2;
		slot = (uint32_t)(uintptr_t)new uint32_t[size]();
	}

	//  Purpose: paired delete for Struct1New (native
	//  StructType::Delete @87AE10 frees the buffer; the slot
	//  word itself is overwritten by the caller, as native).
	static void Struct1Delete(uint32_t& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)slot;
		if (buf)
			delete[] buf;
	}

	//  Purpose: native Global[138] op9 struct push_back
	//  modelled for the repo ListType (master_control_
	//  trigger_ctrl PendingListPushClone precedent): the repo
	//  op9 memcpy-Clones from the params array itself, so the
	//  push goes in as a placeholder (op9 with clone[0]) and
	//  the deep clone is then op11-assigned into the last
	//  element. Native has no op11 site here; the fixup is
	//  repo-only.
	static void StructListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[138];
		DataType* const elemType = (DataType*)GlobalScriptsArray[1];
		if (!listType || !listWord || !srcWords)
			return;
		const unsigned int size = (elemType && elemType->Size) ? elemType->Size : 2;
		uint32_t* const clone = new uint32_t[size]();
		for (unsigned int i = 0; i < size; ++i)
			clone[i] = srcWords[i];
		uint32_t word = listWord;
		//  Port convention: {element words..., &handleWord at [1]}; case 9
		//  reads the handle pointer at p[1]. Size the buffer to the element
		//  so the Clone cannot over-read.
		std::vector<uint32_t*> ppStorage((size_t)size > 2 ? (size_t)size : 2, nullptr);
		ppStorage[0] = (uint32_t*)(uintptr_t)clone[0];
		ppStorage[1] = &word;
		listType->PerformOperation(9, ppStorage.data());
		const int idx = ListCountOf(listType, listWord) - 1;
		if (idx >= 0)
		{
			uint32_t listVar = listWord;
			int idxVar = idx;
			int* pp[3] = {&idxVar, (int*)clone, (int*)&listVar};
			listType->PerformOperation(11, pp);
		}
		delete[] clone;
	}

	//  Purpose: native @0x630590 name resolver (pair = {out, name1,
	//  node, name2, suffix}): when node is set, find name1 under it,
	//  then name2 under that result, and when suffix is non-empty find
	//  it under the second result. Stores the resolved node in pair[0].
	//  Each Find bails when the thread gains a saved callstack.
	static void NameResolve_630590(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		uint32_t result = 0;
		if (pair[2] != 0)
		{
			int args[2] = { 0, (int)pair[1] };
			((Node*)(uintptr_t)pair[2])->FindNode_Impl(args);
			if (thread->HasCallStackRef())
				return;
			result = (uint32_t)args[0];
			if (result != 0)
			{
				int args2[2] = { 0, (int)pair[3] };
				((Node*)(uintptr_t)result)->FindNode_Impl(args2);
				if (thread->HasCallStackRef())
					return;
				result = (uint32_t)args2[0];
				if (result != 0)
				{
					const char* const suffix = (const char*)(uintptr_t)pair[4];
					if (suffix && suffix[0] != '\0')
					{
						int args3[2] = { 0, (int)pair[4] };
						((Node*)(uintptr_t)result)->FindNode_Impl(args3);
						if (thread->HasCallStackRef())
							return;
						result = (uint32_t)args3[0];
					}
				}
			}
		}
		pair[0] = result;
	}

	//  Purpose: shared animslot parameter mirror (@0x6306D0; real
	//  body in TOD-GOG.exe, 0x6306D0..0x631539). Called by
	//  State_640C70 with (thread, &pair{node, CurrentLocalOffset})
	//  under CommonAnimSlotScriptNode. It journals CurrentScriptNode
	//  (@86B4B0), stores pair[0] into CurrentScriptNode params+0x4,
	//  re-runs the CommonScriptNode entry scripts on that node
	//  (@86A2B0, ids 0x47/0x62), mirrors the slot's per-weapon flag
	//  words into its ActionAnimInfoList entries (@631560.. setters),
	//  then for each entry resolves the animation folder hierarchy
	//  through the @630590 name resolver and fills the ActionAnimList
	//  entries (@6317A0.. accessors).
	static void VmCall_6306D0(ScriptThread* thread, uint32_t* arg)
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
		params[1] = arg[0];

		for (int i = 0; i < entryCount(); ++i)
		{
			slot->TriggerScript(0x47, 0x62, nullptr);
			if (saved()) return;
			slot->TriggerScript(0x48, 99, nullptr);
			if (saved()) return;
		}

		ScriptThread::CurrentScriptNode = cur;
		if (!slot) return;

		static const char* const kWeaponClass[7] = {
			"Melee", "Gun", "AutoLong", "Dual", "HandGrenade", "Shield", "Mariachi" };
		for (int k = 0; k < 7; ++k)
		{
			slot->SetCurrAnimListIndex((char)k);
			slot->SetActionAnimListWeaponClass(kWeaponClass[k]);
			if (saved()) return;
		}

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
			uint32_t pair[5] = { 0, name1, node, name2, suffix };
			ScriptThread::CurrentScriptNode = cur;
			NameResolve_630590(thread, pair);
			return pair[0];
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

	//  Purpose: park thread handler for the
	//  database_animslot_crossblend data script
	//  (MotionAnimSlot crossblend record: its 0x13A state
	//  resolves the animation folder tree under the
	//  CommonScriptNode params+0x9C node and rebuilds the
	//  params+0xA4 blend-weight list). Handler @0x640BF0
	//  (field_60; thread handler for methods
	//  0x13A/0x543/0x544; objdump): state 0
	//  AdjustStackSize(1) @48E6A0 (the tEntity local);
	//  states 1/2 gate PopFromStackAndSetCurrent(2) @48E8F0
	//  when a saved callstack ref exists (-1 or any other
	//  state -> release: stack size word -= 1 then
	//  PopFromCallstack @48E470; 1 -> plain return). Park
	//  epilogue: state=1, Sleeping set / SleepRealTime
	//  cleared, scene time read @48CD00, sleep until -1.
	static void Handler_640BF0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: unregistered callee @0x640B20 (cdecl
	//  (thread, &pair{word0, word1}); called 16 times by
	//  State_640C70 over the resolved folder nodes): builds
	//  the Global[1] struct buffer via ReturnNew @87AE70,
	//  bails (after Delete @87AE10) when pair[1] == 0 or
	//  pair[0] < 0; otherwise buffer[0] float = pair[0] > 0 ?
	//  25.0f ([0x9BDF00]) / (float)pair[0] : 100.0f
	//  ([0x9B39C0]), buffer[1] = pair[1], journals
	//  _86B4B0(0x26) on CurrentScriptNode, push_backs the
	//  buffer onto the params+0xA4 Global[138] list (op9,
	//  modelled via StructListPushClone), then Deletes the
	//  buffer. CurrentScriptNode is the caller's node (set
	//  before each call, as native).
	static void Local_640B20(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t bufWord = 0;
		Struct1New(bufWord);
		uint32_t* buf = (uint32_t*)(uintptr_t)bufWord;

		if (pair[1] != 0 && (int)pair[0] >= 0)
		{
			float value;
			if ((int)pair[0] > 0)
				value = 25.0f / (float)(int)pair[0];
			else
				value = 100.0f;
			buf[0] = *(const uint32_t*)&value;
			buf[1] = pair[1];
			if (node)
				node->_86B4B0(0x26);
			if (node && node->m_Parameters)
			{
				uint32_t srcWords[2] = {buf[0], buf[1]};
				StructListPushClone(node->m_Parameters[0xA4 / sizeof(uint32_t)], srcWords);
			}
		}

		Struct1Delete(bufWord);
	}

	//  Purpose: unregistered callee @0x641720 (cdecl
	//  (thread, &outSlot); called by State_641870/State_6418C0
	//  with &stackSlot holding the args pointer, overwritten
	//  on exit with the found flag): ReturnNew @87AE70 a
	//  Global[1] struct temp, journal _86B4B0(0) on the
	//  current node, set temp word1 = -1, Delete @87AE10 it,
	//  ReturnNew again, journal _86B4B0(0x26); then scan the
	//  params+0xA4 Global[138] list (index in temp word1,
	//  pre-incremented from -1): each element is Deleted and
	//  Clone @87AD80'd into the temp (modelled as op10 into
	//  two words, the repo list storage adaptation); when
	//  element word1 == params+0xA8 (the search word the
	//  caller stored), journal 0, set params+0x0C = 1,
	//  journal 1 and copy element word0 into params+0x10;
	//  journal 0x26 before each advance. On completion
	//  *outSlot = params+0x0C (1 when found, else the seeded
	//  0) and the temp buffer is Deleted. params+0x0C is
	//  zeroed at entry (after the first journal).
	static void Local_641720(ScriptThread*, uint32_t* outSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			if (outSlot)
				*outSlot = 0;
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		DataType* const list138 = (DataType*)GlobalScriptsArray[138];

		uint32_t tempWord = 0;
		Struct1New(tempWord);
		node->_86B4B0(0);
		parameters[0x0C / sizeof(uint32_t)] = 0;
		Struct1Delete(tempWord);
		tempWord = 0;
		Struct1New(tempWord);
		node->_86B4B0(0x26);

		int index = -1;
		const uint32_t listWord = parameters[0xA4 / sizeof(uint32_t)];
		while (true)
		{
			++index;
			if (index >= ListCountOf(list138, listWord))
				break;
			uint32_t elemWords[2];
			ListElemWordsOf(list138, listWord, index, elemWords);
			if (elemWords[1] == parameters[0xA8 / sizeof(uint32_t)])
			{
				node->_86B4B0(0);
				parameters[0x0C / sizeof(uint32_t)] = 1;
				node->_86B4B0(1);
				parameters[0x10 / sizeof(uint32_t)] = elemWords[0];
			}
			node->_86B4B0(0x26);
		}

		if (outSlot)
			*outSlot = parameters[0x0C / sizeof(uint32_t)];
		Struct1Delete(tempWord);
	}

	//  Purpose: FindNode_Impl @88EB60 chain step used by
	//  State_640C70's folder resolution: findArgs = {result,
	//  nameWord} on the receiver (receiver itself taken from
	//  a stack temp natively), returns args[0]. A null
	//  receiver yields 0 (port-side guard).
	static uint32_t FindStep(uint32_t receiverWord, const uint32_t nameWord)
	{
		int findArgs[2] = {0, (int)nameWord};
		Node* receiver = (Node*)(uintptr_t)receiverWord;
		if (receiver)
			receiver->FindNode_Impl(findArgs);
		return (uint32_t)findArgs[0];
	}

	//  Purpose: FindNode chain with literal names (the
	//  jumps/normal folder walks of State_640C70): each step's
	//  result is the next receiver; returns the final word.
	static uint32_t FindChain(uint32_t receiverWord, const char* name1, const char* name2,
	                         const char* name3, const char* name4)
	{
		uint32_t word = FindStep(receiverWord, (uint32_t)(uintptr_t)name1);
		if (name2)
			word = FindStep(word, (uint32_t)(uintptr_t)name2);
		if (name3)
			word = FindStep(word, (uint32_t)(uintptr_t)name3);
		if (name4)
			word = FindStep(word, (uint32_t)(uintptr_t)name4);
		return word;
	}

	//  Purpose: paired state for method 0x13A (@0x640C70,
	//  objdump): (1) VmCall_6306D0(thread, &pair{node,
	//  CurrentLocalOffset}) under CommonAnimSlotScriptNode
	//  (@A3B594, CurrentScriptNode left set, stub above);
	//  saved-ref bail to Decrease. (2) journal _86B4B0(2), then
	//  params+0x14 float = node+0x60 mechanism float; journal
	//  _86B4B0(3) on this node (the CommonScriptNode params+0x9C
	//  word is spilled across that journal natively and becomes
	//  the receiver below). (3) slot0 (tEntity) = FindNode_Impl on the
	//  CommonScriptNode params+0x9C node for the string word
	//  at params+0x18 (saved-ref bail). (4) Folder chains from
	//  slot0; per chain the final node word is journaled
	//  (_86B4B0(n) on this node) then stored (saved-ref bail
	//  after every store): params+0x64 (0x16)
	//  jumps/vertical_folder/land; params+0x68 (0x17)
	//  jumps/forward_folder/run/land; params+0x6C (0x18)
	//  jumps/panic_folder/land; params+0x70 (0x19)
	//  shootdodge/forward/land; params+0x74 (0x1A)
	//  shootdodge/back/land; params+0x78 (0x1B)
	//  shootdodge/left/land; params+0x7C (0x1C)
	//  shootdodge/right/land; params+0x80 (0x1D)
	//  normal/idles/stand; params+0x84 (0x1E)
	//  normal/idles/crouch; params+0x88 (0x1F)
	//  normal/moves/run; params+0x94 (0x22)
	//  normal/moves/walk; params+0x8C (0x20)
	//  normal/moves/sprint; params+0x90 (0x21)
	//  normal/moves/run_backwards; params+0x98 (0x23)
	//  normal/moves/strafe_left; params+0x9C (0x24)
	//  normal/moves/strafe_right; params+0xA0 (0x25)
	//  ladder/exit_up. (5) journal _86B4B0(0x26), clear the
	//  params+0xA4 Global[138] list copy (op3). (6) Sixteen
	//  Local_640B20(thread, &pair{countWord, folderWord})
	//  calls with CurrentScriptNode = this node restored
	//  before each (saved-ref bail after each): pairs
	//  (0x1C,0x64) (0x20,0x68) (0x24,0x6C) (0x28,0x70)
	//  (0x2C,0x74) (0x30,0x78) (0x34,0x7C) (0x38,0x80)
	//  (0x3C,0x84) (0x40,0x88) (0x4C,0x94) (0x44,0x8C)
	//  (0x48,0x90) (0x50,0x98) (0x54,0x9C) (0x58,0xA0) -- all
	//  params byte offsets. Tail: DecreaseStateMessageCount.
	static void State_640C70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		DataType* const list138 = (DataType*)GlobalScriptsArray[138];
		auto bail = [&]() -> bool {
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};

		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node,
			                    (uint32_t)ScriptThread::CurrentLocalOffset};
			ScriptThread::CurrentScriptNode = CommonAnimSlotScriptNode;
			VmCall_6306D0(thread, pair);
		}
		if (bail())
			return;

		node->_86B4B0(2);
		parameters[0x14 / sizeof(uint32_t)] = *(const uint32_t*)&AnimSlotMechanismFloat(node);
		node->_86B4B0(3);

		int& slot0 = thread->CurrentLocalSlot(0);
		slot0 = (int)FindStep(ParamWord(CommonScriptNode, 0x9C),
		                      parameters[0x18 / sizeof(uint32_t)]);
		if (bail())
			return;
		const uint32_t folderRoot = (uint32_t)slot0;

		{ const uint32_t word = FindChain(folderRoot, "jumps", "vertical_folder", "land", nullptr); node->_86B4B0(0x16); parameters[0x64 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "jumps", "forward_folder", "run", "land"); node->_86B4B0(0x17); parameters[0x68 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "jumps", "panic_folder", "land", nullptr); node->_86B4B0(0x18); parameters[0x6C / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "shootdodge", "forward", "land", nullptr); node->_86B4B0(0x19); parameters[0x70 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "shootdodge", "back", "land", nullptr); node->_86B4B0(0x1A); parameters[0x74 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "shootdodge", "left", "land", nullptr); node->_86B4B0(0x1B); parameters[0x78 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "shootdodge", "right", "land", nullptr); node->_86B4B0(0x1C); parameters[0x7C / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "idles", "stand", nullptr); node->_86B4B0(0x1D); parameters[0x80 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "idles", "crouch", nullptr); node->_86B4B0(0x1E); parameters[0x84 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "moves", "run", nullptr); node->_86B4B0(0x1F); parameters[0x88 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "moves", "walk", nullptr); node->_86B4B0(0x22); parameters[0x94 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "moves", "sprint", nullptr); node->_86B4B0(0x20); parameters[0x8C / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "moves", "run_backwards", nullptr); node->_86B4B0(0x21); parameters[0x90 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "moves", "strafe_left", nullptr); node->_86B4B0(0x23); parameters[0x98 / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "normal", "moves", "strafe_right", nullptr); node->_86B4B0(0x24); parameters[0x9C / sizeof(uint32_t)] = word; }
		if (bail()) return;
		{ const uint32_t word = FindChain(folderRoot, "ladder", "exit_up", nullptr, nullptr); node->_86B4B0(0x25); parameters[0xA0 / sizeof(uint32_t)] = word; }
		if (bail()) return;

		node->_86B4B0(0x26);
		ListClearOf(list138, parameters[0xA4 / sizeof(uint32_t)]);

		const unsigned countOffsets[16] = {0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30, 0x34, 0x38,
		                                   0x3C, 0x40, 0x4C, 0x44, 0x48, 0x50, 0x54, 0x58};
		const unsigned folderOffsets[16] = {0x64, 0x68, 0x6C, 0x70, 0x74, 0x78, 0x7C, 0x80,
		                                    0x84, 0x88, 0x94, 0x8C, 0x90, 0x98, 0x9C, 0xA0};
		for (int i = 0; i < 16; ++i)
		{
			uint32_t pair[2] = {parameters[countOffsets[i] / sizeof(uint32_t)],
			                    parameters[folderOffsets[i] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = node;
			Local_640B20(thread, pair);
			if (bail())
				return;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x543 (@0x641870,
	//  objdump): journals _86B4B0(0x27) on the current node,
	//  copies the args word (*args) into params+0xA8, then
	//  runs Local_641720(thread, &slot) with
	//  CurrentScriptNode restored to this node (the slot
	//  holding the args pointer is overwritten with the found
	//  flag and discarded). Tail: DecreaseStateMessageCount
	//  (jmp @48CD50 on the thread register).
	static void State_641870(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x27);
		node->m_Parameters[0xA8 / sizeof(uint32_t)] = args ? *(const uint32_t*)args : 0;
		uint32_t slot = (uint32_t)(uintptr_t)args;
		ScriptThread::CurrentScriptNode = node;
		Local_641720(thread, &slot);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x544 (@0x6418C0,
	//  objdump): journals _86B4B0(0x27) on the current node,
	//  copies the args word (*args) into params+0xA8, runs
	//  Local_641720(thread, &slot) with CurrentScriptNode =
	//  this node; the found flag left in the slot selects the
	//  mechanism word stored raw at node+0x60: found
	//  (non-zero) -> params+0x10 word, not found (zero) ->
	//  params+0x14 word. Tail: DecreaseStateMessageCount on
	//  the thread.
	static void State_6418C0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x27);
		node->m_Parameters[0xA8 / sizeof(uint32_t)] = args ? *(const uint32_t*)args : 0;
		uint32_t slot = (uint32_t)(uintptr_t)args;
		ScriptThread::CurrentScriptNode = node;
		Local_641720(thread, &slot);
		*(uint32_t*)((char*)node + 0x60) =
			node->m_Parameters[(slot != 0 ? 0x10 : 0x14) / sizeof(uint32_t)];
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot_crossblend", "MotionAnimSlot", false, false);
		inst->AddMember(0xa13, (char*)"false", 0);
		inst->AddMember(0x1493, (char*)"1.000000", 0);
		inst->AddMember(0x1494, (char*)"1.000000", 0);
		inst->AddMember(0x1495, (char*)"PlayerAnims", 0);
		inst->AddMember(0x1496, (char*)"-1", 0);
		inst->AddMember(0x1497, (char*)"-1", 0);
		inst->AddMember(0x1498, (char*)"-1", 0);
		inst->AddMember(0x1499, (char*)"-1", 0);
		inst->AddMember(0x149a, (char*)"-1", 0);
		inst->AddMember(0x149b, (char*)"-1", 0);
		inst->AddMember(0x149c, (char*)"-1", 0);
		inst->AddMember(0x149d, (char*)"-1", 0);
		inst->AddMember(0x149e, (char*)"-1", 0);
		inst->AddMember(0x149f, (char*)"-1", 0);
		inst->AddMember(0x14a0, (char*)"-1", 0);
		inst->AddMember(0x14a1, (char*)"-1", 0);
		inst->AddMember(0x14a2, (char*)"-1", 0);
		inst->AddMember(0x14a3, (char*)"-1", 0);
		inst->AddMember(0x14a4, (char*)"-1", 0);
		inst->AddMember(0x14a5, (char*)"-1", 0);
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0x14a6, nullptr, 0);
		inst->AddMember(0x14a7, nullptr, 0);
		inst->AddMember(0x14a8, nullptr, 0);
		inst->AddMember(0x14a9, nullptr, 0);
		inst->AddMember(0x14aa, nullptr, 0);
		inst->AddMember(0x14ab, nullptr, 0);
		inst->AddMember(0x14ac, nullptr, 0);
		inst->AddMember(0x14ad, nullptr, 0);
		inst->AddMember(0x14ae, nullptr, 0);
		inst->AddMember(0x14af, nullptr, 0);
		inst->AddMember(0x14b0, nullptr, 0);
		inst->AddMember(0x14b1, nullptr, 0);
		inst->AddMember(0x14b2, nullptr, 0);
		inst->AddMember(0x14b3, nullptr, 0);
		inst->AddMember(0x14b4, nullptr, 0);
		inst->AddMember(0x14b5, nullptr, 0);
		inst->AddMember(0x14b6, nullptr, 0);
		inst->AddMember(0x14b7, nullptr, 0);
		inst->AddMember(0x14b8, nullptr, 0);
		inst->AddMember(0x7b3, (char*)"0.080000", 0);
		inst->AddMember(0x7b4, (char*)"8.500000", 0);
		inst->AddMember(0x7b5, (char*)"0.200000", 0);
		inst->AddMember(0x7b6, (char*)"0.300000", 0);
		inst->AddMember(0x7b7, (char*)"0.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.500000", 0);
		inst->SetField60(&Handler_640BF0);
		inst->AddMethod(0x13a, &Handler_640BF0, &State_640C70);
		inst->AddMethod(0x543, &Handler_640BF0, &State_641870);
		inst->AddMethod(0x544, &Handler_640BF0, &State_6418C0);
		inst->AddLocal(&Handler_640BF0, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

database_animslot_crossblend::Create();
