// master_control_pedestrian_path_ctrl script class.
//
// Native ctor 0x753E80 in TOD-GOG.exe (objdump: the
// "master_control_pedestrian_path_ctrl" string at 0x9C6CC0 is pushed
// at 0x753EAB and Scriptbaked ctor 0x48A530 is called at 0x753EB2
// with ("master_control_pedestrian_path_ctrl" @0x9C6CC0, "Node"
// @0x9BDE64, 0, 1)); field_60 is stored at 0x753EC8:
// movl $0x751280,0x60(%esi)). Then 11 AddMember calls (0x48AF10;
// order/defaults unchanged below), 13 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 34 AddLocal calls
// (0x48A700; push order is type, proc). Local types are the
// DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH, [0xA3CEB4]=tVECTOR,
// [0xA3CEE0]=tEntity, [0xA3B850]=GlobalScriptsArray[43]
// ("s_pedestrian_points": PathPoint/Neighborhood entities),
// [0xA3B8A8]=GlobalScriptsArray[65] ("list(entity)").
//
// Registration shape: 13 methods (0x13A, 0x13C, 0x1D7, 0x325, 0x327,
// 0x329, 0x33B, 0x33C, 0x33D, 0x33E, 0x33F, 0x3F9, 0x3FA). Thread
// procs: 0x751280 (field_60; 13 locals / 15 stack words, incl. the
// s_pedestrian_points locals at words 1 and 14, entity lists at
// words 4 and 8 and a vector at words 9-11) and 0x751D20 (21 locals
// / 31 stack words, for method 0x33C only). All other methods run
// on the field_60 thread.
//
// Purpose of the class: pedestrian spawn-path picking on the
// DefaultNeighborhood node -- method 0x13A binds the neighbourhood
// and installs the 751D20 path-point search thread (via 0x48CE10,
// a2=0); 0x13C purges unload-tagged path points and re-installs
// 751D20; 0x751D20 queries the aux quad tree around the current
// node (radius local2 = 50.0), picks a nearby path point, walks the
// chosen point's s_pedestrian_points list (local22 cloned from
// node+0x50) for a sufficiently near/far entry by GetLodDistance,
// repositions the pedestrian (SetWorldPos) and cycles. States
// 0x325/0x33B pick the closest params+0xC entity to a target point
// (Helper_7537D0), 0x327/0x329 shuffle params+0x20, 0x33D/0x33E/
// 0x33F maintain the params+0xC entity list (erase/push/find), and
// 0x3F9/0x3FA pick a random entry from an aux-quad-tree query
// (radius 10.0) or the params+0x08 list (resp. a cloned
// node+0x50 list), guarded by Helper_750FB0's distance test.
//
// Ported below: both thread procs (Proc_751280 park, Proc_751D20
// 28-state search machine), all 13 method states, helpers
// 0x62E110/0x62E140, 0x629490, 0x62F310, 0x750FB0 and 0x7537D0.
// StoreMethodInformation wrappers verified in GOG: 0x48CE10
// forwards with a2=0 and 0x48CDF0 with a2=-1 into 0x48CD70.
// Native code dereferences the current node and params unchecked;
// null guards in this file are port-side. All registered handlers
// are ported; nothing remains outstanding.
#include <cstddef>
#include <cstring>
#include <cmath>
#include <vector>

class master_control_pedestrian_path_ctrl : public Scriptbaked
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

	// Purpose: registered-node test for raw param/local words
	// (native dereferences them unchecked; port-side guard copied
	// from master_control_load_ctrl).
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
	static float WordFloat(const uint32_t word)
	{
		float f;
		std::memcpy(&f, &word, sizeof(f));
		return f;
	}
	static uint32_t FloatWord(const float f)
	{
		uint32_t w;
		std::memcpy(&w, &f, sizeof(w));
		return w;
	}

	// Purpose: native 0x869E60 thunk sender (node script _48A7E0
	// direct send, master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static uint32_t ArgWordAt(void* args, int index)
	{
		return args ? reinterpret_cast<const uint32_t*>(args)[index] : 0;
	}

	// Purpose: native 0x869E80 thunk poll (script-entity property
	// read into out; zeroed first, load_ctrl precedent).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}
	// Purpose: native 0x86A6A0 GetScriptEntityPropertyValue poll
	// (node method; out zeroed first).
	static void PollScriptProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}

	// Purpose: repo-convention ListType wrappers by global index
	// (65=list(entity), 216=list(integer), 243=list(s_pedestrian_points)):
	// args are pointers to words (op3 clear, op4 erase-at, op5 size,
	// op7 find-index with the key words at pp[1], op9 push_back with
	// the element value inline in pp[0], op10 index, op11 assign, per
	// ListType::PerformOperation's p[] layout).
	static void ListDeleteWord(const uint32_t listWord, const int globalIndex)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (listType)
			listType->Delete((char*)&listWord);
	}
	static void ListReturnNewWord(uint32_t& word, const int globalIndex)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (listType)
			listType->ReturnNew(&word);
	}
	static void ListCloneSelfWord(uint32_t& word, const int globalIndex)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (listType)
			listType->Clone((const int*)&word, (int*)&word);
	}
	static int ListCountWord(const uint32_t listWord, const int globalIndex)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord)
			return 0;
		uint32_t word = listWord;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static void ListEraseAt(const uint32_t listWord, const int globalIndex, const int index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord)
			return;
		uint32_t word = listWord;
		int idx = index;
		int* pp[2] = { &idx, (int*)&word };
		listType->PerformOperation(4, pp);
	}
	static void ListPushWord(const uint32_t listWord, const int globalIndex, const uint32_t valueWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord)
			return;
		uint32_t word = listWord;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	static int ListFindIndex(const uint32_t listWord, const int globalIndex, const uint32_t* keyWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord || !keyWords)
			return -1;
		uint32_t word = listWord;
		int idx = -1;
		int* pp[3] = { &idx, (int*)keyWords, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}
	// Purpose: native raw list decode used throughout 751D20 and
	// the states (count = [storage+8] / [type+0x24], element words
	// at [[storage+4]+4] + elemSize*idx*4). The port's list storage
	// is a std::vector<char> (ListType::ReturnNew), so the count is
	// size/strideBytes and the element is read from the vector data
	// (Pedestriansystem EntityList* precedent), with bounds guards.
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
	// Purpose: raw first word of a list element as a node (the
	// s_pedestrian_points PathPoint field read in State_751C30 /
	// State_753B50 paths, where the native code dereferences the
	// element pointer directly).
	static uint32_t RawListElemFirstWord(const uint32_t listWord, const int globalIndex, const int index)
	{
		return RawListElemWord(listWord, globalIndex, index);
	}

	// Purpose: s_pedestrian_points (Global[43]; PathPoint,
	// Neighborhood entity words) struct buffer modelling, after
	// master_control_delayed_message_ctrl's DelayedStruct* (repo
	// StructType has no ReturnNew/Delete/Clone override -- the
	// base DataType::Clone only CopyValue's slot-to-slot and
	// would not allocate; native StructType::Clone @0x87AD80
	// allocates Size<<2 via the pool allocator, stores the new
	// buffer in *dstSlot and per-field-clones from *srcSlot.
	// Native ReturnNew @0x87AE70 allocates a zeroed Size buffer,
	// Delete @0x87AE10 frees it after per-field deletes of scalar
	// entity fields; for these two entity words per-field clone
	// is a plain memcpy, modelled by PedPointsCloneWords).
	static void PedPointsNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[43];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}
	static void PedPointsDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
	}
	static uint32_t* PedPointsCloneWords(const uint32_t* srcWords)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[43];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		return buf;
	}
	// Purpose: native list(s_pedestrian_points) op9 push of a
	// struct (State_753D70 @0x753E16; native ListType op9 appends a
	// per-field clone of the pointed-to struct). Modelled as
	// op9-push a placeholder, then op11-assign the clone words
	// (DelayedListPushClone / BlockLoadListPushClone precedent;
	// fields are scalar entity words, so the clone is a memcpy).
	static void PedPointsListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[243];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t* const clone = PedPointsCloneWords(srcWords);
		uint32_t word = listWord;
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(uintptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		const int idx = ListCountWord(listWord, 243) - 1;
		if (idx >= 0)
		{
			uint32_t listVar = listWord;
			int idxVar = idx;
			int* pp[3] = { &idxVar, (int*)clone, (int*)&listVar };
			listType->PerformOperation(11, pp);
		}
		delete[] clone;
	}

	// Purpose: native 0x62E140 disable-flag helper (sets target
	// Disable bit unless current node params+0x84 is the target or
	// params+0x88 gate is set; load_ctrl copy). Callers set
	// CurrentScriptNode = CommonScriptNode first.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == ParamWord(node, 0x84))
			return;
		if (ParamWord(node, 0x88) != 0)
			return;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	// Purpose: native 0x62E110 enable-flag helper (clears target
	// Disable bit unless Common params+0x88 is set; load_ctrl copy).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	// Purpose: VM pair helper @0x629490 (character_player_ai copy):
	// pair[0] = pair[1] (a node word), cleared to 0 when that node
	// is tagged for unload (Node::GetIsTaggedForUnload @0x88D490).
	static void Helper_629490(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		uint32_t value = pair[1];
		Node* const target = (Node*)(uintptr_t)value;
		if (value != 0 && target && IsRegisteredNode(target) && target->GetIsTaggedForUnload())
			value = 0;
		pair[0] = value;
	}

	// Purpose: list-filter clone helper @0x62F310 (character_trigger_ctrl
	// copy, with this file's vector-based raw count/elem decode):
	// clones pair[1]'s Global[65] entity list, erases every element
	// whose node is tagged for unload (op4), clones again, deletes
	// the old pair[1] list and stores the filtered clone at pair[0].
	static void Helper_62F310(ScriptThread*, int* pairBuf)
	{
		if (!pairBuf)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		uint32_t cloneWord = 0;
		if (listType)
			listType->ReturnNew((char*)&cloneWord);
		uint32_t sourceWord = (uint32_t)pairBuf[1];
		if (listType)
			listType->Clone((const int*)&sourceWord, (int*)&sourceWord);
		if (listType)
			listType->Delete((char*)&cloneWord);
		cloneWord = sourceWord;
		for (int idx = 0; idx < RawListCount(cloneWord, 65); ++idx)
		{
			const uint32_t elem = RawListElemWord(cloneWord, 65, idx);
			if (elem == 0)
				continue;
			Node* const elemNode = (Node*)(uintptr_t)elem;
			if (!IsRegisteredNode(elemNode) || !elemNode->GetIsTaggedForUnload())
				continue;
			ListEraseAt(cloneWord, 65, idx);
		}
		sourceWord = cloneWord;
		if (listType)
			listType->Clone((const int*)&sourceWord, (int*)&sourceWord);
		if (listType)
			listType->Delete((char*)pairBuf);
		pairBuf[0] = (int)sourceWord;
		if (listType)
			listType->Delete((char*)&cloneWord);
	}

	// Native 0x750FB0-0x751270 ret, int3 pad to 0x751280
	// (shared helper called from State_751710 with (thread, buf)
	// where buf = {out, candidateNode, tx, ty, tz}).
	// Purpose: squared-distance gate for a candidate path point:
	// A = world pos of Common params[0x84] node, B = world pos of
	// buf[1] node, T = buf[2..4] floats; buf[0] = (|B-A|^2 <
	// |T-A|^2) ? 1 : 0 (comiss/ja at 0x75125A; verified by
	// emulating the native body: A=(100,0,0), B=(101,0,0),
	// T=(0,0,0) yields 1, i.e. the target distance is |T-A|,
	// not |T-(B-A)|).
	// Bails leaving buf[0] untouched whenever the thread gains a
	// saved callstack (after the A pos read and after the D1
	// length computation), as native.
	static void Helper_750FB0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Vector4f a(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const common84 = ParamNode(CommonScriptNode, 0x84))
			common84->GetWorldPos(a);
		if (t && t->HasSavedCallStack())
			return;
		Vector4f b(0.0f, 0.0f, 0.0f, 0.0f);
		Node* const cand = (Node*)(uintptr_t)buf[1];
		if (cand && IsRegisteredNode(cand))
			cand->GetWorldPos(b);
		const float d1x = b.x - a.x;
		const float d1y = b.y - a.y;
		const float d1z = b.z - a.z;
		const float len1 = d1x * d1x + d1y * d1y + d1z * d1z;
		if (t && t->HasSavedCallStack())
			return;
		const float tx = WordFloat(buf[2]);
		const float ty = WordFloat(buf[3]);
		const float tz = WordFloat(buf[4]);
		const float d2x = tx - a.x;
		const float d2y = ty - a.y;
		const float d2z = tz - a.z;
		const float len2 = d2x * d2x + d2y * d2y + d2z * d2z;
		buf[0] = (len2 > len1) ? 1 : 0;
	}

	// Native 0x7537D0-0x753ACD ret, int3 pad to 0x753AD0
	// (helper called from State_753E30 with (thread, buf) where
	// buf = {out, tx, ty, tz}, and from State_753D70 with a stack
	// buf whose vec is the args node's world pos).
	// Purpose: pick the closest eligible entity from the current
	// node's params[0x0C] entity list to the target point
	// buf[1..3]: an element qualifies when it is non-null, its
	// property 0 is not 0x11, it is not disabled (IsDisabled
	// @0x88C8D0), its property 0x19 (as int) exceeds the count of
	// its property-0x1A list (Global[216]), and -- unless it is
	// the first element accepted while the best is still the
	// params[0x10] default and property 4 is nonzero -- its
	// property-1 float and the running best distance (initially
	// 10000.0f @0x9B4C64) both exceed its distance to the target.
	// Journals 2 per element (and once before the loop) on the
	// current node, 0x1A on each surviving element; at the end a
	// nonzero best is journaled 0 and stored to params[0x04], and
	// buf[0] = best (the params[0x10] word when the list is empty).
	// Bails without writing buf[0] when the thread gains a saved
	// callstack during the distance computation.
	static void Helper_7537D0(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t best = ParamWord(node, 0x10);
		float bestDist = 10000.0f;
		node->_86B4B0(2);
		const uint32_t listWord = ParamWord(node, 0xc);
		for (int idx = 0; idx < RawListCount(listWord, 65); ++idx)
		{
			const uint32_t elemWord = RawListElemWord(listWord, 65, idx);
			Node* const elem = (elemWord && IsRegisteredNode((Node*)(uintptr_t)elemWord))
				? (Node*)(uintptr_t)elemWord : nullptr;
			if (elem)
			{
				uint32_t prop0 = 0;
				PollEntityProp(elem, 0, prop0);
				bool skip = (prop0 == 0x11);
				bool disabled = false;
				if (!skip)
				{
					elem->IsDisabled(&disabled);
					skip = disabled;
				}
				if (!skip)
				{
					uint32_t prop19 = 0;
					uint32_t prop1aList = 0;
					PollEntityProp(elem, 0x19, prop19);
					PollEntityProp(elem, 0x1a, prop1aList);
					elem->_86B4B0(0x1a);
					if ((int32_t)prop19 > RawListCount(prop1aList, 216))
					{
						uint32_t prop4 = 0;
						PollEntityProp(elem, 4, prop4);
						if (prop4 != 0 && best == ParamWord(node, 0x10))
						{
							best = elemWord;
						}
						else
						{
							Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
							elem->GetWorldPos(wp);
							const float tx = WordFloat(buf[1]);
							const float ty = WordFloat(buf[2]);
							const float tz = WordFloat(buf[3]);
							const float dx = wp.x - tx;
							const float dy = wp.y - ty;
							const float dz = wp.z - tz;
							const double distD = (double)dx * dx + (double)dy * dy + (double)dz * dz;
							const float dist = (float)std::sqrt(distD);
							if (t && t->HasSavedCallStack())
								return;
							uint32_t prop1Bits = 0;
							PollEntityProp(elem, 1, prop1Bits);
							if (WordFloat(prop1Bits) > dist && bestDist > dist)
							{
								bestDist = dist;
								best = elemWord;
							}
						}
					}
				}
			}
			node->_86B4B0(2);
		}
		if (best != 0)
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x4, best);
		}
		buf[0] = best;
	}

	// Native 0x751280 (field_60; thread handler for methods
	// 0x13A/0x13C/0x1D7/0x325/0x327/0x329/0x33B/0x33D/0x33E/0x33F/
	// 0x3F9/0x3FA, AddLocal x13 = 15 stack words: word0 tINTEGER,
	// word1 s_pedestrian_points, word2 tINTEGER, word3 tTRUTH,
	// word4 list(entity), word5 tEntity, word6 tINTEGER, word7
	// tINTEGER, word8 list(entity), words9-11 tVECTOR, word12
	// tTRUTH, word13 tINTEGER, word14 s_pedestrian_points),
	// 0x751280-0x75139A ret, int3 pad to 0x7513A0; no jump table.
	// Purpose: idle park for this control node between method
	// calls. state 0: AdjustStackSize(15) (0x48E6A0), ReturnNew the
	// word1/word14 structs (0x87AE70 via Global[43]) and the
	// word4/word8 entity lists (0x4C8A50 via Global[65]), then park.
	// states 1/2: saved-callstack gate 2 (0x48E8F0); -1 -> pop tail
	// (Delete word1, word4, word8, word14 in that order, StackSize
	// -= 15, PopFromCallstack), 1 -> plain ret, else park.
	// Park @0x751369: state=1, Sleeping set / SleepRealTime clear,
	// deadline -1.
	static void Proc_751280(ScriptThread* t)
	{
		Trace("[master_control_pedestrian_path_ctrl] thread 0x751280\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			PedPointsDelete(t->CurrentLocalSlot(1));
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(4), 65);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(8), 65);
			PedPointsDelete(t->CurrentLocalSlot(14));
			for (int i = 0; i < 15; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(15);
			PedPointsNew(t->CurrentLocalSlot(1));
			ListReturnNewWord((uint32_t&)t->CurrentLocalSlot(4), 65);
			ListReturnNewWord((uint32_t&)t->CurrentLocalSlot(8), 65);
			PedPointsNew(t->CurrentLocalSlot(14));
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

	// Native 0x751D20 (thread handler for method 0x33C only,
	// AddLocal x21 = 31 stack words: w0 tEntity, w1 tINTEGER,
	// w2 tNUMBER, w3-11 tVECTOR x3, w12-14 tVECTOR, w15/w16
	// list(entity), w17/w18/w19 tINTEGER, w20/w21 tEntity,
	// w22 list(entity), w23 tEntity, w24 tTRUTH, w25 tINTEGER,
	// w26 tNUMBER, w27-29 tVECTOR, w30 tINTEGER),
	// 0x751D20-0x753721 ret, jump table @0x753724 states 0..27.
	// Purpose: the pedestrian path-point search machine installed
	// by State_753AD0/State_753B50. state 0 adjusts 31 words,
	// ReturnNews the three entity lists (w15/w16/w22), sets
	// params[0x1C]=1, sends -8 {0,0} to Cache254 params[0x40]
	// (result word -> w0); when w0 is null it StoreMethodInformation
	// -installs itself with a null proc/script (48CDF0, a2=-1) and
	// gates through 2/4 into the common tail @0x753626 (marker 1 on
	// the frame node; params[0x08] list empty -> sleep 2.0s at
	// state 3, else Cache params[0x514] list non-empty -> frame
	// park at state 5, else the same sleep). states 5/6 gate 6
	// then set w1=2 (quad-tree mask), w2=50.0f (radius) and build
	// vecA (w3-5) by ConvertDirectionToWorldSpace of the builtin
	// GetInVector direction on the Cache260 params[0x14] node (when
	// its params[0x0C] word equals its params[0x00] word) or the
	// Common params[0x84] node otherwise, and vecB (w6-8) as that
	// node's world pos (gates 7-10). vecC = vecA*110+vecB and
	// vecD = vecA*10+vecB are queried (AuxQuadTreeQuery @0x4865A0,
	// buf {0,vec,radius,mask,1}) into w15/w16; both empty -> sleep
	// 0.5s at state 11, else the loop over w16 (w17 index, w18/w19
	// counts) polls property 0x280 on each element, picks a random
	// w15/w16 element into w21 (Rand_number > 0.3 prefers w15 when
	// w19 is zero, else w16; prop 0x280 == 1 re-polls and a
	// non-1 result abandons the pick to the common tail), clears
	// flag via a null self-install when params[0x04] is null (gate
	// 13), enables the element (Helper_62E110 under Common when
	// Cache270 params[0x0C] is set or params[0x24] < its prop-3
	// poll, else Helper_62E140 disable + gate 23) (gate 14), then
	// clones the chosen node's +0x50 list into w22 and:
	//  - GetLod(chosen) >= 8 or Common84->params[0x58] prop-4 poll
	//    nonzero: SetWorldPos(element, worldPos(chosen)) (gate 20);
	//  - else GetLodDistance(chosen) > 50: scan w22 for an element
	//    with GetLodDistance < 40 (w23/w24; native fld/fcomip
	//    ja on 40.0 vs dist @0x752907), interpolate
	//    vecE = P + (Q-P) * (45-dP)/(dQ-dP) (P = world pos of the
	//    found element, Q = of chosen) (gates 15/16);
	//  - else >= 40 (and <= 50): SetWorldPos(element,
	//    worldPos(chosen)) (gate 19);
	//  - else < 40: scan for GetLodDistance > 50,
	//    vecE = P + (P-Q) * (45-dQ)/(dP-dQ) (gates 17/18).
	// Shared tail @0x7534BB: CallPropertySetter(0x287,{0.0f}) and
	// ForceLodCalculation on the element (gate 21), trigger 0x3C9
	// {element,0} on w0 (gate 22), CallPropertySetter(0x281,{1|2})
	// by Cache270 params[0x0C], then the common tail @0x752982:
	// params[0x1C] set -> next loop element (state 24/25 gate 25
	// increments w17), else frame park at state 24. Loop exhaust
	// (and states 11/12 gate 12) @0x7535C8: marker 6, params[0x1C]=0,
	// frame park at state 26. Pop tail @0x7536DD deletes w15/w16/
	// w22, StackSize -= 31, PopFromCallstack; gate result 1 is a
	// plain ret @0x753717. Frame principalmente waits use
	// (SceneTimeSynced ? TotalFrames : NewFrameNumber) + 1.
	static void Proc_751D20(ScriptThread* t)
	{
		Trace("[master_control_pedestrian_path_ctrl] thread 0x751d20\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		// Hoisted temps (goto-crossing declarations).
		uint32_t buf[7] = {};
		uint32_t buf2[7] = {};
		uint32_t pollWord = 0;
		uint32_t candWord = 0;
		int randIdx = 0;
		int count15 = 0;
		int count16 = 0;
		int count22 = 0;
		float randF = 0.0f;
		float distChosen = 0.0f;
		float distElem = 0.0f;
		float lodF = 0.0f;
		bool haveChosen = false;
		Node* srcNode = nullptr;
		Node* elemNode = nullptr;
		Node* chosenNode = nullptr;
		Node* foundNode = nullptr;
		Vector4f vecA(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f vecB(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f vecP(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f vecQ(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f vecE(0.0f, 0.0f, 0.0f, 0.0f);
		auto popTail = [&]() {
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(15), 65);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(16), 65);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(22), 65);
			for (int i = 0; i < 31; ++i)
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
		auto framePark = [&](const int parkState) {
			t->SetCurrentStackState(parkState);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto localFloat = [&](const int wordIndex) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(wordIndex));
		};
		auto setLocalVec = [&](const int wordIndex, const Vector4f& v) {
			localFloat(wordIndex) = v.x;
			localFloat(wordIndex + 1) = v.y;
			localFloat(wordIndex + 2) = v.z;
		};
		auto getLocalVec = [&](const int wordIndex, Vector4f& v) {
			v.x = localFloat(wordIndex);
			v.y = localFloat(wordIndex + 1);
			v.z = localFloat(wordIndex + 2);
		};
		auto lodDistanceOf = [&](Node* target) -> float {
			return (target && IsRegisteredNode(target)) ? target->GetLodDistance() : 0.0f;
		};
		auto worldPosOf = [&](Node* target, Vector4f& out) {
			out = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			if (target && IsRegisteredNode(target))
				target->GetWorldPos(out);
		};
		auto setWorldPosOf = [&](Node* target, const Vector4f& pos) {
			if (target && IsRegisteredNode(target))
			{
				uint32_t posBuf[3] = { FloatWord(pos.x), FloatWord(pos.y), FloatWord(pos.z) };
				target->SetWorldPos((int*)posBuf);
			}
		};
		if (state < 0 || state > 27)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3:
		case 4: goto blockGate4;
		case 5:
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11:
		case 12: goto blockGate12;
		case 13: goto blockGate13;
		case 14: goto blockGate14;
		case 15: goto blockGate15;
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20: goto blockGate20;
		case 21: goto blockGate21;
		case 22: goto blockGate22;
		case 23: goto blockGate23;
		case 24:
		case 25: goto blockGate25;
		case 26:
		case 27: goto blockGate27;
		}
	blockInit:
		t->AdjustStackSize(31);
		ListReturnNewWord((uint32_t&)t->CurrentLocalSlot(15), 65);
		ListReturnNewWord((uint32_t&)t->CurrentLocalSlot(16), 65);
		ListReturnNewWord((uint32_t&)t->CurrentLocalSlot(22), 65);
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, 1);
		{
			uint32_t sendBuf[2] = { 0, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -8, sendBuf);
			t->CurrentLocalSlot(0) = (int)sendBuf[0];
		}
	blockGate1:
		if (!gate(1))
			return;
		if (t->CurrentLocalSlot(0) != 0)
			goto blockCommon753626;
		t->StoreMethodInformation(&Proc_751D20, -1, nullptr, node, nullptr);
	blockGate2:
		if (!gate(2))
			return;
		goto blockCommon753626;
	blockGate4:
		if (!gate(4))
			return;
		goto blockCommon753626;
	blockGate27:
		if (!gate(27))
			return;
		goto blockCommon753626;
	blockCommon753626:
		if (node)
			node->_86B4B0(1);
		if (RawListCount(ParamWord(node, 0x8), 243) == 0)
			goto blockSleepTail;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x125);
		if (RawListCount(ParamWord(CacheScriptNode, 0x514), 65) != 0)
		{
			framePark(5);
			return;
		}
	blockSleepTail:
		t->SetCurrentStackState(3);
		t->SetSleepTime(2.0f, false);
		return;
	blockGate6:
		if (!gate(6))
			return;
		t->CurrentLocalSlot(1) = 2;
		localFloat(2) = 50.0f;
		{
			Node* const c260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			if (ParamWord(c260_14, 0xc) == ParamWord(c260_14, 0x0))
				goto blockPathA;
		}
		goto blockPathB;
	blockPathA:
		srcNode = ParamNode(CacheScriptNode, 0x260);
		{
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			uint32_t convBuf[6] = { 0, 0, 0, FloatWord(inVec.x), FloatWord(inVec.y), FloatWord(inVec.z) };
			if (srcNode)
				srcNode->ConvertDirectionToWorldSpace((int*)convBuf);
			setLocalVec(3, Vector4f(WordFloat(convBuf[0]), WordFloat(convBuf[1]), WordFloat(convBuf[2]), 0.0f));
		}
	blockGate7:
		if (!gate(7))
			return;
	blockPathA2:
		srcNode = ParamNode(CacheScriptNode, 0x260);
		worldPosOf(srcNode, vecB);
		setLocalVec(6, vecB);
	blockGate8:
		if (!gate(8))
			return;
		goto blockVecMath;
	blockPathB:
		srcNode = ParamNode(CommonScriptNode, 0x84);
		{
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			uint32_t convBuf[6] = { 0, 0, 0, FloatWord(inVec.x), FloatWord(inVec.y), FloatWord(inVec.z) };
			if (srcNode)
				srcNode->ConvertDirectionToWorldSpace((int*)convBuf);
			setLocalVec(3, Vector4f(WordFloat(convBuf[0]), WordFloat(convBuf[1]), WordFloat(convBuf[2]), 0.0f));
		}
	blockGate9:
		if (!gate(9))
			return;
	blockPathB2:
		srcNode = ParamNode(CommonScriptNode, 0x84);
		worldPosOf(srcNode, vecB);
		setLocalVec(6, vecB);
	blockGate10:
		if (!gate(10))
			return;
		goto blockVecMath;
	blockVecMath:
		getLocalVec(3, vecA);
		getLocalVec(6, vecB);
		setLocalVec(9, Vector4f(vecA.x * 110.0f + vecB.x, vecA.y * 110.0f + vecB.y, vecA.z * 110.0f + vecB.z, 0.0f));
		setLocalVec(12, Vector4f(vecA.x * 10.0f + vecB.x, vecA.y * 10.0f + vecB.y, vecA.z * 10.0f + vecB.z, 0.0f));
		{
			buf[0] = 0;
			buf[1] = (uint32_t)t->CurrentLocalSlot(9);
			buf[2] = (uint32_t)t->CurrentLocalSlot(10);
			buf[3] = (uint32_t)t->CurrentLocalSlot(11);
			buf[4] = FloatWord(localFloat(2));
			buf[5] = (uint32_t)t->CurrentLocalSlot(1);
			buf[6] = 1;
			if (tBuiltin)
				tBuiltin->AuxQuadTreeQuery((int*)buf);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(15), 65);
			t->CurrentLocalSlot(15) = (int)buf[0];
		}
		{
			buf2[0] = 0;
			buf2[1] = (uint32_t)t->CurrentLocalSlot(12);
			buf2[2] = (uint32_t)t->CurrentLocalSlot(13);
			buf2[3] = (uint32_t)t->CurrentLocalSlot(14);
			buf2[4] = FloatWord(localFloat(2));
			buf2[5] = (uint32_t)t->CurrentLocalSlot(1);
			buf2[6] = 1;
			if (tBuiltin)
				tBuiltin->AuxQuadTreeQuery((int*)buf2);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(16), 65);
			t->CurrentLocalSlot(16) = (int)buf2[0];
		}
		count15 = RawListCount((uint32_t)t->CurrentLocalSlot(15), 65);
		count16 = RawListCount((uint32_t)t->CurrentLocalSlot(16), 65);
		if (count15 == 0 && count16 == 0)
		{
			t->SetCurrentStackState(11);
			t->SetSleepTime(0.5f, false);
			return;
		}
		t->CurrentLocalSlot(17) = 0;
		t->CurrentLocalSlot(18) = count15;
		t->CurrentLocalSlot(19) = count16;
		goto blockLoopHead;
	blockGate12:
		if (!gate(12))
			return;
		goto blockLoopDone;
	blockLoopHead:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x125);
		if (t->CurrentLocalSlot(17) > RawListCount((uint32_t)t->CurrentLocalSlot(16), 65) - 1)
			goto blockLoopDone;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x125);
		candWord = RawListElemWord((uint32_t)t->CurrentLocalSlot(16), 65, t->CurrentLocalSlot(17));
		t->CurrentLocalSlot(20) = (int)candWord;
		elemNode = (candWord && IsRegisteredNode((Node*)(uintptr_t)candWord))
			? (Node*)(uintptr_t)candWord : nullptr;
		if (!elemNode)
			goto blockInc;
		PollScriptProp(elemNode, 0x280, pollWord);
		if (pollWord != 0)
		{
			PollScriptProp(elemNode, 0x280, pollWord);
			if (pollWord != 1)
				goto blockCommon752982;
		}
		t->CurrentLocalSlot(21) = 0;
		{
			float randBuf = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randBuf);
			randF = randBuf;
		}
		if (randF > 0.3f)
			goto blockPick15;
		if (t->CurrentLocalSlot(19) != 0)
			goto blockPick16;
	blockPick15:
		if (t->CurrentLocalSlot(18) > 0)
		{
			randIdx = t->CurrentLocalSlot(18);
			if (tBuiltin)
				tBuiltin->Rand_integer(&randIdx);
			t->CurrentLocalSlot(21) = (int)RawListElemWord((uint32_t)t->CurrentLocalSlot(15), 65, randIdx);
		}
		goto blockHaveChosen;
	blockPick16:
		if (t->CurrentLocalSlot(19) > 0)
		{
			randIdx = t->CurrentLocalSlot(19);
			if (tBuiltin)
				tBuiltin->Rand_integer(&randIdx);
			t->CurrentLocalSlot(21) = (int)RawListElemWord((uint32_t)t->CurrentLocalSlot(16), 65, randIdx);
		}
		goto blockHaveChosen;
	blockHaveChosen:
		chosenNode = nullptr;
		candWord = (uint32_t)t->CurrentLocalSlot(21);
		if (candWord && IsRegisteredNode((Node*)(uintptr_t)candWord))
			chosenNode = (Node*)(uintptr_t)candWord;
		haveChosen = (chosenNode != nullptr);
		if (!haveChosen)
			goto blockCommon752982;
		if (ParamWord(node, 0x4) == 0)
		{
			t->StoreMethodInformation(&Proc_751D20, -1, nullptr, node, nullptr);
			goto blockGate13;
		}
		goto blockContinue75279E;
	blockGate13:
		if (!gate(13))
			return;
	blockContinue75279E:
		{
			Node* const cache270 = ParamNode(CacheScriptNode, 0x270);
			if (ParamWord(cache270, 0xc) == 0)
			{
				uint32_t prop3 = 0;
				PollEntityProp(ParamNode(node, 0x4), 3, prop3);
				if ((int32_t)ParamWord(node, 0x24) >= (int32_t)prop3)
					goto blockDisablePath;
			}
		}
		goto blockEnablePath;
	blockDisablePath:
		{
			int slot = t->CurrentLocalSlot(20);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate23:
		if (!gate(23))
			return;
		goto blockCommon752982;
	blockEnablePath:
		{
			int slot = t->CurrentLocalSlot(20);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	blockGate14:
		if (!gate(14))
			return;
	blockLodCheck:
		elemNode = (t->CurrentLocalSlot(20) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(20)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(20) : nullptr;
		chosenNode = (t->CurrentLocalSlot(21) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(21)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(21) : nullptr;
		// Native GetLod @0x501080 returns movzx byte (unsigned
		// 0..255) in eax; the caller compares full eax >= 8.
		lodF = chosenNode ? (float)(int)(unsigned char)chosenNode->GetLod() : 0.0f;
		{
			Node* const common84_58 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58);
			PollEntityProp(common84_58, 4, pollWord);
		}
		if (lodF >= 8.0f || pollWord != 0)
			goto blockSetWorldAlt;
		goto blockCloneChosen;
	blockSetWorldAlt:
		worldPosOf(chosenNode, vecP);
		setWorldPosOf(elemNode, vecP);
	blockGate20:
		if (!gate(20))
			return;
		goto blockTail7534BB;
	blockCloneChosen:
		{
			uint32_t cloneWord = chosenNode
				? *(const uint32_t*)((const char*)chosenNode + 0x50) : 0;
			ListCloneSelfWord(cloneWord, 65);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(22), 65);
			t->CurrentLocalSlot(22) = (int)cloneWord;
		}
		distChosen = lodDistanceOf(chosenNode);
		if (distChosen <= 50.0f)
			goto blockScanMid;
		// distChosen > 50: far scan.
		t->CurrentLocalSlot(23) = 0;
		t->CurrentLocalSlot(24) = 0;
		t->CurrentLocalSlot(25) = 0;
		count22 = RawListCount((uint32_t)t->CurrentLocalSlot(22), 65);
		for (;;)
		{
			if (t->CurrentLocalSlot(25) >= count22)
				break;
			candWord = RawListElemWord((uint32_t)t->CurrentLocalSlot(22), 65, t->CurrentLocalSlot(25));
			t->CurrentLocalSlot(23) = (int)candWord;
			foundNode = (candWord && IsRegisteredNode((Node*)(uintptr_t)candWord))
				? (Node*)(uintptr_t)candWord : nullptr;
			// Native far scan (@0x752907): fld 40.0; fcomip
			// against the element distance; ja sets the flag --
			// i.e. 40.0 > dist, flag when dist < 40.0f.
			if (lodDistanceOf(foundNode) < 40.0f)
			{
				t->CurrentLocalSlot(24) = 1;
				break;
			}
			++t->CurrentLocalSlot(25);
		}
		if (t->CurrentLocalSlot(24) == 0)
			goto blockTail7534BB;
		foundNode = (t->CurrentLocalSlot(23) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(23)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(23) : nullptr;
		{
			const float dFound = lodDistanceOf(foundNode);
			const float dChosen = lodDistanceOf(chosenNode);
			// Native x87: (45.0f - dFound) is rounded to float
			// (fstp temp @0x7529F4), the division itself runs in
			// 80-bit and rounds once on fstp to local26.
			localFloat(26) = (float)((double)(45.0f - dFound) / ((double)dChosen - (double)dFound));
			worldPosOf(foundNode, vecP);
			worldPosOf(chosenNode, vecQ);
			vecE = Vector4f(
				vecP.x + (vecQ.x - vecP.x) * localFloat(26),
				vecP.y + (vecQ.y - vecP.y) * localFloat(26),
				vecP.z + (vecQ.z - vecP.z) * localFloat(26), 0.0f);
		}
	blockGate15:
		if (!gate(15))
			return;
		elemNode = (t->CurrentLocalSlot(20) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(20)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(20) : nullptr;
		getLocalVec(27, vecE);
		setWorldPosOf(elemNode, vecE);
	blockGate16:
		if (!gate(16))
			return;
		goto blockTail7534BB;
	blockScanMid:
		// Native (@0x752E91, dist <= 50 branch): fld 40.0;
		// fcomip vs dist; jbe to the own-pos SetWorldPos block
		// when 40.0 <= dist (equality included) -- scan only
		// when dist < 40.0f.
		distElem = lodDistanceOf(chosenNode);
		if (distElem >= 40.0f)
			goto blockSetOwnPos;
		t->CurrentLocalSlot(23) = 0;
		t->CurrentLocalSlot(24) = 0;
		t->CurrentLocalSlot(30) = 0;
		count22 = RawListCount((uint32_t)t->CurrentLocalSlot(22), 65);
		for (;;)
		{
			if (t->CurrentLocalSlot(30) >= count22)
				break;
			candWord = RawListElemWord((uint32_t)t->CurrentLocalSlot(22), 65, t->CurrentLocalSlot(30));
			t->CurrentLocalSlot(23) = (int)candWord;
			foundNode = (candWord && IsRegisteredNode((Node*)(uintptr_t)candWord))
				? (Node*)(uintptr_t)candWord : nullptr;
			if (lodDistanceOf(foundNode) > 50.0f)
			{
				t->CurrentLocalSlot(24) = 1;
				break;
			}
			++t->CurrentLocalSlot(30);
		}
		if (t->CurrentLocalSlot(24) == 0)
			goto blockTail7534BB;
		foundNode = (t->CurrentLocalSlot(23) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(23)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(23) : nullptr;
		{
			const float dChosen = lodDistanceOf(chosenNode);
			const float dFound = lodDistanceOf(foundNode);
			// Native x87 ratio (see far branch): float-rounded
			// numerator, 80-bit division, single rounding.
			localFloat(26) = (float)((double)(45.0f - dChosen) / ((double)dFound - (double)dChosen));
			worldPosOf(foundNode, vecP);
			worldPosOf(chosenNode, vecQ);
			vecE = Vector4f(
				vecP.x + (vecP.x - vecQ.x) * localFloat(26),
				vecP.y + (vecP.y - vecQ.y) * localFloat(26),
				vecP.z + (vecP.z - vecQ.z) * localFloat(26), 0.0f);
		}
	blockGate17:
		if (!gate(17))
			return;
		elemNode = (t->CurrentLocalSlot(20) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(20)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(20) : nullptr;
		getLocalVec(27, vecE);
		setWorldPosOf(elemNode, vecE);
	blockGate18:
		if (!gate(18))
			return;
		goto blockTail7534BB;
	blockSetOwnPos:
		worldPosOf(chosenNode, vecP);
		setWorldPosOf(elemNode, vecP);
	blockGate19:
		if (!gate(19))
			return;
		goto blockTail7534BB;
	blockTail7534BB:
		elemNode = (t->CurrentLocalSlot(20) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(20)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(20) : nullptr;
		if (elemNode)
		{
			const float zero = 0.0f;
			elemNode->CallPropertySetter(0x287, &zero);
			elemNode->ForceLodCalculation();
		}
	blockGate21:
		if (!gate(21))
			return;
		{
			Node* const w0Node = (t->CurrentLocalSlot(0) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(0)))
				? (Node*)(uintptr_t)t->CurrentLocalSlot(0) : nullptr;
			uint32_t trigBuf[2] = { (uint32_t)t->CurrentLocalSlot(20), 0 };
			if (w0Node)
				w0Node->TriggerGlobalScript(0x3c9, trigBuf);
		}
	blockGate22:
		if (!gate(22))
			return;
		elemNode = (t->CurrentLocalSlot(20) && IsRegisteredNode((Node*)(uintptr_t)t->CurrentLocalSlot(20)))
			? (Node*)(uintptr_t)t->CurrentLocalSlot(20) : nullptr;
		if (elemNode)
		{
			const float setterVal = (ParamWord(ParamNode(CacheScriptNode, 0x270), 0xc) != 0) ? 1.0f : 2.0f;
			elemNode->CallPropertySetter(0x281, &setterVal);
		}
		goto blockCommon752982;
	blockCommon752982:
		if (ParamWord(node, 0x1c) != 0)
			goto blockInc;
		framePark(24);
		return;
	blockGate25:
		if (!gate(25))
			return;
		goto blockInc;
	blockInc:
		++t->CurrentLocalSlot(17);
		goto blockLoopHead;
	blockLoopDone:
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, 0);
		framePark(26);
		return;
	}

	// Native 0x7513A0 (method id 0x1D7, thread Proc_751280).
	// Purpose: reset the selection params (+0x20 = -1, +0x24 = 0,
	// +0x1C = 1, local0 = 0, markers 7/8/6), then Helper_62E140
	// -disable every element of the Cache params[0x514] entity list
	// (marker 0x125 on Cache per element and per pass), bailing to
	// the Decrease tail when the thread gains a saved callstack.
	static void State_7513A0(ScriptThread* t, void*)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x7513a0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x20, 0xffffffff);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x24, 0);
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, 1);
		t->CurrentLocalSlot(0) = 0;
		for (;;)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x125);
			const int32_t last = RawListCount(ParamWord(CacheScriptNode, 0x514), 65) - 1;
			if (t->CurrentLocalSlot(0) > last)
				break;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x125);
			int slot = (int)RawListElemWord(ParamWord(CacheScriptNode, 0x514), 65, t->CurrentLocalSlot(0));
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (t && t->HasSavedCallStack())
				break;
			++t->CurrentLocalSlot(0);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7514C0 (method id 0x329, thread Proc_751280).
	// Purpose: store the method argument in params[0x20] (or -1
	// when the argument is 0xE or 0x21), journaling 7 first;
	// Decrease tail jmp.
	static void State_7514C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x7514c0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(7);
		uint32_t value = ArgWord(args);
		if (value == 0xe || value == 0x21)
			value = 0xffffffff;
		SetParamWord(node, 0x20, value);
		t->DecreaseStateMessageCount();
	}

	// Native 0x751510 (method id 0x327, thread Proc_751280).
	// Purpose: stash params[0x20] into local2, journal 7 on the
	// current node, reset params[0x20] to -1 and write local2 back
	// through args[0]; Decrease tail jmp.
	static void State_751510(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x751510\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		t->CurrentLocalSlot(2) = (int)ParamWord(node, 0x20);
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x20, 0xffffffff);
		if (args)
			*reinterpret_cast<uint32_t*>(args) = (uint32_t)t->CurrentLocalSlot(2);
		t->DecreaseStateMessageCount();
	}

	// Native 0x751560 (method id 0x3F9, thread Proc_751280).
	// Purpose: pick a random pedestrian path point near a target:
	// AuxQuadTreeQuery (tBuiltin @0x4865A0) with buf {0, args[1..3]
	// vec, 10.0f, 2, 1} replaces local4's entity list (Delete old);
	// when non-empty, Rand_integer(count) selects params[0x14]
	// (marker 4) and local3 = 1. Otherwise (markers 1/1/1) a random
	// params[0x08] s_pedestrian_points element's PathPoint word is
	// selected (marker 4), or params[0x14] = 0 (marker 4) when that
	// list is empty. Tail: marker 5, params[0x18] = 0, args[0] =
	// local3; Decrease tail.
	static void State_751560(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x751560\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		t->CurrentLocalSlot(3) = 0;
		int auxBuf[7] = { 0, (int)ArgWordAt(args, 1), (int)ArgWordAt(args, 2), (int)ArgWordAt(args, 3), 0, 2, 1 };
		{
			const float radius = 10.0f;
			std::memcpy(&auxBuf[4], &radius, sizeof(radius));
		}
		if (tBuiltin)
			tBuiltin->AuxQuadTreeQuery(auxBuf);
		ListDeleteWord((uint32_t)t->CurrentLocalSlot(4), 65);
		t->CurrentLocalSlot(4) = auxBuf[0];
		if (RawListCount((uint32_t)t->CurrentLocalSlot(4), 65) > 0)
		{
			int randIdx = RawListCount((uint32_t)t->CurrentLocalSlot(4), 65);
			if (tBuiltin)
				tBuiltin->Rand_integer(&randIdx);
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x14, RawListElemWord((uint32_t)t->CurrentLocalSlot(4), 65, randIdx));
			t->CurrentLocalSlot(3) = 1;
		}
		else
		{
			if (node)
				node->_86B4B0(1);
			const int count243 = RawListCount(ParamWord(node, 0x8), 243);
			if (count243 > 0)
			{
				if (node)
					node->_86B4B0(1);
				if (node)
					node->_86B4B0(1);
				int randIdx = count243;
				if (tBuiltin)
					tBuiltin->Rand_integer(&randIdx);
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x14, RawListElemWord(ParamWord(node, 0x8), 243, randIdx));
				t->CurrentLocalSlot(3) = 1;
			}
			else
			{
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x14, 0);
			}
		}
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x18, 0);
		if (args)
			*reinterpret_cast<uint32_t*>(args) = (uint32_t)t->CurrentLocalSlot(3);
		t->DecreaseStateMessageCount();
	}

	// Native 0x751710 (method id 0x3FA, thread Proc_751280).
	// Purpose: pick a random path point to move to, under a
	// ProfileBegin/End "RequestPathPoint" bracket (skipped on the
	// saved-callstack Decrease exits). args[0] null: params[0x18]/
	// params[0x14] = 0 (markers 5/4/1), local6 = count of the
	// params[0x08] list; when positive local7 = Rand_integer(count)
	// (markers 1/1/4) and params[0x14] = that element. args[0]
	// non-null: params[0x18] = args[1] (marker 5), local8 = clone of
	// args[0]+0x50's entity list (old local8 deleted); empty ->
	// params[0x14]/params[0x18] = 0 (markers 4/5). Else local9-11 =
	// world pos of args[0]; random element -> params[0x14]
	// (local0 = index, marker 4); when args[2] is nonzero,
	// Helper_750FB0 tests it (result -> local12), re-rolling while
	// params[0x14] == params[0x18] or (args[2] && local12) -- the
	// second re-roll re-rolls once more under the same test, the
	// third (at 0x751A4C) is unconditional after acceptance.
	// Tail: marker 5, params[0x18] = args[0], local5 = 0,
	// ProfileEnd, Decrease.
	static void State_751710(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x751710\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int profileBuf[2] = { (int)(uintptr_t)"RequestPathPoint", 2 };
		if (tBuiltin)
			tBuiltin->ProfileBegin(profileBuf);
		auto finishDecrease = [&]() {
			t->DecreaseStateMessageCount();
		};
		auto pickRandomFromLocal8 = [&]() {
			int randIdx = RawListCount((uint32_t)t->CurrentLocalSlot(8), 65);
			if (tBuiltin)
				tBuiltin->Rand_integer(&randIdx);
			t->CurrentLocalSlot(0) = randIdx;
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x14, RawListElemWord((uint32_t)t->CurrentLocalSlot(8), 65, randIdx));
		};
		auto helperTest = [&]() {
			uint32_t buf[5] = { 0, ParamWord(node, 0x14),
				(uint32_t)t->CurrentLocalSlot(9), (uint32_t)t->CurrentLocalSlot(10), (uint32_t)t->CurrentLocalSlot(11) };
			ScriptThread::CurrentScriptNode = node;
			Helper_750FB0(t, buf);
			t->CurrentLocalSlot(12) = (int)buf[0];
		};
		if (ArgWord(args) == 0)
		{
			if (node)
				node->_86B4B0(5);
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x18, 0);
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x14, 0);
			const int count243 = RawListCount(ParamWord(node, 0x8), 243);
			t->CurrentLocalSlot(6) = count243;
			if (count243 > 0)
			{
				if (node)
					node->_86B4B0(1);
				int randIdx = count243;
				if (tBuiltin)
					tBuiltin->Rand_integer(&randIdx);
				t->CurrentLocalSlot(7) = randIdx;
				if (node)
					node->_86B4B0(1);
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x14, RawListElemWord(ParamWord(node, 0x8), 243, randIdx));
			}
			if (tBuiltin)
				tBuiltin->ProfileEnd(profileBuf);
			finishDecrease();
			return;
		}
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x18, ArgWordAt(args, 1));
		{
			Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
			uint32_t cloneWord = (argNode && IsRegisteredNode(argNode))
				? *(const uint32_t*)((const char*)argNode + 0x50) : 0;
			ListCloneSelfWord(cloneWord, 65);
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(8), 65);
			t->CurrentLocalSlot(8) = (int)cloneWord;
		}
		if (RawListCount((uint32_t)t->CurrentLocalSlot(8), 65) == 0)
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x14, 0);
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x18, 0);
			t->CurrentLocalSlot(5) = 0;
			if (tBuiltin)
				tBuiltin->ProfileEnd(profileBuf);
			finishDecrease();
			return;
		}
		{
			Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			if (argNode && IsRegisteredNode(argNode))
				argNode->GetWorldPos(wp);
			t->CurrentLocalSlot(9) = (int)FloatWord(wp.x);
			t->CurrentLocalSlot(10) = (int)FloatWord(wp.y);
			t->CurrentLocalSlot(11) = (int)FloatWord(wp.z);
		}
		if (t && t->HasSavedCallStack())
		{
			finishDecrease();
			return;
		}
		pickRandomFromLocal8();
		t->CurrentLocalSlot(12) = 0;
		if (ArgWordAt(args, 2) != 0)
		{
			helperTest();
			if (t && t->HasSavedCallStack())
			{
				finishDecrease();
				return;
			}
		}
		for (int reroll = 0; reroll < 2; ++reroll)
		{
			const bool sameAsPrev = ParamWord(node, 0x14) == ParamWord(node, 0x18);
			const bool retry = sameAsPrev ||
				(ArgWordAt(args, 2) != 0 && t->CurrentLocalSlot(12) != 0);
			if (!retry)
				break;
			pickRandomFromLocal8();
			t->CurrentLocalSlot(12) = 0;
			if (ArgWordAt(args, 2) != 0 && reroll == 0)
			{
				helperTest();
				if (t && t->HasSavedCallStack())
				{
					finishDecrease();
					return;
				}
			}
		}
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x18, ArgWord(args));
		t->CurrentLocalSlot(5) = 0;
		if (tBuiltin)
			tBuiltin->ProfileEnd(profileBuf);
		finishDecrease();
	}

	// Native 0x751AE0 (method id 0x33E, thread Proc_751280).
	// Purpose: add the argument node to the params[0x0C] entity
	// list when absent (find-index op7 == -1: markers 2/2, op9
	// push), then when its property 4 poll is nonzero journal 0
	// and store the argument in params[0x04]; Decrease tail.
	static void State_751AE0(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x751ae0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		uint32_t key = ArgWord(args);
		if (ListFindIndex(ParamWord(node, 0xc), 65, &key) == -1)
		{
			if (node)
				node->_86B4B0(2);
			ListPushWord(ParamWord(node, 0xc), 65, ArgWord(args));
			uint32_t prop4 = 0;
			Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
			PollEntityProp((argNode && IsRegisteredNode(argNode)) ? argNode : nullptr, 4, prop4);
			if (prop4 != 0)
			{
				if (node)
					node->_86B4B0(0);
				SetParamWord(node, 0x4, ArgWord(args));
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x751B80 (method id 0x33F, thread Proc_751280).
	// Purpose: remove the argument node from the params[0x0C]
	// entity list (find-index op7 -> local13; when > -1: marker 2,
	// op4 erase at local13, and when the argument was params[0x04]
	// journal 0 and restore params[0x04] = params[0x10]); Decrease
	// tail.
	static void State_751B80(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x751b80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		uint32_t key = ArgWord(args);
		const int found = ListFindIndex(ParamWord(node, 0xc), 65, &key);
		t->CurrentLocalSlot(13) = found;
		if (found > -1)
		{
			if (node)
				node->_86B4B0(2);
			ListEraseAt(ParamWord(node, 0xc), 65, found);
			if (ParamWord(node, 0x4) == ArgWord(args))
			{
				if (node)
					node->_86B4B0(0);
				SetParamWord(node, 0x4, ParamWord(node, 0x10));
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x751C30 (method id 0x33D, thread Proc_751280).
	// Purpose: erase the first params[0x08] s_pedestrian_points
	// element whose PathPoint (first word) equals the argument
	// (op4 at local0, markers 1 per pass/element), then Decrease;
	// Decrease directly when the scan exhausts the list.
	static void State_751C30(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x751c30\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		t->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(1);
		for (;;)
		{
			if (t->CurrentLocalSlot(0) > RawListCount(ParamWord(node, 0x8), 243) - 1)
				break;
			if (node)
				node->_86B4B0(1);
			const uint32_t firstWord = RawListElemFirstWord(ParamWord(node, 0x8), 243, t->CurrentLocalSlot(0));
			if (node)
				node->_86B4B0(1);
			if (firstWord == ArgWord(args))
			{
				ListEraseAt(ParamWord(node, 0x8), 243, t->CurrentLocalSlot(0));
				break;
			}
			++t->CurrentLocalSlot(0);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7537A0 (method id 0x33C, thread Proc_751D20).
	// Purpose: reinstall Proc_751D20 over itself via
	// StoreMethodInformation @0x48CDF0 (a2=-1; old and new both
	// 0x751D20, CurrentScriptNode, Global[389] @0xA3BDB8);
	// DecreaseStateMessageCount tail jmp. (Re)starts the
	// path-point search machine's frame.
	static void State_7537A0(ScriptThread* t, void*)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x7537a0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		t->StoreMethodInformation(&Proc_751D20, -1, &Proc_751D20, node,
		                          (Scriptbaked*)GlobalScriptsArray[389]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x753AD0 (method id 0x13A, thread Proc_751280).
	// Purpose: bind the DefaultNeighborhood node (FindNode_Impl
	// @0x88EB60 on the current node, marker 3) into params[0x10];
	// when the thread has no saved callstack, journal 0, copy it
	// to params[0x04], SetScriptPriority(2) (@0x4A0C40) and
	// StoreMethodInformation-install Proc_751D20 via @0x48CE10
	// (a2=0; Global[389]); Decrease tail.
	static void State_753AD0(ScriptThread* t, void*)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x753ad0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int fa[2] = { 0, (int)(uintptr_t)"DefaultNeighborhood" };
		if (node)
			node->FindNode_Impl(fa);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x10, (uint32_t)fa[0]);
		if (!(t && t->HasSavedCallStack()))
		{
			if (node)
				node->_86B4B0(0);
			SetParamWord(node, 0x4, ParamWord(node, 0x10));
			if (node)
				node->SetScriptPriority(2);
			t->StoreMethodInformation(&Proc_751280, 0, &Proc_751D20, node,
			                          (Scriptbaked*)GlobalScriptsArray[389]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x753B50 (method id 0x13C, thread Proc_751280).
	// Purpose: purge unload-tagged neighbourhood entries, then
	// hand the node to Proc_751D20. Helper_629490 (under Common)
	// on params[0x14] (marker 4) and params[0x18] (marker 5), then
	// Helper_62F310 (under Common, marker 2 x2) filters
	// params[0x0C]; each step bails to Decrease on a gained saved
	// callstack. Loop (marker 1): clone each params[0x08]
	// s_pedestrian_points element into local1 (Struct Clone
	// @0x87AD80, Delete old local1 @0x87AE10); a PathPoint tagged
	// for unload (@0x88D490) is zeroed and the element erased
	// (op4, index not advanced), else a tagged Neighborhood is
	// zeroed and the index advances. Finally
	// StoreMethodInformation via @0x48CE10 (a2=0; Proc_751280 ->
	// Proc_751D20, Global[389]); Decrease tail.
	static void State_753B50(ScriptThread* t, void*)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x753b50\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x14) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629490(t, pair);
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x14, pair[0]);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x18) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629490(t, pair);
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x18, pair[0]);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(2);
		{
			int pair[2] = { 0, (int)ParamWord(node, 0xc) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F310(t, pair);
			if (node)
				node->_86B4B0(2);
			// Native caller deletes the old params[0x0C] list
			// (@0x8718D0 on &params[0x0C] @0x753C2E) before storing
			// the filtered clone.
			ListDeleteWord(ParamWord(node, 0xc), 65);
			SetParamWord(node, 0xc, (uint32_t)pair[0]);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		t->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(1);
		for (;;)
		{
			if (t->CurrentLocalSlot(0) >= RawListCount(ParamWord(node, 0x8), 243))
				break;
			if (node)
				node->_86B4B0(1);
			uint32_t* const elemWords = RawListElemPtr(ParamWord(node, 0x8), 243, t->CurrentLocalSlot(0));
			uint32_t* const clone = PedPointsCloneWords(elemWords);
			PedPointsDelete(t->CurrentLocalSlot(1));
			t->CurrentLocalSlot(1) = (int)(uintptr_t)clone;
			{
				uint32_t* const words = clone;
				Node* const field0Node = (words[0] && IsRegisteredNode((Node*)(uintptr_t)words[0]))
					? (Node*)(uintptr_t)words[0] : nullptr;
				bool erased = false;
				if (field0Node && field0Node->GetIsTaggedForUnload())
				{
					words[0] = 0;
					erased = true;
				}
				else
				{
					Node* const field1Node = (words[1] && IsRegisteredNode((Node*)(uintptr_t)words[1]))
						? (Node*)(uintptr_t)words[1] : nullptr;
					if (field1Node && field1Node->GetIsTaggedForUnload())
						words[1] = 0;
				}
				if (erased)
				{
					if (node)
						node->_86B4B0(1);
					ListEraseAt(ParamWord(node, 0x8), 243, t->CurrentLocalSlot(0));
				}
				else
				{
					++t->CurrentLocalSlot(0);
				}
			}
			if (node)
				node->_86B4B0(1);
		}
		t->StoreMethodInformation(&Proc_751280, 0, &Proc_751D20, node,
		                          (Scriptbaked*)GlobalScriptsArray[389]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x753D70 (method id 0x33B, thread Proc_751280).
	// Purpose: run Helper_7537D0 for the argument node: store
	// args[1] into the local14 s_pedestrian_points field0, build
	// the helper target vec from args[1]'s world pos, run the
	// helper (result -> struct field1); when the thread has no
	// saved callstack, journal 1 and op9-push the struct
	// {argsNode, bestNode} onto the params[0x08] list; Decrease tail.
	static void State_753D70(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x753d70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const structWords = (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(14);
		if (structWords)
			structWords[0] = ArgWordAt(args, 1);
		uint32_t buf[4] = {};
		{
			Node* const argNode = (Node*)(uintptr_t)ArgWordAt(args, 1);
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			if (argNode && IsRegisteredNode(argNode))
				argNode->GetWorldPos(wp);
			buf[1] = FloatWord(wp.x);
			buf[2] = FloatWord(wp.y);
			buf[3] = FloatWord(wp.z);
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7537D0(t, buf);
		if (structWords)
			structWords[1] = buf[0];
		if (!(t && t->HasSavedCallStack()))
		{
			if (node)
				node->_86B4B0(1);
			if (structWords)
				PedPointsListPushClone(ParamWord(node, 0x8), structWords);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x753E30 (method id 0x325, thread Proc_751280).
	// Purpose: run Helper_7537D0 with the target vec from
	// args[1..3] and write its best-node result back into
	// args[0]; Decrease tail (the helper buf is
	// {out, args[1], args[2], args[3]} as decoded at 0x753E38).
	static void State_753E30(ScriptThread* t, void* args)
	{
		Trace("[master_control_pedestrian_path_ctrl] state 0x753e30\n");
		uint32_t buf[4] = { 0, ArgWordAt(args, 1), ArgWordAt(args, 2), ArgWordAt(args, 3) };
		Helper_7537D0(t, buf);
		if (args)
			*reinterpret_cast<uint32_t*>(args) = buf[0];
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_pedestrian_path_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x751280 at 0x753EC8 in native ctor 0x753E80.
		inst->SetField60(&Proc_751280);

		inst->AddMember(0xccc, nullptr, 0);
		inst->AddMember(0xccd, nullptr, 0);
		inst->AddMember(0xcce, nullptr, 0);
		inst->AddMember(0xccf, nullptr, 0);
		inst->AddMember(0xcd0, nullptr, 0);
		inst->AddMember(0xcd1, nullptr, 0);
		inst->AddMember(0xcd2, (char*)"true", 0);
		inst->AddMember(0xcd3, (char*)"-1", 0);
		inst->AddMember(0xae8, (char*)"0", 0);
		inst->AddMember(0xcd4, (char*)"6", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	Registrations from native ctor 0x753E80 (13 methods,
		//	34 locals in native order; field_60 0x751280 above).
		inst->AddMethod(0x13a, &Proc_751280, &State_753AD0);
		inst->AddMethod(0x13c, &Proc_751280, &State_753B50);
		inst->AddMethod(0x1d7, &Proc_751280, &State_7513A0);
		inst->AddMethod(0x325, &Proc_751280, &State_753E30);
		inst->AddMethod(0x327, &Proc_751280, &State_751510);
		inst->AddMethod(0x329, &Proc_751280, &State_7514C0);
		inst->AddMethod(0x33b, &Proc_751280, &State_753D70);
		inst->AddMethod(0x33c, &Proc_751D20, &State_7537A0);
		inst->AddMethod(0x33d, &Proc_751280, &State_751C30);
		inst->AddMethod(0x33e, &Proc_751280, &State_751AE0);
		inst->AddMethod(0x33f, &Proc_751280, &State_751B80);
		inst->AddMethod(0x3f9, &Proc_751280, &State_751560);
		inst->AddMethod(0x3fa, &Proc_751280, &State_751710);

		inst->AddLocal(&Proc_751280, tINTEGER);
		inst->AddLocal(&Proc_751280, (DataType*)GlobalScriptsArray[43]);
		inst->AddLocal(&Proc_751280, tINTEGER);
		inst->AddLocal(&Proc_751280, tTRUTH);
		inst->AddLocal(&Proc_751280, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_751280, tEntity);
		inst->AddLocal(&Proc_751280, tINTEGER);
		inst->AddLocal(&Proc_751280, tINTEGER);
		inst->AddLocal(&Proc_751280, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_751280, tVECTOR);
		inst->AddLocal(&Proc_751280, tTRUTH);
		inst->AddLocal(&Proc_751280, tINTEGER);
		inst->AddLocal(&Proc_751280, (DataType*)GlobalScriptsArray[43]);
		inst->AddLocal(&Proc_751D20, tEntity);
		inst->AddLocal(&Proc_751D20, tINTEGER);
		inst->AddLocal(&Proc_751D20, tNUMBER);
		inst->AddLocal(&Proc_751D20, tVECTOR);
		inst->AddLocal(&Proc_751D20, tVECTOR);
		inst->AddLocal(&Proc_751D20, tVECTOR);
		inst->AddLocal(&Proc_751D20, tVECTOR);
		inst->AddLocal(&Proc_751D20, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_751D20, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_751D20, tINTEGER);
		inst->AddLocal(&Proc_751D20, tINTEGER);
		inst->AddLocal(&Proc_751D20, tINTEGER);
		inst->AddLocal(&Proc_751D20, tEntity);
		inst->AddLocal(&Proc_751D20, tEntity);
		inst->AddLocal(&Proc_751D20, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Proc_751D20, tEntity);
		inst->AddLocal(&Proc_751D20, tTRUTH);
		inst->AddLocal(&Proc_751D20, tINTEGER);
		inst->AddLocal(&Proc_751D20, tNUMBER);
		inst->AddLocal(&Proc_751D20, tVECTOR);
		inst->AddLocal(&Proc_751D20, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_pedestrian_path_ctrl::Create();
