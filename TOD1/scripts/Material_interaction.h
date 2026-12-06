class Material_interaction : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Material_interaction", "Node", false, false);
		
		inst->AddMember(0x11ad, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Material_interaction::Create();