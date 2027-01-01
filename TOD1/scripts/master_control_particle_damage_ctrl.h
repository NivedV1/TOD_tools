// master_control_particle_damage_ctrl script class.
//
// Native ctor 0x750D10 in TOD-GOG.exe (the
// "master_control_particle_damage_ctrl" string at 0x9C6C60 is
// pushed at 0x750D3B and Scriptbaked ctor 0x48A530 is called at
// 0x750D42 with ("master_control_particle_damage_ctrl" @0x9C6C60,
// "Node" @0x9BDE64, 0, 1)); field_60 is stored at 0x750D58:
// movl $0x74ECC0,0x60(%esi)). Then 5 AddMember calls (0x48AF10;
// order/defaults unchanged below), 5 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 20 AddLocal
// calls (0x48A700; push order is type, proc). Local types are
// the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3BCBC]=GlobalScriptsArray[326] (the damage struct type),
// [0xA3CEE0]=tEntity, [0xA3CEB4]=tVECTOR, [0xA3CEC0]=tNUMBER,
// [0xA3CEC4]=tTRUTH, [0xA3B8A8]=GlobalScriptsArray[65]
// (list(entity)), [0xA3BDE8]=GlobalScriptsArray[401] (the
// nearest-entry struct), all for the thread proc 0x74EFE0
// except the first two (thread 0x74ECC0: tINTEGER,
// Global[326]). Word sizes make the 18 locals of 0x74EFE0
// occupy 22 stack words, matching its AdjustStackSize(0x16).
//
// Ported below: Proc_74ECC0 (field_60), states 0x750A70
// (0x130), 0x7508E0 (0x13C), 0x74ED80 (0x161, Decrease-only),
// 0x750BC0 (0x3FB), the 0x128 state 0x74ED90, and the
// damage-list aging helper 0x74EDE0, and Proc_74EFE0 (the
// 0x128 proximity thread, states 0..14, jump table
// @0x750898; pop tail @0x750853 deletes slot13/slot14/
// slot18 and decrements the stack by 22 words). All bodies
// in this file are ported; no stubs remain. The damage structs live in the frame node's
// params+0x04 list (Global[306], element Global[326] struct:
// word0 node, words1-3 vec, word4/5 words, words6-8 vec,
// word9 float age), and the frame node's own struct sits at
// params+0x14. Native code dereferences nodes unchecked;
// null guards here are port-side.
#include <cstddef>
#include <cstring>
#include <vector>

class master_control_particle_damage_ctrl : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

	// Purpose: registered-node test for raw param words (native
	// dereferences them unchecked; port-side guard copied from
	// master_control_load_ctrl).
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void Marker(Node* node, const uint32_t marker)
	{
		if (node)
			node->_86B4B0(marker);
	}
	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	// Purpose: native 0x869E80 thunk poll (script-entity
	// property read into out; zeroed first).
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	// Purpose: HasPropertyId test (@0x86A130, args {out, idWord})
	// on a node (collision_ctrl HasPropId copy).
	static bool HasPropId(Node* node, const uint32_t idWord)
	{
		if (!node || !IsRegisteredNode(node))
			return false;
		int ga[2] = { 0, (int)idWord };
		node->HasProperty(ga);
		return ga[0] != 0;
	}
	static uint32_t ArgWordAt(void* args, const int wordIndex)
	{
		return args ? reinterpret_cast<const uint32_t*>(args)[wordIndex] : 0;
	}
	// Purpose: the damage struct buffers (Global[326]) held in
	// the frame node's params+0x14 slot and in thread locals:
	// native StructType ReturnNew @0x87AE70 allocates a zeroed
	// Size buffer, Delete @0x87AE10 frees it, Clone @0x87AD80
	// per-field clones (scalar words here, so a memcpy);
	// modelled with new uint32_t[Size] buffers.
	static uint32_t* DamageStructNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[326];
		const unsigned int size = type ? type->Size : 10;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void DamageStructDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
	}
	static uint32_t* DamageStructCloneWords(const uint32_t* srcWords)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[326];
		const unsigned int size = type ? type->Size : 10;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		return buf;
	}
	// Purpose: native raw list decode for the damage list
	// (count = [storage+8] / [type+0x24], element words at
	// [[storage+4]+4] + elemSize*idx*4), modelled on the
	// port's std::vector<char> list storage (pedestrian_path
	// precedent). Global index 306 = list(Global[326] struct).
	static int RawListCount(const uint32_t listWord, const int globalIndex)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord || listWord < 0x1000000)
			return 0;
		const int strideWords = *(const int*)((const char*)listType + 0x24);
		if (strideWords <= 0)
			return 0;
		const auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		return (int)(list->size() / ((size_t)strideWords * sizeof(uint32_t)));
	}
	static uint32_t* RawListElemPtr(const uint32_t listWord, const int globalIndex, const int index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord || listWord < 0x1000000 || index < 0)
			return nullptr;
		const int strideWords = *(const int*)((const char*)listType + 0x24);
		if (strideWords <= 0)
			return nullptr;
		const size_t strideBytes = (size_t)strideWords * sizeof(uint32_t);
		auto* list = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
		if (((size_t)index + 1) * strideBytes > list->size())
			return nullptr;
		return reinterpret_cast<uint32_t*>(list->data() + (size_t)index * strideBytes);
	}
	static uint32_t RawListElemWord(const uint32_t listWord, const int globalIndex, const int index)
	{
		uint32_t* const elem = RawListElemPtr(listWord, globalIndex, index);
		return elem ? elem[0] : 0;
	}
	static Node* RawListElemNode(const uint32_t listWord, const int globalIndex, const int index)
	{
		const uint32_t word = RawListElemWord(listWord, globalIndex, index);
		Node* const node = (Node*)(uintptr_t)word;
		return (word && IsRegisteredNode(node)) ? node : nullptr;
	}
	// Purpose: repo-convention Global[306] list wrappers (op4
	// erase-at, op9 push with the struct-clone placeholder +
	// op11 assign fixup per PedPointsListPushClone precedent:
	// native op9 appends a per-field clone of the pointed-to
	// struct).
	static void ListEraseAt306(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[306];
		if (!listType || !word)
			return;
		int idx = index;
		int* pp[2] = { &idx, (int*)&word };
		listType->PerformOperation(4, pp);
	}
	static void DamageListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[306];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t* const clone = DamageStructCloneWords(srcWords);
		uint32_t word = listWord;
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(uintptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		const int idx = RawListCount(listWord, 306) - 1;
		if (idx >= 0)
		{
			uint32_t listVar = listWord;
			int idxVar = idx;
			int* pp[3] = { &idxVar, (int*)clone, (int*)&listVar };
			listType->PerformOperation(11, pp);
		}
		delete[] clone;
	}
	// Purpose: Global[65] list(entity) op9 push by
	// pointer-to-word args (State_74ED90's push into the
	// 0x74EFE0 thread's slot13 list).
	static void ListPush65Word(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	// Purpose: install Proc_74EFE0 over Proc_74ECC0 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[269] script from [0xA3BBD8]) — the shared tail of
	// states 0x130/0x13C/0x3FB once the damage list reaches
	// its steady state.
	static void StoreDamageThread(ScriptThread* t, Node* node)
	{
		if (t)
			t->StoreMethodInformation(&Proc_74ECC0, 0, &Proc_74EFE0, node,
			                          (Scriptbaked*)GlobalScriptsArray[269]);
	}

	// Native 0x74ECC0 (field_60; thread handler for methods
	// 0x130/0x13C/0x161/0x3FB, AddLocal x2: tINTEGER local0,
	// Global[326] struct local1), 0x74ECC0-0x74ED76 ret (tail
	// jmp PopFromCallstack), int3 pad to 0x74ED80; no jump
	// table (cmp/dec chain on [thread+0x40]+8 state).
	// Purpose: the damage-intake park thread: state 0 adjusts
	// the stack by 2 and ReturnNew's the local1 damage struct
	// (@0x87AE70 on &local1), then parks. States 1/2 gate
	// pop(2) (-1 -> pop tail deleting local1 (@0x87AE10) and
	// decrementing the stack by 2 words, 1 -> plain ret, else
	// park); other states pop. Park: state=1, Sleeping set /
	// frame-wait clear, deadline -1 (MarkSleepingNoFrameWait
	// precedent).
	static void Proc_74ECC0(ScriptThread* t)
	{
		Trace("[master_control_particle_damage_ctrl] thread 0x74ecc0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			DamageStructDelete(t->CurrentLocalSlot(1));
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(2);
			DamageStructNew(t->CurrentLocalSlot(1));
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x74EDE0-0x74EFD6 ret, int3 pad to 0x74EFE0
	// (script-local helper called from Proc_74EFE0 @0x74F214
	// with (thread, buf); buf[0] is the elapsed float).
	// Purpose: age the frame node's params+0x04 damage list:
	// marker 0; entries whose word9 float is negative are
	// skipped (index++); otherwise marker 0 twice, word9 -=
	// *buf, marker 0, and entries still positive are skipped.
	// Expired entries (word9 <= 0): marker 0; when word0 is a
	// node with the Cache params+0xCC property id whose
	// property 0 poll is zero, TriggerScript(0x48, 0xFA,
	// {property 0x69F poll}) on word5, else the same trigger
	// with {word0}; bails when the thread gains a saved
	// callstack. The entry is then op4-erased either way
	// (@0x74EF85 fallthrough/chain-failure target; index not
	// advanced); marker 0 per pass.
	static void Helper_74EDE0(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		const float* const bufFloat = buf ? reinterpret_cast<const float*>(buf) : nullptr;
		Marker(node, 0);
		if (RawListCount(ParamWord(node, 0x4), 306) <= 0)
			return;
		int index = 0;
		float age0 = 0.0f;
		float age1 = 0.0f;
		for (;;)
		{
			Marker(node, 0);
			uint32_t* words = RawListElemPtr(ParamWord(node, 0x4), 306, index);
			age0 = words ? *reinterpret_cast<const float*>(&words[9]) : 0.0f;
			// Native comiss age,[0x9B3490]; jb: skip when below
			// zero or unordered (NaN), hence !(age >= 0).
			if (words && !(age0 >= 0.0f))
			{
				++index;
				goto loopTail;
			}
			Marker(node, 0);
			Marker(node, 0);
			if (words && bufFloat)
			{
				const float aged = *reinterpret_cast<const float*>(&words[9]) - *bufFloat;
				words[9] = *reinterpret_cast<const uint32_t*>(&aged);
			}
			Marker(node, 0);
			words = RawListElemPtr(ParamWord(node, 0x4), 306, index);
			age1 = words ? *reinterpret_cast<const float*>(&words[9]) : 0.0f;
			// Native comiss 0,age; jb: skip when age is above
			// zero or unordered (NaN), hence !(age <= 0).
			if (words && !(age1 <= 0.0f))
			{
				++index;
				goto loopTail;
			}
			{
				Marker(node, 0);
				bool erase = true;
				if (words)
				{
					Node* const field0Node = (words[0] && IsRegisteredNode((Node*)(uintptr_t)words[0]))
						? (Node*)(uintptr_t)words[0] : nullptr;
					if (field0Node && HasPropId(field0Node, ParamWord(CacheScriptNode, 0xcc)))
					{
						uint32_t prop0 = 0;
						PollEntityProp_869E80(field0Node, 0, prop0);
						uint32_t value = 0;
						if (prop0 == 0)
						{
							Marker(node, 0);
							PollWord_86A6A0(field0Node, 0x69f, value);
						}
						else
						{
							Marker(node, 0);
							value = words[0];
						}
						Node* const target = (words[5] && IsRegisteredNode((Node*)(uintptr_t)words[5]))
							? (Node*)(uintptr_t)words[5] : nullptr;
						if (target)
						{
							uint32_t trigBuf[1] = { value };
							target->TriggerScript(0x48, 0xfa, (const uint8_t*)trigBuf);
						}
						if (t && t->HasSavedCallStack())
							return;
						// Not saved: falls through to the
						// shared erase below (@0x74EF85).
					}
				}
				if (erase)
				{
					Marker(node, 0);
					ListEraseAt306(ParamWord(node, 0x4), index);
				}
			}
		loopTail:
			Marker(node, 0);
			if (index >= RawListCount(ParamWord(node, 0x4), 306))
				break;
		}
	}

	// Native 0x74ED90 (method id 0x128, thread Proc_74EFE0).
	// Purpose: op9-push (Global[65]) args[0] into thread local
	// slot13 (byte 0x34, the dedup list Proc_74EFE0's gates
	// 13/14 scan); Decrease tail (@0x48CD50).
	static void State_74ED90(ScriptThread* t, void* args)
	{
		Trace("[master_control_particle_damage_ctrl] state 0x74ed90\n");
		if (t)
			ListPush65Word((uint32_t)t->CurrentLocalSlot(13), ArgWordAt(args, 0));
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74ED80 (method id 0x161, thread Proc_74ECC0):
	// plain tail-jmp to Decrease @0x48CD50 (verified: the
	// whole body is `mov ecx,[esp+4]; jmp 0x48cd50`).
	// Purpose: no-op message sink for the damage thread.
	static void State_74ED80(ScriptThread* t, void*)
	{
		Trace("[master_control_particle_damage_ctrl] state 0x74ed80\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7508E0 (method id 0x13C, thread Proc_74ECC0).
	// Purpose: purge spent damage entries, then hand the node
	// to Proc_74EFE0. Marker 0; loop over the params+0x04
	// list from local0: clone each element into local1
	// (Struct Clone @0x87AD80 from the element slot, Delete
	// old local1 @0x87AE10). When clone word5 is set and
	// word0 is a node tagged for unload (@0x88D490): marker 0
	// and op4-erase the element (index not advanced). When
	// word0 is set but word5's node is tagged: same erase.
	// When word5 is clear, or word0 is clear and word9 float
	// == -1.0f ([0x9B3364], ordered exact equality: native
	// ucomiss/lahf/test-0x44/jp, NaN counts as unequal):
	// marker 0 and erase. Otherwise index++. Marker 0 per
	// pass with the count recomputed. Exit (index >= count):
	// StoreMethodInformation @0x48CE10 (a2=0; Proc_74ECC0 ->
	// Proc_74EFE0, Global[269]); Decrease tail.
	static void State_7508E0(ScriptThread* t, void*)
	{
		Trace("[master_control_particle_damage_ctrl] state 0x7508e0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 0);
		for (;;)
		{
			if (t->CurrentLocalSlot(0) >= RawListCount(ParamWord(node, 0x4), 306))
				break;
			Marker(node, 0);
			{
				uint32_t* const elemWords = RawListElemPtr(ParamWord(node, 0x4), 306, t->CurrentLocalSlot(0));
				uint32_t* const clone = DamageStructCloneWords(elemWords);
				DamageStructDelete(t->CurrentLocalSlot(1));
				t->CurrentLocalSlot(1) = (int)(uintptr_t)clone;
				bool erased = false;
				bool advance = false;
				if (clone)
				{
					const uint32_t word5 = clone[5];
					const uint32_t word0 = clone[0];
					if (word5 != 0)
					{
						if (word0 != 0)
						{
							Node* const field0Node = IsRegisteredNode((Node*)(uintptr_t)word0)
								? (Node*)(uintptr_t)word0 : nullptr;
							if (field0Node && field0Node->GetIsTaggedForUnload())
							{
								Marker(node, 0);
								ListEraseAt306(ParamWord(node, 0x4), t->CurrentLocalSlot(0));
								erased = true;
							}
							else
							{
								Node* const field5Node = IsRegisteredNode((Node*)(uintptr_t)word5)
									? (Node*)(uintptr_t)word5 : nullptr;
								if (field5Node && field5Node->GetIsTaggedForUnload())
								{
									Marker(node, 0);
									ListEraseAt306(ParamWord(node, 0x4), t->CurrentLocalSlot(0));
									erased = true;
								}
								else
								{
									advance = true;
								}
							}
						}
						else
						{
							const float w9 = *reinterpret_cast<const float*>(&clone[9]);
							// Native ucomiss/lahf/test 0x44/jp: jp is taken
							// for every ordered non-equal value and for NaN,
							// so the erase fallthrough runs only when
							// w9 == -1.0f (ordered exact equality).
							if (w9 == -1.0f)
							{
								Marker(node, 0);
								ListEraseAt306(ParamWord(node, 0x4), t->CurrentLocalSlot(0));
								erased = true;
							}
							else
							{
								Node* const field5Node = IsRegisteredNode((Node*)(uintptr_t)word5)
									? (Node*)(uintptr_t)word5 : nullptr;
								if (field5Node && field5Node->GetIsTaggedForUnload())
								{
									Marker(node, 0);
									ListEraseAt306(ParamWord(node, 0x4), t->CurrentLocalSlot(0));
									erased = true;
								}
								else
								{
									advance = true;
								}
							}
						}
					}
					else
					{
						Marker(node, 0);
						ListEraseAt306(ParamWord(node, 0x4), t->CurrentLocalSlot(0));
						erased = true;
					}
				}
				if (advance && !erased)
					++t->CurrentLocalSlot(0);
			}
			Marker(node, 0);
		}
		StoreDamageThread(t, node);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x750A70 (method id 0x130, thread Proc_74ECC0).
	// Purpose: register a damage event into the frame node's
	// params+0x14 struct (marker 4 before each field group):
	// word0 = args[2], words1-3 = args[3..5], words6-8 =
	// (0,0,0) ([0x9B7084] vec3), word5 = args[1], word4 =
	// args[0], word9 = args[6]; marker 0, marker 4, op9-push
	// the struct clone into params+0x04 (Global[306]); marker
	// 0; when the list count is exactly 1, install
	// Proc_74EFE0 (@0x48CE10, a2=0); Decrease tail.
	static void State_750A70(ScriptThread* t, void* args)
	{
		Trace("[master_control_particle_damage_ctrl] state 0x750a70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const s = (uint32_t*)(uintptr_t)ParamWord(node, 0x14);
		Marker(node, 4);
		if (s)
			s[0] = ArgWordAt(args, 2);
		Marker(node, 4);
		if (s)
		{
			s[1] = ArgWordAt(args, 3);
			s[2] = ArgWordAt(args, 4);
			s[3] = ArgWordAt(args, 5);
		}
		Marker(node, 4);
		if (s)
		{
			s[6] = 0;
			s[7] = 0;
			s[8] = 0;
		}
		Marker(node, 4);
		if (s)
			s[5] = ArgWordAt(args, 1);
		Marker(node, 4);
		if (s)
			s[4] = ArgWordAt(args, 0);
		Marker(node, 4);
		if (s)
			s[9] = ArgWordAt(args, 6);
		Marker(node, 0);
		Marker(node, 4);
		DamageListPushClone(ParamWord(node, 0x4), s);
		Marker(node, 0);
		if (RawListCount(ParamWord(node, 0x4), 306) == 1)
			StoreDamageThread(t, node);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x750BC0 (method id 0x3FB, thread Proc_74ECC0).
	// Purpose: register a damage event (paired variant of
	// State_750A70): marker 4, word0 = 0; marker 4, words6-8
	// = args[2..4]; marker 4, words1-3 = (0,0,0); marker 4,
	// word5 = args[1]; marker 4, word4 = args[0]; marker 4,
	// word9 = args[5]; marker 0, marker 4, op9-push the
	// struct clone into params+0x04; marker 0; count == 1
	// installs Proc_74EFE0 (@0x48CE10); Decrease tail.
	static void State_750BC0(ScriptThread* t, void* args)
	{
		Trace("[master_control_particle_damage_ctrl] state 0x750bc0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const s = (uint32_t*)(uintptr_t)ParamWord(node, 0x14);
		Marker(node, 4);
		if (s)
			s[0] = 0;
		Marker(node, 4);
		if (s)
		{
			s[6] = ArgWordAt(args, 2);
			s[7] = ArgWordAt(args, 3);
			s[8] = ArgWordAt(args, 4);
		}
		Marker(node, 4);
		if (s)
		{
			s[1] = 0;
			s[2] = 0;
			s[3] = 0;
		}
		Marker(node, 4);
		if (s)
			s[5] = ArgWordAt(args, 1);
		Marker(node, 4);
		if (s)
			s[4] = ArgWordAt(args, 0);
		Marker(node, 4);
		if (s)
			s[9] = ArgWordAt(args, 5);
		Marker(node, 0);
		Marker(node, 4);
		DamageListPushClone(ParamWord(node, 0x4), s);
		Marker(node, 0);
		if (RawListCount(ParamWord(node, 0x4), 306) == 1)
			StoreDamageThread(t, node);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Purpose: Global[65] list ReturnNew/Delete/clear for the
	// Proc_74EFE0 thread's slot13/slot18 lists (native
	// ListType::ReturnNew @0x4C8A50 / Delete @0x8718D0 /
	// PerformOperation op3), plus the slot14 Global[401]
	// nearest-entry struct modelling (StructType ReturnNew
	// @0x87AE70 / Delete @0x87AE10, new-buffer model as in
	// DamageStructNew above).
	static void List65New(int& slot)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->ReturnNew((char*)&slot);
	}
	static void List65Delete(int& slot)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&slot);
	}
	static void List65Clear(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static uint32_t* NearestStructNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[401];
		const unsigned int size = type ? type->Size : 2;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void NearestStructDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
	}
	static uint32_t* NearestStructCloneWords(const uint32_t* srcWords)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[401];
		const unsigned int size = type ? type->Size : 2;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		return buf;
	}
	// Purpose: Global[356] nearest-list wrappers for the
	// frame node's params+0x10 list (op3 clear, op9 struct
	// push with the clone placeholder + op11 assign fixup,
	// op11 assign-at; PedPointsListPushClone precedent).
	static void List356Clear(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[356];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void List356Assign(const uint32_t listWord, const int index, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[356];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t word = listWord;
		int idx = index;
		int* pp[3] = { &idx, (int*)srcWords, (int*)&word };
		listType->PerformOperation(11, pp);
	}
	static void List356PushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[356];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t* const clone = NearestStructCloneWords(srcWords);
		uint32_t word = listWord;
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(uintptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		const int idx = RawListCount(listWord, 356) - 1;
		if (idx >= 0)
			List356Assign(listWord, idx, clone);
		delete[] clone;
	}
	// Purpose: Common params+0x84 node (distance anchor for
	// the nearest scan, @74F427/@74F774).
	static Node* Common84Node()
	{
		return ParamNode(CommonScriptNode, 0x84);
	}
	static float FloatOf(const uint32_t word)
	{
		return *reinterpret_cast<const float*>(&word);
	}
	static uint32_t FloatWordOf(const float value)
	{
		return *reinterpret_cast<const uint32_t*>(&value);
	}
	// Purpose: ConvertDirectionToWorldSpace (@0x88C9C0)
	// buffer [out3, in3] conversion on a node (bird_aictrl
	// Helper_496D00 layout precedent); returns zero when the
	// node is unavailable.
	static void ConvertDirWorld(Node* node, const float inX, const float inY, const float inZ,
	                            float& outX, float& outY, float& outZ)
	{
		outX = outY = outZ = 0.0f;
		int conv[6] = { 0, 0, 0, (int)FloatWordOf(inX), (int)FloatWordOf(inY), (int)FloatWordOf(inZ) };
		if (node)
			node->ConvertDirectionToWorldSpace(conv);
		outX = FloatOf((uint32_t)conv[0]);
		outY = FloatOf((uint32_t)conv[1]);
		outZ = FloatOf((uint32_t)conv[2]);
	}

	// Native 0x74EFE0 (thread handler for method 0x128,
	// AddLocal x18 = 22 words: tINTEGER x2, tEntity, tVECTOR,
	// tEntity, tVECTOR, tNUMBER x2, tTRUTH, list(entity)
	// Global[65], Global[401] struct, tNUMBER, tINTEGER x2,
	// list(entity) Global[65], tEntity x2, tINTEGER; slot
	// words: 0 idx, 1 idx, 2 entity, 3-5 vec, 6 entity,
	// 7-9 vec, 10 timer float, 11 float, 12 truth,
	// 13 list65, 14 struct401, 15 distSq float, 16 int (0x40),
	// 17 int idx, 18 list65, 19 entity, 20 entity, 21 int idx),
	// 0x74EFE0-0x750894 ret, jump table @0x750898 states
	// 0..14 -> 74F01A, 74F21F, 74F27A, 74F755, 74F94B,
	// 74FFDD, 7503D8, 75054E, 750659, 75073C, 75080F, 74F068
	// x2, 74F0A7 x2 (read from the table dwords).
	// Purpose: the particle-damage proximity thread. State 0
	// adjusts by 22, ReturnNews slot13/slot18 (Global[65])
	// and slot14 (Global[401]), then the common tail ages
	// the damage list via Helper_74EDE0 (gate 1), zeroes the
	// timer slot10, and when the damage list is empty
	// self-clears via StoreMethodInformation @0x48CDF0
	// (a2=-1; null handler) + gate 2. Rescan: marker 3,
	// clear the params+0x10 Global[356] nearest list,
	// marker 1, params+0x08 (best distSq) = 0, slot0 = 0.
	// LoopA per damage entry (marker 0): word0==0 entries
	// score |words6-8 - Common84 worldpos|^2 (gate 4);
	// word0 entries score |converted(words1-3) + worldpos -
	// Common84 worldpos|^2 (gate 3) into slot15; marker 3,
	// then keep the entry in the nearest list (append while
	// count < 5, updating params+0x08/+0x0C (best) when
	// slot15 >= best; else replace the best entry when
	// slot15 < best and rescan for the new best). After
	// LoopA (slot0 = 0): when a nearest entry remains,
	// slot16 = 0x40, slot17 = nearest[slot0].word0, slot2 =
	// damage[slot17].word0, slot3/slot7 = its vecs, centre =
	// converted(slot3)+worldpos(slot2) (or slot7 when slot2
	// is 0), poll property 2 on damage[slot17].word5, and
	// QuadTreeQuery (@0x486950 on tBuiltin) into slot18
	// (gate 5). LoopC walks slot18 (slot21): per element,
	// slots12/4/20 from HasPropertyId(Cache+0xCC) + polls,
	// TriggerGlobalScript 0xD7 chains (gates 6/7/8) or the
	// word9-clear when the polled node matches slot20;
	// tail (gate 9/10): when slot4 equals Cache params+0x3F0
	// list element 0x218 and slot12 is set, TriggerGlobal-
	// Script 0xF7 on element 10 and 0x130 on the frame node;
	// exhausted lists sleep 0.2s at state 11. States 11/12
	// (gate 12): slot10 += 0.2, slot0++, back to the
	// nearest-entry block. State 13 park (when no nearest
	// entry remains and count356 < 5): slot11 = 1 - count*0.2
	// slept via SetSleepTime; states 13/14 (gate 14):
	// slot10 += slot11, then dedup the damage list against
	// slot13 (op4 erases), clear slot13, and loop to the
	// common tail. Pop tail @0x750853 deletes slot13,
	// slot14, slot18, StackSize -= 22, PopFromCallstack.
	// Scratch locals are hoisted (goto-entry states 3-10
	// resume mid-loop; values are re-assigned at each site).
	static void Proc_74EFE0(ScriptThread* t)
	{
		Trace("[master_control_particle_damage_ctrl] thread 0x74efe0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t* elemWords = nullptr;
		uint32_t* nearestWords = nullptr;
		Node* scratchNode = nullptr;
		Node* scratchNode2 = nullptr;
		uint32_t scratchWord = 0;
		uint32_t scratchWord2 = 0;
		uint32_t pollOut = 0;
		uint32_t pollOut2 = 0;
		uint32_t pollOut3 = 0;
		float distX = 0.0f;
		float distY = 0.0f;
		float distZ = 0.0f;
		float convX = 0.0f;
		float convY = 0.0f;
		float convZ = 0.0f;
		uint32_t trigBuf[11] = {};
		int qtBuf[7] = {};
		Vector4f wpVec(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f wpVec2(0.0f, 0.0f, 0.0f, 0.0f);
		auto slotF = [&](const int byteOff) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(byteOff / 4));
		};
		auto popTail = [&]() {
			List65Delete(t->CurrentLocalSlot(13));
			NearestStructDelete(t->CurrentLocalSlot(14));
			List65Delete(t->CurrentLocalSlot(18));
			for (int i = 0; i < 22; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto damageWords = [&]() -> uint32_t* {
			return RawListElemPtr(ParamWord(node, 0x4), 306, t->CurrentLocalSlot(17));
		};
		auto nearestWordsAt = [&](const int index) -> uint32_t* {
			return RawListElemPtr(ParamWord(node, 0x10), 356, index);
		};
		if (state < 0 || state > 14)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11:
		case 12: goto blockGate11;
		case 13:
		case 14: goto blockGate13;
		}
	blockGate11:
		if (!gate(12))
			return;
		slotF(0x28) += 0.2f;
		++t->CurrentLocalSlot(0);
		goto blockB;
	blockGate13:
		if (!gate(14))
			return;
		slotF(0x28) = slotF(0x2c) + slotF(0x28);
		goto blockDedup;
	blockInit:
		t->AdjustStackSize(0x16);
		List65New(t->CurrentLocalSlot(13));
		NearestStructNew(t->CurrentLocalSlot(14));
		List65New(t->CurrentLocalSlot(18));
	blockCommon:
	{
		uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(10) };
		ScriptThread::CurrentScriptNode = node;
		Helper_74EDE0(t, buf);
	}
	blockGate1:
		if (!gate(1))
			return;
		slotF(0x28) = 0.0f;
		Marker(node, 0);
		if (RawListCount(ParamWord(node, 0x4), 306) == 0)
		{
			if (t)
				t->StoreMethodInformation(&Proc_74EFE0, -1, nullptr, node, nullptr);
		blockGate2:
			if (!gate(2))
				return;
		}
		Marker(node, 3);
		List356Clear(ParamWord(node, 0x10));
		Marker(node, 1);
		SetParamWord(node, 0x8, 0);
		t->CurrentLocalSlot(0) = 0;
	blockLoopAHead:
		Marker(node, 0);
		if (t->CurrentLocalSlot(0) > RawListCount(ParamWord(node, 0x4), 306) - 1)
		{
			t->CurrentLocalSlot(0) = 0;
			goto blockB;
		}
		Marker(node, 0);
		elemWords = RawListElemPtr(ParamWord(node, 0x4), 306, t->CurrentLocalSlot(0));
		if (!elemWords || elemWords[0] == 0)
			goto blockPathB;
		Marker(node, 0);
		scratchNode = IsRegisteredNode((Node*)(uintptr_t)elemWords[0])
			? (Node*)(uintptr_t)elemWords[0] : nullptr;
		if (scratchNode)
			scratchNode->GetWorldPos(wpVec);
		Marker(node, 0);
		Marker(node, 0);
		ConvertDirWorld(scratchNode, FloatOf(elemWords[1]), FloatOf(elemWords[2]),
		                FloatOf(elemWords[3]), convX, convY, convZ);
		elemWords = RawListElemPtr(ParamWord(node, 0x4), 306, t->CurrentLocalSlot(0));
		scratchNode2 = Common84Node();
		if (scratchNode2)
			scratchNode2->GetWorldPos(wpVec2);
		if (elemWords)
		{
			distX = (convX + wpVec.x) - wpVec2.x;
			distY = (convY + wpVec.y) - wpVec2.y;
			distZ = (convZ + wpVec.z) - wpVec2.z;
		}
		slotF(0x3c) = distX * distX + distY * distY + distZ * distZ;
	blockGate3:
		if (!gate(3))
			return;
		goto blockAfterGate;
	blockPathB:
		Marker(node, 0);
		scratchNode2 = Common84Node();
		if (scratchNode2)
			scratchNode2->GetWorldPos(wpVec2);
		elemWords = RawListElemPtr(ParamWord(node, 0x4), 306, t->CurrentLocalSlot(0));
		if (elemWords)
		{
			distX = FloatOf(elemWords[6]) - wpVec2.x;
			distY = FloatOf(elemWords[7]) - wpVec2.y;
			distZ = FloatOf(elemWords[8]) - wpVec2.z;
		}
		slotF(0x3c) = distX * distX + distY * distY + distZ * distZ;
	blockGate4:
		if (!gate(4))
			return;
	blockAfterGate:
		Marker(node, 3);
		if (RawListCount(ParamWord(node, 0x10), 356) < 5)
		{
			if (uint32_t* const s401 = (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(14))
			{
				s401[0] = (uint32_t)t->CurrentLocalSlot(0);
				s401[1] = (uint32_t)t->CurrentLocalSlot(15);
			}
			if (FloatOf(ParamWord(node, 0x8)) <= slotF(0x3c))
			{
				Marker(node, 1);
				SetParamWord(node, 0x8, (uint32_t)t->CurrentLocalSlot(15));
				Marker(node, 3);
				Marker(node, 2);
				SetParamWord(node, 0xc, (uint32_t)RawListCount(ParamWord(node, 0x10), 356));
			}
			Marker(node, 3);
			List356PushClone(ParamWord(node, 0x10),
			                 (const uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(14));
			++t->CurrentLocalSlot(0);
		}
		else
		{
			if (slotF(0x3c) < FloatOf(ParamWord(node, 0x8)))
			{
				if (uint32_t* const s401 = (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(14))
				{
					s401[0] = (uint32_t)t->CurrentLocalSlot(0);
					s401[1] = (uint32_t)t->CurrentLocalSlot(15);
				}
				Marker(node, 3);
				List356Assign(ParamWord(node, 0x10), (int)ParamWord(node, 0xc),
				              (const uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(14));
				Marker(node, 1);
				SetParamWord(node, 0x8, 0);
				t->CurrentLocalSlot(1) = 0;
				Marker(node, 3);
				if (t->CurrentLocalSlot(1) <= RawListCount(ParamWord(node, 0x10), 356) - 1)
				{
					for (;;)
					{
						Marker(node, 3);
						nearestWords = nearestWordsAt(t->CurrentLocalSlot(1));
						if (nearestWords && FloatOf(ParamWord(node, 0x8)) <= FloatOf(nearestWords[1]))
						{
							Marker(node, 3);
							Marker(node, 1);
							SetParamWord(node, 0x8, nearestWords[1]);
							Marker(node, 2);
							SetParamWord(node, 0xc, (uint32_t)t->CurrentLocalSlot(1));
						}
						++t->CurrentLocalSlot(1);
						Marker(node, 3);
						if (t->CurrentLocalSlot(1) > RawListCount(ParamWord(node, 0x10), 356) - 1)
							break;
					}
				}
			}
			++t->CurrentLocalSlot(0);
		}
		goto blockLoopAHead;
	blockB:
		Marker(node, 3);
		if (t->CurrentLocalSlot(0) <= RawListCount(ParamWord(node, 0x10), 356) - 1)
		{
			t->CurrentLocalSlot(16) = 0x40;
			Marker(node, 3);
			nearestWords = nearestWordsAt(t->CurrentLocalSlot(0));
			t->CurrentLocalSlot(17) = nearestWords ? (int)nearestWords[0] : 0;
			Marker(node, 0);
			elemWords = damageWords();
			t->CurrentLocalSlot(2) = elemWords ? (int)elemWords[0] : 0;
			Marker(node, 0);
			Marker(node, 3);
			elemWords = damageWords();
			if (elemWords)
			{
				slotF(0xc) = FloatOf(elemWords[1]);
				slotF(0x10) = FloatOf(elemWords[2]);
				slotF(0x14) = FloatOf(elemWords[3]);
			}
			Marker(node, 0);
			Marker(node, 3);
			elemWords = damageWords();
			if (elemWords)
			{
				slotF(0x1c) = FloatOf(elemWords[6]);
				slotF(0x20) = FloatOf(elemWords[7]);
				slotF(0x24) = FloatOf(elemWords[8]);
			}
			scratchWord = (uint32_t)t->CurrentLocalSlot(2);
			scratchNode = (scratchWord && IsRegisteredNode((Node*)(uintptr_t)scratchWord))
				? (Node*)(uintptr_t)scratchWord : nullptr;
			if (scratchWord != 0)
			{
				if (scratchNode)
					scratchNode->GetWorldPos(wpVec);
				ConvertDirWorld(scratchNode, slotF(0xc), slotF(0x10), slotF(0x14),
				                convX, convY, convZ);
				distX = convX + wpVec.x;
				distY = convY + wpVec.y;
				distZ = convZ + wpVec.z;
			}
			else
			{
				distX = slotF(0x1c);
				distY = slotF(0x20);
				distZ = slotF(0x24);
			}
			Marker(node, 0);
			Marker(node, 3);
			elemWords = damageWords();
			scratchNode2 = (elemWords && elemWords[5] && IsRegisteredNode((Node*)(uintptr_t)elemWords[5]))
				? (Node*)(uintptr_t)elemWords[5] : nullptr;
			pollOut = 0;
			PollEntityProp_869E80(scratchNode2, 2, pollOut);
			qtBuf[0] = 0;
			qtBuf[1] = (int)FloatWordOf(distX);
			qtBuf[2] = (int)FloatWordOf(distY);
			qtBuf[3] = (int)FloatWordOf(distZ);
			qtBuf[4] = (int)pollOut;
			qtBuf[5] = t->CurrentLocalSlot(16);
			qtBuf[6] = 0;
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(qtBuf);
			List65Delete(t->CurrentLocalSlot(18));
			t->CurrentLocalSlot(18) = qtBuf[0];
			goto blockGate5;
		}
		Marker(node, 3);
		if (RawListCount(ParamWord(node, 0x10), 356) >= 5)
			goto blockDedup;
	{
		const float sleepLen = 1.0f - (float)RawListCount(ParamWord(node, 0x10), 356) * 0.2f;
		slotF(0x2c) = sleepLen;
		t->SetCurrentStackState(13);
		t->SetSleepTime(sleepLen, false);
		return;
	}
	blockGate5:
		if (!gate(5))
			return;
		t->CurrentLocalSlot(21) = -1;
	blockLoopCHead:
		++t->CurrentLocalSlot(21);
		if (t->CurrentLocalSlot(21) >= RawListCount((uint32_t)t->CurrentLocalSlot(18), 65))
			goto blockSleep11;
		t->CurrentLocalSlot(19) = (int)RawListElemWord((uint32_t)t->CurrentLocalSlot(18), 65,
		                                               t->CurrentLocalSlot(21));
		t->CurrentLocalSlot(12) = 0;
		scratchWord = (uint32_t)t->CurrentLocalSlot(19);
		scratchNode = (scratchWord && IsRegisteredNode((Node*)(uintptr_t)scratchWord))
			? (Node*)(uintptr_t)scratchWord : nullptr;
		if (scratchNode && HasPropId(scratchNode, ParamWord(CacheScriptNode, 0xcc)))
		{
			pollOut = 0;
			PollEntityProp_869E80(scratchNode, 0, pollOut);
			if (pollOut == 0)
				t->CurrentLocalSlot(12) = 1;
		}
		Marker(node, 0);
		Marker(node, 3);
		elemWords = damageWords();
		t->CurrentLocalSlot(6) = elemWords ? (int)elemWords[5] : 0;
		Marker(node, 0);
		Marker(node, 3);
		elemWords = damageWords();
		t->CurrentLocalSlot(20) = elemWords ? (int)elemWords[4] : 0;
		if (t->CurrentLocalSlot(12) == 0)
		{
			if (!HasPropId(scratchNode, ParamWord(CacheScriptNode, 0x1a8)))
			{
				scratchWord2 = (uint32_t)t->CurrentLocalSlot(6);
				scratchNode2 = (scratchWord2 && IsRegisteredNode((Node*)(uintptr_t)scratchWord2))
					? (Node*)(uintptr_t)scratchWord2 : nullptr;
				pollOut = 0;
				PollWord_86A6A0(scratchNode2, 0x8c4, pollOut);
				if (scratchNode)
					scratchNode->GetWorldPos(wpVec);
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					trigBuf[0] = pollOut;
					trigBuf[1] = (uint32_t)t->CurrentLocalSlot(20);
					trigBuf[2] = (uint32_t)t->CurrentLocalSlot(6);
					trigBuf[3] = 0;
					trigBuf[4] = FloatWordOf(zeroVec.x);
					trigBuf[5] = FloatWordOf(zeroVec.y);
					trigBuf[6] = FloatWordOf(zeroVec.z);
					trigBuf[7] = FloatWordOf(wpVec.x);
					trigBuf[8] = FloatWordOf(wpVec.y);
					trigBuf[9] = FloatWordOf(wpVec.z);
					trigBuf[10] = 0;
				}
				if (scratchNode)
					scratchNode->TriggerGlobalScript(0xd7, trigBuf);
			blockGate8:
				if (!gate(8))
					return;
			}
			else
			{
				scratchWord2 = (uint32_t)t->CurrentLocalSlot(6);
				scratchNode2 = (scratchWord2 && IsRegisteredNode((Node*)(uintptr_t)scratchWord2))
					? (Node*)(uintptr_t)scratchWord2 : nullptr;
				pollOut = 0;
				PollWord_86A6A0(scratchNode2, 0x8c4, pollOut);
				pollOut2 = 0;
				PollWord_86A6A0(scratchNode, 0x698, pollOut2);
				scratchWord = pollOut2;
				scratchNode2 = (scratchWord && IsRegisteredNode((Node*)(uintptr_t)scratchWord))
					? (Node*)(uintptr_t)scratchWord : nullptr;
				pollOut3 = 0;
				PollWord_86A6A0(scratchNode2, 0x69d, pollOut3);
				if (scratchNode)
					scratchNode->GetWorldPos(wpVec);
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					trigBuf[0] = pollOut;
					trigBuf[1] = (uint32_t)t->CurrentLocalSlot(20);
					trigBuf[2] = (uint32_t)t->CurrentLocalSlot(6);
					trigBuf[3] = pollOut3;
					trigBuf[4] = FloatWordOf(zeroVec.x);
					trigBuf[5] = FloatWordOf(zeroVec.y);
					trigBuf[6] = FloatWordOf(zeroVec.z);
					trigBuf[7] = FloatWordOf(wpVec.x);
					trigBuf[8] = FloatWordOf(wpVec.y);
					trigBuf[9] = FloatWordOf(wpVec.z);
					trigBuf[10] = 0;
				}
				if (scratchNode)
					scratchNode->TriggerGlobalScript(0xd7, trigBuf);
			blockGate7:
				if (!gate(7))
					return;
			}
		}
		else
		{
			pollOut2 = 0;
			PollWord_86A6A0(scratchNode, 0x698, pollOut2);
			scratchWord = pollOut2;
			scratchNode2 = (scratchWord && IsRegisteredNode((Node*)(uintptr_t)scratchWord))
				? (Node*)(uintptr_t)scratchWord : nullptr;
			pollOut = 0;
			PollEntityProp_869E80(scratchNode2, 0x64, pollOut);
			if (pollOut == 0)
			{
				scratchWord2 = (uint32_t)t->CurrentLocalSlot(6);
				scratchNode2 = (scratchWord2 && IsRegisteredNode((Node*)(uintptr_t)scratchWord2))
					? (Node*)(uintptr_t)scratchWord2 : nullptr;
				pollOut = 0;
				PollWord_86A6A0(scratchNode2, 0x8c4, pollOut);
				pollOut2 = 0;
				PollWord_86A6A0(scratchNode, 0x698, pollOut2);
				scratchWord = pollOut2;
				scratchNode2 = (scratchWord && IsRegisteredNode((Node*)(uintptr_t)scratchWord))
					? (Node*)(uintptr_t)scratchWord : nullptr;
				pollOut3 = 0;
				PollWord_86A6A0(scratchNode2, 0x69d, pollOut3);
				if (scratchNode)
					scratchNode->GetWorldPos(wpVec);
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					trigBuf[0] = pollOut;
					trigBuf[1] = (uint32_t)t->CurrentLocalSlot(20);
					trigBuf[2] = (uint32_t)t->CurrentLocalSlot(6);
					trigBuf[3] = pollOut3;
					trigBuf[4] = FloatWordOf(zeroVec.x);
					trigBuf[5] = FloatWordOf(zeroVec.y);
					trigBuf[6] = FloatWordOf(zeroVec.z);
					trigBuf[7] = FloatWordOf(wpVec.x);
					trigBuf[8] = FloatWordOf(wpVec.y);
					trigBuf[9] = FloatWordOf(wpVec.z);
					trigBuf[10] = 0;
				}
				if (scratchNode)
					scratchNode->TriggerGlobalScript(0xd7, trigBuf);
			blockGate6:
				if (!gate(6))
					return;
			}
			else if ((uint32_t)t->CurrentLocalSlot(19) == (uint32_t)t->CurrentLocalSlot(20))
			{
				Marker(node, 0);
				Marker(node, 3);
				elemWords = damageWords();
				if (elemWords)
					elemWords[9] = 0;
			}
		}
		Marker(CacheScriptNode, 0xdc);
		if ((uint32_t)t->CurrentLocalSlot(6) != RawListElemWord(ParamWord(CacheScriptNode, 0x3f0), 65, 0x218)
			|| t->CurrentLocalSlot(12) == 0)
			goto blockLoopCHead;
		Marker(CacheScriptNode, 0xdc);
		scratchWord = (uint32_t)t->CurrentLocalSlot(19);
		scratchNode = (scratchWord && IsRegisteredNode((Node*)(uintptr_t)scratchWord))
			? (Node*)(uintptr_t)scratchWord : nullptr;
		pollOut = 0;
		PollWord_86A6A0(scratchNode, 0x69f, pollOut);
		scratchNode2 = RawListElemNode(ParamWord(CacheScriptNode, 0x3f0), 65, 10);
		if (scratchNode2)
		{
			trigBuf[0] = pollOut;
			scratchNode2->TriggerGlobalScript(0xf7, trigBuf);
		}
	blockGate9:
		if (!gate(9))
			return;
		Marker(CacheScriptNode, 0xdc);
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			trigBuf[0] = FloatWordOf((float)t->CurrentLocalSlot(20));
			trigBuf[1] = RawListElemWord(ParamWord(CacheScriptNode, 0x3f0), 65, 10);
			trigBuf[2] = FloatWordOf((float)t->CurrentLocalSlot(19));
			trigBuf[3] = FloatWordOf(zeroVec.x);
			trigBuf[4] = FloatWordOf(zeroVec.y);
			trigBuf[5] = FloatWordOf(zeroVec.z);
			trigBuf[6] = 0x40900000u;
		}
		if (node)
			node->TriggerGlobalScript(0x130, trigBuf);
	blockGate10:
		if (!gate(10))
			return;
		goto blockLoopCHead;
	blockSleep11:
		t->SetCurrentStackState(11);
		t->SetSleepTime(0.2f, false);
		return;
	blockDedup:
		t->CurrentLocalSlot(0) = 0;
		if (RawListCount((uint32_t)t->CurrentLocalSlot(13), 65) > 0)
		{
			for (;;)
			{
				t->CurrentLocalSlot(1) = 0;
				Marker(node, 0);
				if (t->CurrentLocalSlot(1) < RawListCount(ParamWord(node, 0x4), 306))
				{
					for (;;)
					{
						Marker(node, 0);
						elemWords = RawListElemPtr(ParamWord(node, 0x4), 306, t->CurrentLocalSlot(1));
						scratchWord = RawListElemWord((uint32_t)t->CurrentLocalSlot(13), 65,
						                              t->CurrentLocalSlot(0));
						if (elemWords && elemWords[0] == scratchWord)
						{
							Marker(node, 0);
							ListEraseAt306(ParamWord(node, 0x4), t->CurrentLocalSlot(1));
						}
						else
						{
							++t->CurrentLocalSlot(1);
						}
						Marker(node, 0);
						if (t->CurrentLocalSlot(1) >= RawListCount(ParamWord(node, 0x4), 306))
							break;
					}
				}
				++t->CurrentLocalSlot(0);
				if (t->CurrentLocalSlot(0) >= RawListCount((uint32_t)t->CurrentLocalSlot(13), 65))
					break;
			}
		}
		List65Clear((uint32_t)t->CurrentLocalSlot(13));
		goto blockCommon;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_particle_damage_ctrl", "Node", false, true);

		inst->AddMember(0xcd5, nullptr, 0);
		inst->AddMember(0xcd6, nullptr, 0);
		inst->AddMember(0xcd7, nullptr, 0);
		inst->AddMember(0xcd8, nullptr, 0);
		inst->AddMember(0xcd9, nullptr, 0);

		inst->AddMethod(0x128, &Proc_74EFE0, &State_74ED90);
		inst->AddMethod(0x130, &Proc_74ECC0, &State_750A70);
		inst->AddMethod(0x13c, &Proc_74ECC0, &State_7508E0);
		inst->AddMethod(0x161, &Proc_74ECC0, &State_74ED80);
		inst->AddMethod(0x3fb, &Proc_74ECC0, &State_750BC0);

		inst->AddLocal(&Proc_74ECC0, tINTEGER);
		inst->AddLocal(&Proc_74ECC0, (DataType*)GlobalScriptsArray[326]);
		inst->AddLocal(&Proc_74EFE0, tINTEGER);
		inst->AddLocal(&Proc_74EFE0, tINTEGER);
		inst->AddLocal(&Proc_74EFE0, tEntity);
		inst->AddLocal(&Proc_74EFE0, tVECTOR);
		inst->AddLocal(&Proc_74EFE0, tEntity);
		inst->AddLocal(&Proc_74EFE0, tVECTOR);
		inst->AddLocal(&Proc_74EFE0, tNUMBER);
		inst->AddLocal(&Proc_74EFE0, tNUMBER);
		inst->AddLocal(&Proc_74EFE0, tTRUTH);
		inst->AddLocal(&Proc_74EFE0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_74EFE0, (DataType*)GlobalScriptsArray[401]);
		inst->AddLocal(&Proc_74EFE0, tNUMBER);
		inst->AddLocal(&Proc_74EFE0, tINTEGER);
		inst->AddLocal(&Proc_74EFE0, tINTEGER);
		inst->AddLocal(&Proc_74EFE0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_74EFE0, tEntity);
		inst->AddLocal(&Proc_74EFE0, tEntity);
		inst->AddLocal(&Proc_74EFE0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_particle_damage_ctrl::Create();
