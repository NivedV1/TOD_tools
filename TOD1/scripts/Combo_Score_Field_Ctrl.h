class Combo_Score_Field_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Combo_Score_Field_Ctrl", "Node", false, false);
		
		inst->AddMember(0x14c9, nullptr, 0);
		inst->AddMember(0x14ca, nullptr, 0);
		inst->AddMember(0x14cb, nullptr, 0);
		inst->AddMember(0x14cc, nullptr, 0);
		inst->AddMember(0x14cd, (char*)"0", 0);
		inst->AddMember(0x1099, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Combo_Score_Field_Ctrl::Create();