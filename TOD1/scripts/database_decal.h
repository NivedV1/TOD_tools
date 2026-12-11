class database_decal : public Scriptbaked
{
public:
	//  Purpose: thread handler @0x6425E0 (field_60 and the thread half of
	//  method 0x42B; runs on the script thread each time the VM wakes it).
	//  State 0 grows the stack frame by 0x12 words (@48E6A0) and seeds the
	//  quaternion local (slots 9..12) with the identity orientation stored
	//  at [0x9B70D4..0x9B70E0] = (0,0,0,1), then parks (state=1, Sleeping,
	//  sleep deadline -1) so the paired state @0x6426E0 does the work.
	//  States 1/2 gate PopFromStackAndSetCurrent(2) (@48E8F0); a -1 result
	//  or any other state pops: stack size -= 0x12 (addw $-0x12 at
	//  [thread+0x34]) and PopFromCallstack (@48E470).
	static void Handler_6425E0(ScriptThread* thread)
	{
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(0x12);
			slotF(9) = 0.0f;
			slotF(10) = 0.0f;
			slotF(11) = 0.0f;
			slotF(12) = 1.0f;
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->MarkSleepingNoFrameWait();
		return;

	POP_EXIT:
		for (int i = 0; i < 0x12; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: build the orientation quaternion for a direction vector
	//  in place in a 7-word message buffer (native helper @0x629AD0,
	//  called by State_6426E0 for modes 5/11 when the thread has no saved
	//  callstack). Reads the direction at buf[4..6], builds an orthonormal
	//  basis (n1 = normalize(Right x dir), falling back to Up x dir while
	//  |cross|^2 < 0.9f [0x9B38F0]; n2 = n1 x dir), forms the rotation
	//  matrix with rows (n2, n1, dir) and converts it to a quaternion
	//  with the trace-based matrix-to-quaternion conversion (@0x46BB10),
	//  writing buf[0..3] = (x,y,z,w). The first argument is the script
	//  thread (unused by the math; the native body reads only buf).
	//  Port deviation: the matrix-to-quat step uses the standard
	//  largest-diagonal branch selection in place of @0x46BB10's exact
	//  instruction schedule; the resulting rotation is the same.
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		const float vx = buf[4], vy = buf[5], vz = buf[6];

		//  n1 = Right(1,0,0) x dir = (0, -dir.z, dir.y).
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			//  Fallback: n1 = Up(0,1,0) x dir = (dir.z, 0, -dir.x).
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

		//  n2 = n1 x dir (right-handed basis completion).
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;

		//  Matrix rows (n2, n1, dir), converted with @0x46BB10's layout.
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

	//  Purpose: paired state for method 0x42B (@0x6426E0, frame 0xE8;
	//  runs once per 0x42B message with args = {A vec3, B vec3, scalar}:
	//  A = args[0..2], B = args[3..5] (the esi view at args+0xC),
	//  scalar = args[6] ([ebp+0x18])). Dispatches on the signed mode word
	//  parameters[+4] and places a decal by one of:
	//   - TriggerScript(0x45, 0xCE, buf) on this node (@0x86A2B0), buf =
	//     {pos vec3 (slot3..5), B vec3, yaw, scaleX, scaleZ, 1.0}, which
	//     is DecalManager::SetDecal_A's argument layout;
	//   - TriggerGlobalScript(0x42B, buf7) (@0x86A340) on the element at
	//     index K of the list node at CacheScriptNode params+0x3F4, buf7 =
	//     {A, B, scalar}, each send journaled by CacheScriptNode
	//     _86B4B0(0xDD) (@0x86B4B0) first; or
	//   - modes 7/8/9: AddScriptProperty(3, &value) (@0x869EA0) on such an
	//     element followed by the same TriggerGlobalScript send.
	//  Every path that sends ends with DecreaseStateMessageCount
	//  (@0x48CD50); unknown modes only decrease the count. Local slots
	//  (18 words, handler-grown): 0..2 numbers (slot1/slot2 are seeded
	//  from params[+8]), 3..5 vector (seeded A + B*0.025f [0x9BF7F8]),
	//  6 number (tier random), 7/8 numbers (scale pair), 9..12 quaternion
	//  (identity-seeded, modes 5/11 rebuild it via Helper_629AD0),
	//  13..15 vector (random in-plane offset, modes 5/11), 16 integer
	//  (random element index, modes 5/11), 17 number (yaw, modes 6/7/8/9/10/12).
	//  Mode groups (native dispatch @0x6428E6.. @0x643BF0):
	//   common (15 modes @0x642969): yaw = params[+0xC]!=0 ? rand*6.3f
	//     [0x9C0BF8] : 0, scales (slot1, slot2);
	//   3 (@0x643ECA): slotvec += B*0.05f [0x9B3BE8], yaw as above,
	//     scales (0.8, 0.8) [0x9B3B80];
	//   5/11 (@0x642A35): mode 5 with scalar > 1.1f [0x9B4A80] resends
	//     method 0x42B to element 11; otherwise the scale pair is
	//     scalar * (slot1 + (rand-0.5)*slot1*1.6f [0x9BE8C8]) for both,
	//     places via TriggerScript, then (no saved callstack) builds the
	//     quat from B, rotates a random offset (2*rand-1)*scale by it,
	//     picks element 7+Rand_integer(bound 2) and resends 0x42B with
	//     buf = {A+rotated, B, scalar};
	//   6 (@0x643D20): slot7 = scalar*(slot1*0.8 + (rand-.5)*slot1*0.6
	//     [0x9BE5B4]), slot8 = scalar*(slot2*1.4 [0x9BE298] +
	//     (rand-.5)*slot2*0.8), yaw = params[+0xC]!=0 ? rand*6.3 : params[+0x10];
	//   7/8/9 (@0x6434E2): slot7/8 = (slot + (rand-.5)*slot) * scalar,
	//     clamped to scalar*1.2f [0x9BE8C0]; places via TriggerScript,
	//     then gated by random rolls (0.3f [0x9B74EC] / 0.33f [0x9BF370])
	//     and B.y vs 0.5f [0x9B37C8] adds property 3 and resends;
	//   10/12 (@0x643BF6): slot7/8 = scalar*(slot + (rand-.5)*slot*0.5),
	//     yaw as mode 6;
	//   tiers 2/13/14/16/21 (@0x6447AD/@0x6444EE/@0x6440FE/@0x6445B5/
	//     @0x6442F6): one rand in slot6 bucketed by 0.25f [0x9B6AE0] /
	//     0.5f / 0.75f [0x9B397C] (mode 13 only 0.5) selects the element
	//     index; the top bucket falls back to the common TriggerScript
	//     placement with scales (slot1, slot2).
	static void State_6426E0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const float* a = (const float*)args;
		const float ax = a[0], ay = a[1], az = a[2];
		const float bx = a[3], by = a[4], bz = a[5];
		const float scalar = a[6];
		const int mode = (int)parameters[0x04 / sizeof(uint32_t)];
		const bool hasYaw = parameters[0x0C / sizeof(uint32_t)] != 0;
		const float param10 = *reinterpret_cast<float*>(&parameters[0x10 / sizeof(uint32_t)]);

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto randf = [&]() -> float
		{
			float rf = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rf);
			return rf;
		};

		//  Seed the working locals from args/parameters (native prologue
		//  @0x6426E0..0x6428DE): slot1 = slot2 = params[+8];
		//  slot3..5 = A + B * 0.025f.
		slotF(1) = paramF(0x08);
		slotF(2) = paramF(0x08);
		slotF(3) = ax + bx * 0.025f;
		slotF(4) = ay + by * 0.025f;
		slotF(5) = az + bz * 0.025f;

		//  Purpose: finish with the DecreaseStateMessageCount tail
		//  (@0x48CD50, the shared epilogue at @0x644A72).
		auto finish = [&]()
		{
			thread->DecreaseStateMessageCount();
		};

		//  Purpose: place the decal through this node's TriggerScript
		//  (0x45, 0xCE) @0x86A2B0 (also reached natively through the
		//  obfuscated tail-jump at @0x644A62 -> @0x7AD0F8 -> @0x644A6B,
		//  which decodes to the same call), then decrease. buf is the
		//  10-word SetDecal_A layout {slotvec, B, yaw, scaleX, scaleZ, 1}.
		auto triggerDecal = [&](const float* buf)
		{
			node->TriggerScript(0x45, 0xCE, (const uint8_t*)buf);
			finish();
		};
		auto makeDecalBuf = [&](float* buf, float yaw, float scaleX, float scaleZ)
		{
			buf[0] = slotF(3);
			buf[1] = slotF(4);
			buf[2] = slotF(5);
			buf[3] = bx;
			buf[4] = by;
			buf[5] = bz;
			buf[6] = yaw;
			buf[7] = scaleX;
			buf[8] = scaleZ;
			buf[9] = 1.0f;
		};

		//  Purpose: resolve element `index` of the list node stored at
		//  CacheScriptNode params+0x3F4 (native buffer walk
		//  *(*(list+4)+4) + elemSize*index*4 with elemSize from
		//  GlobalScriptsArray[65]+0x24, cf. Helper_4CE0B0).
		auto elementAt = [&](int index) -> Node*
		{
			Node* listNode = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x3F4 / sizeof(uint32_t)];
			char* type65 = (char*)GlobalScriptsArray[65];
			const int elemSize = *(int*)(type65 + 0x24);
			if (!listNode || (uintptr_t)listNode < 0x1000000 || elemSize == 0 || index < 0)
				return nullptr;
			auto* list = (std::vector<char>*)(uintptr_t)listNode;
			const size_t stride = (size_t)elemSize * 4;
			if (((size_t)index + 1) * stride > list->size())
				return nullptr;
			return *(Node**)(list->data() + (size_t)index * stride);
		};

		//  Purpose: journal (0xDD) and resend method 0x42B with buf7 =
		//  {A, B, scalar} to element `index` via TriggerGlobalScript
		//  (@0x86A340), then decrease. This is the recurring send idiom
		//  of the tier modes and the modes 5/7/8/9 resends.
		auto sendGlobal = [&](int index)
		{
			CacheScriptNode->_86B4B0(0xDD);
			float buf[7] = {ax, ay, az, bx, by, bz, scalar};
			elementAt(index)->TriggerGlobalScript(0x42B, buf);
			finish();
		};
		auto sendGlobalBuf = [&](int index, float* buf)
		{
			CacheScriptNode->_86B4B0(0xDD);
			elementAt(index)->TriggerGlobalScript(0x42B, buf);
			finish();
		};

		//  Tier modes 2/13/14/16/21 share the common fallback placement
		//  (native @0x6449A5): yaw gated by params[+0xC], scales slot1/slot2.
		auto tierCommon = [&]()
		{
			float buf[10];
			const float yaw = hasYaw ? randf() * 6.3f : 0.0f;
			makeDecalBuf(buf, yaw, slotF(1), slotF(2));
			triggerDecal(buf);
		};

		switch (mode)
		{
		case 0x0F: case 0x19: case 0x1A: case 0x14: case 0x11:
		case 0x1B: case 0x1C: case 0x12: case 0x17: case 0x1E:
		case 0x1F: case 0x16: case 0x13: case 0x1D: case 0x18:
		{
			//  Common group (@0x642969): yaw gated by params[+0xC],
			//  scales (slot1, slot2).
			float buf[10];
			const float yaw = hasYaw ? randf() * 6.3f : 0.0f;
			makeDecalBuf(buf, yaw, slotF(1), slotF(2));
			triggerDecal(buf);
			return;
		}

		case 3:
		{
			//  Mode 3 (@0x643ECA): nudge the position by B*0.05, then
			//  place with fixed 0.8/0.8 scales.
			slotF(3) += bx * 0.05f;
			slotF(4) += by * 0.05f;
			slotF(5) += bz * 0.05f;
			float buf[10];
			const float yaw = hasYaw ? randf() * 6.3f : 0.0f;
			makeDecalBuf(buf, yaw, 0.8f, 0.8f);
			triggerDecal(buf);
			return;
		}

		case 5:
		case 11:
		{
			//  Modes 5/11 (@0x642A35): the scalar>1.1 resend is mode 5
			//  only; everything else shares the randomized placement
			//  plus quat-rotated offset resend (@0x642AD8..0x6434CE).
			if (mode == 5 && scalar > 1.1f)
			{
				sendGlobal(11);
				return;
			}

			const float t = slotF(1) + (randf() - 0.5f) * slotF(1) * 1.6f;
			slotF(7) = scalar * t;
			slotF(8) = scalar * t;

			float buf[10];
			const float yaw = hasYaw ? randf() * 6.3f : 0.0f;
			makeDecalBuf(buf, yaw, slotF(7), slotF(8));
			node->TriggerScript(0x45, 0xCE, (const uint8_t*)buf);

			if (thread->HasCallStackRef())
			{
				finish();
				return;
			}

			//  Local offset reload (native recomputes edi from the
			//  thread stack after the trigger call).
			float qbuf[7];
			qbuf[0] = 0.0f;
			qbuf[1] = 0.0f;
			qbuf[2] = 0.0f;
			qbuf[3] = 0.0f;
			qbuf[4] = bx;
			qbuf[5] = by;
			qbuf[6] = bz;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, qbuf);
			slotF(9) = qbuf[0];
			slotF(10) = qbuf[1];
			slotF(11) = qbuf[2];
			slotF(12) = qbuf[3];

			if (thread->HasCallStackRef())
			{
				finish();
				return;
			}

			const float rf1 = randf();
			const float rf2 = randf();
			slotF(13) = (rf1 * 2.0f - 1.0f) * slotF(7);
			slotF(14) = (rf2 * 2.0f - 1.0f) * slotF(8);
			slotF(15) = 0.0f;

			//  Rotate the offset by the (normalized) quat. Native
			//  expands q*v*q^-1 with the conjugated xyz negated into
			//  temps (@0x642D28..0x6432F3); implemented here as the
			//  equivalent two-cross expansion about the normalized
			//  quaternion in slots 9..12.
			float qx = slotF(9), qy = slotF(10), qz = slotF(11), qw = slotF(12);
			const float qlen = sqrtf(qx * qx + qy * qy + qz * qz + qw * qw);
			if (qlen != 0.0f)
			{
				const float inv = 1.0f / qlen;
				qx *= inv;
				qy *= inv;
				qz *= inv;
				qw *= inv;
			}
			const float vx = slotF(13), vy = slotF(14), vz = slotF(15);
			const float tx = 2.0f * (qy * vz - qz * vy);
			const float ty = 2.0f * (qz * vx - qx * vz);
			const float tz = 2.0f * (qx * vy - qy * vx);
			slotF(13) = vx + qw * tx + (qy * tz - qz * ty);
			slotF(14) = vy + qw * ty + (qz * tx - qx * tz);
			slotF(15) = vz + qw * tz + (qx * ty - qy * tx);

			int riBuf[2] = {0, 2};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			thread->CurrentLocalSlot(16) = riBuf[0] + 7;
			const int elemIndex = thread->CurrentLocalSlot(16);

			float out[7] = {ax + slotF(13), ay + slotF(14), az + slotF(15),
			                bx, by, bz, scalar};
			sendGlobalBuf(elemIndex, out);
			return;
		}

		case 7:
		case 8:
		case 9:
		{
			//  Modes 7/8/9 (@0x6434E2): randomized scale pair clamped
			//  to scalar*1.2, placement, then random-roll gated
			//  property-3 + resend sub-branches keyed on
			//  params[+0xC] and B.y vs 0.5. The yaw random lands in
			//  slot17 only on the params[+0xC] path; the params-clear
			//  B.y<0.5 sub-branch adds params[+0x10] instead.
			slotF(7) = (slotF(1) + (randf() - 0.5f) * slotF(1)) * scalar;
			slotF(8) = (slotF(2) + (randf() - 0.5f) * slotF(2)) * scalar;
			const float cap = scalar * 1.2f;
			if (slotF(7) > cap)
				slotF(7) = cap;
			if (slotF(8) > cap)
				slotF(8) = cap;

			if (hasYaw)
			{
				slotF(17) = randf() * 6.3f;
				float buf[10];
				makeDecalBuf(buf, slotF(17), slotF(7), slotF(8));
				node->TriggerScript(0x45, 0xCE, (const uint8_t*)buf);

				if (thread->HasCallStackRef())
				{
					finish();
					return;
				}
				if (0.3f <= randf())
				{
					finish();
					return;
				}
				if (slotF(7) > slotF(8))
					slotF(17) += 1.5707963705062866f;

				if (by < 0.5f)
				{
					if (0.33f <= randf())
					{
						finish();
						return;
					}
					CacheScriptNode->_86B4B0(0xDD);
					elementAt(10)->AddScriptProperty(3, (const uint32_t*)&slotF(17));
					sendGlobal(10);
				}
				else
				{
					CacheScriptNode->_86B4B0(0xDD);
					elementAt(6)->AddScriptProperty(3, (const uint32_t*)&slotF(17));
					sendGlobal(6);
				}
				return;
			}

			{
				float buf[10];
				makeDecalBuf(buf, param10, slotF(7), slotF(8));
				node->TriggerScript(0x45, 0xCE, (const uint8_t*)buf);

				if (thread->HasCallStackRef())
				{
					finish();
					return;
				}
				if (0.33f <= randf())
				{
					finish();
					return;
				}

				if (by < 0.5f)
				{
					if (0.3f <= randf())
					{
						finish();
						return;
					}
					CacheScriptNode->_86B4B0(0xDD);
					elementAt(10)->AddScriptProperty(3, (const uint32_t*)&slotF(17));
					sendGlobal(10);
				}
				else
				{
					CacheScriptNode->_86B4B0(0xDD);
					elementAt(6)->AddScriptProperty(3, (const uint32_t*)&param10);
					sendGlobal(6);
				}
				return;
			}
		}

		case 6:
		{
			//  Mode 6 (@0x643D20): asymmetric scale pair, yaw as below.
			slotF(7) = (slotF(1) * 0.8f + (randf() - 0.5f) * slotF(1) * 0.6f) * scalar;
			slotF(8) = (slotF(2) * 1.4f + (randf() - 0.5f) * slotF(2) * 0.8f) * scalar;
			if (hasYaw)
				slotF(17) = randf() * 6.3f;
			float buf[10];
			makeDecalBuf(buf, hasYaw ? slotF(17) : param10, slotF(7), slotF(8));
			triggerDecal(buf);
			return;
		}

		case 10:
		case 12:
		{
			//  Modes 10/12 (@0x643BF6): symmetric 0.5-spread scale pair.
			slotF(7) = (slotF(1) + (randf() - 0.5f) * slotF(1) * 0.5f) * scalar;
			slotF(8) = (slotF(2) + (randf() - 0.5f) * slotF(2) * 0.5f) * scalar;
			if (hasYaw)
				slotF(17) = randf() * 6.3f;
			float buf[10];
			makeDecalBuf(buf, hasYaw ? slotF(17) : param10, slotF(7), slotF(8));
			triggerDecal(buf);
			return;
		}

		case 2:
		{
			slotF(6) = randf();
			if (slotF(6) < 0.25f)
				sendGlobal(15);
			else if (slotF(6) < 0.5f)
				sendGlobal(25);
			else if (slotF(6) < 0.75f)
				sendGlobal(26);
			else
				tierCommon();
			return;
		}

		case 13:
		{
			slotF(6) = randf();
			if (slotF(6) < 0.5f)
				sendGlobal(20);
			else
				tierCommon();
			return;
		}

		case 14:
		{
			slotF(6) = randf();
			if (slotF(6) < 0.25f)
				sendGlobal(23);
			else if (slotF(6) < 0.5f)
				sendGlobal(30);
			else if (slotF(6) < 0.75f)
				sendGlobal(31);
			else
				tierCommon();
			return;
		}

		case 16:
		{
			slotF(6) = randf();
			if (slotF(6) < 0.25f)
				sendGlobal(17);
			else if (slotF(6) < 0.5f)
				sendGlobal(27);
			else if (slotF(6) < 0.75f)
				sendGlobal(28);
			else
				tierCommon();
			return;
		}

		case 21:
		{
			slotF(6) = randf();
			if (slotF(6) < 0.25f)
				sendGlobal(22);
			else if (slotF(6) < 0.5f)
				sendGlobal(19);
			else if (slotF(6) < 0.75f)
				sendGlobal(29);
			else
				tierCommon();
			return;
		}

		default:
			finish();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_decal", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1486, (char*)"0.500000", 0);
		inst->AddMember(0x1487, (char*)"true", 0);
		inst->AddMember(0x1488, nullptr, 0);
		inst->SetField60(&Handler_6425E0);
		inst->AddMethod(0x42B, &Handler_6425E0, &State_6426E0);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		inst->AddLocal(&Handler_6425E0, tVECTOR);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		inst->AddLocal(&Handler_6425E0, tQUATERNION);
		inst->AddLocal(&Handler_6425E0, tVECTOR);
		inst->AddLocal(&Handler_6425E0, tINTEGER);
		inst->AddLocal(&Handler_6425E0, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_decal::Create();
