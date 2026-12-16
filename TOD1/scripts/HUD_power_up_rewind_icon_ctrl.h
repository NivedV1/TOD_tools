//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6F0070, Handler_6EF000 @0x6EF000, State_6EF080 @0x6EF080,
//    Local_6EF0A0 @0x6EF0A0, State_6EFEA0 @0x6EFEA0, State_6EFEC0 @0x6EFEC0,
//    Helper_6EE9A0 @0x6EE9A0, Helper_6EEA20 @0x6EEA20, Helper_6EF360 @0x6EF360.
//
//  HUD rewind-icon controller: lays out the rewind icon sprite, its
//  background sprite and the two text boxes (Rewind_TB / Rewind_TB_BG),
//  shows the cached rewind count ("<n> x") in the foreground box, and
//  fades the whole set in/out through property 0x28. The class registers
//  5 members (0xEE6..0xEEA), 3 methods (0x13B layout, 0x22D count/show,
//  0x461 refresh layout) and 3 locals (the Handler tINTEGER word plus
//  the two tNUMBER words of the fade Local_6EF0A0). Null guards here are
//  port-side additions; native dereferences the current node directly.
#include <cstdio>
#include <cstring>

class HUD_power_up_rewind_icon_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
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
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = value;
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		SetParamWord(node, byteOffset, *reinterpret_cast<const uint32_t*>(&value));
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out). Out is zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail when
	//  CurrentScriptNode params[0x88] is set or target null; else
	//  SetFlags((flags & 0xFFE)) on the target node. *targetSlot holds
	//  a node word.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail when
	//  target equals CurrentScriptNode params+0x84, params+0x88 != 0,
	//  or target null; else SetFlags((flags & 0xFFE) | 1) on the target
	//  (sets the Disable bit). *targetSlot holds a node word.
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

	//  Purpose: format "%i x" with the native @0x485E20 formatter
	//  (fmt @0x9C3BE8, tINTEGER @0xA3CEB8). Returns an owned new char[]
	//  copy released by the caller (native @0x4014B0/@0x4778D0 right
	//  after SetText; HUD_overall_score FormatInt_485E20 precedent).
	static char* FormatCountX_485E20(const int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i x", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return copy;
	}
	static void ReleaseFormatted(char* text)
	{
		delete[] text;
	}

	//  Purpose: gated pop for Local_6EF0A0 (native @0x48E8F0 idiom):
	//  -1 -> release tail (drop 2 stack words + PopFromCallstack
	//  @0x48E470), 1 -> plain return, otherwise fall through. Returns
	//  false when the caller must return at once.
	static bool GatePop(ScriptThread* thread, const int index)
	{
		if (thread && thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
			{
				thread->DecrementStackSize();
				thread->DecrementStackSize();
				thread->PopFromCallstack();
				return false;
			}
			if (result == 1)
				return false;
		}
		return true;
	}

	//  Purpose: frame-wait tail (native blocks at @0x6EF22E/@0x6EF2EF):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when scene-time synced,
	//  else Scene::NewFrameNumber + 1 (@A3DCE0). Caller sets the state.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: field_60 thread handler @0x6EF000 (also thread handler
	//  for methods 0x13B/0x22D/0x461; objdump): state 0 adjusts the
	//  stack by 1 word (@0x48E6A0, the tINTEGER local) then parks;
	//  states 1/2 gate PopFromStackAndSetCurrent(2) (-1 release via
	//  DecrementStackSize + PopFromCallstack, 1 plain return, 0 park);
	//  any other state releases the same way. Park tail: state 1,
	//  Sleeping set / SleepRealTime cleared (@0x48CD00 is read
	//  unconditionally -- the bit-25 guard is dead after the clear),
	//  sleep deadline -1.
	static void Handler_6EF000(ScriptThread* thread)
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
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: opacity setter helper @0x6EE9A0 (called by
	//  Local_6EF0A0 and Helper_6EF360 as (thread, &float); objdump):
	//  copies *value into a stack float and fires property setter
	//  0x28 (@0x86A6C0 CallPropertySetter) with it on the current
	//  node's params+0x04/+0x08/+0x0C/+0x10 nodes in that order.
	static void Helper_6EE9A0(ScriptThread*, float* value)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !value)
			return;
		const float v = *value;
		const int offsets[4] = {0x04, 0x08, 0x0C, 0x10};
		for (int i = 0; i < 4; ++i)
		{
			if (Node* target = ParamNode(node, offsets[i]))
				target->CallPropertySetter(0x28, &v);
		}
	}

	//  Purpose: fade local @0x6EF0A0 (the two tNUMBER locals installed
	//  by State_6EFEC0; objdump, jump table @0x6EF330 states 0..8):
	//  slot0 = rate (3.0f @0x9B3798), slot1 = current opacity. State 0
	//  AdjustStackSize(2); when params+0x14 is set slot1 starts at 0
	//  and the fade-in block runs after gate 1, otherwise slot1 starts
	//  at 1.0f and the fade-out block runs after gate 5. Fade-in
	//  (states 2/3/4 -> @0x6EF1B9): slot1 >= 1.0 releases, else
	//  slot1 = clamp(slot1 + slot0*RealTimePassed, 0, 1), fires
	//  Helper_6EE9A0, gates 2, frame-parks at state 3. Fade-out
	//  (states 6/7/8 -> @0x6EF27C): slot1 <= 0 releases, else
	//  slot1 = clamp(slot1 - slot0*RealTimePassed, 0, 1), fires
	//  Helper_6EE9A0, gates 6, frame-parks at state 7. Release drops
	//  both stack words (@0x6EF31F: StackSize -= 2) + PopFromCallstack.
	static void Local_6EF0A0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		const int state = thread->CurrentStackState();
		auto rateRef = [&]() -> float& { return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(0)); };
		auto opacityRef = [&]() -> float& { return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(1)); };

		auto releaseTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto fadeIn = [&]() {
			if (opacityRef() >= 1.0f)
			{
				releaseTail();
				return;
			}
			float v = opacityRef() + rateRef() * Scene::RealTimePassed;
			if (v < 0.0f)
				v = 0.0f;
			else if (v > 1.0f)
				v = 1.0f;
			opacityRef() = v;
			ScriptThread::CurrentScriptNode = node;
			Helper_6EE9A0(thread, &opacityRef());
			if (!GatePop(thread, 2))
				return;
			thread->SetCurrentStackState(3);
			FrameWaitTail(thread);
		};
		auto fadeOut = [&]() {
			if (opacityRef() <= 0.0f)
			{
				releaseTail();
				return;
			}
			float v = opacityRef() - rateRef() * Scene::RealTimePassed;
			if (v < 0.0f)
				v = 0.0f;
			else if (v > 1.0f)
				v = 1.0f;
			opacityRef() = v;
			ScriptThread::CurrentScriptNode = node;
			Helper_6EE9A0(thread, &opacityRef());
			if (!GatePop(thread, 6))
				return;
			thread->SetCurrentStackState(7);
			FrameWaitTail(thread);
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(2);
			rateRef() = 3.0f;
			if (ParamWord(node, 0x14) != 0)
			{
				opacityRef() = 0.0f;
				ScriptThread::CurrentScriptNode = node;
				Helper_6EE9A0(thread, &opacityRef());
				if (!GatePop(thread, 1))
					return;
				fadeIn();
				return;
			}
			opacityRef() = 1.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_6EE9A0(thread, &opacityRef());
			if (!GatePop(thread, 5))
				return;
			fadeOut();
			return;
		case 1:
			if (!GatePop(thread, 1))
				return;
			fadeIn();
			return;
		case 2:
			if (!GatePop(thread, 2))
				return;
			thread->SetCurrentStackState(3);
			FrameWaitTail(thread);
			return;
		case 3:
		case 4:
			if (!GatePop(thread, 4))
				return;
			fadeIn();
			return;
		case 5:
			if (!GatePop(thread, 5))
				return;
			fadeOut();
			return;
		case 6:
			if (!GatePop(thread, 6))
				return;
			thread->SetCurrentStackState(7);
			FrameWaitTail(thread);
			return;
		case 7:
		case 8:
			if (!GatePop(thread, 8))
				return;
			fadeOut();
			return;
		default:
			releaseTail();
			return;
		}
	}

	//  Purpose: rewind-icon layout helper @0x6EEA20 (called by
	//  State_6EF080 as (thread, nullptr); objdump): positions the
	//  icon sprite (params+0x04) at
	//  {Cache80 - Cache94 - anchor.x, anchor.y - size.y - 5, anchor.z, 0}
	//  where anchor is the GetPos of the node read from property
	//  0xE52 (@0x86A6A0) on the property-2 poll result (@0x869E80) of
	//  the Cache264 params+0x10 node, then places params+0x08 at the
	//  icon pos + {-16,-16} (32.0f * 0.5), params+0x0C at
	//  {icon.x - (sizeC.x + 6), icon.y + 7, icon.z, 0} and params+0x10
	//  at that pos + {1,1}. Uses SetPos (@0x88D6C0), GetPos
	//  (@0x483620) and GetSpriteSize (@0x5422D0) throughout.
	static void Helper_6EEA20(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const icon = ParamNode(node, 0x04);
		if (!icon)
			return;
		const float cache80 = ParamFloat(CacheScriptNode, 0x80);
		const float cache94 = ParamFloat(CacheScriptNode, 0x94);

		Vector4f size;
		((Sprite*)icon)->GetSpriteSize(size);

		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 2, pollWord);
		Node* anchorNode = nullptr;
		if (Node* pollNode = (Node*)(uintptr_t)pollWord)
		{
			uint32_t propWord = 0;
			pollNode->GetScriptEntityPropertyValue(0xE52, (uint8_t*)&propWord);
			anchorNode = (Node*)(uintptr_t)propWord;
		}
		Vector4f anchorPos;
		if (anchorNode)
			anchorNode->GetPos(anchorPos);

		icon->SetPos(Vector4f(cache80 - cache94 - anchorPos.x,
		                     anchorPos.y - size.y - 5.0f, anchorPos.z, 0.0f));

		if (Node* bg = ParamNode(node, 0x08))
		{
			Vector4f pos;
			icon->GetPos(pos);
			bg->SetPos(Vector4f(pos.x - 16.0f, pos.y - 16.0f, pos.z, 0.0f));
		}
		if (Node* tb = ParamNode(node, 0x0C))
		{
			Vector4f pos;
			icon->GetPos(pos);
			Vector4f sizeC;
			((Sprite*)tb)->GetSpriteSize(sizeC);
			tb->SetPos(Vector4f(pos.x - (sizeC.x + 6.0f), pos.y + 7.0f, pos.z, 0.0f));
		}
		if (Node* tbBg = ParamNode(node, 0x10))
		{
			if (Node* tb = ParamNode(node, 0x0C))
			{
				Vector4f pos;
				tb->GetPos(pos);
				tbBg->SetPos(Vector4f(pos.x + 1.0f, pos.y + 1.0f, pos.z, 0.0f));
			}
		}
	}

	//  Purpose: rewind-icon setup helper @0x6EF360 (called by
	//  State_6EFEA0 as (thread, &outFlag); objdump): resolves
	//  Rewind_Icon_Sprite / Rewind_Icon_BG_Sprite / Rewind_TB /
	//  Rewind_TB_BG under the current node (journals 0..3 into
	//  params+0x04/+0x08/+0x0C/+0x10, each gated on the thread
	//  callstack ref), sizes the icon {32,32,0,0} and the BG sprite
	//  to {anchorPos + iconSize}, positions them like Helper_6EEA20,
	//  enables both under CommonScriptNode, sizes Rewind_TB to
	//  {90,16,0,0}, formats the count ("%i x", list216[1] of the
	//  Common params+0x84 node's params+0x8C node's params+0x14 list,
	//  journal 4 on that node) into Rewind_TB, sets its text scale
	//  {0.66,0.66,1,0}, text colour from Common params+0x1C8 and
	//  horizontal alignment 1, positions it like Helper_6EEA20,
	//  fires setter 0x28 = 1.0 on it, copies size/pos/text/scale/
	//  colour/alignment onto Rewind_TB_BG (setter 0x28 = 1.0 there
	//  too), enables both TBs under CommonScriptNode, fires
	//  Helper_6EE9A0 with 0.0f, then journals 4, zeroes
	//  params+0x14 and sets *outFlag = 1. A set callstack ref bails
	//  to the shared epilogue after each gated segment, as native.
	//  Vector arithmetic for the BG size/pos follows the native
	//  temp-vector blocks (anchorPos + iconSize, iconPos - 16).
	static void Helper_6EF360(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		const char* names[4] = {"Rewind_Icon_Sprite", "Rewind_Icon_BG_Sprite", "Rewind_TB", "Rewind_TB_BG"};
		const int offsets[4] = {0x04, 0x08, 0x0C, 0x10};
		for (int i = 0; i < 4; ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)names[i]};
			node->FindNode_Impl(findArgs);
			node->_86B4B0((uint32_t)i);
			parameters[offsets[i] / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread && thread->HasCallStackRef())
				return;
		}

		Node* const icon = ParamNode(node, 0x04);
		Node* const bgSprite = ParamNode(node, 0x08);
		Node* const tb = ParamNode(node, 0x0C);
		Node* const tbBg = ParamNode(node, 0x10);
		if (!icon)
			return;
		const float cache80 = ParamFloat(CacheScriptNode, 0x80);
		const float cache94 = ParamFloat(CacheScriptNode, 0x94);

		((Sprite*)icon)->SetSpriteSize(Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
		Vector4f size;
		((Sprite*)icon)->GetSpriteSize(size);

		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 2, pollWord);
		Node* anchorNode = nullptr;
		if (Node* pollNode = (Node*)(uintptr_t)pollWord)
		{
			uint32_t propWord = 0;
			pollNode->GetScriptEntityPropertyValue(0xE52, (uint8_t*)&propWord);
			anchorNode = (Node*)(uintptr_t)propWord;
		}
		Vector4f anchorPos;
		if (anchorNode)
			anchorNode->GetPos(anchorPos);

		icon->SetPos(Vector4f(cache80 - cache94 - anchorPos.x,
		                     anchorPos.y - size.y - 5.0f, anchorPos.z, 0.0f));
		{
			int slot = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (bgSprite)
		{
			((Sprite*)bgSprite)->SetSpriteSize(Vector4f(anchorPos.x + size.x, anchorPos.y + size.y, anchorPos.z + size.z, 0.0f));
			Vector4f pos;
			icon->GetPos(pos);
			bgSprite->SetPos(Vector4f(pos.x - 16.0f, pos.y - 16.0f, pos.z, 0.0f));
		}
		{
			int slot = (int)parameters[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (tb)
		{
			((Sprite*)tb)->SetSpriteSize(Vector4f(90.0f, 16.0f, 0.0f, 0.0f));

			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			Node* const node8c = ParamNode(common84, 0x8C);
			uint32_t countValue = 0;
			if (node8c)
			{
				node8c->_86B4B0(4);
				const uint32_t listWord = ParamWord(node8c, 0x14);
				if (listWord)
				{
					DataType* const list216 = (DataType*)GlobalScriptsArray[216];
					const int scale = list216 ? *(const int*)((const char*)list216 + 0x24) : 0;
					const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
					const uint32_t base = mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
					if (base)
						countValue = *(const uint32_t*)(uintptr_t)(base + (uint32_t)scale * 4);
				}
			}
			char* const text = FormatCountX_485E20((int)countValue);
			((TextBox*)tb)->SetText(text);
			ReleaseFormatted(text);

			const float textScale[4] = {0.66f, 0.66f, 1.0f, 0.0f};
			((TextBox*)tb)->SetTextScale(textScale);

			ColorRGB color(0.0f, 0.0f, 0.0f, 0.0f);
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
			{
				color.r = ParamFloat(CommonScriptNode, 0x1C8);
				color.g = ParamFloat(CommonScriptNode, 0x1CC);
				color.b = ParamFloat(CommonScriptNode, 0x1D0);
			}
			((TextBox*)tb)->SetTextColor(color);
			((TextBox*)tb)->SetHorizontalAlignment((eHorizontalAlign)1);

			Vector4f pos;
			icon->GetPos(pos);
			Vector4f sizeC;
			((Sprite*)tb)->GetSpriteSize(sizeC);
			tb->SetPos(Vector4f(pos.x - (sizeC.x + 6.0f), pos.y + 7.0f, pos.z, 0.0f));

			const float one = 1.0f;
			tb->CallPropertySetter(0x28, &one);
		}
		{
			int slot = (int)parameters[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (tbBg && tb)
		{
			Vector4f sizeC;
			((Sprite*)tb)->GetSpriteSize(sizeC);
			((Sprite*)tbBg)->SetSpriteSize(Vector4f(sizeC.x, sizeC.y, sizeC.z, 0.0f));

			Vector4f pos;
			tb->GetPos(pos);
			tbBg->SetPos(Vector4f(pos.x + 1.0f, pos.y + 1.0f, pos.z, 0.0f));

			((TextBox*)tbBg)->SetText(((TextBox*)tb)->GetText());

			Vector4f scaleC;
			((TextBox*)tb)->GetTextScale(scaleC);
			((TextBox*)tbBg)->SetTextScale((const float*)&scaleC);

			ColorRGB color(0.0f, 0.0f, 0.0f, 0.0f);
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
			{
				color.r = ParamFloat(CommonScriptNode, 0x1C8);
				color.g = ParamFloat(CommonScriptNode, 0x1CC);
				color.b = ParamFloat(CommonScriptNode, 0x1D0);
			}
			((TextBox*)tbBg)->SetTextColor(color);
			((TextBox*)tbBg)->SetHorizontalAlignment(((TextBox*)tb)->GetHorizontalAlignment());

			const float one = 1.0f;
			tbBg->CallPropertySetter(0x28, &one);
		}
		{
			int slot = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread && thread->HasCallStackRef())
			return;

		float zero = 0.0f;
		ScriptThread::CurrentScriptNode = node;
		Helper_6EE9A0(thread, &zero);
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: paired state for method 0x13B (@0x6EFEA0, objdump):
	//  runs the setup Helper_6EF360 (its success-flag out slot is
	//  written but discarded here, as native), then
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_6EFEA0(ScriptThread* thread, void*)
	{
		int outFlag = 0;
		Helper_6EF360(thread, &outFlag);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6EF080, objdump):
	//  runs the layout Helper_6EEA20 with a null second argument,
	//  then DecreaseStateMessageCount.
	static void State_6EF080(ScriptThread* thread, void*)
	{
		Helper_6EEA20(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x22D (@0x6EFEC0, objdump):
	//  reads list216[1] of the Common params+0x84 node's
	//  params+0x8C node's params+0x14 list (journal 4 on that node)
	//  into local slot 0 (@0xA3B760 offset). When the value is > 1 it
	//  formats "%i x" (@0x485E20) into Rewind_TB (params+0x0C, freed
	//  via @0x4778D0), copies the text to Rewind_TB_BG (params+0x10)
	//  and enables both via Helper_62E110 under CommonScriptNode;
	//  otherwise it disables both via Helper_62E140 under
	//  CommonScriptNode. Tail: when the value is 0 and params+0x14
	//  is set, journal 4, clear params+0x14 and pair Handler_6EF000
	//  with Local_6EF0A0 via StoreMethodInformation phase 0
	//  (@0x48CE10, GlobalScriptsArray[149] @0xA3B9F8); when the value
	//  is non-zero and params+0x14 is clear, journal 4, set
	//  params+0x14 = 1 and pair the same way. Ends with
	//  DecreaseStateMessageCount; a set callstack ref bails to that
	//  tail after each gated segment, as native.
	static void State_6EFEC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* const node8c = ParamNode(common84, 0x8C);
		uint32_t countValue = 0;
		if (node8c)
		{
			node8c->_86B4B0(4);
			const uint32_t listWord = ParamWord(node8c, 0x14);
			if (listWord)
			{
				DataType* const list216 = (DataType*)GlobalScriptsArray[216];
				const int scale = list216 ? *(const int*)((const char*)list216 + 0x24) : 0;
				const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
				const uint32_t base = mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
				if (base)
					countValue = *(const uint32_t*)(uintptr_t)(base + (uint32_t)scale * 4);
			}
		}
		thread->CurrentLocalSlot(0) = (int32_t)countValue;

		if ((int32_t)countValue > 1)
		{
			if (Node* tb = ParamNode(node, 0x0C))
			{
				char* const text = FormatCountX_485E20((int32_t)countValue);
				((TextBox*)tb)->SetText(text);
				ReleaseFormatted(text);
				if (Node* tbBg = ParamNode(node, 0x10))
					((TextBox*)tbBg)->SetText(((TextBox*)tb)->GetText());
			}
			int slot = (int)parameters[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			slot = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		else
		{
			int slot = (int)parameters[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			slot = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}

		if (!thread->HasCallStackRef())
		{
			const uint32_t shown = parameters[0x14 / sizeof(uint32_t)];
			bool pairFade = false;
			if (countValue == 0)
			{
				if (shown != 0)
				{
					node->_86B4B0(4);
					parameters[0x14 / sizeof(uint32_t)] = 0;
					pairFade = true;
				}
			}
			else if (shown == 0)
			{
				node->_86B4B0(4);
				parameters[0x14 / sizeof(uint32_t)] = 1;
				pairFade = true;
			}
			if (pairFade)
			{
				thread->StoreMethodInformation(&Handler_6EF000, 0, &Local_6EF0A0,
				                               node, (Scriptbaked*)GlobalScriptsArray[149]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_power_up_rewind_icon_ctrl", "Node", false, true);
		inst->AddMember(0xee6, nullptr, 0);
		inst->AddMember(0xee7, nullptr, 0);
		inst->AddMember(0xee8, nullptr, 0);
		inst->AddMember(0xee9, nullptr, 0);
		inst->AddMember(0xeea, nullptr, 0);
		inst->SetField60(&Handler_6EF000);
		inst->AddMethod(0x13b, &Handler_6EF000, &State_6EFEA0);
		inst->AddMethod(0x22d, &Handler_6EF000, &State_6EFEC0);
		inst->AddMethod(0x461, &Handler_6EF000, &State_6EF080);
		inst->AddLocal(&Handler_6EF000, tINTEGER);
		inst->AddLocal(&Local_6EF0A0, tNUMBER);
		inst->AddLocal(&Local_6EF0A0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_power_up_rewind_icon_ctrl::Create();
