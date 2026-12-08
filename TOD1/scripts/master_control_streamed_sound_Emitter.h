class master_control_streamed_sound_Emitter : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_streamed_sound_Emitter", "SoundEmitter", false, false);
		
		inst->AddMember(0xbd6, nullptr, 0);
		inst->AddMember(0xbd7, nullptr, 0);
		inst->AddMember(0xbd8, nullptr, 0);
		inst->AddMember(0xbd9, nullptr, 0);
		inst->AddMember(0xbda, (char*)"true", 0);
		//	TODO: unported 17 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_streamed_sound_Emitter::Create();