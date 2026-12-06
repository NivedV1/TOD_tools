class master_control_particle_damage_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_particle_damage_ctrl", "Node", false, false);
		
		inst->AddMember(0xcd5, nullptr, 0);
		inst->AddMember(0xcd6, nullptr, 0);
		inst->AddMember(0xcd7, nullptr, 0);
		inst->AddMember(0xcd8, nullptr, 0);
		inst->AddMember(0xcd9, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 20 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_particle_damage_ctrl::Create();