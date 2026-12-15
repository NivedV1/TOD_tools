// master_control_collision_ctrl script class.
//
// Native ctor 0x738290 in TOD-GOG.exe (the
// "master_control_collision_ctrl" string at 0x9C671C is pushed at
// 0x7382BB and Scriptbaked ctor 0x48A530 is called at 0x7382C2 with
// ("master_control_collision_ctrl" @0x9C671C, "Node" @0x9BDE64, 0,
// 0)); field_60 is stored at 0x7382D8: movl $0x735170,0x60(%esi)).
// Then 8 AddMember calls (0x48AF10; order/defaults unchanged
// below), 1 AddMethod call (0x48A690; push order is state, thread,
// id: state 0x735420, thread 0x735170, id 0x1CC) and 45 AddLocal
// calls (0x48A700; push order is type, proc; every local belongs
// to the field_60 thread proc 0x735170). Local types are the
// DataType* globals the ctor loads: [0xA3CEE0]=tEntity,
// [0xA3CEB4]=tVECTOR, [0xA3CEC0]=tNUMBER, [0xA3CEB8]=tINTEGER,
// [0xA3CEC4]=tTRUTH, [0xA3CE98]=tQUATERNION,
// [0xA3BD94]=GlobalScriptsArray[380] (the contact list),
// [0xA3B9F0]=GlobalScriptsArray[147] (the trailing struct local).
// Word sizes (tVECTOR=3, tQUATERNION=4, others/list/struct=1)
// make the 45 locals occupy 60 stack words, matching the native
// AdjustStackSize(0x3C) in Proc_735170 and the pop-tail decrement
// of 0x3C words; slot word offsets below are cumulative in
// registration order (slot11 = list380 at byte 0x2C, slot45 =
// quaternion at byte 0xB4, slot59 = struct147 at byte 0xEC).
//
// Ported below: Proc_735170 (field_60) in full, poll-chain
// helper 0x7352C0 in full, and State_735420 (method 0x1CC)
// faithfully through @0x7358B6 (the initial property-0xF5 poll,
// the GetSelfRealNode/GetRealNode/GetContactNode/
// GetContactNormal fetches into locals 0..6, the zeroing of
// locals 7..10, the Global[380] list clear and the
// GetContactRegion call, then the contact-list averaging loop
// @0x7355F8-0x7357E3 with weight clamp/scale @0x7357E9-0x7358B6,
// each followed by its native saved-callstack bail to the
// Decrease tail).
// TODO: State_735420 remainder @0x7358BB-0x738273 (the 0x734E10
// velocity-transform call and dot/normal*dot computation
// @0x7358BB-0x735C3D incl. property-0x62D block and setters
// 0x33/0x34/0x5F7/0x36/0x147, the flag subsystem
// @0x735C3D-0x7369F3, the middle phases to @0x738115 incl.
// helpers 0x734A90/0x734CE0/0x734BE0 and the 0x7352C0 call
// @0x737CDD, the Global[147] struct field stores
// @0x738115-0x73822B, the tail polls @0x73822B/@0x73826E and
// the shared DecreaseStateMessageCount tail @0x738273) is
// unported; the ported prefix falls through to
// DecreaseStateMessageCount after the averaging scale.
// Native code dereferences nodes unchecked; null guards here
// are port-side.
#include <cstddef>
#include <cstring>

class master_control_collision_ctrl : public Scriptbaked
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

	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	// Purpose: param word by byte offset (Common params+0x84
	// read in Helper_7352C0).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void MarkerOn(Node* node, const uint32_t marker)
	{
		if (node && IsRegisteredNode(node))
			node->_86B4B0(marker);
	}

	// Purpose: native 0x869E80 thunk poll (script-entity
	// property read into out; zeroed first) used throughout
	// Helper_7352C0 and the State_735420 remainder.
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}
	// Purpose: repo-convention list count by global index
	// (PerformOperation op5, args are pointers to words) for
	// the raw [list+8]/elemSize counts in the averaging loop
	// (Global[380]) and Helper_7352C0 (Global[372]).
	static int ListCountGlobal(const uint32_t listWord, const int globalIndex)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	// Purpose: three-word element copy from the Global[380]
	// contact list (PerformOperation op10 index-read, args are
	// pointers to words) for the averaging loop's element
	// fetch @0x735640-0x735679 (native copies 3 words).
	static void List380ElementWords(const uint32_t listWord, const int index, uint32_t out3[3])
	{
		out3[0] = out3[1] = out3[2] = 0;
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[380];
		if (!listType || !word)
			return;
		int idx = index;
		int* pp[3] = { (int*)out3, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
	}
	// Purpose: raw first word of a Global[372] list element
	// (native @0x73539D-0x7353A5 double deref through
	// [[list+4]+4]); null-guarded port-side (native unchecked).
	static uint32_t RawListFirstWord372(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		const uint32_t elem = *(const uint32_t*)(uintptr_t)base;
		return elem ? *(const uint32_t*)(uintptr_t)elem : 0;
	}

	// Purpose: Global[380] list ReturnNew into a script-local
	// slot (native ListType::ReturnNew @0x4C8A50 from
	// Proc_735170 state 0; repo ListType ReturnNew convention).
	static void List380ReturnNew(int& slot)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[380];
		if (listType)
			listType->ReturnNew((char*)&slot);
	}
	// Purpose: Global[380] list Delete of a script-local slot
	// (native @0x8718D0 from the Proc_735170 pop tail).
	static void List380Delete(int& slot)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[380];
		if (listType)
			listType->Delete((char*)&slot);
	}
	// Purpose: Global[380] list clear (PerformOperation op3,
	// args are pointers to words) for State_735420's clear of
	// the local11 contact list before GetContactRegion.
	static void List380Clear(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[380];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}

	// Purpose: Global[147] struct ReturnNew modelling for the
	// trailing local59 (native StructType::ReturnNew @0x87AE70;
	// the repo StructType has no ReturnNew override, so a zeroed
	// buffer of the type's word size is allocated and its
	// pointer stored in the slot, per master_control_load_ctrl's
	// BlockLoadNew precedent).
	static void Struct147New(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[147];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}
	// Purpose: Global[147] struct Delete modelling (native
	// StructType::Delete @0x87AE10; frees the Struct147New
	// buffer; the slot itself is overwritten by the caller).
	static void Struct147Delete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		delete[] buf;
	}

	// Native 0x735170 (field_60; thread handler for method
	// 0x1CC, AddLocal x45 = 60 stack words), 0x735170-0x7352BE
	// ret (tail jmp PopFromCallstack @0x48E470), int3 pad to
	// 0x7352C0; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state). edi = locals base throughout.
	// Purpose: the collision controller's park thread: state 0
	// adjusts the stack by 60 words (0x3C), ReturnNew's the
	// Global[380] contact list into local11 (byte 0x2C,
	// @0x4C8A50), seeds the local33 quaternion (byte 0xB4) with
	// (0,0,0,1) from @0x9B70D4..0x9B70E0 and ReturnNew's the
	// Global[147] struct into local59 (byte 0xEC, @0x87AE70),
	// then parks. States 1/2 gate pop(2) (-1 -> pop tail, 1 ->
	// plain ret, else park); other states pop. Pop tail deletes
	// both owned locals (List380Delete @0x8718D0, Struct147Delete
	// @0x87AE10), decrements the stack size by 60 words
	// (WORD [thread+0x34] += 0xFFC4) and PopFromCallstack. Park:
	// state=1, Sleeping set / SleepRealTime clear, deadline -1
	// (MarkSleepingNoFrameWait precedent).
	static void Proc_735170(ScriptThread* t)
	{
		Trace("[master_control_collision_ctrl] thread 0x735170\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			List380Delete(t->CurrentLocalSlot(11));
			Struct147Delete(t->CurrentLocalSlot(59));
			for (int i = 0; i < 60; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(0x3c);
			List380ReturnNew(t->CurrentLocalSlot(11));
			t->CurrentLocalSlot(45) = 0;
			t->CurrentLocalSlot(46) = 0;
			t->CurrentLocalSlot(47) = 0;
			t->CurrentLocalSlot(48) = 0x3f800000;
			Struct147New(t->CurrentLocalSlot(59));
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

	// Native 0x7352C0-0x73541D ret, int3 pad to 0x735420
	// (script-local helper called from State_735420 @0x737CDD
	// with (thread, buf) via the 0x48F360 trampoline shape;
	// buf[1] is the source node word, buf[0] receives the
	// result). Purpose: resolve the contact-chain node word:
	// poll property 0 on the source node (@0x869E80); nonzero
	// only when it equals 1, else result = source word. Then
	// poll property 0x372 (@0x86A6A0) on the source for node B
	// and poll property 2 on B (@0x869E80, re-polled per test):
	// 0 -> poll property 0xE on B (twice; second result wins,
	// first zero yields the source word); 1 -> result =
	// CommonScriptNode params+0x84 word; 3 or 4 -> poll
	// property 0x30 on B, journal 0x30 on B, count the
	// Global[372] list result ([word+8]/elemSize); count>0
	// re-polls 0x30 and journals again, result = raw first
	// list word (@0x73539D chain), else source word; 2 or any
	// other -> source word. Every exit writes buf[0].
	static void Helper_7352C0(uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const src = (Node*)(uintptr_t)buf[1];
		uint32_t out = 0;
		PollEntityProp_869E80(src, 0, out);
		if (out != 1)
		{
			buf[0] = buf[1];
			return;
		}
		uint32_t nodeBWord = 0;
		PollWord_86A6A0(src, 0x372, nodeBWord);
		Node* const nodeB = (Node*)(uintptr_t)nodeBWord;
		uint32_t prop2 = 0;
		PollEntityProp_869E80(nodeB, 2, prop2);
		if (prop2 == 0)
		{
			uint32_t propE = 0;
			PollEntityProp_869E80(nodeB, 0xe, propE);
			if (propE == 0)
			{
				buf[0] = buf[1];
				return;
			}
			PollEntityProp_869E80(nodeB, 0xe, propE);
			buf[0] = propE;
			return;
		}
		PollEntityProp_869E80(nodeB, 2, prop2);
		if (prop2 == 1)
		{
			buf[0] = ParamWord(CommonScriptNode, 0x84);
			return;
		}
		PollEntityProp_869E80(nodeB, 2, prop2);
		if (prop2 == 3 || prop2 == 4)
		{
			uint32_t prop30 = 0;
			PollEntityProp_869E80(nodeB, 0x30, prop30);
			MarkerOn(nodeB, 0x30);
			if (ListCountGlobal(prop30, 372) <= 0)
			{
				buf[0] = buf[1];
				return;
			}
			PollEntityProp_869E80(nodeB, 0x30, prop30);
			MarkerOn(nodeB, 0x30);
			buf[0] = RawListFirstWord372(prop30);
			return;
		}
		buf[0] = buf[1];
	}

	// Native 0x735420 (method id 0x1CC, thread Proc_735170),
	// 0x735420-0x738284 ret, int3 pad to the ctor at 0x738290.
	// Purpose (ported prefix @0x735420-0x7355F2): decode the
	// args buffer {_, contactWord (word1), node (word2)}: poll
	// property 0xF5 on the args node into local0, then fetch
	// GetSelfRealNode (@0x88CEA0) into local1, GetRealNode
	// (@0x88CF00) into local2, GetContactNode (@0x88CED0) into
	// local3 and GetContactNormal (@0x88CD50, xyz) into the
	// local4 vector (slots 4..6), each with the contact word in
	// buf[3] and a saved-callstack bail to Decrease between
	// fetches; zero locals 7..10, clear the Global[380] list in
	// local11 (PerformOperation op3) and call GetContactRegion
	// (@0x88FB40, buf {contactWord, listWord, 0}) on the args
	// node, bailing to Decrease on a saved callstack; then the
	// averaging loop @0x7355F8-0x7358B6 (see inline comment).
	// TODO: remainder @0x7358BB-0x738273 unported (see the file
	// header); the ported prefix Decreases after the scale.
	static void State_735420(ScriptThread* t, void* args)
	{
		Trace("[master_control_collision_ctrl] state 0x735420\n");
		const uint32_t* const argWords = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		const uint32_t contactWord = argWords ? argWords[1] : 0;
		Node* argsNode = nullptr;
		if (argWords && IsRegisteredNode((Node*)(uintptr_t)argWords[2]))
			argsNode = (Node*)(uintptr_t)argWords[2];

		auto bailToDecrease = [&]() -> bool {
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};

		uint32_t pollWord = 0;
		PollWord_86A6A0(argsNode, 0xf5, pollWord);
		if (t)
			t->CurrentLocalSlot(0) = (int)pollWord;

		if (argsNode)
		{
			int buf[4] = { ScriptThread::CurrentLocalOffset, 0, 0, (int)contactWord };
			argsNode->GetSelfRealNode(buf);
			if (t)
				t->CurrentLocalSlot(1) = buf[0];
			if (bailToDecrease())
				return;

			int buf2[4] = { ScriptThread::CurrentLocalOffset, 0, 0, (int)contactWord };
			argsNode->GetRealNode(buf2);
			if (t)
				t->CurrentLocalSlot(2) = buf2[0];
			if (bailToDecrease())
				return;

			int buf3[4] = { ScriptThread::CurrentLocalOffset, 0, 0, (int)contactWord };
			argsNode->GetContactNode(buf3);
			if (t)
				t->CurrentLocalSlot(3) = buf3[0];
			if (bailToDecrease())
				return;

			int buf4[4] = { 0, 0, 0, (int)contactWord };
			argsNode->GetContactNormal(buf4);
			if (t)
			{
				t->CurrentLocalSlot(4) = buf4[0];
				t->CurrentLocalSlot(5) = buf4[1];
				t->CurrentLocalSlot(6) = buf4[2];
			}
			if (bailToDecrease())
				return;

			if (t)
			{
				t->CurrentLocalSlot(7) = 0;
				t->CurrentLocalSlot(8) = 0;
				t->CurrentLocalSlot(9) = 0;
				t->CurrentLocalSlot(10) = 0;
			}
			List380Clear(t ? (uint32_t)t->CurrentLocalSlot(11) : 0);

			int buf5[3] = { (int)contactWord,
			                t ? t->CurrentLocalSlot(11) : 0, 0 };
			argsNode->GetContactRegion(buf5);
			if (bailToDecrease())
				return;
		}

		// Contact-list averaging loop @0x7355F8-0x7357E3: index
		// (local15, byte 0x3C) starts at 0; each iteration copies
		// the 3-word Global[380] list element at the index into
		// the local12 vector (byte 0x30), adds it into the
		// accumulator vector at locals7-9 (bytes 0x1C/0x20/0x24)
		// and adds 1.0f to the weight at local10 (byte 0x28);
		// count is recomputed per iteration ([list+8]/elemSize).
		// @0x7357E9-0x7358B6: weight clamped to at least 1.0f,
		// accumulator scaled by 1/weight (the contact average).
		if (t)
		{
			auto slotF = [&](const int wordIndex) -> float& {
				return *reinterpret_cast<float*>(&t->CurrentLocalSlot(wordIndex));
			};
			int& indexSlot = t->CurrentLocalSlot(15);
			indexSlot = 0;
			for (;;)
			{
				if (indexSlot >= ListCountGlobal((uint32_t)t->CurrentLocalSlot(11), 380))
					break;
				uint32_t elem[3] = {};
				List380ElementWords((uint32_t)t->CurrentLocalSlot(11), indexSlot, elem);
				for (int k = 0; k < 3; ++k)
				{
					t->CurrentLocalSlot(12 + k) = (int)elem[k];
					slotF(7 + k) += *reinterpret_cast<const float*>(&elem[k]);
				}
				slotF(10) += 1.0f;
				++indexSlot;
			}
			if (1.0f > slotF(10))
				slotF(10) = 1.0f;
			const float scale = 1.0f / slotF(10);
			for (int k = 0; k < 3; ++k)
				slotF(7 + k) *= scale;
		}

		// TODO: unported remainder @0x7358BB-0x738273 (0x734E10
		// velocity-transform call, dot/normal*dot and
		// property-0x62D block @0x7358BB-0x735C3D, flag
		// subsystem @0x735C3D-0x7369F3, middle phases incl.
		// helpers 0x734A90/0x734CE0/0x734BE0 and the 0x7352C0
		// call @0x737CDD, Global[147] struct stores
		// @0x738115-0x73822B, tails @0x73822B/@0x73826E);
		// Decrease tail @0x738273.
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_collision_ctrl", "Node", false, false);

		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0xd63, (char*)"15.000000", 0);
		inst->AddMember(0xd64, (char*)"20.000000", 0);
		inst->AddMember(0xd65, (char*)"0.130000", 0);
		inst->AddMember(0xd66, (char*)"388.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);

		inst->AddMethod(0x1cc, &Proc_735170, &State_735420);

		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tVECTOR);
		inst->AddLocal(&Proc_735170, tVECTOR);
		inst->AddLocal(&Proc_735170, tNUMBER);
		inst->AddLocal(&Proc_735170, (DataType*)GlobalScriptsArray[380]);
		inst->AddLocal(&Proc_735170, tVECTOR);
		inst->AddLocal(&Proc_735170, tINTEGER);
		inst->AddLocal(&Proc_735170, tNUMBER);
		inst->AddLocal(&Proc_735170, tVECTOR);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tINTEGER);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tINTEGER);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tINTEGER);
		inst->AddLocal(&Proc_735170, tNUMBER);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tVECTOR);
		inst->AddLocal(&Proc_735170, tINTEGER);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tVECTOR);
		inst->AddLocal(&Proc_735170, tQUATERNION);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tNUMBER);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tNUMBER);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tEntity);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, tTRUTH);
		inst->AddLocal(&Proc_735170, (DataType*)GlobalScriptsArray[147]);

		inst->CalculateSize();

		return inst;
	};
};

master_control_collision_ctrl::Create();
