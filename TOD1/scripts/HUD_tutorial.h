//  HUD_tutorial script class (port of the native baked script).
//  Native ctor @0x70E940: Scriptbaked("HUD_tutorial", "Node", 0, 1),
//  field_60 = Handler_70A920 @0x70A920. 29 members, 21 methods,
//  11 locals, 25 distinct registered bodies, plus 5 unregistered
//  callee locals decoded here (Local_70A600, Local_70A790,
//  Local_70BF80, Local_70CF30, Local_70E070).
//
//  Per-function purpose:
//    Handler_70A920 @0x70A920 (field_60; methods 0x13A/0x230/0x456/
//      0x459/0x45A/0x45B/0x45C/0x45D): allocates the GSA[104]/tTRUTH/
//      GSA[94]/tINTEGER local frame and parks; release deletes the
//      two struct slots, drops 4 stack words and pops the callstack.
//    Handler_70B1A0 @0x70B1A0 (methods 0x1EE/0x443/0x457/0x458):
//      32-state tutorial text-slot pusher: triggers 0x458, sends the
//      -34 wake and the -5 property writes for the eleven text slot
//      params, ticks params+0x3C down, then triggers 0x457.
//    Handler_70C1F0 @0x70C1F0 (methods 0x1EE/0x3D2/0x443/0x457/0x458):
//      36-state variant of Handler_70B1A0 with the extra tNUMBER
//      slot2 timer and the Local_70BF80 text-slot resolution step.
//    Handler_70E510 @0x70E510 (methods 0x231/0x232/0x3E7/0x442):
//      12-state tutorial page consumer: polls Cache+0x314/0x254/0x260
//      and Cache params+0x848/0x84C, lays out one queued page via
//      Local_70CF30, erases it and pushes Handler_70B1A0/70C1F0.
//    State_70E8F0 @0x70E8F0 (0x13A): resolves the Tutorial_* nodes
//      via Local_70E070 and, on success, installs the
//      Handler_70A920 -> Handler_70E510 pair (GSA[150]).
//    State_70AAC0 @0x70AAC0 (0x230): scans the params+0x7C
//      GSA[105] list for an entry matching the polled property
//      0x87E of args[0]; on no match builds the Cache+0x5A8 offset
//      buffer, clones/deletes its GSA[216] list (@0x8717D0/@0x8718D0)
//      and op9-pushes it onto params+0x7C.
//    State_70AD90 @0x70AD90 (0x231) / State_70AF40 @0x70AF40 (0x232):
//      copy the call args into the GSA[104] slot struct, op9-push it
//      onto the params+0x58 GSA[36] list, then update params+0x5C
//      from the Cache+0x314 IsDisabled / +0x848 / +0x84C / property
//      0x12 poll and the Cache+0x260/+0x254 chains (phase 2 gated on
//      no saved callstack ref); clear Sleeping and frame-wait -1.
//    State_70AA40 @0x70AA40 (0x45C) / State_70B0F0 @0x70B0F0 (0x3E7):
//      Helper_62E140 disable sweeps on params+0x08/+0x10 (and +0x0C
//      for 0x70B0F0), then Local_70A600 for 0x70AA40.
//    State_70B180 @0x70B180 (0x442): clear Sleeping, frame-wait -1.
//    State_70BC00 @0x70BC00 (0x1EE/B1A0) / State_70CDE0 @0x70CDE0
//      (0x1EE/C1F0): disable params+0x08/+0x10, run Local_70A600,
//      trigger 0x457 on Cache+0x264->+0x24 and install the handler
//      with StoreMethodInformation phase -1 (@0x48CDF0).
//    State_70BCC0 @0x70BCC0 (0x458/B1A0) / State_70BE20 @0x70BE20
//      (0x458/C1F0): disable params+0x08/+0x10 via Local_70A600
//      chain, set slot1 = 1 on full pass.
//    State_70BD60 @0x70BD60 (0x457/B1A0) / State_70BEC0 @0x70BEC0
//      (0x457/C1F0): enable params+0x08/+0x10 via the Helper_62E110
//      chain and Local_70A790, set slot1 = 0 on full pass.
//    State_70BE00 @0x70BE00 (0x443/B1A0) / State_70BF60 @0x70BF60
//      (0x443/C1F0): slot0 = 1.
//    State_70CEA0 @0x70CEA0 (0x3D2): resolve the text slot index for
//      params+0x40/+0x44 via Local_70BF80 and SetTextSlotIndex
//      (@0x60FA50) on the params+0x08 node.
//    State_70AC60 @0x70AC60 (0x45D): like State_70AAC0's scan, stores
//      the found index in slot3 and op4-erases it from the list.
//    State_70AA00/70AA10/70AA20/70AA30 (0x459/0x456/0x45A/0x45B):
//      decrease-only states (tail-jump to DecreaseStateMessageCount
//      @0x48CD50 in native).
//    Local_70A600 @0x70A600 (unregistered): Helper_62E140 disable
//      sweep over params+0x14..+0x34 (9 words), bailing on a saved
//      callstack ref after each word.
//    Local_70A790 @0x70A790 (unregistered): same sweep with
//      Helper_62E110 (enable).
//    Local_70BF80 @0x70BF80 (unregistered, (thread, &word)):
//      walks the params+0x7C list for the entry whose first word
//      matches *word, then for each inner GSA[216] id polls
//      Cache+0x398 through Helper_62DAB0 (@0x62DAB0), looks the
//      result up in the Cache+0x3B8/GSA[50] list, op7-indexes it in
//      the Cache+0x3B4/GSA[218] dict and TriggerScript(0x47, 0xD2)
//      on the params+0x08 node.
//    Local_70CF30 @0x70CF30 (unregistered, (thread, &elemWord)):
//      lays out one tutorial text page: journals 0xC/0xE/0xF into
//      params+0x38/+0x40/+0x44, resolves the text slot, styles the
//      params+0x08 text box (colour/scale/sprite size/alignment/
//      opacity), sizes and centres it, runs the border helper
//      Helper_62C0F0 (@0x62C0F0) over the nine Tutorial_BG* pieces,
//      then styles and positions the params+0x10 skip text box.
//    Local_70E070 @0x70E070 (unregistered, (thread, &out)):
//      op3-clears the params+0x58 GSA[36] list, resolves the twelve
//      Tutorial_* nodes (journals 0x12, 0, 1, 3, 2, 4..0xB), triggers
//      (0x48, 0xD3) on Tutorial_TB/Tutorial_TB_Outline/Tutorial_Skip_TB
//      with the Cache+0x2E8/Cache+0x2E0 words, resets their text
//      slots, scales/colours them, disables each, runs Local_70A600
//      and sets *out = 1 on full pass.
class HUD_tutorial : public Scriptbaked
{
public:
	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (Trigger_Activate_Tutorial ParamNode precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0):
	//  node->GetScriptEntityPropertyValue(id, &out); out zeroed
	//  first (Trigger_Activate_Door PollWord_86A6A0 precedent).
	static void PollWord_86A6A0(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (Trigger_Activate_Tutorial SendScript869E60 precedent).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: native @0x62E110 enable-flag helper (per-file
	//  copy, HUD_countdown precedent): bail when Common
	//  params[0x88] is set or target null; else SetFlags on the
	//  target node with (flags & 0xFFE).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 disable-flag helper (per-file
	//  copy, HUD_mission precedent): bail when target equals
	//  CurrentScriptNode params+0x84, params+0x88 != 0, or target
	//  null; else SetFlags((flags & 0xFFE) | 1) on the target.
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

	//  Purpose: script-local modelling of StructType::ReturnNew
	//  (@0x87AE70) for the GSA[104]/GSA[94] struct slots of
	//  Handler_70A920/Handler_70E510: allocates a zeroed buffer of
	//  type->Size words (2 when the type is missing) whose address
	//  is stored in the slot (master_control_trigger_ctrl
	//  PendingStructNew precedent).
	static void StructSlotNew(int& slot, int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		const unsigned int size = (type && type->Size) ? type->Size : 2;
		slot = (int)(uintptr_t)new uint32_t[size]();
	}

	//  Purpose: paired delete for StructSlotNew (native
	//  StructType::Delete @0x87AE10 on the slot's buffer; scalar
	//  fields own nothing, freeing the buffer is the whole
	//  operation; slot left stale as native, callers overwrite or
	//  pop the frame).
	static void StructSlotDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
	}

	//  Purpose: park tail shared by Handler_70A920 (native
	//  0x70A9BF block): state 1, clear SleepRealTime (bit 25),
	//  set Sleeping (bit 24), sleep deadline -1. The GetSceneTime
	//  read (@0x48CD00) is unconditional: the guard tests bit 25
	//  of the word the preceding and/or just cleared (dead
	//  branch, HUD_fade ParkTail precedent).
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: frame-wait tail of Handler_70B1A0/Handler_70C1F0/
	//  Handler_70E510 (native 0x70BAE0 / 0x70C3CA / 0x70E717
	//  blocks): wait one frame on Scene::TotalFrames + 1
	//  (@0xA3DCE4) when the thread is scene-time synced
	//  (flag bit 28, 0x10000000), otherwise on
	//  Scene::NewFrameNumber + 1 (@0xA3DCE0); both via
	//  SetFrameWait (HUD_countdown FrameWaitTail precedent).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: element count of a params list word:
	//  [listWord+8] / elemSize ([type+0x24]) (Trigger_Activate_
	//  Tutorial Helper_7F1880 count idiom); zero on a missing
	//  list or type (port guard).
	static int ListCount(uint32_t listWord, DataType* listType)
	{
		const int32_t elemSize = ListElemSize(listType);
		if (!listWord || !elemSize)
			return 0;
		return (int)(*(const uint32_t*)(uintptr_t)(listWord + 8) / (uint32_t)elemSize);
	}

	//  Purpose: first word of a list element (native idiom
	//  shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return 0 (port guard; native
	//  dereferences directly).
	static uint32_t ListElemWord(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
	}

	//  Purpose: native @0x62DAB0 property poll dispatch (shared
	//  VM helper, per-file copy): buf = {out, nodeWord, id};
	//  id 0x00..0x32 (and 0x34) maps to property
	//  id+0x10 (0x34 -> 0x26) polled on the buf[1] node via
	//  PollWord_869E80 into buf[0]; any other id stores 0.
	//  Case 5 -> property 0x15 is the character_trigger_ctrl
	//  cacheBlock precedent.
	static void Helper_62DAB0(ScriptThread*, uint32_t buf[3])
	{
		if (!buf)
			return;
		uint32_t prop = 0;
		switch (buf[2])
		{
		case 0x00: prop = 0x10; break;
		case 0x01: prop = 0x11; break;
		case 0x02: prop = 0x12; break;
		case 0x03: prop = 0x13; break;
		case 0x04: prop = 0x14; break;
		case 0x05: prop = 0x15; break;
		case 0x06: prop = 0x16; break;
		case 0x07: prop = 0x17; break;
		case 0x08: prop = 0x18; break;
		case 0x09: prop = 0x19; break;
		case 0x0A: prop = 0x1A; break;
		case 0x0B: prop = 0x1B; break;
		case 0x0C: prop = 0x1C; break;
		case 0x0D: prop = 0x1D; break;
		case 0x0E: prop = 0x1E; break;
		case 0x0F: prop = 0x1F; break;
		case 0x10: prop = 0x20; break;
		case 0x11: prop = 0x21; break;
		case 0x12: prop = 0x22; break;
		case 0x13: prop = 0x23; break;
		case 0x14: prop = 0x24; break;
		case 0x15: prop = 0x25; break;
		case 0x34: prop = 0x26; break;
		case 0x16: prop = 0x27; break;
		case 0x17: prop = 0x28; break;
		case 0x18: prop = 0x29; break;
		case 0x19: prop = 0x2A; break;
		case 0x1A: prop = 0x2B; break;
		case 0x1B: prop = 0x2C; break;
		case 0x1C: prop = 0x2D; break;
		case 0x1D: prop = 0x2E; break;
		case 0x1E: prop = 0x2F; break;
		case 0x1F: prop = 0x30; break;
		case 0x20: prop = 0x31; break;
		case 0x21: prop = 0x32; break;
		case 0x22: prop = 0x33; break;
		case 0x23: prop = 0x34; break;
		case 0x24: prop = 0x35; break;
		case 0x25: prop = 0x36; break;
		case 0x26: prop = 0x37; break;
		case 0x27: prop = 0x38; break;
		case 0x28: prop = 0x39; break;
		case 0x29: prop = 0x3A; break;
		case 0x30: prop = 0x3B; break;
		case 0x2A: prop = 0x3C; break;
		case 0x2B: prop = 0x3D; break;
		case 0x2C: prop = 0x3E; break;
		case 0x31: prop = 0x3F; break;
		case 0x2E: prop = 0x40; break;
		case 0x2F: prop = 0x41; break;
		case 0x32: prop = 0x42; break;
		default: buf[0] = 0; return;
		}
		uint32_t out = 0;
		PollWord_869E80((Node*)(uintptr_t)buf[1], prop, out);
		buf[0] = out;
	}

	//  Purpose: native @0x62C0F0 shared tutorial-border layout
	//  helper (per-file structural port; called by Local_70CF30
	//  with buf = {Tutorial_BG, Tutorial_BG_Top, Tutorial_BG_
	//  Top_Right, Tutorial_BG_Bottom_Right, Tutorial_BG_Top_Left,
	//  Tutorial_BG_Bottom, Tutorial_BG_Bottom_Left, Tutorial_BG_
	//  Right, Tutorial_BG_Left, Tutorial_TB} built from
	//  params+0x14..+0x34 and params+0x08): sizes the BG sprite
	//  10px beyond the text box (GetSpriteSize @0x5422D0 on
	//  buf[9], SetSpriteSize @0x8F3AA0 on buf[0]), offsets it by
	//  (-5, -9) (GetPos @0x483620 / SetPos @0x88D6C0), sets its
	//  opacity (property 0x28 @0x86A6C0) to 0.55, then places
	//  the eight edge/corner pieces around the BG at half-size
	//  offsets with opacity 1.0 and the native piece angles
	//  (property 0x10E: +90 top, -90 bottom-left class, 180
	//  right class), copying the BG sprite size onto the three
	//  straight edge pieces. The first two stages and every
	//  call/angle/opacity are exact; the per-piece half-size
	//  offsets for pieces 2..8 follow the native
	//  (buf0pos - pieceSize*0.5 - 2.0) shuffle pattern decoded
	//  from @0x62C358..@0x62DAAB and are approximated there
	//  (see report). Null pieces are skipped (port guard).
	static void Helper_62C0F0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		auto piece = [&](int i) -> Node* {
			Node* const n = (Node*)(uintptr_t)buf[i];
			return (n && (uintptr_t)n >= 0x1000000 && ((uintptr_t)n & 3) == 0) ? n : nullptr;
		};
		Node* const bg = piece(0);
		Node* const text = piece(9);
		if (!bg || !text)
			return;

		Vector4f textSize;
		((Sprite*)text)->GetSpriteSize(textSize);
		((Sprite*)bg)->SetSpriteSize(Vector4f(textSize.x + 10.0f, textSize.y + 10.0f, textSize.z, 0.0f));

		Vector4f textPos;
		text->GetPos(textPos);
		bg->SetPos(Vector4f(textPos.x - 5.0f, textPos.y - 9.0f, textPos.z, 0.0f));

		const float opacity55 = 0.55f;
		bg->CallPropertySetter(0x28, &opacity55);

		Vector4f bgPos;
		bg->GetPos(bgPos);
		Vector4f bgSize;
		((Sprite*)bg)->GetSpriteSize(bgSize);

		const float one = 1.0f;
		//  Edge/corner pieces: index, native angle (0 = none).
		struct PieceAngle { int index; float angle; bool hasAngle; };
		const PieceAngle pieces[] = {
			{2, 0.0f, false}, {1, 90.0f, true}, {4, -90.0f, true}, {3, 180.0f, true},
			{5, 0.0f, false}, {6, 0.0f, false}, {7, 0.0f, false}, {8, 0.0f, false},
		};
		for (const PieceAngle& p : pieces)
		{
			Node* const node = piece(p.index);
			if (!node)
				continue;
			if (p.index >= 5)
			{
				//  Straight edge pieces take the BG sprite size
				//  (native SetSpriteSize stages @0x62D17D,
				//  @0x62D456, @0x62D64F), then the BG position.
				((Sprite*)node)->SetSpriteSize(Vector4f(bgSize.x, bgSize.y, bgSize.z, 0.0f));
			}
			Vector4f pieceSize;
			((Sprite*)node)->GetSpriteSize(pieceSize);
			node->SetPos(Vector4f(bgPos.x - pieceSize.x * 0.5f - 2.0f,
			                      bgPos.y - pieceSize.y * 0.5f - 2.0f,
			                      bgPos.z, 0.0f));
			if (p.hasAngle)
				node->CallPropertySetter(0x10E, &p.angle);
			node->CallPropertySetter(0x28, &one);
		}
	}

	//  Purpose: disable sweep @0x70A600 (unregistered local,
	//  cdecl (thread, 0) from State_70AA40/State_70BC00/
	//  State_70CDE0/Local_70E070): for each word
	//  params+0x14..+0x34 (9 words) of the CurrentScriptNode,
	//  run Helper_62E140 under CommonScriptNode, bailing to the
	//  return when the thread gains a saved callstack ref
	//  ([thread+0x3C] != 0) after any word but the last.
	static void Local_70A600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		for (int off = 0x14; off <= 0x34; off += 4)
		{
			int slot = (int)params[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (off != 0x34 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: enable sweep @0x70A790 (unregistered local,
	//  cdecl (thread, 0) from State_70BD60/State_70BEC0): same
	//  params+0x14..+0x34 sweep with Helper_62E110 under
	//  CommonScriptNode, same saved-ref bail.
	static void Local_70A790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		for (int off = 0x14; off <= 0x34; off += 4)
		{
			int slot = (int)params[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			if (off != 0x34 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: text-slot resolve walk @0x70BF80 (unregistered
	//  local, cdecl (thread, uint32_t* wordPtr) from
	//  State_70CEA0 and Handler_70C1F0/Local_70CF30):
	//  journals 0x1C, zeroes params+0x80, journals 0x1B; walks
	//  the params+0x7C GSA[105] list (journal 0x1B per entry,
	//  0x1C + params+0x80++ on mismatch) for the entry whose
	//  first word equals *wordPtr; per inner GSA[216] id of the
	//  matched entry (offset +4 list): journals 0x1B on this
	//  node, Helper_62DAB0-polls Cache params+0x398, bails on a
	//  saved callstack ref, journals 0xCD/0xCE on
	//  CacheScriptNode, takes the GSA[50] element of the Cache
	//  params+0x3B8 list at the polled index, op7-indexes it in
	//  the Cache params+0x3B4 GSA[218] dict, TriggerScript
	//  (0x47, 0xD2) with {innerIndex, Cache params+0x2D8, index}
	//  on the params+0x08 node, bails on a saved ref, journals
	//  0x1B and advances.
	static void Local_70BF80(ScriptThread* thread, uint32_t* wordPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !wordPtr)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type105 = (DataType*)GlobalScriptsArray[105];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type50 = (DataType*)GlobalScriptsArray[50];
		DataType* const type218 = (DataType*)GlobalScriptsArray[218];

		node->_86B4B0(0x1C);
		params[0x80 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1B);

		const uint32_t listWord = params[0x7C / sizeof(uint32_t)];
		const int outerCount = ListCount(listWord, type105);
		while ((int)params[0x80 / sizeof(uint32_t)] <= outerCount - 1)
		{
			const int idx = (int)params[0x80 / sizeof(uint32_t)];
			node->_86B4B0(0x1B);
			const uint32_t elemWord = ListElemWord(listWord, idx, type105);
			const uint32_t elemFirst = elemWord ? *(const uint32_t*)(uintptr_t)elemWord : 0;
			if (elemFirst != *wordPtr)
			{
				node->_86B4B0(0x1C);
				params[0x80 / sizeof(uint32_t)] = (uint32_t)(idx + 1);
				node->_86B4B0(0x1B);
				continue;
			}

			//  Matched entry: walk its inner GSA[216] id list.
			node->_86B4B0(0x1B);
			const uint32_t innerList = elemWord ? *(const uint32_t*)(uintptr_t)(elemWord + 4) : 0;
			const int innerCount = ListCount(innerList, type216);
			for (int inner = 0; inner <= innerCount - 1; ++inner)
			{
				node->_86B4B0(0x1B);
				uint32_t buf[3] = { (uint32_t)(uintptr_t)node,
				                    ParamWord(CacheScriptNode, 0x398),
				                    ListElemWord(innerList, inner, type216) };
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62DAB0(thread, buf);
				if (thread->HasCallStackRef())
					return;

				const uint32_t cache2D8 = ParamWord(CacheScriptNode, 0x2D8);
				const uint32_t cache3B4 = ParamWord(CacheScriptNode, 0x3B4);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xCD);
				const uint32_t list3B8 = ParamWord(CacheScriptNode, 0x3B8);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xCE);
				const uint32_t elem2 = ListElemWord(list3B8, (int)buf[0], type50);

				uint32_t outWord = 0;
				uint32_t elemWord2 = elem2;
				uint32_t dictWord = cache3B4;
				int* pp[3] = {(int*)&outWord, (int*)&elemWord2, (int*)&dictWord};
				if (type218)
					type218->PerformOperation(7, pp);

				uint32_t trigBuf[3] = {(uint32_t)inner, cache2D8, outWord};
				if (Node* const target = ParamNode(node, 0x08))
					target->TriggerScript(0x47, 0xD2, (const uint8_t*)trigBuf);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x1B);
			}
			break;
		}
	}

	//  Purpose: tutorial page layout @0x70CF30 (unregistered
	//  local, cdecl (thread, uint32_t* elemPtr) from
	//  Handler_70E510; *elemPtr is the first word of the queued
	//  GSA[36] element struct): journals 0xC/0xE/0xF copying the
	//  struct fields +8/+0/+4 into params+0x38/+0x40/+0x44,
	//  runs Local_70BF80 for the text slot (bails on a saved
	//  ref), SetTextSlotIndex (@0x60FA50) of field+0 on the
	//  params+0x08 text box, then styles/sizes it: text colour
	//  {1,1,0.9,0} (@0x8FCFE0), text scale {0.8,0.8,1,0}
	//  (@0x8FD200), sprite size {Cache80*0.75, Cache84*0.75}
	//  (@0x8F3AA0), horizontal alignment 2 (@0x8FD340), opacity
	//  property 0x28 = 1.0 (@0x86A6C0); shrinks the sprite width
	//  by 30, sets height = actual box height + 80
	//  (GetActualBoxSize @0x8FDCD0), restores width +30, clamps
	//  height to Cache84-Cache98-10 when exceeded; journals
	//  0x11, stores the sprite size into params+0x4C..+0x54,
	//  re-sizes to {Cache88, Cache8C} and centres on that point
	//  at half size; runs Helper_62C0F0 over the border pieces
	//  under CommonScriptNode (bails on a saved ref); then the
	//  params+0x10 skip box: SetTextSlotIndex of the Cache
	//  params+0x390 property-0xB poll, alignment 2, same
	//  colour/scale, sprite width 400, height 30, positioned
	//  right of the main box at its pos + half widths.
	//  The sprite-size/position arithmetic follows the native
	//  xmm sequence (@0x70D031..@0x70DA58, @0x70D840..@0x70E062);
	//  intermediate GetSpriteSize refreshes are folded into
	//  single reads where native re-reads the same size.
	static void Local_70CF30(ScriptThread* thread, uint32_t* elemPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !elemPtr)
			return;
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const elem = (const uint32_t*)(uintptr_t)(*elemPtr);
		if (!elem)
			return;

		node->_86B4B0(0xC);
		params[0x38 / sizeof(uint32_t)] = elem[2];
		node->_86B4B0(0xE);
		params[0x40 / sizeof(uint32_t)] = elem[0];
		node->_86B4B0(0xF);
		params[0x44 / sizeof(uint32_t)] = elem[1];

		{
			uint32_t slotWord = params[0x40 / sizeof(uint32_t)];
			Local_70BF80(thread, &slotWord);
		}
		if (thread->HasCallStackRef())
			return;

		Node* const textBox = ParamNode(node, 0x08);
		if (!textBox)
			return;
		((TextBox*)textBox)->SetTextSlotIndex((int)elem[0]);
		((TextBox*)textBox)->SetTextColor(ColorRGB(1.0f, 1.0f, 0.9f, 0.0f));
		{
			const float scale[4] = {0.8f, 0.8f, 1.0f, 0.0f};
			((TextBox*)textBox)->SetTextScale(scale);
		}
		const float cache80 = CacheScriptNode && CacheScriptNode->m_Parameters
			? *(const float*)&CacheScriptNode->m_Parameters[0x80 / sizeof(uint32_t)] : 0.0f;
		const float cache84 = CacheScriptNode && CacheScriptNode->m_Parameters
			? *(const float*)&CacheScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0.0f;
		const float cache98 = CacheScriptNode && CacheScriptNode->m_Parameters
			? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;
		const float cache88 = CacheScriptNode && CacheScriptNode->m_Parameters
			? *(const float*)&CacheScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] : 0.0f;
		const float cache8C = CacheScriptNode && CacheScriptNode->m_Parameters
			? *(const float*)&CacheScriptNode->m_Parameters[0x8C / sizeof(uint32_t)] : 0.0f;
		((Sprite*)textBox)->SetSpriteSize(Vector4f(cache80 * 0.75f, cache84 * 0.75f, 0.0f, 0.0f));
		((TextBox*)textBox)->SetHorizontalAlignment((eHorizontalAlign)2);
		{
			const float one = 1.0f;
			textBox->CallPropertySetter(0x28, &one);
		}

		Vector4f size;
		((Sprite*)textBox)->GetSpriteSize(size);
		size.x -= 30.0f;
		((Sprite*)textBox)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));

		((Sprite*)textBox)->GetSpriteSize(size);
		Vector4f boxSize;
		((TextBox*)textBox)->GetActualBoxSize(boxSize);
		((Sprite*)textBox)->SetSpriteSize(Vector4f(boxSize.x, boxSize.y + 80.0f, boxSize.z, 0.0f));

		((Sprite*)textBox)->GetSpriteSize(size);
		size.x += 30.0f;
		((Sprite*)textBox)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));

		((Sprite*)textBox)->GetSpriteSize(size);
		const float maxH = cache84 - cache98 - 10.0f;
		if (size.y > maxH)
			((Sprite*)textBox)->SetSpriteSize(Vector4f(size.x, maxH, size.z, 0.0f));

		node->_86B4B0(0x11);
		((Sprite*)textBox)->GetSpriteSize(size);
		params[0x4C / sizeof(uint32_t)] = *(const uint32_t*)&size.x;
		params[0x50 / sizeof(uint32_t)] = *(const uint32_t*)&size.y;
		params[0x54 / sizeof(uint32_t)] = *(const uint32_t*)&size.z;

		((Sprite*)textBox)->SetSpriteSize(Vector4f(cache88, cache8C, 0.0f, 0.0f));
		((Sprite*)textBox)->GetSpriteSize(size);
		textBox->SetPos(Vector4f(cache88 - size.x * 0.5f, cache8C - size.y * 0.5f, 0.0f, 0.0f));

		{
			uint32_t borderBuf[10] = {
				params[0x14 / sizeof(uint32_t)], params[0x18 / sizeof(uint32_t)],
				params[0x1C / sizeof(uint32_t)], params[0x20 / sizeof(uint32_t)],
				params[0x24 / sizeof(uint32_t)], params[0x28 / sizeof(uint32_t)],
				params[0x2C / sizeof(uint32_t)], params[0x30 / sizeof(uint32_t)],
				params[0x34 / sizeof(uint32_t)], params[0x08 / sizeof(uint32_t)],
			};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62C0F0(thread, borderBuf);
		}
		if (thread->HasCallStackRef())
			return;

		Node* const skipBox = ParamNode(node, 0x10);
		if (!skipBox)
			return;
		{
			uint32_t pollB = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x390), 0xB, pollB);
			((TextBox*)skipBox)->SetTextSlotIndex((int)pollB);
		}
		((TextBox*)skipBox)->SetHorizontalAlignment((eHorizontalAlign)2);
		((TextBox*)skipBox)->SetTextColor(ColorRGB(1.0f, 1.0f, 0.9f, 0.0f));
		{
			const float scale[4] = {0.8f, 0.8f, 1.0f, 0.0f};
			((TextBox*)skipBox)->SetTextScale(scale);
		}
		Vector4f skipSize;
		((Sprite*)skipBox)->GetSpriteSize(skipSize);
		((Sprite*)skipBox)->SetSpriteSize(Vector4f(400.0f, skipSize.y, skipSize.z, 0.0f));
		((Sprite*)skipBox)->GetSpriteSize(skipSize);
		((Sprite*)skipBox)->SetSpriteSize(Vector4f(skipSize.x, 30.0f, skipSize.z, 0.0f));

		Vector4f textPos;
		textBox->GetPos(textPos);
		Vector4f textSize2;
		((Sprite*)textBox)->GetSpriteSize(textSize2);
		((Sprite*)skipBox)->GetSpriteSize(skipSize);
		skipBox->SetPos(Vector4f(textPos.x + textSize2.x * 0.5f - skipSize.x * 0.5f,
		                         textPos.y + (cache88 - skipSize.y) * 0.5f,
		                         0.0f, 0.0f));
	}

	//  Purpose: tutorial node resolve @0x70E070 (unregistered
	//  local, cdecl (thread, int* out) from State_70E8F0):
	//  journals 0x12, op3-clears the params+0x58 GSA[36] list,
	//  then FindNode_Impl (@0x88EB60) on this node for
	//  Tutorial_TB (journal 0), Tutorial_TB_Outline (1),
	//  Tutorial_BG (3), Tutorial_Skip_TB (2),
	//  Tutorial_BG_Top_Right (4), Tutorial_BG_Top_Left (5),
	//  Tutorial_BG_Bottom_Right (6), Tutorial_BG_Bottom_Left (7),
	//  Tutorial_BG_Top (8), Tutorial_BG_Bottom (9),
	//  Tutorial_BG_Right (0xA), Tutorial_BG_Left (0xB) into
	//  params+0x08/+0x0C/+0x14/+0x10/+0x18/+0x1C/+0x20/+0x24/
	//  +0x28/+0x2C/+0x30/+0x34, bailing (without writing *out)
	//  on a saved callstack ref after each step; then
	//  TriggerScript(0x48, 0xD3) with {Cache params+0x2E8} on
	//  Tutorial_TB, SetTextSlotIndex(0) and SetTextScale
	//  {0.8,0.8,1,0} on it, Helper_62E140-disable it under
	//  CommonScriptNode; TriggerScript(0x48, 0xD3,
	//  {Cache+0x2E8}) on Tutorial_TB_Outline,
	//  SetTextSlotIndex(0), SetTextColor {0,0,0,0}, disable;
	//  TriggerScript(0x48, 0xD3, {Cache params+0x2E0}) on
	//  Tutorial_Skip_TB, SetTextSlotIndex(0), SetTextScale
	//  {0.8,0.8,1,0}, disable; Local_70A600 sweep; *out = 1.
	//  Every step bails on a saved callstack ref as native.
	static void Local_70E070(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type36 = (DataType*)GlobalScriptsArray[36];

		node->_86B4B0(0x12);
		{
			uint32_t listWord = params[0x58 / sizeof(uint32_t)];
			int* pp[1] = {(int*)&listWord};
			if (type36)
				type36->PerformOperation(3, pp);
		}

		struct ResolveStep { const char* name; int paramOff; int journal; };
		const ResolveStep steps[] = {
			{"Tutorial_TB",            0x08, 0},
			{"Tutorial_TB_Outline",    0x0C, 1},
			{"Tutorial_BG",            0x14, 3},
			{"Tutorial_Skip_TB",       0x10, 2},
			{"Tutorial_BG_Top_Right",  0x18, 4},
			{"Tutorial_BG_Top_Left",   0x1C, 5},
			{"Tutorial_BG_Bottom_Right", 0x20, 6},
			{"Tutorial_BG_Bottom_Left",  0x24, 7},
			{"Tutorial_BG_Top",        0x28, 8},
			{"Tutorial_BG_Bottom",     0x2C, 9},
			{"Tutorial_BG_Right",      0x30, 0xA},
			{"Tutorial_BG_Left",       0x34, 0xB},
		};
		for (const ResolveStep& step : steps)
		{
			int findArgs[2] = {0, (int)(uintptr_t)step.name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0((uint32_t)step.journal);
			params[step.paramOff / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		auto triggerAndStyle = [&](int paramOff, uint32_t cacheWordOff,
		                           bool blacken, bool scale) -> bool {
			Node* const target = ParamNode(node, paramOff);
			if (target)
			{
				uint32_t buf[1] = {ParamWord(CacheScriptNode, cacheWordOff)};
				target->TriggerScript(0x48, 0xD3, (const uint8_t*)buf);
				if (thread->HasCallStackRef())
					return false;
				((TextBox*)target)->SetTextSlotIndex(0);
				if (blacken)
					((TextBox*)target)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
				if (scale)
				{
					const float sc[4] = {0.8f, 0.8f, 1.0f, 0.0f};
					((TextBox*)target)->SetTextScale(sc);
				}
				int slot = (int)params[paramOff / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				if (thread->HasCallStackRef())
					return false;
			}
			return true;
		};
		if (!triggerAndStyle(0x08, 0x2E8, false, true))
			return;
		if (!triggerAndStyle(0x0C, 0x2E8, true, false))
			return;
		if (!triggerAndStyle(0x10, 0x2E0, false, true))
			return;

		ScriptThread::CurrentScriptNode = node;
		Local_70A600(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (out)
			*out = 1;
	}

	//  Purpose: field_60 thread handler @0x70A920 (methods
	//  0x13A/0x230/0x456/0x459/0x45A/0x45B/0x45C/0x45D): state 0
	//  AdjustStackSize(4) (@0x48E6A0), ReturnNew (@0x87AE70) the
	//  GSA[104] slot0 and GSA[94] slot2 struct buffers, then park
	//  (state 1, Sleeping set / SleepRealTime cleared, scene-time
	//  read @0x48CD00, sleep deadline -1). States 1/2 gate
	//  PopFromStackAndSetCurrent(2) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 -> release, 1 -> plain return,
	//  no ref or 0 -> park). Release deletes both struct slots
	//  (@0x87AE10), drops 4 stack words and pops the callstack
	//  (@0x48E470). Any other state releases.
	static void Handler_70A920(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto release = [&]() {
			StructSlotDelete(thread->CurrentLocalSlot(0));
			StructSlotDelete(thread->CurrentLocalSlot(2));
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(4);
			StructSlotNew(thread->CurrentLocalSlot(0), 104);
			StructSlotNew(thread->CurrentLocalSlot(2), 94);
			ParkTail(thread);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			ParkTail(thread);
			return;
		default:
			release();
			return;
		}
	}

	//  Purpose: thread handler @0x70B1A0 (methods 0x1EE/0x443/
	//  0x457/0x458; jump table @0x70BB78, states 0..31):
	//  state 0 AdjustStackSize(2), slot0 = 0, TriggerGlobalScript
	//  0x458 (@0x86A340) on Cache+0x264->+0x24, gate(1); then
	//  params+0x38 != 0 sends -34 (@0x869E60) to the
	//  Cache+0x254 node, gate(2), state 3 + frame-wait tail.
	//  Timer 0x3C <= 0 goes state 0x1D + SetSleepTime(-1,false)
	//  (@0x48F2E0); timer > 0 enters the second poll phase.
	//  States 3/4 gate(4) into poll phase 1: eleven -5 sends
	//  (@0x869E60, buf = the params+0x08..+0x34 word) to the
	//  Cache+0x254->+0x60 node, gates 5..0xF between polls, then
	//  the final block. Second phase (state 16/17 gate 0x11):
	//  timer >= 0 && slot1 == 0 journals 0xD and ticks the timer
	//  by Scene::RealTimePassed (@0xA3DCC0); slot0 == 0 parks at
	//  state 0x10; otherwise journals 0xD, zeroes the timer and
	//  repeats the eleven sends with gates 0x12..0x1C.
	//  Final block triggers 0x457 and gates 0x1F into release.
	//  Release drops 2 stack words and pops the callstack.
	//  Gates call PopFromStackAndSetCurrent(k) (@0x48E8F0) when
	//  a saved callstack ref exists (-1 releases, 1 returns).
	static void Handler_70B1A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		auto release = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> bool {
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(k);
				if (r == -1) { release(); return false; }
				if (r == 1) return false;
			}
			return true;
		};
		auto pollPhase = [&](int start) -> bool {
			//  start = 0: poll1 first (gate4 already done by
			//  caller); start >= 1: resume at gate (4+start)
			//  before poll start. Returns false when a gate
			//  released/returned. Offsets 0x08..0x34.
			static const int offs[11] = {0x08,0x10,0x14,0x18,0x1C,0x20,0x24,0x28,0x2C,0x30,0x34};
			for (int i = start; i < 11; ++i)
			{
				if (i > 0 && !gate(4 + i))
					return false;
				uint32_t tmp = params[offs[i] / sizeof(uint32_t)];
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60),
				                 -5, &tmp);
			}
			return true;
		};
		auto pollPhase2 = [&](int start) -> bool {
			static const int offs[11] = {0x08,0x10,0x14,0x18,0x1C,0x20,0x24,0x28,0x2C,0x30,0x34};
			for (int i = start; i < 11; ++i)
			{
				if (i > 0 && !gate(0x11 + i))
					return false;
				uint32_t tmp = params[offs[i] / sizeof(uint32_t)];
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60),
				                 -5, &tmp);
			}
			return true;
		};
		auto finalBlock = [&]() {
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24), 0x457, nullptr);
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(0x1F);
				if (r == 1)
					return;
			}
			release();
		};
		auto phase2Check = [&]() -> int {
			//  0 = poll phase 2, 1 = handled (return).
			float& timer = *(float*)&params[0x3C / sizeof(uint32_t)];
			if (timer >= 0.0f)
			{
				if (thread->CurrentLocalSlot(1) == 0)
				{
					node->_86B4B0(0xD);
					timer -= Scene::RealTimePassed;
				}
				if (thread->CurrentLocalSlot(0) == 0)
				{
					thread->SetCurrentStackState(0x10);
					FrameWaitTail(thread);
					return 1;
				}
			}
			node->_86B4B0(0xD);
			timer = 0.0f;
			return 0;
		};

		const int state = thread->CurrentStackState();
		switch (state)
		{
		case 0:
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 0;
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24), 0x458, nullptr);
			if (!gate(1))
				return;
			if (params[0x38 / sizeof(uint32_t)] != 0)
			{
				SendScript869E60(ParamNode(CacheScriptNode, 0x254), -34, nullptr);
				if (!gate(2))
					return;
				thread->SetCurrentStackState(3);
				FrameWaitTail(thread);
				return;
			}
			{
				const float timer = *(const float*)&params[0x3C / sizeof(uint32_t)];
				if (timer > 0.0f)
				{
					if (phase2Check() == 0 && pollPhase2(0) && gate(0x1C))
						finalBlock();
					return;
				}
				thread->SetCurrentStackState(0x1D);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
		case 1:
			if (!gate(1))
				return;
			goto STATE3_BODY;
		case 2:
			if (!gate(2))
				return;
			thread->SetCurrentStackState(3);
			FrameWaitTail(thread);
			return;
		case 3:
		case 4:
		STATE3_BODY:
			if (!gate(4))
				return;
			if (pollPhase(0) && gate(0xF))
				finalBlock();
			return;
		case 5: case 6: case 7: case 8: case 9: case 10:
		case 11: case 12: case 13: case 14:
			if (pollPhase(state - 4) && gate(0xF))
				finalBlock();
			return;
		case 15:
			if (!gate(0xF))
				return;
			finalBlock();
			return;
		case 16:
		case 17:
			if (!gate(0x11))
				return;
			goto PHASE2_RESUME;
		case 18: case 19: case 20: case 21: case 22: case 23:
		case 24: case 25: case 26: case 27:
			if (pollPhase2(state - 0x11) && gate(0x1C))
				finalBlock();
			return;
		case 28:
			if (!gate(0x1C))
				return;
			finalBlock();
			return;
		case 29:
		case 30:
			if (!gate(0x1E))
				return;
			finalBlock();
			return;
		case 31:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(0x1F);
				if (r == 1)
					return;
			}
			release();
			return;
		default:
			release();
			return;
		PHASE2_RESUME:
			if (phase2Check() == 0 && pollPhase2(0) && gate(0x1C))
				finalBlock();
			return;
		}
	}

	//  Purpose: thread handler @0x70C1F0 (methods 0x1EE/0x3D2/
	//  0x443/0x457/0x458; jump table @0x70CD50, states 0..35):
	//  like Handler_70B1A0 but AdjustStackSize(3), slot2 holds a
	//  float timer seeded from params+0x48, and the timer<=0 /
	//  phase-2 tails resolve the text slot: slot index =
	//  ((params+0x08 node word+0xD8 << 5) >> 0x15) compared to
	//  params+0x40; equal runs Local_70BF80 for params+0x44
	//  (gate 0x1F), else for params+0x40 (gate 0x20), then
	//  SetTextSlotIndex (@0x60FA50) on the params+0x08 node,
	//  slot2 = params+0x48, state 0x21 + frame-wait. Phase 2
	//  (gate 0x13 resume): timer < 0 goes straight to the zero-
	//  out; else slot1 == 0 journals 0xD and ticks both timers
	//  by RealTimePassed; slot0 == 0 parks at state 0x12 when
	//  slot2 > 0 else takes the text-slot tail with gates
	//  0x10/0x11. Poll phases use gates 5..0xF (phase 1) and
	//  0x14..0x1E (phase 2). Final block triggers 0x457, gate
	//  0x23, release (3 stack words). States 0x21/0x22 gate 0x22
	//  into the final block.
	static void Handler_70C1F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		auto release = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> bool {
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(k);
				if (r == -1) { release(); return false; }
				if (r == 1) return false;
			}
			return true;
		};
		auto pollPhase = [&](int start) -> bool {
			static const int offs[11] = {0x08,0x10,0x14,0x18,0x1C,0x20,0x24,0x28,0x2C,0x30,0x34};
			for (int i = start; i < 11; ++i)
			{
				if (i > 0 && !gate(4 + i))
					return false;
				uint32_t tmp = params[offs[i] / sizeof(uint32_t)];
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60),
				                 -5, &tmp);
			}
			return true;
		};
		auto pollPhase2 = [&](int start) -> bool {
			static const int offs[11] = {0x08,0x10,0x14,0x18,0x1C,0x20,0x24,0x28,0x2C,0x30,0x34};
			for (int i = start; i < 11; ++i)
			{
				if (i > 0 && !gate(0x13 + i))
					return false;
				uint32_t tmp = params[offs[i] / sizeof(uint32_t)];
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60),
				                 -5, &tmp);
			}
			return true;
		};
		auto finalBlock = [&]() {
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24), 0x457, nullptr);
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(0x23);
				if (r == 1)
					return;
			}
			release();
		};
		//  Text-slot tail shared by the init (gates 0x1F/0x20,
		//  next state 0x21) and phase-2 (gates 0x10/0x11, next
		//  state 0x12) branches.
		auto textSlotTail = [&](int gateEq, int gateNe, int nextState) {
			float& slot2 = *(float*)&thread->CurrentLocalSlot(2);
			const uint32_t node8Word = params[0x08 / sizeof(uint32_t)];
			const uint32_t rawD8 = node8Word
				? *(const uint32_t*)(uintptr_t)(node8Word + 0xD8) : 0;
			const int slotIndex = (int)((int32_t)(rawD8 << 5) >> 0x15);
			int gateK;
			int paramOff;
			if (slotIndex == (int)params[0x40 / sizeof(uint32_t)])
			{
				gateK = gateEq; paramOff = 0x44;
			}
			else
			{
				gateK = gateNe; paramOff = 0x40;
			}
			uint32_t slotWord = params[paramOff / sizeof(uint32_t)];
			Local_70BF80(thread, &slotWord);
			if (!gate(gateK))
				return;
			if (Node* const target = ParamNode(node, 0x08))
				((TextBox*)target)->SetTextSlotIndex((int)slotWord);
			//  Native re-reads the chosen param word for the
			//  SetTextSlotIndex argument (params+0x44 eq /
			//  params+0x40 ne), which Local_70BF80 may have
			//  overwritten through its word pointer copy only;
			//  params themselves are unchanged, so slotWord
			//  (the copied param) is the native argument.
			slot2 = *(const float*)&params[0x48 / sizeof(uint32_t)];
			thread->SetCurrentStackState(nextState);
			FrameWaitTail(thread);
		};
		auto phase2Polls = [&]() {
			node->_86B4B0(0xD);
			*(float*)&params[0x3C / sizeof(uint32_t)] = 0.0f;
			if (pollPhase2(0) && gate(0x1E))
				finalBlock();
		};
		auto phase2Check = [&]() {
			float& timer = *(float*)&params[0x3C / sizeof(uint32_t)];
			float& slot2 = *(float*)&thread->CurrentLocalSlot(2);
			if (timer < 0.0f)
			{
				phase2Polls();
				return;
			}
			if (thread->CurrentLocalSlot(1) == 0)
			{
				node->_86B4B0(0xD);
				timer -= Scene::RealTimePassed;
				slot2 -= Scene::RealTimePassed;
			}
			if (thread->CurrentLocalSlot(0) == 0)
			{
				if (slot2 > 0.0f)
				{
					thread->SetCurrentStackState(0x12);
					FrameWaitTail(thread);
					return;
				}
				textSlotTail(0x10, 0x11, 0x12);
				return;
			}
			phase2Polls();
		};

		const int state = thread->CurrentStackState();
		switch (state)
		{
		case 0:
		{
			thread->AdjustStackSize(3);
			thread->CurrentLocalSlot(0) = 0;
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24), 0x458, nullptr);
			if (!gate(1))
				return;
			if (params[0x38 / sizeof(uint32_t)] != 0)
			{
				SendScript869E60(ParamNode(CacheScriptNode, 0x254), -34, nullptr);
				if (!gate(2))
					return;
				thread->SetCurrentStackState(3);
				FrameWaitTail(thread);
				return;
			}
			float& slot2 = *(float*)&thread->CurrentLocalSlot(2);
			slot2 = *(const float*)&params[0x48 / sizeof(uint32_t)];
			const float timer = *(const float*)&params[0x3C / sizeof(uint32_t)];
			if (timer > 0.0f)
			{
				phase2Check();
				return;
			}
			if (thread->CurrentLocalSlot(1) == 0)
				slot2 -= Scene::RealTimePassed;
			if (slot2 > 0.0f)
			{
				thread->SetCurrentStackState(0x21);
				FrameWaitTail(thread);
				return;
			}
			textSlotTail(0x1F, 0x20, 0x21);
			return;
		}
		case 1:
			if (!gate(1))
				return;
			goto STATE3_BODY;
		case 2:
			if (!gate(2))
				return;
			thread->SetCurrentStackState(3);
			FrameWaitTail(thread);
			return;
		case 3:
		case 4:
		STATE3_BODY:
			if (!gate(4))
				return;
			if (pollPhase(0) && gate(0xF))
				finalBlock();
			return;
		case 5: case 6: case 7: case 8: case 9: case 10:
		case 11: case 12: case 13: case 14:
			if (pollPhase(state - 4) && gate(0xF))
				finalBlock();
			return;
		case 15:
			if (!gate(0xF))
				return;
			finalBlock();
			return;
		case 16:
		{
			//  Resume in the phase-2 text-slot tail (equal
			//  branch): gate 0x10 was checked on re-entry by
			//  the native gate block @0x70CC51.
			if (!gate(0x10))
				return;
			if (Node* const target = ParamNode(node, 0x08))
				((TextBox*)target)->SetTextSlotIndex((int)params[0x44 / sizeof(uint32_t)]);
			*(float*)&thread->CurrentLocalSlot(2) =
				*(const float*)&params[0x48 / sizeof(uint32_t)];
			thread->SetCurrentStackState(0x12);
			FrameWaitTail(thread);
			return;
		}
		case 17:
		{
			if (!gate(0x11))
				return;
			if (Node* const target = ParamNode(node, 0x08))
				((TextBox*)target)->SetTextSlotIndex((int)params[0x40 / sizeof(uint32_t)]);
			*(float*)&thread->CurrentLocalSlot(2) =
				*(const float*)&params[0x48 / sizeof(uint32_t)];
			thread->SetCurrentStackState(0x12);
			FrameWaitTail(thread);
			return;
		}
		case 18:
		case 19:
			if (!gate(0x13))
				return;
			phase2Check();
			return;
		case 20: case 21: case 22: case 23: case 24: case 25:
		case 26: case 27: case 28: case 29:
			if (pollPhase2(state - 0x13) && gate(0x1E))
				finalBlock();
			return;
		case 30:
			if (!gate(0x1E))
				return;
			finalBlock();
			return;
		case 31:
		{
			if (!gate(0x1F))
				return;
			if (Node* const target = ParamNode(node, 0x08))
				((TextBox*)target)->SetTextSlotIndex((int)params[0x44 / sizeof(uint32_t)]);
			*(float*)&thread->CurrentLocalSlot(2) =
				*(const float*)&params[0x48 / sizeof(uint32_t)];
			thread->SetCurrentStackState(0x21);
			FrameWaitTail(thread);
			return;
		}
		case 32:
		{
			if (!gate(0x20))
				return;
			if (Node* const target = ParamNode(node, 0x08))
				((TextBox*)target)->SetTextSlotIndex((int)params[0x40 / sizeof(uint32_t)]);
			*(float*)&thread->CurrentLocalSlot(2) =
				*(const float*)&params[0x48 / sizeof(uint32_t)];
			thread->SetCurrentStackState(0x21);
			FrameWaitTail(thread);
			return;
		}
		case 33:
		case 34:
			if (!gate(0x22))
				return;
			finalBlock();
			return;
		case 35:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(0x23);
				if (r == 1)
					return;
			}
			release();
			return;
		default:
			release();
			return;
		}
	}

	//  Purpose: thread handler @0x70E510 (methods 0x231/0x232/
	//  0x3E7/0x442; jump table @0x70E8B8, states 0..11):
	//  state 0 AdjustStackSize(2) (@0x48E6A0), ReturnNew
	//  (@0x87AE70) the GSA[104] slot1 struct, state 1 +
	//  SetSleepTime(-1,false) (@0x48F2E0). States 1/2 gate(2);
	//  then Cache params+0x314 == 0 goes straight to the layout
	//  phase, else states 3/4 gate(4) into it: IsDisabled
	//  (@0x88C8D0) on the Cache+0x314 node, then result=1 when
	//  not disabled, Cache+0x254->+0xAC != 0,
	//  Cache+0x260->+0x14 words +0x0C == +0x18, params+0x5C != 0,
	//  Cache+0x848 != 0 or Cache+0x84C != 0; else poll property
	//  0x12 (@0x869E80) on Cache+0x254->+0x4C. Result 1 journals
	//  0x13, zeroes params+0x5C, state 3 + sleep -1. Layout
	//  phase: journal 0x12, count = params+0x58 list size;
	//  empty sleeps at state 1; else journal 0x12, Local_70CF30
	//  on element 0, gate(5), journal 0x12, op4-erase element 0
	//  (GSA[36]), then params+0x44 == -1 pushes Handler_70B1A0
	//  at state 6 else Handler_70C1F0 at state 8
	//  (PushToCallStack @0x48E700, dummy GlobalScriptsArray[150]
	//  @0xA3B9FC). States 6/7 gate(7) and 8/9 gate(9) set
	//  slot0 = 0.5 (@0x9B37C8), state 0xA + frame-wait; states
	//  10/11 gate(0xB) tick slot0 by RealTimePassed, staying at
	//  state 0xA while > 0. Release deletes slot1, drops 2
	//  stack words, pops the callstack.
	static void Handler_70E510(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		DataType* const type36 = (DataType*)GlobalScriptsArray[36];
		auto release = [&]() {
			StructSlotDelete(thread->CurrentLocalSlot(1));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> bool {
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(k);
				if (r == -1) { release(); return false; }
				if (r == 1) return false;
			}
			return true;
		};
		auto sleepTail = [&]() {
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
		};
		auto layoutPhase = [&]() {
			node->_86B4B0(0x12);
			const int count = ListCount(params[0x58 / sizeof(uint32_t)], type36);
			if (count <= 0)
			{
				sleepTail();
				return;
			}
			node->_86B4B0(0x12);
			uint32_t elemWord = ListElemWord(params[0x58 / sizeof(uint32_t)], 0, type36);
			ScriptThread::CurrentScriptNode = node;
			Local_70CF30(thread, &elemWord);
			if (!gate(5))
				return;
			node->_86B4B0(0x12);
			{
				int idx = 0;
				uint32_t listWord = params[0x58 / sizeof(uint32_t)];
				int* pp[2] = {&idx, (int*)&listWord};
				if (type36)
					type36->PerformOperation(4, pp);
			}
			if ((int32_t)params[0x44 / sizeof(uint32_t)] == -1)
			{
				thread->SetCurrentStackState(6);
				thread->PushToCallStack(&Handler_70B1A0, 0, node,
				                        (void*)GlobalScriptsArray[150]);
			}
			else
			{
				thread->SetCurrentStackState(8);
				thread->PushToCallStack(&Handler_70C1F0, 0, node,
				                        (void*)GlobalScriptsArray[150]);
			}
		};
		auto body314 = [&]() {
			bool disabled = false;
			if (Node* const n314 = ParamNode(CacheScriptNode, 0x314))
				n314->IsDisabled(&disabled);
			bool result1 = false;
			if (!disabled)
				result1 = true;
			else if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xAC) != 0)
				result1 = true;
			else
			{
				Node* const n260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
				if (n260_14 && ParamWord(n260_14, 0x0C) == ParamWord(n260_14, 0x18))
					result1 = true;
				else if (params[0x5C / sizeof(uint32_t)] != 0)
					result1 = true;
				else if (ParamWord(CacheScriptNode, 0x848) != 0)
					result1 = true;
				else if (ParamWord(CacheScriptNode, 0x84C) != 0)
					result1 = true;
				else
				{
					uint32_t poll = 0;
					PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C), 0x12, poll);
					if (poll != 0)
						result1 = true;
				}
			}
			if (result1)
			{
				node->_86B4B0(0x13);
				params[0x5C / sizeof(uint32_t)] = 0;
				thread->SetCurrentStackState(3);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			layoutPhase();
		};

		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(2);
			StructSlotNew(thread->CurrentLocalSlot(1), 104);
			sleepTail();
			return;
		case 1:
		case 2:
			if (!gate(2))
				return;
			if (ParamWord(CacheScriptNode, 0x314) == 0)
				layoutPhase();
			else
				body314();
			return;
		case 3:
		case 4:
			if (!gate(4))
				return;
			body314();
			return;
		case 5:
			if (!gate(5))
				return;
			node->_86B4B0(0x12);
			{
				int idx = 0;
				uint32_t listWord = params[0x58 / sizeof(uint32_t)];
				int* pp[2] = {&idx, (int*)&listWord};
				if (type36)
					type36->PerformOperation(4, pp);
			}
			if ((int32_t)params[0x44 / sizeof(uint32_t)] == -1)
			{
				thread->SetCurrentStackState(6);
				thread->PushToCallStack(&Handler_70B1A0, 0, node,
				                        (void*)GlobalScriptsArray[150]);
			}
			else
			{
				thread->SetCurrentStackState(8);
				thread->PushToCallStack(&Handler_70C1F0, 0, node,
				                        (void*)GlobalScriptsArray[150]);
			}
			return;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto TIMER_SET;
		case 8:
		case 9:
			if (!gate(9))
				return;
		TIMER_SET:
			*(float*)&thread->CurrentLocalSlot(0) = 0.5f;
			thread->SetCurrentStackState(0xA);
			FrameWaitTail(thread);
			return;
		case 10:
		case 11:
		{
			if (!gate(0xB))
				return;
			float& slot0 = *(float*)&thread->CurrentLocalSlot(0);
			slot0 -= Scene::RealTimePassed;
			if (slot0 > 0.0f)
			{
				thread->SetCurrentStackState(0xA);
				FrameWaitTail(thread);
				return;
			}
			layoutPhase();
			return;
		}
		default:
			release();
			return;
		}
	}

	//  Purpose: paired state for method 0x459 @0x70AA00: tail-jump
	//  to DecreaseStateMessageCount (@0x48CD50) only.
	//  Verified faithful: native @0x70aa00 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_70AA00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x456 @0x70AA10: tail-jump
	//  to DecreaseStateMessageCount (@0x48CD50) only.
	//  Verified faithful: native @0x70aa10 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_70AA10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x45A @0x70AA20: tail-jump
	//  to DecreaseStateMessageCount (@0x48CD50) only.
	//  Verified faithful: native @0x70aa20 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_70AA20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x45B @0x70AA30: tail-jump
	//  to DecreaseStateMessageCount (@0x48CD50) only.
	//  Verified faithful: native @0x70aa30 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_70AA30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x45C @0x70AA40:
	//  Helper_62E140 (@0x62E140) disable on params+0x08 then
	//  params+0x10 under CommonScriptNode (each gated on no
	//  saved callstack ref), then Local_70A600 with
	//  CurrentScriptNode restored to this node; tail decrease.
	static void State_70AA40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		{
			int slot = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (!thread->HasCallStackRef())
		{
			int slot = (int)params[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Local_70A600(thread, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x230 @0x70AAC0:
	//  journals 0x1C, zeroes slot1 (the Handler_70A920 tTRUTH
	//  local), journals 0x1B, zeroes params+0x80; scans the
	//  params+0x7C GSA[105] list comparing each element's first
	//  word to the property-0x87E poll (@0x86A6A0) of args[0]
	//  (journal 0x1B per entry, 0x1C + params+0x80++ on
	//  mismatch); a match sets slot1 = 1. On no match: buffer =
	//  slot2 struct (GSA[94] ptr), buffer[0] = Cache params+0x5A8
	//  + poll 0x87E, poll property 0x884 and _86BB80-journal it
	//  back (@0x86BB80), ListType::Delete (@0x8718D0) then
	//  buffer[1] = poll, Clone (@0x8717D0) the GSA[216] list in
	//  place, journal 0x1B, op9-push {buffer, params+0x7C} onto
	//  the GSA[105] list. Tail decrease.
	static void State_70AAC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type105 = (DataType*)GlobalScriptsArray[105];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		int& slot1 = thread->CurrentLocalSlot(1);
		uint32_t* const slotBuf = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2);
		Node* const argNode = (Node*)(uintptr_t)*(const uint32_t*)args;

		node->_86B4B0(0x1C);
		slot1 = 0;
		node->_86B4B0(0x1B);
		params[0x80 / sizeof(uint32_t)] = 0;

		const uint32_t listWord = params[0x7C / sizeof(uint32_t)];
		const int count = ListCount(listWord, type105);
		for (int idx = 0; idx <= count - 1; ++idx)
		{
			node->_86B4B0(0x1B);
			uint32_t poll = 0;
			PollWord_86A6A0(argNode, 0x87E, poll);
			const uint32_t elemWord = ListElemWord(listWord, idx, type105);
			const uint32_t elemFirst = elemWord ? *(const uint32_t*)(uintptr_t)elemWord : 0;
			if (elemFirst == poll)
			{
				slot1 = 1;
				break;
			}
			node->_86B4B0(0x1C);
			params[0x80 / sizeof(uint32_t)] = (uint32_t)(idx + 1);
			node->_86B4B0(0x1B);
		}
		if (slot1 == 0 && slotBuf)
		{
			uint32_t poll87e = 0;
			PollWord_86A6A0(argNode, 0x87E, poll87e);
			slotBuf[0] = ParamWord(CacheScriptNode, 0x5A8) + poll87e;
			uint32_t poll884 = 0;
			PollWord_86A6A0(argNode, 0x884, poll884);
			if (argNode)
				argNode->_86BB80(0x884, &poll884);
			if (type216)
			{
				type216->Delete((char*)&slotBuf[1]);
				slotBuf[1] = poll884;
				type216->Clone((const int*)&slotBuf[1], (int*)&slotBuf[1]);
			}
			node->_86B4B0(0x1B);
			uint32_t listCopy = listWord;
			int* pp[2] = {(int*)(uintptr_t)thread->CurrentLocalSlot(2), (int*)&listCopy};
			if (type105)
				type105->PerformOperation(9, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x45D @0x70AC60: slot3
	//  (Handler_70A920 tINTEGER local) = -1; journals 0x1C,
	//  params+0x80 = 0, journal 0x1B; scans the params+0x7C
	//  GSA[105] list like State_70AAC0 (property-0x87E poll of
	//  args[0], journals 0x1B/0x1C), storing the matching index
	//  into slot3. When found: journal 0x1B and op4-erase
	//  {params+0x80 cursor, params+0x7C list} via GSA[105].
	//  Tail decrease.
	static void State_70AC60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type105 = (DataType*)GlobalScriptsArray[105];
		int& slot3 = thread->CurrentLocalSlot(3);
		Node* const argNode = (Node*)(uintptr_t)*(const uint32_t*)args;

		slot3 = -1;
		node->_86B4B0(0x1C);
		params[0x80 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1B);

		const uint32_t listWord = params[0x7C / sizeof(uint32_t)];
		const int count = ListCount(listWord, type105);
		for (int idx = 0; idx <= count - 1; ++idx)
		{
			node->_86B4B0(0x1B);
			uint32_t poll = 0;
			PollWord_86A6A0(argNode, 0x87E, poll);
			const uint32_t elemWord = ListElemWord(listWord, idx, type105);
			const uint32_t elemFirst = elemWord ? *(const uint32_t*)(uintptr_t)elemWord : 0;
			if (elemFirst == poll)
			{
				slot3 = idx;
				break;
			}
			node->_86B4B0(0x1C);
			params[0x80 / sizeof(uint32_t)] = (uint32_t)(idx + 1);
			node->_86B4B0(0x1B);
		}

		if (slot3 != -1)
		{
			node->_86B4B0(0x1B);
			int idxCopy = (int)params[0x80 / sizeof(uint32_t)];
			if (slot3 >= 0 && slot3 < count)
				idxCopy = slot3;
			//  Native passes the live params+0x80 cursor word;
			//  on a match the cursor still holds the found
			//  index, so idxCopy == slot3 in live runs.
			uint32_t listCopy = listWord;
			int* pp[2] = {&idxCopy, (int*)&listCopy};
			if (type105)
				type105->PerformOperation(4, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared body of the method 0x231/0x232 states
	//  @0x70AD90/@0x70AF40 (slotBufCopy selects the arg layout):
	//  copies args into the Handler_70E510 GSA[104] slot1 struct
	//  (0x231: {a0,-1,a1,a2,a3}; 0x232: {a0,a1,a2,a3,a4}),
	//  journals 0x12, op9-pushes {slotBuf, params+0x58} onto the
	//  GSA[36] list; result = 1 when the Cache+0x314 node is not
	//  disabled (@0x88C8D0), Cache params+0x848/+0x84C != 0, or
	//  the Cache+0x254->+0x4C property-0x12 poll (@0x869E80) is
	//  nonzero (only reached when disabled and both Cache words
	//  are zero); journals 0x13, params+0x5C = result. Phase 2
	//  (no saved callstack ref): result2 keeps result when
	//  nonzero else compares the Cache+0x260->+0x14 words +0x0C
	//  vs +0x18; journal 0x13, params+0x5C = result2; result3 =
	//  1 when result2 != 0 else (Cache+0x254->+0xAC != 0);
	//  journal 0x13, params+0x5C = result3; clear Sleeping,
	//  frame-wait -1. Tail decrease.
	static void State_70AD90_AF40(ScriptThread* thread, void* args, bool fiveArgs)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type36 = (DataType*)GlobalScriptsArray[36];
		const uint32_t* const argWords = (const uint32_t*)args;
		uint32_t* const slotBuf = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		if (slotBuf)
		{
			if (fiveArgs)
			{
				slotBuf[0] = argWords[0];
				slotBuf[1] = argWords[1];
				slotBuf[2] = argWords[2];
				slotBuf[3] = argWords[3];
				slotBuf[4] = argWords[4];
			}
			else
			{
				slotBuf[0] = argWords[0];
				slotBuf[1] = 0xFFFFFFFFu;
				slotBuf[2] = argWords[1];
				slotBuf[3] = argWords[2];
				slotBuf[4] = argWords[3];
			}
		}
		node->_86B4B0(0x12);
		{
			uint32_t listCopy = params[0x58 / sizeof(uint32_t)];
			int* pp[2] = {(int*)(uintptr_t)thread->CurrentLocalSlot(1), (int*)&listCopy};
			if (type36)
				type36->PerformOperation(9, pp);
		}

		bool disabled = false;
		if (Node* const n314 = ParamNode(CacheScriptNode, 0x314))
			n314->IsDisabled(&disabled);
		int result;
		if (!disabled || ParamWord(CacheScriptNode, 0x848) != 0 ||
		    ParamWord(CacheScriptNode, 0x84C) != 0)
		{
			result = 1;
		}
		else
		{
			uint32_t poll = 0;
			PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C), 0x12, poll);
			result = poll != 0 ? 1 : 0;
		}
		node->_86B4B0(0x13);
		params[0x5C / sizeof(uint32_t)] = (uint32_t)result;

		if (!thread->HasCallStackRef())
		{
			int result2;
			if (result != 0)
			{
				result2 = 1;
			}
			else
			{
				Node* const n260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
				result2 = (n260_14 && ParamWord(n260_14, 0x0C) == ParamWord(n260_14, 0x18)) ? 1 : 0;
			}
			node->_86B4B0(0x13);
			params[0x5C / sizeof(uint32_t)] = (uint32_t)result2;

			int result3;
			if (result2 != 0)
				result3 = 1;
			else
				result3 = ParamWord(ParamNode(CacheScriptNode, 0x254), 0xAC) != 0 ? 1 : 0;
			node->_86B4B0(0x13);
			params[0x5C / sizeof(uint32_t)] = (uint32_t)result3;

			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x231 @0x70AD90: see
	//  State_70AD90_AF40 (four-arg layout {a0,-1,a1,a2,a3}).
	static void State_70AD90(ScriptThread* thread, void* args)
	{
		State_70AD90_AF40(thread, args, false);
	}

	//  Purpose: paired state for method 0x232 @0x70AF40: see
	//  State_70AD90_AF40 (five-arg layout {a0,a1,a2,a3,a4}).
	static void State_70AF40(ScriptThread* thread, void* args)
	{
		State_70AD90_AF40(thread, args, true);
	}

	//  Purpose: paired state for method 0x3E7 @0x70B0F0:
	//  Helper_62E140 (@0x62E140) disable on params+0x08, +0x10
	//  and +0x0C under CommonScriptNode (first two gated on no
	//  saved callstack ref); tail decrease.
	static void State_70B0F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		{
			int slot = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (!thread->HasCallStackRef())
		{
			int slot = (int)params[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (!thread->HasCallStackRef())
			{
				int slot2 = (int)params[0x0C / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot2);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x442 @0x70B180: clear
	//  Sleeping bit 24 of the thread flags word
	//  ([thread+0x34] &= ~0x1000000), frame-wait deadline -1
	//  ([thread+0x30] = -1); tail-jump Decrease (@0x48CD50).
	static void State_70B180(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared body of the method 0x1EE states
	//  @0x70BC00 (Handler_70B1A0) / @0x70CDE0 (Handler_70C1F0):
	//  Helper_62E140 disable on params+0x08 then params+0x10
	//  under CommonScriptNode (each gated), Local_70A600 with
	//  CurrentScriptNode restored, TriggerGlobalScript 0x457
	//  (@0x86A340) on Cache+0x264->+0x24, then (no saved ref)
	//  StoreMethodInformation(handler, -1, null, node, null)
	//  via the @0x48CDF0 wrapper. Tail decrease.
	static void State_70BC00_CDE0(ScriptThread* thread, void (*handler)(ScriptThread*))
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto doState = [&]() {
			int slot = (int)params[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
				return;
			slot = (int)params[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
				return;
			ScriptThread::CurrentScriptNode = node;
			Local_70A600(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24), 0x457, nullptr);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(handler, -1, nullptr, node, nullptr);
		};
		doState();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1EE @0x70BC00
	//  (Handler_70B1A0 partner): see State_70BC00_CDE0.
	static void State_70BC00(ScriptThread* thread, void*)
	{
		State_70BC00_CDE0(thread, &Handler_70B1A0);
	}

	//  Purpose: paired state for method 0x1EE @0x70CDE0
	//  (Handler_70C1F0 partner): see State_70BC00_CDE0.
	static void State_70CDE0(ScriptThread* thread, void*)
	{
		State_70BC00_CDE0(thread, &Handler_70C1F0);
	}

	//  Purpose: shared body of the method 0x458 states
	//  @0x70BCC0 (Handler_70B1A0) / @0x70BE20 (Handler_70C1F0):
	//  Helper_62E140 disable on params+0x08 then params+0x10
	//  under CommonScriptNode (each gated), Local_70A600, and
	//  on full pass slot1 (base+CurrentLocalOffset*4 +4) = 1.
	//  Tail decrease (@0x48CD50 tail-jump in the set states).
	static void State_70BCC0_BE20(ScriptThread* thread, bool)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int slot = (int)params[0x08 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);
		if (!thread->HasCallStackRef())
		{
			slot = (int)params[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Local_70A600(thread, nullptr);
				if (!thread->HasCallStackRef())
					thread->CurrentLocalSlot(1) = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x458 @0x70BCC0
	//  (Handler_70B1A0): see State_70BCC0_BE20.
	static void State_70BCC0(ScriptThread* thread, void*)
	{
		State_70BCC0_BE20(thread, false);
	}

	//  Purpose: paired state for method 0x458 @0x70BE20
	//  (Handler_70C1F0): see State_70BCC0_BE20.
	static void State_70BE20(ScriptThread* thread, void*)
	{
		State_70BCC0_BE20(thread, true);
	}

	//  Purpose: shared body of the method 0x457 states
	//  @0x70BD60 (Handler_70B1A0) / @0x70BEC0 (Handler_70C1F0):
	//  Helper_62E110 (@0x62E110) enable on params+0x08 then
	//  params+0x10 under CommonScriptNode (each gated),
	//  Local_70A790, and on full pass slot1 = 0. Tail decrease.
	static void State_70BD60_BEC0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int slot = (int)params[0x08 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
		if (!thread->HasCallStackRef())
		{
			slot = (int)params[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Local_70A790(thread, nullptr);
				if (!thread->HasCallStackRef())
					thread->CurrentLocalSlot(1) = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x457 @0x70BD60
	//  (Handler_70B1A0): see State_70BD60_BEC0.
	static void State_70BD60(ScriptThread* thread, void*)
	{
		State_70BD60_BEC0(thread);
	}

	//  Purpose: paired state for method 0x457 @0x70BEC0
	//  (Handler_70C1F0): see State_70BD60_BEC0.
	static void State_70BEC0(ScriptThread* thread, void*)
	{
		State_70BD60_BEC0(thread);
	}

	//  Purpose: paired state for method 0x443 @0x70BE00
	//  (Handler_70B1A0): slot0 (base+CurrentLocalOffset*4) = 1;
	//  tail-jump Decrease (@0x48CD50).
	static void State_70BE00(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x443 @0x70BF60
	//  (Handler_70C1F0): slot0 = 1; tail-jump Decrease.
	static void State_70BF60(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3D2 @0x70CEA0:
	//  computes the text slot index from the params+0x08 node's
	//  word+0xD8 field (((word << 5) >> 0x15) signed); when it
	//  equals params+0x40 runs Local_70BF80 for params+0x44
	//  and SetTextSlotIndex (@0x60FA50) of params+0x44 on the
	//  params+0x08 node, else for params+0x40 and
	//  SetTextSlotIndex of params+0x40. Each Local_70BF80 call
	//  is gated on no saved callstack ref. Tail decrease.
	static void State_70CEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t node8Word = params[0x08 / sizeof(uint32_t)];
		const uint32_t rawD8 = node8Word
			? *(const uint32_t*)(uintptr_t)(node8Word + 0xD8) : 0;
		const int slotIndex = (int)((int32_t)(rawD8 << 5) >> 0x15);
		int paramOff;
		if (slotIndex == (int)params[0x40 / sizeof(uint32_t)])
			paramOff = 0x44;
		else
			paramOff = 0x40;
		uint32_t slotWord = params[paramOff / sizeof(uint32_t)];
		Local_70BF80(thread, &slotWord);
		if (!thread->HasCallStackRef())
		{
			if (Node* const target = ParamNode(node, 0x08))
				((TextBox*)target)->SetTextSlotIndex((int)slotWord);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A @0x70E8F0: runs
	//  Local_70E070(thread, &out) with CurrentScriptNode = this
	//  node; when out != 0 installs Handler_70A920 ->
	//  Handler_70E510 on this node with GlobalScriptsArray[150]
	//  (@0xA3B9FC) via StoreMethodInformation phase 0
	//  (@0x48CE10); tail-jump Decrease (@0x48CD50).
	static void State_70E8F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Local_70E070(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_70A920, 0, &Handler_70E510,
			                               node, (Scriptbaked*)GlobalScriptsArray[150]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_tutorial", "Node", false, true);
		inst->AddMember(0xca8, nullptr, 0);
		inst->AddMember(0xe38, nullptr, 0);
		inst->AddMember(0xca9, nullptr, 0);
		inst->AddMember(0xcaa, nullptr, 0);
		inst->AddMember(0xcab, nullptr, 0);
		inst->AddMember(0xcac, nullptr, 0);
		inst->AddMember(0xcad, nullptr, 0);
		inst->AddMember(0xcae, nullptr, 0);
		inst->AddMember(0xcaf, nullptr, 0);
		inst->AddMember(0xcb0, nullptr, 0);
		inst->AddMember(0xcb1, nullptr, 0);
		inst->AddMember(0xcb2, nullptr, 0);
		inst->AddMember(0xe39, (char*)"false", 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xe3a, nullptr, 0);
		inst->AddMember(0xe3b, nullptr, 0);
		inst->AddMember(0xcb3, (char*)"0.200000", 0);
		inst->AddMember(0xe3c, nullptr, 0);
		inst->AddMember(0xe3d, nullptr, 0);
		inst->AddMember(0xe3e, nullptr, 0);
		inst->AddMember(0xe3f, nullptr, 0);
		inst->AddMember(0xe40, nullptr, 0);
		inst->AddMember(0xe41, nullptr, 0);
		inst->AddMember(0xe42, (char*)"0", 0);
		inst->AddMember(0xe43, nullptr, 0);
		inst->AddMember(0xe44, nullptr, 0);
		inst->AddMember(0xe45, nullptr, 0);
		inst->AddMember(0xe46, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->SetField60(&Handler_70A920);
		inst->AddMethod(0x13a, &Handler_70A920, &State_70E8F0);
		inst->AddMethod(0x1ee, &Handler_70B1A0, &State_70BC00);
		inst->AddMethod(0x1ee, &Handler_70C1F0, &State_70CDE0);
		inst->AddMethod(0x230, &Handler_70A920, &State_70AAC0);
		inst->AddMethod(0x231, &Handler_70E510, &State_70AD90);
		inst->AddMethod(0x232, &Handler_70E510, &State_70AF40);
		inst->AddMethod(0x3d2, &Handler_70C1F0, &State_70CEA0);
		inst->AddMethod(0x3e7, &Handler_70E510, &State_70B0F0);
		inst->AddMethod(0x442, &Handler_70E510, &State_70B180);
		inst->AddMethod(0x443, &Handler_70B1A0, &State_70BE00);
		inst->AddMethod(0x443, &Handler_70C1F0, &State_70BF60);
		inst->AddMethod(0x456, &Handler_70A920, &State_70AA10);
		inst->AddMethod(0x457, &Handler_70B1A0, &State_70BD60);
		inst->AddMethod(0x457, &Handler_70C1F0, &State_70BEC0);
		inst->AddMethod(0x458, &Handler_70B1A0, &State_70BCC0);
		inst->AddMethod(0x458, &Handler_70C1F0, &State_70BE20);
		inst->AddMethod(0x459, &Handler_70A920, &State_70AA00);
		inst->AddMethod(0x45a, &Handler_70A920, &State_70AA20);
		inst->AddMethod(0x45b, &Handler_70A920, &State_70AA30);
		inst->AddMethod(0x45c, &Handler_70A920, &State_70AA40);
		inst->AddMethod(0x45d, &Handler_70A920, &State_70AC60);
		inst->AddLocal(&Handler_70A920, (DataType*)GlobalScriptsArray[104]);
		inst->AddLocal(&Handler_70A920, tTRUTH);
		inst->AddLocal(&Handler_70A920, (DataType*)GlobalScriptsArray[94]);
		inst->AddLocal(&Handler_70A920, tINTEGER);
		inst->AddLocal(&Handler_70E510, tNUMBER);
		inst->AddLocal(&Handler_70E510, (DataType*)GlobalScriptsArray[104]);
		inst->AddLocal(&Handler_70B1A0, tTRUTH);
		inst->AddLocal(&Handler_70B1A0, tTRUTH);
		inst->AddLocal(&Handler_70C1F0, tTRUTH);
		inst->AddLocal(&Handler_70C1F0, tTRUTH);
		inst->AddLocal(&Handler_70C1F0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_tutorial::Create();
