//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6401F0, Handler_6385A0 @0x6385A0 (field_60; methods
//    0x13A/0x13D/0x1B0/0x1B1), Handler_6384A0 @0x6384A0 (0x11E),
//    Handler_63EAC0 @0x63EAC0 (0xC9/0x178/0x185/0x1AF/0x1B1../0x1B4),
//    Local_63FF90 @0x63FF90, and unregistered helpers
//    Helper_6384F0 @0x6384F0, Helper_63D230 @0x63D230,
//    Helper_63D340 @0x63D340, Helper_63E360 @0x63E360.
//    GlobalScriptsArray[286] (@0xA3BC1C) is the baked script the
//    method pairs are installed against.
//
//  Damage controller (Node): owns the damage-entry list at
//  params+0x18 (type 253 structs built by Helper_63D340), integrates
//  their timers/orientations every frame (Handler_63EAC0 +
//  State_6398C0), registers the car-part nodes (Helper_63E360) and
//  applies the mode-4 impulse when an entry is hit (State_638940).
//  Entry struct (type 273): +0x00 node, +0x04 pos vec3, +0x10 quat,
//  +0x20 timer rate, +0x24 timer, +0x28 timer max, +0x2C mask,
//  +0x30 mode, +0x34 spin dir, +0x38 hit count. Null guards are
//  port-side (native dereferences directly).

class damage_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: read one entity property (@0x86A6A0) on a node.
	static void GetProp_86A6A0(Node* node, const int propertyId, uint32_t* out)
	{
		if (out)
			*out = 0;
		if (node && out)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)out);
	}

	//  Purpose: send one script (@0x869E60) to a node (character_
	//  combat_ctrl SendScript_869E60 copy).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: element word of a list handle through the checked ListType
	//  accessor (port lists use ListType::ListStorage, not the native header).
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || !type || type->TypeId != DataType::TYPE_LIST || index < 0)
			return 0;
		return static_cast<ListType*>(type)->ReadElementWord(listHandle, index);
	}

	//  Purpose: element count of a list handle through ListType op 5.
	static int ListCount(const uint32_t listHandle, DataType* type)
	{
		if (!listHandle || !type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		int count = 0;
		uint32_t handle = listHandle;
		int* args[] = { &count, (int*)&handle };
		type->PerformOperation(5, args);
		return count;
	}

	//  Purpose: allocate a zeroed type-273 struct buffer (@0x87AE70
	//  StructType::ReturnNew modelling; repo StructType has no
	//  ReturnNew override) and store its pointer in the slot.
	static void Struct273New(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[273];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}

	//  Purpose: free a type-273 struct buffer (@0x87AE10 modelling).
	static void Struct273Delete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)slot;
		delete[] buf;
		slot = 0;
	}

	//  Purpose: clone a type-273 struct buffer (@0x87AD80 self-clone
	//  modelling): allocate, copy the words, store the new pointer.
	static void Struct273CloneSelf(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[273];
		if (!type)
			return;
		uint32_t* const src = (uint32_t*)(uintptr_t)slot;
		if (!src)
			return;
		uint32_t* const dst = new uint32_t[type->Size]();
		for (unsigned int i = 0; i < type->Size; ++i)
			dst[i] = src[i];
		slot = (int)(uintptr_t)dst;
	}

	//  Purpose: read/write helpers for damage-entry struct fields
	//  at a byte offset (entry structs are type-273 buffers).
	static uint32_t EntryWord(const uint32_t entry, const int byteOffset)
	{
		if (!entry || entry < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(entry + byteOffset);
	}
	static float EntryFloat(const uint32_t entry, const int byteOffset)
	{
		const uint32_t w = EntryWord(entry, byteOffset);
		return *(const float*)&w;
	}
	static void SetEntryWord(const uint32_t entry, const int byteOffset, const uint32_t value)
	{
		if (!entry || entry < 0x1000000)
			return;
		*(uint32_t*)(uintptr_t)(entry + byteOffset) = value;
	}
	static void SetEntryFloat(const uint32_t entry, const int byteOffset, const float value)
	{
		SetEntryWord(entry, byteOffset, *(const uint32_t*)&value);
	}
	static Node* EntryNode(const uint32_t entry)
	{
		return (Node*)(uintptr_t)EntryWord(entry, 0);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  character_combat_ctrl Helper_465AA0 copy).
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via the
	//  sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: Hamilton product of entry quat q (xyzw at +0x10)
	//  with axis-angle quat a (slots 2..5): stores the result quat
	//  into out[0..3]; used by Handler_63EAC0/State_6398C0 spin.
	static void ComposeQuat(const float qx, const float qy, const float qz, const float qw,
	                        const float ax, const float ay, const float az, const float aw,
	                        float* out)
	{
		out[0] = qw * ax + aw * qx + (az * qy - qz * ay);
		out[1] = qw * ay + aw * qy + (qz * ax - qx * az);
		out[2] = qw * az + aw * qz + (ay * qx - qy * ax);
		out[3] = aw * qw - (ax * qx + ay * qy + az * qz);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when Common params+0x88 is set or target null; else clear
	//  the Disable bit via SetFlags(flags & 0xFFE).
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
	//  when target equals Current params+0x84, Current params+0x88
	//  is set, or target null; else set the Disable bit via
	//  SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: shared helper @0x62F5D0 (cdecl (thread, buf);
	//  called by State_63FFF0 under Common). Builds the Global[334]
	//  truth list sized to CurrentScriptNode params+0x1B0 + 1
	//  (all true), then clears entries according to the probe node
	//  buf[1]'s properties: the 0x2AF state cascade (sub-state
	//  0x36D / 0x2D, plus the 0x287/0x288 range pair under
	//  property 1 == 2), and 0xC..0xF also when buf[2] == 0.
	//  Finally the list is cloned into buf[0] (the old buf[0] list
	//  is deleted) and the working list is freed. Global[334] list
	//  ops used: 3 clear, 9 push_back, 11 assign(index, x).
	//  database_mission_specific Helper_62F5D0 precedent.
	static void Helper_62F5D0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		if (!type334)
			return;

		Node* const probe = (Node*)(uintptr_t)buf[1];
		uint32_t list = 0;

		type334->ReturnNew(&list);   //  @4C8A50
		{
			int* pp[1] = {(int*)&list};
			type334->PerformOperation(3, pp);
		}

		const uint32_t* const params =
			ScriptThread::CurrentScriptNode ? ScriptThread::CurrentScriptNode->m_Parameters : nullptr;
		const int bound = params ? (int)params[0x1B0 / sizeof(uint32_t)] : -1;
		for (int i = 0; i <= bound; ++i)
		{
			uint32_t listWord = list;
			uint32_t one = 1;
			int* pp[2] = {(int*)(uintptr_t)one, (int*)&listWord};
			type334->PerformOperation(9, pp);
		}

		auto set = [&](const int index, const uint32_t value)
		{
			int idx = index;
			uint32_t word = value;
			uint32_t listWord = list;
			int* pp[3] = {&idx, (int*)&word, (int*)&listWord};
			type334->PerformOperation(11, pp);
		};
		auto poll2AF = [&]() -> uint32_t
		{
			uint32_t v = 0;
			GetProp_86A6A0(probe, 0x2AF, &v);
			return v;
		};
		auto poll36D = [&]() -> uint32_t
		{
			uint32_t v = 0;
			GetProp_86A6A0(probe, 0x36D, &v);
			return v;
		};
		auto poll2D = [&]() -> uint32_t
		{
			uint32_t v = 0;
			GetProp_86A6A0(probe, 0x2D, &v);
			return v;
		};

		const uint32_t v2af = poll2AF();
		if (v2af == 0)                  //  @0x6301A0
		{
			int v = 0;
			if (poll2D() == 7)
				v = 1;
			else if (poll2D() == 8)
				v = 2;
			if (probe && probe->m_ScriptEntity)
				probe->CallPropertySetter(0x36D, &v);   //  @86A6C0
			if (poll36D() == 1)
				set(0, 0);
			else if (poll36D() == 2)
				set(0xb, 0);
			else
			{
				set(0xb, 0);
				set(0, 0);
			}
		}
		else if (v2af == 8)             //  @0x630130
		{
			if (poll36D() == 1)
				set(0, 0);
			else if (poll36D() == 2)
				set(2, 0);
			else
			{
				set(0, 0);
				set(2, 0);
			}
		}
		else if (v2af == 0xa)           //  @0x62FB92
		{
			const uint32_t v = poll2D();
			if (v == 3 || v == 4)
			{
				set(0, 0); set(1, 0); set(2, 0);
			}
			else if (v == 5)
			{
				set(0xb, 0); set(0, 0); set(1, 0); set(2, 0);
			}
			else if (v == 6)
			{
				set(0xb, 0); set(0, 0);
			}
			else if (v == 7)
			{
				set(0xb, 0); set(0, 0); set(2, 0); set(3, 0); set(1, 0);
				set(0xc, 0); set(0xd, 0); set(0xe, 0); set(0xf, 0); set(0, 0);
			}
			else if (poll36D() == 2)
			{
				set(0xb, 0); set(1, 0); set(2, 0);
			}
			else
			{
				set(0xb, 0); set(0, 0); set(1, 0); set(2, 0);
			}
		}
		else if (v2af == 0xb)           //  @0x62FB17
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(4, 0); set(5, 0); set(8, 0);
			}
		}
		else if (v2af == 0xc)           //  @0x62FAF5
		{
			if (poll36D() == 1)
				set(2, 0);
		}
		else if (v2af == 0xe)           //  @0x62FA3D
		{
			const uint32_t v = poll2D();
			if (v == 5)
			{
				set(0xc, 0); set(0xd, 0); set(0xe, 0); set(0xf, 0); set(0, 0);
			}
			else if (v != 7)
			{
				set(0, 0);
			}
		}
		else if (v2af == 0x12)          //  @0x62F9BC
		{
			const uint32_t v = poll2D();
			if (v == 1)
				set(0, 0);
			else if (v == 6)
				set(0xb, 0);
			else
			{
				set(0xb, 0);
				set(0, 0);
			}
		}
		else if (v2af == 0x1a)          //  @0x62F941
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(6, 0); set(0xd, 0);
			}
		}
		else if (v2af == 0x1e)          //  @0x62F834
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(3, 0); set(9, 0);
			}
			else if (poll36D() == 2)
			{
				set(2, 0); set(3, 0); set(0xa, 0); set(7, 0);
			}
			else
			{
				set(0, 0); set(9, 0);
			}
		}
		else if (v2af == 9)            //  @0x62F796
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(2, 0); set(0xa, 0); set(7, 0);
			}
			else if (poll36D() == 2)
			{
				set(2, 0); set(1, 0); set(0xa, 0); set(7, 0);
			}
			else
			{
				set(1, 0); set(2, 0);
			}
		}

		//  @0x62FE2A: property-1 gate and 0x287/0x288 range pair.
		int prop1 = 0;
		PollWord_869E80(probe, 1, &prop1);
		if (prop1 == 2)
		{
			uint32_t wordA = 0;
			uint32_t wordB = 0;
			GetProp_86A6A0(probe, 0x287, &wordA);
			GetProp_86A6A0(probe, 0x288, &wordB);
			const float rangeA = *(const float*)&wordA;
			const float rangeB = *(const float*)&wordB;
			if (!(rangeA < rangeB))   //  comiss / jb: skip when A < B
			{
				set(0x12, 0); set(0x13, 0); set(0x14, 0); set(0x15, 0);
				set(9, 0); set(0xa, 0); set(0x16, 0); set(0x17, 0); set(0x18, 0);
			}
		}

		//  @0x62FFCF: buf[2] (send result) gate.
		if (buf[2] == 0)
		{
			set(0xe, 0); set(0xf, 0); set(0xc, 0); set(0xd, 0);
		}

		//  @0x630070: hand the truth list to the caller.
		uint32_t clone = list;
		type334->Clone((const int*)&clone, (int*)&clone);    //  @8717D0
		type334->Delete((char*)buf);                        //  @8718D0
		buf[0] = clone;
		type334->Delete((char*)&list);
	}

	//  Purpose: channel-mask test @0x6384F0 (cdecl (thread, buf3);
	//  called by State_639190): buf = {out, mask, channel}; out =
	//  1 when channel 0..5 and Common params+0xE0+4*channel has any
	//  bit of mask set, else 0.
	static void Helper_6384F0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		const int channel = (int)buf[2];
		uint32_t commonWord = 0;
		if (channel >= 0 && channel <= 5 && CommonScriptNode && CommonScriptNode->m_Parameters)
			commonWord = CommonScriptNode->m_Parameters[(0xE0 + 4 * channel) / sizeof(uint32_t)];
		buf[0] = ((commonWord & buf[1]) != 0) ? 1 : 0;
	}

	//  Purpose: car-part registration helper @0x63E360 (cdecl
	//  (thread, unused); called by State_63EA80): find the 18 car
	//  part nodes under the parent (journal 3 for the CM_* parts
	//  into the params+0x10 list, journal 4 for the plain parts
	//  into params+0x14, via type-65 PerformOperation 9 appends,
	//  saved-ref bail after each), then seed six zero entries in
	//  params+0x04 (journal 0, type-334 op 9), one entry per
	//  params+0x28 in params+0x0C (journal 2, type-334 op 9),
	//  reset params+0x20 (journal 7, type-380 op 3) and
	//  params+0x24 (journal 8, type-25 op 3), and finally append
	//  each params+0x10 node's position (journal 7/3, type-380
	//  op 9) and orientation (journal 8/3, type-25 op 9).
	static void Helper_63E360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const parent = node->m_Parent;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type380 = (DataType*)GlobalScriptsArray[380];
		DataType* const type25 = (DataType*)GlobalScriptsArray[25];

		static const char* const cmParts[] = {
			"CM_Door_Back_01", "CM_Door_Back_02", "CM_Door_Left_01",
			"CM_Door_Right_01", "CM_Bumper_Front", "CM_Bumper_Back",
			"CM_EngineHood", "CM_Door_Left_02", "CM_Door_Right_02",
		};
		static const char* const plainParts[] = {
			"Door_Back_01", "Door_Back_02", "Door_Left_01", "Door_Right_01",
			"Bumper_Front", "Bumper_Back", "EngineHood",
			"Door_Left_02", "Door_Right_02",
		};

		auto appendPart = [&](const char* name, int listOff, int journalId) -> bool {
			node->_86B4B0((uint32_t)journalId);
			int findArgs[2] = {0, (int)(uintptr_t)name};
			if (parent)
				parent->FindNode_Impl(findArgs);
			int buf[2] = {findArgs[0], (int)params[listOff / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(9, buf);
			return !(thread && thread->HasCallStackRef());
		};

		for (size_t i = 0; i < sizeof(cmParts) / sizeof(cmParts[0]); ++i)
		{
			if (!appendPart(cmParts[i], 0x10, 3))
				return;
		}
		for (size_t i = 0; i < sizeof(plainParts) / sizeof(plainParts[0]); ++i)
		{
			if (!appendPart(plainParts[i], 0x14, 4))
				return;
		}

		for (int i = 0; i < 6; ++i)
		{
			node->_86B4B0(0);
			int buf[2] = {0, (int)params[0x04 / sizeof(uint32_t)]};
			if (type334)
				type334->PerformOperation(9, buf);
		}
		{
			const int count = (int)params[0x28 / sizeof(uint32_t)];
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(2);
				int buf[2] = {0, (int)params[0x0C / sizeof(uint32_t)]};
				if (type334)
					type334->PerformOperation(9, buf);
			}
		}

		node->_86B4B0(7);
		{
			int buf[1] = {(int)params[0x20 / sizeof(uint32_t)]};
			if (type380)
				type380->PerformOperation(3, buf);
		}
		node->_86B4B0(8);
		{
			int buf[1] = {(int)params[0x24 / sizeof(uint32_t)]};
			if (type25)
				type25->PerformOperation(3, buf);
		}

		{
			const int count = (int)params[0x28 / sizeof(uint32_t)];
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(7);
				node->_86B4B0(3);
				Node* entNode = (Node*)(uintptr_t)ListElemWord(
					params[0x10 / sizeof(uint32_t)], list65, i);
				Vector4f pos;
				if (entNode)
					entNode->GetPos(pos);
				int buf[4] = {*(const int*)&pos.x, (int)&params[0x20 / sizeof(uint32_t)],
				              *(const int*)&pos.y, *(const int*)&pos.z};
				if (type380)
					type380->PerformOperation(9, buf);

				node->_86B4B0(8);
				node->_86B4B0(3);
				entNode = (Node*)(uintptr_t)ListElemWord(
					params[0x10 / sizeof(uint32_t)], list65, i);
				Orientation orient;
				if (entNode)
					entNode->GetOrient(orient);
				int buf2[5] = {((const int*)&orient)[0], (int)&params[0x24 / sizeof(uint32_t)],
				               ((const int*)&orient)[1], ((const int*)&orient)[2],
				               ((const int*)&orient)[3]};
				if (type25)
					type25->PerformOperation(9, buf2);
			}
		}
	}

	//  Purpose: list-build helper @0x63D230 (cdecl (thread, buf);
	//  buf = {outList, sourceList}; called by Handler_63EAC0 state
	//  1): build a new type-28 list of zeroed type-273 structs, one
	//  per source-list element (struct+0 = element node, appended
	//  via type-28 PerformOperation 9), clone the list into
	//  buf[0] and delete the old buf[0] list and temporaries.
	static void Helper_63D230(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		DataType* const list28 = (DataType*)GlobalScriptsArray[28];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		int newList[5] = {0, 0, 0, 0, 0};
		if (list28)
			list28->ReturnNew(newList);
		int structSlot = 0;
		Struct273New(structSlot);

		const uint32_t source = buf[1];
		const int count = ListCount(source, list65);
		for (int i = 0; i < count; ++i)
		{
			const uint32_t elem = ListElemWord(source, list65, i);
			if (structSlot)
				*(uint32_t*)(uintptr_t)structSlot = elem;
			//  op9 struct shape: record pointer in pp[0], handle word
			//  (not the storage address) in pp[1].
			uint32_t appendHandle = (uint32_t)newList[0];
			int* appendBuf[2] = {(int*)(uintptr_t)structSlot, (int*)&appendHandle};
			if (list28)
				list28->PerformOperation(9, appendBuf);
			newList[0] = (int)appendHandle;
		}

		int cloneSlot = 0;
		if (list28)
		{
			int src = newList[0];
			list28->Clone(&src, &cloneSlot);
			list28->Delete((char*)&buf[0]);
			buf[0] = (uint32_t)cloneSlot;
			list28->Delete((char*)&newList[0]);
		}
		Struct273Delete(structSlot);
	}

	//  Purpose: damage-entry build helper @0x63D340 (cdecl (thread,
	//  buf); buf = {outList, sourceList}; called by Handler_63EAC0
	//  state 0): build a new type-253 list of type-273 structs, one
	//  per source element (+0 = element node, +0x30 = 0, +0x34 =
	//  1.0f, +0x3C = 1.0f, +0x28 = 1.6f, +0x2C = Common params
	//  0xE8+0xEC), with per-index direction fields (+4..0xC) and
	//  timer fields (+0x28/+0x2C/+0x34) selected by index and by
	//  polling property 1 on the parent node; appended via
	//  type-253 PerformOperation 9, cloned into buf[0].
	static void Helper_63D340(ScriptThread* thread, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const parent = node->m_Parent;
		DataType* const list253 = (DataType*)GlobalScriptsArray[253];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		int newList[5] = {0, 0, 0, 0, 0};
		if (list253)
			list253->ReturnNew(newList);
		int structSlot = 0;
		Struct273New(structSlot);
		uint32_t* const st = (uint32_t*)(uintptr_t)structSlot;

		const uint32_t source = buf[1];
		const int count = ListCount(source, list65);
		for (int i = 0; i < count; ++i)
		{
			const uint32_t elem = ListElemWord(source, list65, i);
			if (st)
			{
				st[0] = elem;
				st[0x30 / sizeof(uint32_t)] = 0;
				*(float*)&st[0x34 / sizeof(uint32_t)] = 1.0f;
				*(float*)&st[0x3C / sizeof(uint32_t)] = 1.0f;
			}

			auto setVec = [&](float x, float y, float z) {
				if (!st)
					return;
				*(float*)&st[0x04 / sizeof(uint32_t)] = x;
				*(float*)&st[0x08 / sizeof(uint32_t)] = y;
				*(float*)&st[0x0C / sizeof(uint32_t)] = z;
			};
			auto commonPair = [&](int offA, int offB) -> int {
				int sum = 0;
				if (CommonScriptNode && CommonScriptNode->m_Parameters)
				{
					sum = (int)CommonScriptNode->m_Parameters[offA / sizeof(uint32_t)] +
					      (int)CommonScriptNode->m_Parameters[offB / sizeof(uint32_t)];
				}
				return sum;
			};
			auto setTimer = [&](int offA, int offB, float rate) {
				if (!st)
					return;
				st[0x2C / sizeof(uint32_t)] = (uint32_t)commonPair(offA, offB);
				*(float*)&st[0x28 / sizeof(uint32_t)] = rate;
			};

			int polled1 = 0;
			PollWord_869E80(parent, 1, &polled1);

			switch (i)
			{
			case 0:
				setVec(0.0f, -1.0f, 0.0f);
				setTimer(0xEC, 0xE8, 0.1f);
				if (polled1 == 0x11 || polled1 == 0x12 || polled1 == 0 ||
				    polled1 == 0x13 || polled1 == 4)
				{
					setVec(-1.0f, 0.0f, 0.0f);
				}
				else if (polled1 == 9 || polled1 == 0xB || polled1 == 8 || polled1 == 0x1E)
				{
					setVec(1.0f, 0.0f, 0.0f);
					if (st)
						*(float*)&st[0x3C / sizeof(uint32_t)] = -1.0f;
				}
				else if (polled1 == 0x1A)
				{
					Vector4f inVec;
					if (tBuiltin)
						tBuiltin->GetInVector(inVec);
					setVec(inVec.x, inVec.y, inVec.z);
				}
				if (st)
					*(float*)&st[0x34 / sizeof(uint32_t)] = -1.0f;
				break;

			case 1:
				setVec(0.0f, -1.0f, 0.0f);
				setTimer(0xEC, 0xE8, 0.1f);
				if (polled1 == 0xB && st)
					*(float*)&st[0x28 / sizeof(uint32_t)] = 0.0f;
				else if (polled1 == 0x1A)
				{
					setVec(0.0f, 0.0f, -1.0f);
					if (st)
						*(float*)&st[0x3C / sizeof(uint32_t)] = -1.0f;
				}
				break;

			case 2:
				setVec(0.0f, 1.0f, 0.0f);
				setTimer(0xF4, 0xF0, 0.1f);
				break;

			case 3:
				setVec(0.0f, 1.0f, 0.0f);
				setTimer(0xE4, 0xE0, 0.1f);
				if (st)
					*(float*)&st[0x34 / sizeof(uint32_t)] = -1.0f;
				break;

			case 4:
				setVec(0.0f, 0.0f, 1.0f);
				setTimer(0xF4, 0xE0, 0.2f);
				if (st)
					*(float*)&st[0x3C / sizeof(uint32_t)] = -1.0f;
				if (polled1 == 10 || polled1 == 0x12 || polled1 == 8 ||
				    polled1 == 4 || polled1 == 0x1B || polled1 == 0x13)
				{
					setVec(0.0f, 0.0f, -1.0f);
				}
				else if (polled1 == 0x1C || polled1 == 0xC || polled1 == 9)
				{
					Vector4f inVec;
					if (tBuiltin)
						tBuiltin->GetInVector(inVec);
					setVec(-inVec.x, -inVec.y, -inVec.z);
				}
				break;

			default:
				if (polled1 != 0 && st)
				{
					*(float*)&st[0x34 / sizeof(uint32_t)] = -1.0f;
				}
				else
				{
					Vector4f inVec;
					if (tBuiltin)
						tBuiltin->GetInVector(inVec);
					setVec(inVec.x, inVec.y, inVec.z);
				}
				if (st)
				{
					*(float*)&st[0x28 / sizeof(uint32_t)] = 1.6f;
					st[0x2C / sizeof(uint32_t)] = (uint32_t)commonPair(0xE8, 0xEC);
					*(float*)&st[0x34 / sizeof(uint32_t)] = -1.0f;
				}
				break;
			}

			{
				//  op9 struct shape: record pointer in pp[0], handle word
				//  in pp[1].
				uint32_t appendHandle = (uint32_t)newList[0];
				int* appendBuf[2] = {(int*)(uintptr_t)structSlot, (int*)&appendHandle};
				if (list253)
					list253->PerformOperation(9, appendBuf);
				newList[0] = (int)appendHandle;
			}
		}

		int cloneSlot = 0;
		if (list253)
		{
			int src = newList[0];
			list253->Clone(&src, &cloneSlot);
			list253->Delete((char*)&buf[0]);
			buf[0] = (uint32_t)cloneSlot;
			list253->Delete((char*)&newList[0]);
		}
		Struct273Delete(structSlot);
	}

	//  Purpose: spin helper for Handler_63EAC0/State_6398C0: build
	//  the axis-angle quat for angle = timer * dir * -0.5 around
	//  axis (entry pos +4..0xC), epsilon-guarded like native
	//  (cos/sin below 1.1920929e-07 collapse to 0), and compose it
	//  with the entry quat at +0x10. Returns via outQuat[4].
	static void SpinQuat(const uint32_t entry, const float dir, float* outQuat)
	{
		const float timer = EntryFloat(entry, 0x24);
		const float angle = timer * dir * -0.5f;
		float cosVal = Helper_4659A0(angle);
		float sinVal = Helper_465AA0(angle);
		if (cosVal < 1.1920929e-07f && cosVal > -1.1920929e-07f)
			cosVal = 0.0f;
		if (sinVal < 1.1920929e-07f && sinVal > -1.1920929e-07f)
			sinVal = 0.0f;
		const float ax = EntryFloat(entry, 0x04) * sinVal;
		const float ay = EntryFloat(entry, 0x08) * sinVal;
		const float az = EntryFloat(entry, 0x0C) * sinVal;
		ComposeQuat(EntryFloat(entry, 0x10), EntryFloat(entry, 0x14),
		            EntryFloat(entry, 0x18), EntryFloat(entry, 0x1C),
		            ax, ay, az, cosVal, outQuat);
	}

	//  Purpose: park handler @0x6384A0 (thread handler of method
	//  0x11E): state 0 parks with SetSleepTime(-1); states 1/2 gate
	//  pop(2) and release; any other state releases.
	static void Handler_6384A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: field_60/park handler @0x6385A0 (thread handler for
	//  methods 0x13A/0x13D/0x1B0/0x1B1): state 0 adjusts by 4
	//  locals and ReturnNews local 3 on GlobalScriptsArray[334],
	//  then parks; states 1/2 gate pop(2) (-1 and default release:
	//  Delete local 3 via GlobalScriptsArray[334], drop 4 stack
	//  words, pop). Park: state = 1, Sleeping set / SleepRealTime
	//  cleared, scene time read, sleep until -1.
	static void Handler_6385A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto release = [&]() {
			DataType* const listType = (DataType*)GlobalScriptsArray[334];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(3));
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[334];
				if (listType)
					listType->ReturnNew(&thread->CurrentLocalSlot(3));
			}
			break;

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
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: thread handler @0x63EAC0 (methods 0xC9/0x178/0x185/
	//  0x1AF/0x1B1/0x1B2/0x1B3/0x1B4; jump table @0x63FF2C, states
	//  0..11, 51 locals): state 0 inits locals (quat identity,
	//  ReturnNew locals 6/7 on type 28, struct buffers 14/50),
	//  builds the params+0x18 entry list via Helper_63D340 (gate
	//  1), resets entry timers/orientations (gate 2), then the
	//  common per-entry loop above (clone entry, integrate
	//  pos/quat, SetWorldOrient/SetWorldPos, gravity from Common
	//  params+0x3C..0x44, type-28 op 11), parking at state 5 with
	//  a frame wait when done (states 5/6 wake: gate 6, timer at
	//  local 48 threshold 5.0, the 0x62E140/op-9 registration loop
	//  at gate 7, then park state 8 SetSleepTime(-1); states 8/9
	//  gate 9 back into the common loop; states 10/11 gate 11
	//  into the release tail: Delete locals 6/7 (type 28) and 14/
	//  50 (type 273), drop 51 stack words, pop).
	static void Handler_63EAC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& {
			return thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		auto slotF = [&](int index) -> float& {
			return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index);
		};
				uint32_t entry = 0;
DataType* const type28 = (DataType*)GlobalScriptsArray[28];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];

		auto gate = [&](int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto release = [&]() {
			if (type28)
			{
				type28->Delete((char*)&slot(6));
				type28->Delete((char*)&slot(7));
			}
			Struct273Delete(slot(14));
			Struct273Delete(slot(50));
			for (int i = 0; i < 0x33; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  releaseGate(words): pop-gate wrapper (formerly the
		//  releaseGateThunk member template) returning true when the
		//  caller must return (pop result 1, or -1 after release()).
		auto releaseGate = [&](const int words) -> bool {
			const int g = gate(words);
			if (g == 1)
				return true;
			if (g == -1)
			{
				release();
				return true;
			}
			return false;
		};
		auto frameWaitPark5 = [&]() {
			thread->GetCurrentStackElement()->m_Current = 5;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(0x33);
			slot(2) = 0;
			slot(3) = 0;
			slot(4) = 0;
			slotF(5) = 1.0f;
			if (type28)
			{
				type28->ReturnNew(&slot(6));
				type28->ReturnNew(&slot(7));
			}
			Struct273New(slot(14));
			Struct273New(slot(50));
			{
				int buf[2] = {slot(6), 0};
				if (type28)
					type28->PerformOperation(3, buf);
			}
			{
				float outFloat = 0.0f;
				node->_86B4B0(4);
				uint32_t buildBuf[2] = {*(const uint32_t*)&outFloat,
				                        params[0x14 / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = node;
				Helper_63D340(thread, buildBuf);
				node->_86B4B0(5);
				if (type253)
					type253->Delete((char*)&params[0x18 / sizeof(uint32_t)]);
				params[0x18 / sizeof(uint32_t)] = buildBuf[0];
			}
			if (releaseGate(1))
				return;
			goto case1Body;

		case 1:
			if (releaseGate(1))
				return;
			goto case1Body;

		case 2:
			if (releaseGate(2))
				return;
			goto commonLoop;

		case 3:
			if (releaseGate(3))
				return;
			goto loopPosApply;

		case 4:
			if (releaseGate(4))
				return;
			goto loopGravity;

		case 5:
		case 6:
			if (releaseGate(6))
				return;
			goto timerWake;

		case 7:
			if (releaseGate(7))
				return;
			goto registerAppend;

		case 8:
		case 9:
			if (releaseGate(9))
				return;
			goto commonLoop;

		case 10:
		case 11:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(0xB);
				if (r == 1)
					return;
			}
			release();
			return;

		default:
			release();
			return;
		}

	case1Body:
		node->_86B4B0(5);
		slot(0) = 0;
		slot(1) = ListCount(params[0x18 / sizeof(uint32_t)], type253);
		if ((int)params[0x28 / sizeof(uint32_t)] - 1 >= 0)
		{
			for (int i = 0; i < (int)params[0x28 / sizeof(uint32_t)]; ++i)
			{
				node->_86B4B0(5);
				node->_86B4B0(5);
				const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, i);
				Node* const entryNode = EntryNode(entry);
				Orientation orient;
				if (entryNode)
					entryNode->GetOrient(orient);
				SetEntryWord(entry, 0x10, ((const uint32_t*)&orient)[0]);
				SetEntryWord(entry, 0x14, ((const uint32_t*)&orient)[1]);
				SetEntryWord(entry, 0x18, ((const uint32_t*)&orient)[2]);
				SetEntryWord(entry, 0x1C, ((const uint32_t*)&orient)[3]);
				node->_86B4B0(5);
				SetEntryFloat(entry, 0x20, 0.0f);
				node->_86B4B0(5);
				SetEntryFloat(entry, 0x24, 0.0f);
			}
		}
		{
			float r0 = 0.0f, r1 = 0.0f, r2 = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r0);
			if (tBuiltin)
				tBuiltin->Rand_number(&r1);
			if (tBuiltin)
				tBuiltin->Rand_number(&r2);
			slotF(0x2D) = r0 * 5.0f;
			slotF(0x2E) = r1 * 5.0f;
			slotF(0x2F) = r2 * 5.0f;
			slotF(0x30) = 5.0f;
			slotF(8) = 0.0f;
		}
		{
			float outFloat = 0.0f;
			node->_86B4B0(3);
			uint32_t buildBuf[2] = {*(const uint32_t*)&outFloat,
			                        params[0x10 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = node;
			Helper_63D230(thread, buildBuf);
			if (type28)
				type28->Delete((char*)&slot(7));
			slot(7) = (int)buildBuf[0];
		}
		if (releaseGate(2))
			return;

	commonLoop:
		slot(0x31) = ListCount((uint32_t)slot(6), type28);
		slot(0) = 0;
		for (;;)
		{
			if (slot(0x31) - 1 < slot(0))
			{
				frameWaitPark5();
				return;
			}
			{
				int cloneWord = (int)ListElemWord((uint32_t)slot(6), type28, slot(0));
				Struct273CloneSelf(cloneWord);
				Struct273Delete(slot(50));
				slot(50) = cloneWord;
			}
			entry = (uint32_t)slot(50);
			{
				const float dt = Scene::TimePassed;
				SetEntryFloat(entry, 0x04, EntryFloat(entry, 0x04) + EntryFloat(entry, 0x20) * dt);
				SetEntryFloat(entry, 0x08, EntryFloat(entry, 0x08) + EntryFloat(entry, 0x24) * dt);
				SetEntryFloat(entry, 0x0C, EntryFloat(entry, 0x0C) + EntryFloat(entry, 0x28) * dt);
			}
			{
				const float wx = slotF(0x2D), wy = slotF(0x2E), wz = slotF(0x2F);
				const float len2 = wx * wx + wy * wy + wz * wz;
				float ax = wx, ay = wy, az = wz;
				if (len2 != 0.0f)
				{
					const float inv = 1.0f / sqrtf(len2);
					ax = wx * inv;
					ay = wy * inv;
					az = wz * inv;
				}
				const float angle = sqrtf(len2) * Scene::TimePassed * -0.5f;
				float cosVal = Helper_4659A0(angle);
				float sinVal = Helper_465AA0(angle);
				if (cosVal < 1.1920929e-07f && cosVal > -1.1920929e-07f)
					cosVal = 0.0f;
				if (sinVal < 1.1920929e-07f && sinVal > -1.1920929e-07f)
					sinVal = 0.0f;
				slotF(2) = ax * sinVal;
				slotF(3) = ay * sinVal;
				slotF(4) = az * sinVal;
				slotF(5) = cosVal;

				float outQ[4];
				ComposeQuat(EntryFloat(entry, 0x10), EntryFloat(entry, 0x14),
				            EntryFloat(entry, 0x18), EntryFloat(entry, 0x1C),
				            slotF(2), slotF(3), slotF(4), slotF(5), outQ);
				SetEntryFloat(entry, 0x10, outQ[0]);
				SetEntryFloat(entry, 0x14, outQ[1]);
				SetEntryFloat(entry, 0x18, outQ[2]);
				SetEntryFloat(entry, 0x1C, outQ[3]);
				const float qlen = sqrtf(outQ[0] * outQ[0] + outQ[1] * outQ[1] +
				                         outQ[2] * outQ[2] + outQ[3] * outQ[3]);
				if (qlen != 0.0f)
				{
					const float inv = 1.0f / qlen;
					SetEntryFloat(entry, 0x10, outQ[0] * inv);
					SetEntryFloat(entry, 0x14, outQ[1] * inv);
					SetEntryFloat(entry, 0x18, outQ[2] * inv);
					SetEntryFloat(entry, 0x1C, outQ[3] * inv);
				}
				if (Node* const entryNode = EntryNode(entry))
				{
					Orientation orient;
					((float*)&orient)[0] = EntryFloat(entry, 0x10);
					((float*)&orient)[1] = EntryFloat(entry, 0x14);
					((float*)&orient)[2] = EntryFloat(entry, 0x18);
					((float*)&orient)[3] = EntryFloat(entry, 0x1C);
					entryNode->SetWorldOrient(orient);
				}
			}
			if (releaseGate(3))
				return;
		loopPosApply:
			entry = (uint32_t)slot(50);
			if (Node* const entryNode = EntryNode(entry))
			{
				int posBuf[3] = {(int)EntryWord(entry, 0x04), (int)EntryWord(entry, 0x08),
				                 (int)EntryWord(entry, 0x0C)};
				entryNode->SetWorldPos(posBuf);
			}
			if (releaseGate(4))
				return;
		loopGravity:
			entry = (uint32_t)slot(50);
			{
				const float dt = Scene::TimePassed;
				float gx = 0.0f, gy = 0.0f, gz = 0.0f;
				if (CommonScriptNode && CommonScriptNode->m_Parameters)
				{
					gx = *(const float*)&CommonScriptNode->m_Parameters[0x3C / sizeof(uint32_t)];
					gy = *(const float*)&CommonScriptNode->m_Parameters[0x40 / sizeof(uint32_t)];
					gz = *(const float*)&CommonScriptNode->m_Parameters[0x44 / sizeof(uint32_t)];
				}
				SetEntryFloat(entry, 0x20, EntryFloat(entry, 0x20) + gx * dt);
				SetEntryFloat(entry, 0x24, EntryFloat(entry, 0x24) + gy * dt);
				SetEntryFloat(entry, 0x28, EntryFloat(entry, 0x28) + gz * dt);
				int buf[3] = {slot(0), (int)entry, slot(6)};
				if (type28)
					type28->PerformOperation(0xB, buf);
				slot(0) += 1;
			}
		}

	timerWake:
		slotF(8) += Scene::TimePassed;
		if (!(slotF(0x30) <= slotF(8) && slotF(8) != slotF(0x30)))
			goto commonLoop;
		slot(0) = 0;
		for (;;)
		{
			if (slot(0x31) - 1 < slot(0))
			{
				thread->GetCurrentStackElement()->m_Current = 8;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			{
				entry = ListElemWord((uint32_t)slot(6), type28, slot(0));
				int target = (int)EntryWord(entry, 0);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &target);
			}
			if (releaseGate(7))
				return;
		registerAppend:
			node->_86B4B0(1);
			{
				entry = ListElemWord((uint32_t)slot(6), type28, slot(0));
				int buf[2] = {(int)EntryWord(entry, 0),
				              (int)params[0x08 / sizeof(uint32_t)]};
				if (list65)
					list65->PerformOperation(9, buf);
			}
			slot(0) += 1;
		}
	}

	//  Purpose: local handler @0x63FF90 (jump via StoreMethod
	//  Information installs): state 0 installs the Local_63FF90 ->
	//  Handler_63EAC0 pair in phase -1 against GlobalScriptsArray
	//  [286] on the current node, then gates pop(1) into the
	//  release tail; state 1 gates pop(1); any other state
	//  releases (PopFromCallstack, no stack-word drop).
	static void Local_63FF90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->StoreMethodInformation(&Local_63FF90, -1, &Handler_63EAC0,
			                               node, (Scriptbaked*)GlobalScriptsArray[286]);
			break;

		case 1:
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x63EA80): run
	//  Helper_63E360(thread, 0); when no saved ref, install the
	//  Handler_6385A0 -> Handler_6384A0 pair in phase 0 against
	//  GlobalScriptsArray[286]; Decrease tail.
	static void State_63EA80(ScriptThread* thread, void*)
	{
		Helper_63E360(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			Node* const node = ScriptThread::CurrentScriptNode;
			thread->StoreMethodInformation(&Handler_6385A0, 0, &Handler_6384A0,
			                               node, (Scriptbaked*)GlobalScriptsArray[286]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x638680): zero
	//  local 1, then for each index below params+0x28 (journals
	//  3/7): SetPos the params+0x10 node's type-65 list entry to
	//  the params+0x20 (type 380) entry's vec3, then SetOrient it
	//  to the params+0x24 (type 25) entry's quat (journals 3/8);
	//  Decrease tail.
	static void State_638680(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type380 = (DataType*)GlobalScriptsArray[380];
		DataType* const type25 = (DataType*)GlobalScriptsArray[25];

		thread->CurrentLocalSlot(1) = 0;
		while ((int)params[0x28 / sizeof(uint32_t)] - 1 >= 0)
		{
			const int index = thread->CurrentLocalSlot(1);
			node->_86B4B0(3);
			node->_86B4B0(7);
			{
				const uint32_t src = ListElemWord(params[0x20 / sizeof(uint32_t)], type380, index);
				Vector4f pos;
				pos.x = EntryFloat(src, 0);
				pos.y = EntryFloat(src, 4);
				pos.z = EntryFloat(src, 8);
				pos.a = 0.0f;
				Node* const target = (Node*)(uintptr_t)ListElemWord(
					params[0x10 / sizeof(uint32_t)], list65, index);
				if (target)
					target->SetPos(pos);
			}
			node->_86B4B0(3);
			node->_86B4B0(8);
			{
				const uint32_t src = ListElemWord(params[0x24 / sizeof(uint32_t)], type25, index);
				Orientation orient;
				((uint32_t*)&orient)[0] = EntryWord(src, 0);
				((uint32_t*)&orient)[1] = EntryWord(src, 4);
				((uint32_t*)&orient)[2] = EntryWord(src, 8);
				((uint32_t*)&orient)[3] = EntryWord(src, 12);
				Node* const target = (Node*)(uintptr_t)ListElemWord(
					params[0x10 / sizeof(uint32_t)], list65, index);
				if (target)
					target->SetOrient(orient);
			}
			thread->CurrentLocalSlot(1) += 1;
			if (thread->CurrentLocalSlot(1) > (int)params[0x28 / sizeof(uint32_t)] - 1)
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x178 (@0x639190): for each
	//  params+0x18 entry (journal 5), when Helper_6384F0 passes
	//  for {entry+0x2C mask, args[0] channel}: below hit-count 5,
	//  bump entry+0x38 (journals 5), spin the entry quat by
	//  (rand+1)*0.01 * -0.5 around Z (mode 0 -> 1), compose; at 5+,
	//  fire 0x1AF {index} unless mode 4 or index 2; then journal 2
	//  and type-334 op 11 {index, 1, params+0xC}; Decrease tail.
	static void State_639190(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& {
			return thread->StackSlotAt(localOffset + (unsigned int)index);
		};

		node->_86B4B0(5);
		const int count = ListCount(params[0x18 / sizeof(uint32_t)], type253);
		slot(0) = 0;
		slot(1) = count;
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(5);
			const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, i);
			uint32_t testBuf[3] = {0, EntryWord(entry, 0x2C),
			                       args ? *(const uint32_t*)args : 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_6384F0(thread, testBuf);
			if (testBuf[0] != 0)
			{
				node->_86B4B0(5);
				if ((int)EntryWord(entry, 0x38) < 5)
				{
					node->_86B4B0(5);
					node->_86B4B0(5);
					SetEntryWord(entry, 0x38, EntryWord(entry, 0x38) + 1);

					float rand01 = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&rand01);
					const float step = (rand01 + 1.0f) * 0.01f;
					slot(0xF) = *(const int*)&step;
					const float angle = step * -0.5f;
					float cosVal = Helper_4659A0(angle);
					float sinVal = Helper_465AA0(angle);
					if (cosVal < 1.1920929e-07f && cosVal > -1.1920929e-07f)
						cosVal = 0.0f;
					if (sinVal < 1.1920929e-07f && sinVal > -1.1920929e-07f)
						sinVal = 0.0f;
					float outQ[4];
					ComposeQuat(EntryFloat(entry, 0x10), EntryFloat(entry, 0x14),
					            EntryFloat(entry, 0x18), EntryFloat(entry, 0x1C),
					            0.0f, 0.0f, sinVal, cosVal, outQ);
					SetEntryFloat(entry, 0x10, outQ[0]);
					SetEntryFloat(entry, 0x14, outQ[1]);
					SetEntryFloat(entry, 0x18, outQ[2]);
					SetEntryFloat(entry, 0x1C, outQ[3]);

					node->_86B4B0(5);
					if ((int)EntryWord(entry, 0x30) == 0)
					{
						node->_86B4B0(5);
						SetEntryWord(entry, 0x30, 1);
					}
					node->_86B4B0(5);
					node->_86B4B0(5);
				}
				else
				{
					node->_86B4B0(5);
					if ((int)EntryWord(entry, 0x30) != 4 && i != 2)
					{
						int buf = i;
						node->TriggerGlobalScript(0x1AF, &buf);
						if (thread->HasCallStackRef())
							break;
					}
				}
				node->_86B4B0(2);
				int buf334[3] = {i, 1, (int)params[0x0C / sizeof(uint32_t)]};
				if (type334)
					type334->PerformOperation(0xB, buf334);
			}
			slot(0) = i + 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x185 (@0x639810): for each
	//  local-0 index below local-1 (journal 5), fire 0x1AF {index}
	//  on the current node when the params+0x18 entry's mode
	//  (+0x30) is not 4 (saved-ref bail); Decrease tail.
	static void State_639810(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];

		thread->CurrentLocalSlot(0) = 0;
		while (thread->CurrentLocalSlot(0) <= thread->CurrentLocalSlot(1) - 1)
		{
			const int index = thread->CurrentLocalSlot(0);
			node->_86B4B0(5);
			const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, index);
			if ((int)EntryWord(entry, 0x30) != 4)
			{
				int buf = index;
				node->TriggerGlobalScript(0x1AF, &buf);
				if (thread->HasCallStackRef())
					break;
			}
			thread->CurrentLocalSlot(0) += 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC9 (@0x6398C0): per-entry
	//  damage animation over the params+0x18 list (journal 5 per
	//  entry): mode 1 integrates rate/timer with bounce at the
	//  timer max, a random wind term (journal 2) gated on the
	//  params+0x0C list, and axis-dot corrections from args, then
	//  spins the entry quat (SetOrient); mode 2 clamps the timer
	//  to params+0x1C and spins; mode 3 clamps to entry+0x28,
	//  spins, and clears mode when the timer hits 0. Afterwards
	//  type-334 op 11 runs per params+0x28 index (journal 2), and
	//  when the parent polls 0x1B the vehicle impulse block
	//  converts args/parent directions to world, applies the
	//  100/30/15 impulse to params+0x38..0x40 velocity (clamped,
	//  damped 0.98, integrated into params+0x2C position);
	//  Decrease tail.
	static void State_6398C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& {
			return thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		auto slotF = [&](int index) -> float& {
			return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		const float* const argVec = args ? (const float*)args : nullptr;
		const float dt = Scene::TimePassed;

		slot(0) = 0;
		slot(1) = ListCount(params[0x18 / sizeof(uint32_t)], type253);
		for (int i = 0; i < slot(1); ++i)
		{
			node->_86B4B0(5);
			const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, i);
			const int mode = (int)EntryWord(entry, 0x30);
			if (mode == 1)
			{
				slotF(0x10) = EntryFloat(entry, 0x34);
				node->_86B4B0(5);
				node->_86B4B0(5);
				//  Bounce the rate when the timer is past its max.
				if (EntryFloat(entry, 0x28) <= EntryFloat(entry, 0x24) ||
				    EntryFloat(entry, 0x24) <= 0.0f)
				{
					node->_86B4B0(5);
					node->_86B4B0(5);
					SetEntryFloat(entry, 0x20, EntryFloat(entry, 0x20) * -0.5f);
					node->_86B4B0(5);
					if (EntryFloat(entry, 0x24) > 0.0f)
					{
						node->_86B4B0(5);
						node->_86B4B0(5);
						SetEntryFloat(entry, 0x24, EntryFloat(entry, 0x28));
					}
					else
					{
						node->_86B4B0(5);
						SetEntryFloat(entry, 0x24, 0.0f);
					}
				}
				slotF(0x11) = 0.0f;
				node->_86B4B0(2);
				if (ListElemWord(params[0x0C / sizeof(uint32_t)],
				                 (DataType*)GlobalScriptsArray[334], i) != 0)
				{
					float rand01 = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&rand01);
					slotF(0x11) = rand01 * 20.0f - 10.0f;
				}
				slotF(0x12) = 1.0f;
				{
					//  Axis dot: prefer X, fall back to Y.
					float dot = fabsf(EntryFloat(entry, 0x04));
					if (dot == 0.0f)
						dot = fabsf(EntryFloat(entry, 0x08));
					slotF(0x13) = dot;
					if (dot != 0.0f)
					{
						node->_86B4B0(5);
						slotF(0x13) = EntryFloat(entry, 0x3C) * dot;
						slotF(0x12) = -4.0f;
						slotF(0x11) -= slotF(0x13);
					}
				}
				if (argVec)
				{
					if (argVec[0] != 0.0f)
					{
						node->_86B4B0(5);
						node->_86B4B0(5);
						slotF(0x11) += EntryFloat(entry, 0x08) * argVec[0] * slotF(0x10) +
						               EntryFloat(entry, 0x0C) * argVec[1] * slotF(0x10);
					}
					if (argVec[1] != 0.0f)
					{
						node->_86B4B0(5);
						node->_86B4B0(5);
						slotF(0x11) += EntryFloat(entry, 0x08) * argVec[1] +
						               EntryFloat(entry, 0x04) * argVec[0];
					}
					if (argVec[2] != 0.0f)
					{
						node->_86B4B0(5);
						node->_86B4B0(5);
						slotF(0x11) -= (EntryFloat(entry, 0x0C) * argVec[2] +
						                EntryFloat(entry, 0x04) * argVec[2]) * slotF(0x12);
					}
				}
				node->_86B4B0(5);
				{
					const float dotY = EntryFloat(entry, 0x08);
					slotF(0x14) = fabsf(dotY);
					if (dotY != 0.0f && argVec)
						slotF(0x11) -= argVec[3] * dotY * 0.1f;
				}
				node->_86B4B0(5);
				node->_86B4B0(5);
				SetEntryFloat(entry, 0x20, slotF(0x11) * dt + EntryFloat(entry, 0x20));
				node->_86B4B0(5);
				node->_86B4B0(5);
				node->_86B4B0(5);
				{
					float timer = EntryFloat(entry, 0x20) * dt + EntryFloat(entry, 0x24);
					node->_86B4B0(5);
					const float maxTimer = EntryFloat(entry, 0x28);
					if (timer < 0.0f)
						timer = 0.0f;
					else if (timer > maxTimer)
						timer = maxTimer;
					SetEntryFloat(entry, 0x24, timer);
				}
				node->_86B4B0(5);
				node->_86B4B0(5);
				{
					float outQ[4];
					SpinQuat(entry, slotF(0x10), outQ);
					SetEntryFloat(entry, 0x10, outQ[0]);
					SetEntryFloat(entry, 0x14, outQ[1]);
					SetEntryFloat(entry, 0x18, outQ[2]);
					SetEntryFloat(entry, 0x1C, outQ[3]);
					if (Node* const entryNode = EntryNode(entry))
					{
						Orientation orient;
						((float*)&orient)[0] = outQ[0];
						((float*)&orient)[1] = outQ[1];
						((float*)&orient)[2] = outQ[2];
						((float*)&orient)[3] = outQ[3];
						entryNode->SetOrient(orient);
					}
				}
			}
			else if (mode == 2)
			{
				node->_86B4B0(5);
				slotF(0x10) = EntryFloat(entry, 0x34);
				node->_86B4B0(5);
				node->_86B4B0(5);
				node->_86B4B0(5);
				{
					float timer = EntryFloat(entry, 0x20) * dt + EntryFloat(entry, 0x24);
					const float maxTimer = *(const float*)&params[0x1C / sizeof(uint32_t)];
					if (timer < 0.0f)
						timer = 0.0f;
					else if (timer > maxTimer)
						timer = maxTimer;
					SetEntryFloat(entry, 0x24, timer);
				}
				node->_86B4B0(5);
				node->_86B4B0(5);
				{
					float outQ[4];
					SpinQuat(entry, slotF(0x10), outQ);
					if (Node* const entryNode = EntryNode(entry))
					{
						Orientation orient;
						((float*)&orient)[0] = outQ[0];
						((float*)&orient)[1] = outQ[1];
						((float*)&orient)[2] = outQ[2];
						((float*)&orient)[3] = outQ[3];
						entryNode->SetOrient(orient);
					}
				}
			}
			else if (mode == 3)
			{
				node->_86B4B0(5);
				slotF(0x10) = EntryFloat(entry, 0x34);
				node->_86B4B0(5);
				node->_86B4B0(5);
				{
					float timer = EntryFloat(entry, 0x20) * dt + EntryFloat(entry, 0x24);
					node->_86B4B0(5);
					const float maxTimer = EntryFloat(entry, 0x28);
					if (timer < 0.0f)
						timer = 0.0f;
					else if (timer > maxTimer)
						timer = maxTimer;
					SetEntryFloat(entry, 0x24, timer);
				}
				node->_86B4B0(5);
				node->_86B4B0(5);
				{
					float outQ[4];
					SpinQuat(entry, slotF(0x10), outQ);
					if (Node* const entryNode = EntryNode(entry))
					{
						Orientation orient;
						((float*)&orient)[0] = outQ[0];
						((float*)&orient)[1] = outQ[1];
						((float*)&orient)[2] = outQ[2];
						((float*)&orient)[3] = outQ[3];
						entryNode->SetOrient(orient);
					}
				}
				node->_86B4B0(5);
				if (EntryFloat(entry, 0x24) == 0.0f)
				{
					node->_86B4B0(5);
					SetEntryWord(entry, 0x30, 0);
				}
			}
			else
			{
				node->_86B4B0(5);
			}
			slot(0) = i + 1;
		}

		slot(0x15) = 0;
		{
			const int count28 = (int)params[0x28 / sizeof(uint32_t)];
			for (int j = 0; j < count28; ++j)
			{
				node->_86B4B0(2);
				int buf[3] = {j, 0, (int)params[0x0C / sizeof(uint32_t)]};
				if (type334)
					type334->PerformOperation(0xB, buf);
				slot(0x15) = j + 1;
			}
		}

		{
			Node* const parent = node->m_Parent;
			int poll1 = 0;
			PollWord_869E80(parent, 1, &poll1);
			if (poll1 == 0x1B)
			{
				uint32_t propF5 = 0;
				GetProp_86A6A0(parent, 0xF5, &propF5);
				int poll15 = 0;
				PollWord_869E80(parent, 0x15, &poll15);
				slot(0x16) = poll15;

				//  Local slots 0x17.. (byte +0x5C from the locals
				//  base): world-up direction of the parent.
				const float oneF = 1.0f;
				int dirBuf[4] = {0, *(const int*)&oneF, 0, 0};
				int upBuf[4] = {0, 0, 0, 0};
				upBuf[0] = dirBuf[0];
				upBuf[1] = dirBuf[1];
				upBuf[2] = dirBuf[2];
				upBuf[3] = dirBuf[3];
				if (parent)
					parent->ConvertDirectionToWorldSpaceV4(upBuf);
				slotF(0x17) = *(const float*)&upBuf[0];
				slotF(0x18) = *(const float*)&upBuf[1];
				slotF(0x19) = *(const float*)&upBuf[2];

				if (!thread->HasCallStackRef() && argVec)
				{
					slotF(0x1A) = 0.0f;
					slotF(0x1B) = 0.0f;
					slotF(0x1C) = argVec[2];
					slotF(0x1D) = argVec[0];
					slotF(0x1E) = 0.0f;
					slotF(0x1F) = 0.0f;

					int convBuf[4] = {(int)EntryWord((uint32_t)slot(0x1A), 0), 0, 0, 0};
					convBuf[0] = slot(0x1A);
					convBuf[1] = slot(0x1B);
					convBuf[2] = slot(0x1C);
					convBuf[3] = 0;
					if (parent)
						parent->ConvertDirectionToWorldSpaceV4(convBuf);
					slotF(0x1A) = *(const float*)&convBuf[0];
					slotF(0x1B) = *(const float*)&convBuf[1];
					slotF(0x1C) = *(const float*)&convBuf[2];

					if (!thread->HasCallStackRef())
					{
						int convBuf2[4] = {slot(0x1D), slot(0x1E), slot(0x1F), 0};
						if (parent)
							parent->ConvertDirectionToWorldSpaceV4(convBuf2);
						slotF(0x1D) = *(const float*)&convBuf2[0];
						slotF(0x1E) = *(const float*)&convBuf2[1];
						slotF(0x1F) = *(const float*)&convBuf2[2];

						auto normalize3 = [&](float& x, float& y, float& z) {
							const float len2 = x * x + y * y + z * z;
							if (len2 == 0.0f)
								return;
							const float inv = 1.0f / sqrtf(len2);
							x *= inv;
							y *= inv;
							z *= inv;
						};

						float dirX = slotF(0x17), dirY = slotF(0x18), dirZ = slotF(0x19);
						normalize3(dirX, dirY, dirZ);
						slotF(0x17) = dirX;
						slotF(0x18) = dirY;
						slotF(0x19) = dirZ;

						float upX = slotF(0x17), upY = slotF(0x18), upZ = slotF(0x19);
						(void)upX; (void)upY; (void)upZ;

						slotF(0x20) = slotF(0x1A) * 100.0f + slotF(0x1C) * 30.0f +
						              slotF(0x1F) * 15.0f;

						if (!thread->HasCallStackRef())
						{
							float dir2X = slotF(0x17), dir2Y = slotF(0x18), dir2Z = slotF(0x19);
							dir2Z = 0.0f;
							normalize3(dir2X, dir2Z, dir2Y);
							slotF(0x21) = slotF(0x1A) * 100.0f - slotF(0x1D) * 30.0f -
							              slotF(0x1A) * 15.0f;
							slotF(0x22) = slotF(0x20);

							if (!thread->HasCallStackRef())
							{
								node->_86B4B0(0xB);
								*(float*)&params[0x38 / sizeof(uint32_t)] =
									slotF(0x20) * dt + *(const float*)&params[0x38 / sizeof(uint32_t)];
								*(float*)&params[0x3C / sizeof(uint32_t)] =
									slotF(0x21) * dt + *(const float*)&params[0x3C / sizeof(uint32_t)];
								*(float*)&params[0x40 / sizeof(uint32_t)] =
									slotF(0x22) * dt + *(const float*)&params[0x40 / sizeof(uint32_t)];
								node->_86B4B0(0xB);
								*(float*)&params[0x38 / sizeof(uint32_t)] *= 0.98f;
								*(float*)&params[0x3C / sizeof(uint32_t)] *= 0.98f;
								*(float*)&params[0x40 / sizeof(uint32_t)] *= 0.98f;
								node->_86B4B0(10);
								*(float*)&params[0x2C / sizeof(uint32_t)] =
									*(const float*)&params[0x38 / sizeof(uint32_t)] * dt +
									*(const float*)&params[0x2C / sizeof(uint32_t)];
								*(float*)&params[0x30 / sizeof(uint32_t)] =
									*(const float*)&params[0x3C / sizeof(uint32_t)] * dt +
									*(const float*)&params[0x30 / sizeof(uint32_t)];
								*(float*)&params[0x34 / sizeof(uint32_t)] =
									*(const float*)&params[0x40 / sizeof(uint32_t)] * dt +
									*(const float*)&params[0x34 / sizeof(uint32_t)];
								node->_86B4B0(10);
								{
									float limit = *(const float*)&params[0x38 / sizeof(uint32_t)];
									if (limit < -1.5707964f)
										limit = -1.5707964f;
									else if (limit > 1.5707964f)
										limit = 1.5707964f;
									*(float*)&params[0x38 / sizeof(uint32_t)] = limit;
								}
							}
						}
					}
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1AF (@0x638940): when
	//  args[0] is below the type-28 list count (local 9), read
	//  property 0x62D on params+0x40 and fire 0x148 there; when no
	//  saved ref, resolve the Cache params+0x438 chain (journals
	//  0xEE, polls 1/5), fire TriggerScript(0x44, 0x45) with the
	//  node name on that entry (storing the result in local 10),
	//  run type-216 ops 7/9 with {result, poll 0x10} (journal
	//  0x10), then snapshot world pos/orient of the type-28 entry
	//  node into local 14, compute the normalized delta from the
	//  params+0x40 world pos plus 5*up-vector, store it at entry
	//  +0x20, append via type-28 op 9, zero local 8, set entry
	//  mode 4 (journal 5) and clear the thread sleep flags;
	//  Decrease tail.
	static void State_638940(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type28 = (DataType*)GlobalScriptsArray[28];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& {
			return thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		auto slotF = [&](int index) -> float& {
			return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		const int argIndex = args ? *(const int*)args : 0;

		slot(9) = ListCount((uint32_t)slot(7), type28);
		if (argIndex < slot(9))
		{
			Node* const owner40 = ParamNode(node, 0x40);
			uint32_t prop62D = 0;
			GetProp_86A6A0(owner40, 0x62D, &prop62D);
			if (owner40)
				owner40->TriggerGlobalScript(0x148, nullptr);
			float bufFloat = slotF(10);

			if (!thread->HasCallStackRef())
			{
				Node* const cache438Node = CacheScriptNode;
				const uint32_t cache438 = ParamWord(CacheScriptNode, 0x438);
				if (cache438Node)
					cache438Node->_86B4B0(0xEE);
				int poll1 = 0;
				PollWord_869E80(owner40, 1, &poll1);
				int poll5 = 0;
				PollWord_869E80(owner40, 5, &poll5);
				const uint32_t chainEntry = ListElemWord(cache438, list65, poll1);
				if (chainEntry != 0 && poll5 != 0)
				{
					if (cache438Node)
						cache438Node->_86B4B0(0xEE);
					int poll1b = 0;
					PollWord_869E80(owner40, 1, &poll1b);
					const uint32_t elem = ListElemWord(cache438, list65, poll1b);
					const char* name = node ? node->GetName() : nullptr;
					int trigBuf[2] = {*(const int*)&bufFloat, (int)(uintptr_t)name};
					if (Node* const elemNode = (Node*)(uintptr_t)elem)
						elemNode->TriggerScript(0x44, 0x45, (const uint8_t*)trigBuf);
					slotF(10) = *(const float*)&trigBuf[0];
					bufFloat = slotF(10);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}

					int poll5b = 0;
					PollWord_869E80(owner40, 5, &poll5b);
					int poll16 = 0;
					PollWord_869E80(owner40, 0x10, &poll16);
					node->_86B4B0(0x10);
					int buf216[2] = {slot(10), poll16};
					if (list216)
						list216->PerformOperation(7, buf216);
					if (buf216[0] == -1)
					{
						int poll5c = 0;
						PollWord_869E80(owner40, 5, &poll5c);
						int poll16c = 0;
						PollWord_869E80(owner40, 0x10, &poll16c);
						node->_86B4B0(0x10);
						int buf216b[2] = {slot(10), poll16c};
						if (list216)
							list216->PerformOperation(9, buf216b);
					}
				}

				Vector4f worldPos;
				if (owner40)
					owner40->GetWorldPos(worldPos);
				slotF(0xB) = worldPos.x;
				slotF(0xC) = worldPos.y;
				slotF(0xD) = worldPos.z;

				if (!thread->HasCallStackRef())
				{
					const uint32_t entry = ListElemWord((uint32_t)slot(7), type28, argIndex);
					slot(0xE) = (int)entry;
					Node* const entryNode = EntryNode(entry);
					Vector4f entryPos;
					if (entryNode)
						entryNode->GetWorldPos(entryPos);
					SetEntryFloat(entry, 0x04, entryPos.x);
					SetEntryFloat(entry, 0x08, entryPos.y);
					SetEntryFloat(entry, 0x0C, entryPos.z);

					if (!thread->HasCallStackRef())
					{
						Orientation orient;
						if (entryNode)
							entryNode->GetWorldOrient((int*)&orient);
						SetEntryWord(entry, 0x10, ((const uint32_t*)&orient)[0]);
						SetEntryWord(entry, 0x14, ((const uint32_t*)&orient)[1]);
						SetEntryWord(entry, 0x18, ((const uint32_t*)&orient)[2]);
						SetEntryWord(entry, 0x1C, ((const uint32_t*)&orient)[3]);

						if (!thread->HasCallStackRef())
						{
							Vector4f entryPos2;
							if (entryNode)
								entryNode->GetWorldPos(entryPos2);
							float dx = entryPos2.x - slotF(0xB);
							float dy = entryPos2.y - slotF(0xC);
							float dz = entryPos2.z - slotF(0xD);
							const float len2 = dx * dx + dy * dy + dz * dz;
							if (len2 != 0.0f)
							{
								const float inv = 1.0f / sqrtf(len2);
								dx *= inv;
								dy *= inv;
								dz *= inv;
							}
							float upBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
							if (tBuiltin)
							{
								Vector4f upVec;
								tBuiltin->GetUpVector(upVec);
								upBuf[0] = upVec.x;
								upBuf[1] = upVec.y;
								upBuf[2] = upVec.z;
								upBuf[3] = upVec.a;
							}
							SetEntryFloat(entry, 0x20, upBuf[0] * 5.0f + dx * 5.0f);
							SetEntryFloat(entry, 0x24, upBuf[1] * 5.0f + dy * 5.0f);
							SetEntryFloat(entry, 0x28, upBuf[2] * 5.0f + dz * 5.0f);

							if (!thread->HasCallStackRef())
							{
								//  op9 struct shape: record pointer in pp[0],
								//  handle word in pp[1].
								uint32_t appendHandle = params[0x18 / sizeof(uint32_t)];
								int* buf28[2] = {(int*)(uintptr_t)entry, (int*)&appendHandle};
								if (type28)
									type28->PerformOperation(9, buf28);
								params[0x18 / sizeof(uint32_t)] = appendHandle;
								slot(8) = 0;
								node->_86B4B0(5);
								const uint32_t damageEntry = ListElemWord(
									params[0x18 / sizeof(uint32_t)],
									(DataType*)GlobalScriptsArray[253], argIndex);
								SetEntryWord(damageEntry, 0x30, 4);
								thread->SetFrameWait(-1);
								thread->SetSleepFlags(false, thread->IsSleepRealTime());
							}
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B0 (@0x638660): zero
	//  local 0; Decrease tail.
	static void State_638660(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B1 (@0x63FFF0): flag-
	//  clear every params+0x08 entry under Common (journals 1),
	//  run type-65 op 3 on params+0x08, fire TriggerScript
	//  (0x47, 0x48) on the parent, poll property 5 on the parent;
	//  when set, send -2 to the Cache params+0x290 node, run the
	//  @0x62F5D0 helper under Common, replace local 3 via
	//  GlobalScriptsArray[334] Delete and fire 0x1AE {local 3};
	//  then install the Handler_6385A0 -> Local_63FF90 pair in
	//  phase 0 against GlobalScriptsArray[286]; Decrease tail.
	static void State_63FFF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];

		node->_86B4B0(1);
		const int count = ListCount(params[0x08 / sizeof(uint32_t)], list65);
		thread->CurrentLocalSlot(1) = 0;
		//  Native reuses the loop's target slot as the send buffer for
		//  the -2 script below; lastElemWord tracks that last write.
		uint32_t lastElemWord = 0;
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(1);
			int slotWord = (int)ListElemWord(params[0x08 / sizeof(uint32_t)], list65, i);
			lastElemWord = (uint32_t)slotWord;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(1) += 1;
		}

		node->_86B4B0(1);
		{
			uint32_t listWord = params[0x08 / sizeof(uint32_t)];
			int* buf[1] = {(int*)&listWord};
			if (list65)
				list65->PerformOperation(3, buf);
		}
		if (Node* const parent = node->m_Parent)
			parent->TriggerScript(0x47, 0x48, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int poll5 = 0;
		PollWord_869E80(node->m_Parent, 5, &poll5);
		if (poll5 != 0)
		{
			int poll5b = 0;
			PollWord_869E80(node->m_Parent, 5, &poll5b);
			Node* const cache290 = ParamNode(CacheScriptNode, 0x290);
			uint32_t sendWord = lastElemWord;
			SendScript_869E60(cache290, -2, &sendWord);

			//  Native buffer is 3 words: {0, poll-5 word, send
			//  result}; @62F5D0 reads buf[1] as the probe node,
			//  buf[2] as the send-result gate and writes the truth
			//  list into buf[0].
			uint32_t helperBuf[3] = {0, (uint32_t)poll5b, sendWord};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F5D0(thread, helperBuf);

			if (type334)
				type334->Delete((char*)&thread->CurrentLocalSlot(3));
			thread->CurrentLocalSlot(3) = (int)helperBuf[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			int arg = thread->CurrentLocalSlot(3);
			node->TriggerGlobalScript(0x1AE, &arg);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_6385A0, 0, &Local_63FF90,
		                               node, (Scriptbaked*)GlobalScriptsArray[286]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B1 (@0x63FF60, handler
	//  Handler_63EAC0): install the Handler_63EAC0 ->
	//  Handler_63EAC0 pair in phase -1 against GlobalScriptsArray
	//  [286]; Decrease tail.
	static void State_63FF60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_63EAC0, -1, &Handler_63EAC0,
		                               node, (Scriptbaked*)GlobalScriptsArray[286]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B2 (@0x638800): journal
	//  5, set the args-indexed params+0x18 entry's mode (+0x30) to
	//  2 (journal 5), set its +0x20 float to 3.0f; Decrease tail.
	static void State_638800(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];
		const int index = args ? *(const int*)args : 0;

		node->_86B4B0(5);
		const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, index);
		SetEntryWord(entry, 0x30, 2);
		node->_86B4B0(5);
		const uint32_t entry2 = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, index);
		SetEntryFloat(entry2, 0x20, 3.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B3 (@0x638880): journal
	//  5, set the args-indexed params+0x18 entry's mode (+0x30) to
	//  3 (journal 5), set its +0x20 float to -4.0f; Decrease tail.
	static void State_638880(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];
		const int index = args ? *(const int*)args : 0;

		node->_86B4B0(5);
		const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, index);
		SetEntryWord(entry, 0x30, 3);
		node->_86B4B0(5);
		const uint32_t entry2 = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, index);
		SetEntryFloat(entry2, 0x20, -4.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B4 (@0x638900): journal
	//  5, zero the args-indexed params+0x18 entry's +0x20 float;
	//  Decrease tail.
	static void State_638900(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const type253 = (DataType*)GlobalScriptsArray[253];
		const int index = args ? *(const int*)args : 0;

		node->_86B4B0(5);
		const uint32_t entry = ListElemWord(params[0x18 / sizeof(uint32_t)], type253, index);
		SetEntryFloat(entry, 0x20, 0.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x6401C0): install
	//  the Handler_6384A0 -> Local_63FF90 pair in phase -1 against
	//  GlobalScriptsArray[286]; Decrease tail.
	static void State_6401C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6384A0, -1, &Local_63FF90,
		                               node, (Scriptbaked*)GlobalScriptsArray[286]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("damage_ctrl", "Node", false, true);
		inst->AddMember(0x6f2, nullptr, 0);
		inst->AddMember(0x6f3, nullptr, 0);
		inst->AddMember(0x6f4, nullptr, 0);
		inst->AddMember(0x645, nullptr, 0);
		inst->AddMember(0x6a5, nullptr, 0);
		inst->AddMember(0x6f5, nullptr, 0);
		inst->AddMember(0x6f6, (char*)"1.300000", 0);
		inst->AddMember(0x642, nullptr, 0);
		inst->AddMember(0x643, nullptr, 0);
		inst->AddMember(0x644, (char*)"9", 0);
		inst->AddMember(0x6f7, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x6f8, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x6f9, nullptr, 0);
		inst->AddMember(0x14c4, (char*)"true", 0);
		inst->SetField60(&Handler_6385A0);
		inst->AddMethod(0xc9, &Handler_63EAC0, &State_6398C0);
		inst->AddMethod(0x11e, &Handler_6384A0, &State_6401C0);
		inst->AddMethod(0x13a, &Handler_6385A0, &State_63EA80);
		inst->AddMethod(0x13d, &Handler_6385A0, &State_638680);
		inst->AddMethod(0x178, &Handler_63EAC0, &State_639190);
		inst->AddMethod(0x185, &Handler_63EAC0, &State_639810);
		inst->AddMethod(0x1af, &Handler_63EAC0, &State_638940);
		inst->AddMethod(0x1b0, &Handler_6385A0, &State_638660);
		inst->AddMethod(0x1b1, &Handler_6385A0, &State_63FFF0);
		inst->AddMethod(0x1b1, &Handler_63EAC0, &State_63FF60);
		inst->AddMethod(0x1b2, &Handler_63EAC0, &State_638800);
		inst->AddMethod(0x1b3, &Handler_63EAC0, &State_638880);
		inst->AddMethod(0x1b4, &Handler_63EAC0, &State_638900);
		inst->AddLocal(&Handler_6385A0, tINTEGER);
		inst->AddLocal(&Handler_6385A0, tINTEGER);
		inst->AddLocal(&Handler_6385A0, tINTEGER);
		inst->AddLocal(&Handler_6385A0, (DataType*)GlobalScriptsArray[334]);
		inst->AddLocal(&Handler_6384A0, nullptr);
		inst->AddLocal(&Local_63FF90, nullptr);
		inst->AddLocal(&Handler_63EAC0, tINTEGER);
		inst->AddLocal(&Handler_63EAC0, tINTEGER);
		inst->AddLocal(&Handler_63EAC0, tQUATERNION);
		inst->AddLocal(&Handler_63EAC0, (DataType*)GlobalScriptsArray[28]);
		inst->AddLocal(&Handler_63EAC0, (DataType*)GlobalScriptsArray[28]);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tINTEGER);
		inst->AddLocal(&Handler_63EAC0, tINTEGER);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, (DataType*)GlobalScriptsArray[273]);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tINTEGER);
		inst->AddLocal(&Handler_63EAC0, tEntity);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tVECTOR);
		inst->AddLocal(&Handler_63EAC0, tNUMBER);
		inst->AddLocal(&Handler_63EAC0, tINTEGER);
		inst->AddLocal(&Handler_63EAC0, (DataType*)GlobalScriptsArray[273]);
		inst->CalculateSize();
		return inst;
	};
};

damage_ctrl::Create();
