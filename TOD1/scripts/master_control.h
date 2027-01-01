// master_control script class.
//
// Native ctor 0x72EE70 in the unpacked EXE (objdump: the
// "master_control" string at 0x9C657C is pushed at 0x72EE9B and
// Scriptbaked ctor 0x48A530 is called at 0x72EEA2 with
// ("master_control" @0x9C657C, "Node" @0x9BDE64, 0, 1), i.e.
// ("master_control", "Node", false, true) as below; field_60 is
// stored at 0x72EEB8: movl $0x72BCE0,0x60(%esi)). Then 72 AddMember
// calls (0x48AF10; order/defaults verified against the ctor push
// triples and unchanged), 37 AddMethod calls (0x48A690; push order
// per triple is state, thread, id -- port AddMethod(id, thread,
// state)) and 13 AddLocal calls (0x48A700; push order is type,
// proc). Local types are the DataType* globals the ctor loads:
// [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity, [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3B884]=GlobalScriptsArray[56]
// ("s_waiting_decal"), [0xA3B8B4]=GlobalScriptsArray[68]
// ("s_waiting_particle").
//
// Thread-handler round: Proc_72BCE0 (0x72BCE0-0x72BD59, field_60)
// is ported below (AdjustStackSize(5) park; verified by disasm: its
// body has no _86B4B0 markers and no params-slot stores -- the
// params-slot writes for its methods are in the paired State_*
// bodies, plus State_72C580/helper 72B530 which fills the
// controller slots). Proc_72C650 (0x72C650-0x72D45D ret, jump table @0x72D460
// states 0..26, int3 pad to 0x72D4D0) is now ported below (see its
// comment for the full decode; the three earlier blockers --
// ControlSetup queries, script-local helper 0x72A870, struct-local
// list ops -- are resolved there). Paired states ported with
// Proc_72BCE0 (all terminate in the native
// DecreaseStateMessageCount tail): State_72C160, State_72C410,
// State_72C5A0, State_72BD60, State_72BD70, State_72BDE0,
// State_72BE50, State_72EDE0, State_72C100, State_72C250,
// State_72C630. Paired states ported with
// Proc_72C650: State_72D7D0, State_72D870, State_72D690,
// State_72D5F0, State_72DBE0, State_72D730, State_72DA90,
// State_72DC80, State_72D9E0, State_72D910, State_72DB30,
// State_72DFE0, State_72E020, State_72D4D0, State_72E070,
// State_72DD20, State_72D580 (helper 0x72AA80), State_72BEC0,
// State_72D5D0, State_72D540, State_72D500, State_72D520,
// State_72D560. State_72EE40 is ported (helper 0x72E0A0, via the
// dedicated s_blockload push helper) and State_72EE10 (helper
// 0x72E350) is ported too (see Helper_72E350's comment for the list
// walk, cursor rotation, property-copy receivers and the nested
// s_genericres loop), so every registered handler has a body.
// Note that the old
// "SecuROM VM thunk" census for 72ADB0/72AE10/72A690/72A780/72BB70
// came from the pre-GOG dump; in TOD-GOG the real plaintext bodies sit
// at those VAs and are ported above.
#include <cstddef>
#include <cstring>

class master_control : public Scriptbaked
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

	//  Port-side validation: slots whose producer has not run
	//  yet (State_72C580/helper 72B530, ported below, fills
	//  MasterControl's controller slots when it runs) hold
	//  member-default words, not nodes — dereferencing them
	//  crashes (observed State_72C5A0 sending to
	//  params[0x2C] == 2). Only live registered entities pass.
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
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Native 0x869E60 thunk: node->m_ScriptEntity->Script->_48A7E0(
	// node, scriptId, args) -- direct send, no TriggerGlobalScript
	// fallback. Null guards are port-side.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Native 0x72BCE0 (field_60; thread handler for 13 methods,
	// AddLocal x5), 0x72BCE0-0x72BD59 ret, int3 pad to 0x72BD60; no
	// jump table (cmp/dec chain on [thread+0x40]+8 state).
	// state 0: AdjustStackSize(5) (0x48E6A0), then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x72BD12: StackSize -= 5
	//   ([thread+0x34] addw $-5, matching the state-0 Adjust(5)),
	//   then PopFromCallstack (0x48E470 tail jmp). Park @0x72BD29:
	//   state=1, clear SleepRealTime/set Sleeping, deadline -1 at
	//   [thread+0x2c] (native also calls GetSceneTime 0x48CD00 on
	//   this path and discards the result; omitted here, as in
	//   character_sentry_ai Proc_5C90F0). No _86B4B0 markers and no
	//   params-slot stores occur anywhere in this body.
	static void Proc_72BCE0(ScriptThread* t)
	{
		Trace("[master_control] thread 0x72BCE0\n");
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->AdjustStackSize(5);
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->DecrementStackSize();
					t->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// ControlSetup queries from Proc_72C650 (instance = the
	// params[0xD0] node). The repo methods
	// (TOD1/ControlSetup.cpp: IsControlDown @610000,
	// IsControlPressed @7231F0, IsControlPressed_Impl @925370)
	// are private and this header is included inside
	// LoadScripts(), so including ControlSetup.h would define a
	// function-local LoadScripts()::ControlSetup with a distinct
	// mangled name. Declare the global methods' symbols directly
	// instead (first argument is the member 'this'; same
	// asm-shim device as character_sentry_ai's
	// SetUsingModifiedFaction_5A1E00).
	//  Real member declarations (thiscall: this in ECX, cast-receiver
	//  calls below): a static/free declaration with an asm label does
	//  NOT set ECX (observed crash: IsControlDown with garbage this).
	void IsControlDown_610000(int* args)
		asm("_ZNK12ControlSetup13IsControlDownEPi");
	void IsControlPressed_7231F0(int* args)
		asm("_ZNK12ControlSetup16IsControlPressedEPi");
	bool IsControlPressed_Impl_925370(float control)
		asm("_ZNK12ControlSetup21IsControlPressed_ImplEf");

	// Native 0x72A870-0x72AA76 ret (script-local helper called only
	// from Proc_72C650 state 0, with CurrentScriptNode preset to
	// the frame node and buf[0] = CommonScriptNode params[0x84]
	// word; the thread argument is never read). Callees (all known
	// idioms): 86A130 HasPropertyId x2, 86A6A0
	// GetScriptEntityPropertyValue x4, 86A6C0 CallPropertySetter
	// x1, 86B4B0 x3, 869E60 send x1. Logic: if buf[0]==0 return.
	// Let N = CurrentScriptNode params[0x2C] node; if N
	// params[0x150] word v150 != 0: HasPropertyId(Cache
	// params[0xE8]) on the v150 node; on hit property 0x69F of
	// the v150 node -> w, then CallPropertySetter(0x28,
	// {N params float 0x154}) on w; on miss the same setter call
	// on the v150 node itself. Common tail: N _86B4B0(0x4C);
	// N params[0x150] = buf[0]; HasPropertyId(Cache params[0xE8])
	// again on the new params[0x150] node; property 0x28 poll on
	// (hit ? the property-0x69F node : the params[0x150] node);
	// N _86B4B0(0x4D); N params float[0x154] = poll; send -8 with
	// buf {N params[0x150], 0, 1.25f ([0x9BF2A4]), 0.0f, 1.25f}
	// to Cache params[0x260] node params[0x14]. Native re-reads
	// params[0x150] at each use; mirrored below.
	static void Helper_72A870(ScriptThread*, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		if (buf[0] == 0)
			return;
		Node* const n2c = ParamNode(node, 0x2c);
		if (ParamWord(n2c, 0x150) != 0)
		{
			Node* const n150 = ParamNode(n2c, 0x150);
			uint32_t ga[2] = { 0, ParamWord(CacheScriptNode, 0xe8) };
			if (n150 && n150->m_ScriptEntity)
				n150->HasPropertyId(reinterpret_cast<int*>(ga));
			Node* setterNode = n150;
			if (ga[0] != 0 && n150)
			{
				uint32_t outWord = ParamWord(n2c, 0x150);
				n150->GetScriptEntityPropertyValue(0x69f, (uint8_t*)&outWord);
				setterNode = (Node*)(uintptr_t)outWord;
			}
			//  Port-side validation: the property-0x69F word may be a
			//  tagged/non-node word in this tree (observed crash in
			//  CallPropertySetter with an odd garbage pointer).
			if (!IsRegisteredNode(setterNode))
				setterNode = nullptr;
			if (setterNode)
			{
				const float value = ParamFloat(n2c, 0x154);
				setterNode->CallPropertySetter(0x28, &value);
			}
		}
		if (n2c)
			n2c->_86B4B0(0x4c);
		SetParamWord(n2c, 0x150, buf[0]);
		{
			Node* const n150 = ParamNode(n2c, 0x150);
			uint32_t ga[2] = { 0, ParamWord(CacheScriptNode, 0xe8) };
			if (n150 && n150->m_ScriptEntity)
				n150->HasPropertyId(reinterpret_cast<int*>(ga));
			uint32_t outWord = ParamWord(n2c, 0x150);
			float outFloat = 0.0f;
			if (ga[0] != 0)
			{
				if (n150)
					n150->GetScriptEntityPropertyValue(0x69f, (uint8_t*)&outWord);
				Node* const pollNode = (Node*)(uintptr_t)outWord;
				if (IsRegisteredNode(pollNode))
					pollNode->GetScriptEntityPropertyValue(0x28, (uint8_t*)&outFloat);
			}
			else if (n150)
			{
				n150->GetScriptEntityPropertyValue(0x28, (uint8_t*)&outFloat);
			}
			if (n2c)
				n2c->_86B4B0(0x4d);
			SetParamWord(n2c, 0x154, *reinterpret_cast<const uint32_t*>(&outFloat));
		}
		{
			const float f125 = 1.25f;
			uint32_t sendBuf[5] = { ParamWord(n2c, 0x150), 0,
				*reinterpret_cast<const uint32_t*>(&f125), 0,
				*reinterpret_cast<const uint32_t*>(&f125) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -8, sendBuf);
		}
	}

	// Native 0x72ADB0-0x72ADFC ret (script-local helper called from
	// State_72BEC0 and State_72D5D0 with (thread, 0); the 0 argument
	// is reused as the Helper_72A870 buffer). In TOD-GOG the real body
	// sits here (the old dump had a SecuROM thunk). edi = thread,
	// esi = CurrentScriptNode params. Call Helper_72A870(thread,
	// {Common params[0x84]}); bail if saved callstack. Then
	// params[0x2C] _86B4B0(0x52), its params[0x168] = 0, send -7 to
	// params[0x2C].
	static void Helper_72ADB0(ScriptThread* t)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { ParamWord(CommonScriptNode, 0x84) };
		Helper_72A870(t, buf);
		if (t && t->HasSavedCallStack())
			return;
		if (Node* const n2c = ParamNode(node, 0x2c))
		{
			n2c->_86B4B0(0x52);
			SetParamWord(n2c, 0x168, 0);
			SendScript(n2c, -7, nullptr);
		}
	}

	// Script-local modelling of the native StructType ops used by
	// Proc_72C650 on locals 6/7 (s_waiting_decal
	// GlobalScriptsArray[56] / s_waiting_particle [68]): 87AE70
	// ReturnNew (allocate Size*4, store into the slot, per-field
	// ReturnNew), 87AE10 Delete (per-field Delete, then free --
	// the slot is NOT nulled), 87AD80 Clone (entry is jmp
	// *[0x12AEB20]=0x012F9730, a .securom VM block; the plaintext
	// continuation @87AD96 is the body -- allocate, per-field
	// Clone, store into *to -- resolving exactly like the
	// ListType::Clone precedent @8717D0 -> VM block @75E69B ->
	// continuation @8717E1, whose register setup at @87AD80-90
	// (eax=[this+0x40]=Size, ecx=*src, also saved for the field
	// loop) is consumed verbatim by @87AD96).
	// StructType now carries those bodies itself (TOD1/StructType.cpp
	// overrides ReturnNew/Delete/Clone/CopyAndAllocate/
	// CopyNoAllocate), so these helpers only own the allocation and
	// forward to the type's overrides: ReturnNew zeroes the record
	// and default-initializes every field, Delete runs the per-field
	// deletes, Clone copies field by field. Both structs here have
	// plain vector/integer/entity/quaternion fields (s_waiting_decal =
	// vector,vector,integer (7 dwords); s_waiting_particle = entity,
	// entity,vector,quaternion (9 dwords); DataType::Size carries
	// those totals), so the type ops reduce to zero-init plus a
	// per-field copy and the builtin ReturnNew calls.
	// Buffers are new[]'d here and delete[]'d in Delete (native
	// uses the game allocator; not script-observable).
	static StructType* WaitingStructType(const int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		return (type && type->TypeId == DataType::TYPE_STRUCT) ? (StructType*)type : nullptr;
	}
	static uint32_t* WaitingStructNew(const int globalIndex, int& slot)
	{
		if (StructType* const type = WaitingStructType(globalIndex))
			return type->NewRecordHandle(slot);
		slot = 0;
		return nullptr;
	}
	static void WaitingStructDelete(const int globalIndex, int& slot)
	{
		if (StructType* const type = WaitingStructType(globalIndex))
		{
			type->DeleteRecordHandle(slot);
			return;
		}
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}
	static uint32_t* WaitingStructClone(const int globalIndex, const uint32_t* src)
	{
		if (StructType* const type = WaitingStructType(globalIndex))
		{
			int slot = 0;
			return type->CloneRecordHandle(slot, src);
		}
		return nullptr;
	}

	// Native inline list reads (count via [list+8] / element size,
	// first element via [[list+4]+4]) adapted to the repo
	// PerformOperation conventions (op 5 size, op 10 index, op 4
	// erase with pointer-array params), as in
	// ScriptThread::FilterListPairEraseTaggedForUnload. Null
	// guards are port-side (native dereferences unchecked).
	static int WaitingListCount(const uint32_t listWord, const int globalIndex)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&listWord };
		listType->PerformOperation(5, pp);
		return count;
	}
	static void WaitingListIndex(const uint32_t listWord, const int globalIndex,
	                             const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType)
			return;
		int idx = index;
		int* pp[3] = { (int*)out, &idx, (int*)&listWord };
		listType->PerformOperation(10, pp);
	}
	static void WaitingListEraseFirst(const uint32_t listWord, const int globalIndex)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType)
			return;
		int idx = 0;
		int* pp[2] = { &idx, (int*)&listWord };
		listType->PerformOperation(4, pp);
	}

	// Port-side helpers for the Proc_72C650 paired-state suspend
	// blocks: native sets bit 26 (Suspended, 0x4000000) or bit 27
	// (MarkedForSuspend, 0x8000000) of the flags word at
	// [otherThread+0x34] depending on IsThreadExists (0x48CC50),
	// or clears both (andl $0xF3FFFFFF). No public accessor
	// exposes those bits and the port object layout differs from
	// the native offsets, so locate the flags byte via offsetof
	// on a derived probe (byte bit2=Suspended, bit3=
	// MarkedForSuspend, matching native word bits 26/27 in both
	// layout variants; same device as character_sentry_ai's
	// ClearOtherThreadSuspendFlags).
	static ScriptThread* NodeScriptThread(Node* node)
	{
		return (node && node->m_ScriptData) ? node->m_ScriptData->m_ScriptThread : nullptr;
	}
	static unsigned char& OtherThreadFlagsByte(ScriptThread* other)
	{
		struct FlagsProbe : ScriptThread
		{
			static size_t FlagsOffset()
			{
				return offsetof(FlagsProbe, m_ThreadFlags);
			}
		};
		return *reinterpret_cast<unsigned char*>(
			reinterpret_cast<char*>(other) + FlagsProbe::FlagsOffset());
	}
	static void SuspendParam2CThread(Node* node)
	{
		ScriptThread* const other = NodeScriptThread(ParamNode(node, 0x2c));
		if (!other)
			return;
		unsigned char& flags = OtherThreadFlagsByte(other);
		if (ScriptThread::IsThreadExists(other))
			flags |= (unsigned char)0x08;
		else
			flags |= (unsigned char)0x04;
	}
	static void ClearParam2CThreadSuspendFlags(Node* node)
	{
		ScriptThread* const other = NodeScriptThread(ParamNode(node, 0x2c));
		if (!other)
			return;
		OtherThreadFlagsByte(other) &= (unsigned char)~0x0C;
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy, as in
	//  master_control_load_ctrl.h): unless CommonScriptNode
	//  params[0x88] is set, clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE). Used by State_72EE10's 0x130 gate.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy, as in
	//  HUD_pickup_effect.h): target = *targetSlot; bail when it
	//  equals CurrentScriptNode params[0x84], params[0x88] != 0, or
	//  target null; else SetFlags((flags & 0xFFE) | 1). Used by
	//  State_72C250's list walk to re-enable each listed entity.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: recursive layer-flag setter @0x62EF90 (per-file copy,
	//  as in Combo_Input_Ctrl.h): walk the node's child list
	//  (m_FirstChild/m_NextSibling), resetting CurrentScriptNode to
	//  the entry node before each recursive call and bailing when the
	//  thread gains a saved callstack; finally set MarkedForSuspend on
	//  the original node's script thread when IsThreadExists finds it,
	//  else Suspended. Used by State_72D500.
	static void Local_62EF90(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		Node* child = node ? node->m_FirstChild : nullptr;
		while (child)
		{
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Local_62EF90(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = child->m_NextSibling;
		}
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const scriptThread = node->m_ScriptData->m_ScriptThread;
			unsigned char& flags = OtherThreadFlagsByte(scriptThread);
			if (ScriptThread::IsThreadExists(scriptThread))
				flags |= (unsigned char)0x08;
			else
				flags |= (unsigned char)0x04;
		}
	}

	//  Purpose: recursive layer-flag clearer @0x62F020 (per-file copy,
	//  as in Combo_Input_Ctrl.h): same child-list walk as
	//  Local_62EF90, but clears both suspend bits (Suspended/
	//  MarkedForSuspend) on the original node's script thread.
	//  Used by State_72D520.
	static void Local_62F020(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		Node* child = node ? node->m_FirstChild : nullptr;
		while (child)
		{
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Local_62F020(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = child->m_NextSibling;
		}
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
			OtherThreadFlagsByte(node->m_ScriptData->m_ScriptThread) &= (unsigned char)~0x0C;
	}

	//  Purpose: native @0x501050 suspend-mark (GOG body at the
	//  former SecuROM thunk site): set MarkedForSuspend on the thread
	//  when IsThreadExists finds it, else Suspended. Used by
	//  State_72D560.
	static void MarkThreadSuspend_501050(ScriptThread* thread)
	{
		if (!thread)
			return;
		unsigned char& flags = OtherThreadFlagsByte(thread);
		if (ScriptThread::IsThreadExists(thread))
			flags |= (unsigned char)0x08;
		else
			flags |= (unsigned char)0x04;
	}

	// Native 0x72C650 (thread handler for 24 methods, AddLocal x8),
	// 0x72C650-0x72D45D ret, jump table @0x72D460 states 0..26 ->
	// 72C68D,72C6EA,72C755,72C7A5,72C801 x2,72C832 x2,72C95E,
	// 72C99E,72C9F0,72CA8C,72CB80,72CCBE,72CD3B,72CDD0,72CE71,
	// 72D428 x2,72CEEC,72D0B6,72D1BE,72D2EB,72C863 x2,72C8CE x2
	// (re-verified from the table dwords); int3 pad to 0x72D4D0.
	// ebp = frame node ([[thread+0x40]]), edi = its params, ebx =
	// stack base + CurrentLocalOffset (locals 0..7: truth, number,
	// number, truth, integer, integer, s_waiting_decal,
	// s_waiting_particle). Gates are PopFromStackAndSetCurrent
	// (0x48E8F0) on [thread+0x3C]!=0 with indices 1,2,3,5,7,8,9,
	// 10,11,12,13,14,15,16,19,20,21,22,24,26 in flow order;
	// result -1 -> pop cleanup @72D428, 1 -> plain ret @72D453,
	// else fall through. The flow is one fallthrough cascade
	// (state 0 runs gates 1-3, states fall into later blocks, the
	// state-22 tail loops back to the state-19 body at 72CF0E,
	// timers branch to tail2 @72D329) with mid-chain entries from
	// the table, so it is ported as labelled blocks in flow
	// order. Terminals: pop cleanup @72D428 (struct Delete x2,
	// StackSize -= 8, PopFromCallstack; also the state>26 and
	// states 17/18 entry); frame-wait @72D407/@72C8B9
	// ([thread+0x30] = TotalFrames/NewFrameNumber + 1 by bit
	// 0x10000000 = SceneTimeSynced), reached from states 3, 4/5,
	// 23/24 (after setting state 25) and tail2 (state 23).
	// Earlier blockers, resolved:
	//  - ControlSetup x7 sites verified at the call sites below:
	//    0x610000 IsControlDown(args) x2 (@72CB06 buf[1]=
	//    params[0x100], @72CD76 buf[1]=params[0xF0]), 0x7231F0
	//    IsControlPressed(args) x3 (@72CD0E/@72CD5C buf[1]=
	//    params[0xD8], @72CE16 buf[1]=params[0xF8]) -- @7231F0's
	//    entry is jmp *[0x12AFA50]=0x013132C0 (.securom VM
	//    block), the repo wrapper body is the derived plaintext
	//    twin of the verified @610000 wrapper -- and 0x925370
	//    IsControlPressed_Impl(float) x2 (@72CC4E word
	//    params[0xD4], @72CEA0 word params[0x104]). Receiver is
	//    the params[0xD0] node (a ControlSetup instance) at every
	//    site; results land in the buf dword / al and are tested
	//    by the following blocks as decoded below. The repo
	//    methods exist (ControlSetup::IsControlDown @610000,
	//    IsControlPressed @7231F0, IsControlPressed_Impl
	//    @925370) but are private; they are reached through the
	//    asm-symbol shims declared above this handler (no
	//    ControlSetup files touched). Wrapper sites pass the
	//    repo (float)(int)
	//    adaptation exactly as the repo wrappers do; _Impl sites
	//    pass (float)(int32_t)word, matching the repo wrappers'
	//    numeric conversion (native pushes the raw dword, which
	//    the _Impl bodies consume as an int index via @925210).
	//    NOTE (not fixed here, out of this port's scope):
	//    ControlSetup::GetControlPressForce_Impl's range guard
	//    in-repo reads `(size_t)controlid < size` where native
	//    @925241-44 bails on id >= size; valid ids therefore
	//    early-return zeroes in-repo.
	//  - Helper 0x72A870 ported above as Helper_72A870.
	//  - Struct locals: native StructType carries its own
	//    ReturnNew @87AE70 / Delete @87AE10 / Clone @87AD80
	//    (continuation @87AD96 behind the .securom jmp) bodies;
	//    the repo StructType overrides the same three (StructType
	//    .cpp), and WaitingStructNew/Delete/Clone above now go
	//    through its NewRecordHandle/DeleteRecordHandle/
	//    CloneRecordHandle handle-form wrappers. List ops
	//    on [146]/[242]/[65]/[83] use the repo PerformOperation
	//    pointer-array adaptation (see WaitingList* helpers);
	//    the element reads ([[list+4]+4]) and counts ([list+8] /
	//    elemSize, Global[83] block @72CC27 included) go through
	//    ops 10/5. Float constants: 0.0f ([0x9B3490]), 0.15f
	//    ([0x9BE2A4]), 2.85f ([0x9C6568]), 1.0f ([0x9B33EC]);
	//    Scene::RealTimePassed ([0xA3DCC0]) / TimePassed
	//    ([0xA3DCC4]) are the native delta globals. All
	//    cmp/jbe float tests use !(a > b) form so unordered
	//    (NaN) behaviour matches comiss. Null guards are
	//    port-side (native dereferences unchecked).
	static void Proc_72C650(ScriptThread* t)
	{
		Trace("[master_control] thread 0x72C650\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto slotFloat = [&](const int i) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(i));
		};
		auto popCleanup = [&]() {
			WaitingStructDelete(56, t->CurrentLocalSlot(6));
			WaitingStructDelete(68, t->CurrentLocalSlot(7));
			for (int i = 0; i < 8; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popCleanup();
				return false;
			}
			return result != 1;
		};
		auto frameWait = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto ctrlNode = [&]() -> Node* {
			const uint32_t word = ParamWord(node, 0xd0);
			//  Unfilled slots hold the -1 sentinel (or other small
			//  ints) until State_72C580 fills the controller slots;
			//  polling Proc_72C650 can run before that fill, and the
			//  previous word-only null check passed 0xFFFFFFFF
			//  through as a ControlSetup* (segfault in the asm-shim
			//  IsControlPressed_Impl call).
			return (word >= 0x1000000 && (word & 3) == 0) ? (Node*)(uintptr_t)word : nullptr;
		};
		auto timerBlock = [&](Node* timerNode, const int floatOffset, const int flagOffset,
		                      const uint32_t markA, const uint32_t markB) {
			if (!timerNode || !timerNode->m_Parameters)
				return;
			float& value = *reinterpret_cast<float*>(&timerNode->m_Parameters[floatOffset / 4]);
			timerNode->_86B4B0(markA);
			if (value > 0.0f)
			{
				value -= Scene::RealTimePassed;
				timerNode->_86B4B0(markB);
				SetParamWord(timerNode, flagOffset, 1);
			}
			else
			{
				value = 0.0f;
				timerNode->_86B4B0(markB);
				SetParamWord(timerNode, flagOffset, 0);
			}
		};

		if (state < 0 || state > 26)
		{
			popCleanup();
			return;
		}
		switch (state)
		{
		case 0: goto block_72C68D;
		case 1: goto block_72C6EA;
		case 2: goto block_72C755;
		case 3: goto block_72C7A5;
		case 4: case 5: goto block_72C801;
		case 6: case 7: goto block_72C832;
		case 8: goto block_72C95E;
		case 9: goto block_72C99E;
		case 10: goto block_72C9F0;
		case 11: goto block_72CA8C;
		case 12: goto block_72CB80;
		case 13: goto block_72CCBE;
		case 14: goto block_72CD3B;
		case 15: goto block_72CDD0;
		case 16: goto block_72CE71;
		case 17: case 18: goto popCleanupBlock;
		case 19: goto block_72CEEC;
		case 20: goto block_72D0B6;
		case 21: goto block_72D1BE;
		case 22: goto block_72D2EB;
		case 23: case 24: goto block_72C863;
		case 25: case 26: goto block_72C8CE;
		}

	block_72C68D:
		t->AdjustStackSize(8);
		WaitingStructNew(56, t->CurrentLocalSlot(6));
		WaitingStructNew(68, t->CurrentLocalSlot(7));
		{
			uint32_t tmpBuf[1] = { ParamWord(CommonScriptNode, 0x84) };
			ScriptThread::CurrentScriptNode = node;
			Helper_72A870(t, tmpBuf);
		}
	block_72C6EA:
		if (!gate(1))
			return;
		{
			uint32_t buf[2] = { ParamWord(ParamNode(node, 0x2c), 0x150), 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
		}
	block_72C755:
		if (!gate(2))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -11, nullptr);
	block_72C7A5:
		if (!gate(3))
			return;
		{
			uint32_t ga[2] = { 0, (uint32_t)(uintptr_t)"CheatOnStart" };
			if (tBuiltin)
				tBuiltin->GetConfigTruth(reinterpret_cast<int*>(ga));
			t->CurrentLocalSlot(0) = (int)ga[0];
			slotFloat(1) = 0.0f;
			slotFloat(2) = 0.0f;
		}
		t->SetCurrentStackState(4);
		frameWait();
		return;

	block_72C801:
		if (!gate(5))
			return;
		t->SetCurrentStackState(6);
		frameWait();
		return;

	block_72C832:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto popCleanupBlock;
			if (result == 1)
				return;
		}
		goto block_72C903;

	block_72C863:
		if (!gate(24))
			return;
		if (ParamWord(node, 0x108) != 0)
		{
			if (node)
				node->_86B4B0(0x3d);
			SetParamWord(node, 0x108, 0);
			t->SetCurrentStackState(25);
			frameWait();
			return;
		}
		goto block_72C8F0;

	block_72C8CE:
		if (!gate(26))
			return;
	block_72C8F0:
		if (node)
			node->_86B4B0(0x47);
		SetParamWord(node, 0x130, 0);
	block_72C903:
		if (node)
			node->_86B4B0(0x29);
		SetParamWord(node, 0xb8, 0);
		if (node)
			node->_86B4B0(0x2b);
		SetParamWord(node, 0xc0, 0);
		if (Node* const cache27c = ParamNode(CacheScriptNode, 0x27c))
		{
			cache27c->_86B4B0(0x10);
			SetParamWord(cache27c, 0x48, 0);
		}
		if (ParamWord(node, 0x7c) == 0)
			goto block_72C980;
		ScriptThread::CurrentScriptNode = node;
	block_72C95E:
		if (!gate(8))
			return;
	block_72C980:
		{
			uint32_t ga[1] = { 0 };
			if (tBuiltin)
				tBuiltin->IsDebugConsoleActive(reinterpret_cast<int*>(ga));
			if (ga[0] != 0)
			{
				ScriptThread::CurrentScriptNode = node;
				goto block_72C99E;
			}
		}
		goto block_72C9C0;

	block_72C99E:
		if (!gate(9))
			return;
	block_72C9C0:
		if (ParamWord(ParamNode(node, 0x60), 0x4) != 0 && ParamWord(node, 0xb0) == 0)
		{
			SendScript(ParamNode(node, 0x30), -6, nullptr);
			if (!gate(10))
				return;
		}
		goto block_72C9F0body;

	block_72C9F0:
		if (!gate(10))
			return;
	block_72C9F0body:
		if (node && node->m_Parameters)
		{
			float& timer = *reinterpret_cast<float*>(&node->m_Parameters[0x10c / 4]);
			if (timer > 0.0f)
			{
				node->_86B4B0(0x3e);
				timer -= Scene::RealTimePassed;
				if (!(timer > 0.0f))
				{
					node->_86B4B0(0x3e);
					timer = 0.0f;
					SendScript(ParamNode(CacheScriptNode, 0x25c), -13, nullptr);
					if (!gate(11))
						return;
				}
			}
		}
		goto block_72CAAE;

	//  Gate 11/12 labels are the fallthrough gates inside the
	//  blocks above (72CA8C/72CB80); table entries for states
	//  11/12 land on them directly via the switch.
	block_72CA8C:
		if (!gate(11))
			return;
	block_72CAAE:
		if (ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28), 0x2c) != 0)
			goto block_72D329;
		if (node)
		{
			Entity* const sceneEnt = node->GetScene();
			if (sceneEnt && static_cast<Scene*>(sceneEnt)->m_PlayMode != 0)
				goto block_72CBA2;
		}
		if (ParamWord(node, 0xac) != 0)
			goto block_72CBA2;
		{
			uint32_t buf[2] = { 0, ParamWord(node, 0x100) };
			if (Node* const ctrl = ctrlNode())
				((master_control*)(void*)ctrl)->IsControlDown_610000(reinterpret_cast<int*>(buf));
			if (buf[0] != 0)
			{
				Entity* const sceneEnt = node ? node->GetScene() : nullptr;
				if (sceneEnt && static_cast<Scene*>(sceneEnt)->GetWindSize() > 2.85f)
					slotFloat(1) += Scene::TimePassed;
			}
			else
			{
				slotFloat(1) = 0.0f;
			}
		}
		if (slotFloat(1) > 0.15f)
		{
			SendScript(ParamNode(node, 0x30), -33, nullptr);
			goto block_72CB80;
		}
		goto block_72CBA2;

	block_72CB80:
		if (!gate(12))
			return;
	block_72CBA2:
		{
			Node* const n2614 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			int slot3 = (ParamWord(n2614, 0xc) == ParamWord(n2614, 0x18) ||
			             ParamWord(n2614, 0x88) != 0) ? 1 : 0;
			t->CurrentLocalSlot(3) = slot3;
			if (slot3 == 0)
			{
				if (ParamWord(node, 0xac) != 0)
				{
					slot3 = 1;
				}
				else
				{
					Node* const n4c = ParamNode(node, 0x4c);
					uint32_t word = 0;
					if (n4c && n4c->m_ScriptEntity && n4c->m_ScriptEntity->Script)
						n4c->m_ScriptEntity->Script->PollPropertyWord_869E80(n4c, 0, (int*)&word);
					if (n4c)
						n4c->_86B4B0(0);
					slot3 = WaitingListCount(word, 83) > 0 ? 1 : 0;
				}
				t->CurrentLocalSlot(3) = slot3;
			}
		}
		{
			bool pressed = false;
			if (Node* const ctrl = ctrlNode())
				pressed = ((master_control*)(void*)ctrl)->IsControlPressed_Impl_925370(
					(float)(int32_t)ParamWord(node, 0xd4));
			if (!pressed || t->CurrentLocalSlot(3) != 0)
				goto block_72CCE0;
			Node* const n314 = ParamNode(CacheScriptNode, 0x314);
			uint32_t disabled = 0;
			if (n314)
				n314->IsDisabled(reinterpret_cast<bool*>(&disabled));
			if (disabled == 0)
				goto block_72CCE0;
			SendScript(ParamNode(node, 0x30), -36, nullptr);
		}
		goto block_72CCBE;

	block_72CCBE:
		if (!gate(13))
			return;
		goto block_72CCE0;

	block_72CCE0:
		if (ParamWord(ParamNode(node, 0x30), 0xd8) != 0)
			goto block_72CE93;
		if (t->CurrentLocalSlot(0) == 0)
			goto block_72CD4D;
		{
			uint32_t buf[2] = { 0, ParamWord(node, 0xd8) };
			if (Node* const ctrl = ctrlNode())
				((master_control*)(void*)ctrl)->IsControlPressed_7231F0(reinterpret_cast<int*>(buf));
			if (buf[0] == 0)
				goto block_72CE93;
			SendScript(ParamNode(node, 0x28), -4, nullptr);
		}
		goto block_72CD3B;

	block_72CD3B:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto popCleanupBlock;
			if (result == 1)
				return;
		}
		goto block_72CE93;

	block_72CD4D:
		{
			uint32_t buf2[2] = { 0, ParamWord(node, 0xd8) };
			if (Node* const ctrl = ctrlNode())
				((master_control*)(void*)ctrl)->IsControlPressed_7231F0(reinterpret_cast<int*>(buf2));
			uint32_t buf[2] = { 0, ParamWord(node, 0xf0) };
			if (Node* const ctrl = ctrlNode())
				((master_control*)(void*)ctrl)->IsControlDown_610000(reinterpret_cast<int*>(buf));
			const int cond = (buf[0] != 0 || ParamWord(CacheScriptNode, 0xa8) == 2) ? 1 : 0;
			if (buf2[0] != 0 && cond != 0 && ParamWord(node, 0x12c) != 0)
			{
				SendScript(ParamNode(node, 0x28), -4, nullptr);
				goto block_72CDD0;
			}
		}
		goto block_72CE01;

	block_72CDD0:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto popCleanupBlock;
			if (result == 1)
				return;
		}
		goto block_72CE93;

	block_72CE01:
		{
			uint32_t buf2[2] = { 0, ParamWord(node, 0xf8) };
			if (Node* const ctrl = ctrlNode())
				((master_control*)(void*)ctrl)->IsControlPressed_7231F0(reinterpret_cast<int*>(buf2));
			if (buf2[0] != 0 && ParamWord(CacheScriptNode, 0x848) == 0 &&
			    t->CurrentLocalSlot(3) == 0 && ParamWord(node, 0x120) == 0)
			{
				SendScript(ParamNode(node, 0x30), -11, nullptr);
				goto block_72CE71;
			}
		}
		goto block_72CE93;

	block_72CE71:
		if (!gate(16))
			return;
	block_72CE93:
		{
			bool pressed = false;
			if (Node* const ctrl = ctrlNode())
				pressed = ((master_control*)(void*)ctrl)->IsControlPressed_Impl_925370(
					(float)(int32_t)ParamWord(node, 0x104));
			if (pressed)
			{
				if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48))
					target->TriggerGlobalScript(0x443, nullptr);
				goto block_72CEEC;
			}
		}
		goto block_72CF0E;

	block_72CEEC:
		if (!gate(19))
			return;
	block_72CF0E:
		if ((int32_t)ParamWord(node, 0xc0) >= 3)
			goto block_72D329;
		if (node)
			node->_86B4B0(0x2c);
		t->CurrentLocalSlot(4) = WaitingListCount(ParamWord(node, 0xc4), 146);
		if (node)
			node->_86B4B0(0x2d);
		t->CurrentLocalSlot(5) = WaitingListCount(ParamWord(node, 0xc8), 242);
		if (t->CurrentLocalSlot(4) > 0)
		{
			if (node)
				node->_86B4B0(0x2c);
			uint32_t elem[7] = {};
			WaitingListIndex(ParamWord(node, 0xc4), 146, 0, elem);
			uint32_t* const cloned = WaitingStructClone(56, elem);
			WaitingStructDelete(56, t->CurrentLocalSlot(6));
			t->CurrentLocalSlot(6) = (int)(uintptr_t)cloned;
			if (node)
				node->_86B4B0(0x2c);
			WaitingListEraseFirst(ParamWord(node, 0xc4), 146);
			Node* const markerNode = ParamNode(CacheScriptNode, 0x3f4);
			if (markerNode)
				markerNode->_86B4B0(0xdd);
			Node* const n4c = ParamNode(node, 0x4c);
			uint32_t word = 0;
			if (n4c && n4c->m_ScriptEntity && n4c->m_ScriptEntity->Script)
				n4c->m_ScriptEntity->Script->PollPropertyWord_869E80(n4c, 0, (int*)&word);
			uint32_t elemNodeWord = 0;
			WaitingListIndex(word, 65, (int)cloned[6], &elemNodeWord);
			if (elemNodeWord != 0)
			{
				if (markerNode)
					markerNode->_86B4B0(0xdd);
				const float one = 1.0f;
				uint32_t sendBuf[7] = { cloned[0], cloned[1], cloned[2], cloned[3],
					cloned[4], cloned[5], *reinterpret_cast<const uint32_t*>(&one) };
				if (Node* const target = (Node*)(uintptr_t)elemNodeWord)
					target->TriggerGlobalScript(0x42b, sendBuf);
				goto block_72D0B6;
			}
		}
		goto block_72D0DE;

	block_72D0B6:
		if (!gate(20))
			return;
	block_72D0DE:
		if (t->CurrentLocalSlot(5) > 0)
		{
			if (node)
				node->_86B4B0(0x2d);
			uint32_t elem[9] = {};
			WaitingListIndex(ParamWord(node, 0xc8), 242, 0, elem);
			uint32_t* const cloned = WaitingStructClone(68, elem);
			WaitingStructDelete(68, t->CurrentLocalSlot(7));
			t->CurrentLocalSlot(7) = (int)(uintptr_t)cloned;
			if (node)
				node->_86B4B0(0x2d);
			WaitingListEraseFirst(ParamWord(node, 0xc8), 242);
			uint32_t sendBuf[8] = { cloned[1], cloned[2], cloned[3], cloned[4],
				cloned[5], cloned[6], cloned[7], cloned[8] };
			if (Node* const target = (Node*)(uintptr_t)cloned[0])
				target->TriggerGlobalScript(0xf8, sendBuf);
			goto block_72D1BE;
		}
		goto block_72D1E0;

	block_72D1BE:
		if (!gate(21))
			return;
	block_72D1E0:
		if (node)
			node->_86B4B0(0x2d);
		t->CurrentLocalSlot(5) = WaitingListCount(ParamWord(node, 0xc8), 242);
		if (t->CurrentLocalSlot(5) > 0)
		{
			if (node)
				node->_86B4B0(0x2d);
			uint32_t elem[9] = {};
			WaitingListIndex(ParamWord(node, 0xc8), 242, 0, elem);
			uint32_t* const cloned = WaitingStructClone(68, elem);
			WaitingStructDelete(68, t->CurrentLocalSlot(7));
			t->CurrentLocalSlot(7) = (int)(uintptr_t)cloned;
			if (node)
				node->_86B4B0(0x2d);
			WaitingListEraseFirst(ParamWord(node, 0xc8), 242);
			uint32_t sendBuf[8] = { cloned[1], cloned[2], cloned[3], cloned[4],
				cloned[5], cloned[6], cloned[7], cloned[8] };
			if (Node* const target = (Node*)(uintptr_t)cloned[0])
				target->TriggerGlobalScript(0xf8, sendBuf);
			goto block_72D2EB;
		}
		goto block_72D30D;

	block_72D2EB:
		if (!gate(22))
			return;
	block_72D30D:
		if (t->CurrentLocalSlot(4) + t->CurrentLocalSlot(5) != 0)
		{
			if (node)
				node->_86B4B0(0x2b);
			if (node && node->m_Parameters)
				++node->m_Parameters[0xc0 / 4];
			goto block_72CF0E;
		}
	block_72D329:
		timerBlock(node, 0x11c, 0x118, 0x42, 0x41);
		timerBlock(node, 0x124, 0x120, 0x44, 0x43);
		t->SetCurrentStackState(23);
		frameWait();
		return;

	popCleanupBlock:
		popCleanup();
	}

	// Native 0x72D7D0-0x72D868 ret (method id 0x125, thread
	// Proc_72C650). Callees: 86A2B0 TriggerScript(0x53,0xAB,{1})
	// on params[0x30] node params[0x10]; saved-callstack bail to
	// tail; suspend params[0x2C] node thread (48CC50); send -14
	// to params[0x30]; bail if saved; send -11 to params[0x30];
	// DecreaseStateMessageCount tail. Identical shape verified
	// per body for State_72D870/72D690/72D5F0/72DBE0/72D730/
	// 72DA90/72DC80 (only the trigger buf word and second send
	// id differ; see those bodies).
	static void State_72D7D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D7D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -11, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72B2D0 (script-local helper called only from
	// Helper_72B530 below, with (thread, 0); the 0 argument is
	// never read): entry is jmp *0x12AFAA0 (.securom), but the
	// plaintext continuation @72B2E0 (resumed at every pushed
	// return address 72B317/72B34C/72B386/72B3BC/72B3F6/72B430/
	// 72B46A/72B4A3/72B4D8, each `mov eax,[thread+0x3C]; add
	// $8,esp; test eax,eax; jne exit`) is a clean 9-slot loop
	// over the CurrentScriptNode params words 0x0C..0x2C: set
	// CurrentScriptNode = CommonScriptNode ([0xA3B590]), call
	// the @62E110/@44F946 VM body @62E115 (VmCall44F946 in
	// init_cache.h: unless Common params[0x88] != 0, the target
	// node *targetSlot gets SetFlags(flags & 0xFFE) via the
	// 0x500BE0 vtable+0x10 thunk), then bail out -- leaving
	// CurrentScriptNode = CommonScriptNode -- if [thread+0x3C]
	// (saved callstack) is set; no gate after the last slot.
	// Targets are read raw like native ([edi+off]) but passed
	// through ParamNode here, so unfilled/default slots (null
	// in native, where VmCall bails on *targetSlot == 0) are
	// skipped instead of dereferenced.
	static void Helper_72B2D0(ScriptThread* t)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		for (int off = 0x0c; off <= 0x2c; off += 4)
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			if (CommonScriptNode && ParamWord(CommonScriptNode, 0x88) == 0)
			{
				if (Node* const target = ParamNode(node, off))
					target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
			}
			if (off != 0x2c && t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x72B530-0x72BB68 ret, int3 pad to 0x72BB70
	// (script-local helper called only from State_72C580 with
	// (thread, &out); edi = CurrentScriptNode ([0xA3B75C]) kept
	// in a register throughout, esi = its params, ebx = thread).
	// Callees (all repo methods): 88C570 GetScene, 88EB60
	// FindNode_Impl, 86B4B0 markers, 485310
	// tBuiltin->GetConfigTruth, vtable+0x44 PerformOperation(3)
	// on GlobalScriptsArray[18] list(number) / [216]
	// list(integer), 72B2D0 above, 86A2B0 TriggerScript.
	// Census (base, name -> slot, marker on edi unless noted;
	// every store is followed by a [thread+0x3C] saved-stack
	// gate bailing to the epilogue -- out untouched -- except
	// where noted): scene MasterCtrlAux -> 0x24 (m4);
	// aux GameTimeCtrl -> 0x14 (m0); aux InputCtrl -> 0x2C (m6);
	// edi RealTimeInputCtrl -> 0x30 (m7); edi RewindCtrl ->
	// 0x34 (m8); edi SelectPowerupCtrl -> 0x38 (m9); edi
	// AmbientSoundCtrl -> 0x3C (m0xA); aux TimeCtrl -> 0x44
	// (m0xC); aux ResourceCtrl -> 0x40 (m0xB); aux CheatCtrl ->
	// 0x28 (m5); aux particle_dam_ctrl -> 0x18 (m1); aux
	// LODCtrl -> 0x48 (m0xD); config IsCutsceneMaker == 1 ->
	// edi CutsceneLoadCtrl else edi LoadCtrl -> 0x4C (m0xE both
	// branches); aux DelayedMsgCtrl -> 0x50 (m0xF); aux
	// OnMovableObjectCtrl -> 0x54 (m0x10); aux DecalCtrl ->
	// 0x58 (m0x11); aux PulseCtrl -> 0x20 (m3); aux
	// TriggerCtrl -> 0x1C (m2); edi SaveCtrl -> 0x5C (m0x12);
	// aux ObjectFadeCtrl -> 0x60 (m0x13); edi RumbleCtrl ->
	// 0x64 (m0x14). Then, with NO gate: InputCtrl node (params
	// [0x2C]) _86B4B0(0x4D), its params float[0x154] = 1.0f
	// ([0x9B33EC]). Then scene MemoryDict -> 0x74 (m0x18, gate);
	// aux Probe_Update_Ctrl -> 0x70 (m0x17, gate). Then, with
	// NO gates: edi _86B4B0(0x1B), PerformOperation(3) clear on
	// the params[0x80] word via Global[18]; edi _86B4B0(0x1C),
	// PerformOperation(3) clear on params[0x84] via Global[216];
	// edi _86B4B0(0x1D), params float[0x88] = 0.0f. Then:
	// InputCtrl node _86B4B0(0x4C), its params[0x150] = raw
	// CommonScriptNode params[0x84] word; CurrentScriptNode =
	// edi; Helper_72B2D0(thread, 0); gate. Then edi
	// ControllerMessage -> 0x68 (m0x15, gate); edi
	// Controller_Text -> 0x6C (m0x16, gate); params[0x68] node
	// TriggerScript(0x48, 0xD3, {CacheScriptNode params[0x2E0]
	// word}); gate. Tail (no gate): GetConfigTruth(
	// "CheatModeEnabled"), edi _86B4B0(0x46), params[0x12C] =
	// the truth word, *out = 1. Found words are stored raw
	// (FindNode_Impl yields a live node or 0); later reads go
	// through ParamNode. Null bases are port-side guards
	// (native dereferences unchecked).
	static void Helper_72B530(ScriptThread* t, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		auto saved = [&]() -> bool { return t->HasSavedCallStack(); };
		auto sceneNode = [&]() -> Node* {
			Entity* const sceneEnt = node->GetScene();
			return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
		};
		auto auxNode = [&]() -> Node* {
			return (Node*)(uintptr_t)ParamWord(node, 0x24);
		};
		auto findOn = [&](Node* base, const char* name) -> uint32_t {
			if (!base)
				return 0;
			int fa[2] = { 0, (int)(uintptr_t)name };
			base->FindNode_Impl(fa);
			return (uint32_t)fa[0];
		};
		auto storeSlot = [&](Node* base, const char* name, const uint32_t marker,
		                     const int slotOff) -> bool {
			const uint32_t found = findOn(base, name);
			node->_86B4B0(marker);
			SetParamWord(node, slotOff, found);
			return saved();
		};

		if (storeSlot(sceneNode(), "MasterCtrlAux", 0x04, 0x24))
			return;
		if (storeSlot(auxNode(), "GameTimeCtrl", 0x00, 0x14))
			return;
		if (storeSlot(auxNode(), "InputCtrl", 0x06, 0x2c))
			return;
		if (storeSlot(node, "RealTimeInputCtrl", 0x07, 0x30))
			return;
		if (storeSlot(node, "RewindCtrl", 0x08, 0x34))
			return;
		if (storeSlot(node, "SelectPowerupCtrl", 0x09, 0x38))
			return;
		if (storeSlot(node, "AmbientSoundCtrl", 0x0a, 0x3c))
			return;
		if (storeSlot(auxNode(), "TimeCtrl", 0x0c, 0x44))
			return;
		if (storeSlot(auxNode(), "ResourceCtrl", 0x0b, 0x40))
			return;
		if (storeSlot(auxNode(), "CheatCtrl", 0x05, 0x28))
			return;
		if (storeSlot(auxNode(), "particle_dam_ctrl", 0x01, 0x18))
			return;
		if (storeSlot(auxNode(), "LODCtrl", 0x0d, 0x48))
			return;
		{
			uint32_t ga[2] = { 0, (uint32_t)(uintptr_t)"IsCutsceneMaker" };
			if (tBuiltin)
				tBuiltin->GetConfigTruth(reinterpret_cast<int*>(ga));
			const uint32_t found = findOn(node, ga[0] == 1 ? "CutsceneLoadCtrl" : "LoadCtrl");
			node->_86B4B0(0x0e);
			SetParamWord(node, 0x4c, found);
			if (saved())
				return;
		}
		if (storeSlot(auxNode(), "DelayedMsgCtrl", 0x0f, 0x50))
			return;
		if (storeSlot(auxNode(), "OnMovableObjectCtrl", 0x10, 0x54))
			return;
		if (storeSlot(auxNode(), "DecalCtrl", 0x11, 0x58))
			return;
		if (storeSlot(auxNode(), "PulseCtrl", 0x03, 0x20))
			return;
		if (storeSlot(auxNode(), "TriggerCtrl", 0x02, 0x1c))
			return;
		if (storeSlot(node, "SaveCtrl", 0x12, 0x5c))
			return;
		if (storeSlot(auxNode(), "ObjectFadeCtrl", 0x13, 0x60))
			return;
		if (storeSlot(node, "RumbleCtrl", 0x14, 0x64))
			return;
		if (Node* const input = ParamNode(node, 0x2c))
		{
			input->_86B4B0(0x4d);
			const float one = 1.0f;
			SetParamWord(input, 0x154, *reinterpret_cast<const uint32_t*>(&one));
		}
		if (storeSlot(sceneNode(), "MemoryDict", 0x18, 0x74))
			return;
		if (storeSlot(auxNode(), "Probe_Update_Ctrl", 0x17, 0x70))
			return;
		{
			uint32_t word = ParamWord(node, 0x80);
			DataType* const listType = (DataType*)GlobalScriptsArray[18];
			node->_86B4B0(0x1b);
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		{
			uint32_t word = ParamWord(node, 0x84);
			DataType* const listType = (DataType*)GlobalScriptsArray[216];
			node->_86B4B0(0x1c);
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		node->_86B4B0(0x1d);
		SetParamWord(node, 0x88, 0);
		if (Node* const input = ParamNode(node, 0x2c))
		{
			input->_86B4B0(0x4c);
			SetParamWord(input, 0x150, ParamWord(CommonScriptNode, 0x84));
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_72B2D0(t);
		if (saved())
			return;
		if (storeSlot(node, "ControllerMessage", 0x15, 0x68))
			return;
		if (storeSlot(node, "Controller_Text", 0x16, 0x6c))
			return;
		{
			uint32_t buf[1] = { ParamWord(CacheScriptNode, 0x2e0) };
			if (Node* const target = ParamNode(node, 0x68))
				target->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
			if (saved())
				return;
		}
		{
			uint32_t ga[2] = { 0, (uint32_t)(uintptr_t)"CheatModeEnabled" };
			if (tBuiltin)
				tBuiltin->GetConfigTruth(reinterpret_cast<int*>(ga));
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, ga[0]);
			if (out)
				*out = 1;
		}
	}

	// Native 0x72C580 (method id 0x13A, thread Proc_72BCE0),
	// 0x72C580-0x72C596 (tail jmp), int3 pad to 0x72C5A0:
	// Helper_72B530(thread, &local-out) (the native lea points
	// at the caller's thread-argument slot, overwritten with 1
	// on the helper's success path and never read back -- the
	// thread is kept in esi), then the
	// DecreaseStateMessageCount (0x48CD50) tail jmp.
	static void State_72C580(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C580\n");
		uint32_t outWord = 0;
		Helper_72B530(t, &outWord);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BEC0 (method id 0x13C, thread Proc_72BCE0),
	// 0x72BEC0-0x72C0FB ret, int3 pad to 0x72C100. ebp =
	// &CurrentLocalSlot(0), esi = CurrentScriptNode params, edi =
	// thread. Five ClearNodePairIfTaggedForUnload (0x629490) rounds
	// on params[0x2C] params[0x150]/[0x158]/[0x15C]/[0x160]/[0x168],
	// each: CurrentScriptNode = CommonScriptNode, pair[1] = the
	// params word, ClearNodePair(t, pair), params[0x2C]
	// _86B4B0(0x4C/0x4E/0x4F/0x50/0x52), params word = pair[0],
	// then a saved-callstack bail to the tail. Before the last round
	// local[0] = (params[0x168] != 0). Then frame _86B4B0(0x2C),
	// PerformOperation(3) clear on params[0xC4] via Global[146]
	// (s_waiting_decal), frame _86B4B0(0x2D), PerformOperation(3)
	// clear on params[0xC8] via Global[242] (s_waiting_particle).
	// If local[0] or params[0x168] is zero, tail; else
	// CurrentScriptNode = frame, Helper_72ADB0(t), tail.
	static void State_72BEC0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BEC0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto pairRound = [&](const int byteOffset, const uint32_t marker) {
			uint32_t pair[2] = { 0, ParamWord(ParamNode(node, 0x2c), byteOffset) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
			if (Node* const n2c = ParamNode(node, 0x2c))
			{
				n2c->_86B4B0(marker);
				SetParamWord(n2c, byteOffset, pair[0]);
			}
		};
		pairRound(0x150, 0x4c);
		if (t->HasSavedCallStack()) { t->DecreaseStateMessageCount(); return; }
		pairRound(0x158, 0x4e);
		if (t->HasSavedCallStack()) { t->DecreaseStateMessageCount(); return; }
		pairRound(0x15c, 0x4f);
		if (t->HasSavedCallStack()) { t->DecreaseStateMessageCount(); return; }
		pairRound(0x160, 0x50);
		if (t->HasSavedCallStack()) { t->DecreaseStateMessageCount(); return; }
		t->CurrentLocalSlot(0) = ParamWord(ParamNode(node, 0x2c), 0x168) != 0 ? 1 : 0;
		pairRound(0x168, 0x52);
		if (t->HasSavedCallStack()) { t->DecreaseStateMessageCount(); return; }
		if (node)
			node->_86B4B0(0x2c);
		{
			uint32_t word = ParamWord(node, 0xc4);
			DataType* const listType = (DataType*)GlobalScriptsArray[146];
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		if (node)
			node->_86B4B0(0x2d);
		{
			uint32_t word = ParamWord(node, 0xc8);
			DataType* const listType = (DataType*)GlobalScriptsArray[242];
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		if (t->CurrentLocalSlot(0) == 0 ||
		    ParamWord(ParamNode(node, 0x2c), 0x168) != 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_72ADB0(t);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C410 (method id 0x13D, thread Proc_72BCE0),
	// 0x72C410-0x72C575 ret, int3 pad to 0x72C580. Callees:
	// 869E60 x6, 48CD50 tail. Arg word *(args): ==1 -> send -56 to
	// Cache params[0x254] node params[0x3C], bail to tail if the
	// thread gained a saved callstack, else local slot 3
	// ([stack + CurrentLocalOffset*4 + 0xC]) = 0, then common.
	// !=1 -> buf={Cache254 params[0x2C] node params[0x150], 0},
	// send -9 with buf to Cache params[0x260] node params[0x14],
	// bail if saved. Common: send -14 (nullptr) to the same
	// params[0x14] node, bail if saved; send -15 with buf={0.01f
	// ([0x9B342C])} to it, bail if saved; send -10 with buf={0.01f}
	// to Cache params[0x260] node params[0xC], bail if saved;
	// only when arg==0: send -9 with buf={1} to Cache254 node
	// params[0x40]. Tail: DecreaseStateMessageCount.
	static void State_72C410(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72C410\n");
		const uint32_t arg0 = ArgWord(args);
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (arg0 == 1)
		{
			SendScript(ParamNode(cache254, 0x3c), -56, nullptr);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			t->CurrentLocalSlot(3) = 0;
		}
		else
		{
			uint32_t buf[2] = { ParamWord(ParamNode(cache254, 0x2c), 0x150), 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			const float f = 0.01f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&f) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -15, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			const float f = 0.01f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&f) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (arg0 != 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(cache254, 0x40), -9, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C5A0 (method id 0x161, thread Proc_72BCE0),
	// 0x72C5A0-0x72C620 (tail jmp), int3 pad to 0x72C630. Callees:
	// 869E60 x5, 48CD50 tail jmp. On CurrentScriptNode
	// ([0xA3B75C]) params: send -2 to params[0x2C], -2 to
	// params[0x34], -2 to params[0x38], -4 to params[0x3C], each
	// followed by a saved-callstack bail to the tail; then local
	// slot 4 ([stack + CurrentLocalOffset*4 + 0x10]) = 0; send -2
	// to params[0x44]; tail.
	static void State_72C5A0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C5A0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x2c), -2, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x34), -2, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x38), -2, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x3c), -4, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		t->CurrentLocalSlot(4) = 0;
		SendScript(ParamNode(node, 0x44), -2, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D5D0-0x72D5E3 (thr jmp tail; method id 0x183,
	// thread Proc_72C650). Wrapper: calls helper 0x72ADB0
	// (thread, 0) -- ported above as Helper_72ADB0 (real body in
	// TOD-GOG; the old dump had a SecuROM thunk here) -- then tails
	// to DecreaseStateMessageCount (0x48CD50).
	static void State_72D5D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D5D0\n");
		Helper_72ADB0(t);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D560-0x72D573 (thr jmp tail; method id 0x194,
	// thread Proc_72C650). Wrapper: calls helper 0x72BB70
	// (thread, 0) then tails to DecreaseStateMessageCount
	// (0x48CD50). Helper 0x72BB70-0x72BCD9 ret (real body in
	// TOD-GOG; the old dump had a SecuROM thunk): suspended =
	// params[0x2C] IsSuspended (0x88E430); bail if saved; if
	// suspended, clear suspend flags on params[0x2C] thread.
	// CurrentScriptNode = frame; Helper_72A870(t, {Common
	// params[0x84]}); bail if saved. If params[0x2C] params[0x158]
	// != 0: poll property 0x372 (0x86A6A0) on that node ->
	// TriggerGlobalScript(0x19A) on the poll node (0x86A340). Else
	// if Cache params[0x258] params[0x24] != 0: send -35 to
	// Cache[0x258] params[0x24] params[0x4C]. Bail if saved. Send
	// -11 to Cache params[0x258]; bail if saved. Send -7 to
	// params[0x2C]; bail if saved. If suspended,
	// MarkThreadSuspend_501050 on params[0x2C]'s thread. Null
	// guards are port-side.
	static void State_72D560(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D560\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		bool suspended = false;
		if (Node* const n2c = ParamNode(node, 0x2c))
			n2c->IsSuspended(&suspended);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (suspended)
			ClearParam2CThreadSuspendFlags(node);
		{
			uint32_t buf[1] = { ParamWord(CommonScriptNode, 0x84) };
			ScriptThread::CurrentScriptNode = node;
			Helper_72A870(t, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t p158 = ParamWord(ParamNode(node, 0x2c), 0x158);
		if (p158 != 0)
		{
			uint32_t poll = p158;
			if (Node* const prop = ParamNode(ParamNode(node, 0x2c), 0x158))
				prop->GetScriptEntityPropertyValue(0x372, (uint8_t*)&poll);
			if (Node* const target = (Node*)(uintptr_t)poll)
				target->TriggerGlobalScript(0x19a, nullptr);
		}
		else if (ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24) != 0)
		{
			SendScript(ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x258), 0x24), 0x4c),
			           -35, nullptr);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(CacheScriptNode, 0x258), -11, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x2c), -7, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (suspended)
			MarkThreadSuspend_501050(NodeScriptThread(ParamNode(node, 0x2c)));
		t->DecreaseStateMessageCount();
	}

	// Native 0x72DFE0-0x72E00E (thr jmp tail; method id 0x1A0,
	// thread Proc_72C650): if *(int*)args == 0x16, Cache
	// params[0x264] node params[0x48] TriggerGlobalScript(0x442,
	// nullptr) (0x86A340); then DecreaseStateMessageCount tail.
	static void State_72DFE0(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72DFE0\n");
		if (args && *reinterpret_cast<const int32_t*>(args) == 0x16)
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48))
				target->TriggerGlobalScript(0x442, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C160 (method id 0x1D6, thread Proc_72BCE0),
	// 0x72C160-0x72C240 ret, int3 pad to 0x72C250. Callees: 869E60,
	// 88D6C0 Node::SetPos x2, 86A340 TriggerGlobalScript x2,
	// 48CD50 tail. Send -8 to Cache params[0x264] node; bail to
	// tail if saved callstack; Cache params[0x2F8] node
	// SetPos({0,0,0,0}); Cache params[0x2FC] node SetPos({0,
	// 510.0f ([0x9C05EC]),0,0}); params[0x2F8] node
	// TriggerGlobalScript(0x293, nullptr); bail if saved;
	// params[0x2FC] node TriggerGlobalScript(0x293, nullptr);
	// tail. Nodes are re-read from Cache params at each use, as
	// native does.
	static void State_72C160(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C160\n");
		SendScript(ParamNode(CacheScriptNode, 0x264), -8, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2f8))
			node->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		if (Node* const node = ParamNode(CacheScriptNode, 0x2fc))
			node->SetPos(Vector4f(0.0f, 510.0f, 0.0f, 0.0f));
		if (Node* const node = ParamNode(CacheScriptNode, 0x2f8))
			node->TriggerGlobalScript(0x293, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2fc))
			node->TriggerGlobalScript(0x293, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72EDE0 (method id 0x1DA, thread Proc_72BCE0),
	// 0x72EDE0-0x72EE06 (tail jmp), int3 pad to 0x72EE10. Single
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper:
	// Store(Proc_72BCE0, 0, Proc_72C650, CurrentScriptNode
	// ([0xA3B75C]), [0xA3BD38]); then DecreaseStateMessageCount
	// tail jmp. [0xA3BD38] is GlobalScriptsArray[357] (a real
	// script pointer, GetGlobalScriptById(152) in ScriptDatabase.
	// cpp, not the [0xA3B7BC] dummy passed null in sibling ports),
	// so it is preserved here rather than nulled.
	static void State_72EDE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EDE0\n");
		t->StoreMethodInformation(&Proc_72BCE0, 0, &Proc_72C650,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[357]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BD60 (method id 0x1E7, thread Proc_72BCE0),
	// 0x72BD60-0x72BD64: mov ecx,[esp+4]; jmp 0x48CD50 -- the
	// native body is exactly the DecreaseStateMessageCount tail
	// (int3 pad to 0x72BD70).
	static void State_72BD60(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BD60\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D870-0x72D902 (thr jmp tail; method id 0x1EF,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{1}) on params[0x30] params[0x10],
	// suspend block, sends -14 then -26 to params[0x30], tails).
	static void State_72D870(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D870\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -26, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72AA80-0x72ADAB ret, int3 pad to 0x72ADB0
	// (script-local helper called only from State_72D580 with
	// (thread, 0); the 0 argument is never read -- the buffer
	// for the Helper_72A870 call reuses the thread-arg stack
	// slot). Callees (all repo methods): 869E60 send x2, 869E80
	// property-0xA poll, 88CA80 GetWorldPos, 88C9C0
	// ConvertDirectionToWorldSpace, 86A6C0 setter, 86A340
	// TriggerGlobalScript x2, Helper_72A870. Logic: let N =
	// CurrentScriptNode params[0x2C] node and A = N params[0x168]
	// word (re-read after the send). Send -11 with buf={A} to
	// Cache params[0x260] node params[0xC]; bail on saved
	// callstack. Poll property 0xA on the A node -> W (the poll
	// out slot is initialised with A); world pos P of the W
	// node; dir D = ConvertDirectionToWorldSpace of the Common
	// params[0x84] node with in {0, 0, 1} (the {0,0,1,0} vector
	// constant at [0x9B70C4]); A-node CallPropertySetter(0xA67,
	// {P + D * 20.0f ([0x9B3BA0])} component-wise -- the SSE
	// shuffle block multiplies each dir component by 20.0f and
	// adds the corresponding world-pos component); bail if
	// saved. A node (re-read) TriggerGlobalScript(0x43C,
	// nullptr); bail if saved; same node
	// TriggerGlobalScript(0x420, nullptr); bail if saved;
	// CurrentScriptNode = node, Helper_72A870(thread, {A
	// re-read}); bail if saved; send -15 to N. Nodes are
	// re-read from params at each use, as native does; null
	// guards are port-side (native dereferences unchecked).
	static void Helper_72AA80(ScriptThread* t)
	{
		Trace("[master_control] helper 0x72AA80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		{
			uint32_t buf[1] = { ParamWord(ParamNode(node, 0x2c), 0x168) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -11, buf);
		}
		if (t && t->HasSavedCallStack())
			return;
		Node* const n2c = ParamNode(node, 0x2c);
		Node* const target = ParamNode(n2c, 0x168);
		uint32_t propWord = ParamWord(n2c, 0x168);
		if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
			target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, 0xa, (int*)&propWord);
		Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
		Node* const propNode = (Node*)(uintptr_t)propWord;
		if (IsRegisteredNode(propNode))
			propNode->GetWorldPos(worldPos);
		uint32_t convBuf[6] = { 0, 0, 0, 0, 0, 0 };
		{
			const float one = 1.0f;
			convBuf[5] = *reinterpret_cast<const uint32_t*>(&one);
		}
		if (Node* const common84 = ParamNode(CommonScriptNode, 0x84))
			common84->ConvertDirectionToWorldSpace((int*)convBuf);
		const float scale = 20.0f;
		float vec[3];
		vec[0] = worldPos.x + *reinterpret_cast<const float*>(&convBuf[0]) * scale;
		vec[1] = worldPos.y + *reinterpret_cast<const float*>(&convBuf[1]) * scale;
		vec[2] = worldPos.z + *reinterpret_cast<const float*>(&convBuf[2]) * scale;
		if (target)
			target->CallPropertySetter(0xa67, vec);
		if (t && t->HasSavedCallStack())
			return;
		if (Node* const trig = ParamNode(ParamNode(node, 0x2c), 0x168))
			trig->TriggerGlobalScript(0x43c, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		if (Node* const trig = ParamNode(ParamNode(node, 0x2c), 0x168))
			trig->TriggerGlobalScript(0x420, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		{
			uint32_t buf[1] = { ParamWord(ParamNode(node, 0x2c), 0x168) };
			ScriptThread::CurrentScriptNode = node;
			Helper_72A870(t, buf);
		}
		if (t && t->HasSavedCallStack())
			return;
		SendScript(ParamNode(node, 0x2c), -15, nullptr);
	}

	// Native 0x72D580-0x72D5C2 (thr jmp tail; method id 0x21B,
	// thread Proc_72C650): params[0x2C] node _86B4B0(0x52), its
	// params[0x168] = *(uint32_t*)args, CurrentScriptNode = node,
	// Helper_72AA80(thread, 0) (ported above), then the native
	// DecreaseStateMessageCount tail.
	static void State_72D580(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72D580\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const n2c = ParamNode(node, 0x2c))
		{
			n2c->_86B4B0(0x52);
			SetParamWord(n2c, 0x168, ArgWord(args));
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_72AA80(t);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72DD20-0x72DFD9 ret (method id 0x24E, thread
	// Proc_72C650). If Cache params[0x258] node params[0x140] ==
	// 0x1C -> tail. TriggerScript(0x53,0xAB,{1}) on params[0x30]
	// params[0x10]; bail if saved. Send -20 to Cache
	// params[0x258]; bail if saved. Send -14 to params[0x30];
	// bail if saved. Node TriggerGlobalScript(0x28F, {node, 0});
	// bail if saved. params[0x2C] node _86B4B0(0x54), its
	// params[0x170]=1; node _86B4B0(0x3D), node params[0x108]=1;
	// clear suspend flags on params[0x2C] thread.
	// ParamNode(ParamNode(CommonScriptNode,0x84),0x58)
	// TriggerGlobalScript(0x35F, nullptr); bail if saved. Send
	// -7 with buf={1.0f ([0x9B33EC])} to Cache params[0x280];
	// bail if saved. Send -4 with buf={node, 0x16, 1.5f
	// ([0x9B74F4])} to Cache params[0x254] node params[0x50];
	// bail if saved. If node params[0x110] != 0: node
	// _86B4B0(0x3F), params[0x110]=0, tail. Else: Cache
	// params[0x314] node null or its IsDisabled (0x88C8D0) true
	// or property 0x28 poll (0x86A6A0) !(> 0.0f) or Cache
	// params[0x25C] node params[0x80] == 0 -> tail; else that
	// node CallPropertySetter(0x28, {1.0f}) (0x86A6C0) and send
	// -5 with buf={node314, 0.3f ([0x9B74EC])} to Cache
	// params[0x254] node params[0x60]. Tail:
	// DecreaseStateMessageCount. Null guards are port-side.
	static void State_72DD20(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DD20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() -> bool {
			if (!t->HasSavedCallStack())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		if (ParamWord(ParamNode(CacheScriptNode, 0x258), 0x140) == 0x1c)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
				target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		}
		if (bail())
			return;
		SendScript(ParamNode(CacheScriptNode, 0x258), -20, nullptr);
		if (bail())
			return;
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (bail())
			return;
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 0 };
			if (node)
				node->TriggerGlobalScript(0x28f, buf);
		}
		if (bail())
			return;
		if (Node* const n2c = ParamNode(node, 0x2c))
		{
			n2c->_86B4B0(0x54);
			SetParamWord(n2c, 0x170, 1);
		}
		if (node)
		{
			node->_86B4B0(0x3d);
			SetParamWord(node, 0x108, 1);
		}
		ClearParam2CThreadSuspendFlags(node);
		if (Node* const target = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58))
			target->TriggerGlobalScript(0x35f, nullptr);
		if (bail())
			return;
		{
			const float one = 1.0f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
			SendScript(ParamNode(CacheScriptNode, 0x280), -7, buf);
		}
		if (bail())
			return;
		{
			const float f15 = 1.5f;
			uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 0x16,
				*reinterpret_cast<const uint32_t*>(&f15) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
		}
		if (bail())
			return;
		if (ParamWord(node, 0x110) != 0)
		{
			if (node)
				node->_86B4B0(0x3f);
			SetParamWord(node, 0x110, 0);
			t->DecreaseStateMessageCount();
			return;
		}
		Node* const n314 = ParamNode(CacheScriptNode, 0x314);
		if (!n314)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		uint32_t disabled = 0;
		n314->IsDisabled(reinterpret_cast<bool*>(&disabled));
		float poll = 0.0f;
		n314->GetScriptEntityPropertyValue(0x28, (uint8_t*)&poll);
		if (disabled != 0 || !(poll > 0.0f))
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x80) == 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			const float one = 1.0f;
			n314->CallPropertySetter(0x28, &one);
		}
		{
			const float f03 = 0.3f;
			uint32_t buf[2] = { (uint32_t)(uintptr_t)n314,
				*reinterpret_cast<const uint32_t*>(&f03) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -5, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x72E020-0x72E065 (thr jmp tail; method id 0x268,
	// thread Proc_72C650): node _86B4B0(0x42); node params float
	// [0x11C] += *(float*)args; node _86B4B0(0x41); node
	// params[0x118]=1; DecreaseStateMessageCount tail.
	static void State_72E020(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72E020\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x42);
		if (node && node->m_Parameters && args)
		{
			float& value = *reinterpret_cast<float*>(&node->m_Parameters[0x11c / 4]);
			value += *reinterpret_cast<const float*>(args);
		}
		if (node)
			node->_86B4B0(0x41);
		SetParamWord(node, 0x118, 1);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D4D0-0x72D4F3 (thr jmp tail; method id 0x28F,
	// thread Proc_72C650): node _86B4B0(0x2E); node params[0xCC]
	// = ((uint32_t*)args)[1]; DecreaseStateMessageCount tail.
	static void State_72D4D0(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72D4D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2e);
		SetParamWord(node, 0xcc, args ? reinterpret_cast<const uint32_t*>(args)[1] : 0);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D910-0x72D9D7 (thr jmp tail; method id 0x290,
	// thread Proc_72C650): send -22 (nullptr) to
	// ParamNode(ParamNode(CommonScriptNode,0x84),0x4C); bail if
	// saved. TriggerScript(0x53,0xAB,{0}) on params[0x30]
	// params[0x10]; bail if saved. Suspend params[0x2C] thread.
	// Send -14 to params[0x30]; bail if saved. Send -25 with
	// buf={((uint32_t*)args)[0]} to params[0x30]. Tail.
	static void State_72D910(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72D910\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x4c), -22, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
				target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { ArgWord(args) };
			SendScript(ParamNode(node, 0x30), -25, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C250 (method id 0x2BE, thread Proc_72BCE0),
	// 0x72C250-0x72C409 ret, int3 pad to 0x72C410. ebp =
	// CurrentScriptNode, its params held in a local; esi =
	// &CurrentLocalSlot(0) ([0xA3B760] offset into [[thread+8]+4]).
	// Clear suspend flags on params[0x2C] thread; TriggerGlobalScript
	// (0x183, nullptr) on the frame node. Poll property 4 on Common
	// params[0x84] node params[0x58]; if nonzero, TriggerGlobalScript
	// (0x194, nullptr) on the frame node and bail to the tail if a
	// saved callstack appeared. Suspend params[0x2C] thread;
	// local[2] = -1. Loop over the Cache params[0x510] list(entity)
	// (Global[65]): Cache _86B4B0(0x124), local[2] += 1, while
	// local[2] < count: local[1] = list[local[2]],
	// CurrentScriptNode = CommonScriptNode, Helper_62E140(thread,
	// &element), bail on saved callstack, re-read the list word and
	// journal 0x124 again. Then frame _86B4B0(0x47), params[0x130]
	// = 1, tail. The raw list reads map onto WaitingListCount/Index
	// (op 5/10 on Global[65]) and the flag helper is the per-file
	// 0x62E140 copy above. Null guards are port-side (native
	// dereferences unchecked).
	static void State_72C250(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C250\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		ClearParam2CThreadSuspendFlags(node);
		if (node)
			node->TriggerGlobalScript(0x183, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t poll = 0;
			if (Node* const prop = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58))
				prop->GetScriptEntityPropertyValue(4, (uint8_t*)&poll);
			if (poll != 0)
			{
				if (node)
					node->TriggerGlobalScript(0x194, nullptr);
				if (t->HasSavedCallStack())
				{
					t->DecreaseStateMessageCount();
					return;
				}
			}
		}
		SuspendParam2CThread(node);
		t->CurrentLocalSlot(2) = -1;
		uint32_t listWord = ParamWord(CacheScriptNode, 0x510);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x124);
		int index = t->CurrentLocalSlot(2) + 1;
		t->CurrentLocalSlot(2) = index;
		while (index < WaitingListCount(listWord, 65))
		{
			uint32_t element = 0;
			WaitingListIndex(listWord, 65, index, &element);
			t->CurrentLocalSlot(1) = (int)element;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, (int*)&element);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			listWord = ParamWord(CacheScriptNode, 0x510);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x124);
			index = t->CurrentLocalSlot(2) + 1;
			t->CurrentLocalSlot(2) = index;
		}
		if (node)
			node->_86B4B0(0x47);
		SetParamWord(node, 0x130, 1);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72E350-0x72EDD2 (helper of State_72EE10; cdecl
	// (thread, uint32_t* arg), arg[0] = the parameter node). Purpose:
	// take the node polled as property 5 of arg[0], walk the
	// s_AIPassenger list at its params[0x30] re-enabling each rider,
	// then rotate the Cache params[0x58C] cursor over the Cache
	// params[0x510] list(entity) and copy a large property set from
	// that node onto the cursor target, finishing with the 0x130
	// gate (Helper_62E140/110) and a 0x30C trigger.
	//  Receivers, all decoded from the asm (G = esp after `push edi`):
	//  [G+0x24] = entry CurrentScriptNode params (captured once, so
	//  params[0x40] journal node and the 0x130 gate use the entry
	//  node); [G+0x6C] = node5 (arg[0] prop 5); [G+0x78] = target
	//  (Cache 0x510 element at the rotated cursor); [G+0x10..0x18,
	//  0x20, 0x28, 0x30, 0x34] = scratch value buffers; [G+0x40/0x50]
	//  = world pos/orient temporaries. 86A6A0 getters are called on
	//  node5 or arg[0], 86A6C0 setters and 869EA0 AddScriptProperty
	//  on target (except AddScriptProperty(target, 3) whose value is
	//  arg[0], and the nested loop's 0x15 add on the p5 node).
	//  Native list layout (ListType::PerformOperation @8712F0):
	//  ListStorage {field0, P, sizeWords}, data at [P+4], size in
	//  dwords at [list+8], element size at [type+0x24]; modelled with
	//  WaitingListCount/Index (Global[372] s_AIPassenger, Global[336]
	//  s_genericres, Global[65] entity) and ListIndexWord semantics.
	//  The nested loop re-reads the outer list word from params[0x14]
	//  each pass and reads outer element FIXED index 1 (the asm's
	//  [data + elemSize*4]); only the inner list is indexed by the
	//  counter. The native s_AIPassenger/s_genericres struct scratch
	//  slots are not modelled: only element word 0 is ever consumed,
	//  which op10 supplies directly.
	static void Helper_72E350(ScriptThread* t, uint32_t* arg)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		Node* const argNode = arg ? (Node*)(uintptr_t)*arg : nullptr;
		auto saved = [&]() -> bool { return t && t->HasSavedCallStack(); };
		auto cacheWord = [&](const int off) -> uint32_t
		{
			return ParamWord(CacheScriptNode, off);
		};
		auto setCacheWord = [&](const int off, const uint32_t value)
		{
			SetParamWord(CacheScriptNode, off, value);
		};
		auto cacheMarker = [&](const uint32_t marker)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(marker);
		};
		auto nodeMarker = [&](Node* node, const uint32_t marker)
		{
			if (node)
				node->_86B4B0(marker);
		};
		// 86A6A0: this = node, args (propertyId, out).
		auto getProp = [&](Node* node, const int prop, uint32_t& out)
		{
			out = 0;
			if (node && node->m_ScriptEntity)
				node->GetScriptEntityPropertyValue(prop, (uint8_t*)&out);
		};
		// 86A6C0: this = node, args (propertyId, value).
		auto setProp = [&](Node* node, const int prop, const uint32_t value)
		{
			if (node && node->m_ScriptEntity)
				node->CallPropertySetter((unsigned short)prop, &value);
		};
		// 869EA0: this = node, args (propertyIndex, value).
		auto addProp = [&](Node* node, const int prop, const uint32_t value)
		{
			if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty((uint32_t)prop, &value);
		};

		uint32_t node5Word = 0;
		PollWord_869E80(argNode, 5, node5Word);
		if (node5Word == 0)
			return;
		Node* const node5 = (Node*)(uintptr_t)node5Word;

		//  First loop: node5 params[0x30] list(s_AIPassenger)
		//  (Global[372]); the list word is re-polled and marked each
		//  pass, and the bound is recomputed from it.
		uint32_t listWord = 0;
		PollWord_869E80(node5, 0x30, listWord);
		nodeMarker(node5, 0x30);
		for (int counter = 0;; ++counter)
		{
			if (counter >= WaitingListCount(listWord, 372))
				break;
			uint32_t elem[16] = {};
			WaitingListIndex(listWord, 372, counter, elem);
			Node* const entity = (Node*)(uintptr_t)elem[0];
			if (current)
			{
				Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
				current->GetWorldPos(worldPos);
				if (entity)
					entity->SetWorldPos((int*)&worldPos);
			}
			if (saved())
				return;
			uint32_t prop3 = 0;
			PollWord_869E80(entity, 3, prop3);
			if (prop3 != 0)
			{
				Node* const n40 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
				uint32_t prop3b = 0;
				PollWord_869E80(entity, 3, prop3b);
				uint32_t sendBuf[1] = { prop3b };
				SendScript(n40, -5, sendBuf);
			}
			if (saved())
				return;
			{
				int slot = (int)(uintptr_t)entity;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
			}
			if (saved())
				return;
			PollWord_869E80(node5, 0x30, listWord);
			nodeMarker(node5, 0x30);
		}

		//  op7 index-of Global[65] list(entity): bail when node5 is
		//  already in Cache params[0x510] (native pp words at
		//  G+0x60/0x64/0x68 = {out, node5, listWord}).
		{
			uint32_t list65 = cacheWord(0x510);
			cacheMarker(0x124);
			int index = -1;
			DataType* const type65 = (DataType*)GlobalScriptsArray[65];
			if (type65)
			{
				int* pp[3] = { &index, (int*)&node5Word, (int*)&list65 };
				type65->PerformOperation(7, pp);
			}
			if (index >= 0)
				return;
		}

		//  Cursor rotation on Cache params[0x58C] over params[0x510]:
		//  advance, wrap to 0 when the new index reaches the count,
		//  then target = list[Cache 0x58C].
		uint32_t target = 0;
		{
			uint32_t list65 = cacheWord(0x510);
			cacheMarker(0x124);
			const int next = (int)cacheWord(0x58c) + 1;
			cacheMarker(0x143);
			setCacheWord(0x58c, (uint32_t)next);
			list65 = cacheWord(0x510);
			cacheMarker(0x124);
			if (next >= WaitingListCount(list65, 65))
			{
				cacheMarker(0x143);
				setCacheWord(0x58c, 0);
			}
			list65 = cacheWord(0x510);
			cacheMarker(0x124);
			target = EntityListIndexWord65(list65, (int)cacheWord(0x58c));
		}
		Node* const targetNode = (Node*)(uintptr_t)target;

		{
			uint32_t sendBuf[1] = { target };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -12, sendBuf);
		}
		if (saved())
			return;
		if (targetNode)
			targetNode->TriggerGlobalScript(0x30d, nullptr);
		if (saved())
			return;
		setProp(targetNode, 0x280, 2);
		setProp(targetNode, 0x282, 1);
		{
			uint32_t value = 0;
			getProp(node5, 0xa89, value);
			setProp(targetNode, 0xa89, value);
		}
		setProp(targetNode, 0xa8a, 1);
		addProp(targetNode, 3, (uint32_t)(uintptr_t)argNode);

		//  Nested s_genericres loop over journal params[0x14]
		//  list(list(s_genericres)) (Global[403]): outer element is
		//  FIXED index 1, inner list (Global[336]) indexed by the
		//  counter. For each inner element whose word 0 has property 5
		//  whose own 0x15 property is node5, add 0x15 = target on that
		//  p5 node.
		{
			int counter = -1;
			for (;;)
			{
				Node* const journal = ParamNode(current, 0x40);
				nodeMarker(journal, 4);
				++counter;
				uint32_t innerWord = 0;
				{
					const uint32_t outerWord = ParamWord(journal, 0x14);
					DataType* const outerType = (DataType*)GlobalScriptsArray[403];
					if (outerWord && outerType)
					{
						uint32_t word = outerWord;
						int index = 1;
						int* pp[3] = { (int*)&innerWord, &index, (int*)&word };
						outerType->PerformOperation(10, pp);
					}
				}
				if (counter >= WaitingListCount(innerWord, 336))
				{
					if (innerWord)
					{
						DataType* const innerListType = (DataType*)GlobalScriptsArray[336];
						if (innerListType)
							innerListType->Delete((char*)&innerWord);
					}
					break;
				}
				uint32_t generic[16] = {};
				WaitingListIndex(innerWord, 336, counter, generic);
				{
					Node* const word0 = (Node*)(uintptr_t)generic[0];
					if (word0)
					{
						uint32_t p5 = 0;
						PollWord_869E80(word0, 5, p5);
						if (p5 != 0)
						{
							uint32_t p5b = 0;
							PollWord_869E80(word0, 5, p5b);
							Node* const p5Node = (Node*)(uintptr_t)p5b;
							uint32_t p15 = 0;
							PollWord_869E80(p5Node, 0x15, p15);
							if (p15 == node5Word)
							{
								uint32_t p5c = 0;
								PollWord_869E80(word0, 5, p5c);
								addProp((Node*)(uintptr_t)p5c, 0x15, target);
							}
						}
					}
				}
				if (innerWord)
				{
					DataType* const innerListType = (DataType*)GlobalScriptsArray[336];
					if (innerListType)
						innerListType->Delete((char*)&innerWord);
				}
			}
		}

		//  Property copy block. Both 0x46 polls must be nonzero.
		{
			uint32_t t46 = 0, n46 = 0;
			PollWord_869E80(targetNode, 0x46, t46);
			PollWord_869E80(node5, 0x46, n46);
			if (t46 != 0 && n46 != 0)
			{
				uint32_t value = 0;
				PollWord_869E80(targetNode, 0x46, t46);
				PollWord_869E80(node5, 0x46, n46);
				getProp((Node*)(uintptr_t)n46, 0x169, value);
				setProp((Node*)(uintptr_t)t46, 0x169, value);
				PollWord_869E80(targetNode, 0x46, t46);
				PollWord_869E80(node5, 0x46, n46);
				getProp((Node*)(uintptr_t)n46, 0x16a, value);
				setProp((Node*)(uintptr_t)t46, 0x16a, value);
				PollWord_869E80(targetNode, 0x46, t46);
				PollWord_869E80(node5, 0x46, n46);
				getProp((Node*)(uintptr_t)n46, 0x28, value);
				setProp((Node*)(uintptr_t)t46, 0x28, value);
			}
		}
		{
			uint32_t value = 0;
			getProp(node5, 0x2af, value); addProp(targetNode, 0x21, value);
			getProp(node5, 0x2af, value); addProp(targetNode, 0x20, value);
			PollWord_869E80(node5, 0x23, value); addProp(targetNode, 0x23, value);
			PollWord_869E80(node5, 0x24, value); addProp(targetNode, 0x24, value);
			getProp(argNode, 0x2d, value); setProp(targetNode, 0x2d, value);
			getProp(argNode, 0x2d, value); addProp(targetNode, 0x29, value);
			getProp(argNode, 0x2d, value); addProp(targetNode, 0x2a, value);
			getProp(node5, 0x289, value); setProp(targetNode, 0x289, value);
			getProp(node5, 0x287, value); setProp(targetNode, 0x287, value);
			PollWord_869E80(node5, 0xa, value); addProp(targetNode, 0xa, value);
			getProp(node5, 0x2ae, value); setProp(targetNode, 0x2ae, value);
			getProp(node5, 0x2af, value); setProp(targetNode, 0x2af, value);
			getProp(node5, 0x2b0, value); setProp(targetNode, 0x2b0, value);
		}
		if (node5)
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			node5->GetWorldPos(worldPos);
			if (targetNode)
				targetNode->SetWorldPos((int*)&worldPos);
		}
		if (saved())
			return;
		if (node5)
		{
			int quat[4] = { 0, 0, 0, 1 };
			node5->GetWorldOrient(quat);
			if (targetNode)
				targetNode->SetWorldOrient(*reinterpret_cast<Orientation*>(quat));
		}
		if (saved())
			return;
		{
			uint32_t value = 0;
			getProp(node5, 0x36d, value); setProp(targetNode, 0x36d, value);
			getProp(node5, 0x2d, value); setProp(targetNode, 0x2d, value);
		}

		//  0x130 gate: nonzero -> re-enable target and stop; zero ->
		//  disable target, tag arg[0], disable arg[0], clear its 0x282
		//  and trigger 0x30C on target.
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		if (ParamWord(current, 0x130) != 0)
		{
			int slot = (int)target;
			Helper_62E140(t, &slot);
			return;
		}
		{
			int slot = (int)target;
			Helper_62E110(t, &slot);
		}
		if (saved())
			return;
		addProp(argNode, 0xc, 1);
		addProp(argNode, 5, target);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		{
			int slot = (int)(uintptr_t)argNode;
			Helper_62E110(t, &slot);
		}
		if (saved())
			return;
		setProp(argNode, 0x282, 0);
		if (targetNode)
			targetNode->TriggerGlobalScript(0x30c, nullptr);
	}

	// Native 0x72EE10-0x72EE30 (thr jmp tail; method id 0x304,
	// thread Proc_72C650): wrapper for helper 0x72E350 (thread,
	// &{*(uint32_t*)args}) then tails to DecreaseStateMessageCount
	// (0x48CD50). The helper is ported as Helper_72E350 above.
	static void State_72EE10(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72EE10\n");
		if (!t)
			return;
		uint32_t arg = args ? *(const uint32_t*)args : 0;
		Helper_72E350(t, &arg);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D690-0x72D722 (thr jmp tail; method id 0x3A1,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{1}), suspend block, sends -14 then
	// -6 to params[0x30], tails).
	static void State_72D690(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D690\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -6, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D5F0-0x72D682 (thr jmp tail; method id 0x3A4,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{1}), suspend block, sends -14 then
	// -8 to params[0x30], tails).
	static void State_72D5F0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D5F0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -8, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72DBE0-0x72DC22 (thr jmp tail; method id 0x3D0,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{1}), suspend block, sends -14 then
	// -31 to params[0x30], tails).
	static void State_72DBE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DBE0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -31, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72DB30-0x72DBD4 ret (method id 0x3E1, thread
	// Proc_72C650): TriggerScript(0x53,0xAB,{1}) on params[0x30]
	// params[0x10]; bail if saved. Send -14 to params[0x30];
	// bail if saved. params[0x2C] node _86B4B0(0x54), its
	// params[0x170]=1; node _86B4B0(0x3D), node params[0x108]=1;
	// clear suspend flags on params[0x2C] thread if present.
	// Tail: DecreaseStateMessageCount.
	static void State_72DB30(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DB30\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const n2c = ParamNode(node, 0x2c))
		{
			n2c->_86B4B0(0x54);
			SetParamWord(n2c, 0x170, 1);
		}
		if (node)
		{
			node->_86B4B0(0x3d);
			SetParamWord(node, 0x108, 1);
		}
		ClearParam2CThreadSuspendFlags(node);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D540-0x72D553 (thr jmp tail; method id 0x40A,
	// thread Proc_72C650). Wrapper: calls helper 0x72AE10
	// (thread, 0) then tails to DecreaseStateMessageCount
	// (0x48CD50). Helper 0x72AE10-0x72AE8E ret (real body in
	// TOD-GOG; the old dump had a SecuROM thunk): buf =
	// {params[0x2C] params[0x158]}; Helper_72A870(t, buf); bail if
	// saved. Poll property 0x372 (0x86A6A0) on params[0x2C]
	// params[0x158] node -> poll node; poll node
	// TriggerGlobalScript(0x19B, nullptr) (0x86A340); bail if saved;
	// send -13 to params[0x2C] (0x869E60). Null guards are port-side.
	static void State_72D540(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D540\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { ParamWord(ParamNode(node, 0x2c), 0x158) };
		Helper_72A870(t, buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Node* const n2c = ParamNode(node, 0x2c);
		uint32_t poll = ParamWord(n2c, 0x158);
		if (Node* const prop = ParamNode(n2c, 0x158))
			prop->GetScriptEntityPropertyValue(0x372, (uint8_t*)&poll);
		if (Node* const target = (Node*)(uintptr_t)poll)
			target->TriggerGlobalScript(0x19b, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(n2c, -13, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BD70 (method id 0x444, thread Proc_72BCE0),
	// 0x72BD70-0x72BDD5 (tail jmp), int3 pad to 0x72BDE0. Callees:
	// 86B4B0 x2, 869E60, 48CD50 tail. Node = Cache ([0xA3B58C])
	// params[0x2B0] (re-read at each use): node _86B4B0(0x6D),
	// node params[0x1D4] = 9; node _86B4B0(0x6A), node
	// params[0x1C8] = 0; send -14 to node; tail.
	static void State_72BD70(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BD70\n");
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6d);
			if (node->m_Parameters)
				node->m_Parameters[0x1d4 / 4] = 9;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6a);
			if (node->m_Parameters)
				node->m_Parameters[0x1c8 / 4] = 0;
		}
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -14, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BDE0 (method id 0x445, thread Proc_72BCE0),
	// 0x72BDE0-0x72BE45 (tail jmp), int3 pad to 0x72BE50. Same
	// shape as State_72BD70 on Cache params[0x2B0] node (re-read
	// at each use): node _86B4B0(0x6C), node params[0x1D0] = 9;
	// node _86B4B0(0x69), node params[0x1C4] = 0; send -15 to
	// node; DecreaseStateMessageCount tail.
	static void State_72BDE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BDE0\n");
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6c);
			if (node->m_Parameters)
				node->m_Parameters[0x1d0 / 4] = 9;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x69);
			if (node->m_Parameters)
				node->m_Parameters[0x1c4 / 4] = 0;
		}
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -15, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72BE50 (method id 0x446, thread Proc_72BCE0),
	// 0x72BE50-0x72BEB5 (tail jmp), int3 pad to 0x72BEC0. Same
	// shape as State_72BD70 on Cache params[0x2B0] node (re-read
	// at each use): node _86B4B0(0x6E), node params[0x1D8] = 9;
	// node _86B4B0(0x6B), node params[0x1CC] = 0; send -16 to
	// node; DecreaseStateMessageCount tail.
	static void State_72BE50(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BE50\n");
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6e);
			if (node->m_Parameters)
				node->m_Parameters[0x1d8 / 4] = 9;
		}
		if (Node* const node = ParamNode(CacheScriptNode, 0x2b0))
		{
			node->_86B4B0(0x6b);
			if (node->m_Parameters)
				node->m_Parameters[0x1cc / 4] = 0;
		}
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -16, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C100 (method id 0x447, thread Proc_72BCE0),
	// 0x72C100-0x72C156 (tail jmp), int3 pad to 0x72C160. ebp =
	// CurrentScriptNode ([0xA3B75C]), edi = its params captured
	// at entry, esi = thread. Calls Helper_72B2D0(thread) (native
	// pushes cdecl (0, thread); ported above), then bails to the
	// tail when [thread+0x3C] is set: send -3 to params[0x28],
	// -9 to params[0x2C], -12 to params[0x30] (869E60 each,
	// checking the saved callstack after every send). The params
	// pointer is the one captured before the helper call, so the
	// helper's CurrentScriptNode = CommonScriptNode side effect
	// does not redirect the sends.
	static void State_72C100(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C100\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_72B2D0(t);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x28), -3, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x2c), -9, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -12, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72C630 (method id 0x448, thread Proc_72BCE0),
	// 0x72C630-0x72C643 (tail jmp), int3 pad to 0x72C650.
	// Wrapper only: calls helper 0x72AFC0 (thread, 0) then tails to
	// DecreaseStateMessageCount; the helper is 0x72AFC0-0x72B2CE.
	// Decode: wide = tBuiltin->IsWideScreen(int) (0x485640);
	// screen[1] = 480; screen[0] = wide ? 853 : 640;
	// tBuiltin->SetVirtualHudScreenSize(screen) (0x485480 -- native
	// takes int* and converts to float, so the float pair is
	// equivalent for the repo's float* signature). Then on
	// CacheScriptNode: _86B4B0(0); params float[0x80] = wide ?
	// 853.0f ([0x9C63C8]) : 640.0f ([0x9B3974]); _86B4B0(1); params
	// float[0x84] = 480.0f ([0x9B3970]). Common: _86B4B0(2);
	// params[0x88] = params[0x80] * 0.5f ([0x9B37C8]); _86B4B0(3);
	// params[0x8C] = params[0x84] * 0.5f; _86B4B0(5);
	// params[0x94] = (float)(int)(params[0x90] * params[0x80] * 0.5f);
	// _86B4B0(6); params[0x98] =
	// (float)(int)(params[0x90] * params[0x84] * 0.5f). Then
	// GetScene (0x88C570) and GetScreenSize (0x88C7B0) on the frame
	// node's scene; bail to the tail if saved. _86B4B0(7);
	// params[0x9C] = v.x; _86B4B0(8); params[0xA0] = v.y (the native
	// also assembles {v.x,v.y,v.z,0} in stack scratch but only stores
	// x and y back). Null guards are port-side.
	static void State_72C630(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C630\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int wide = 0;
		if (tBuiltin)
			tBuiltin->IsWideScreen(&wide);
		{
			float screen[2] = { wide ? 853.0f : 640.0f, 480.0f };
			if (tBuiltin)
				tBuiltin->SetVirtualHudScreenSize(screen);
		}
		auto storeFloat = [](const int byteOffset, const float value) {
			SetParamWord(CacheScriptNode, byteOffset,
			             *reinterpret_cast<const uint32_t*>(&value));
		};
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0);
		storeFloat(0x80, wide ? 853.0f : 640.0f);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(1);
		storeFloat(0x84, 480.0f);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(2);
		storeFloat(0x88, ParamFloat(CacheScriptNode, 0x80) * 0.5f);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(3);
		storeFloat(0x8c, ParamFloat(CacheScriptNode, 0x84) * 0.5f);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(5);
		storeFloat(0x94, (float)(int)(ParamFloat(CacheScriptNode, 0x90) *
		                              ParamFloat(CacheScriptNode, 0x80) * 0.5f));
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(6);
		storeFloat(0x98, (float)(int)(ParamFloat(CacheScriptNode, 0x90) *
		                              ParamFloat(CacheScriptNode, 0x84) * 0.5f));
		Vector3f screenPos;
		Entity* const sceneEnt = node ? node->GetScene() : nullptr;
		Node* const scene = static_cast<Node*>(sceneEnt);
		if (scene)
			scene->GetScreenSize(screenPos);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(7);
		storeFloat(0x9c, screenPos.x);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(8);
		storeFloat(0xa0, screenPos.y);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D500-0x72D513 (thr jmp tail; method id 0x449,
	// thread Proc_72C650). Wrapper: calls helper 0x72A690
	// (thread, 0) then tails to DecreaseStateMessageCount
	// (0x48CD50). Helper 0x72A690-0x72A77C ret (real body in
	// TOD-GOG; the old dump had a SecuROM thunk): five rounds of
	// CurrentScriptNode = CommonScriptNode; Local_62EF90(t, &slot)
	// with slot = frame params[0x5C], Cache params[0x278], frame
	// params[0x40], frame params[0x4C], Cache params[0x2B8], each
	// followed by a saved-callstack bail (the last round has none).
	// frame params is captured at entry.
	static void State_72D500(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D500\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto run = [&](const uint32_t value) -> bool {
			int slot = (int)value;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Local_62EF90(t, &slot);
			return t->HasSavedCallStack();
		};
		if (run(ParamWord(node, 0x5c))) { t->DecreaseStateMessageCount(); return; }
		if (run(ParamWord(CacheScriptNode, 0x278))) { t->DecreaseStateMessageCount(); return; }
		if (run(ParamWord(node, 0x40))) { t->DecreaseStateMessageCount(); return; }
		if (run(ParamWord(node, 0x4c))) { t->DecreaseStateMessageCount(); return; }
		run(ParamWord(CacheScriptNode, 0x2b8));
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D520-0x72D533 (thr jmp tail; method id 0x44A,
	// thread Proc_72C650). Wrapper: calls helper 0x72A780
	// (thread, 0) then tails to DecreaseStateMessageCount
	// (0x48CD50). Helper 0x72A780-0x72A866 ret (real body in
	// TOD-GOG; the old dump had a SecuROM thunk): five rounds of
	// CurrentScriptNode = CommonScriptNode; Local_62F020(t, &slot)
	// with slot = Cache params[0x278], Cache params[0x2B8], frame
	// params[0x40], frame params[0x4C], frame params[0x5C], the
	// first four followed by a saved-callstack bail (the last has
	// none). frame params is captured at entry.
	static void State_72D520(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D520\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto run = [&](const uint32_t value) -> bool {
			int slot = (int)value;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Local_62F020(t, &slot);
			return t->HasSavedCallStack();
		};
		if (run(ParamWord(CacheScriptNode, 0x278))) { t->DecreaseStateMessageCount(); return; }
		if (run(ParamWord(CacheScriptNode, 0x2b8))) { t->DecreaseStateMessageCount(); return; }
		if (run(ParamWord(node, 0x40))) { t->DecreaseStateMessageCount(); return; }
		if (run(ParamWord(node, 0x4c))) { t->DecreaseStateMessageCount(); return; }
		run(ParamWord(node, 0x5c));
		t->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x869E80 thunk (per-file copy): poll one entity
	//  property word through the node's baked script
	//  (m_ScriptEntity->Script->GetEntityPropertyValue), out zeroed
	//  first. Distinct from Node::GetScriptEntityPropertyValue
	//  (@86A6A0), which routes through m_ScriptEntity->GetPropertyValue.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	// ---- s_blockload helpers for Helper_72E0A0 (cutscene_load_ctrl
	// copies, with owned string copies instead of the pool helper) ----

	//  Purpose: release an owned char[] copy (@4014B0 ReleaseMemory
	//  wrapper over @4778D0; HUD_combo_root copy).
	static void ReleaseFormatted_4014B0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: s_blockload ReturnNew @87AE70 model on Global[95]
	//  ("s_blockload": pBlock entity + sTeleportName string): the
	//  record stays in the native handle-in-slot form, so the
	//  allocation goes through StructType::NewRecordHandle
	//  (StructType.h), which zeroes the words and ReturnNews each
	//  field (entity no-op, string null).
	static void BlockLoadReturnNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->NewRecordHandle(slot);
			return;
		}
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	//  Purpose: s_blockload Delete @87AE10 model: the record's word1
	//  string is an owned new char[] copy (StructType::Delete treats
	//  strings as borrowed), so free it first, then let the type
	//  tear down the record; the slot itself is left dangling as
	//  native (callers pop immediately).
	static void BlockLoadDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			if (buf[1])
				delete[] (char*)(uintptr_t)buf[1];
			buf[1] = 0;
			int word = slot;
			((StructType*)type)->DeleteRecordHandle(word);
			//  Native leaves the (now freed) pointer in the caller's
			//  slot; the port clears it so a later pop cannot be
			//  mistaken for a live record.
			slot = 0;
			return;
		}
		delete[] buf;
		slot = 0;
	}

	//  Purpose: deep-copy an s_blockload word pair with an owned
	//  string copy: StructType::CloneRecordHandle per-field-clones
	//  the record (copies the string pointer, borrowed), then word1
	//  is replaced by its own copy so both records can be freed.
	static uint32_t* BlockLoadCloneWords(const uint32_t* src)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			int slot = 0;
			uint32_t* const buf = ((StructType*)type)->CloneRecordHandle(slot, src);
			if (buf && src && src[1])
			{
				const char* const str = (const char*)(uintptr_t)src[1];
				char* const copy = new char[std::strlen(str) + 1];
				std::strcpy(copy, str);
				buf[1] = (uint32_t)(uintptr_t)copy;
			}
			return buf;
		}
		uint32_t* const buf = new uint32_t[2]();
		if (src)
		{
			buf[0] = src[0];
			if (src[1])
			{
				const char* const str = (const char*)(uintptr_t)src[1];
				char* const copy = new char[std::strlen(str) + 1];
				std::strcpy(copy, str);
				buf[1] = (uint32_t)(uintptr_t)copy;
			}
		}
		return buf;
	}

	//  Purpose: op9 push_back of an s_blockload entry onto the
	//  Global[83] list with a deep clone (master_control_load_ctrl
	//  BlockLoadListPushClone model: op9 placeholder, then op11
	//  assign of the clone).
	static void BlockLoadListPushClone83(const uint32_t listWord, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		uint32_t* const clone = BlockLoadCloneWords(srcWords);
		uint32_t word = listWord;
		int* pp[2] = { (int*)(uintptr_t)clone[0], (int*)&word };
		listType->PerformOperation(9, pp);
		int count = 0;
		int* ppCount[2] = { &count, (int*)&word };
		listType->PerformOperation(5, ppCount);
		const int index = count - 1;
		if (index >= 0)
		{
			int idx = index;
			uint32_t w = listWord;
			int* pp11[3] = { &idx, (int*)clone, (int*)&w };
			listType->PerformOperation(11, pp11);
		}
		delete[] clone;
	}

	//  Purpose: Global[65] list element word via op10
	//  (master_control_load_ctrl EntityListIndexWord copy).
	static uint32_t EntityListIndexWord65(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		uint32_t out = 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}

	//  Purpose: Folder block id @87E630 (sign-extended 28-bit id at
	//  node+0x50; master_control_load_ctrl BlockIdOf copy).
	static int BlockIdOf87E630(Node* node)
	{
		if (!node || !IsRegisteredNode(node))
			return 0;
		return static_cast<Folder_*>(node)->GetBlockId();
	}

	//  Purpose: native @0x72E0A0 (helper of State_72EE40, method
	//  0x44B): stages an s_blockload from the target node's 0x2AF
	//  entry of the Cache 0x468 list, then pushes it onto the Cache
	//  0x25C node's 0xA8 list(s_blockload). It first bumps the scene
	//  through TriggerScript(0x49,0x4E,{0,4}) and compares the target's
	//  0xA9F/0x2AF words to decide whether the entry is ready.
	static void Helper_72E0A0(ScriptThread* thread, uint32_t* arg)
	{
		uint32_t local4 = 0;
		BlockLoadReturnNew((int&)local4);

		Node* const target = arg ? (Node*)(uintptr_t)*arg : nullptr;
		uint32_t local28 = 0;
		if (target)
			PollWord_869E80(target, 5, local28);
		if (local28 == 0)
		{
			BlockLoadDelete((int&)local4);
			return;
		}

		int localC = 0;
		Node* const current = ScriptThread::CurrentScriptNode;
		Entity* const scene = current ? current->GetScene() : nullptr;
		uint32_t trig[2] = { 0, 4 };
		if (scene)
			((Node*)scene)->TriggerScript(0x49, 0x4e, (const uint8_t*)trig);
		local28 = trig[0];
		if (thread->HasCallStackRef())
		{
			BlockLoadDelete((int&)local4);
			return;
		}

		uint32_t local30 = 0, local2c = 0;
		if (local28 == 0)
			localC = 1;
		else
		{
			PollWord_869E80(target, 0xa9f, local30);
			PollWord_869E80(target, 0x2af, local2c);
			if (local30 != local2c)
				localC = 1;
			else if (localC == 0)
			{
				BlockLoadDelete((int&)local4);
				return;
			}
		}

		Node* const list468 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x468 / sizeof(uint32_t)] : nullptr;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xfa);
		PollWord_869E80(target, 0x2af, local30);
		if (EntityListIndexWord65((uint32_t)(uintptr_t)list468, (int)local30) == 0)
		{
			BlockLoadDelete((int&)local4);
			return;
		}

		if (CacheScriptNode) CacheScriptNode->_86B4B0(0xfa);
		PollWord_869E80(target, 0x2af, local30);
		Node* const n140 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x140 / sizeof(uint32_t)] : nullptr;
		uint32_t local20 = 0;
		{
			int ga[2] = { 0, (int)(uintptr_t)n140 };
			if (n140) n140->HasPropertyId(ga);
			local20 = (uint32_t)ga[0];
		}
		if (local20 != 0)
		{
			if (CacheScriptNode) CacheScriptNode->_86B4B0(0xfa);
			uint32_t local2c2 = 0;
			PollWord_869E80(target, 0x2af, local2c2);
			if (BlockIdOf87E630((Node*)(uintptr_t)EntityListIndexWord65((uint32_t)(uintptr_t)list468, (int)local2c2)) != 0)
			{
				if (CacheScriptNode) CacheScriptNode->_86B4B0(0xfa);
				uint32_t local24 = 0;
				PollWord_869E80(target, 0x2af, local24);
				uint32_t* const st = (uint32_t*)(uintptr_t)local4;
				st[0] = EntityListIndexWord65((uint32_t)(uintptr_t)list468, (int)local24);
				if (st[1]) ReleaseFormatted_4014B0(st[1]);
				//  Native: st[1] = "" (0x9B3356); StringType::Clone(&st[1],&st[1])
				//  on the released field. In the port Clone(null) is a no-op.
				st[1] = 0;
				const uint32_t n25cWord = (CacheScriptNode && CacheScriptNode->m_Parameters)
					? CacheScriptNode->m_Parameters[0x25c / sizeof(uint32_t)] : 0;
				uint32_t listA8 = 0;
				{
					Node* const n25c = (Node*)(uintptr_t)n25cWord;
					listA8 = (n25c && n25c->m_Parameters)
						? n25c->m_Parameters[0xa8 / sizeof(uint32_t)] : 0;
				}
				if (CacheScriptNode) CacheScriptNode->_86B4B0(0x27);
				BlockLoadListPushClone83(listA8, st);
			}
		}
		BlockLoadDelete((int&)local4);
	}

	// Native 0x72EE40-0x72EE60 (thr jmp tail; method id 0x44B,
	// thread Proc_72C650): wrapper for helper 0x72E0A0 (thread,
	// &{*(uint32_t*)args}) then tails to DecreaseStateMessageCount
	// (0x48CD50). The helper is ported as Helper_72E0A0 above.
	static void State_72EE40(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72EE40\n");
		if (!t)
			return;
		uint32_t arg = args ? *(const uint32_t*)args : 0;
		Helper_72E0A0(t, &arg);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D730-0x72D762 (thr jmp tail; method id 0x44C,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{1}), suspend block, sends -14 then
	// -10 to params[0x30], tails).
	static void State_72D730(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D730\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -10, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72D9E0-0x72DA85 ret (method id 0x44D, thread
	// Proc_72C650): TriggerScript(0x53,0xAB,{0}) on params[0x30]
	// params[0x10]; bail if saved. Suspend params[0x2C] thread.
	// Send -14 to params[0x30]; bail if saved. Send -28 with
	// buf={((uint32_t*)args)[0]} to params[0x30]. Tail.
	static void State_72D9E0(ScriptThread* t, void* args)
	{
		Trace("[master_control] state 0x72D9E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 0 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf2[1] = { ArgWord(args) };
			SendScript(ParamNode(node, 0x30), -28, buf2);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x72DA90-0x72DAD2 (thr jmp tail; method id 0x44E,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{0}), suspend block, sends -14 then
	// -33 to params[0x30], tails).
	static void State_72DA90(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DA90\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 0 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -33, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72DC80-0x72DCC2 (thr jmp tail; method id 0x44F,
	// thread Proc_72C650): identical shape to State_72D7D0
	// (TriggerScript(0x53,0xAB,{1}), suspend block, sends -14 then
	// -32 to params[0x30], tails).
	static void State_72DC80(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DC80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 1 };
		if (Node* const target = ParamNode(ParamNode(node, 0x30), 0x10))
			target->TriggerScript(0x53, 0xab, (const uint8_t*)buf);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SuspendParam2CThread(node);
		SendScript(ParamNode(node, 0x30), -14, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x30), -32, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x72E070-0x72E096 (thr jmp tail; method id 0x450,
	// thread Proc_72C650): node _86B4B0(0x44); node params float
	// [0x124] = 1.0f ([0x9B33EC]); DecreaseStateMessageCount tail.
	static void State_72E070(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72E070\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x44);
		if (node && node->m_Parameters)
		{
			const float one = 1.0f;
			node->m_Parameters[0x124 / 4] = *reinterpret_cast<const uint32_t*>(&one);
		}
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control", "Node", false, true);

		//  *(inst+0x60) = 0x72BCE0 at 0x72EEB8 in native ctor 0x72EE70.
		inst->SetField60(&Proc_72BCE0);
		
		inst->AddMember(0xb66, nullptr, 0);
		inst->AddMember(0x608, nullptr, 0);
		inst->AddMember(0x7ad, nullptr, 0);
		inst->AddMember(0xdcf, nullptr, 0);
		inst->AddMember(0xdd0, nullptr, 0);
		inst->AddMember(0xb4a, nullptr, 0);
		inst->AddMember(0x6c2, nullptr, 0);
		inst->AddMember(0x6c6, nullptr, 0);
		inst->AddMember(0xcbc, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0x5bb, nullptr, 0);
		inst->AddMember(0x640, nullptr, 0);
		inst->AddMember(0xdd1, nullptr, 0);
		inst->AddMember(0xdd2, nullptr, 0);
		inst->AddMember(0x8da, nullptr, 0);
		inst->AddMember(0x6c8, nullptr, 0);
		inst->AddMember(0xdd3, nullptr, 0);
		inst->AddMember(0xdd4, nullptr, 0);
		inst->AddMember(0x8d7, nullptr, 0);
		inst->AddMember(0x918, nullptr, 0);
		inst->AddMember(0x611, nullptr, 0);
		inst->AddMember(0xdd5, nullptr, 0);
		inst->AddMember(0xdd6, nullptr, 0);
		inst->AddMember(0x63f, nullptr, 0);
		inst->AddMember(0xdd7, nullptr, 0);
		inst->AddMember(0xdd8, (char*)"false", 0);
		inst->AddMember(0xad7, (char*)"false", 0);
		inst->AddMember(0xdd9, nullptr, 0);
		inst->AddMember(0xad8, nullptr, 0);
		inst->AddMember(0xdda, nullptr, 0);
		inst->AddMember(0xad6, (char*)"false", 0);
		inst->AddMember(0x83d, (char*)"false", 0);
		inst->AddMember(0xddb, (char*)"false", 0);
		inst->AddMember(0xddc, (char*)"false", 0);
		inst->AddMember(0xddd, (char*)"false", 0);
		inst->AddMember(0xdde, (char*)"false", 0);
		inst->AddMember(0xddf, (char*)"true", 0);
		inst->AddMember(0x917, (char*)"true", 0);
		inst->AddMember(0x914, (char*)"false", 0);
		inst->AddMember(0xbef, (char*)"false", 0);
		inst->AddMember(0xde0, (char*)"false", 0);
		inst->AddMember(0xde1, (char*)"0", 0);
		inst->AddMember(0xde2, (char*)"1", 0);
		inst->AddMember(0xde3, (char*)"0", 0);
		inst->AddMember(0xde4, nullptr, 0);
		inst->AddMember(0xde5, nullptr, 0);
		inst->AddMember(0x93f, (char*)"false", 0);
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xd70, nullptr, 0);
		inst->AddMember(0xd7d, nullptr, 0);
		inst->AddMember(0xd7e, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0xd7b, nullptr, 0);
		inst->AddMember(0xd7c, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xca1, nullptr, 0);
		inst->AddMember(0xca2, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xca0, nullptr, 0);
		inst->AddMember(0xdc8, (char*)"false", 0);
		inst->AddMember(0xde6, (char*)"0.000000", 0);
		inst->AddMember(0xb5a, (char*)"false", 0);
		inst->AddMember(0xc5f, (char*)"true", 0);
		inst->AddMember(0xde7, nullptr, 0);
		inst->AddMember(0xde8, nullptr, 0);
		inst->AddMember(0xcb7, nullptr, 0);
		inst->AddMember(0xde9, nullptr, 0);
		inst->AddMember(0xc61, (char*)"false", 0);
		inst->AddMember(0xcc0, (char*)"false", 0);
		inst->AddMember(0xdea, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x72EE70
		//	(field_60 0x72BCE0 above; 37 methods and 13 locals below in
		//	native order). Every handler is ported above, including the
		//	two large-helper wrappers State_72EE10 (Helper_72E350) and
		//	State_72EE40 (Helper_72E0A0), preserving registration
		//	indices and dispatch shape.
		inst->AddMethod(0x125, &Proc_72C650, &State_72D7D0);
		inst->AddMethod(0x13A, &Proc_72BCE0, &State_72C580);
		inst->AddMethod(0x13C, &Proc_72BCE0, &State_72BEC0);
		inst->AddMethod(0x13D, &Proc_72BCE0, &State_72C410);
		inst->AddMethod(0x161, &Proc_72BCE0, &State_72C5A0);
		inst->AddMethod(0x183, &Proc_72C650, &State_72D5D0);
		inst->AddMethod(0x194, &Proc_72C650, &State_72D560);
		inst->AddMethod(0x1A0, &Proc_72C650, &State_72DFE0);
		inst->AddMethod(0x1D6, &Proc_72BCE0, &State_72C160);
		inst->AddMethod(0x1DA, &Proc_72BCE0, &State_72EDE0);
		inst->AddMethod(0x1E7, &Proc_72BCE0, &State_72BD60);
		inst->AddMethod(0x1EF, &Proc_72C650, &State_72D870);
		inst->AddMethod(0x21B, &Proc_72C650, &State_72D580);
		inst->AddMethod(0x24E, &Proc_72C650, &State_72DD20);
		inst->AddMethod(0x268, &Proc_72C650, &State_72E020);
		inst->AddMethod(0x28F, &Proc_72C650, &State_72D4D0);
		inst->AddMethod(0x290, &Proc_72C650, &State_72D910);
		inst->AddMethod(0x2BE, &Proc_72BCE0, &State_72C250);
		inst->AddMethod(0x304, &Proc_72C650, &State_72EE10);
		inst->AddMethod(0x3A1, &Proc_72C650, &State_72D690);
		inst->AddMethod(0x3A4, &Proc_72C650, &State_72D5F0);
		inst->AddMethod(0x3D0, &Proc_72C650, &State_72DBE0);
		inst->AddMethod(0x3E1, &Proc_72C650, &State_72DB30);
		inst->AddMethod(0x40A, &Proc_72C650, &State_72D540);
		inst->AddMethod(0x444, &Proc_72BCE0, &State_72BD70);
		inst->AddMethod(0x445, &Proc_72BCE0, &State_72BDE0);
		inst->AddMethod(0x446, &Proc_72BCE0, &State_72BE50);
		inst->AddMethod(0x447, &Proc_72BCE0, &State_72C100);
		inst->AddMethod(0x448, &Proc_72BCE0, &State_72C630);
		inst->AddMethod(0x449, &Proc_72C650, &State_72D500);
		inst->AddMethod(0x44A, &Proc_72C650, &State_72D520);
		inst->AddMethod(0x44B, &Proc_72C650, &State_72EE40);
		inst->AddMethod(0x44C, &Proc_72C650, &State_72D730);
		inst->AddMethod(0x44D, &Proc_72C650, &State_72D9E0);
		inst->AddMethod(0x44E, &Proc_72C650, &State_72DA90);
		inst->AddMethod(0x44F, &Proc_72C650, &State_72DC80);
		inst->AddMethod(0x450, &Proc_72C650, &State_72E070);

		inst->AddLocal(&Proc_72BCE0, tTRUTH);
		inst->AddLocal(&Proc_72BCE0, tEntity);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72C650, tTRUTH);
		inst->AddLocal(&Proc_72C650, tNUMBER);
		inst->AddLocal(&Proc_72C650, tNUMBER);
		inst->AddLocal(&Proc_72C650, tTRUTH);
		inst->AddLocal(&Proc_72C650, tINTEGER);
		inst->AddLocal(&Proc_72C650, tINTEGER);
		inst->AddLocal(&Proc_72C650, (DataType*)GlobalScriptsArray[56]);
		inst->AddLocal(&Proc_72C650, (DataType*)GlobalScriptsArray[68]);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control::Create();