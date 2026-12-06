class character_face_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_face_ctrl", "Node", false, false);
		
		inst->AddMember(0xbbb, nullptr, 0);
		inst->AddMember(0x166b, nullptr, 0);
		inst->AddMember(0x166c, nullptr, 0);
		inst->AddMember(0x166d, (char*)"false", 0);
		//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_face_ctrl::Create();