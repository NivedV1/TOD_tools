// master_control_decal_ctrl script class.
//
// Native ctor 0x73CC20 in TOD-GOG.exe (the
// "master_control_decal_ctrl" string at 0x9C6774 is pushed at
// 0x73CC4B and Scriptbaked ctor 0x48A530 is called at 0x73CC52
// with ("master_control_decal_ctrl" @0x9C6774, "Node" @0x9BDE64,
// 0, 1)); field_60 is stored at 0x73CC68:
// movl $0x7386D0,0x60(%esi)). Then 6 AddMember calls (0x48AF10;
// order/defaults unchanged below), 5 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 4 AddLocal
// calls (0x48A700; push order is type, proc). Local types are
// the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC4]=tTRUTH, [0xA3BC3C]=GlobalScriptsArray[294]
// ("s_waiting_blood_decal", ScriptDatabase.cpp).
//
// Registration shape: 5 methods, all on thread Proc_7386D0
// (field_60): 0x13A (State_738790), 0x13C (State_7387B0), 0x161
// (State_73CBF0), 0x42C (State_73C680), 0x42D (State_73C730);
// local-only proc 0x73C940 (installed by State_73CBF0 via
// StoreMethodInformation @0x48CE10, a2=0). This is the blood /
// waiting-decal controller: queued s_waiting_blood_decal entries
// are drained from the params+0x38 list (State_7387B0 clears it)
// into the decal spawn helper chain.
//
// Ported below: Proc_7386D0 (field_60), State_738790 (0x13A),
// State_7387B0 (0x13C), State_73CBF0 (0x161, installing
// Proc_73C940), State_73C680 (0x42C), State_73C730 (0x42D),
// Proc_73C940 (the blood-decal drain thread, states 0..5,
// jump table @0x73CBD4 -> 73C973, 73C9AA x2, 73CB62,
// 73C9D0 x2), Helper_73C320 (full: the averaged-direction
// TriggerGlobalScript(0x42B) send), and Helper_7387F0 in
// full: entry buffer setup, the probe-setup +
// Cache-bucket drain (0x73891F-0x738C22), the zero-direction
// test (0x738C22-0x738CD2), the nonzero-direction rotation
// writes (0x738CD2-0x73982C, journals 1-4), the
// zero-direction quat segment (0x739831-0x73A96C, alt
// segment 0x73A971-0x73AF9B, params+0x2C store
// 0x73AF9C-0x73AFC6) and the four cast segments
// (0x73AFC9-0x73C313: TriggerScript 0x47/0xB1 casts from
// params+0x08/+0x14/+0x20/+0x2C with probe normal/contact
// polls; result buf[0] = 1 only on the cast-4 dot pass).
// Native code dereferences the current node
// and params unchecked; null guards in this file are
// port-side. StoreMethodInformation wrapper verified in
// GOG: 0x48CE10 forwards with a2=0 into 0x48CD70, modelled
// with the repo StoreMethodInformation convention. ListType
// (GlobalScriptsArray[5] list(s_waiting_blood_decal)) args are
// pointers to words in this port.
#include <cstddef>
#include <cmath>
#include <cstring>

class master_control_decal_ctrl : public Scriptbaked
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

	// Purpose: node-pointer param word by byte offset, or null
	// when the word is not a registered node.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	// Purpose: raw param word by byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	// Purpose: raw param word store by byte offset.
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

	// Purpose: script-local modelling of the native StructType
	// ops on the s_waiting_blood_decal local
	// (GlobalScriptsArray[294]; fields position(vector),
	// normal(vector), size(number), type(integer), probe(Entity),
	// ignore(Entity) -- ScriptDatabase.cpp): ReturnNew is a
	// zeroed buffer (vector/quaternion zeroed, entity no-op,
	// number/integer 0) and Delete frees the buffer only (the
	// per-field native Delete is a no-op for these field types).
	// Buffers are new[]'d here (native uses the game allocator;
	// not script-observable), as in master_control_load_ctrl's
	// BlockLoadNew/Delete.
	static uint32_t* WaitingBloodNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[294];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	// Purpose: free a WaitingBloodNew buffer (native
	// StructType::Delete @0x87AE10 model; the slot itself is not
	// nulled, as native).
	static void WaitingBloodDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		delete[] buf;
	}

	// Purpose: clear the GlobalScriptsArray[5]
	// list(s_waiting_blood_decal) at the given word (native
	// vtable+0x44 PerformOperation(3) model; repo
	// pointers-to-words convention for the pp array).
	static void WaitingBloodListClear(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[5];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}

	// Purpose: s_genericres slot (GlobalScriptsArray[255], two
	// entity words) ReturnNew (@0x87AE70) for Helper_7387F0's
	// stack slot (native slot at frame+0xA0, inside the zeroed
	// 43-word buffer; the slot holds a heap buffer pointer,
	// modelled as in master_control_load_ctrl BlockLoadNew).
	static uint32_t* GenericResNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[255];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	// Purpose: free a GenericResNew buffer (native
	// StructType::Delete @0x87AE10 model; the slot itself is
	// not nulled, as native).
	static void GenericResDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		delete[] buf;
	}
	// Purpose: deep-copy srcWords (one s_genericres element,
	// GlobalScriptsArray[255] Size words) into slot, replacing
	// slot's buffer (native StructType::Clone @0x87AD80 model:
	// allocates the destination buffer, per-field clones from
	// the source; entity fields copy by value, so a memcpy of
	// Size words is the observable effect). The old buffer is
	// freed first, as at Helper_7387F0's loop Clone site
	// (Delete @0x738AEE then Clone @0x738B2D).
	static uint32_t* GenericResCloneInto(int& slot, const uint32_t* srcWords)
	{
		GenericResDelete(slot);
		DataType* const type = (DataType*)GlobalScriptsArray[255];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		slot = (int)(uintptr_t)buf;
		return buf;
	}

	// Purpose: deep-copy one s_waiting_blood_decal element
	// (GlobalScriptsArray[294]; position/normal vectors, size
	// number, type integer, probe/ignore entities -- all
	// value types) into a fresh buffer (native StructType::
	// Clone @0x87AD80 model for Proc_73C940's element-0 clone;
	// entity fields are no-op clones, so a Size-word memcpy
	// is the observable effect, as in WaitingBloodNew).
	static uint32_t* WaitingBloodCloneWords(const uint32_t* srcWords)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[294];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		return buf;
	}

	// Purpose: list(s_waiting_blood_decal)
	// (GlobalScriptsArray[5]) ops in repo PerformOperation
	// conventions (5 size, 10 index-read, 4 erase-at), as in
	// master_control_load_ctrl BlockList*.
	static int WaitingBloodListCount(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[5];
		if (!listType)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&listWord };
		listType->PerformOperation(5, pp);
		return count;
	}
	static void WaitingBloodListIndexWords(const uint32_t listWord, const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[5];
		if (!listType)
			return;
		int idx = index;
		int* pp[3] = { (int*)out, &idx, (int*)&listWord };
		listType->PerformOperation(10, pp);
	}
	static void WaitingBloodListEraseAt(const uint32_t listWord, const int index)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[5];
		if (!listType)
			return;
		int idx = index;
		int* pp[2] = { &idx, (int*)&listWord };
		listType->PerformOperation(4, pp);
	}
	// Purpose: script-local modelling of the native
	// list(s_waiting_blood_decal) op9 push in State_73C730
	// (@0x73C8BF: push {structWord, listWord}, op 9). Native
	// ListType op9 appends a deep clone of the pointed-to
	// struct (element Clone per-field); the repo ListType op9
	// shallow-Clones from the params array itself, so this is
	// modelled as: op9-push a placeholder element, then
	// op11-assign the WaitingBloodCloneWords deep clone into
	// it (master_control_load_ctrl BlockLoadListPushClone
	// precedent; the placeholder buffer is freed after the
	// assign and the element owns the clone).
	static void WaitingBloodListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[5];
		if (!listType)
			return;
		uint32_t* const clone = WaitingBloodCloneWords(srcWords);
		uint32_t word = listWord;
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(uintptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		const int lastIndex = WaitingBloodListCount(listWord) - 1;
		if (lastIndex >= 0)
		{
			int idx = lastIndex;
			int* pp[3] = { &idx, (int*)clone, (int*)&word };
			listType->PerformOperation(11, pp);
		}
		delete[] clone;
	}

	// Purpose: element word of list(entity)
	// (GlobalScriptsArray[65]) at index via op10 read, for
	// Helper_73C320's Cache params+0x3F4 bucket walk (native
	// buffer walk *(*(list+4)+4) + elemSize*index*4 with
	// elemSize from [GlobalScriptsArray[65]+0x24]).
	static Node* CacheEntityListElementAt(const int index)
	{
		Node* const cacheNode = CacheScriptNode;
		const uint32_t listWord = ParamWord(cacheNode, 0x3F4);
		if (!listWord || index < 0)
			return nullptr;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return nullptr;
		uint32_t out = 0;
		uint32_t word = listWord;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		Node* const result = (Node*)(uintptr_t)out;
		return IsRegisteredNode(result) ? result : nullptr;
	}

	// Native 0x7386D0 (field_60; thread handler for methods
	// 0x13A/0x13C/0x161/0x42C/0x42D, AddLocal x3: local0
	// tINTEGER, local1 tTRUTH, local2 s_waiting_blood_decal),
	// 0x7386D0-0x738786 ret, int3 pad to 0x738790; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state; edi = locals base
	// + CurrentLocalOffset*4 throughout).
	// Purpose: the decal controller's idle park: state 0 adjusts
	// the stack by 3, ReturnNews the local2 struct via
	// GlobalScriptsArray[294] (0x87AE70) and parks (state 1,
	// Sleeping set / SleepRealTime clear, scene-time read,
	// deadline -1); states 1/2 gate pop(2) (-1 pops with the
	// struct Delete (0x87AE10) on local2 and StackSize -= 3,
	// 1 returns, else parks); other states pop the same way.
	static void Proc_7386D0(ScriptThread* t)
	{
		Trace("[master_control_decal_ctrl] thread 0x7386d0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			WaitingBloodDelete(t->CurrentLocalSlot(2));
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(3);
			WaitingBloodNew(t->CurrentLocalSlot(2));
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
		t->SetSleepFlags(true, false);
		t->GetSceneTime();
		t->SetSleepUntil(-1);
	}

	// Purpose: build the orientation quaternion for a
	// direction vector in place in a 7-word message buffer
	// (native helper @0x629AD0, local copy as in
	// character_Combat_Move_ctrl's deathpose copy; the
	// database_decal original is included after this file):
	// reads the direction at buf[4..6], builds an
	// orthonormal basis (n1 = normalize(Right x dir),
	// falling back to Up x dir while |cross|^2 < 0.9f
	// [0x9B38F0]; n2 = n1 x dir), forms the rotation matrix
	// with rows (n2, n1, dir) and converts it to a
	// quaternion with the trace-based matrix-to-quaternion
	// conversion (@0x46BB10), writing buf[0..3] = (x,y,z,w).
	// The thread argument is unused by the math (the native
	// body reads only buf).
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		const float vx = buf[4], vy = buf[5], vz = buf[6];
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			cx = vz;
			cy = 0.0f;
			cz = -vx;
			len2 = cx * cx + cy * cy + cz * cz;
		}
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			cx *= invLen;
			cy *= invLen;
			cz *= invLen;
		}
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;
		const float m00 = nx, m01 = ny, m02 = nz;
		const float m10 = cx, m11 = cy, m12 = cz;
		const float m20 = vx, m21 = vy, m22 = vz;
		float qx, qy, qz, qw;
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float invS = 0.5f / s;
			qx = (m21 - m12) * invS;
			qy = (m02 - m20) * invS;
			qz = (m10 - m01) * invS;
			qw = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(1.0f + m00 - m11 - m22);
			const float invS = 0.5f / s;
			qw = (m21 - m12) * invS;
			qx = 0.5f * s;
			qy = (m01 + m10) * invS;
			qz = (m02 + m20) * invS;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(1.0f + m11 - m00 - m22);
			const float invS = 0.5f / s;
			qw = (m02 - m20) * invS;
			qx = (m01 + m10) * invS;
			qy = 0.5f * s;
			qz = (m12 + m21) * invS;
		}
		else
		{
			const float s = sqrtf(1.0f + m22 - m00 - m11);
			const float invS = 0.5f / s;
			qw = (m10 - m01) * invS;
			qx = (m02 + m20) * invS;
			qy = (m12 + m21) * invS;
			qz = 0.5f * s;
		}
		buf[0] = qx;
		buf[1] = qy;
		buf[2] = qz;
		buf[3] = qw;
	}

	// Native 0x7387F0 (cdecl (thread, buf), Helper_7387F0),
	// 0x7387F0-0x73C313 ret. Callees
	// (full native census): _86B4B0 x18, TriggerScript
	// @0x86A2B0 x8, CopyVec4_70 @0x496C60 x4, CopyVec4_60
	// @0x91CD80 x4, vec3 copy @0x484ED0 x4, StructDelete
	// @0x87AE10 x3, StructReturnNew @0x87AE70 x2,
	// GetSharedProbe @0x88C790, TriggerGlobalScript
	// @0x86A340, SetPos @0x88D6C0, CallPropertySetter
	// @0x86A6C0, StructClone @0x87AD80, Helper_629AD0
	// @0x629AD0. Purpose (native): the blood-decal spawn
	// engine for one queued s_waiting_blood_decal entry. buf
	// layout (word indices): [0] result out, [1..3] position
	// vector, [4..6] normal vector, [7..9] direction vector,
	// [10] scale float, [11] probe/target node word (0 =
	// acquire the current node's shared probe), [12] extra
	// trigger word, [13] trailing 0. Ported segments, in
	// address order:
	//   entry (0x7387F0-0x73890D): zeroes a 43-word stack
	//     buffer B (slot at B[2] holds the s_genericres
	//     buffer), ReturnNews it, seeds the identity quat at
	//     B[18..21] from [0x9B70D4..0x9B70E0], snapshots
	//     buf[4..6] into the F+0x30 vec4 temp and sets
	//     B[0] = (0.5f [0x9B37C8] > buf[5]) ? 1 : 0.
	//   probe setup + bucket drain (0x73891F-0x738C22, only
	//     when buf[11] == 0): GetSharedProbe, bail on saved
	//     callstack, TriggerGlobalScript(0xB8, 0) on the
	//     probe (each send bail-checked against
	//     [thread+0x3C]), SetPos to (buf[1..3], 0),
	//     probe word+0xF0 = 0.0f, CallPropertySetter(0xF3,
	//     &buf[10]) on the probe, probe word+0xE8 =
	//     Common params[0xBC] word, TriggerScript(0x3A,
	//     0x3A, {Common params[0x84], buf[1..3]}) on the
	//     probe; then Delete+ReturnNew the slot, counter
	//     -1, and loop: journal 4 on the Cache
	//     params[0x254] node's params[0x40] node, counter++,
	//     bound = words of outer element 1 (native
	//     buffer[elemSize] walk over the
	//     params[0x14] list(list(s_genericres)) word) /
	//     [GlobalScriptsArray[336]+0x24]; while counter <
	//     bound: clone inner element[counter] into the
	//     slot and, when its word0 is nonzero,
	//     TriggerScript(0x3A, 0x3A, {word0, buf[1..3]}) on
	//     the probe. After the loop: buf[12] nonzero sends
	//     TriggerScript(0x3A, 0x3A, {buf[12], buf[1..3]}),
	//     then TriggerScript(0x44, 0xAE, 0) on the probe.
	//     When buf[11] != 0 the target is that word and
	//     this whole segment is skipped (0x738C1B).
	//   direction test + rotation (0x738C22-0x73982C):
	//     B[4] = 1, snapshot the direction vec4 temp; when
	//     buf[7..9] is the zero vector (or ordered-equal
	//     zero) control goes to the zero-direction segment
	//     at 0x739831. Otherwise, with N = buf[4..6],
	//     D = buf[7..9], A = cross(D, N), Bv = cross(A, N),
	//     SS = buf[10] * 0.8f [0x9B3B80]: journal 1 and
	//     params+0x08 = buf[1..3]; journal 2 and
	//     params+0x08 += SS * (-|N|^2 * A - Bv); journal 3
	//     and params+0x20 = params+0x08 + SS * (|N|^2 * A
	//     - Bv); journal 4 and params+0x08 += -2 * SS * Bv
	//     (cross-product forms verified against the native
	//     SSE sequences by symbolic simplification).
	//   zero-direction segment (0x739831-0x73A96C, alt
	//     0x73A971-0x73AF9B, store 0x73AF9C-0x73AFC6):
	//     B[4] = 0, Helper_629AD0 builds a quat from
	//     buf[4..6] into the F+0x30 buffer (CurrentScriptNode
	//     = Common for the call, left set natively), the
	//     quat is stored over B[18..21] and x87-normalized
	//     (length sum ((w*w+z*z)+y*y)+x*x, 1.0f [0x9B33EC]
	//     / sqrt). With P = buf[1..3], s = buf[10],
	//     RA = |qRaw| * rotate((1,0,0), conj(qn)) and
	//     RB = |qRaw| * rotate((0,1,0), conj(qn)) (the
	//     conjugated-xyz expansion; the |qRaw| factor comes
	//     from the native mix of normalized and raw reads,
	//     verified numerically), gated by B[0] and
	//     buf[13] == 3: main path (B[0] != 0 and != 3,
	//     journals 1-4 @0x73A28F/@0x73A483/@0x73A610/
	//     @0x73A7A4) writes params+0x08 = P +
	//     RA*(s*0.6f)*0.6f [0x9BE5B4], params+0x14 = P +
	//     RB*s, params+0x20 = P - RB*s and temps
	//     P - RA*(s*0.6f)*0.6f, then jmp 0x73AF9C; alt
	//     path (journals @0x73A98B/@0x73AB16/@0x73ACA4/
	//     @0x73AE38) writes the same shape with
	//     RA*(s*0.8f) [0x9B3B80] and falls through into
	//     the params+0x2C store (temps -> params+0x2C).
	//   cast segments (0x73AFC9-0x73C313): N * 0.2f
	//     [0x9B3B90] into B[28..30], target word+0xF0 =
	//     0.0f, bail check, B[4] dispatch (nonzero path
	//     jumps straight to cast 2 @0x73B576; the jmp at
	//     0x73982C ends the nonzero rotation segment).
	//     Each cast builds {A-N02, -1, A+N02, A-N02} (8
	//     words, A = params+0x08/+0x14/+0x20/+0x2C vec,
	//     N02 = N*0.2f), sends TriggerScript(0x47, 0xB1,
	//     buf) @0x73B375/@0x73B813/@0x73BCAD/@0x73C11E on
	//     the target, misses to the B[31] test when buf[0]
	//     is 0 or either target word+0x80/+0x84 node's
	//     word+0x28 bit (0xFFF>>1)&1 is set, else polls
	//     CopyVec4_70 (normal) / CopyVec4_60 (contact)
	//     @0x496C60/@0x91CD80, journals 1-4, stores the
	//     contact into A (params+0x08/+0x14/+0x20/+0x2C),
	//     and passes on when normal . N > 0.9f
	//     [0x9B38F0]. B[31] (F+0x114) is reset at each
	//     cast entry (@0x73B0F3/@0x73B591/@0x73BA2E/
	//     @0x73BEA1) and tested on miss (@0x73B55D/
	//     @0x73BA04/@0x73BE70); cast 3/4 also route the
	//     probe vec3s through @0x484ED0 copies into
	//     F+0x74 before the contact store. Only the
	//     cast-4 dot pass (@0x73C2D2: dot <= 0.9f goes to
	//     the epilogue flag test @0x73C2E1) sets result
	//     buf[0] = 1 (@0x73C2F0); every miss/dot-fail
	//     reaches buf[0] = 0 @0x73B568 or the same flag
	//     test, then the shared epilogue Delete
	//     @0x73C2F6-0x73C313. Bailouts to @0x73C2F6
	//     (saved callstack) run the Delete with buf[0]
	//     untouched.
	static void Helper_7387F0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bufF = [&](int byteOff) -> float&
		{
			return *reinterpret_cast<float*>(&buf[byteOff / 4]);
		};
		auto paramF = [&](Node* n, int byteOff) -> float&
		{
			return *reinterpret_cast<float*>(&n->m_Parameters[byteOff / 4]);
		};
		auto savedBail = [&]() -> bool
		{
			return t && t->HasSavedCallStack();
		};

		//  Entry: 43-word zeroed stack buffer (native rep
		//  stos 0x2B at F+0x98), slot ReturnNew, identity
		//  quat seed and B[0] from buf[5] vs 0.5f.
		uint32_t stackB[43] = {};
		int genericSlot = 0;
		GenericResNew(genericSlot);
		stackB[18] = 0;
		stackB[19] = 0;
		stackB[20] = 0;
		stackB[21] = 0x3F800000;
		float vec30[4] = { bufF(0x10), bufF(0x14), bufF(0x18), 0.0f };
		stackB[0] = (0.5f > bufF(0x14)) ? 1 : 0;
		Node* targetNode = nullptr;
		auto finishDelete = [&]()
		{
			GenericResDelete(genericSlot);
		};

		if (buf[11] != 0)
		{
			//  Direct target word (0x738C1B): no probe
			//  setup; B[1] (F+0x9C) holds the word.
			stackB[1] = buf[11];
			targetNode = (Node*)(uintptr_t)buf[11];
		}
		else
		{
			//  Probe setup (0x73891F-0x738A41).
			CollisionProbe* probe = nullptr;
			if (node)
				node->GetSharedProbe(&probe);
			targetNode = (Node*)(uintptr_t)probe;
			stackB[1] = (uint32_t)(uintptr_t)targetNode;
			if (savedBail())
			{
				finishDelete();
				return;
			}
			if (targetNode)
				targetNode->TriggerGlobalScript(0xB8, nullptr);
			if (savedBail())
			{
				finishDelete();
				return;
			}
			vec30[0] = bufF(0x04);
			vec30[1] = bufF(0x08);
			vec30[2] = bufF(0x0C);
			vec30[3] = 0.0f;
			uint32_t trigParams[4] = { 0, 0, 0, 0 };
			trigParams[1] = buf[1];
			trigParams[2] = buf[2];
			trigParams[3] = buf[3];
			if (targetNode)
			{
				Vector4f probePos;
				probePos.x = vec30[0];
				probePos.y = vec30[1];
				probePos.z = vec30[2];
				probePos.a = vec30[3];
				targetNode->SetPos(probePos);
			}
			if (targetNode)
				*(float*)((char*)targetNode + 0xF0) = 0.0f;
			if (savedBail())
			{
				finishDelete();
				return;
			}
			if (targetNode)
				targetNode->CallPropertySetter(0xF3, &bufF(0x28));
			if (targetNode)
				*(uint32_t*)((char*)targetNode + 0xE8) = ParamWord(CommonScriptNode, 0xBC);
			if (savedBail())
			{
				finishDelete();
				return;
			}
			trigParams[0] = ParamWord(CommonScriptNode, 0x84);
			if (targetNode)
				targetNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigParams);
			if (savedBail())
			{
				finishDelete();
				return;
			}

			//  Bucket drain (0x738A51-0x738BC4): loop over
			//  outer element 1 of the Cache bucket node's
			//  params+0x14 list(list(s_genericres)).
			GenericResDelete(genericSlot);
			GenericResNew(genericSlot);
			int counter = -1;
			while (true)
			{
				Node* const bucket254 = ParamNode(CacheScriptNode, 0x254);
				Node* const journalNode = bucket254 ? ParamNode(bucket254, 0x40) : nullptr;
				Marker(journalNode, 4);
				++counter;
				uint32_t innerWord = 0;
				int bound = 0;
				if (journalNode)
				{
					const uint32_t outerWord = ParamWord(journalNode, 0x14);
					DataType* const outerType = (DataType*)GlobalScriptsArray[403];
					DataType* const innerType = (DataType*)GlobalScriptsArray[336];
					if (outerWord && outerType && innerType)
					{
						uint32_t word = outerWord;
						int idx = 1;
						int* pp[3] = { (int*)&innerWord, &idx, (int*)&word };
						outerType->PerformOperation(10, pp);
						if (innerWord)
						{
							int count = 0;
							int* pp2[2] = { &count, (int*)&innerWord };
							innerType->PerformOperation(5, pp2);
							bound = count;
						}
					}
				}
				if (counter >= bound)
					break;
				uint32_t elemWords[2] = { 0, 0 };
				{
					DataType* const innerType = (DataType*)GlobalScriptsArray[336];
					if (innerWord && innerType)
					{
						int idx = counter;
						int* pp[3] = { (int*)elemWords, &idx, (int*)&innerWord };
						innerType->PerformOperation(10, pp);
					}
				}
				GenericResCloneInto(genericSlot, elemWords);
				uint32_t* const genericBuf = (uint32_t*)(uintptr_t)(uint32_t)genericSlot;
				if (genericBuf && genericBuf[0] != 0)
				{
					trigParams[0] = genericBuf[0];
					if (targetNode)
						targetNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigParams);
					if (savedBail())
					{
						finishDelete();
						return;
					}
				}
			}
			if (buf[12] != 0)
			{
				trigParams[0] = buf[12];
				if (targetNode)
					targetNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigParams);
				if (savedBail())
				{
					finishDelete();
					return;
				}
			}
			if (targetNode)
				targetNode->TriggerScript(0x44, 0xAE, nullptr);
			if (savedBail())
			{
				finishDelete();
				return;
			}
			(void)vec30;
		}

		//  Direction test (0x738C22-0x738CD2): B[4] = 1;
		//  the zero vector (ordered) takes the quat segment
		//  at 0x739831, any nonzero or unordered component
		//  falls into the rotation below.
		stackB[4] = 1;
		const bool dirZero = (bufF(0x1C) == 0.0f) && (bufF(0x20) == 0.0f) && (bufF(0x24) == 0.0f);
		auto paramVec = [&](int byteOff, float outVec[3])
		{
			for (int i = 0; i < 3; ++i)
				outVec[i] = (node && node->m_Parameters) ? paramF(node, byteOff + i * 4) : 0.0f;
		};
		auto setParamVec = [&](int byteOff, const float inVec[3])
		{
			if (!node || !node->m_Parameters)
				return;
			for (int i = 0; i < 3; ++i)
				paramF(node, byteOff + i * 4) = inVec[i];
		};
		if (dirZero)
		{
			//  Zero-direction quat segment (0x739831-
			//  0x73A96C; alt 0x73A971-0x73AF9B): B[4] = 0
			//  (0x739850), Helper_629AD0 quat from
			//  buf[4..6], stored over B[18..21],
			//  x87-normalized, RA/RB inverse rotations of
			//  the unit x/y axes (conjugated xyz), gated
			//  journal writes, then params+0x2C store at
			//  0x73AF9C. Native leaves CurrentScriptNode
			//  = Common after this segment.
			stackB[4] = 0;
			float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, bufF(0x10), bufF(0x14), bufF(0x18) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(t, qbuf);
			const float qx = qbuf[0], qy = qbuf[1], qz = qbuf[2], qw = qbuf[3];
			stackB[18] = *(const uint32_t*)&qx;
			stackB[19] = *(const uint32_t*)&qy;
			stackB[20] = *(const uint32_t*)&qz;
			stackB[21] = *(const uint32_t*)&qw;
			if (savedBail())
			{
				finishDelete();
				return;
			}
			const float len2 = ((qw * qw + qz * qz) + qy * qy) + qx * qx;
			const float rawLen = sqrtf(len2);
			const float invLen = (rawLen != 0.0f) ? 1.0f / rawLen : 0.0f;
			const float qnx = qx * invLen, qny = qy * invLen, qnz = qz * invLen, qnw = qw * invLen;
			auto rotConj = [&](const float v[3], float outVec[3])
			{
				const float cvx = -qnx, cvy = -qny, cvz = -qnz;
				const float tx = 2.0f * (cvy * v[2] - cvz * v[1]);
				const float ty = 2.0f * (cvz * v[0] - cvx * v[2]);
				const float tz = 2.0f * (cvx * v[1] - cvy * v[0]);
				outVec[0] = v[0] + qnw * tx + (cvy * tz - cvz * ty);
				outVec[1] = v[1] + qnw * ty + (cvz * tx - cvx * tz);
				outVec[2] = v[2] + qnw * tz + (cvx * ty - cvy * tx);
			};
			const float unitX[3] = { 1.0f, 0.0f, 0.0f };
			const float unitY[3] = { 0.0f, 1.0f, 0.0f };
			float rA[3] = {}, rB[3] = {};
			rotConj(unitX, rA);
			rotConj(unitY, rB);
			for (int i = 0; i < 3; ++i)
			{
				rA[i] *= rawLen;
				rB[i] *= rawLen;
			}
			const float posVec[3] = { bufF(0x04), bufF(0x08), bufF(0x0C) };
			const float scaleS = bufF(0x28);
			float vecOut[3] = {};
			float temps2C[3] = {};
			if (stackB[0] != 0 && buf[13] != 3)
			{
				const float ss06 = scaleS * 0.6f;
				Marker(node, 1);
				for (int i = 0; i < 3; ++i)
					vecOut[i] = posVec[i] + rA[i] * ss06 * 0.6f;
				setParamVec(0x08, vecOut);
				Marker(node, 2);
				for (int i = 0; i < 3; ++i)
					vecOut[i] = posVec[i] + scaleS * rB[i];
				setParamVec(0x14, vecOut);
				Marker(node, 3);
				for (int i = 0; i < 3; ++i)
					vecOut[i] = posVec[i] - scaleS * rB[i];
				setParamVec(0x20, vecOut);
				Marker(node, 4);
				for (int i = 0; i < 3; ++i)
					temps2C[i] = posVec[i] - rA[i] * ss06 * 0.6f;
			}
			else
			{
				const float ss08 = scaleS * 0.8f;
				Marker(node, 1);
				for (int i = 0; i < 3; ++i)
					vecOut[i] = posVec[i] + rA[i] * ss08;
				setParamVec(0x08, vecOut);
				Marker(node, 2);
				for (int i = 0; i < 3; ++i)
					vecOut[i] = posVec[i] + rB[i] * scaleS;
				setParamVec(0x14, vecOut);
				Marker(node, 3);
				for (int i = 0; i < 3; ++i)
					vecOut[i] = posVec[i] - rB[i] * scaleS;
				setParamVec(0x20, vecOut);
				Marker(node, 4);
				for (int i = 0; i < 3; ++i)
					temps2C[i] = posVec[i] - rA[i] * ss08;
			}
			setParamVec(0x2C, temps2C);
		}
		else if (node && node->m_Parameters)
		{
			const float nx = bufF(0x10), ny = bufF(0x14), nz = bufF(0x18);
			const float dx = bufF(0x1C), dy = bufF(0x20), dz = bufF(0x24);
			const float ss = bufF(0x28) * 0.8f;
			const float ax = dy * nz - dz * ny;
			const float ay = dz * nx - dx * nz;
			const float az = dx * ny - dy * nx;
			const float bx = ay * nz - az * ny;
			const float by = az * nx - ax * nz;
			const float bz = ax * ny - ay * nx;
			const float n2 = nx * nx + ny * ny + nz * nz;
			auto p8 = [&](int comp) -> float&
			{
				return paramF(node, 0x08 + comp * 4);
			};
			Marker(node, 1);
			p8(0) = bufF(0x04);
			p8(1) = bufF(0x08);
			p8(2) = bufF(0x0C);
			Marker(node, 2);
			p8(0) += ss * (-n2 * ax - bx);
			p8(1) += ss * (-n2 * ay - by);
			p8(2) += ss * (-n2 * az - bz);
			Marker(node, 3);
			paramF(node, 0x20) = p8(0) + ss * (n2 * ax - bx);
			paramF(node, 0x24) = p8(1) + ss * (n2 * ay - by);
			paramF(node, 0x28) = p8(2) + ss * (n2 * az - bz);
			Marker(node, 4);
			p8(0) += (-bx * ss) * 2.0f;
			p8(1) += (-by * ss) * 2.0f;
			p8(2) += (-bz * ss) * 2.0f;
		}
		//  Cast segment head (0x73AFC9-0x73B0D2): N * 0.2f
		//  temps into B[28..30], target word+0xF0 = 0.0f,
		//  bail check, B[4] dispatch (nonzero path jumps
		//  straight to cast 2 at 0x73B576).
		const float n02[3] = { bufF(0x10) * 0.2f, bufF(0x14) * 0.2f, bufF(0x18) * 0.2f };
		for (int i = 0; i < 3; ++i)
			stackB[28 + i] = *(const uint32_t*)&n02[i];
		if (targetNode)
			*(float*)((char*)targetNode + 0xF0) = 0.0f;
		if (savedBail())
		{
			finishDelete();
			return;
		}
		CollisionProbe* const targetProbe = (CollisionProbe*)(uintptr_t)stackB[1];
		auto targetFlagBit = [&](int byteOff) -> bool
		{
			if (!targetNode)
				return false;
			const uint32_t inner = *(const uint32_t*)((const char*)targetNode + byteOff);
			if (!inner)
				return false;
			const uint32_t flags = *(const uint32_t*)((const char*)(uintptr_t)inner + 0x28);
			return (((flags & 0xFFF) >> 1) & 1) != 0;
		};
		//  One cast block (casts 1-3 shape): reset B[31],
		//  TriggerScript(0x47, 0xB1) from params vec at
		//  aOff, miss on zero result or either flag bit,
		//  else poll normal/contact, journal, store the
		//  contact into A, and pass on dot > 0.9f. Returns
		//  true when the helper is finished (result 0
		//  written + epilogue Delete run).
		auto runCast = [&](int aOff, int journalId, int dotKind) -> bool
		{
			stackB[31] = 0;
			float aVec[3] = {};
			paramVec(aOff, aVec);
			uint32_t castBuf[8];
			auto setCastF = [&](int i, float v)
			{
				*reinterpret_cast<float*>(&castBuf[i]) = v;
			};
			setCastF(0, aVec[0] - n02[0]);
			castBuf[1] = 0xFFFFFFFF;
			setCastF(2, aVec[0] + n02[0]);
			setCastF(3, aVec[1] + n02[1]);
			setCastF(4, aVec[2] + n02[2]);
			setCastF(5, aVec[0] - n02[0]);
			setCastF(6, aVec[1] - n02[1]);
			setCastF(7, aVec[2] - n02[2]);
			if (targetNode)
				targetNode->TriggerScript(0x47, 0xB1, (const uint8_t*)castBuf);
			auto missFinish = [&]() -> bool
			{
				if (stackB[31] == 0)
				{
					buf[0] = 0;
					finishDelete();
					return true;
				}
				return false;
			};
			if (castBuf[0] == 0 || targetFlagBit(0x80) || targetFlagBit(0x84))
				return missFinish();
			Vector4f normalVec;
			Vector4f contactVec;
			if (targetProbe)
			{
				targetProbe->GetClosestNormal(normalVec);
				targetProbe->GetContactPos(contactVec);
			}
			Marker(node, (uint32_t)journalId);
			const float contactOut[3] = { contactVec.x, contactVec.y, contactVec.z };
			setParamVec(aOff, contactOut);
			const float nx = bufF(0x10), ny = bufF(0x14), nz = bufF(0x18);
			float dot = 0.0f;
			if (dotKind == 1)
				dot = ((normalVec.x * nx + normalVec.z * nz) + normalVec.y * ny);
			else if (dotKind == 3)
				dot = ((normalVec.y * ny + normalVec.z * nz) + normalVec.x * nx);
			else
				dot = ((normalVec.z * nz + normalVec.y * ny) + normalVec.x * nx);
			if (dot > 0.9f)
				return false;
			return missFinish();
		};
		if (stackB[4] == 0 && runCast(0x08, 1, 1))
			return;
		if (runCast(0x14, 2, 1))
			return;
		if (runCast(0x20, 3, 3))
			return;
		//  Cast 4 (0x73BE7F-0x73C2F0): same shape from
		//  params+0x2C with the vec3-copy polls; miss and
		//  dot-fail go to the epilogue flag test
		//  @0x73C2E1, dot pass sets B[31] = 1 and result 1.
		{
			stackB[31] = 0;
			float aVec[3] = {};
			paramVec(0x2C, aVec);
			uint32_t castBuf[8];
			auto setCastF = [&](int i, float v)
			{
				*reinterpret_cast<float*>(&castBuf[i]) = v;
			};
			setCastF(0, aVec[0] - n02[0]);
			castBuf[1] = 0xFFFFFFFF;
			setCastF(2, aVec[0] + n02[0]);
			setCastF(3, aVec[1] + n02[1]);
			setCastF(4, aVec[2] + n02[2]);
			setCastF(5, aVec[0] - n02[0]);
			setCastF(6, aVec[1] - n02[1]);
			setCastF(7, aVec[2] - n02[2]);
			if (targetNode)
				targetNode->TriggerScript(0x47, 0xB1, (const uint8_t*)castBuf);
			bool hit = (castBuf[0] != 0) && !targetFlagBit(0x80) && !targetFlagBit(0x84);
			float dot = 0.0f;
			if (hit)
			{
				Vector4f normalVec;
				Vector4f contactVec;
				if (targetProbe)
				{
					targetProbe->GetClosestNormal(normalVec);
					targetProbe->GetContactPos(contactVec);
				}
				Marker(node, 4);
				const float contactOut[3] = { contactVec.x, contactVec.y, contactVec.z };
				setParamVec(0x2C, contactOut);
				const float nx = bufF(0x10), ny = bufF(0x14), nz = bufF(0x18);
				dot = ((normalVec.z * nz + normalVec.y * ny) + normalVec.x * nx);
				hit = dot > 0.9f;
			}
			if (hit)
				stackB[31] = 1;
			buf[0] = (stackB[31] != 0) ? 1 : 0;
			finishDelete();
		}
	}

	// Native 0x73C320 (cdecl (thread, buf), Helper_73C320),
	// 0x73C320-0x73C678 ret. Callees: _86B4B0 x1,
	// TriggerGlobalScript @0x86A340 x1. Purpose: average the
	// four vec3s at CurrentScriptNode params+0x08/+0x14/
	// +0x20/+0x2C (component sums in native order
	// v3 + (v2 + (v1 + v0))), scale by 0.25f [0x9B6AE0],
	// journal 0xDD on the Cache node, and send
	// TriggerGlobalScript(0x42B, {scaledAverage,
	// buf[1..3], buf[4] float}) to element buf[0] of the
	// Cache params+0x3F4 list(entity) bucket (native walk
	// with elemSize from [GlobalScriptsArray[65]+0x24]).
	static void Helper_73C320(ScriptThread* thread, uint32_t* buf)
	{
		(void)thread;
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto pf = [&](int byteOff) -> float
		{
			return *reinterpret_cast<const float*>(&node->m_Parameters[byteOff / 4]);
		};
		const float sumX = pf(0x2C) + (pf(0x20) + (pf(0x14) + pf(0x08)));
		const float sumY = pf(0x30) + (pf(0x24) + (pf(0x18) + pf(0x0C)));
		const float sumZ = pf(0x34) + (pf(0x28) + (pf(0x1C) + pf(0x10)));
		uint32_t outBuf[7];
		auto setF = [&](int i, float v)
		{
			*reinterpret_cast<float*>(&outBuf[i]) = v;
		};
		setF(0, sumX * 0.25f);
		setF(1, sumY * 0.25f);
		setF(2, sumZ * 0.25f);
		outBuf[3] = buf[1];
		outBuf[4] = buf[2];
		outBuf[5] = buf[3];
		outBuf[6] = buf[4];
		Marker(CacheScriptNode, 0xDD);
		Node* const element = CacheEntityListElementAt((int)buf[0]);
		if (element)
			element->TriggerGlobalScript(0x42B, outBuf);
	}

	// Native 0x73C940 (local-only proc installed by
	// State_73CBF0's StoreMethodInformation; AddLocal x1:
	// s_waiting_blood_decal local0), 0x73C940-0x73CBD1 ret,
	// jump table @0x73CBD4 states 0..5 -> 73C973, 73C9AA x2,
	// 73CB62, 73C9D0 x2 (read from the table dwords); int3 pad
	// to 0x73CBF0. Purpose: the blood-decal drain thread --
	// state 0 adjusts by 1, ReturnNews the struct local,
	// journals 0 and clears params+0x4; gates 2/5/3
	// (0x48E8F0) interleave list(s_waiting_blood_decal)
	// (GlobalScriptsArray[5], [type+0x24] size divides)
	// reads, Structural Clone (0x87AD80), Helper_7387F0
	// spawns (0x73CB13) and Helper_73C320 dispatches
	// (0x73CB5A), with _86B4B0 journals x5 and SetSleepTime
	// (0x48F2E0) parks. Pop tail @0x73CBB3: struct Delete,
	// StackSize -= 1.
	static void Proc_73C940(ScriptThread* t)
	{
		Trace("[master_control_decal_ctrl] thread 0x73c940\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]()
		{
			WaitingBloodDelete(t->CurrentLocalSlot(0));
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto parkState4 = [&]()
		{
			t->SetCurrentStackState(4);
			const int tick = t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber;
			t->SetSleepUntil(tick + 1);
		};
		//  Drain segment @0x73C9F2 (states 0/1/2/4/5
		//  fallthrough): journal 5, list-size count via
		//  the [list+8] / [G5+0x24] divide (op5 count in
		//  the port); empty parks on SetSleepTime, else
		//  clone element 0, erase it, spawn, and on a
		//  nonzero helper result dispatch Helper_73C320.
		//  Returns 0 = parked (empty list, handled),
		//  1 = helper returned 0 (park state 4 directly),
		//  2 = dispatched (gate-3 segment next).
		auto drainSegment = [&]() -> int
		{
			Marker(node, 5);
			const uint32_t listWord = ParamWord(node, 0x38);
			const int count = WaitingBloodListCount(listWord);
			if (count == 0)
			{
				Marker(node, (uint32_t)count);
				SetParamWord(node, 0x04, 1);
				t->SetCurrentStackState(1);
				t->SetSleepTime(-1.0f, false);
				return 0;
			}
			Marker(node, 5);
			uint32_t elemWords[16] = {};
			WaitingBloodListIndexWords(listWord, 0, elemWords);
			uint32_t* const clone = WaitingBloodCloneWords(elemWords);
			WaitingBloodDelete(t->CurrentLocalSlot(0));
			t->CurrentLocalSlot(0) = (int)(uintptr_t)clone;
			Marker(node, 5);
			WaitingBloodListEraseAt(listWord, 0);
			auto wordAt = [&](int i) -> uint32_t
			{
				DataType* const type = (DataType*)GlobalScriptsArray[294];
				const unsigned int size = type ? type->Size : 0;
				return (i >= 0 && (unsigned int)i < size) ? clone[i] : 0;
			};
			uint32_t helperBuf[14] = {};
			for (int i = 0; i <= 8; ++i)
				helperBuf[i + 1] = wordAt(i);
			helperBuf[10] = wordAt(9);
			helperBuf[11] = wordAt(11);
			helperBuf[12] = wordAt(12);
			helperBuf[13] = 0;
			Helper_7387F0(t, helperBuf);
			if (helperBuf[0] == 0)
				return 1;
			uint32_t dispatchBuf[5] = { wordAt(10), wordAt(3), wordAt(4), wordAt(5), wordAt(9) };
			ScriptThread::CurrentScriptNode = node;
			Helper_73C320(t, dispatchBuf);
			return 2;
		};
		//  Gate segment @0x73CB62 (state 3 entry and the
		//  post-dispatch fallthrough): pop(3) gate, then
		//  the state-4 park on fallthrough.
		auto gate3Segment = [&]() -> bool
		{
			if (!t->HasSavedCallStack())
				return false;
			const int result = t->PopFromStackAndSetCurrent(3);
			if (result == -1)
			{
				popTail();
				return true;
			}
			if (result == 1)
				return true;
			return false;
		};
		if (state == 0)
		{
			t->AdjustStackSize(1);
			WaitingBloodNew(t->CurrentLocalSlot(0));
			Marker(node, 0);
			SetParamWord(node, 0x04, 0);
			const int drainResult = drainSegment();
			if (drainResult == 1)
			{
				parkState4();
				return;
			}
			if (drainResult == 2 && !gate3Segment())
				parkState4();
			return;
		}
		if (state == 1 || state == 2 || state == 4 || state == 5)
		{
			const int gateIndex = (state <= 2) ? 2 : 5;
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(gateIndex);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			const int drainResult = drainSegment();
			if (drainResult == 1)
			{
				parkState4();
				return;
			}
			if (drainResult == 2 && !gate3Segment())
				parkState4();
			return;
		}
		if (state == 3)
		{
			if (!gate3Segment())
				parkState4();
			return;
		}
		popTail();
	}

	// Native 0x738790 (method id 0x13A, thread Proc_7386D0),
	// 0x738790-0x7387A5 (tail jmp 0x48CD50), int3 pad to
	// 0x7387B0. Purpose: set the thread's local0 ([[thread+8]+4]
	// + CurrentLocalOffset*4) to 2; Decrease tail jmp.
	static void State_738790(ScriptThread* t, void*)
	{
		Trace("[master_control_decal_ctrl] state 0x738790\n");
		if (t)
			t->CurrentLocalSlot(0) = 2;
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7387B0 (method id 0x13C, thread Proc_7386D0),
	// 0x7387B0-0x7387E6 ret, int3 pad to 0x7387F0. Callees:
	// _86B4B0 (0x86B4B0), vtable+0x44 PerformOperation (0x3 =
	// clear on GlobalScriptsArray[5] @0xA3B7B8), Decrease
	// (0x48CD50 call). Purpose: journal 5 on the current node,
	// clear the list(s_waiting_blood_decal) in its params+0x38
	// word (the stack copy is passed; the slot itself is
	// unchanged), then Decrease.
	static void State_7387B0(ScriptThread* t, void*)
	{
		Trace("[master_control_decal_ctrl] state 0x7387b0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 5);
		WaitingBloodListClear(ParamWord(node, 0x38));
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x73CBF0 (method id 0x161, thread Proc_7386D0),
	// 0x73CBF0-0x73CC16 (tail jmp 0x48CD50), int3 pad to
	// 0x73CC20. Purpose: install Proc_73C940 over Proc_7386D0
	// via StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, GlobalScriptsArray[112] @0xA3B964);
	// Decrease tail jmp.
	static void State_73CBF0(ScriptThread* t, void*)
	{
		Trace("[master_control_decal_ctrl] state 0x73cbf0\n");
		if (t)
			t->StoreMethodInformation(&Proc_7386D0, 0, &Proc_73C940, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[112]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x73C680 (method id 0x42C, thread Proc_7386D0),
	// 0x73C680-0x73C72E ret, int3 pad to 0x73C730. Purpose:
	// copy args[1..12] (words and the args[10] float at
	// [esi+0x28]) plus a trailing 0 into a stack buffer
	// (buf[0] is the result slot), call Helper_7387F0
	// (thread, buf) @0x73C709, store buf[0] into local1
	// ([[thread+8]+4] base +4), and when the thread has no
	// saved callstack ([thread+0x3C] == 0) also into
	// args[0]; Decrease call tail.
	static void State_73C680(ScriptThread* t, void* args)
	{
		Trace("[master_control_decal_ctrl] state 0x73c680\n");
		if (!t)
			return;
		const uint32_t* const a = (const uint32_t*)args;
		uint32_t buf[14] = {};
		if (a)
		{
			for (int i = 1; i <= 9; ++i)
				buf[i] = a[i];
			buf[10] = a[10];
			buf[11] = a[11];
			buf[12] = a[12];
			buf[13] = 0;
		}
		Helper_7387F0(t, buf);
		t->CurrentLocalSlot(1) = (int)buf[0];
		if (!t->HasSavedCallStack() && a)
			((uint32_t*)args)[0] = buf[0];
		t->DecreaseStateMessageCount();
	}

	// Native 0x73C730 (method id 0x42D, thread Proc_7386D0),
	// 0x73C730-0x73C93E ret, int3 pad to 0x73C940. Purpose:
	// when the current node's params+0x4 word == 1, copy
	// args[0..8], the args[9] float ([esi+0x24]), args[11],
	// args[12] and args[10] into a stack buffer (buf[0] is
	// the result slot), call Helper_7387F0 (thread, buf)
	// @0x73C7CB; on a nonzero buf[0], rebuild a second
	// buffer {args[10], args[3], args[4], args[5],
	// args[9] float}, restore CurrentScriptNode and call
	// Helper_73C320 (thread, buf2) @0x73C812, bailing to
	// the Decrease tail on a gained saved callstack.
	// Otherwise (params+0x4 != 1): copy args[0..12] into
	// the locals base, journal 5, op9-push a clone of the
	// struct pointed to by local2 ([locals+8] word) onto
	// params+0x38 list(s_waiting_blood_decal), journal 5,
	// and when the list count ([list+8] /
	// [GlobalScriptsArray[5]+0x24]) exceeds 7, journal 5
	// and erase element 0 (op4). Shared tail @0x73C90E:
	// journal 0, params+0x4 = 0, clear Sleeping
	// ([thread+0x34] bit24) and frame-wait deadline -1
	// ([thread+0x30]); Decrease tail.
	static void State_73C730(ScriptThread* t, void* args)
	{
		Trace("[master_control_decal_ctrl] state 0x73c730\n");
		if (!t)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const a = (const uint32_t*)args;
		auto finishTail = [&]()
		{
			Marker(node, 0);
			SetParamWord(node, 0x04, 0);
			t->ClearSleepingAndFrameWait();
			t->DecreaseStateMessageCount();
		};
		if (ParamWord(node, 0x04) == 1)
		{
			uint32_t buf[14] = {};
			if (a)
			{
				for (int i = 0; i <= 8; ++i)
					buf[i + 1] = a[i];
				buf[10] = a[9];
				buf[11] = a[11];
				buf[12] = a[12];
				buf[13] = a[10];
			}
			Helper_7387F0(t, buf);
			if (buf[0] != 0)
			{
				uint32_t buf2[5] = { 0, 0, 0, 0, 0 };
				if (a)
				{
					buf2[0] = a[10];
					buf2[1] = a[3];
					buf2[2] = a[4];
					buf2[3] = a[5];
					buf2[4] = a[9];
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_73C320(t, buf2);
				if (t->HasSavedCallStack())
				{
					t->DecreaseStateMessageCount();
					return;
				}
			}
			finishTail();
			return;
		}
		if (a)
		{
			for (int i = 0; i <= 12; ++i)
				t->CurrentLocalSlot(i) = (int)a[i];
		}
		Marker(node, 5);
		{
			const uint32_t listWord = ParamWord(node, 0x38);
			const uint32_t* const srcWords =
				(const uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(2);
			//  Port-side plausibility guard (native
			//  dereferences the word unchecked): a float
			//  bit pattern from a non-struct arg stays
			//  a no-op here instead of a wild clone.
			if (srcWords && (uintptr_t)srcWords >= 0x10000)
				WaitingBloodListPushClone(listWord, srcWords);
		}
		Marker(node, 5);
		if (WaitingBloodListCount(ParamWord(node, 0x38)) > 7)
		{
			Marker(node, 5);
			WaitingBloodListEraseAt(ParamWord(node, 0x38), 0);
		}
		finishTail();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_decal_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x7386D0 at 0x73CC68 in native ctor 0x73CC20.
		inst->SetField60(&Proc_7386D0);

		inst->AddMember(0xd5d, nullptr, 0);
		inst->AddMember(0xd5e, nullptr, 0);
		inst->AddMember(0xd5f, nullptr, 0);
		inst->AddMember(0xd60, nullptr, 0);
		inst->AddMember(0xd61, nullptr, 0);
		inst->AddMember(0xd62, nullptr, 0);

		//  Registrations from native ctor 0x73CC20 (5 methods,
		//  4 locals, native order).
		inst->AddMethod(0x13a, &Proc_7386D0, &State_738790);
		inst->AddMethod(0x13c, &Proc_7386D0, &State_7387B0);
		inst->AddMethod(0x161, &Proc_7386D0, &State_73CBF0);
		inst->AddMethod(0x42c, &Proc_7386D0, &State_73C680);
		inst->AddMethod(0x42d, &Proc_7386D0, &State_73C730);

		inst->AddLocal(&Proc_7386D0, tINTEGER);
		inst->AddLocal(&Proc_7386D0, tTRUTH);
		inst->AddLocal(&Proc_7386D0, (DataType*)GlobalScriptsArray[294]);
		inst->AddLocal(&Proc_73C940, (DataType*)GlobalScriptsArray[294]);

		inst->CalculateSize();

		return inst;
	};
};

master_control_decal_ctrl::Create();
