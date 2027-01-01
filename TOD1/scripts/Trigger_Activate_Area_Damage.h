class Trigger_Activate_Area_Damage : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property id
	//  word on a node, returning ga[0] (0 on a null node,
	//  port-side guard; TargetVisibilityCtrl precedent).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: raw list(entity) reads for the slot-1 quadtree
	//  result list in State_7DB0F0 (target_ctrl EntityList*
	//  precedent): count = [storage+8] / elemSizeDwords
	//  (GlobalScriptsArray[65] type +0x24), buffer =
	//  [[storage+4]+4]. Null/empty storage reads as count 0.
	static int EntityListCount(uint32_t storageWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static uint32_t EntityListElemWord(uint32_t storageWord, int index)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: park thread handler @0x7DB020 (field_60;
	//  thread handler for methods 0x1E7/0x216): AdjustStackSize(4)
	//  on state 0, clears the slot-1 list(entity) word through
	//  GlobalScriptsArray[65] Delete (@0x8718D0, repo
	//  pointer-array convention bd807ca), then the park epilogue
	//  (state 1, Sleeping set / SleepRealTime clear,
	//  GetSceneTime, deadline -1); states 1/2 gate pop(2) with a
	//  four-slot decrement on the pop paths; default pops.
	static void Handler_7DB020(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(4);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = (uint32_t)thread->CurrentLocalSlot(1);
			if (listType)
			{
				listType->Delete((char*)&listWord);
				thread->CurrentLocalSlot(1) = (int)listWord;
			}
			break;
		}

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x1E7 (@0x7DB0E0,
	//  objdump): the native body is a bare tail-jump to
	//  DecreaseStateMessageCount (@0x48CD50); no other work.
	static void State_7DB0E0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x216 (@0x7DB0F0,
	//  objdump): seeds local slot 2 with the quadtree mask
	//  0x440, snapshots this node's world position
	//  (GetWorldPos @0x88CA80), and runs the builtin quadtree
	//  query (tBuiltin QuadTreeQuery @0x486950) with
	//  {out, pos, radius = params+0x04 float, mask = slot 2,
	//  truth = 1}; deletes the old slot-1 list (Global65
	//  Delete @0x8718D0) and stores the result list in slot 1,
	//  gated. Then sweeps the list (slot 3 from -1, count =
	//  [list+8] / Global65 elem size): each element goes to
	//  slot 0 and is tested with HasPropertyId (@0x86A130)
	//  against the Cache params+0xCC word; zero-result
	//  elements are skipped. For holders, property 0 is
	//  polled (@0x869E80): when it equals 6, the damage
	//  buffer {params+0x08 float, Common params+0x84 word,
	//  this node, element node, zero vec3 ([0x9B7084..8C]),
	//  element world pos, 1} is fired via
	//  TriggerGlobalScript 0xD7 (@0x86A340) on the element.
	//  Otherwise property 0 is polled again: zero takes the
	//  property-chain branch (poll 0x698 on the element
	//  (@0x86A6A0), then poll 0x69D on the resulting node,
	//  buffer word 3 = that result); nonzero takes the same
	//  buffer shape as the ==6 branch. Each fired element is
	//  gated on the saved callstack ref before advancing.
	//  Ends with DecreaseStateMessageCount. Locals: slot 0
	//  tEntity, slot 1 list(entity), slots 2/3 tINTEGER.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7DB0F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};

		slotI(2) = 0x440;

		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		const float radius = *(const float*)&params[0x04 / sizeof(uint32_t)];

		int query[7] = {
			0,
			*(const int*)&((const float*)&worldPos)[0],
			*(const int*)&((const float*)&worldPos)[1],
			*(const int*)&((const float*)&worldPos)[2],
			*(const int*)&radius,
			slotI(2),
			1,
		};
		if (tBuiltin)
			tBuiltin->QuadTreeQuery(query);

		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		uint32_t listWord = (uint32_t)slotI(1);
		if (listType)
			listType->Delete((char*)&listWord);
		slotI(1) = query[0];

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t cachePropId = ParamWord(CacheScriptNode, 0xCC);
		const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);

		slotI(3) = -1;
		for (;;)
		{
			++slotI(3);
			const uint32_t storage = (uint32_t)slotI(1);
			if (slotI(3) >= EntityListCount(storage))
				break;

			Node* element = (Node*)(uintptr_t)EntityListElemWord(storage, slotI(3));
			slotI(0) = (int)(uintptr_t)element;

			if (HasPropId_86A130(element, cachePropId) != 0)
			{
				uint32_t prop0 = 0;
				PollWord_869E80(element, 0, prop0);
				uint32_t word3 = (uint32_t)(uintptr_t)element;
				bool chainBranch = false;
				if (prop0 != 6)
				{
					uint32_t prop0Again = 0;
					PollWord_869E80(element, 0, prop0Again);
					if (prop0Again == 0)
						chainBranch = true;
				}

				if (chainBranch)
				{
					uint32_t out698 = 0;
					if (element)
						element->GetScriptEntityPropertyValue(0x698, (uint8_t*)&out698);
					Node* node698 = (Node*)(uintptr_t)out698;
					uint32_t out69D = 0;
					if (node698)
						node698->GetScriptEntityPropertyValue(0x69D, (uint8_t*)&out69D);
					word3 = out69D;
				}

				Vector4f elementPos(0.0f, 0.0f, 0.0f, 0.0f);
				if (element)
					element->GetWorldPos(elementPos);

				uint32_t buf[11] = {
					params[0x08 / sizeof(uint32_t)],
					common84,
					(uint32_t)(uintptr_t)node,
					word3,
					0, 0, 0,
					*(const uint32_t*)&((const float*)&elementPos)[0],
					*(const uint32_t*)&((const float*)&elementPos)[1],
					*(const uint32_t*)&((const float*)&elementPos)[2],
					1,
				};
				Node* target = (Node*)(uintptr_t)(uint32_t)slotI(0);
				if (target)
					target->TriggerGlobalScript(0xd7, buf);

				if (thread->HasCallStackRef())
					break;
			}
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Area_Damage", "Node", false, false);

		//  *(inst+0x60) = @0x7DB020 (objdump @0x7DB5EB).
		inst->SetField60(&Handler_7DB020);

		inst->AddMember(0x94b, (char*)"3.000000", 0);
		inst->AddMember(0x94c, (char*)"10000.000000", 0);

		//  Method registrations in Create @0x7DB5A0 (objdump):
		//  0x1E7 (thread @7DB020, state @7DB0E0), 0x216
		//  (@7DB020/@7DB0F0). All 2 method registrations are
		//  ported here.
		inst->AddMethod(0x1e7, &Handler_7DB020, &State_7DB0E0);
		inst->AddMethod(0x216, &Handler_7DB020, &State_7DB0F0);

		//  Local registrations in Create (objdump):
		//  (@7DB020, tEntity [0xA3CEE0]), (@7DB020, list(entity)
		//  GlobalScriptsArray[65] [0xA3B8A8]), (@7DB020,
		//  tINTEGER [0xA3CEB8]), (@7DB020, tINTEGER).
		inst->AddLocal(&Handler_7DB020, tEntity);
		inst->AddLocal(&Handler_7DB020, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_7DB020, tINTEGER);
		inst->AddLocal(&Handler_7DB020, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Area_Damage::Create();
