//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6E7FD0, Handler_6E5190 @0x6E5190 (field_60; methods
//    0x13B/0x461), Handler_6E5200 @0x6E5200 (method 0x2F6),
//    Handler_6E7730 @0x6E7730 (method 0x490; fade local),
//    State_6E76C0 @0x6E76C0 (0x13B), State_6E7710 @0x6E7710 (0x461),
//    State_6E7A60 @0x6E7A60 (0x490), State_6E7AA0 @0x6E7AA0 (0x2F6),
//    plus unregistered callees Helper_6E5270 @0x6E5270,
//    Helper_6E5300 @0x6E5300 and Helper_6E5E10 @0x6E5E10.
//
//  HUD pickup effect: Helper_6E5E10 runs the one-time pickup-icon
//  layout (five FindNode sprites, journals 0..4, params+0x04..0x14,
//  then list216 placeholder/property initialisation), Helper_6E5300
//  re-anchors the same sprites for screen fit, and Handler_6E7730
//  fades the five icon nodes' property 0x28 over 0.15s ticks.
//  GlobalScriptsArray[262] (@0xA3BBBC) is the install script for the
//  park/fade pair; GlobalScriptsArray[65] (@0xA3B8A8) and
//  GlobalScriptsArray[216] (@0xA3BB04) supply list strides.
//  Null guards are port-side; native dereferences directly.
class HUD_pickup_effect : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: read a float parameter word at a node's parameters
	//  byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script
	//  (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, (unsigned int)propertyId, (int*)&out);
	}

	//  Purpose: frame-wait tail (native @0x6E7A16 block): wait on
	//  Scene::TotalFrames + 1 (@A3DCE4) when scene-time synced,
	//  else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when CommonScriptNode params+0x88 is set or target null;
	//  else SetFlags(flags & 0xFFE) on the target.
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when target equals CurrentScriptNode params+0x84, params+0x88
	//  != 0, or target null; else SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: indexed word of a pointer list reached through two
	//  [x+4] indirections from src, stride from the given global
	//  list object's +0x24 word (native [[src+4]+4][stride*index]
	//  pattern, HUD_reward_power_up List65PtrElement precedent).
	static uint32_t ListPtrWord(Node* src, int index, int globalIndex)
	{
		if (!src || !GlobalScriptsArray[globalIndex])
			return 0;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[globalIndex];
		const uint32_t stride = listObject[0x24 / sizeof(uint32_t)];
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)((const char*)src + 4);
		if (!p1)
			return 0;
		const uint32_t* const base = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		return base ? base[stride * (uint32_t)index] : 0;
	}

	//  Purpose: push one zero placeholder onto a list216 list word
	//  (native PerformOperation(9) vtable call @0x6E6FCC shape;
	//  character_goodie_ctrl op9 pointer-array convention).
	static void List216PushZero(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (!listType)
			return;
		uint32_t zero = 0;
		int* pp[2] = { (int*)&zero, (int*)&listWord };
		listType->PerformOperation(9, pp);
	}

	//  Purpose: assign one element of a list216 list word (native
	//  PerformOperation(11, {idx, val, list}) shape;
	//  character_goodie_ctrl op11 pointer-array convention).
	static void List216Assign(int idx, int val, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (!listType)
			return;
		int* pp[3] = { &idx, &val, (int*)&listWord };
		listType->PerformOperation(11, pp);
	}

	//  Purpose: fade-reset helper @0x6E5270 (called by
	//  Handler_6E7730 / State_6E7A60 as (thread, 0); objdump):
	//  CallPropertySetter(0x28, 0.0f) (@0x86A6C0) on the current
	//  node's params+0x04/+0x0C/+0x08/+0x10/+0x14 nodes, in that
	//  order.
	static void Helper_6E5270(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		const float zero = 0.0f;
		const int offsets[5] = { 0x04, 0x0C, 0x08, 0x10, 0x14 };
		for (int i = 0; i < 5; ++i)
		{
			if (Node* target = ParamNode(node, offsets[i]))
				target->CallPropertySetter(0x28, &zero);
		}
	}

	//  Purpose: re-anchor helper @0x6E5300 (called by State_6E7710
	//  as (thread, 0); objdump/REA): polls the Cache params+0x264
	//  -> +0x10 node's properties 0 and 0x15 and repositions
	//  params+0x04 at {(Cache+0x80-Cache+0x94)-75-size.x*0.5,
	//  poll15+10}; polls 0/0xD (GetPos on the 0xD node) and 0/0x15
	//  again, journals 6, stores params+0x24/+0x28/+0x2C =
	//  {pos.x, poll15+10, 0}, centres params+0x0C on it (minus
	//  (size-params+0x18/+0x1C)*0.5, z-1), journals 8, stores
	//  params+0x3C/+0x40/+0x44 = {pos.x+(params+0x18-params+0x30)
	//  *0.5, pos.y+(params+0x1C-params+0x34)*0.5, 1}, positions
	//  params+0x08 at that minus {24,24}, params+0x10 at
	//  {(Cache+0x80-Cache+0x94)-size.x, size.y(C)+posC.y-10} and
	//  params+0x14 at params+0x10 pos + {1,1}.
	static void Helper_6E5300(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		Node* const chainNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);

		Node* const sprite4 = ParamNode(node, 0x04);
		Vector4f size4;
		if (sprite4)
			((Sprite*)sprite4)->GetSpriteSize(size4);
		uint32_t pollNodeWord = 0, poll15Word = 0;
		PollWord_869E80(chainNode, 0, pollNodeWord);
		PollWord_869E80((Node*)(uintptr_t)pollNodeWord, 0x15, poll15Word);
		const float cache80 = ParamFloat(CacheScriptNode, 0x80);
		const float cache94 = ParamFloat(CacheScriptNode, 0x94);
		const float poll15 = *reinterpret_cast<const float*>(&poll15Word);
		if (sprite4)
			sprite4->SetPos(Vector4f((cache80 - cache94) - 75.0f - size4.x * 0.5f, poll15 + 10.0f, 0.0f, 0.0f));

		uint32_t poll0Word = 0, pollDWord = 0;
		PollWord_869E80(chainNode, 0, poll0Word);
		PollWord_869E80((Node*)(uintptr_t)poll0Word, 0xD, pollDWord);
		Vector4f posD;
		if (Node* posNode = (Node*)(uintptr_t)pollDWord)
			posNode->GetPos(posD);
		uint32_t poll0bWord = 0, poll15bWord = 0;
		PollWord_869E80(chainNode, 0, poll0bWord);
		PollWord_869E80((Node*)(uintptr_t)poll0bWord, 0x15, poll15bWord);
		node->_86B4B0(6);
		const float poll15b = *reinterpret_cast<const float*>(&poll15bWord);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = posD.x;
		*(float*)&parameters[0x28 / sizeof(uint32_t)] = poll15b + 10.0f;
		parameters[0x2C / sizeof(uint32_t)] = 0;

		Vector4f sizeC1, sizeC2;
		Node* const spriteC = ParamNode(node, 0x0C);
		if (spriteC)
		{
			((Sprite*)spriteC)->GetSpriteSize(sizeC1);
			((Sprite*)spriteC)->GetSpriteSize(sizeC2);
			spriteC->SetPos(Vector4f(
				ParamFloat(node, 0x24) - (sizeC1.x - ParamFloat(node, 0x18)) * 0.5f,
				ParamFloat(node, 0x28) - (sizeC2.y - ParamFloat(node, 0x1C)) * 0.5f,
				ParamFloat(node, 0x2C) - 1.0f, 0.0f));
		}
		node->_86B4B0(8);
		*(float*)&parameters[0x3C / sizeof(uint32_t)] =
			ParamFloat(node, 0x24) + (ParamFloat(node, 0x18) - ParamFloat(node, 0x30)) * 0.5f;
		*(float*)&parameters[0x40 / sizeof(uint32_t)] =
			ParamFloat(node, 0x28) + (ParamFloat(node, 0x1C) - ParamFloat(node, 0x34)) * 0.5f;
		*(float*)&parameters[0x44 / sizeof(uint32_t)] = ParamFloat(node, 0x2C) + 1.0f;

		if (Node* sprite8 = ParamNode(node, 0x08))
			sprite8->SetPos(Vector4f(ParamFloat(node, 0x3C) - 24.0f, ParamFloat(node, 0x40) - 24.0f,
			                         ParamFloat(node, 0x44), 0.0f));

		Vector4f size10, posC, sizeC3;
		Node* const sprite10 = ParamNode(node, 0x10);
		if (sprite10)
			((Sprite*)sprite10)->GetSpriteSize(size10);
		if (spriteC)
		{
			spriteC->GetPos(posC);
			((Sprite*)spriteC)->GetSpriteSize(sizeC3);
		}
		if (sprite10)
			sprite10->SetPos(Vector4f((cache80 - cache94) - size10.x, sizeC3.y + posC.y - 10.0f, 0.0f, 0.0f));

		Vector4f pos10;
		if (sprite10)
			sprite10->GetPos(pos10);
		if (Node* sprite14 = ParamNode(node, 0x14))
			sprite14->SetPos(Vector4f(pos10.x + 1.0f, pos10.y + 1.0f, pos10.z, 0.0f));
	}

	//  Purpose: pickup setup helper @0x6E5E10 (called by
	//  State_6E76C0 as (thread, &outFlag); objdump/REA):
	//  FindNode "Pickup_Icon_sprite"/"Goodie_Icon_BG_sprite"/
	//  "Weapon_Icon_BG_sprite"/"Pickup_Description_TB"/
	//  "Pickup_Description_TB_BG" under the current node
	//  (journals 0..4 -> params+0x04/+0x08/+0x0C/+0x10/+0x14,
	//  gated on the thread callstack ref after each); sizes
	//  params+0x04 to {32,32}, re-anchors it like Helper_6E5300,
	//  colours params+0x08 (SetColorRGB1..4 @0x8F4000..) from
	//  Common params+0x1C8, runs Helper_6E5270, enables
	//  params+0x04 and params+0x10 via Helper_62E110 under
	//  CommonScriptNode; journals 5, seeds params+0x18=128,
	//  +0x1C=64, +0x20=0, sizes params+0x0C to {170,110} and
	//  re-anchors it (journal 6/8, params+0x24..+0x44 as in
	//  Helper_6E5300); sizes params+0x08 to {96,96} at
	//  params+0x3C-24, params+0x10 to {135,35} with text scale
	//  {0.66,0.66,1}, colour from Common +0x1C8 and centre
	//  alignment, repositions params+0x10, and TriggerScript
	//  (0x48, 0xD3, Cache params+0x2DC) (@0x86A2B0) on it; copies
	//  size/text-scale to params+0x14, zeroes its colour via
	//  tBuiltin GetZeroVector (@0x487F70), centre-aligns it,
	//  offsets it by {1,1} and TriggerScripts it the same way.
	//  Tail: list216 pushes/assignments on params+0x48 (journal
	//  9, Common+0x16C placeholders, props
	//  C9/C8/CA/CB/CD/CC/CE/CF/D0/D1/D4/D5/D6/D2/D3 at indices
	//  0/1/2/3/4/5/6/7/8/9/0xB/0xC/0xD/0x12/0x13), params+0x4C
	//  (journal 0xA, Common+0x170 placeholders, props
	//  D7/D8/DA/D9/DB at 0..4) and params+0x50 (journal 0xB,
	//  Common+0x1A0 placeholders, props
	//  E1/DD/DE/DF/E0/E2/E3/E4/E5/E6/E7 at 7/8/9/10/0xB/0xC/0xD/
	//  0xE/0xF/0x10/0x11); *outFlag = 1. CurrentScriptNode is
	//  restored to this node before Helper_6E5270.
	static void Helper_6E5E10(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		struct FindStep { const char* name; int offset; int journal; };
		const FindStep steps[5] = {
			{ "Pickup_Icon_sprite", 0x04, 0 },
			{ "Goodie_Icon_BG_sprite", 0x08, 1 },
			{ "Weapon_Icon_BG_sprite", 0x0C, 2 },
			{ "Pickup_Description_TB", 0x10, 3 },
			{ "Pickup_Description_TB_BG", 0x14, 4 },
		};
		for (int i = 0; i < 5; ++i)
		{
			int findArgs[2] = { 0, (int)(uintptr_t)steps[i].name };
			node->FindNode_Impl(findArgs);
			node->_86B4B0(steps[i].journal);
			parameters[steps[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread && thread->HasCallStackRef())
				return;
		}

		Node* const chainNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		Node* const sprite4 = ParamNode(node, 0x04);
		if (sprite4)
			((Sprite*)sprite4)->SetSpriteSize(Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
		Vector4f size4;
		if (sprite4)
			((Sprite*)sprite4)->GetSpriteSize(size4);
		uint32_t pollNodeWord = 0, poll15Word = 0;
		PollWord_869E80(chainNode, 0, pollNodeWord);
		PollWord_869E80((Node*)(uintptr_t)pollNodeWord, 0x15, poll15Word);
		const float cache80 = ParamFloat(CacheScriptNode, 0x80);
		const float cache94 = ParamFloat(CacheScriptNode, 0x94);
		const float poll15 = *reinterpret_cast<const float*>(&poll15Word);
		if (sprite4)
			sprite4->SetPos(Vector4f((cache80 - cache94) - 75.0f - size4.x * 0.5f, poll15 + 10.0f, 0.0f, 0.0f));

		if (Node* sprite8 = ParamNode(node, 0x08))
		{
			const ColorRGB commonColor(ParamFloat(CommonScriptNode, 0x1C8),
			                           ParamFloat(CommonScriptNode, 0x1CC),
			                           ParamFloat(CommonScriptNode, 0x1D0), 0.0f);
			((Sprite*)sprite8)->SetColorRGB1(commonColor);
			((Sprite*)sprite8)->SetColorRGB2(commonColor);
			((Sprite*)sprite8)->SetColorRGB3(commonColor);
			((Sprite*)sprite8)->SetColorRGB4(commonColor);
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_6E5270(thread, nullptr);
		{
			int slot = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		if (thread && thread->HasCallStackRef())
			return;
		{
			int slot = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(5);
		*(float*)&parameters[0x18 / sizeof(uint32_t)] = 128.0f;
		*(float*)&parameters[0x1C / sizeof(uint32_t)] = 64.0f;
		parameters[0x20 / sizeof(uint32_t)] = 0;
		Node* const spriteC = ParamNode(node, 0x0C);
		if (spriteC)
			((Sprite*)spriteC)->SetSpriteSize(Vector4f(170.0f, 110.0f, 0.0f, 0.0f));

		uint32_t poll0Word = 0, pollDWord = 0;
		PollWord_869E80(chainNode, 0, poll0Word);
		PollWord_869E80((Node*)(uintptr_t)poll0Word, 0xD, pollDWord);
		Vector4f posD;
		if (Node* posNode = (Node*)(uintptr_t)pollDWord)
			posNode->GetPos(posD);
		uint32_t poll0bWord = 0, poll15bWord = 0;
		PollWord_869E80(chainNode, 0, poll0bWord);
		PollWord_869E80((Node*)(uintptr_t)poll0bWord, 0x15, poll15bWord);
		node->_86B4B0(6);
		const float poll15b = *reinterpret_cast<const float*>(&poll15bWord);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = posD.x;
		*(float*)&parameters[0x28 / sizeof(uint32_t)] = poll15b + 10.0f;
		parameters[0x2C / sizeof(uint32_t)] = 0;

		Vector4f sizeC1, sizeC2;
		if (spriteC)
		{
			((Sprite*)spriteC)->GetSpriteSize(sizeC1);
			((Sprite*)spriteC)->GetSpriteSize(sizeC2);
			spriteC->SetPos(Vector4f(
				ParamFloat(node, 0x24) - (sizeC1.x - ParamFloat(node, 0x18)) * 0.5f,
				ParamFloat(node, 0x28) - (sizeC2.y - ParamFloat(node, 0x1C)) * 0.5f,
				ParamFloat(node, 0x2C) - 1.0f, 0.0f));
		}
		node->_86B4B0(7);
		*(float*)&parameters[0x30 / sizeof(uint32_t)] = 48.0f;
		*(float*)&parameters[0x34 / sizeof(uint32_t)] = 48.0f;
		parameters[0x38 / sizeof(uint32_t)] = 0;
		node->_86B4B0(8);
		*(float*)&parameters[0x3C / sizeof(uint32_t)] =
			ParamFloat(node, 0x24) + (ParamFloat(node, 0x18) - ParamFloat(node, 0x30)) * 0.5f;
		*(float*)&parameters[0x40 / sizeof(uint32_t)] =
			ParamFloat(node, 0x28) + (ParamFloat(node, 0x1C) - ParamFloat(node, 0x34)) * 0.5f;
		*(float*)&parameters[0x44 / sizeof(uint32_t)] = ParamFloat(node, 0x2C) + 1.0f;

		if (Node* sprite8 = ParamNode(node, 0x08))
		{
			((Sprite*)sprite8)->SetSpriteSize(Vector4f(96.0f, 96.0f, 0.0f, 0.0f));
			sprite8->SetPos(Vector4f(ParamFloat(node, 0x3C) - 24.0f, ParamFloat(node, 0x40) - 24.0f,
			                         ParamFloat(node, 0x44), 0.0f));
		}

		Node* const sprite10 = ParamNode(node, 0x10);
		if (sprite10)
		{
			((Sprite*)sprite10)->SetSpriteSize(Vector4f(135.0f, 35.0f, 0.0f, 0.0f));
			const float textScale[4] = { 0.66f, 0.66f, 1.0f, 0.0f };
			((TextBox*)sprite10)->SetTextScale(textScale);
			const ColorRGB commonColor(ParamFloat(CommonScriptNode, 0x1C8),
			                           ParamFloat(CommonScriptNode, 0x1CC),
			                           ParamFloat(CommonScriptNode, 0x1D0), 0.0f);
			((TextBox*)sprite10)->SetTextColor(commonColor);
			((TextBox*)sprite10)->SetHorizontalAlignment((eHorizontalAlign)2);
		}

		Vector4f size10, posC, sizeC3;
		if (sprite10)
			((Sprite*)sprite10)->GetSpriteSize(size10);
		if (spriteC)
		{
			spriteC->GetPos(posC);
			((Sprite*)spriteC)->GetSpriteSize(sizeC3);
		}
		if (sprite10)
			sprite10->SetPos(Vector4f((cache80 - cache94) - size10.x, sizeC3.y + posC.y - 10.0f, 0.0f, 0.0f));

		const uint32_t triggerWord = ParamWord(CacheScriptNode, 0x2DC);
		if (sprite10)
			sprite10->TriggerScript(0x48, 0xD3, (const uint8_t*)&triggerWord);
		if (thread && thread->HasCallStackRef())
			return;

		if (sprite10)
		{
			Vector4f ownSize;
			((Sprite*)sprite10)->GetSpriteSize(ownSize);
			if (Node* sprite14 = ParamNode(node, 0x14))
				((Sprite*)sprite14)->SetSpriteSize(Vector4f(ownSize.x, ownSize.y, ownSize.z, 0.0f));
			Vector4f ownScale;
			((TextBox*)sprite10)->GetTextScale(ownScale);
			if (Node* sprite14 = ParamNode(node, 0x14))
				((TextBox*)sprite14)->SetTextScale((const float*)&ownScale);
		}
		if (Node* sprite14 = ParamNode(node, 0x14))
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			((TextBox*)sprite14)->SetTextColor(ColorRGB(zeroVec.x, zeroVec.y, zeroVec.z, 0.0f));
			((TextBox*)sprite14)->SetHorizontalAlignment((eHorizontalAlign)2);
		}
		Vector4f pos10;
		if (sprite10)
			sprite10->GetPos(pos10);
		if (Node* sprite14 = ParamNode(node, 0x14))
			sprite14->SetPos(Vector4f(pos10.x + 1.0f, pos10.y + 1.0f, pos10.z, 0.0f));
		if (Node* sprite14 = ParamNode(node, 0x14))
			sprite14->TriggerScript(0x48, 0xD3, (const uint8_t*)&triggerWord);
		if (thread && thread->HasCallStackRef())
			return;

		struct ListBlock { int offset; int journal; int commonOffset; };
		const ListBlock blocks[3] = {
			{ 0x48, 9, 0x16C }, { 0x4C, 0xA, 0x170 }, { 0x50, 0xB, 0x1A0 },
		};
		for (int b = 0; b < 3; ++b)
		{
			const int count = (int)ParamWord(CommonScriptNode, blocks[b].commonOffset);
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(blocks[b].journal);
				List216PushZero(parameters[blocks[b].offset / sizeof(uint32_t)]);
			}
		}
		struct Assign { int offset; int journal; int idx; int val; };
		const Assign assigns[] = {
			{ 0x48, 9, 0, 0xC9 }, { 0x48, 9, 1, 0xC8 }, { 0x48, 9, 2, 0xCA },
			{ 0x48, 9, 3, 0xCB }, { 0x48, 9, 4, 0xCD }, { 0x48, 9, 5, 0xCC },
			{ 0x48, 9, 6, 0xCE }, { 0x48, 9, 7, 0xCF }, { 0x48, 9, 8, 0xD0 },
			{ 0x48, 9, 9, 0xD1 }, { 0x48, 9, 0xB, 0xD4 }, { 0x48, 9, 0xC, 0xD5 },
			{ 0x48, 9, 0xD, 0xD6 }, { 0x48, 9, 0x12, 0xD2 }, { 0x48, 9, 0x13, 0xD3 },
			{ 0x4C, 0xA, 0, 0xD7 }, { 0x4C, 0xA, 1, 0xD8 }, { 0x4C, 0xA, 2, 0xDA },
			{ 0x4C, 0xA, 3, 0xD9 }, { 0x4C, 0xA, 4, 0xDB },
			{ 0x50, 0xB, 7, 0xE1 }, { 0x50, 0xB, 8, 0xDD }, { 0x50, 0xB, 9, 0xDE },
			{ 0x50, 0xB, 10, 0xDF }, { 0x50, 0xB, 0xB, 0xE0 }, { 0x50, 0xB, 0xC, 0xE2 },
			{ 0x50, 0xB, 0xD, 0xE3 }, { 0x50, 0xB, 0xE, 0xE4 }, { 0x50, 0xB, 0xF, 0xE5 },
			{ 0x50, 0xB, 0x10, 0xE6 }, { 0x50, 0xB, 0x11, 0xE7 },
		};
		for (const Assign& a : assigns)
		{
			node->_86B4B0(a.journal);
			List216Assign(a.idx, a.val, parameters[a.offset / sizeof(uint32_t)]);
		}

		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: park thread handler @0x6E5190 (field_60; thread
	//  handler for methods 0x13B/0x461; objdump): state 0 falls into
	//  the park epilogue, states 1/2 gate PopFromStackAndSetCurrent(2)
	//  when a saved callstack ref exists (-1 releases via
	//  PopFromCallstack @0x48E470, 1 returns), any other state
	//  releases. Epilogue: state 1, Sleeping set / SleepRealTime
	//  cleared, GetSceneTime read, sleep deadline -1.
	static void Handler_6E5190(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: park thread handler @0x6E5200 (thread handler for
	//  method 0x2F6; objdump): byte-identical park shape to
	//  Handler_6E5190 with its own addresses.
	static void Handler_6E5200(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: fade thread handler @0x6E7730 (thread handler for
	//  method 0x490; 4 locals, jump table @0x6E7A3C states 0..8;
	//  objdump): slot0/1/2/3 = timer/tick(0.15)/delay(0.75)/ratio.
	//  State 0 AdjustStackSize(4) and seeds the slots, then the
	//  common tail: if slot1 < slot0, state 3 + SetSleepTime(slot2,
	//  false) (@0x48F2E0) and return; else slot0 += RealTimePassed,
	//  ratio = clamp01(slot0/slot1) published via
	//  CallPropertySetter(0x28) (@0x86A6C0) to params+0x04/+0x0C/
	//  +0x08/+0x10/+0x14, state 1 + frame wait. States 1/2 gate(2)
	//  into the tail, 3/4 gate(4) with slot0 = slot1 into the exit
	//  check, 5/6 gate(6) into the exit check; exit check: slot0
	//  < 0 runs Helper_6E5270 then gate(7), installs
	//  (Handler_6E7730, nullptr) phase -1 (@0x48CDF0) and gate(8)
	//  into release; else slot0 -= RealTimePassed, publish ratio,
	//  state 5 + frame wait. Release drops 4 stack words.
	static void Handler_6E7730(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		auto slotF = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(idx));
		};
		auto releaseTail = [&]() {
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  Returns false when the caller must stop (gate 1 plain
		//  return, gate -1 released into releaseTail).
		auto gate = [&](const int words) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				releaseTail();
				return false;
			}
			return result != 1;
		};
		const int offsets[5] = { 0x04, 0x0C, 0x08, 0x10, 0x14 };
		auto publish = [&]() {
			const float ratio = slotF(3);
			for (int i = 0; i < 5; ++i)
			{
				if (Node* target = (Node*)(uintptr_t)parameters[offsets[i] / sizeof(uint32_t)])
					target->CallPropertySetter(0x28, &ratio);
			}
		};
		auto commonTail = [&]() {
			if (slotF(1) < slotF(0))
			{
				thread->SetCurrentStackState(3);
				thread->SetSleepTime(slotF(2), false);
				return;
			}
			slotF(0) = slotF(0) + Scene::RealTimePassed;
			float ratio = slotF(0) / slotF(1);
			if (ratio < 0.0f)
				ratio = 0.0f;
			else if (ratio > 1.0f)
				ratio = 1.0f;
			slotF(3) = ratio;
			publish();
			thread->SetCurrentStackState(1);
			FrameWaitTail(thread);
		};
		auto exitCheck = [&]() -> bool {
			if (slotF(0) < 0.0f)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_6E5270(thread, nullptr);
				if (!gate(7))
					return false;
				thread->StoreMethodInformation(&Handler_6E7730, -1, nullptr, node, nullptr);
				if (!gate(8))
					return false;
				releaseTail();
				return false;
			}
			slotF(0) = slotF(0) - Scene::RealTimePassed;
			float ratio = slotF(0) / slotF(1);
			if (ratio < 0.0f)
				ratio = 0.0f;
			else if (ratio > 1.0f)
				ratio = 1.0f;
			slotF(3) = ratio;
			publish();
			thread->SetCurrentStackState(5);
			FrameWaitTail(thread);
			return true;
		};

		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(4);
			slotF(1) = 0.15f;
			slotF(2) = 0.75f;
			slotF(0) = 0.0f;
			commonTail();
			return;
		case 1:
		case 2:
			if (!gate(2))
				return;
			commonTail();
			return;
		case 3:
		case 4:
			if (!gate(4))
				return;
			slotF(0) = slotF(1);
			exitCheck();
			return;
		case 5:
		case 6:
			if (!gate(6))
				return;
			exitCheck();
			return;
		case 7:
			if (!gate(7))
				return;
			thread->StoreMethodInformation(&Handler_6E7730, -1, nullptr, node, nullptr);
			if (!gate(8))
				return;
			releaseTail();
			return;
		case 8:
			if (!gate(8))
				return;
			releaseTail();
			return;
		default:
			releaseTail();
			return;
		}
	}

	//  Purpose: paired state for method 0x13B (@0x6E76C0, objdump):
	//  runs Helper_6E5E10 (thread, &outFlag); when the flag is set,
	//  pairs Handler_6E5190 with Handler_6E5200 via
	//  StoreMethodInformation phase 0 (@0x48CE10,
	//  GlobalScriptsArray[262] @0xA3BBBC) on the entry node; tail
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_6E76C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Helper_6E5E10(thread, &outFlag);
		if (outFlag != 0)
		{
			thread->StoreMethodInformation(&Handler_6E5190, 0, &Handler_6E5200,
			                               node, (Scriptbaked*)GlobalScriptsArray[262]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6E7710, objdump):
	//  runs Helper_6E5300 (thread, 0), then Decrease tail.
	static void State_6E7710(ScriptThread* thread, void*)
	{
		Helper_6E5300(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x490 (@0x6E7A60, objdump):
	//  runs Helper_6E5270 (thread, 0); when no saved callstack ref
	//  remains, installs (Handler_6E7730, nullptr) phase -1
	//  (@0x48CDF0, null script) on the entry node; tail Decrease.
	static void State_6E7A60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_6E5270(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_6E7730, -1, nullptr, node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2F6 (@0x6E7AA0,
	//  objdump/REA): disables params+0x08/+0x0C via Helper_62E140
	//  under CommonScriptNode (gated each). Source node is
	//  args[0]; HasPropertyId(Cache params+0xCC) (@0x86A130) on it
	//  selects the branch: false -> poll prop 1 must be 7..0x11,
	//  Cache journal 0x13F, poll 1, TriggerGlobalScript(0xD0,
	//  list65 element of Cache+0x57C) (@0x86A340) on params+0x04,
	//  gated, sizes/positions params+0x04 from params+0x30..+0x38/
	//  +0x3C..+0x44, Helper_62E110(params+0x08) /
	//  Helper_62E140(params+0x0C) under Common (gated), journal
	//  0xB, poll 1, SetTextSlotIndex (@0x60FA50) of the list216
	//  element of params+0x50 on params+0x10 and the extracted
	//  sign field of params+0x10+0xD8 (((w<<5)>>21)) on
	//  params+0x14. True with poll 1 == 0xE: Cache journal 0x13D,
	//  poll 2, TriggerGlobalScript 0xD0 (Cache+0x574 element) on
	//  params+0x04, gated, journal 10, poll 2, list216 element of
	//  params+0x4C; otherwise Cache journal 0x13B, poll 1,
	//  TriggerGlobalScript 0xD0 (Cache+0x56C element), gated,
	//  journal 9, poll 1, list216 element of params+0x48. Shared
	//  tail: SetTextSlotIndex(element) on params+0x10,
	//  SetTextSlotIndex(extracted) on params+0x14, sizes/
	//  positions params+0x04 from params+0x18..+0x20/+0x24..+0x2C,
	//  Helper_62E110(params+0x0C) / Helper_62E140(params+0x08)
	//  under Common (gated). Installs (Handler_6E5200,
	//  Handler_6E7730) phase 0 against GlobalScriptsArray[262]
	//  when reached; every gated exit lands on the Decrease tail.
	static void State_6E7AA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		Node* const source = args ? (Node*)(uintptr_t)*reinterpret_cast<const uint32_t*>(args) : nullptr;

		auto gatedDisable = [&](int offset) -> bool {
			int slot = (int)parameters[offset / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			return !thread->HasCallStackRef();
		};
		auto gatedEnable = [&](int offset) -> bool {
			int slot = (int)parameters[offset / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			return !thread->HasCallStackRef();
		};
		auto extractedIndex = [&]() -> int {
			Node* const textNode = ParamNode(node, 0x10);
			const int32_t word = textNode ? (int32_t)*(const uint32_t*)((const char*)textNode + 0xD8) : 0;
			return (int)((word << 5) >> 21);
		};

		if (!gatedDisable(0x08))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (!gatedDisable(0x0C))
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
		if (source)
			source->HasPropertyId(ga);
		const bool hasProperty = ga[0] != 0;

		if (!hasProperty)
		{
			uint32_t pollWord = 0;
			PollWord_869E80(source, 1, pollWord);
			if ((int)pollWord < 7)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			PollWord_869E80(source, 1, pollWord);
			if ((int)pollWord > 0x11)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x13F);
			PollWord_869E80(source, 1, pollWord);
			const uint32_t element = ListPtrWord(ParamNode(CacheScriptNode, 0x57C), (int)pollWord, 65);
			uint32_t elementWord = element;
			if (Node* sprite = ParamNode(node, 0x04))
				sprite->TriggerGlobalScript(0xD0, &elementWord);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (Node* sprite = ParamNode(node, 0x04))
			{
				((Sprite*)sprite)->SetSpriteSize(Vector4f(ParamFloat(node, 0x30), ParamFloat(node, 0x34),
				                                       ParamFloat(node, 0x38), 0.0f));
				sprite->SetPos(Vector4f(ParamFloat(node, 0x3C), ParamFloat(node, 0x40),
				                        ParamFloat(node, 0x44), 0.0f));
			}
			if (!gatedEnable(0x08))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (!gatedDisable(0x0C))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(0xB);
			PollWord_869E80(source, 1, pollWord);
			const uint32_t textIndex = ListPtrWord(ParamNode(node, 0x50), (int)pollWord, 216);
			if (Node* textNode = ParamNode(node, 0x10))
				((TextBox*)textNode)->SetTextSlotIndex((int)textIndex);
			if (Node* textNode = ParamNode(node, 0x14))
				((TextBox*)textNode)->SetTextSlotIndex(extractedIndex());
		}
		else
		{
			uint32_t pollWord = 0, element2 = 0;
			PollWord_869E80(source, 1, pollWord);
			if ((int)pollWord == 0xE)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x13D);
				uint32_t poll2 = 0;
				PollWord_869E80(source, 2, poll2);
				const uint32_t element = ListPtrWord(ParamNode(CacheScriptNode, 0x574), (int)poll2, 65);
				uint32_t elementWord = element;
				if (Node* sprite = ParamNode(node, 0x04))
					sprite->TriggerGlobalScript(0xD0, &elementWord);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(10);
				PollWord_869E80(source, 2, pollWord);
				element2 = ListPtrWord(ParamNode(node, 0x4C), (int)pollWord, 216);
			}
			else
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x13B);
				PollWord_869E80(source, 1, pollWord);
				const uint32_t element = ListPtrWord(ParamNode(CacheScriptNode, 0x56C), (int)pollWord, 65);
				uint32_t elementWord = element;
				if (Node* sprite = ParamNode(node, 0x04))
					sprite->TriggerGlobalScript(0xD0, &elementWord);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(9);
				PollWord_869E80(source, 1, pollWord);
				element2 = ListPtrWord(ParamNode(node, 0x48), (int)pollWord, 216);
				if (Node* textNode = ParamNode(node, 0x10))
					((TextBox*)textNode)->SetTextSlotIndex((int)element2);
			}
			if (Node* textNode = ParamNode(node, 0x10))
				((TextBox*)textNode)->SetTextSlotIndex((int)element2);
			if (Node* textNode = ParamNode(node, 0x14))
				((TextBox*)textNode)->SetTextSlotIndex(extractedIndex());
			if (Node* sprite = ParamNode(node, 0x04))
			{
				((Sprite*)sprite)->SetSpriteSize(Vector4f(ParamFloat(node, 0x18), ParamFloat(node, 0x1C),
				                                       ParamFloat(node, 0x20), 0.0f));
				sprite->SetPos(Vector4f(ParamFloat(node, 0x24), ParamFloat(node, 0x28),
				                        ParamFloat(node, 0x2C), 0.0f));
			}
			if (!gatedEnable(0x0C))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (!gatedDisable(0x08))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_6E5200, 0, &Handler_6E7730,
		                               node, (Scriptbaked*)GlobalScriptsArray[262]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_pickup_effect", "Node", false, true);
		inst->AddMember(0xf12, nullptr, 0);
		inst->AddMember(0xf13, nullptr, 0);
		inst->AddMember(0xf14, nullptr, 0);
		inst->AddMember(0xf15, nullptr, 0);
		inst->AddMember(0xf16, nullptr, 0);
		inst->AddMember(0xf17, nullptr, 0);
		inst->AddMember(0xf18, nullptr, 0);
		inst->AddMember(0xf19, nullptr, 0);
		inst->AddMember(0xf1a, nullptr, 0);
		inst->AddMember(0xf1b, nullptr, 0);
		inst->AddMember(0xf1c, nullptr, 0);
		inst->AddMember(0xf1d, nullptr, 0);
		inst->SetField60(&Handler_6E5190);
		inst->AddMethod(0x13b, &Handler_6E5190, &State_6E76C0);
		inst->AddMethod(0x2f6, &Handler_6E5200, &State_6E7AA0);
		inst->AddMethod(0x461, &Handler_6E5190, &State_6E7710);
		inst->AddMethod(0x490, &Handler_6E7730, &State_6E7A60);
		inst->AddLocal(&Handler_6E5190, nullptr);
		inst->AddLocal(&Handler_6E5200, nullptr);
		inst->AddLocal(&Handler_6E7730, tNUMBER);
		inst->AddLocal(&Handler_6E7730, tNUMBER);
		inst->AddLocal(&Handler_6E7730, tNUMBER);
		inst->AddLocal(&Handler_6E7730, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_pickup_effect::Create();
