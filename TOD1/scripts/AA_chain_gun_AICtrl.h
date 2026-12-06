class AA_chain_gun_AICtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("AA_chain_gun_AICtrl", "Node", false, false);
		
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

AA_chain_gun_AICtrl::Create();