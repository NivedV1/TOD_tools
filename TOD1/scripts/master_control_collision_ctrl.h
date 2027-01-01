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
// helper 0x7352C0 and velocity helper 0x734E10 in full, and
// State_735420 (method 0x1CC) faithfully through @0x735C3D
// (the initial property-0xF5 poll, the
// GetSelfRealNode/GetRealNode/GetContactNode/
// GetContactNormal fetches into locals 0..6, the zeroing of
// locals 7..10, the Global[380] list clear and the
// GetContactRegion call, the contact-list averaging loop
// @0x7355F8-0x7357E3 with weight clamp/scale
// @0x7357E9-0x7358B6, the 0x734E10 velocity transform, dot
// into slot16 and normal*dot into slots17-19, the
// property-0/0x62D block with setters 0x33/0x34/0x5F7/0x36
// and TriggerGlobalScript 0x147, and the property-0x372
// setters 0x64A-0x64E, each followed by its native
// saved-callstack bail to the Decrease tail).
// State_735420 is ported in full through the Decrease tail
// @0x738273 (flag subsystem, middle phases incl. helpers
// 0x734A90/0x734CE0/0x734BE0/0x734E10/0x7352C0 and the
// Global[147] struct stores @0x738115-0x73822B, tail polls
// @0x73822B/@0x73826E with *args = slot26 write-back).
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

	// Purpose: node-pointer param word by byte offset, or null
	// when the word is not a registered node.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	// Purpose: param word by byte offset (Common params+0x84
	// read in Helper_7352C0).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	// Purpose: native 0x869E60 thunk sender (node script _48A7E0
	// direct send, master_control idiom) for the -24 send
	// @0x73795A.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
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
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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
		DataType* const listType = (DataType*)GlobalScriptsArray[372];
		if (!listWord || !listType || listType->TypeId != DataType::TYPE_LIST)
			return 0;
		const uint32_t elem = static_cast<ListType*>(listType)->ReadElementWord(listWord, 0);
		return (elem >= 0x1000000 && (elem & 3) == 0) ? *(const uint32_t*)(uintptr_t)elem : 0;
	}

	// Purpose: Global[65] list(entity) element word at an
	// index (PerformOperation op10, args are pointers to
	// words) for the Cache params+0x3F0 picks @0x737449+.
	static uint32_t ListIndex65Word(const uint32_t listWord, const int index)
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
	// Purpose: Global[65] list(entity) index-of by pointer-to-
	// word args (op7; pp = {&out, &valueWord, &listWord} repo
	// ListType convention) for the 0x71B find in State_735420
	// branchC (@0x736111).
	static int ListFindIndex65(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		uint32_t val = valueWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return -1;
		int idx = -1;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}
	// Purpose: Global[65] list push_back by pointer-to-word
	// args (op9; element value inline in pp[0]) for the 0x71B
	// append in State_735420 branchC (@0x736173).
	static void ListPush65Word(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	// Purpose: HasPropertyId test (@0x86A130, args {out, idWord})
	// on a node for the Cache params+0xCC checks in
	// State_735420 (@0x735C74/@0x735D9F).
	static bool HasPropId(Node* node, const uint32_t idWord)
	{
		if (!node || !IsRegisteredNode(node))
			return false;
		int ga[2] = { 0, (int)idWord };
		node->HasProperty(ga);
		return ga[0] != 0;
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
	// StructType implements that override itself, but this helper
	// keeps the raw handle form, allocating a zeroed buffer of the
	// type's word size and storing its pointer in the slot, per
	// master_control_load_ctrl's BlockLoadNew precedent).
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

	// Native 0x734E10-0x73516E ret, int3 pad to 0x735170
	// (script-local helper called from State_735420 @0x7358F6
	// with (ecx=argsNode unused, thread, buf); buf layout:
	// buf[0..2] avg in/result out, buf[3..5] avg copy,
	// buf[6] RigidBody* word, buf[7] world-pos node word).
	// Purpose: point velocity at the contact average: read
	// linear velocity (@0x4CEEF0) and angular velocity
	// (@0x932530) of the RigidBody in buf[6] and the world
	// position (@0x88CA80) of the node in buf[7], then
	// result = linVel + angVel x (avg - worldPos)
	// (cross components verified slot-by-slot @0x734F85-
	// 0x7350F9: crossX = ang.y*diff.z - ang.z*diff.y,
	// crossY = ang.z*diff.x - ang.x*diff.z,
	// crossZ = ang.x*diff.y - ang.y*diff.x, diff = avg - wp;
	// adds of linVel at @0x7350A5/@0x7350D5/@0x7350EF).
	// Stored back to buf[0..2] only when the thread has no
	// saved callstack ([thread+0x3C] test @0x735139).
	// Purpose: matrix-to-quaternion conversion (@0x46BB10,
	// trace/diagonal branch selection; bird_aictrl
	// Helper_46BB10 copy): standard trace-based conversion
	// of a 4x4 row-major matrix into quaternion (x,y,z,w).
	static void Helper_46BB10(const float* m, float* out4)
	{
		const float trace = m[0] + m[5] + m[10];
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f) * 2.0f;
			out4[3] = 0.25f * s;
			out4[0] = (m[9] - m[6]) / s;
			out4[1] = (m[2] - m[8]) / s;
			out4[2] = (m[7] - m[1]) / s;
		}
		else if (m[0] > m[5] && m[0] > m[10])
		{
			const float s = sqrtf(1.0f + m[0] - m[5] - m[10]) * 2.0f;
			out4[3] = (m[9] - m[6]) / s;
			out4[0] = 0.25f * s;
			out4[1] = (m[1] + m[4]) / s;
			out4[2] = (m[2] + m[8]) / s;
		}
		else if (m[5] > m[10])
		{
			const float s = sqrtf(1.0f + m[5] - m[0] - m[10]) * 2.0f;
			out4[3] = (m[2] - m[8]) / s;
			out4[0] = (m[1] + m[4]) / s;
			out4[1] = 0.25f * s;
			out4[2] = (m[6] + m[9]) / s;
		}
		else
		{
			const float s = sqrtf(1.0f + m[10] - m[0] - m[5]) * 2.0f;
			out4[3] = (m[7] - m[1]) / s;
			out4[0] = (m[2] + m[8]) / s;
			out4[1] = (m[6] + m[9]) / s;
			out4[2] = 0.25f * s;
		}
	}

	// Purpose: RigidBody velocity getters (@0x4CEEF0/
	// @0x932530) via asm shims (RigidBody.h is not visible
	// inside LoadScripts(); mangled names verified against
	// RigidBody.cpp.o). The receiver is the RigidBody* word
	// in the caller buf, cast to this class.
	const Vector4f GetLinearVelocity_4CEEF0() const
		asm("_ZNK9RigidBody17GetLinearVelocityEv");
	void GetAngularVelocity_932530(Vector4f& speed) const
		asm("_ZNK9RigidBody18GetAngularVelocityER7Vector4IfE");

	static void Helper_734E10(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		float* const avg = reinterpret_cast<float*>(buf);
		const float ax = avg[3];
		const float ay = avg[4];
		const float az = avg[5];
		Vector4f linVel(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f angVel(0.0f, 0.0f, 0.0f, 0.0f);
		if (buf[6] != 0)
		{
			master_control_collision_ctrl* const rigid =
				(master_control_collision_ctrl*)(void*)(uintptr_t)buf[6];
			linVel = rigid->GetLinearVelocity_4CEEF0();
			rigid->GetAngularVelocity_932530(angVel);
		}
		Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const wpNode = IsRegisteredNode((Node*)(uintptr_t)buf[7])
			? (Node*)(uintptr_t)buf[7] : nullptr)
			wpNode->GetWorldPos(worldPos);
		const float dx = ax - worldPos.x;
		const float dy = ay - worldPos.y;
		const float dz = az - worldPos.z;
		const float crossX = angVel.y * dz - angVel.z * dy;
		const float crossY = angVel.z * dx - angVel.x * dz;
		const float crossZ = angVel.x * dy - angVel.y * dx;
		if (t && t->HasSavedCallStack())
			return;
		avg[0] = linVel.x + crossX;
		avg[1] = linVel.y + crossY;
		avg[2] = linVel.z + crossZ;
	}

	// Native 0x734A90-0x734BD9 ret, int3 pad to 0x734BE0
	// (script-local helper called from State_735420 @0x737C4F
	// with (thread, buf); buf[0]=rigidWord, buf[1]=argsNode,
	// buf[4]=slot3 word; buf[2] is the Global[65] list word).
	// Purpose: contact-chain trigger cascade: poll property
	// 0x5E on buf[0] (@0x869E80), journal 0x5E on it, push the
	// poll result into the Global[65] list at buf[2]
	// (PerformOperation op9), TriggerScript(0x3A,0x3A,{buf[2]})
	// on buf[1]; bail when the thread gains a saved callstack;
	// TriggerScript(0x3A,0x3A,{buf[1] at args[2]}) on buf[1];
	// bail; polls 0/1/0 on buf[1] (third must be 1), poll1
	// again vs 0xC, poll0x63E on poll-0xF5(buf[1]) nonzero,
	// then TriggerScript(0x3A,0x3A,{poll0x63E result}) on
	// buf[2]. Returns nothing.
	static void Helper_734A90(ScriptThread* t, const uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node0 = IsRegisteredNode((Node*)(uintptr_t)buf[0])
			? (Node*)(uintptr_t)buf[0] : nullptr;
		Node* const node1 = IsRegisteredNode((Node*)(uintptr_t)buf[1])
			? (Node*)(uintptr_t)buf[1] : nullptr;
		Node* const node2 = IsRegisteredNode((Node*)(uintptr_t)buf[2])
			? (Node*)(uintptr_t)buf[2] : nullptr;
		uint32_t poll5e = 0;
		PollEntityProp_869E80(node0, 0x5e, poll5e);
		MarkerOn(node0, 0x5e);
		ListPush65Word(buf[2], poll5e);
		{
			uint32_t args1[1] = { buf[2] };
			if (node1)
				node1->TriggerScript(0x3a, 0x3a, (const uint8_t*)args1);
		}
		if (t && t->HasSavedCallStack())
			return;
		{
			uint32_t args2[3] = { 0, 0, buf[1] };
			if (node1)
				node1->TriggerScript(0x3a, 0x3a, (const uint8_t*)args2);
		}
		if (t && t->HasSavedCallStack())
			return;
		uint32_t v = 0;
		PollEntityProp_869E80(node1, 0, v);
		PollEntityProp_869E80(node1, 1, v);
		PollEntityProp_869E80(node1, 0, v);
		if (v != 1)
			return;
		uint32_t p1 = 0;
		PollEntityProp_869E80(node1, 1, p1);
		uint32_t pf5 = 0;
		PollWord_86A6A0(node1, 0xf5, pf5);
		uint32_t p63e = 0;
		PollWord_86A6A0((Node*)(uintptr_t)pf5, 0x63e, p63e);
		if (p1 != 0xc || p63e == 0)
			return;
		uint32_t pf5b = 0;
		PollWord_86A6A0(node1, 0xf5, pf5b);
		uint32_t p63eb = 0;
		PollWord_86A6A0((Node*)(uintptr_t)pf5b, 0x63e, p63eb);
		uint32_t args3[1] = { p63eb };
		if (node2)
			node2->TriggerScript(0x3a, 0x3a, (const uint8_t*)args3);
	}

	// Native 0x734BE0-0x734CDE ret, int3 pad to 0x734CE0
	// (script-local helper called from State_735420 @0x737D2A
	// with (thread, buf); buf[0]=result out, buf[1]=argsNode,
	// buf[2]=rigidWord, buf[3]=slot1 word, buf[4]=slot54 word).
	// Purpose: resolve the node's word: poll0 on buf[1] must
	// be 1 (else result=buf[1]); poll0x57 on buf[2] vs buf[3]
	// or poll0x4B on buf[2] vs buf[3] match (else fallback):
	// match -> poll0x4B on buf[2] into result, poll0xF5 on
	// buf[4], TriggerGlobalScript(0x42E,nullptr) on it, bail
	// on saved callstack leaving result as the poll0x4B word.
	// Fallback: GetName (@0x48C3E0) on buf[3] tSTRING-equals
	// "SpecialPivot_01" (@0x9BED58, op1); equal-out==0 or
	// poll1(buf[1])!=2 -> result = poll0xC8(buf[2]) only in
	// the ==2 case, else buf[1]. Every non-bail exit writes
	// buf[0] (@0x734CD7).
	static void Helper_734BE0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node1 = IsRegisteredNode((Node*)(uintptr_t)buf[1])
			? (Node*)(uintptr_t)buf[1] : nullptr;
		Node* const node2 = IsRegisteredNode((Node*)(uintptr_t)buf[2])
			? (Node*)(uintptr_t)buf[2] : nullptr;
		Node* const node3 = (Node*)(uintptr_t)buf[3];
		uint32_t result = buf[1];
		uint32_t v = 0;
		PollEntityProp_869E80(node1, 0, v);
		if (v == 1)
		{
			uint32_t p57 = 0;
			PollEntityProp_869E80(node2, 0x57, p57);
			bool match = (buf[3] == p57);
			if (!match)
			{
				uint32_t p4b = 0;
				PollEntityProp_869E80(node2, 0x4b, p4b);
				match = (buf[3] == p4b);
				if (!match)
				{
					const char* name = (node3 && IsRegisteredNode(node3))
						? node3->GetName() : nullptr;
					const int nameEq = (name && std::strcmp(name, "SpecialPivot_01") == 0) ? 1 : 0;
					uint32_t p1v = 0;
					PollEntityProp_869E80(node1, 1, p1v);
					if (nameEq != 0 && p1v == 2)
					{
						uint32_t pc8 = 0;
						PollEntityProp_869E80(node2, 0xc8, pc8);
						result = pc8;
					}
					buf[0] = result;
					return;
				}
			}
			uint32_t p4b2 = 0;
			PollEntityProp_869E80(node2, 0x4b, p4b2);
			result = p4b2;
			uint32_t pf5 = 0;
			PollWord_86A6A0((Node*)(uintptr_t)buf[4], 0xf5, pf5);
			if (Node* const pf5node = (Node*)(uintptr_t)pf5)
				if (IsRegisteredNode(pf5node))
					pf5node->TriggerGlobalScript(0x42e, nullptr);
			if (t && t->HasSavedCallStack())
				return;
		}
		buf[0] = result;
	}

	// Native 0x734CE0-0x734DFC ret, int3 pad to 0x734E00-ish
	// (script-local helper called from State_735420 @0x737C8E
	// with (thread, buf); buf[0]=result float out, buf[1]=
	// argsNode, buf[2]=dot float, buf[3]=slot3 word).
	// Purpose: scaled contact factor: poll0 on buf[1] must
	// be 1 (else result=0.0f); poll0x372 on buf[1] then
	// poll0x685 on it, poll0xF5 on buf[1], poll0xC3 on the
	// poll-0x372 node; HasPropertyId(Cache params+0xCC) on
	// buf[3] gates a poll0(buf[3]) re-read (value unused past
	// the fabs load); result = fabs(buf[2]) * poll0x685 /
	// poll0xC3 (x87 @0x734D8B-0x734DE6, second poll round).
	static void Helper_734CE0(uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node1 = IsRegisteredNode((Node*)(uintptr_t)buf[1])
			? (Node*)(uintptr_t)buf[1] : nullptr;
		Node* const node3 = IsRegisteredNode((Node*)(uintptr_t)buf[3])
			? (Node*)(uintptr_t)buf[3] : nullptr;
		float* const outF = reinterpret_cast<float*>(buf);
		uint32_t v = 0;
		PollEntityProp_869E80(node1, 0, v);
		if (v != 1)
		{
			outF[0] = 0.0f;
			return;
		}
		uint32_t p372 = 0;
		PollWord_86A6A0(node1, 0x372, p372);
		uint32_t p685 = 0;
		PollWord_86A6A0((Node*)(uintptr_t)p372, 0x685, p685);
		uint32_t pf5 = 0;
		PollWord_86A6A0(node1, 0xf5, pf5);
		uint32_t pc3 = 0;
		PollEntityProp_869E80((Node*)(uintptr_t)pf5, 0xc3, pc3);
		(void)pc3;
		if (HasPropId(node3, ParamWord(CacheScriptNode, 0xcc)))
		{
			uint32_t p0 = 0;
			PollEntityProp_869E80(node3, 0, p0);
		}
		const float fabsBuf2 = *reinterpret_cast<const float*>(&buf[2]);
		uint32_t p372b = 0;
		PollWord_86A6A0(node1, 0x372, p372b);
		uint32_t p685b = 0;
		PollWord_86A6A0((Node*)(uintptr_t)p372b, 0x685, p685b);
		uint32_t pf5b = 0;
		PollWord_86A6A0(node1, 0xf5, pf5b);
		uint32_t pc3b = 0;
		PollEntityProp_869E80((Node*)(uintptr_t)pf5b, 0xc3, pc3b);
		const float num = fabsBuf2 < 0.0f ? -fabsBuf2 : fabsBuf2;
		const float den = *reinterpret_cast<const float*>(&pc3b);
		const float mul = *reinterpret_cast<const float*>(&p685b);
		(void)p685;
		outF[0] = (num * mul) / den;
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
	// Remainder @0x735C3D-0x738273 ported below in segments
	// (flags, velocity transform, helpers, struct, tail).
	static void State_735420(ScriptThread* t, void* args)
	{
		Trace("[master_control_collision_ctrl] state 0x735420\n");
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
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

		// Velocity transform + dot @0x7358BB-0x7359F5: build
		// buf8 = {avg, avg, argsWord3 (RigidBody*), argsNodeWord}
		// (argsNode word stored at buf[7] during the push window
		// @0x7358EC), restore CurrentScriptNode to the entry
		// node, call Helper_734E10; slot16 (byte 0x40) =
		// dot(normal, result) (terms @0x7359B2/@0x7359BC/
		// @0x7359D0 over result components loaded from buf[0..2]
		// at @0x7358FB); bail to Decrease on saved callstack.
		// Slots17-19 (bytes 0x44/0x48/0x4C) = normal * dot
		// (@0x7359FB-0x735A6B).
		if (t)
		{
			auto slotF2 = [&](const int wordIndex) -> float& {
				return *reinterpret_cast<float*>(&t->CurrentLocalSlot(wordIndex));
			};
			uint32_t velBuf[8] = {
				(uint32_t)t->CurrentLocalSlot(7), (uint32_t)t->CurrentLocalSlot(8),
				(uint32_t)t->CurrentLocalSlot(9), (uint32_t)t->CurrentLocalSlot(7),
				(uint32_t)t->CurrentLocalSlot(8), (uint32_t)t->CurrentLocalSlot(9),
				argWords ? argWords[3] : 0, argWords ? argWords[2] : 0
			};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_734E10(t, velBuf);
			const float rx = *reinterpret_cast<float*>(&velBuf[0]);
			const float ry = *reinterpret_cast<float*>(&velBuf[1]);
			const float rz = *reinterpret_cast<float*>(&velBuf[2]);
			const float dot = slotF2(4) * rx + slotF2(5) * ry + slotF2(6) * rz;
			slotF2(16) = dot;
			if (bailToDecrease())
				return;
			slotF2(17) = slotF2(4) * dot;
			slotF2(18) = slotF2(5) * dot;
			slotF2(19) = slotF2(6) * dot;

			// Property-0 + 0x62D block @0x735A70-0x735B5B and
			// setters @0x735B5B-0x735C3D: when property 0 on the
			// args node polls 1, poll 0x62D into slot20; nonzero
			// slot20 gets AddProp 0x33 {slot3 word}, AddProp 0x34
			// (normal*dot vec), setter 0x5F7 (avg vec), AddProp
			// 0x36 (normal vec) and TriggerGlobalScript 0x147.
			// Then property 0x372 into slot21 with setters
			// 0x64A {0.0f}, 0x64B/0x64C {slot3 word}, 0x64D {0},
			// 0x650 {1} and 0x64E (zero vector).
			uint32_t prop0 = 0;
			PollEntityProp_869E80(argsNode, 0, prop0);
			if (prop0 == 1)
			{
				uint32_t prop62d = 0;
				PollWord_86A6A0(argsNode, 0x62d, prop62d);
				t->CurrentLocalSlot(20) = (int)prop62d;
				if (prop62d != 0 && IsRegisteredNode((Node*)(uintptr_t)prop62d))
				{
					Node* const target = (Node*)(uintptr_t)prop62d;
					uint32_t buf33[2] = { 0, (uint32_t)t->CurrentLocalSlot(3) };
					target->AddScriptProperty(0x33, buf33);
					uint32_t buf34[3] = { (uint32_t)t->CurrentLocalSlot(17),
					                      (uint32_t)t->CurrentLocalSlot(18),
					                      (uint32_t)t->CurrentLocalSlot(19) };
					target->AddScriptProperty(0x34, buf34);
					uint32_t buf5f7[3] = { (uint32_t)t->CurrentLocalSlot(7),
					                       (uint32_t)t->CurrentLocalSlot(8),
					                       (uint32_t)t->CurrentLocalSlot(9) };
					target->CallPropertySetter(0x5f7, buf5f7);
					uint32_t buf36[3] = { (uint32_t)t->CurrentLocalSlot(4),
					                      (uint32_t)t->CurrentLocalSlot(5),
					                      (uint32_t)t->CurrentLocalSlot(6) };
					target->AddScriptProperty(0x36, buf36);
					target->TriggerGlobalScript(0x147, nullptr);
					if (bailToDecrease())
						return;
				}
				uint32_t prop372 = 0;
				PollWord_86A6A0(argsNode, 0x372, prop372);
				t->CurrentLocalSlot(21) = (int)prop372;
				if (IsRegisteredNode((Node*)(uintptr_t)prop372))
				{
					Node* const target372 = (Node*)(uintptr_t)prop372;
					uint32_t zeroBuf[1] = { 0 };
					target372->CallPropertySetter(0x64a, zeroBuf);
					uint32_t bufSlot3[2] = { 0, (uint32_t)t->CurrentLocalSlot(3) };
					target372->CallPropertySetter(0x64b, bufSlot3);
					target372->CallPropertySetter(0x64c, bufSlot3);
					uint32_t bufZero2[2] = { 0, 0 };
					target372->CallPropertySetter(0x64d, bufZero2);
					uint32_t bufOne[2] = { 0, 1 };
					target372->CallPropertySetter(0x650, bufOne);
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					uint32_t bufZeroVec[3] = {
						*reinterpret_cast<const uint32_t*>(&zeroVec.x),
						*reinterpret_cast<const uint32_t*>(&zeroVec.y),
						*reinterpret_cast<const uint32_t*>(&zeroVec.z) };
					target372->CallPropertySetter(0x64e, bufZeroVec);
				}
			}
		}

		// Flag subsystem @0x735C3D-0x7369F3: slots22-25 zeroed;
		// HasPropertyId(Cache params+0xCC) on the contact node
		// (slot3) gates poll-0 tests setting slots22/23 (vs
		// Common84 word), 24 (==0x10) and 25 (==6). At
		// @0x735D00: slots26/27/30=0, slots28/29=1, slots17-19 =
		// zero vector, slot31 from argsNode property0==1 &&
		// property1==0xC, slot32=0. Second HasPropertyId gates
		// the decision tree: poll0==0 -> branchC below;
		// ==1 -> slot26=2; ==0x10 -> slots30/27/26=1; ==6 ->
		// deep prop1 table ({0x4C,0xB,0xC,0xE,0xF,0x10,0x3F,0x40,
		// 0x41,0x5F,0x35,0x30,0x42,0x43,0x44} -> slots27/26=1;
		// {3,1,0x1E,0x1F,0x20,0x21,0x1A,0x5D} -> slot26=0; else
		// slot26=3); other -> slot40=0. All exit paths jump to
		// the @0x7369F3 convergence (ebx proven 1 there).
		if (t)
		{
			auto slotW = [&](const int byteOff) -> int& {
				return t->CurrentLocalSlot(byteOff / 4);
			};
			auto slotF3 = [&](const int byteOff) -> float& {
				return *reinterpret_cast<float*>(&t->CurrentLocalSlot(byteOff / 4));
			};
			auto node3 = [&]() -> Node* {
				return IsRegisteredNode((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(3))
					? (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(3) : nullptr;
			};
			auto poll0_3 = [&]() -> uint32_t {
				uint32_t v = 0;
				PollEntityProp_869E80(node3(), 0, v);
				return v;
			};
			auto poll1_3 = [&]() -> uint32_t {
				uint32_t v = 0;
				PollEntityProp_869E80(node3(), 1, v);
				return v;
			};
			int ebxVar = 1;

			slotW(0x58) = 0;
			slotW(0x5c) = 0;
			slotW(0x60) = 0;
			slotW(0x64) = 0;
			if (HasPropId(node3(), ParamWord(CacheScriptNode, 0xcc)))
			{
				if (poll0_3() == 0)
				{
					const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
					if ((uint32_t)t->CurrentLocalSlot(3) == common84)
						slotW(0x58) = 1;
					else
						slotW(0x5c) = 1;
				}
				if (poll0_3() == 0x10)
					slotW(0x60) = 1;
				if (poll0_3() == 6)
					slotW(0x64) = 1;
			}
			slotW(0x68) = 0;
			slotW(0x6c) = 0;
			slotW(0x78) = 0;
			slotW(0x70) = ebxVar;
			slotW(0x74) = ebxVar;
			{
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				slotF3(0x44) = zeroVec.x;
				slotF3(0x48) = zeroVec.y;
				slotF3(0x4c) = zeroVec.z;
			}
			{
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 0, pa);
				uint32_t pb = 0;
				PollEntityProp_869E80(argsNode, 1, pb);
				slotW(0x7c) = (pa == 1 && pb == 0xc) ? 1 : 0;
			}
			slotW(0x80) = 0;
			if (!HasPropId(node3(), ParamWord(CacheScriptNode, 0xcc)))
				goto conv7369F3;
			if (poll0_3() == 0)
			{
				// BranchC @0x736083 (see below).
				slotW(0x78) = ebxVar;
				slotW(0x74) = 0;
				if (poll1_3() == 8)
					goto mid736E15;
				{
					uint32_t pa = 0;
					PollEntityProp_869E80(argsNode, 0, pa);
					if (pa != 1)
						goto conv7369F3;
				}
				slotW(0x60) = 0;
				{
					Node* const rigidNode = IsRegisteredNode((Node*)(uintptr_t)(argWords ? argWords[3] : 0))
						? (Node*)(uintptr_t)(argWords ? argWords[3] : 0) : nullptr;
					uint32_t poll71b = 0;
					PollWord_86A6A0(rigidNode, 0x71b, poll71b);
					if (rigidNode)
						rigidNode->_86BB80(0x71b, &poll71b);
					if (ListFindIndex65((uint32_t)t->CurrentLocalSlot(3), poll71b) >= 0)
					{
						slotW(0x60) = ebxVar;
					}
					else
					{
						uint32_t poll71b2 = 0;
						PollWord_86A6A0(rigidNode, 0x71b, poll71b2);
						if (rigidNode)
							rigidNode->_86BB80(0x71b, &poll71b2);
						ListPush65Word((uint32_t)t->CurrentLocalSlot(3), poll71b2);
					}
				}
				{
					uint32_t pf5 = 0;
					PollWord_86A6A0(node3(), 0xf5, pf5);
					uint32_t p696 = 0;
					PollWord_86A6A0((Node*)(uintptr_t)pf5, 0x696, p696);
					slotW(0x84) = (int)p696;
				}
				{
					float clamped = slotF3(0x40);
					if (clamped < -50.0f)
						clamped = -50.0f;
					else if (clamped > 50.0f)
						clamped = 50.0f;
					slotF3(0x88) = clamped;
					slotF3(0x44) = slotF3(0x10) * clamped * 1.3f;
					slotF3(0x48) = slotF3(0x14) * clamped * 1.3f;
					slotF3(0x4c) = slotF3(0x18) * clamped * 1.3f;
				}
				{
					uint32_t p714 = 0;
					PollWord_86A6A0((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0), 0x714, p714);
					const float s = *reinterpret_cast<const float*>(&p714);
					const float vx = slotF3(0x44);
					const float vy = slotF3(0x48);
					const float vz = slotF3(0x4c);
					if (vy >= 8.0f)
					{
						slotF3(0x44) = vx * s * 0.16f;
						slotF3(0x48) = vy * s * 0.16f;
						slotF3(0x4c) = vz * s * 0.16f;
					}
					else
					{
						Vector4f upVec(vx, vy, vz, 0.0f);
						if (tBuiltin)
							tBuiltin->GetUpVector(upVec);
						const float f = s * 0.4f;
						slotF3(0x44) = f * (vx * 0.4f + upVec.x * 2.0f);
						slotF3(0x48) = f * (vy * 0.4f + upVec.y * 2.0f);
						slotF3(0x4c) = f * (vz * 0.4f + upVec.z * 2.0f);
					}
					if (slotF3(0x48) < 0.0f)
						slotF3(0x48) = -slotF3(0x48);
					if (slotF3(0x48) < 2.5f)
						slotF3(0x48) = 2.5f;
				}
				{
					uint32_t p698 = 0;
					PollWord_86A6A0(node3(), 0x698, p698);
					uint32_t p69d = 0;
					PollWord_86A6A0((Node*)(uintptr_t)p698, 0x69d, p69d);
					slotW(0x8) = (int)p69d;
				}
				{
					const int mode33 = slotW(0x84);
					bool doConvergeStores = true;
					int ebxCmp = ebxVar;
					if (mode33 == 0xb || mode33 == 0x12 || mode33 == 0x13 || mode33 == 0x29)
					{
						uint32_t p698 = 0;
						PollWord_86A6A0(node3(), 0x698, p698);
						uint32_t p29 = 0;
						PollEntityProp_869E80((Node*)(uintptr_t)p698, 0x29, p29);
						slotW(0x8c) = (int)p29;
						slotW(0x90) = argWords ? (int)argWords[3] : 0;
						Node* const rigidNode = IsRegisteredNode((Node*)(uintptr_t)(uint32_t)slotW(0x90))
							? (Node*)(uintptr_t)(uint32_t)slotW(0x90) : nullptr;
						auto pollRigid = [&](const uint32_t propId) -> uint32_t {
							uint32_t v = 0;
							PollEntityProp_869E80(rigidNode, propId, v);
							return v;
						};
						ebxCmp = 0;
						if (p29 == pollRigid(0x54) || p29 == pollRigid(0x55)
							|| p29 == pollRigid(0x56) || p29 == pollRigid(0x57))
						{
							// Paths A-D (@0x73690D/@0x736956/
							// @0x736991/@0x7369B6): ebx=0, converge stores.
						}
						else
						{
							// Path D (@0x7369A0): compare against the
							// raw node-object word at rigidNode+0x40.
							const uint32_t rigid40 = rigidNode
								? *(const uint32_t*)((const char*)rigidNode + 0x40) : 0;
							if (p29 != rigid40)
								slotW(0x70) = 0;
						}
					}
					else
					{
						ebxCmp = 0;
					}
					if (doConvergeStores)
					{
						slotW(0x6c) = 1;
						slotW(0x68) = 1;
						if (slotW(0x60) != ebxCmp)
						{
							slotW(0x6c) = 1;
							slotW(0x70) = 0;
							slotW(0x68) = 1;
						}
					}
				}
				goto conv7369F3;
			}
			if (poll0_3() == 1)
			{
				slotW(0x68) = 2;
				slotW(0x74) = ebxVar;
				goto conv7369F3;
			}
			if (poll0_3() == 0x10)
			{
				slotW(0x78) = ebxVar;
				slotW(0x6c) = ebxVar;
				slotW(0x68) = ebxVar;
				goto conv7369F3;
			}
			if (poll0_3() != 6)
			{
				slotW(0xa0) = 0;
				goto conv7369F3;
			}
			slotW(0x74) = ebxVar;
			{
				static const uint32_t deepHi[] = {
					0x4c, 0xb, 0xc, 0xe, 0xf, 0x10, 0x3f, 0x40, 0x41, 0x5f,
					0x35, 0x30, 0x42, 0x43, 0x44
				};
				bool hitHi = false;
				for (uint32_t v : deepHi)
				{
					if (poll1_3() == v)
					{
						hitHi = true;
						break;
					}
				}
				if (hitHi)
				{
					slotW(0x6c) = ebxVar;
					slotW(0x68) = ebxVar;
					goto conv7369F3;
				}
				static const uint32_t deepLo[] = { 3, 1, 0x1e, 0x1f, 0x20, 0x21, 0x1a, 0x5d };
				bool hitLo = false;
				for (uint32_t v : deepLo)
				{
					if (poll1_3() == v)
					{
						hitLo = true;
						break;
					}
				}
				slotW(0x68) = hitLo ? 0 : 3;
				goto conv7369F3;
			}
		conv7369F3:
			ebxVar = 1;
			goto s3a7369F3;
		mid736E15:
			{
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 1, pa);
				if (pa == 1)
				{
					Vector4f wp1(0.0f, 0.0f, 0.0f, 0.0f);
					if (argsNode)
						argsNode->GetWorldPos(wp1);
					Vector4f wp2(0.0f, 0.0f, 0.0f, 0.0f);
					if (Node* const n3 = node3())
						n3->GetWorldPos(wp2);
					slotF3(0x94) = wp1.x - wp2.x;
					slotF3(0x98) = wp1.y - wp2.y;
					slotF3(0x9c) = wp1.z - wp2.z;
					uint32_t pf5 = 0;
					PollWord_86A6A0(argsNode, 0xf5, pf5);
					Vector4f linVel(0.0f, 0.0f, 0.0f, 0.0f);
					if (pf5 != 0)
					{
						master_control_collision_ctrl* const rigid =
							(master_control_collision_ctrl*)(void*)(uintptr_t)pf5;
						linVel = rigid->GetLinearVelocity_4CEEF0();
					}
					const float dotDiff = slotF3(0x94) * linVel.x
						+ slotF3(0x98) * linVel.y + slotF3(0x9c) * linVel.z;
					if (!(dotDiff < 0.0f))
					{
						slotW(0x68) = ebxVar;
						slotW(0x6c) = ebxVar;
					}
				}
			}
		s3a7369F3:
			{
				Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				const float nx = slotF3(0x10);
				const float ny = slotF3(0x14);
				const float nz = slotF3(0x18);
				float cx = nz * upVec.y - ny * upVec.z;
				float cy = upVec.z * nx - upVec.x * nz;
				float cz = upVec.x * ny - nx * upVec.y;
				const float lenSq0 = cx * cx + cy * cy + cz * cz;
				const float len0 = sqrtf(lenSq0);
				auto normalizeCross = [&]() {
					const float sq = cx * cx + cy * cy + cz * cz;
					if (sq == 0.0f || !(sq == sq))
						return;
					const float inv = 1.0f / sqrtf(sq);
					cx *= inv;
					cy *= inv;
					cz *= inv;
				};
				float quat[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
				if (len0 > 0.01f)
				{
					normalizeCross();
					slotF3(0xa8) = cx;
					slotF3(0xac) = cy;
					slotF3(0xb0) = cz;
					const float mtx[16] = {
						cx, cy, cz, 0.0f,
						upVec.x, upVec.y, upVec.z, upVec.a,
						nx, ny, nz, 0.0f,
						0.0f, 0.0f, 0.0f, 1.0f
					};
					Helper_46BB10(mtx, quat);
				}
				else
				{
					cx = nx;
					cy = ny;
					cz = nz;
					normalizeCross();
					slotF3(0xa8) = cx;
					slotF3(0xac) = cy;
					slotF3(0xb0) = cz;
					Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
					Vector4f rightVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
					{
						tBuiltin->GetInVector(inVec);
						tBuiltin->GetRightVector(rightVec);
					}
					const float mtx[16] = {
						rightVec.x, rightVec.y, rightVec.z, rightVec.a,
						inVec.x, inVec.y, inVec.z, inVec.a,
						cx, cy, cz, 0.0f,
						0.0f, 0.0f, 0.0f, 1.0f
					};
					Helper_46BB10(mtx, quat);
				}
				slotF3(0xb4) = quat[0];
				slotF3(0xb8) = quat[1];
				slotF3(0xbc) = quat[2];
				slotF3(0xc0) = quat[3];
				ebxVar = 1;
			}
		afterFlags7369F3:
			// @0x737416-0x7375CF: when slot30 (byte 0x78) is set,
			// slot40 (byte 0xA0) = 0 and skip to @0x7375CF.
			// Else journal 0xDC on Cache and pick slot41
			// (byte 0xA4) from the Cache params+0x3F0
			// Global[65] list by dot (slot16): dot<=4.0 ->
			// element 0x368; 4.0<dot<12.0 -> journal 0xDC,
			// element 0x36C; dot>=12.0 -> journal 0xDC,
			// element 0x370 (raw list reads @0x737449-0x73750A,
			// modelled via ListIndex65). Then when property 0
			// on the args node polls 1 and dot > 0.5f
			// (@0x9B37C8): GetWorldOrient (@0x88CAE0) on the
			// locals-indexed node (native index from a caller
			// stack slot @0x7375A4, modelled as slot3) and
			// TriggerGlobalScript(0xD7, {slots17-19, quat})
			// on it; bail to Decrease on saved callstack.
			if (slotW(0x78) != 0)
			{
				slotW(0xa0) = 0;
			}
			else
			{
				MarkerOn(CacheScriptNode, 0xdc);
				const uint32_t cacheList = ParamWord(CacheScriptNode, 0x3f0);
				slotW(0xa4) = (int)ListIndex65Word(cacheList, 0x368);
				const float dotNow = slotF3(0x40);
				if (dotNow > 4.0f && dotNow < 12.0f)
				{
					MarkerOn(CacheScriptNode, 0xdc);
					slotW(0xa4) = (int)ListIndex65Word(cacheList, 0x36c);
				}
				if (!(dotNow < 12.0f))
				{
					MarkerOn(CacheScriptNode, 0xdc);
					slotW(0xa4) = (int)ListIndex65Word(cacheList, 0x370);
				}
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 0, pa);
				if (pa == 1 && dotNow > 0.5f)
				{
					if (Node* const n3 = node3())
					{
						int orientBuf[4] = { 0, 0, 0, 0 };
						n3->GetWorldOrient(orientBuf);
						uint32_t trigBuf[7] = {
							(uint32_t)t->CurrentLocalSlot(17),
							(uint32_t)t->CurrentLocalSlot(18),
							(uint32_t)t->CurrentLocalSlot(19),
							(uint32_t)orientBuf[0], (uint32_t)orientBuf[1],
							(uint32_t)orientBuf[2], (uint32_t)orientBuf[3]
						};
						n3->TriggerGlobalScript(0xd7, trigBuf);
					}
					if (bailToDecrease())
						return;
				}
			}
			// Velocity magnitude @0x7375CF-0x73769C: when slot25
			// (byte 0x64) is set, poll 0xF5 on the args node,
			// GetLinearVelocity (@0x4CEEF0) on the result and
			// sum squares; sq < 6.0f (@0x9B6B84) clears
			// slots28/26/27 (bytes 0x70/0x68/0x6C).
			if (slotW(0x64) != 0)
			{
				uint32_t pf5 = 0;
				PollWord_86A6A0(argsNode, 0xf5, pf5);
				Vector4f linVel(0.0f, 0.0f, 0.0f, 0.0f);
				if (pf5 != 0)
				{
					master_control_collision_ctrl* const rigid =
						(master_control_collision_ctrl*)(void*)(uintptr_t)pf5;
					linVel = rigid->GetLinearVelocity_4CEEF0();
				}
				const float sq = linVel.x * linVel.x + linVel.y * linVel.y
					+ linVel.z * linVel.z;
				if (!(6.0f <= sq))
				{
					slotW(0x70) = 0;
					slotW(0x68) = 0;
					slotW(0x6c) = 0;
				}
			}
			// Slot49 flag chain @0x73769C-0x73784A: skipped when
			// slot22 (byte 0x58) is clear (jump to @0x737C0B).
			// slot49 (byte 0xC4) = poll0(argsNode)==1, then
			// Cache25C params+0x38 == 0xA (else 0), then
			// poll1(argsNode)==0xC, then poll0x63E on the
			// poll-0xF5 node nonzero, then linear-velocity
			// sq > 0.01f (@0x9B342C); each failure clears it.
			if (slotW(0x58) != 0)
			{
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 0, pa);
				slotW(0xc4) = (pa == 1) ? 1 : 0;
				if (slotW(0xc4) != 0)
				{
					if (ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38) != 0xa)
					{
						slotW(0xc4) = 0;
					}
					else
					{
						uint32_t pb = 0;
						PollEntityProp_869E80(argsNode, 1, pb);
						slotW(0xc4) = (slotW(0xc4) != 0 && pb == 0xc) ? 1 : 0;
						if (slotW(0xc4) != 0)
						{
							uint32_t pf5 = 0;
							PollWord_86A6A0(argsNode, 0xf5, pf5);
							uint32_t p63e = 0;
							PollWord_86A6A0((Node*)(uintptr_t)pf5, 0x63e, p63e);
							slotW(0xc4) = (slotW(0xc4) != 0 && p63e != 0) ? 1 : 0;
							if (slotW(0xc4) != 0)
							{
								uint32_t pf5b = 0;
								PollWord_86A6A0(argsNode, 0xf5, pf5b);
								Vector4f linVel(0.0f, 0.0f, 0.0f, 0.0f);
								if (pf5b != 0)
								{
									master_control_collision_ctrl* const rigid =
										(master_control_collision_ctrl*)(void*)(uintptr_t)pf5b;
									linVel = rigid->GetLinearVelocity_4CEEF0();
								}
								const float sq = linVel.x * linVel.x
									+ linVel.y * linVel.y + linVel.z * linVel.z;
								slotW(0xc4) = (sq > 0.01f) ? 1 : 0;
							}
						}
					}
				}
			}
			// @0x737854-0x737C0B (only when slot22 set; else
			// native jumps straight to @0x737C0B): slot50
			// (byte 0xC8) = linear-velocity squared from the
			// poll-0xF5 RigidBody; slot51 (byte 0xCC) =
			// sq>=6.0f && poll0(argsNode)==1; send -24 to the
			// Common84 node with buf {Common84 word}, slot52
			// (byte 0xD0) = (buf0==0); bail on saved callstack.
			// Mode block @0x73798F: slot49!=0 or slot51!=0 ->
			// slot28=0, slot26=4, slot27=0 (slot28 back to 1
			// when slot49 set); slot49==slot51==slot52==0 ->
			// @0x737D61 trampoline (continues at @0x7379CA).
			// Then Common84->68 params+0x108 vec.y>0 and
			// poll0x696 on poll-0xF5(slot3)==0xA gate the
			// slot18 -= vec.z * poll0x191(...) adjustment
			// (@0x737A96-0x737BD2, Cache marker 0xF6) and set
			// slots28/27/26=1. Falls through to @0x737C0B.
			if (slotW(0x58) != 0)
			{
				uint32_t pf5 = 0;
				PollWord_86A6A0(argsNode, 0xf5, pf5);
				Vector4f linVel(0.0f, 0.0f, 0.0f, 0.0f);
				if (pf5 != 0)
				{
					master_control_collision_ctrl* const rigid =
						(master_control_collision_ctrl*)(void*)(uintptr_t)pf5;
					linVel = rigid->GetLinearVelocity_4CEEF0();
				}
				const float sq = linVel.x * linVel.x + linVel.y * linVel.y
					+ linVel.z * linVel.z;
				slotF3(0xc8) = sq;
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 0, pa);
				slotW(0xcc) = (sq >= 6.0f && pa == 1) ? 1 : 0;
				{
					uint32_t buf94[1] = { ParamWord(CommonScriptNode, 0x84) };
					SendScript(ParamNode(CommonScriptNode, 0x84), -24, buf94);
					slotW(0xd0) = (buf94[0] == 0) ? 1 : 0;
				}
				if (bailToDecrease())
					return;
				bool modeBlock = true;
				if (slotW(0xc4) == 0 && slotW(0xcc) == 0 && slotW(0xd0) == 0)
					modeBlock = false;
				if (modeBlock)
				{
					slotW(0x70) = 0;
					slotW(0x68) = 4;
					slotW(0x6c) = 0;
					if (slotW(0xc4) != 0)
						slotW(0x70) = ebxVar;
				}
				{
					Node* const c84n68 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x68);
					const float vecY = ParamFloat(c84n68, 0x108 + 4);
					const float vecZ = ParamFloat(c84n68, 0x108 + 8);
					if (vecY < 0.0f)
					{
						uint32_t pf5b = 0;
						PollWord_86A6A0(node3(), 0xf5, pf5b);
						uint32_t p696 = 0;
						PollWord_86A6A0((Node*)(uintptr_t)pf5b, 0x696, p696);
						if (p696 == 0xa)
						{
							MarkerOn(CacheScriptNode, 0xf6);
							uint32_t p191 = 0;
							{
								// Raw element-1 word of the list at
								// [[Common84+4]+4] (@0x737AEB-0x737B06).
								Node* const c84byte = ParamNode(CommonScriptNode, 0x84);
								uint32_t base = 0;
								if (c84byte)
								{
									const uint32_t p4 = *(const uint32_t*)((const char*)c84byte + 4);
									base = p4 ? *(const uint32_t*)(uintptr_t)(p4 + 4) : 0;
								}
								DataType* const list65 = (DataType*)GlobalScriptsArray[65];
								const int32_t elemSize = list65
									? *(const int32_t*)((const char*)list65 + 0x24) : 0;
								Node* const elemNode = (base && elemSize != 0)
									? (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(base + (uint32_t)(elemSize * 4)))
									: nullptr;
								PollWord_86A6A0(elemNode, 0x191, p191);
							}
							const float p191f = *reinterpret_cast<const float*>(&p191);
							slotF3(0x48) -= vecZ * p191f;
							slotW(0x70) = 1;
							slotW(0x6c) = 1;
							slotW(0x68) = 1;
						}
					}
				}
			}
			(void)ebxVar;
		}

		// Final segment @0x737C0B-0x738284: slot27 gate calls
		// Helper_734A90 (poll0(argsNode)==1); Helper_734CE0 ->
		// slot53 (byte 0xD4); slot28==0 jumps to the tail.
		// Helper_7352C0 -> slot54 (byte 0xD8), Helper_734BE0 ->
		// slot55 (byte 0xDC), each bail on saved callstack.
		// slot29 (byte 0x74)==0 jumps to the struct stores
		// @0x738115. Else slot49-style subchain: slots56/57
		// (bytes 0xE0/0xE4) from poll0x1F>0.5 / poll0x1E!=slot3,
		// GetPeerContactPoint (@0x88CE30) + TriggerGlobalScript
		// 0xD7 segment @0x737E6A-0x7380A2 (clamp slot53 to
		// [0,20] when >100 and flags set, second 0xD7 trigger),
		// AddProp 0x1F/0x1E when slot58 (byte 0xE8) set.
		// Struct stores @0x738115: Global[147] fields
		// {slot3, slot53, slot54, slot55, slot2, slots17-19,
		// peer xyz, 1} + poll0x71A push into Global[177].
		// Tail @0x73822B: poll0==1 && slot26!=1 -> AddProp
		// 0xE2 {1} on poll-0xF5(argsNode); *args = slot26
		// (@0x73826E); Decrease @0x738273.
		if (t)
		{
			auto slotW = [&](const int byteOff) -> int& {
				return t->CurrentLocalSlot(byteOff / 4);
			};
			auto slotF3 = [&](const int byteOff) -> float& {
				return *reinterpret_cast<float*>(&t->CurrentLocalSlot(byteOff / 4));
			};
			auto node3 = [&]() -> Node* {
				return IsRegisteredNode((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(3))
					? (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(3) : nullptr;
			};
			if (slotW(0x6c) != 0)
			{
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 0, pa);
				if (pa == 1)
				{
					uint32_t buf60[5] = { argWords ? argWords[3] : 0,
					                      argWords ? argWords[2] : 0, 0, 0,
					                      (uint32_t)t->CurrentLocalSlot(3) };
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_734A90(t, buf60);
					if (bailToDecrease())
						return;
				}
			}
			{
				uint32_t buf38[5] = { 0, argWords ? argWords[2] : 0, 0, 0,
				                      (uint32_t)t->CurrentLocalSlot(3) };
				buf38[2] = (uint32_t)t->CurrentLocalSlot(16);
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_734CE0(buf38);
				t->CurrentLocalSlot(53) = (int)buf38[0];
			}
			if (bailToDecrease())
				return;
			if (slotW(0x70) != 0)
			{
				uint32_t buf60b[4] = { 0, argWords ? argWords[2] : 0, 0, 0 };
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_7352C0(buf60b);
				t->CurrentLocalSlot(54) = (int)buf60b[0];
				if (bailToDecrease())
					return;
				uint32_t buf38b[5] = { 0, argWords ? argWords[2] : 0,
				                       argWords ? argWords[3] : 0,
				                       (uint32_t)t->CurrentLocalSlot(1),
				                       (uint32_t)t->CurrentLocalSlot(54) };
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_734BE0(t, buf38b);
				t->CurrentLocalSlot(55) = (int)buf38b[0];
				if (bailToDecrease())
					return;
				if (slotW(0x80) != 0)
					slotF3(0xd4) = 0.0f;
				else
					slotW(0xa0) = 0;
				if (slotW(0x74) != 0)
				{
					slotW(0xe0) = 1;
					slotW(0xe4) = 1;
					uint32_t pa0 = 0;
					PollEntityProp_869E80(argsNode, 0, pa0);
					slotW(0xe8) = (pa0 == 1) ? 1 : 0;
					if (slotW(0xe8) != 0)
					{
						uint32_t pf5 = 0;
						PollWord_86A6A0(argsNode, 0xf5, pf5);
						uint32_t p1f = 0;
						PollEntityProp_869E80((Node*)(uintptr_t)pf5, 0x1f, p1f);
						const float p1ff = *reinterpret_cast<const float*>(&p1f);
						slotW(0xe0) = (p1ff > 0.5f) ? 1 : 0;
						uint32_t pf5b = 0;
						PollWord_86A6A0(argsNode, 0xf5, pf5b);
						uint32_t p1e = 0;
						PollEntityProp_869E80((Node*)(uintptr_t)pf5b, 0x1e, p1e);
						slotW(0xe4) = (p1e != (uint32_t)t->CurrentLocalSlot(3)) ? 1 : 0;
					}
					bool peerTrig = true;
					if (slotW(0xe0) == 0 && slotW(0xe4) == 0)
					{
						if (slotW(0x68) != 3 && slotW(0x78) != 1)
							peerTrig = false;
					}
					if (peerTrig)
					{
						int peerBuf[4] = { 0, 0, 0, (int)contactWord };
						if (argsNode)
							argsNode->GetPeerContactPoint(peerBuf);
						if (Node* const n3 = node3())
						{
							uint32_t trigBuf[10] = {
								(uint32_t)t->CurrentLocalSlot(54),
								(uint32_t)t->CurrentLocalSlot(55),
								(uint32_t)t->CurrentLocalSlot(2),
								(uint32_t)t->CurrentLocalSlot(17),
								(uint32_t)t->CurrentLocalSlot(18),
								(uint32_t)t->CurrentLocalSlot(19),
								(uint32_t)peerBuf[0], (uint32_t)peerBuf[1],
								(uint32_t)peerBuf[2], 1
							};
							n3->TriggerGlobalScript(0xd7, trigBuf);
						}
						if (bailToDecrease())
							return;
						const int flagE = (slotW(0xe0) != 0 || slotW(0xe4) != 0) ? 1 : 0;
						if (slotF3(0xd4) > 100.0f && slotW(0xe8) != 0 && flagE != 0)
						{
							if (slotW(0x68) == 1)
								slotF3(0xd4) = 2.0f;
							float clamped = slotF3(0xd4);
							if (clamped < 0.0f)
								clamped = 0.0f;
							else if (clamped > 20.0f)
								clamped = 20.0f;
							Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
							if (tBuiltin)
								tBuiltin->GetZeroVector(zeroVec);
							int peerBuf2[4] = { 0, 0, 0, (int)contactWord };
							if (argsNode)
								argsNode->GetPeerContactPoint(peerBuf2);
							if (argsNode)
							{
								uint32_t trigBuf2[12] = {
									*reinterpret_cast<const uint32_t*>(&clamped),
									(uint32_t)t->CurrentLocalSlot(3),
									(uint32_t)t->CurrentLocalSlot(3),
									(uint32_t)t->CurrentLocalSlot(2),
									*reinterpret_cast<const uint32_t*>(&zeroVec.x),
									*reinterpret_cast<const uint32_t*>(&zeroVec.y),
									0,
									*reinterpret_cast<const uint32_t*>(&zeroVec.z),
									(uint32_t)peerBuf2[0], (uint32_t)peerBuf2[1],
									(uint32_t)peerBuf2[2], 1
								};
								argsNode->TriggerGlobalScript(0xd7, trigBuf2);
							}
							if (bailToDecrease())
								return;
						}
					}
					if (slotW(0xe8) != 0)
					{
						uint32_t pf5 = 0;
						PollWord_86A6A0(argsNode, 0xf5, pf5);
						if (pf5 != 0 && IsRegisteredNode((Node*)(uintptr_t)pf5))
						{
							uint32_t zeroBuf[1] = { 0 };
							((Node*)(uintptr_t)pf5)->AddScriptProperty(0x1f, zeroBuf);
						}
						uint32_t pf5b = 0;
						PollWord_86A6A0(argsNode, 0xf5, pf5b);
						if (pf5b != 0 && IsRegisteredNode((Node*)(uintptr_t)pf5b))
						{
							uint32_t buf58[3] = { 0, 0, (uint32_t)t->CurrentLocalSlot(3) };
							((Node*)(uintptr_t)pf5b)->AddScriptProperty(0x1e, buf58);
						}
					}
				}
				else
				{
					uint32_t* const st = (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(59);
					if (st)
					{
						st[0] = (uint32_t)t->CurrentLocalSlot(3);
						st[1] = (uint32_t)t->CurrentLocalSlot(53);
						st[2] = (uint32_t)t->CurrentLocalSlot(54);
						st[3] = (uint32_t)t->CurrentLocalSlot(55);
						st[4] = (uint32_t)t->CurrentLocalSlot(2);
						st[5] = (uint32_t)t->CurrentLocalSlot(17);
						st[6] = (uint32_t)t->CurrentLocalSlot(18);
						st[7] = (uint32_t)t->CurrentLocalSlot(19);
						int peerBuf[4] = { 0, 0, 0, (int)contactWord };
						if (argsNode)
							argsNode->GetPeerContactPoint(peerBuf);
						st[8] = (uint32_t)peerBuf[0];
						st[9] = (uint32_t)peerBuf[1];
						st[10] = (uint32_t)peerBuf[2];
						if (bailToDecrease())
							return;
						st[11] = 1;
						Node* const rigidNode = IsRegisteredNode((Node*)(uintptr_t)(argWords ? argWords[3] : 0))
							? (Node*)(uintptr_t)(argWords ? argWords[3] : 0) : nullptr;
						uint32_t poll71a = 0;
						PollWord_86A6A0(rigidNode, 0x71a, poll71a);
						if (rigidNode)
							rigidNode->_86BB80(0x71a, &poll71a);
						DataType* const list177 = (DataType*)GlobalScriptsArray[177];
						if (list177)
						{
							// Native op9 params array is {structPtr,
							// pollRes} itself (@0x738216-0x738228):
							// list word = pollRes, element = structPtr
							// (repo push_back clones from pp[0] inline).
							uint32_t listWord = poll71a;
							int* pp9[2] = { (int*)(uintptr_t)st, (int*)&listWord };
							list177->PerformOperation(9, pp9);
						}
					}
				}
			}
			{
				uint32_t pa = 0;
				PollEntityProp_869E80(argsNode, 0, pa);
				if (pa == 1 && slotW(0x68) != 1)
				{
					uint32_t pf5 = 0;
					PollWord_86A6A0(argsNode, 0xf5, pf5);
					if (pf5 != 0 && IsRegisteredNode((Node*)(uintptr_t)pf5))
					{
						uint32_t oneBuf[1] = { 1 };
						((Node*)(uintptr_t)pf5)->AddScriptProperty(0xe2, oneBuf);
					}
				}
			}
			if (argWords)
				const_cast<uint32_t*>(argWords)[0] = (uint32_t)t->CurrentLocalSlot(0x68 / 4);
		}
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
