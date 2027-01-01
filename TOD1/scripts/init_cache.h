class init_cache : public Scriptbaked
{
public:
	//  Thread entry @0x70EEB0 (field_60; also thread handler for methods
	//  173/0x1E7/0x509), REA pseudocode: state 0 falls through, states
	//  1/2 pop-wait on ref 2, any other state pops the callstack; then
	//  parks asleep (state 1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_70EEB0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (r == 1)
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

	//  Descendant walk (same shape as the @70EF30/@70EF90/@70EFF0/
	//  @70F050 family, REA pseudocode): trigger scriptId on every
	//  descendant of *sceneSlot, depth-first, re-reading the sibling
	//  link after each recursion; bail when the thread gains a ref.
	static void CacheWalk(ScriptThread* thread, int* sceneSlot, const int scriptId)
	{
		Node* scene = (Node*)(uintptr_t)*sceneSlot;
		Node* savedCurrent = ScriptThread::CurrentScriptNode;

		for (Node* child = scene ? scene->m_FirstChild : nullptr; child;)
		{
			child->TriggerGlobalScript(scriptId, nullptr);
			if (thread->HasCallStackRef())
				return;

			int32_t childSlot = (int32_t)(uintptr_t)child;
			ScriptThread::CurrentScriptNode = savedCurrent;
			CacheWalk(thread, &childSlot, scriptId);
			if (thread->HasCallStackRef())
				return;

			child = child->m_NextSibling;
		}
	}

	//  Mega-proc @0x719070 first procedure (REA + objdump decomposition):
	//  cache-node parameter fill. Phases 4-6 below are generated from the
	//  @719070 disassembly (GetPropertyId/GetMessageId/FindNode triplets with
	//  notify ids and Cache parameter offsets, verified against raw objdump;
	//  stage-1 two-stage find names resolved via the callee-saved %ebx string
	//  pointer). Phases 1-3 and 7-8 are hand-ported from the same evidence.
	//  The sibling procedures @71E280 -> @71CC80 -> @71C230 chained from
	//  @720C80's tail are ported below (MegaProc71E280/MegaProc71CC80/
	//  MegaProc71C230); @71C230's tail reaches the @716050 animation fill.
	static void MegaProc719070(ScriptThread* thread, int* sceneSlot)
	{
		Node* cacheNode = CacheScriptNode;
		uint32_t* cacheParams = cacheNode->m_Parameters;
		float* cacheParamsF = (float*)cacheParams;

		//  Phase 1-2: scene time multiplier + scalar cache params.
		static_cast<Scene*>(ScriptThread::CurrentScriptNode->GetScene())->SetTimeMultiplier(1.0f);
		cacheNode->_86B4B0(0x148);
		cacheParamsF[0x5A0 / sizeof(uint32_t)] = 0.95f;
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0x149);
		cacheParamsF[0x5A4 / sizeof(uint32_t)] = 0.8f;
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0x4);
		cacheParamsF[0x90 / sizeof(uint32_t)] = 0.05f;
		if (thread->HasCallStackRef()) return;

		//  Phase 3: NoGore config gate.
		{
			int ga[2] = {0, (int)"NoGore"};
			tBuiltin->GetConfigTruth(ga);
			if (ga[0] != 0)
			{
				cacheNode->_86B4B0(0x153);
				cacheParams[0x5CC / sizeof(uint32_t)] = 0;
			}
		}
		if (thread->HasCallStackRef()) return;
		//  Phases 4-6 (generated from @719070 disassembly and verified
		//  against raw objdump): property-id resolutions, command-id
		//  resolutions and node lookups into CacheScriptNode parameters,
		//  each block ending with the native callstack-ref bail-out.
		Node* sceneNode = (Node*)(uintptr_t)*sceneSlot;
		Node* stageRoot = nullptr;
		{ int ga[2] = {0, (int)"AICtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(11);
		  CacheScriptNode->m_Parameters[43] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"destroyable_object"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(12);
		  CacheScriptNode->m_Parameters[44] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"liftable"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(13);
		  CacheScriptNode->m_Parameters[45] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"BoneCtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(14);
		  CacheScriptNode->m_Parameters[46] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"AIType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(15);
		  CacheScriptNode->m_Parameters[47] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"MoveType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(16);
		  CacheScriptNode->m_Parameters[48] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Health"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(17);
		  CacheScriptNode->m_Parameters[49] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"TargetCtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(18);
		  CacheScriptNode->m_Parameters[50] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Base_type"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(19);
		  CacheScriptNode->m_Parameters[51] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"WorldPos"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(20);
		  CacheScriptNode->m_Parameters[52] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Sub_Type"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(21);
		  CacheScriptNode->m_Parameters[53] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"MoveCtrlType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(22);
		  CacheScriptNode->m_Parameters[54] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"MoveCtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(23);
		  CacheScriptNode->m_Parameters[55] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Animation_type"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(24);
		  CacheScriptNode->m_Parameters[56] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Door_Open_Sound"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(25);
		  CacheScriptNode->m_Parameters[57] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"IsAddedToRadar"}; sceneNode->GetPropertyId(ga);
		  } // (result discarded natively: no notify/store)
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Animation"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(26);
		  CacheScriptNode->m_Parameters[58] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Resource"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(28);
		  CacheScriptNode->m_Parameters[60] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"ResourceType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(29);
		  CacheScriptNode->m_Parameters[61] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"ActualResourceType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(30);
		  CacheScriptNode->m_Parameters[62] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"opacity"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(31);
		  CacheScriptNode->m_Parameters[63] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"cam_subtype"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(32);
		  CacheScriptNode->m_Parameters[64] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Active_Texture_Set"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(33);
		  CacheScriptNode->m_Parameters[65] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"WeaponCtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(34);
		  CacheScriptNode->m_Parameters[66] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Teleport_to"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(35);
		  CacheScriptNode->m_Parameters[67] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"TargetName"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(36);
		  CacheScriptNode->m_Parameters[68] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"WeaponClass"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(37);
		  CacheScriptNode->m_Parameters[69] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Shadowradius"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(38);
		  CacheScriptNode->m_Parameters[70] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Movie"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(39);
		  CacheScriptNode->m_Parameters[71] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Act_on_inside"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(40);
		  CacheScriptNode->m_Parameters[72] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"IsVehicle"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(41);
		  CacheScriptNode->m_Parameters[73] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Prop_Wear_Sub_Type"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(42);
		  CacheScriptNode->m_Parameters[74] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Specific_ID"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(43);
		  CacheScriptNode->m_Parameters[75] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"target_speed"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(44);
		  CacheScriptNode->m_Parameters[76] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Is_Here_Distance"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(45);
		  CacheScriptNode->m_Parameters[77] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Collisionflags"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(46);
		  CacheScriptNode->m_Parameters[78] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"dynamically_lit"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(47);
		  CacheScriptNode->m_Parameters[79] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"block_id"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(48);
		  CacheScriptNode->m_Parameters[80] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"FactionID"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(49);
		  CacheScriptNode->m_Parameters[81] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"ActivatorType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(50);
		  CacheScriptNode->m_Parameters[82] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Loop_Track"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(51);
		  CacheScriptNode->m_Parameters[83] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"MarcoDist"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(52);
		  CacheScriptNode->m_Parameters[84] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"CameraCtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(53);
		  CacheScriptNode->m_Parameters[85] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"DefaultCameraPivot"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(54);
		  CacheScriptNode->m_Parameters[86] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Mission"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(55);
		  CacheScriptNode->m_Parameters[87] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"TrigAmount"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(56);
		  CacheScriptNode->m_Parameters[88] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"CameraAction"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(57);
		  CacheScriptNode->m_Parameters[89] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"collisionpivot"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(58);
		  CacheScriptNode->m_Parameters[90] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"FactionID"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(59);
		  CacheScriptNode->m_Parameters[91] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Traficblocker"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(60);
		  CacheScriptNode->m_Parameters[92] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"PathType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(61);
		  CacheScriptNode->m_Parameters[93] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"mc_Active"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(62);
		  CacheScriptNode->m_Parameters[94] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"enable3d"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(63);
		  CacheScriptNode->m_Parameters[95] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"HasUseCondition"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(64);
		  CacheScriptNode->m_Parameters[96] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Reactivate"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(65);
		  CacheScriptNode->m_Parameters[97] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"TrafficMaxDensity"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(66);
		  CacheScriptNode->m_Parameters[98] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"TrafficCurrentDensity"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(67);
		  CacheScriptNode->m_Parameters[99] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"HasUseVehicleCondition"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(68);
		  CacheScriptNode->m_Parameters[100] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"SpatialBlockedTime"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(69);
		  CacheScriptNode->m_Parameters[101] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Random_sounds"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(70);
		  CacheScriptNode->m_Parameters[102] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Solo_pivot"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(71);
		  CacheScriptNode->m_Parameters[103] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Is_Pool_Water"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(72);
		  CacheScriptNode->m_Parameters[104] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Collect_id"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(73);
		  CacheScriptNode->m_Parameters[105] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"PhysicCtrl"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(74);
		  CacheScriptNode->m_Parameters[106] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"AlwaysGlueTo"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(75);
		  CacheScriptNode->m_Parameters[107] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"ActionType"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(76);
		  CacheScriptNode->m_Parameters[108] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Placeholder"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(77);
		  CacheScriptNode->m_Parameters[109] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"TrigCounter"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(78);
		  CacheScriptNode->m_Parameters[110] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"StopForPlayer"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(79);
		  CacheScriptNode->m_Parameters[111] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"passenger_seat"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(80);
		  CacheScriptNode->m_Parameters[112] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"ladder_pivot"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(81);
		  CacheScriptNode->m_Parameters[113] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"Damage_Mod"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(82);
		  CacheScriptNode->m_Parameters[114] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"RefNode"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(83);
		  CacheScriptNode->m_Parameters[115] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"SignIndex"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(84);
		  CacheScriptNode->m_Parameters[116] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"store_bone_control"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(85);
		  CacheScriptNode->m_Parameters[117] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		{ int ga[2] = {0, (int)"StoreCommandActivate"}; sceneNode->GetPropertyId(ga);
		  CacheScriptNode->_86B4B0(86);
		  CacheScriptNode->m_Parameters[118] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;
		// Resolve existing command IDs (@488040); registering new IDs here
		// disconnects sound/movie callbacks from their baked handlers.
		{ const int32_t cmdId = GetCommandByName("command_walk");
		  CacheScriptNode->_86B4B0(87);
		  CacheScriptNode->m_Parameters[119] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("command_run");
		  CacheScriptNode->_86B4B0(88);
		  CacheScriptNode->m_Parameters[120] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("command_sprint");
		  CacheScriptNode->_86B4B0(89);
		  CacheScriptNode->m_Parameters[121] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("path_ended");
		  CacheScriptNode->_86B4B0(90);
		  CacheScriptNode->m_Parameters[122] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("path_end");
		  CacheScriptNode->_86B4B0(91);
		  CacheScriptNode->m_Parameters[123] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("at_last_point");
		  CacheScriptNode->_86B4B0(92);
		  CacheScriptNode->m_Parameters[124] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("at_first_point");
		  CacheScriptNode->_86B4B0(93);
		  CacheScriptNode->m_Parameters[125] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("at_point");
		  CacheScriptNode->_86B4B0(94);
		  CacheScriptNode->m_Parameters[126] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("fin");
		  CacheScriptNode->_86B4B0(95);
		  CacheScriptNode->m_Parameters[127] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("half_fin");
		  CacheScriptNode->_86B4B0(96);
		  CacheScriptNode->m_Parameters[128] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("fin_look");
		  CacheScriptNode->_86B4B0(97);
		  CacheScriptNode->m_Parameters[129] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("bl_fin");
		  CacheScriptNode->_86B4B0(98);
		  CacheScriptNode->m_Parameters[130] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("al_fin");
		  CacheScriptNode->_86B4B0(99);
		  CacheScriptNode->m_Parameters[131] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("wire_end_into");
		  CacheScriptNode->_86B4B0(100);
		  CacheScriptNode->m_Parameters[132] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("wire_end_outof");
		  CacheScriptNode->_86B4B0(101);
		  CacheScriptNode->m_Parameters[133] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Cutscene_sound_played");
		  CacheScriptNode->_86B4B0(102);
		  CacheScriptNode->m_Parameters[134] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Mission_sound_played");
		  CacheScriptNode->_86B4B0(103);
		  CacheScriptNode->m_Parameters[135] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Finish_event");
		  CacheScriptNode->_86B4B0(104);
		  CacheScriptNode->m_Parameters[136] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("skidding_finished");
		  CacheScriptNode->_86B4B0(105);
		  CacheScriptNode->m_Parameters[137] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("VehicleSoundStopped");
		  CacheScriptNode->_86B4B0(106);
		  CacheScriptNode->m_Parameters[138] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("combo_all_done");
		  CacheScriptNode->_86B4B0(107);
		  CacheScriptNode->m_Parameters[139] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Track_finished");
		  CacheScriptNode->_86B4B0(108);
		  CacheScriptNode->m_Parameters[140] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Combo1Finished");
		  CacheScriptNode->_86B4B0(109);
		  CacheScriptNode->m_Parameters[141] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Combo2Finished");
		  CacheScriptNode->_86B4B0(110);
		  CacheScriptNode->m_Parameters[142] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Combo4Finished");
		  CacheScriptNode->_86B4B0(111);
		  CacheScriptNode->m_Parameters[143] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("finish_area");
		  CacheScriptNode->_86B4B0(112);
		  CacheScriptNode->m_Parameters[144] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Speak_Played");
		  CacheScriptNode->_86B4B0(113);
		  CacheScriptNode->m_Parameters[145] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("Player_Speak_played");
		  CacheScriptNode->_86B4B0(114);
		  CacheScriptNode->m_Parameters[146] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("cutscene_finished");
		  CacheScriptNode->_86B4B0(115);
		  CacheScriptNode->m_Parameters[147] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ const int32_t cmdId = GetCommandByName("video_allocate_finished");
		  CacheScriptNode->_86B4B0(116);
		  CacheScriptNode->m_Parameters[148] = (uint32_t)cmdId; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MasterControl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(117);
		  CacheScriptNode->m_Parameters[149] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MissionCtrl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(119);
		  CacheScriptNode->m_Parameters[151] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"PlayerCharacter"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CommonScriptNode->_86B4B0(11);
		  CommonScriptNode->m_Parameters[33] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GameCamera"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(120);
		  CacheScriptNode->m_Parameters[152] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"HUD"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(121);
		  CacheScriptNode->m_Parameters[153] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Combo_Ctrl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(122);
		  CacheScriptNode->m_Parameters[154] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TargetDatabase"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(123);
		  CacheScriptNode->m_Parameters[155] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"FactionTable"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(124);
		  CacheScriptNode->m_Parameters[156] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"InitCache"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(125);
		  CacheScriptNode->m_Parameters[157] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CentralTargetSystem"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(126);
		  CacheScriptNode->m_Parameters[158] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TargetVisibilityCtrl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(127);
		  CacheScriptNode->m_Parameters[159] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TimeCtrl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(128);
		  CacheScriptNode->m_Parameters[160] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Global_Door_Sound_Emitter"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(129);
		  CacheScriptNode->m_Parameters[161] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Secondary_Shared_Sound_Emitter"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(130);
		  CacheScriptNode->m_Parameters[162] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MasterCtrlAux"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"PedestrianPathCtrl"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(131);
		  CacheScriptNode->m_Parameters[163] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MasterCtrlAux"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TrafficAdminCtrl"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(132);
		  CacheScriptNode->m_Parameters[164] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MasterCtrlAux"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TaxiCtrl"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(133);
		  CacheScriptNode->m_Parameters[165] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MasterCtrlAux"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MaterialInteractionCtrl"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(134);
		  CacheScriptNode->m_Parameters[166] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GFX_controller"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(135);
		  CacheScriptNode->m_Parameters[167] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"WIND_controller"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(136);
		  CacheScriptNode->m_Parameters[168] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"LoopSoundEmitters"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(138);
		  CacheScriptNode->m_Parameters[170] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"LightFlashEmitters"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(139);
		  CacheScriptNode->m_Parameters[171] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"PlayerStatusCtrl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(140);
		  CacheScriptNode->m_Parameters[172] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ResourceCenter"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(141);
		  CacheScriptNode->m_Parameters[173] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MasterCtrlAux"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CollisionCtrl"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(143);
		  CacheScriptNode->m_Parameters[175] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"BulletDrop"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(144);
		  CacheScriptNode->m_Parameters[176] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TutorialCtrl"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(164);
		  CacheScriptNode->m_Parameters[196] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"EnemyResources"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(142);
		  CacheScriptNode->m_Parameters[174] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ComboMoveDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(166);
		  CacheScriptNode->m_Parameters[198] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"UniqueComboMovesDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(167);
		  CacheScriptNode->m_Parameters[199] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ComboEnemyStateDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(168);
		  CacheScriptNode->m_Parameters[200] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ComboMiscStrings"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(169);
		  CacheScriptNode->m_Parameters[201] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ComboAwardDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(170);
		  CacheScriptNode->m_Parameters[202] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CharacterDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(171);
		  CacheScriptNode->m_Parameters[203] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"WeaponDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(173);
		  CacheScriptNode->m_Parameters[205] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GlobalWeaponList"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(305);
		  CacheScriptNode->m_Parameters[337] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GlobalShellList"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(307);
		  CacheScriptNode->m_Parameters[339] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MountedWeaponDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(174);
		  CacheScriptNode->m_Parameters[206] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ControlDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(172);
		  CacheScriptNode->m_Parameters[204] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"AnimDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CommonScriptNode->_86B4B0(17);
		  CommonScriptNode->m_Parameters[39] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TrackDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(176);
		  CacheScriptNode->m_Parameters[208] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"SoundDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(177);
		  CacheScriptNode->m_Parameters[209] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GoodiesDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Default_goodie"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(178);
		  CacheScriptNode->m_Parameters[210] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextureDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(179);
		  CacheScriptNode->m_Parameters[211] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CameraDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(180);
		  CacheScriptNode->m_Parameters[212] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ParticleDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(181);
		  CacheScriptNode->m_Parameters[213] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"DecalDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(182);
		  CacheScriptNode->m_Parameters[214] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"AmbientSoundDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(183);
		  CacheScriptNode->m_Parameters[215] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"PhysicDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(185);
		  CacheScriptNode->m_Parameters[217] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ModelDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(186);
		  CacheScriptNode->m_Parameters[218] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MissionDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(187);
		  CacheScriptNode->m_Parameters[219] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ModifyDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(188);
		  CacheScriptNode->m_Parameters[220] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"AwardDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(189);
		  CacheScriptNode->m_Parameters[221] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"MemoryDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(195);
		  CacheScriptNode->m_Parameters[227] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"StringDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(196);
		  CacheScriptNode->m_Parameters[228] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ModelStat"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(190);
		  CacheScriptNode->m_Parameters[222] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CutsceneDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(191);
		  CacheScriptNode->m_Parameters[223] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"LoadScreens"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(192);
		  CacheScriptNode->m_Parameters[224] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"RamStuff"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(193);
		  CacheScriptNode->m_Parameters[225] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TimeCtrlDict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(194);
		  CacheScriptNode->m_Parameters[226] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"ZAP_Dict"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(197);
		  CacheScriptNode->m_Parameters[229] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"SettingsSaveNode"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(198);
		  CacheScriptNode->m_Parameters[230] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Resources"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"DeathPosePlaceholders"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(145);
		  CacheScriptNode->m_Parameters[177] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextSlots"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Menu_TextSlot"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(149);
		  CacheScriptNode->m_Parameters[181] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextSlots"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"HUD_TextSlot"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(151);
		  CacheScriptNode->m_Parameters[183] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextSlots"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Mission_TextSlot"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(153);
		  CacheScriptNode->m_Parameters[185] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextSlots"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Objective_TextSlot"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(156);
		  CacheScriptNode->m_Parameters[188] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextSlots"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Tutorial_Menu_TextSlot"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(155);
		  CacheScriptNode->m_Parameters[187] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"TextSlots"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Keyboard_TextSlot"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(150);
		  CacheScriptNode->m_Parameters[182] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GameplayEssentials"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Cutscenes"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(-1);
		  CacheScriptNode->m_Parameters[9] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CutsceneDefault"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Top_Shutter"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(158);
		  CacheScriptNode->m_Parameters[190] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"GameplayEssentials"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Cutscenes"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(-1);
		  CacheScriptNode->m_Parameters[9] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"CutsceneDefault"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  stageRoot = foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"Bottom_Shutter"}; stageRoot->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(159);
		  CacheScriptNode->m_Parameters[191] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;
		{ int fa[2] = {0, (int)"SubtitleHud"}; sceneNode->FindNode_Impl(fa);
		  Node* foundNode = (Node*)(uintptr_t)fa[0];
		  CacheScriptNode->_86B4B0(160);
		  CacheScriptNode->m_Parameters[192] = (uint32_t)(uintptr_t)foundNode; }
		if (thread->HasCallStackRef()) return;

		//  Phase 7 (interleaved misc @71BDDA-71C0D9, disasm-verified):
		//  Common param clear, MemoryCards lookup, default volume vars,
		//  platform id, control_type list fill (ported below), TextSlot
		//  lookups and the +0xA8=2 marker.
		CommonScriptNode->_86B4B0(0x0D);
		CommonScriptNode->m_Parameters[0x8C / sizeof(uint32_t)] = 0;
		if (thread->HasCallStackRef()) return;

		if (cacheParams[0x38C / sizeof(uint32_t)] != 0)
		{
			Node* memDict = (Node*)(uintptr_t)cacheParams[0x38C / sizeof(uint32_t)];
			int fa[2] = {0, (int)"MemoryCards"};
			memDict->FindNode_Impl(fa);
			cacheNode->_86B4B0(0x92);
			cacheParams[0x2C8 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)fa[0];
			if (thread->HasCallStackRef()) return;
		}

		{ float v = 0; tBuiltin->GetDefaultFxVolumeVar(&v); cacheNode->_86B4B0(0x15B); cacheParamsF[0x5EC / sizeof(uint32_t)] = v; }
		if (thread->HasCallStackRef()) return;
		{ float v = 0; tBuiltin->GetDefaultAmbienceVolumeVar(&v); cacheNode->_86B4B0(0x15C); cacheParamsF[0x5F0 / sizeof(uint32_t)] = v; }
		if (thread->HasCallStackRef()) return;
		{ float v = 0; tBuiltin->GetDefaultMusicVolumeVar(&v); cacheNode->_86B4B0(0x15D); cacheParamsF[0x5F4 / sizeof(uint32_t)] = v; }
		if (thread->HasCallStackRef()) return;
		{ float v = 0; tBuiltin->GetDefaultSpeaksVolumeVar(&v); cacheNode->_86B4B0(0x15E); cacheParamsF[0x5F8 / sizeof(uint32_t)] = v; }
		if (thread->HasCallStackRef()) return;

		{ int ga[1] = {0}; cacheNode->GetPlatform(ga); cacheNode->_86B4B0(0x09); cacheParams[0xA4 / sizeof(uint32_t)] = (uint32_t)ga[0]; }
		if (thread->HasCallStackRef()) return;

		//  control_type config read (485770 + 4014B0) is still not
		//  ported; the @70F3C0 key map and @711390 key list below are.
		MegaProc70F3C0(thread);
		if (thread->HasCallStackRef()) return;
		MegaProc711390(thread);
		if (thread->HasCallStackRef()) return;

		{
			int fa1[2] = {0, (int)"TextSlots"};
			sceneNode->FindNode_Impl(fa1);
			Node* textSlots = (Node*)(uintptr_t)fa1[0];
			int fa[2] = {0, (int)"Misc_PC_TextSlot"};
			if (textSlots) textSlots->FindNode_Impl(fa);
			cacheNode->_86B4B0(0x98);
			cacheParams[0x2E0 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)(textSlots ? fa[0] : 0);
		}
		if (thread->HasCallStackRef()) return;
		{
			int fa1[2] = {0, (int)"TextSlots"};
			sceneNode->FindNode_Impl(fa1);
			Node* textSlots = (Node*)(uintptr_t)fa1[0];
			int fa[2] = {0, (int)"Tutorial_PC_TextSlot"};
			if (textSlots) textSlots->FindNode_Impl(fa);
			cacheNode->_86B4B0(0x9A);
			cacheParams[0x2E8 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)(textSlots ? fa[0] : 0);
		}
		if (thread->HasCallStackRef()) return;
		{
			int fa1[2] = {0, (int)"TextSlots"};
			sceneNode->FindNode_Impl(fa1);
			Node* textSlots = (Node*)(uintptr_t)fa1[0];
			int fa[2] = {0, (int)"Credits_pc_TextSlot"};
			if (textSlots) textSlots->FindNode_Impl(fa);
			cacheNode->_86B4B0(0x9D);
			cacheParams[0x2F4 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)(textSlots ? fa[0] : 0);
		}
		if (thread->HasCallStackRef()) return;

		cacheNode->_86B4B0(0x0A);
		cacheParams[0xA8 / sizeof(uint32_t)] = 2;
		if (thread->HasCallStackRef()) return;

		//  Phase 8 tail: ControlDict PC lookup, list pair fill, marker.
		{
			Node* controlDict = (Node*)(uintptr_t)cacheParams[0x330 / sizeof(uint32_t)];
			int fa[2] = {0, (int)"PC"};
			if (controlDict) controlDict->FindNode_Impl(fa);
			cacheNode->_86B4B0(0xA1);
			cacheParams[0x304 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)(controlDict ? fa[0] : 0);
		}
		if (thread->HasCallStackRef()) return;

		cacheNode->_86B4B0(0xCC);
		ListResize70F360((void*)(uintptr_t)cacheParams[0x3B0 / sizeof(uint32_t)],
			             (int)CommonScriptNode->m_Parameters[0x2CC / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;

		cacheNode->_86B4B0(0xCC);
		ListFill70F150(thread, (void*)(uintptr_t)cacheParams[0x3B0 / sizeof(uint32_t)],
			           (Node*)(uintptr_t)cacheParams[0x304 / sizeof(uint32_t)]);

		cacheNode->_86B4B0(0x14A);
		cacheParams[0x5A8 / sizeof(uint32_t)] = 0;
		MegaProc717820(thread, 0);
	}

	//  List helpers for @720C80 (disasm-proven semantics):
	//  @70F360 resize-to-zero-filled (op3 clear + count x op9 push 0);
	//  @70F150 DFS fill: descendants of root passing the Specific_ID
	//  property gate (Cache param +0x12C) get op11 list[property0xA9F]=child.
	static DataType* ListEntityTypeForCache()
	{
		static DataType* t = DataType::LoadScript("list(entity)");
		return t;
	}

	static void ListResize70F360(void* listVal, const int count)
	{
		int* p[1] = {(int*)&listVal};
		ListEntityTypeForCache()->PerformOperation(3, p);
		for (int i = 0; i < count; ++i)
		{
			int* pp[2] = {(int*)(intptr_t)0, (int*)&listVal};
			ListEntityTypeForCache()->PerformOperation(9, pp);
		}
	}

	static void ListFill70F150Walk(ScriptThread* thread, void* listVal, Node* node, const int specificId)
	{
		Node* savedCurrent = ScriptThread::CurrentScriptNode;

		for (Node* child = node ? node->m_FirstChild : nullptr; child;)
		{
			int ga[2] = {0, specificId};
			child->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				int value = 0;
				child->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&value);
				int* pp[3] = {(int*)&value, (int*)&child, (int*)&listVal};
				ListEntityTypeForCache()->PerformOperation(11, pp);
			}

			ScriptThread::CurrentScriptNode = savedCurrent;
			ListFill70F150Walk(thread, listVal, child, specificId);
			if (thread->HasCallStackRef())
				return;

			child = child->m_NextSibling;
		}
	}

	static void ListFill70F150(ScriptThread* thread, void* listVal, Node* rootNode)
	{
		if (!rootNode)
			return;
		ListFill70F150Walk(thread, listVal, rootNode,
		                   (int)CacheScriptNode->m_Parameters[0x12C / sizeof(uint32_t)]);
	}

	//  @70F320 (objdump @70F320-@70F35B): append every child of node to the
	//  list(entity) handle with op9, walking m_FirstChild (@0x44) and
	//  m_NextSibling (@0x34); each appended element is the child pointer.
	static void ListAppendChildren70F320(void* listVal, Node* node)
	{
		if (!node)
			return;
		ListType* const entityListType = (ListType*)GlobalScriptsArray[65];
		if (!entityListType)
			return;

		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			int* pp[2] = {(int*)child, (int*)&listVal};
			entityListType->PerformOperation(9, pp);
		}
	}

	//  @713FA0 (objdump @713FA0-@7140C6): recursive property-gated assign
	//  over the descendants of node. A child carrying both Cache
	//  params+0x12C and +0xD4 properties contributes: poll its property 1
	//  (index into the outer list), read property 0xA9F (assign index),
	//  fetch the list(entity) sub-list at outer[index] (the outer handle is
	//  GlobalScriptsArray[203] list(list(entity))) and op11-assign the child
	//  there. Recurse into the child afterwards; stop when the thread gains
	//  a callstack ref.
	static void Fill713FA0(ScriptThread* thread, void* listVal, Node* node)
	{
		//  Port guard: node can come from a stale script parameter word
		//  (e.g. lastSedan->m_Parameters+0x40); never dereference a
		//  destroyed or non-node pointer.
		if (!node || !Node::IsLiveRegisteredNode(node))
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		ListType* const entityListType = (ListType*)GlobalScriptsArray[65];
		ListType* const listListType = (ListType*)GlobalScriptsArray[203];
		if (!entityListType || !listListType)
			return;

		for (Node* child = node->m_FirstChild; child;)
		{
			int gate[2] = {0, (int)CacheScriptNode->m_Parameters[0x12C / sizeof(uint32_t)]};
			child->HasPropertyId(gate);
			if (gate[0] != 0)
			{
				int gate2[2] = {0, (int)CacheScriptNode->m_Parameters[0xD4 / sizeof(uint32_t)]};
				child->HasPropertyId(gate2);
				if (gate2[0] != 0)
				{
					uint32_t index = 0;
					if (child->m_ScriptEntity && child->m_ScriptEntity->Script)
						child->m_ScriptEntity->Script->PollPropertyWord_869E80(child, 1, (int*)&index);

					int value = 0;
					child->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&value);
					void* subList = (void*)(uintptr_t)listListType->ReadElementWord(
						(uint32_t)(uintptr_t)listVal, (int)index);
					int idx = value;
					Node* val = child;
					int* pp[3] = {&idx, (int*)&val, (int*)&subList};
					entityListType->PerformOperation(11, pp);
				}
			}

			ScriptThread::CurrentScriptNode = savedCurrent;
			Fill713FA0(thread, listVal, child);
			if (thread->HasCallStackRef())
				return;

			child = child->m_NextSibling;
		}
	}

	//  @70F220 (objdump @70F220-@70F310): recursive property assign over the
	//  descendants of node. A child carrying Cache params+0x12C and the
	//  named property propName (Entity::HasProperty @86A0E0) contributes its
	//  property 0xA9F value as the index and is op11-assigned into listVal.
	//  Recurse into the child afterwards; stop on a callstack ref.
	static void Fill70F220(ScriptThread* thread, void* listVal, Node* node, const char* propName)
	{
		if (!node)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		DataType* const entityListType = ListEntityTypeForCache();
		if (!entityListType)
			return;

		for (Node* child = node->m_FirstChild; child;)
		{
			int gate[2] = {0, (int)CacheScriptNode->m_Parameters[0x12C / sizeof(uint32_t)]};
			child->HasPropertyId(gate);
			if (gate[0] != 0)
			{
				int gate2[2] = {0, (int)(uintptr_t)propName};
				child->HasProperty(gate2);
				if (gate2[0] != 0)
				{
					int value = 0;
					child->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&value);
					void* list = listVal;
					int idx = value;
					Node* val = child;
					int* pp[3] = {&idx, (int*)&val, (int*)&list};
					entityListType->PerformOperation(11, pp);
				}
			}

			ScriptThread::CurrentScriptNode = savedCurrent;
			Fill70F220(thread, listVal, child, propName);
			if (thread->HasCallStackRef())
				return;

			child = child->m_NextSibling;
		}
	}

	//  Chained list-fill procedures @71E280 (F4) -> @71CC80 (F3) ->
	//  @71C230 (F2), called only from @720C80's tail. In GOG this is one
	//  ~10 KB body @71E280-@720C5D (objdump) that builds
	//  GlobalScriptsArray[65] list(entity) values (ReturnNew @4C8A50),
	//  reads Cache params+0x3D8 / Common params+0x220 and calls
	//  @70F360/@70F150 plus @70F320/@713FA0.
	//
	//  MegaProc71E280 (@0x71E280..@0x720C5D) is fully ported phase by
	//  phase (phases A-G plus the character-model block, all objdump- and
	//  receiver-verified): Cache+0x3D8 scene lists, +0x3FC/+0x404,
	//  +0x40C list-of-lists, Music combos, +0x408 list-of-lists,
	//  Marco_squeels Pu models, +0x47C PowerTaunts, the eight
	//  append-children lists, +0x410 Shell explosions, the Ram combo lists
	//  +0x508/+0x50C, +0x56C/+0x570/+0x574 weapon sprites, +0x578 Ammo
	//  Sprites, +0x57C/+0x580 Goodies power-ups, +0x3E0 HUD numbers,
	//  +0x420 character models, +0x430/+0x424/+0x428/+0x42C weapon
	//  dictionaries.
	//  Character instantiation (@0x6488F4) writes the remaining model ids
	//  later. The tail procedures @71CC80 (F3, objdump @71CC80-@71E273)
	//  and @71C230 (F2, objdump @71C230-@71CC77) invoked from this tail
	//  are ported below as MegaProc71CC80/MegaProc71C230.
	static void MegaProc71E280(ScriptThread* thread, int)
	{
		Node* const cacheNode = CacheScriptNode;
		if (!thread || !cacheNode || !cacheNode->m_Parameters ||
		    !CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		uint32_t* const cacheParams = cacheNode->m_Parameters;
		uint32_t* const commonParams = CommonScriptNode->m_Parameters;
		//  Ram_Generic_Combo_Moves result shared by the @71F641 and
		//  @71F716 parts of the Ram combo phase.
		Node* ramGeneric = nullptr;

		auto findOn = [&](Node* base, const char* name) -> Node*
		{
			//  Port guard: a script parameter slot can hold an uninitialized
			//  small word (observed 0x10000) instead of a node pointer.
			if (!base || !Node::IsLiveRegisteredNode(base))
				return nullptr;
			int fa[2] = {0, (int)(uintptr_t)name};
			base->FindNode_Impl(fa);
			return (Node*)(uintptr_t)fa[0];
		};
		auto cacheList = [&](const uint32_t off) -> void*
		{
			return (void*)(uintptr_t)cacheParams[off / sizeof(uint32_t)];
		};
		auto op11Assign = [&](const uint32_t listOff, const int index, Node* value)
		{
			DataType* const entityListType = ListEntityTypeForCache();
			if (!entityListType)
				return;
			void* listVal = cacheList(listOff);
			int idx = index;
			int* pp[3] = {&idx, (int*)&value, (int*)&listVal};
			entityListType->PerformOperation(11, pp);
		};

		//  Phase A (@71E280..@71E94D), objdump-verified blocks: the scene
		//  dictionary fills. Every top-level find is rooted at Cache
		//  params+0x344; a paired find is rooted at the previous result.
		{
			//  @71E280: Cache+0x3D8 <- "Characters"/"Default".
			cacheNode->_86B4B0(0xD6);
			ListResize70F360(cacheList(0x3D8), (int)commonParams[0x220 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Characters");
			found = findOn(found, "Default");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;

			//  @71E3AD: "Movement" under Default, then "FreeFall" under it,
			//  assigned into Cache+0x3D8 index 3.
			found = findOn(found, "Movement");
			Node* const freeFall = findOn(found, "FreeFall");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			op11Assign(0x3D8, 3, freeFall);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E456: "Characters"/"Player".
			Node* found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Characters");
			found = findOn(found, "Player");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E4EA: "Characters"/"Enemy".
			Node* found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Characters");
			found = findOn(found, "Enemy");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E57E: "Doors".
			Node* const found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Doors");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E5FC: "Misc".
			Node* const found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Misc");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E67A: "Goodies".
			Node* const found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Goodies");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E6F8: "StreamedPowerMoves".
			Node* const found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "StreamedPowerMoves");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD6);
			ListFill70F150(thread, cacheList(0x3D8), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E772: Cache+0x3FC <- "Weapons"/"Impact".
			cacheNode->_86B4B0(0xDF);
			ListResize70F360(cacheList(0x3FC), (int)commonParams[0x228 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Weapons");
			found = findOn(found, "Impact");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xDF);
			ListFill70F150(thread, cacheList(0x3FC), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E85D: Cache+0x404 <- "Vehicles"/"default".
			cacheNode->_86B4B0(0xE1);
			ListResize70F360(cacheList(0x404), (int)commonParams[0x23C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Vehicles");
			found = findOn(found, "default");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xE1);
			ListFill70F150(thread, cacheList(0x404), found);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71E948: clear Cache+0x40C (list(list(entity))), then build
			//  one list(entity) per Common params+0x16C entry from the temp
			//  list (local_20, created by @4C8A50 at entry) and op9-append
			//  it; finally fill from "Weapons"/"Normal" through @713FA0.
			ListType* const listListType = (ListType*)GlobalScriptsArray[203];
			DataType* const entityListType = ListEntityTypeForCache();
			if (!listListType || !entityListType)
				return;
			void* const outerList = cacheList(0x40C);
			void* tempList = nullptr;
			if (entityListType)
				entityListType->ReturnNew(&tempList);

			cacheNode->_86B4B0(0xE3);
			{
				int* pp[1] = {(int*)&outerList};
				((DataType*)listListType)->PerformOperation(3, pp);
			}
			const int appends = (int)commonParams[0x16C / sizeof(uint32_t)];
			for (int n = 0; n < appends; ++n)
			{
				ListResize70F360(tempList, (int)commonParams[0x24C / sizeof(uint32_t)]);
				if (thread->HasCallStackRef()) return;
				cacheNode->_86B4B0(0xE3);
				{
					int* pp[2] = {(int*)tempList, (int*)&outerList};
					((DataType*)listListType)->PerformOperation(9, pp);
				}
			}
			Node* const weapons = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Weapons");
			Node* const normal = findOn(weapons, "Normal");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xE3);
			Fill713FA0(thread, outerList, normal);
			if (thread->HasCallStackRef()) return;

			//  Native releases the temp list at the function tail
			//  (@8718D0 on local_20); nothing later in this phase uses it.
			if (entityListType)
				entityListType->Delete((char*)&tempList);
		}
		{
			//  @71EABD: Cache+0x400 <- the Music combo entries, indexed
			//  0..4 (ComboMusic1..4, ComboFinish), all found under "Music".
			cacheNode->_86B4B0(0xE0);
			ListResize70F360(cacheList(0x400), (int)commonParams[0x238 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const music = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Music");
			if (thread->HasCallStackRef()) return;
			static const char* const musicNames[] = {
				"ComboMusic1", "ComboMusic2", "ComboMusic3", "ComboMusic4", "ComboFinish"
			};
			for (int k = 0; k < 5; ++k)
			{
				cacheNode->_86B4B0(0xE0);
				Node* const entry = findOn(music, musicNames[k]);
				op11Assign(0x400, k, entry);
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @71ED45: clear Cache+0x408 (list(list(entity))), build one
			//  list(entity) per Common params+0x244 entry from the temp list
			//  (Common params+0x248) and op9-append it, then @713FA0 on
			//  "Objects".
			ListType* const listListType = (ListType*)GlobalScriptsArray[203];
			DataType* const entityListType = ListEntityTypeForCache();
			if (!listListType || !entityListType)
				return;
			void* const outerList = cacheList(0x408);
			void* tempList = nullptr;
			entityListType->ReturnNew(&tempList);

			cacheNode->_86B4B0(0xE2);
			{
				int* pp[1] = {(int*)&outerList};
				((DataType*)listListType)->PerformOperation(3, pp);
			}
			const int appends = (int)commonParams[0x244 / sizeof(uint32_t)];
			for (int n = 0; n < appends; ++n)
			{
				ListResize70F360(tempList, (int)commonParams[0x248 / sizeof(uint32_t)]);
				if (thread->HasCallStackRef()) return;
				cacheNode->_86B4B0(0xE2);
				{
					int* pp[2] = {(int*)tempList, (int*)&outerList};
					((DataType*)listListType)->PerformOperation(9, pp);
				}
			}
			Node* const objects = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Objects");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xE2);
			Fill713FA0(thread, outerList, objects);
			if (thread->HasCallStackRef()) return;
			entityListType->Delete((char*)&tempList);
		}
		{
			//  @71EEAF: three Pu models found under "Marco_squeels" stored
			//  into Cache+0x830/0x834/0x838 (notifies 0x1EC/0x1ED/0x1EE).
			Node* const marco = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Marco_squeels");
			if (thread->HasCallStackRef()) return;
			struct { const char* name; int notify; uint32_t off; } const rows[] = {
				{"uk_mm020_900_pu_022_mar", 0x1EC, 0x830},
				{"uk_mm020_900_pu_023_mar", 0x1ED, 0x834},
				{"uk_mm020_900_pu_026_mar", 0x1EE, 0x838},
			};
			for (const auto& row : rows)
			{
				Node* const pu = findOn(marco, row.name);
				cacheNode->_86B4B0(row.notify);
				cacheParams[row.off / sizeof(uint32_t)] = (uint32_t)(uintptr_t)pu;
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @71EF9E: Cache+0x47C <- "PowerTaunts".
			cacheNode->_86B4B0(0xFF);
			ListResize70F360(cacheList(0x47C), (int)commonParams[0x22C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const powerTaunts = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "PowerTaunts");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xFF);
			ListFill70F150(thread, cacheList(0x47C), powerTaunts);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71F077: append the children of each named node to its
			//  Cache list (@70F320), one notify per list.
			struct { const char* name; int notify; uint32_t off; } const rows[] = {
				{"SubMissionTaunts", 0xFE, 0x478},
				{"EnemyFrenzying", 0x100, 0x480},
				{"Passenger_StealCar", 0x112, 0x4C8},
				{"Passenger_Damaged", 0x113, 0x4CC},
				{"Passenger_Panic", 0x114, 0x4D0},
				{"Enemy_Man_Dying", 0x110, 0x4C0},
				{"Enemy_Woman_Dying", 0x111, 0x4C4},
				{"Traffic_Horns", 0x115, 0x4D4},
			};
			for (const auto& row : rows)
			{
				Node* const found = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], row.name);
				if (thread->HasCallStackRef()) return;
				cacheNode->_86B4B0(row.notify);
				ListAppendChildren70F320(cacheList(row.off), found);
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @71F463: Cache+0x410 <- Weapons/Shell Bounce(0),
			//  Explode_Default(1), Explode_Molotov(2); notify 0xE4.
			cacheNode->_86B4B0(0xE4);
			ListResize70F360(cacheList(0x410), (int)commonParams[0x250 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const weapons = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Weapons");
			Node* const shell = findOn(weapons, "Shell");
			if (thread->HasCallStackRef()) return;
			static const char* const shellNames[] = {"Bounce", "Explode_Default", "Explode_Molotov"};
			for (int k = 0; k < 3; ++k)
			{
				cacheNode->_86B4B0(0xE4);
				Node* const entry = findOn(shell, shellNames[k]);
				op11Assign(0x410, k, entry);
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @71F641: Ram_Unique_Combo_Moves -> resize/fill Cache+0x508
			//  (Common+0x224, notify 0x122); Ram_Generic_Combo_Moves ->
			//  resize Cache+0x50C (Common+0x16C, notify 0x123).
			Node* const ramUnique = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Ram_Unique_Combo_Moves");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x122);
			ListResize70F360(cacheList(0x508), (int)commonParams[0x224 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x122);
			ListFill70F150(thread, cacheList(0x508), ramUnique);
			if (thread->HasCallStackRef()) return;

			//  The generic find result is consumed by phase E2 below, so
			//  keep the same local across both phases.
			ramGeneric = findOn((Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Ram_Generic_Combo_Moves");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x123);
			ListResize70F360(cacheList(0x50C), (int)commonParams[0x16C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @71F716: clear Cache+0x50C, push five null entities, then
			//  assign the Ram_Generic_Combo_Moves entries Cool(0), Super(2),
			//  Spicy(3), Hot(4); notify 0x123 before every step.
			DataType* const entityListType = ListEntityTypeForCache();
			if (!entityListType) return;
			void* listVal = cacheList(0x50C);
			cacheNode->_86B4B0(0x123);
			{
				int* pp[1] = {(int*)&listVal};
				entityListType->PerformOperation(3, pp);
			}
			for (int k = 0; k < 5; ++k)
			{
				cacheNode->_86B4B0(0x123);
				listVal = cacheList(0x50C);
				int* pp[2] = {nullptr, (int*)&listVal};
				entityListType->PerformOperation(9, pp);
			}
			static const struct { const char* name; int index; } ramRows[] = {
				{"Cool", 0}, {"Super", 2}, {"Spicy", 3}, {"Hot", 4},
			};
			for (const auto& row : ramRows)
			{
				cacheNode->_86B4B0(0x123);
				Node* const entry = findOn(ramGeneric, row.name);
				op11Assign(0x50C, row.index, entry);
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @71F96A: weapon/melee sprite lists. Cache+0x570 and +0x574
			//  are filled by index from "Weapon Sprites" entries, and
			//  Cache+0x56C gets the plain descendant fill.
			cacheNode->_86B4B0(0x13C);
			ListResize70F360(cacheList(0x570), (int)commonParams[0x16C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x13D);
			ListResize70F360(cacheList(0x574), (int)commonParams[0x170 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x13B);
			ListResize70F360(cacheList(0x56C), (int)commonParams[0x16C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const weaponSprites = findOn((Node*)(uintptr_t)cacheParams[0x34C / sizeof(uint32_t)], "Weapon Sprites");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x13B);
			ListFill70F150(thread, cacheList(0x56C), weaponSprites);
			if (thread->HasCallStackRef()) return;

			struct { const char* name; uint32_t listOff; int notify; int index; } const spriteRows[] = {
				{"Gun_Light_Double", 0x570, 0x13C, 0},
				{"Gun_Heavy_Double", 0x570, 0x13C, 1},
				{"Rifle_Light_Double", 0x570, 0x13C, 3},
				{"Shotgun_Combat_Double", 0x570, 0x13C, 4},
				{"Shotgun_SawedOff_Double", 0x570, 0x13C, 5},
				{"Sub_Automatic_Light_Double", 0x570, 0x13C, 6},
				{"Melee_Machete", 0x574, 0x13D, 0},
				{"Melee_Bat", 0x574, 0x13D, 1},
				{"Melee_Rake", 0x574, 0x13D, 2},
				{"Melee_Iron_Bar", 0x574, 0x13D, 3},
				{"Melee_Shovel", 0x574, 0x13D, 4},
			};
			for (const auto& row : spriteRows)
			{
				cacheNode->_86B4B0(row.notify);
				Node* const entry = findOn(weaponSprites, row.name);
				op11Assign(row.listOff, row.index, entry);
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @71FF47: Cache+0x578 <- "Ammo Sprites".
			cacheNode->_86B4B0(0x13E);
			ListResize70F360(cacheList(0x578), (int)commonParams[0x17C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const ammoSprites = findOn((Node*)(uintptr_t)cacheParams[0x34C / sizeof(uint32_t)], "Ammo Sprites");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x13E);
			ListFill70F150(thread, cacheList(0x578), ammoSprites);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @72001C: Cache+0x580 (Common+0x1A4) and Cache+0x57C
			//  (Common+0x1A0) resized, then 0x57C filled from "Goodies".
			cacheNode->_86B4B0(0x140);
			ListResize70F360(cacheList(0x580), (int)commonParams[0x1A4 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x13F);
			ListResize70F360(cacheList(0x57C), (int)commonParams[0x1A0 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const goodies = findOn((Node*)(uintptr_t)cacheParams[0x34C / sizeof(uint32_t)], "Goodies");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x13F);
			ListFill70F150(thread, cacheList(0x57C), goodies);
			if (thread->HasCallStackRef()) return;
		}
		{
			//  @720147: power-up sprite entries into Cache+0x580. Index 0 is
			//  the "PowerUp_NoAction" node under Goodies; indices 1..11 are
			//  Cache+0x57C elements 8,9,10,11,7,12..17 (asm-verified order).
			DataType* const entityListType = ListEntityTypeForCache();
			if (!entityListType) return;
			Node* const goodies = findOn((Node*)(uintptr_t)cacheParams[0x34C / sizeof(uint32_t)], "Goodies");
			if (thread->HasCallStackRef()) return;

			cacheNode->_86B4B0(0x140);
			Node* const noAction = findOn(goodies, "PowerUp_NoAction");
			op11Assign(0x580, 0, noAction);
			if (thread->HasCallStackRef()) return;

			static const struct { int index; int element; } powerRows[] = {
				{1, 8}, {2, 9}, {3, 10}, {4, 11}, {5, 7},
				{6, 12}, {7, 13}, {8, 14}, {9, 15}, {10, 16}, {11, 17},
			};
			for (const auto& row : powerRows)
			{
				cacheNode->_86B4B0(0x140);
				cacheNode->_86B4B0(0x13F);
				Node* const value = (Node*)(uintptr_t)((ListType*)entityListType)->ReadElementWord(
					cacheParams[0x57C / sizeof(uint32_t)], row.element);
				op11Assign(0x580, row.index, value);
				if (thread->HasCallStackRef()) return;
			}
		}
		{
			//  @720641: Cache+0x3E0 resized to 11 and filled with
			//  HUDTextures/Numbers (notify 0xD8).
			cacheNode->_86B4B0(0xD8);
			ListResize70F360(cacheList(0x3E0), 11);
			if (thread->HasCallStackRef()) return;
			Node* const hudTextures = findOn((Node*)(uintptr_t)cacheParams[0x34C / sizeof(uint32_t)], "HUDTextures");
			Node* const numbers = findOn(hudTextures, "Numbers");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD8);
			ListFill70F150(thread, cacheList(0x3E0), numbers);
			if (thread->HasCallStackRef()) return;
		}

		cacheNode->_86B4B0(0xE8);
		ListResize70F360((void*)(uintptr_t)cacheParams[0x420 / sizeof(uint32_t)],
		                 (int)commonParams[0x2D4 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef())
			return;

		Node* const characters = findOn(
			(Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "Characters");
		if (thread->HasCallStackRef())
			return;

		if (characters)
		{
			auto assignCharacterModel = [&](const int index, const char* const name) -> bool
			{
				cacheNode->_86B4B0(0xE8);
				int idx = index;
				Node* value = findOn(characters, name);
				void* listVal = (void*)(uintptr_t)cacheParams[0x420 / sizeof(uint32_t)];
				int* pp[3] = {&idx, (int*)&value, (int*)&listVal};
				DataType* const listType = ListEntityTypeForCache();
				if (listType)
					listType->PerformOperation(11, pp);
				return !thread->HasCallStackRef();
			};
			if (!assignCharacterModel(0x17, "civil"))
				return;
			if (!assignCharacterModel(0x14, "ram"))
				return;
			if (!assignCharacterModel(0x19, "default_character"))
				return;
		}

		//  @7208C8 tail: four more resize/fill pairs rooted at Cache
		//  params+0x368, then two WeaponFlashes assigns into Cache+0x42C.
		{
			cacheNode->_86B4B0(0xEC);
			ListResize70F360(cacheList(0x430), (int)commonParams[0x1A0 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const goodies = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "Goodies");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xEC);
			ListFill70F150(thread, cacheList(0x430), goodies);
			if (thread->HasCallStackRef()) return;

			cacheNode->_86B4B0(0xE9);
			ListResize70F360(cacheList(0x424), (int)commonParams[0x16C / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const shooterWeapons = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "ShooterWeapons");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xE9);
			ListFill70F150(thread, cacheList(0x424), shooterWeapons);
			if (thread->HasCallStackRef()) return;

			cacheNode->_86B4B0(0xEA);
			ListResize70F360(cacheList(0x428), (int)commonParams[0x170 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			Node* const meleeWeapons = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "MeleeWeapons");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xEA);
			ListFill70F150(thread, cacheList(0x428), meleeWeapons);
			if (thread->HasCallStackRef()) return;

			cacheNode->_86B4B0(0xEB);
			ListResize70F360(cacheList(0x42C), (int)commonParams[0x180 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;

			Node* weaponFlashes = nullptr;
			if (cacheParams[0x368 / sizeof(uint32_t)] != 0)
			{
				weaponFlashes = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "WeaponFlashes");
				if (thread->HasCallStackRef()) return;
			}
			if (weaponFlashes)
			{
				cacheNode->_86B4B0(0xEB);
				Node* const handGun = findOn(weaponFlashes, "HAND_GUN_FLASH");
				op11Assign(0x42C, 0, handGun);
				if (thread->HasCallStackRef()) return;
				cacheNode->_86B4B0(0xEB);
				Node* const autoLong = findOn(weaponFlashes, "AUTO_LONG_FLASH");
				op11Assign(0x42C, 1, autoLong);
				if (thread->HasCallStackRef()) return;
			}
		}

		//  Native tail call into the next chained procedure.
		MegaProc71CC80(thread, 0);
	}

	//  @629A10 (objdump @629A10-@629A58): {out, node} helper. When node's
	//  name (@48C3E0) tSTRING-equals "NodeCursor" it returns the next
	//  sibling, otherwise the node itself.
	static Node* SkipNodeCursor629A10(Node* node)
	{
		if (!node)
			return nullptr;
		const char* const name = node->GetName();
		const char* const cursorName = "NodeCursor";
		int result = 0;
		int* cmp[3] = {&result, (int*)&name, (int*)&cursorName};
		if (tSTRING)
			tSTRING->PerformOperation(1, cmp);
		return result != 0 ? node->m_NextSibling : node;
	}

	//  @71C230 (F2, objdump @71C230-@71CC77): vehicle placeholder lists.
	//  Builds Cache+0x414/0x418 from the Vehicles dictionary, fills the
	//  damage-modifier list Cache+0x46C, then walks Cache+0x394's children
	//  (skipping "NodeCursor" entries) into Cache+0x540 and calls @716050.
	static void MegaProc71C230(ScriptThread* thread, int)
	{
		Node* const cacheNode = CacheScriptNode;
		if (!thread || !cacheNode || !cacheNode->m_Parameters ||
		    !CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		uint32_t* const cacheParams = cacheNode->m_Parameters;
		uint32_t* const commonParams = CommonScriptNode->m_Parameters;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;

		auto findOn = [&](Node* base, const char* name) -> Node*
		{
			//  Port guard: a script parameter slot can hold an uninitialized
			//  small word (observed 0x10000) instead of a node pointer.
			if (!base || !Node::IsLiveRegisteredNode(base))
				return nullptr;
			int fa[2] = {0, (int)(uintptr_t)name};
			base->FindNode_Impl(fa);
			return (Node*)(uintptr_t)fa[0];
		};
		auto cacheList = [&](const uint32_t off) -> void*
		{
			return (void*)(uintptr_t)cacheParams[off / sizeof(uint32_t)];
		};
		auto pollWord = [&](Node* n, const int propId, uint32_t& out)
		{
			out = 0;
			if (n && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, propId, (int*)&out);
		};

		ListType* const entityListType = (ListType*)ListEntityTypeForCache();
		ListType* const listListType = (ListType*)GlobalScriptsArray[203];
		ListType* const numberListType = (ListType*)GlobalScriptsArray[18];
		if (!entityListType || !listListType || !numberListType)
			return;

		void* tempList = nullptr;
		entityListType->ReturnNew(&tempList);

		auto run = [&]() -> void
		{
			Node* const vehicles = findOn(
				(Node*)(uintptr_t)cacheParams[0x344 / sizeof(uint32_t)], "Vehicles");
			if (thread->HasCallStackRef())
				return;

			void* list414 = cacheList(0x414);
			cacheNode->_86B4B0(0xE5);
			{
				int* pp[1] = {(int*)&list414};
				listListType->PerformOperation(3, pp);
			}

			Node* lastSedan = nullptr;
			const int count = (int)commonParams[0x1B4 / sizeof(uint32_t)];
			for (int n = 0; n < count; ++n)
			{
				ListResize70F360(tempList, (int)commonParams[0x240 / sizeof(uint32_t)]);
				if (thread->HasCallStackRef())
					return;
				lastSedan = findOn(vehicles, "Sedan");
				if (thread->HasCallStackRef())
					return;
				ListFill70F150(thread, tempList, lastSedan);
				if (thread->HasCallStackRef())
					return;

				list414 = cacheList(0x414);
				cacheNode->_86B4B0(0xE5);
				{
					int* pp[2] = {(int*)tempList, (int*)&list414};
					listListType->PerformOperation(9, pp);
				}

				uint32_t polled = 0;
				void* list418 = cacheList(0x418);
				cacheNode->_86B4B0(0xE6);
				pollWord(lastSedan, 0, polled);
				{
					int* pp[2] = {(int*)polled, (int*)&list418};
					numberListType->PerformOperation(9, pp);
				}
			}

			cacheNode->_86B4B0(0xE5);
			void* const list414b = cacheList(0x414);
            // @71C44E reads the Node object's +0x40 parent link, not a
            // script parameter. Walk sibling vehicle definitions from it.
            Node* const subNode = lastSedan ? lastSedan->m_Parent : nullptr;
			Fill713FA0(thread, list414b, subNode);
			if (thread->HasCallStackRef())
				return;

			struct { const char* name; int index; } const vehicleRows[] = {
				{"Pickup_Truck", 1}, {"Dirtbike", 2}, {"old_car", 4},
				{"Sport_car", 5}, {"Tractor", 6}, {"Truck", 3},
			};
			for (const auto& row : vehicleRows)
			{
				Node* const vehicle = findOn(vehicles, row.name);
				if (thread->HasCallStackRef())
					return;
				uint32_t polled = 0;
				void* list418 = cacheList(0x418);
				cacheNode->_86B4B0(0xE6);
				pollWord(vehicle, 0, polled);
				int idx = row.index;
				int* pp[3] = {&idx, (int*)&polled, (int*)&list418};
				numberListType->PerformOperation(11, pp);
			}

			cacheNode->_86B4B0(0xFB);
			ListResize70F360(cacheList(0x46C), (int)commonParams[0x134 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef())
				return;

			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			const Node* const damageModDict = findOn(scene, "DamageModDict");
			Node* const defaultDamageMod = findOn((Node*)(uintptr_t)damageModDict, "DefaultDamageMod");
			if (thread->HasCallStackRef())
				return;

			struct { int index; Node* value; } const damageRows0[] = {
				{0xD, defaultDamageMod}, {9, vehicles},
			};
			for (const auto& row : damageRows0)
			{
				void* list46C = cacheList(0x46C);
				cacheNode->_86B4B0(0xFB);
				int idx = row.index;
				Node* val = row.value;
				int* pp[3] = {&idx, (int*)&val, (int*)&list46C};
				entityListType->PerformOperation(11, pp);
			}

            // @71C864 likewise reads the object's parent link.
            Node* const modRoot = defaultDamageMod ? defaultDamageMod->m_Parent : nullptr;
			struct { const char* name; int index; } const damageRows[] = {
				{"CharacterDamageMod", 0}, {"VehicleDamageMod", 1},
				{"VehicleDamageMod", 2}, {"MeleeWeaponDamageMod", 3},
				{"StructureDamageMod", 6}, {"BulletDamageMod", 8},
				{"ShellDamageMod", 0xE}, {"ParticleDamageMod", 0x14},
			};
			for (const auto& row : damageRows)
			{
				Node* const entry = findOn(modRoot, row.name);
				void* list46C = cacheList(0x46C);
				cacheNode->_86B4B0(0xFB);
				int idx = row.index;
				int* pp[3] = {&idx, (int*)&entry, (int*)&list46C};
				entityListType->PerformOperation(11, pp);
				if (thread->HasCallStackRef())
					return;
			}

			void* list540 = cacheList(0x540);
			cacheNode->_86B4B0(0x130);
			{
				int* pp[1] = {(int*)&list540};
				entityListType->PerformOperation(3, pp);
			}

			if (cacheParams[0x394 / sizeof(uint32_t)] != 0)
			{
				Node* cursor = ((Node*)(uintptr_t)cacheParams[0x394 / sizeof(uint32_t)])->m_FirstChild;
				for (Node* entry = SkipNodeCursor629A10(cursor); !thread->HasCallStackRef();)
				{
					if (!entry)
						break;
					list540 = cacheList(0x540);
					cacheNode->_86B4B0(0x130);
					{
						int* pp[2] = {(int*)entry, (int*)&list540};
						entityListType->PerformOperation(9, pp);
					}
					cursor = entry->m_NextSibling;
					entry = SkipNodeCursor629A10(cursor);
				}
				if (thread->HasCallStackRef())
					return;
			}

			ScriptThread::CurrentScriptNode = savedCurrent;
			MegaProc716050(thread, 0);
		};
		run();
		entityListType->Delete((char*)&tempList);
	}

	//  @71CC80 (F3, objdump @71CC80-@71E273): further Cache list fills
	//  (shells, wear, vehicles, placeholders, damage mods, character and
	//  object dictionaries), then the @71C230 tail.
	static void MegaProc71CC80(ScriptThread* thread, int)
	{
		Node* const cacheNode = CacheScriptNode;
		if (!thread || !cacheNode || !cacheNode->m_Parameters ||
		    !CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		uint32_t* const cacheParams = cacheNode->m_Parameters;
		uint32_t* const commonParams = CommonScriptNode->m_Parameters;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;

		auto findOn = [&](Node* base, const char* name) -> Node*
		{
			//  Port guard: a script parameter slot can hold an uninitialized
			//  small word (observed 0x10000) instead of a node pointer.
			if (!base || !Node::IsLiveRegisteredNode(base))
				return nullptr;
			int fa[2] = {0, (int)(uintptr_t)name};
			base->FindNode_Impl(fa);
			return (Node*)(uintptr_t)fa[0];
		};
		auto cacheList = [&](const uint32_t off) -> void*
		{
			return (void*)(uintptr_t)cacheParams[off / sizeof(uint32_t)];
		};
		auto pollWord = [&](Node* n, const int propId, uint32_t& out)
		{
			out = 0;
			if (n && n->m_ScriptEntity && n->m_ScriptEntity->Script)
				n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, propId, (int*)&out);
		};
		auto op11Entity = [&](const uint32_t listOff, const int index, Node* value)
		{
			DataType* const et = ListEntityTypeForCache();
			if (!et)
				return;
			void* listVal = cacheList(listOff);
			int idx = index;
			int* pp[3] = {&idx, (int*)&value, (int*)&listVal};
			et->PerformOperation(11, pp);
		};
		DataType* const entityListType = ListEntityTypeForCache();
		if (!entityListType)
			return;

		//  @71CC80: Cache+0x434 <- Shells entries 0..7.
		cacheNode->_86B4B0(0xED);
		ListResize70F360(cacheList(0x434), (int)commonParams[0x178 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		if (cacheParams[0x368 / sizeof(uint32_t)] != 0)
		{
			Node* const shells = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "Shells");
			if (thread->HasCallStackRef()) return;
			if (shells)
			{
				static const char* const shellNames[] = {
					"SHELL_ROCKET", "SHELL_LAUNCHED_GREN", "SHELL_THROWN_GREN",
					"SHELL_THROWN_DYNAMITE", "SHELL_THROWN_MOLOTOV_COCKTAIL",
					"SHELL_THROWN_PINATA_DUCK", "SHELL_THROWN_PINATA_HORSE",
					"SHELL_THROWN_PINATA_SPHERE",
				};
				for (int k = 0; k < 8; ++k)
				{
					cacheNode->_86B4B0(0xED);
					Node* const entry = findOn(shells, shellNames[k]);
					op11Entity(0x434, k, entry);
					if (thread->HasCallStackRef()) return;
				}
			}
		}

		//  @71D02D: Cache+0x44C <- AimBrackets.
		cacheNode->_86B4B0(0xF3);
		ListResize70F360(cacheList(0x44C), (int)commonParams[0x188 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		Node* const aimBrackets = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "AimBrackets");
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0xF3);
		ListFill70F150(thread, cacheList(0x44C), aimBrackets);
		if (thread->HasCallStackRef()) return;

		//  @71D0EF: Cache+0x440 <- Wear.
		cacheNode->_86B4B0(0xF0);
		ListResize70F360(cacheList(0x440), (int)commonParams[0x2D8 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		Node* const wear = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "Wear");
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0xF0);
		ListFill70F150(thread, cacheList(0x440), wear);
		if (thread->HasCallStackRef()) return;

		//  @71D1B1: resize Cache+0x438 and +0x43C.
		cacheNode->_86B4B0(0xEE);
		ListResize70F360(cacheList(0x438), (int)commonParams[0x1AC / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0xEF);
		ListResize70F360(cacheList(0x43C), (int)commonParams[0x1AC / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;

		//  @71D204: Cache+0x438[0x18] <- Vehicles/default_vehicle.
		if (cacheParams[0x368 / sizeof(uint32_t)] != 0)
		{
			Node* const vehicles = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "Vehicles");
			if (thread->HasCallStackRef()) return;
			if (vehicles)
			{
				cacheNode->_86B4B0(0xEE);
				Node* const entry = findOn(vehicles, "default_vehicle");
				op11Entity(0x438, 0x18, entry);
				if (thread->HasCallStackRef()) return;
			}
		}

		//  @71D2F0: Cache+0x510 <- children of VehiclePlaceholderResources.
		cacheNode->_86B4B0(0x124);
		{
			void* listVal = cacheList(0x510);
			int* pp[1] = {(int*)&listVal};
			entityListType->PerformOperation(3, pp);
		}
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			Node* const vpr = findOn(scene, "VehiclePlaceholderResources");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x124);
			ListAppendChildren70F320(cacheList(0x510), vpr);
			if (thread->HasCallStackRef()) return;
		}

		//  @71D370: Cache+0x58C = 0, Cache+0x514 <- children of
		//  PedestrianPlaceholderResources.
		cacheNode->_86B4B0(0x143);
		cacheParams[0x58C / sizeof(uint32_t)] = 0;
		cacheNode->_86B4B0(0x125);
		{
			void* listVal = cacheList(0x514);
			int* pp[1] = {(int*)&listVal};
			entityListType->PerformOperation(3, pp);
		}
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			Node* const ppr = findOn(scene, "PedestrianPlaceholderResources");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x125);
			ListAppendChildren70F320(cacheList(0x514), ppr);
			if (thread->HasCallStackRef()) return;
		}

		//  @71D44D: Cache+0x444 <- DestructableObjects.
		cacheNode->_86B4B0(0xF1);
		ListResize70F360(cacheList(0x444), (int)commonParams[0x148 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		Node* const destructables = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "DestructableObjects");
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0xF1);
		ListFill70F150(thread, cacheList(0x444), destructables);
		if (thread->HasCallStackRef()) return;

		//  @71D50F: Cache+0x448 <- Phone_Handle, stored in Cache+0x844.
		cacheNode->_86B4B0(0xF2);
		ListResize70F360(cacheList(0x448), (int)commonParams[0x13C / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			Node* const phone = findOn(scene, "Phone_Handle");
			cacheNode->_86B4B0(0x1F1);
			cacheParams[0x844 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)phone;
			if (thread->HasCallStackRef()) return;
		}

		//  @71D5B5: Cache+0x448[0] <- Animals/Chicken.
		if (cacheParams[0x368 / sizeof(uint32_t)] != 0)
		{
			Node* const animals = findOn((Node*)(uintptr_t)cacheParams[0x368 / sizeof(uint32_t)], "Animals");
			if (thread->HasCallStackRef()) return;
			if (animals)
			{
				cacheNode->_86B4B0(0xF2);
				Node* const chicken = findOn(animals, "Chicken");
				op11Entity(0x448, 0, chicken);
				if (thread->HasCallStackRef()) return;
			}
		}

		//  @71D645: Cache+0x458 indexed from the Cache+0x364 dictionary.
		cacheNode->_86B4B0(0xF6);
		ListResize70F360(cacheList(0x458), (int)commonParams[0x264 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			struct { const char* name; int index; } const rows[] = {
				{"Character", 1}, {"Barrel", 5}, {"Car", 2}, {"Bike", 3},
				{"Truck", 4}, {"Container", 6}, {"Pole", 7}, {"Bottle", 0},
				{"Infinite", 8},
			};
			Node* const root = (Node*)(uintptr_t)cacheParams[0x364 / sizeof(uint32_t)];
			for (const auto& row : rows)
			{
				cacheNode->_86B4B0(0xF6);
				Node* const entry = findOn(root, row.name);
				op11Entity(0x458, row.index, entry);
				if (thread->HasCallStackRef()) return;
			}
		}

		//  @71D9xx/@71DAxx: the last two rows also use Cache+0x364.
		//  (Bottle and Infinite are already covered by the table above.)

		//  @71DB29: walk Cache+0x36C children into Cache+0x450 using
		//  property 0xB43 as the index.
		cacheNode->_86B4B0(0xF4);
		ListResize70F360(cacheList(0x450), (int)commonParams[0x2C4 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* cursor = ((Node*)(uintptr_t)cacheParams[0x36C / sizeof(uint32_t)])
				? ((Node*)(uintptr_t)cacheParams[0x36C / sizeof(uint32_t)])->m_FirstChild : nullptr;
			for (Node* entry = SkipNodeCursor629A10(cursor); !thread->HasCallStackRef() && entry;)
			{
				void* listVal = cacheList(0x450);
				cacheNode->_86B4B0(0xF4);
				uint32_t value = 0;
				entry->GetScriptEntityPropertyValue(0xB43, (uint8_t*)&value);
				int* pp[3] = {(int*)&value, (int*)&entry, (int*)&listVal};
				entityListType->PerformOperation(11, pp);
				cursor = entry->m_NextSibling;
				entry = SkipNodeCursor629A10(cursor);
			}
			if (thread->HasCallStackRef()) return;
		}

		//  @71D...: walk Cache+0x378 children into Cache+0x470 polling
		//  property 0 as the index.
		cacheNode->_86B4B0(0xFC);
		ListResize70F360(cacheList(0x470), (int)commonParams[0x2D4 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* cursor = ((Node*)(uintptr_t)cacheParams[0x378 / sizeof(uint32_t)])
				? ((Node*)(uintptr_t)cacheParams[0x378 / sizeof(uint32_t)])->m_FirstChild : nullptr;
			for (Node* entry = SkipNodeCursor629A10(cursor); !thread->HasCallStackRef() && entry;)
			{
				void* listVal = cacheList(0x470);
				cacheNode->_86B4B0(0xFC);
				uint32_t value = 0;
				pollWord(entry, 0, value);
				int* pp[3] = {(int*)&value, (int*)&entry, (int*)&listVal};
				entityListType->PerformOperation(11, pp);
				cursor = entry->m_NextSibling;
				entry = SkipNodeCursor629A10(cursor);
			}
			if (thread->HasCallStackRef()) return;
		}

		//  @71D...: walk Cache+0x370 children into Cache+0x454 polling
		//  property 0.
		cacheNode->_86B4B0(0xF5);
		ListResize70F360(cacheList(0x454), (int)commonParams[0x158 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* cursor = ((Node*)(uintptr_t)cacheParams[0x370 / sizeof(uint32_t)])
				? ((Node*)(uintptr_t)cacheParams[0x370 / sizeof(uint32_t)])->m_FirstChild : nullptr;
			for (Node* entry = SkipNodeCursor629A10(cursor); !thread->HasCallStackRef() && entry;)
			{
				void* listVal = cacheList(0x454);
				cacheNode->_86B4B0(0xF5);
				uint32_t value = 0;
				pollWord(entry, 0, value);
				int* pp[3] = {(int*)&value, (int*)&entry, (int*)&listVal};
				entityListType->PerformOperation(11, pp);
				cursor = entry->m_NextSibling;
				entry = SkipNodeCursor629A10(cursor);
			}
			if (thread->HasCallStackRef()) return;
		}

		//  @71D...: walk Cache+0x374 (starting at firstChild->nextSibling)
		//  into Cache+0x45C polling property 0.
		cacheNode->_86B4B0(0xF7);
		ListResize70F360(cacheList(0x45C), (int)commonParams[0x2C8 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* entry = nullptr;
			Node* const root374 = (Node*)(uintptr_t)cacheParams[0x374 / sizeof(uint32_t)];
			if (root374 && root374->m_FirstChild)
				entry = SkipNodeCursor629A10(root374->m_FirstChild->m_NextSibling);
			if (thread->HasCallStackRef()) return;
			while (entry)
			{
				void* listVal = cacheList(0x45C);
				cacheNode->_86B4B0(0xF7);
				uint32_t value = 0;
				pollWord(entry, 0, value);
				int* pp[3] = {(int*)&value, (int*)&entry, (int*)&listVal};
				entityListType->PerformOperation(11, pp);
				entry = SkipNodeCursor629A10(entry->m_NextSibling);
				if (thread->HasCallStackRef()) return;
			}
		}

		//  @71D...: Cache+0x460 <- @70F220(scene/mainmap).
		cacheNode->_86B4B0(0xF8);
		ListResize70F360(cacheList(0x460), (int)commonParams[0x2E0 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		Node* mainmap = nullptr;
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			mainmap = findOn(scene, "mainmap");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xF8);
			Fill70F220(thread, cacheList(0x460), mainmap, "mainmap");
			if (thread->HasCallStackRef()) return;
		}

		//  @71D...: Cache+0x464 <- @70F220(mainmap/submap).
		cacheNode->_86B4B0(0xF9);
		ListResize70F360(cacheList(0x464), (int)commonParams[0x2E4 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		cacheNode->_86B4B0(0xF9);
		Fill70F220(thread, cacheList(0x464), mainmap, "submap");
		if (thread->HasCallStackRef()) return;

		//  @71D...: Cache+0x468 <- @70F220(PlayerData/player_block).
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			Node* const playerData = findOn(scene, "PlayerData");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xFA);
			ListResize70F360(cacheList(0x468), (int)commonParams[0x1AC / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
			if (playerData)
			{
				cacheNode->_86B4B0(0xFA);
				Fill70F220(thread, cacheList(0x468), playerData, "player_block");
				if (thread->HasCallStackRef()) return;
			}
		}

		//  @71D...: Cache+0x534 <- PedestrianGroups.
		cacheNode->_86B4B0(0x12D);
		ListResize70F360(cacheList(0x534), (int)commonParams[0x2F8 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			Node* const groups = findOn(scene, "PedestrianGroups");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x12D);
			ListFill70F150(thread, cacheList(0x534), groups);
			if (thread->HasCallStackRef()) return;
		}

		//  @71D...: Cache+0x538 <- PedestrianTypes.
		cacheNode->_86B4B0(0x12E);
		ListResize70F360(cacheList(0x538), (int)commonParams[0x2F4 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef()) return;
		{
			Node* const scene = (Node*)ScriptThread::CurrentScriptNode->GetScene();
			Node* const types = findOn(scene, "PedestrianTypes");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x12E);
			ListFill70F150(thread, cacheList(0x538), types);
			if (thread->HasCallStackRef()) return;
		}

		MegaProc71C230(thread, 0);
	}

	//  Cache the authored idle and locomotion slots used by NormalMoveCtrl
	//  during gait transitions. These lookups come from @716050-@716214
	//  (idles) and @7164FD-@7167FE (moves) in the native animation fill.
	static void MegaProc716050(ScriptThread* thread, int)
	{
		if (!CacheScriptNode || !CacheScriptNode->m_Parameters ||
			!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;

		auto find = [](Node* root, const char* name) {
			return root ? root->FindNode(name) : nullptr;
		};
		Node* const dictionary = (Node*)(uintptr_t)CommonScriptNode->m_Parameters[0x9C / 4];
		Node* const normal = find(find(dictionary, "PlayerAnims"), "normal");
		Node* const idles = find(normal, "idles");
		Node* const moves = find(normal, "moves");
		struct AnimationSlot { Node* folder; const char* name; };
		const AnimationSlot slots[] = {
			{ idles, "stand" }, { idles, "crouch" },
			{ idles, "stand_weapon" }, { idles, "crouch_weapon" },
			{ moves, "walk" }, { moves, "run" },
			{ moves, "run_lean_left" }, { moves, "run_lean_right" },
			{ moves, "run_land" }, { moves, "sprint" },
			{ moves, "run_backwards" }, { moves, "strafe_left" },
			{ moves, "strafe_right" },
		};
		for (size_t i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i)
		{
			Node* const animation = find(slots[i].folder, slots[i].name);
			CacheScriptNode->_86B4B0(0x197 + i);
			CacheScriptNode->m_Parameters[0x6DC / 4 + i] = (uint32_t)(uintptr_t)animation;
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Param-copy proc @0x720C80 (disasm-verified copy table): per entry,
	//  notify + @70F360 resize from a CommonScriptNode count param, then
	//  notify + @70F150 DFS fill from a dict root (or inline op11 assigns
	//  / direct stores), each block ending with the callstack-ref bail.
	static void MegaProc720C80(ScriptThread* thread, int)
	{
		Node* cacheNode = CacheScriptNode;
		uint32_t* cacheParams = cacheNode->m_Parameters;
		uint32_t* commonParams = CommonScriptNode->m_Parameters;
		Node* sceneNode = (Node*)ScriptThread::CurrentScriptNode->GetScene();

		auto resizeBlock = [&](const uint32_t srcOff, const int notify, const uint32_t countOff) -> bool
		{
			cacheNode->_86B4B0(notify);
			ListResize70F360((void*)(uintptr_t)cacheParams[srcOff / sizeof(uint32_t)],
			                 (int)commonParams[countOff / sizeof(uint32_t)]);
			if (thread->HasCallStackRef())
				return false;
			cacheNode->_86B4B0(notify);
			return true;
		};
		auto fillBlock = [&](const uint32_t srcOff, Node* rootNode) -> bool
		{
			ListFill70F150(thread, (void*)(uintptr_t)cacheParams[srcOff / sizeof(uint32_t)], rootNode);
			if (thread->HasCallStackRef())
				return false;
			return true;
		};
		auto findOn = [&](Node* base, const char* name) -> Node*
		{
			//  Port guard: a script parameter slot can hold an uninitialized
			//  small word (observed 0x10000) instead of a node pointer.
			if (!base || !Node::IsLiveRegisteredNode(base))
				return nullptr;
			int fa[2] = {0, (int)name};
			base->FindNode_Impl(fa);
			return (Node*)(uintptr_t)fa[0];
		};
		auto op11Assign = [&](void* listVal, const int index, Node* foundNode)
		{
			int idx = index;
			Node* val = foundNode;
			int* pp[3] = {(int*)&idx, (int*)&val, (int*)&listVal};
			ListEntityTypeForCache()->PerformOperation(11, pp);
		};

		//  Rows 1-5: resize + DFS fill pairs.
		if (!resizeBlock(0x39C, 0xC7, 0x1C0)) return;
		if (!fillBlock(0x39C, (Node*)(uintptr_t)cacheParams[0x318 / sizeof(uint32_t)])) return;
		if (!resizeBlock(0x3A0, 0xC8, 0x1C4)) return;
		if (!fillBlock(0x3A0, (Node*)(uintptr_t)cacheParams[0x320 / sizeof(uint32_t)])) return;
		if (!resizeBlock(0x3A4, 0xC9, 0x1BC)) return;
		if (!fillBlock(0x3A4, (Node*)(uintptr_t)cacheParams[0x324 / sizeof(uint32_t)])) return;
		if (!resizeBlock(0x3A8, 0xCA, 0x138)) return;
		if (!fillBlock(0x3A8, (Node*)(uintptr_t)cacheParams[0x32C / sizeof(uint32_t)])) return;
		if (!resizeBlock(0x3BC, 0xCF, 0x16C)) return;
		if (!fillBlock(0x3BC, (Node*)(uintptr_t)cacheParams[0x334 / sizeof(uint32_t)])) return;

		//  Rows 11-12: direct bullet-model stores on the WeaponDict node.
		{
			Node* weaponDict = (Node*)(uintptr_t)cacheParams[0x334 / sizeof(uint32_t)];
			cacheNode->_86B4B0(0x1EF);
			cacheParams[0x83C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)findOn(weaponDict, "Bullet_Model_realtime");
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0x1F0);
			cacheParams[0x840 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)findOn(weaponDict, "bullet_model_slowdown");
			if (thread->HasCallStackRef()) return;
		}

		//  Row 13-15: MountedWeaponDict inline assigns.
		if (!resizeBlock(0x3C0, 0xD0, 0x174)) return;
		{
			void* listVal = (void*)(uintptr_t)cacheParams[0x3C0 / sizeof(uint32_t)];
			Node* rootNode = (Node*)(uintptr_t)cacheParams[0x338 / sizeof(uint32_t)];
			cacheNode->_86B4B0(0xD0);
			op11Assign(listVal, 0, findOn(rootNode, "AntiAirChainGun"));
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD0);
			op11Assign(listVal, 1, findOn(rootNode, "LargeAntiAirChainGun"));
			if (thread->HasCallStackRef()) return;
		}

		//  Rows 16-21: TrackDict StandartTracks inline assigns.
		if (!resizeBlock(0x3D4, 0xD5, 0x1A8)) return;
		{
			void* listVal = (void*)(uintptr_t)cacheParams[0x3D4 / sizeof(uint32_t)];
			Node* trackDict = (Node*)(uintptr_t)cacheParams[0x340 / sizeof(uint32_t)];
			Node* rootNode = findOn(trackDict, "StandartTracks");
			cacheNode->_86B4B0(0xD5);
			op11Assign(listVal, 0, findOn(rootNode, "ElevatorTrack"));
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD5);
			op11Assign(listVal, 1, findOn(rootNode, "SliderTrack"));
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD5);
			op11Assign(listVal, 2, findOn(rootNode, "EscilatorTrack"));
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD5);
			op11Assign(listVal, 3, findOn(rootNode, "SwingTrack"));
			if (thread->HasCallStackRef()) return;
		}

		//  Rows 22-25: CameraDict inline assigns.
		if (!resizeBlock(0x3E4, 0xD9, 0x144)) return;
		{
			void* listVal = (void*)(uintptr_t)cacheParams[0x3E4 / sizeof(uint32_t)];
			Node* rootNode = (Node*)(uintptr_t)cacheParams[0x350 / sizeof(uint32_t)];
			cacheNode->_86B4B0(0xD9);
			op11Assign(listVal, 0, findOn(rootNode, "CharacterCombatCam"));
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD9);
			op11Assign(listVal, 1, findOn(rootNode, "CharacterNormalCam"));
			if (thread->HasCallStackRef()) return;
			cacheNode->_86B4B0(0xD9);
			op11Assign(listVal, 2, findOn(rootNode, "VehicleDefaultCam"));
			if (thread->HasCallStackRef()) return;
		}

		//  Rows 26-33: remaining resize + DFS fill pairs.
		if (!resizeBlock(0x3E8, 0xDA, 0x148)) return;
		if (!fillBlock(0x3E8, findOn(sceneNode, "StructureDict"))) return;
		if (!resizeBlock(0x3EC, 0xDB, 0x1AC)) return;
		if (!fillBlock(0x3EC, findOn(sceneNode, "Vehicledict"))) return;
		if (!resizeBlock(0x3F0, 0xDC, 0x218)) return;
		if (!fillBlock(0x3F0, (Node*)(uintptr_t)cacheParams[0x354 / sizeof(uint32_t)])) return;
		if (!resizeBlock(0x3F4, 0xDD, 0x214)) return;
		if (!fillBlock(0x3F4, (Node*)(uintptr_t)cacheParams[0x358 / sizeof(uint32_t)])) return;

		//  Tail: chained list fills F4 -> F3 -> F2 (ported below).
		// Facial expression IDs index the player slots used by face controllers
		// during the first scene walk (GOG @715E80).
		Node* playerAnims = findOn((Node*)(uintptr_t)commonParams[0x9C / 4], "PlayerAnims");
		Node* facials = findOn(playerAnims, "Facials");
		if (!resizeBlock(0x53C, 0x12F, 0x294)) return;
		if (!fillBlock(0x53C, facials)) return;

		MegaProc71E280(thread, 0);
	}

	//  @70F3C0 key-name -> key-code fill (called from @719070 phase 7,
	//  objdump-verified): for each native .rdata row (129 of them, in
	//  order) journal 0xCD on the Cache node, then run dict(integer)
	//  GlobalScriptsArray[218] (@0xA3BB0C) PerformOperation(5) to insert
	//  {name, code} into the Cache params+0x3B4 dictionary. Op5 is the
	//  DictType "insert(string, x)" operation (DictType.cpp).
	static void MegaProc70F3C0(ScriptThread*)
	{
		Node* const cacheNode = CacheScriptNode;
		DataType* const type218 = (DataType*)GlobalScriptsArray[218];
		if (!cacheNode || !type218) //  port guard
			return;
		uint32_t mapWord = cacheNode->m_Parameters[0x3B4 / sizeof(uint32_t)];
		static const struct { const char* name; int code; } entries[] =
		{
			{"0", 12},
			{"1", 13},
			{"2", 14},
			{"3", 15},
			{"4", 16},
			{"5", 17},
			{"6", 18},
			{"7", 19},
			{"8", 20},
			{"9", 21},
			{"A", 22},
			{"B", 25},
			{"C", 27},
			{"D", 31},
			{"E", 34},
			{"F", 37},
			{"G", 53},
			{"H", 54},
			{"I", 56},
			{"J", 58},
			{"K", 59},
			{"L", 62},
			{"M", 68},
			{"N", 69},
			{"O", 90},
			{"P", 91},
			{"Q", 95},
			{"R", 96},
			{"S", 103},
			{"T", 107},
			{"U", 109},
			{"V", 112},
			{"W", 113},
			{"X", 114},
			{"Y", 115},
			{"Z", 117},
			{"F1", 38},
			{"F2", 45},
			{"F3", 46},
			{"F4", 47},
			{"F5", 48},
			{"F6", 49},
			{"F7", 50},
			{"F8", 51},
			{"F9", 52},
			{"F10", 39},
			{"F11", 40},
			{"F12", 41},
			{"F13", 42},
			{"F14", 43},
			{"F15", 44},
			{"ESCAPE", 36},
			{"INSERT", 57},
			{"DELETE", 32},
			{"HOME", 55},
			{"END", 35},
			{"PAGEUP", 93},
			{"PAGEDOWN", 92},
			{"'", 1},
			{"BACKSPACE", 26},
			{"\\", 8},
			{"CAPSLOCK", 28},
			{",", 3},
			{"=", 11},
			{"\xB4", 10},
			{"[", 7},
			{"-", 2},
			{".", 4},
			{"]", 9},
			{"RETURN", 99},
			{";", 6},
			{"/", 5},
			{"SPACE", 105},
			{"TAB", 108},
			{"DOWN", 33},
			{"LEFT", 65},
			{"RIGHT", 100},
			{"UP", 111},
			{"NUMLOCK", 71},
			{"NUMPAD0", 79},
			{"NUMPAD1", 80},
			{"NUMPAD2", 81},
			{"NUMPAD3", 82},
			{"NUMPAD4", 83},
			{"NUMPAD5", 84},
			{"NUMPAD6", 85},
			{"NUMPAD7", 86},
			{"NUMPAD8", 87},
			{"NUMPAD9", 88},
			{"NUMPAD,", 74},
			{"NUMPADENTER", 89},
			{"NUMPAD=", 78},
			{"NUMPAD*", 73},
			{"NUMPAD+", 77},
			{"NUMPAD.", 75},
			{"NUMPAD/", 76},
			{"NUMPAD-", 72},
			{"LCONTROL", 64},
			{"LALT", 63},
			{"LSHIFT", 66},
			{"RCONTROL", 98},
			{"RALT", 97},
			{"RSHIFT", 101},
			{"SCROLLOCK", 104},
			{"SYSRQ", 106},
			{"PAUSE", 94},
			{"LWIN", 67},
			{"RWIN", 102},
			{"AT", 23},
			{"AX", 24},
			{"COLON", 29},
			{"CONVERT", 30},
			{"KANA", 60},
			{"KANJI", 61},
			{"NOCONVERT", 70},
			{"UNLABELED", 110},
			{"YEN", 116},
			{"MOUSE_BUTTON_0", 118},
			{"MOUSE_BUTTON_1", 119},
			{"MOUSE_BUTTON_2", 122},
			{"MOUSE_BUTTON_3", 124},
			{"MOUSE_BUTTON_4", 125},
			{"MOUSE_BUTTON_5", 126},
			{"MOUSE_BUTTON_6", 127},
			{"MOUSE_BUTTON_7", 128},
			{"MOUSE_BUTTON_WHEEL_UP", 123},
			{"MOUSE_BUTTON_WHEEL_DOWN", 120},
			{"OEM102", 129},
			{"NOKEY", 121},
		};
		for (const auto& entry : entries)
		{
			cacheNode->_86B4B0(0xCD);
			const char* name = entry.name;
			int code = entry.code;
			int* pp[3] = {(int*)&name, (int*)&code, (int*)&mapWord};
			type218->PerformOperation(5, pp);
		}
	}

	//  @711390 key-index list fill (called from @719070 phase 7,
	//  objdump-verified): the Cache params+0x3B8 list (list(string),
	//  GlobalScriptsArray[50] @0xA3B86C) is first extended with
	//  CommonScriptNode params+0x2D0 empty strings (journal 0xCE and
	//  list op9 push_back each), then a 128-row index -> key-name table
	//  is written with list op11 (assign index). The rows are the native
	//  table in order; this is the reverse of MegaProc70F3C0's map.
	static void MegaProc711390(ScriptThread*)
	{
		Node* const cacheNode = CacheScriptNode;
		DataType* const type50 = (DataType*)GlobalScriptsArray[50];
		if (!cacheNode || !type50) //  port guard
			return;
		uint32_t listWord = cacheNode->m_Parameters[0x3B8 / sizeof(uint32_t)];
		const int count = (int)CommonScriptNode->m_Parameters[0x2D0 / sizeof(uint32_t)];
		for (int i = 0; i < count; ++i)
		{
			cacheNode->_86B4B0(0xCE);
			const char* empty = "";
			//  List op9 reads p[0] as the element's first value word (a
			//  string element is the char* itself, cloned by StringType)
			//  and p[1] as the address of the handle word. Passing the
			//  address of the local pointer made Clone strlen() the
			//  4-byte stack slot (ASan stack-buffer-overflow).
			int* pp[2] = {(int*)empty, (int*)&listWord};
			type50->PerformOperation(9, pp);
		}
		static const struct { int index; const char* name; } entries[] =
		{
			{0, "0"},
			{1, "1"},
			{2, "2"},
			{3, "3"},
			{4, "4"},
			{5, "5"},
			{6, "6"},
			{7, "7"},
			{8, "8"},
			{9, "9"},
			{10, "A"},
			{11, "B"},
			{12, "C"},
			{13, "D"},
			{14, "E"},
			{15, "F"},
			{16, "G"},
			{17, "H"},
			{18, "I"},
			{19, "J"},
			{20, "K"},
			{21, "L"},
			{22, "M"},
			{23, "N"},
			{24, "O"},
			{25, "P"},
			{26, "Q"},
			{27, "R"},
			{28, "S"},
			{29, "T"},
			{30, "U"},
			{31, "V"},
			{32, "W"},
			{33, "X"},
			{34, "Y"},
			{35, "Z"},
			{36, "F1"},
			{37, "F2"},
			{38, "F3"},
			{39, "F4"},
			{40, "F5"},
			{41, "F6"},
			{42, "F7"},
			{43, "F8"},
			{44, "F9"},
			{45, "F10"},
			{46, "F11"},
			{47, "F12"},
			{48, "F13"},
			{49, "F14"},
			{50, "F15"},
			{52, "INSERT"},
			{53, "DELETE"},
			{54, "HOME"},
			{55, "END"},
			{56, "PAGEUP"},
			{57, "PAGEDOWN"},
			{58, "'"},
			{59, "BACKSPACE"},
			{60, "\\"},
			{61, "CAPSLOCK"},
			{62, ","},
			{63, "="},
			{64, "\xB4"},
			{65, "["},
			{66, "-"},
			{67, "."},
			{68, "]"},
			{69, "RETURN"},
			{70, ";"},
			{71, "/"},
			{72, "SPACE"},
			{73, "TAB"},
			{74, "DOWN"},
			{75, "LEFT"},
			{76, "RIGHT"},
			{77, "UP"},
			{78, "NUMLOCK"},
			{79, "NUMPAD0"},
			{80, "NUMPAD1"},
			{81, "NUMPAD2"},
			{82, "NUMPAD3"},
			{83, "NUMPAD4"},
			{84, "NUMPAD5"},
			{85, "NUMPAD6"},
			{86, "NUMPAD7"},
			{87, "NUMPAD8"},
			{88, "NUMPAD9"},
			{89, "NUMPAD,"},
			{90, "NUMPADENTER"},
			{91, "NUMPAD="},
			{92, "NUMPAD*"},
			{93, "NUMPAD+"},
			{94, "NUMPAD."},
			{95, "NUMPAD/"},
			{96, "NUMPAD-"},
			{97, "LCONTROL"},
			{98, "LALT"},
			{99, "LSHIFT"},
			{100, "RCONTROL"},
			{101, "RALT"},
			{102, "RSHIFT"},
			{103, "SCROLLOCK"},
			{104, "SYSRQ"},
			{105, "PAUSE"},
			{106, "LWIN"},
			{107, "RWIN"},
			{108, "AT"},
			{109, "AX"},
			{110, "COLON"},
			{111, "CONVERT"},
			{112, "KANA"},
			{113, "KANJI"},
			{114, "NOCONVERT"},
			{115, "UNLABELED"},
			{116, "YEN"},
			{117, "MOUSE_BUTTON_0"},
			{118, "MOUSE_BUTTON_1"},
			{122, "MOUSE_BUTTON_2"},
			{123, "MOUSE_BUTTON_3"},
			{124, "MOUSE_BUTTON_4"},
			{125, "MOUSE_BUTTON_5"},
			{126, "MOUSE_BUTTON_6"},
			{127, "MOUSE_BUTTON_7"},
			{119, "MOUSE_BUTTON_WHEEL_UP"},
			{121, "MOUSE_BUTTON_WHEEL_DOWN"},
			{128, "OEM102"},
			{120, "NOKEY"},
		};
		for (const auto& entry : entries)
		{
			cacheNode->_86B4B0(0xCE);
			int index = entry.index;
			const char* name = entry.name;
			int* pp[3] = {&index, (int*)&name, (int*)&listWord};
			type50->PerformOperation(11, pp);
		}
	}

	//  @715F70 (objdump @715F70-@716044): linear search of the Cache
	//  params+0x3B8 list(string) for a key string. Journals 0xCE before
	//  the count read and again before each comparison, compares through
	//  StringType op1 (equal) exactly like native, and returns the element
	//  index or 0x78 (NOKEY) when the list is empty or has no match.
	static int FindKey715F70(const char* key)
	{
		Node* const cacheNode = CacheScriptNode;
		ListType* const type50 = (ListType*)GlobalScriptsArray[50];
		if (!cacheNode || !cacheNode->m_Parameters || !type50 || !tSTRING)
			return 0x78;

		uint32_t listWord = cacheNode->m_Parameters[0x3B8 / sizeof(uint32_t)];
		cacheNode->_86B4B0(0xCE);

		int count = 0;
		int* sizeArgs[2] = {&count, (int*)&listWord};
		type50->PerformOperation(5, sizeArgs);
		if (count - 1 < 0)
			return 0x78;

		int i = 0;
		do
		{
			//  Native re-reads the Cache list word and journals 0xCE before
			//  each comparison, then journals again after the miss.
			listWord = cacheNode->m_Parameters[0x3B8 / sizeof(uint32_t)];
			cacheNode->_86B4B0(0xCE);
			int result = 0;
			const char* element = (const char*)(uintptr_t)type50->ReadElementWord(listWord, i);
			int* cmp[3] = {&result, (int*)key, (int*)&element};
			tSTRING->PerformOperation(1, cmp);
			if (result != 0)
				return i;
			++i;
			cacheNode->_86B4B0(0xCE);
			int* condArgs[2] = {&count, (int*)&listWord};
			type50->PerformOperation(5, condArgs);
		} while (i <= count - 1);
		return 0x78;
	}

	//  @717820 (called at @719070 tail with (thread, 0)). In GOG this is
	//  not a SecuROM thunk; the body spans @717820-@719066 (objdump). It
	//  walks the Cache params+0x3B0 control list (list(entity),
	//  GlobalScriptsArray[65]), takes each of the 51 controls' key strings
	//  via Control::GetKeyStr (@9249C0), linearly searches the Cache
	//  params+0x3B8 list(string) through @715F70 and stores the result
	//  (element index or 0x78 = NOKEY) into Cache params+0x608 + 4*i,
	//  journalling 0xCC before each lookup and 0x162+i after it.
	static void MegaProc717820(ScriptThread* thread, int)
	{
		Node* const cacheNode = CacheScriptNode;
		if (!cacheNode || !cacheNode->m_Parameters)
			return;

		uint32_t* const cacheParams = cacheNode->m_Parameters;
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;

		for (int i = 0; i <= 0x32; ++i)
		{
			cacheNode->_86B4B0(0xCC);
			//  Native re-reads the Cache control-list word every block.
			const uint32_t controlList = cacheParams[0x3B0 / sizeof(uint32_t)];
			Control* control = entityListType
				? (Control*)(uintptr_t)((ListType*)entityListType)->ReadElementWord(controlList, i)
				: nullptr;
			const char* key = control ? control->GetKeyStr() : nullptr;
			ScriptThread::CurrentScriptNode = savedCurrent;
			const int index = FindKey715F70(key);

			cacheNode->_86B4B0(0x162 + i);
			cacheParams[(0x608 + i * 4) / sizeof(uint32_t)] = (uint32_t)index;

			if (thread->HasCallStackRef())
				return;
		}
	}

	//  @44F946 thunk body at @62E115 (objdump-verified): unless the
	//  CommonScriptNode parameter at +0x88 is set, clear the target
	//  node's Disable flag bits via SetFlags(flags & 0xFFE). Called with
	//  CurrentScriptNode = CommonScriptNode on the UberBlackScreen node
	//  from @721820 case 6 and @713440 case 0xE-tail.
	static void VmCall44F946(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;

		Node* target = (Node*)(uintptr_t)*targetSlot;
		if (!target)
			return;

		target->SetFlags(target->m_Flags.m_Flags & 0xFFE);
	}

	//  _869E60 is a method-dispatch wrapper (objdump @869E60 ->
	//  Scriptbaked::_48A7E0), not a parameter write: negative ids map
	//  to m_MethodsList indices via -2-id (ScriptDatabase.cpp:2840).
	//  Route the four recovered negative-id sites through it directly.
	static void DispatchNeg869E60(Node* target, const int idx, void* args)
	{
		if (!target)
			return;

		//  Port-side validity check: a call site can pass a params slot
		//  reinterpreted as Node* while it is still zero or stale (e.g.
		//  MasterControl params[0x40] before State_72C580/Helper_72B530
		//  fills the controller slots), leaving garbage that passes a
		//  plain null check and crashes on m_ScriptEntity. Only dispatch
		//  to targets that are live registered entities.
		bool registered = false;
		for (int b = 0; b < 6 && !registered; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == target)
				{
					registered = true;
					break;
				}

		if (!registered)
			return;

		if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
			target->m_ScriptEntity->Script->_48A7E0(target, idx, args);
	}

	//  Paired state handler for method 173 (@0x721B90, objdump):
	//  re-registers (thread=@70EEB0, state=@721820) on the current node
	//  with the init_cache script, then decreases the state count.
	static void State_721B90(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_70EEB0, 0, &Handler_721820,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("init_cache"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x1E7 (@0x70EF20, objdump):
	//  tail-jumps to DecreaseStateMessageCount (@48CD50) only.
	//  Verified faithful: native @0x70ef20 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_70EF20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Local proc @0x721820 (REA pseudocode): cache/scene init state
	//  machine. Case 0 resolves the scene (sleeping if absent), then
	//  MasterControl/UberBlackScreen nodes are stored into the Cache
	//  script node parameters (+0x75/+0xA5 notifies), case 4 runs the
	//  @719070 parameter fill, case 6 sets UberBlackScreen opacity
	//  properties, case 7 runs the @720C80 param copies, case 8 pushes
	//  the @713440 local handler; cases 9/10 re-register
	//  (@721820 thread / @713BF0 state) and park asleep via 0xB.
	static void Handler_721820(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;

		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault = [&]()
		{
			thread->PopFromCallstack();
		};
		auto findNodeByName = [&](const char* nodeName) -> Node*
		{
			int findArgs[2] = {0, (int)nodeName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			Entity* scene = node->GetScene();
			if (!scene)
			{
				thread->GetCurrentStackElement()->m_Current = 1;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
			break;

		case 1:
		case 2:
		{
			const int r = popWait(2);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
		}
			goto MasterControlStore;

		case 3:
			goto Case3;
		case 4:
			goto Case4;
		case 5:
			goto Case5;
		case 6:
			goto Case6;
		case 7:
			goto Case7;
		case 8:
			goto Case8;
		case 9:
		case 10:
		{
			const int r = popWait(10);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
			thread->StoreMethodInformation(&Handler_721820, 0, &Handler_713BF0, node,
			                               Scriptbaked::GetGlobalScriptByName("init_cache"));
		}
			goto CaseB;

		case 0xB:
			goto CaseB;

		case 0xC:
		case 0xD:
		{
			const int r = popWait(0xD);
			if (r == 1) return;
		}
			popDefault();
			return;

		default:
			popDefault();
			return;
		}

	MasterControlStore:
		{
			Node* masterControl = findNodeByName("MasterControl");
			node->_86B4B0(0x75);
			CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)masterControl;
		}

	Case3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { popDefault(); return; }
			if (r3 == 1) return;

			Node* uberBlackScreen = findNodeByName("UberBlackScreen");
			node->_86B4B0(0xA5);
			CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)uberBlackScreen;
		}

	Case4:
		{
			const int r4 = popWait(4);
			if (r4 == -1) { popDefault(); return; }
			if (r4 == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			MegaProc719070(thread, &sceneSlot);
		}

	Case5:
		{
			const int r5 = popWait(5);
			if (r5 == -1) { popDefault(); return; }
			if (r5 == 1) return;

			DispatchNeg869E60((Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)], -30, nullptr);
		}

	Case6:
		{
			const int r6 = popWait(6);
			if (r6 == -1) { popDefault(); return; }
			if (r6 == 1) return;

			Node* uberBlackScreen = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)];
			if (uberBlackScreen)
			{
				float one = 1.0f;
				uberBlackScreen->CallPropertySetter(0x28, &one);
				int five = 5;
				uberBlackScreen->CallPropertySetter(0x1A7, &five);

				Node* savedCurrent = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int32_t target = (int32_t)(uintptr_t)uberBlackScreen;
				VmCall44F946(thread, &target);
				ScriptThread::CurrentScriptNode = savedCurrent;
			}
		}

	Case7:
		{
			const int r7 = popWait(7);
			if (r7 == -1) { popDefault(); return; }
			if (r7 == 1) return;

			ScriptThread::CurrentScriptNode = node;
			MegaProc720C80(thread, 0);
		}

	Case8:
		{
			const int r8 = popWait(8);
			if (r8 == -1) { popDefault(); return; }
			if (r8 == 1) return;

			thread->GetCurrentStackElement()->m_Current = 9;
			thread->PushToCallStack(&Handler_713440, 0, node,
			                        (void*)Scriptbaked::GetGlobalScriptByName("init_cache"));
			return;
		}

	CaseB:
		if (!thread->HasCallStackRef())
		{
			thread->GetCurrentStackElement()->m_Current = 0xC;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		{
			const int rB = popWait(0xB);
			if (rB == -1) { popDefault(); return; }
			if (rB == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 0xC;
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Local proc @0x713440 (REA pseudocode): cache update state machine.
	//  Case 0 marks the scene init-mode byte (+0x110) and triggers
	//  (0x4C,0x51); cases 1/2/3/5 run the descendant walks
	//  0x13A/0x13B/0x161/0x1DA (0x161 creates the IntroMain thread);
	//  cases 7-0xC resolve Probe_Update_Ctrl/StartMap and trigger
	//  sequences, clear the init-mode byte and run the UberBlackScreen
	//  VM call; case 0xE disables the load screen and parks at 0xF;
	//  cases 0xF-0x17 run property/param setup triggers.
	static void Handler_713440(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault3 = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto slotPtr = [&](const int i) -> int*
		{
			return thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
		};
		auto findNodeByName = [&](const char* nodeName) -> Node*
		{
			int findArgs[2] = {0, (int)nodeName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			// @713477 reserves the probe, StartMap and block-index locals
			// released by popDefault3. Without them slotPtr can return null.
			thread->AdjustStackSize(3);
			Entity* scene = node->GetScene();
			*(uint8_t*)((char*)scene + 0x110) = 1;
			static_cast<Node*>(scene)->TriggerScript(0x4C, 0x51, nullptr);
		}
			//  fallthrough to case 1

		case 1:
		{
			const int r = popWait(1);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x13A);
		}
			//  fallthrough to case 2

		case 2:
		{
			const int r = popWait(2);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x13B);
		}
			//  fallthrough to case 3

		case 3:
		{
			const int r = popWait(3);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x161);
		}
			//  fallthrough to case 4

		case 4:
		{
			const int r = popWait(4);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			static_cast<Node*>(node->GetScene())->TriggerScript(0x4D, 0x52, nullptr);
		}
			//  fallthrough to case 5

		case 5:
		{
			const int r = popWait(5);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x1DA);
		}
			//  fallthrough to case 6

		case 6:
		{
			const int r = popWait(6);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			DispatchNeg869E60(((Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)])
			                   ? (Node*)(uintptr_t)((Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)])->m_Parameters[0x40 / sizeof(uint32_t)] : nullptr, -15, nullptr);
		}
			//  fallthrough to case 7

		case 7:
		{
			const int r = popWait(7);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			if (int* slot0 = slotPtr(0))
				*slot0 = (int)(uintptr_t)findNodeByName("Probe_Update_Ctrl");
		}
			//  fallthrough to case 8

		case 8:
		{
			const int r = popWait(8);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			int* slot0 = slotPtr(0);
			if (slot0 && *slot0)
			{
				((Node*)(uintptr_t)*slot0)->TriggerGlobalScript(0x3F8, nullptr);
			}
		}
			// fallthrough
		case 9:
		{
			const int r9 = popWait(9);
			if (r9 == -1) { popDefault3(); return; }
			if (r9 == 1) return;

			if (int* slot1 = slotPtr(1))
				*slot1 = (int)(uintptr_t)findNodeByName("StartMap");
		}
			//  fallthrough to case 0xA

		case 0xA:
		{
			const int r = popWait(10);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			int* slot1 = slotPtr(1);
			Node* startMap = slot1 ? (Node*)(uintptr_t)*slot1 : nullptr;
			if (!startMap || !EntityType::IsParentOf(tFolder, startMap))
				goto InitModeDone;

			// @713774..@7137AD selects the folder on the scene. Folder
			// block IDs are one-based, while setloadedblock uses a slot.
			const int blockId = static_cast<Folder_*>(startMap)->GetBlockId();
			int* slot2 = slotPtr(2);
			if (!slot2 || blockId < 1 || blockId > 8)
				goto InitModeDone;
			*slot2 = blockId - 1;
			int args[] = {*slot2, *slot1};
			static_cast<Node*>(node->GetScene())->TriggerScript(0x4A, 0x4F, (const uint8_t*)args);
		}
			// fallthrough
		case 0xB:
		{
			const int rB = popWait(0xB);
			if (rB == -1) { popDefault3(); return; }
			if (rB == 1) return;

			int32_t selfSlot = (int32_t)(uintptr_t)node;
			static_cast<Node*>(node->GetScene())->TriggerScript(0x4B, 0x50, (const uint8_t*)&selfSlot);
		}
			// fallthrough
		case 0xC:
		{
			const int rC = popWait(0xC);
			if (rC == -1) { popDefault3(); return; }
			if (rC == 1) return;
		}
	InitModeDone:
			//  fallthrough to case 0xE

		case 0xE:
		{
			const int r = popWait(0xE);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			*(uint8_t*)((char*)scene + 0x110) = 0;

			Node* uberBlackScreen = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)];
			{
				Node* savedCurrent = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int32_t target = (int32_t)(uintptr_t)uberBlackScreen;
				VmCall44F946(thread, &target);
				ScriptThread::CurrentScriptNode = savedCurrent;
			}

			int dummy = 0;
			tBuiltin->DisableCurrentLoadScreen(&dummy);
			thread->GetCurrentStackElement()->m_Current = 0xF;
			frameWait();
			return;
		}

		case 0xF:
		case 0x10:
		{
			const int r = popWait(0x10);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			//  Native @713892 (objdump): chain node =
			//  CacheParams[0x254] -> params[0x4C]; _869E80 polls
			//  property 10 (notified node) then property 0x1B
			//  (trigger value) on that chain node, notifies
			//  property 10, and TriggerScript(0x47,0x121,value)
			//  runs on the notified node. The previous port read
			//  parameters[0x1B] off this node's own 8-dword block
			//  (ASan heap-use-after-free past the allocation).
			{
				auto plausible = [](Node* n) { return n && (uintptr_t)n >= 0x1000000 && ((uintptr_t)n & 3) == 0; };
				auto paramNode = [&](Node* n, unsigned byteOffset) -> Node* {
					return (plausible(n) && n->m_Parameters) ? (Node*)(uintptr_t)n->m_Parameters[byteOffset / sizeof(uint32_t)] : nullptr;
				};
				auto pollWord = [&](Node* n, uint32_t index) -> uint32_t {
					uint32_t out = 0;
					if (plausible(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
						n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, index, (int*)&out);
					return out;
				};
				Node* const chainNode = paramNode(paramNode(CacheScriptNode, 0x254), 0x4C);
				const uint32_t notified = pollWord(chainNode, 10);
				if (plausible(chainNode))
					chainNode->_86B4B0(10);
				const uint32_t triggerValue = pollWord(chainNode, 0x1B);
				Node* const notifyNode = (Node*)(uintptr_t)notified;
				//  Registered-node gate: the polled word can be a
				//  stale non-Node pointer (ASan: buffer freed by a
				//  ListType resize during the start broadcast).
				if (Node::IsLiveRegisteredNode(notifyNode))
					notifyNode->TriggerScript(0x47, 0x121, (const uint8_t*)&triggerValue);
			}
		}
			//  fallthrough to case 0x11

		case 0x11:
		{
			const int r = popWait(0x11);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			//  Native @71392A: args = {CacheParams[0x2E0],
			//  PollWord(CacheParams[0x390] node, 6)}; trigger
			//  target = word at byte 0x18 of the params of
			//  CacheParams[0x254]->params[0x2C]. (Previous port
			//  read this node's own parameters[6] and triggered
			//  on this node.)
			struct TriggerArgs { int cacheValue; int paramValue; };
			{
				auto plausible = [](Node* n) { return n && (uintptr_t)n >= 0x1000000 && ((uintptr_t)n & 3) == 0; };
				auto paramNode = [&](Node* n, unsigned byteOffset) -> Node* {
					return (plausible(n) && n->m_Parameters) ? (Node*)(uintptr_t)n->m_Parameters[byteOffset / sizeof(uint32_t)] : nullptr;
				};
				auto pollWord = [&](Node* n, uint32_t index) -> uint32_t {
					uint32_t out = 0;
					if (plausible(n) && n->m_ScriptEntity && n->m_ScriptEntity->Script)
						n->m_ScriptEntity->Script->PollPropertyWord_869E80(n, index, (int*)&out);
					return out;
				};
				Node* const idx6Node = paramNode(CacheScriptNode, 0x390);
				TriggerArgs triggerArgs = {(int)CacheScriptNode->m_Parameters[0x2E0 / sizeof(uint32_t)],
				                           (int)pollWord(idx6Node, 6)};
				Node* const triggerNode = paramNode(paramNode(paramNode(CacheScriptNode, 0x254), 0x2C), 0x18);
				if (Node::IsLiveRegisteredNode(triggerNode))
					triggerNode->TriggerScript(0x52, 0xAA, (const uint8_t*)&triggerArgs);
			}
		}
			//  fallthrough to case 0x12

		case 0x12:
		{
			const int r = popWait(0x12);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			node->TriggerScript(0x54, 0xAC, nullptr);
		}
			//  fallthrough to case 0x13

		case 0x13:
		{
			const int r = popWait(0x13);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			//  IsCutsceneMaker config read (@713A1F, objdump): the config
			//  manager [0xA3B578] looked up through @0x485310
			//  (tBuiltin->GetConfigTruth) with the .rdata string
			//  @0x9C475C = "IsCutsceneMaker"; only a true (1) result takes
			//  the Case16 shortcut.
			int isCutsceneMaker[2] = {0, (int)"IsCutsceneMaker"};
			tBuiltin->GetConfigTruth(isCutsceneMaker);
			if (isCutsceneMaker[0] != 1)
				goto LabA65;
		}
			goto Case16;

		case 0x14:
		case 0x15:
		{
			const int r = popWait(0x15);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;
		}
			goto LabA65;

		case 0x16:
			goto Case16;

		case 0x17:
		{
			const int r = popWait(0x17);
			if (r == 1) return;
		}
			popDefault3();
			return;

		default:
			popDefault3();
			return;
		}

	LabA65:
		if ((int)parameters[0x1C / sizeof(uint32_t)] == 1)
		{
			thread->GetCurrentStackElement()->m_Current = 0x14;
			frameWait();
			return;
		}
		{
			Node* node264 = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)];
			if (node264) node264->_86B4B0(0x12);
			//  REA stores an uninitialized-register value here; the
			//  preceding local was set to 1, preserved as the derived
			//  observable value.
			if (node264)
				node264->m_Parameters[0x50 / sizeof(uint32_t)] = 1;
			DispatchNeg869E60((Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)], -13, nullptr);
		}

	Case16:
		{
			const int r16 = popWait(0x16);
			if (r16 == -1) { popDefault3(); return; }
			if (r16 == 1) return;

			{
				Node* masterControl = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
				Node* dispatchTarget = masterControl ? (Node*)(uintptr_t)masterControl->m_Parameters[0x60 / sizeof(uint32_t)] : nullptr;
				struct DispatchArgs { int32_t uberBlackScreen; float first; float second; int32_t uberBlackScreenAgain; };
				const int32_t uberPtr = (int32_t)CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)];
				DispatchArgs dispatchArgs = {uberPtr, 0.5f, 0.3f, uberPtr};
				DispatchNeg869E60(dispatchTarget, -7, &dispatchArgs);
			}
		}
		//  fallthrough to case 0x17 handling
		{
			const int r17 = popWait(0x17);
			if (r17 == 1) return;
		}
		popDefault3();
		return;
	}

	//  Thread handler @0x713BF0 (methods 0x3BF/0x49C, REA pseudocode):
	//  per-frame accumulator updates on the node parameters (sinusoidal
	//  pair with rand increments, overflow resets, and a time counter
	//  wrapping at 360000), then frame-wait.
	static void Handler_713BF0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		float* parametersF = (float*)parameters;
		//  Slot contents are fetched after the switch below: case 0
		//  calls AdjustStackSize(2), which allocates the local slots;
		//  fetching before it yields null on the first frame. The port
		//  stack is per-slot (one int per slot), not the native flat
		//  array, so slots are accessed individually (slot0/slot1).

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			node->_86B4B0(0);
			parameters[1] = 0;
			node->_86B4B0(1);
			parameters[2] = 0;
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (r == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		const unsigned int localOff = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		int* slot0 = thread->GetStackSlotContents(localOff);
		int* slot1 = thread->GetStackSlotContents(localOff + 1);

		node->_86B4B0(3);
		parametersF[4] += Scene::TimePassed * 100.0f;
		//  thunk_012F9880 is the CRT sin(double) thunk (float10 return).
		{
			const float sine = (float)sin((double)parametersF[4]);
			if (slot1)
				*slot1 = *(const int*)&sine;
		}
		node->_86B4B0(3);
		parameters[1] += rand();
		node->_86B4B0(3);
		if (slot1)
			parametersF[4] -= *(const float*)slot1;
		if ((int)parameters[1] > 0x7FFFF1C0)
		{
			node->_86B4B0(0);
			parameters[1] = 0;
		}

		node->_86B4B0(4);
		parametersF[5] += Scene::RealTimePassed * 100.0f;
		{
			const float sine = (float)sin((double)parametersF[5]);
			if (slot0)
				*slot0 = *(const int*)&sine;
		}
		node->_86B4B0(4);
		parameters[2] += rand();
		node->_86B4B0(4);
		if (slot0)
			parametersF[5] -= *(const float*)slot0;
		if ((int)parameters[2] > 0x7FFFF1C0)
		{
			node->_86B4B0(1);
			parameters[2] = 0;
		}

		node->_86B4B0(2);
		parametersF[3] += Scene::TimePassed;
		if (parametersF[3] > 360000.0f)
		{
			node->_86B4B0(2);
			parametersF[3] = 0.0f;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Shared body of state handlers @0x713EE0/@0x713E20 (REA
	//  pseudocode): one RealTimePassed accumulator step on param +0x14
	//  with the sin/rand pair, then decrease the state count.
	//  @713EE0 takes its delta from the float state argument;
	//  @713E20 uses Scene::RealTimePassed directly.
	static void TimerStateCommon(ScriptThread* thread, const float delta)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		float* parametersF = (float*)node->m_Parameters;
		uint32_t* parameters = node->m_Parameters;
		int* slotBase = thread->GetStackSlotContents(ScriptThread::CurrentParameterOffset);

		node->_86B4B0(4);
		parametersF[5] += delta * 100.0f;
		const float sine = (float)sin((double)parametersF[5]);
		if (slotBase)
			slotBase[0] = *(const int*)&sine;
		node->_86B4B0(4);
		parameters[2] += rand();
		node->_86B4B0(4);
		if (slotBase)
			parametersF[5] -= *(const float*)&slotBase[0];
		if ((int)parameters[2] > 0x7FFFF1C0)
		{
			node->_86B4B0(1);
			parameters[2] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_713EE0(ScriptThread* thread, void* arg)
	{
		const float delta = arg ? *(const float*)arg : Scene::RealTimePassed;
		TimerStateCommon(thread, delta);
	}

	static void State_713E20(ScriptThread* thread, void*)
	{
		TimerStateCommon(thread, Scene::RealTimePassed);
	}

	//  Paired state handler for method 0x509 (@0x7217A0, objdump):
	//  runs the @719070 fill and @720C80 param copies, then the 0x13A
	//  descendant walk, each guarded by a callstack-ref check, then
	//  decreases the state count.
	static void State_7217A0(ScriptThread* thread, void*)
	{
		Node* savedNode = ScriptThread::CurrentScriptNode;

		Entity* scene = savedNode->GetScene();
		int32_t sceneSlot = (int32_t)(uintptr_t)scene;
		ScriptThread::CurrentScriptNode = savedNode;
		MegaProc719070(thread, &sceneSlot);
		if (!thread->HasCallStackRef())
		{
			MegaProc720C80(thread, 0);
			if (!thread->HasCallStackRef())
			{
				Entity* scene2 = savedNode->GetScene();
				int32_t sceneSlot2 = (int32_t)(uintptr_t)scene2;
				ScriptThread::CurrentScriptNode = savedNode;
				CacheWalk(thread, &sceneSlot2, 0x13A);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("init_cache", "Node", false, true);

		inst->AddMember(0x5a3, nullptr, 0);
		inst->AddMember(0xc54, nullptr, 0);
		inst->AddMember(0xb68, nullptr, 0);
		inst->AddMember(0x11b4, nullptr, 0);
		inst->AddMember(0x11b5, nullptr, 0);
		inst->AddMember(0xde0, (char*)"false", 0);
		inst->AddMember(0xc53, nullptr, 0);

		//  field_60 (@70EEB0) and methods/locals per native registration
		//  @721BF2-@721D69 (objdump observed).
		inst->SetField60(&Handler_70EEB0);
		inst->AddMethod(173, &Handler_70EEB0, &State_721B90);
		inst->AddMethod(0x1E7, &Handler_70EEB0, &State_70EF20);
		inst->AddMethod(0x3BF, &Handler_713BF0, &State_713EE0);
		inst->AddMethod(0x49C, &Handler_713BF0, &State_713E20);
		inst->AddMethod(0x509, &Handler_70EEB0, &State_7217A0);

		inst->AddLocal(&Handler_70EEB0, nullptr);
		inst->AddLocal(&Handler_721820, nullptr);
		inst->AddLocal(&Handler_713440, tEntity);
		inst->AddLocal(&Handler_713440, tEntity);
		inst->AddLocal(&Handler_713440, tINTEGER);
		inst->AddLocal(&Handler_713BF0, tNUMBER);
		inst->AddLocal(&Handler_713BF0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

init_cache::Create();
