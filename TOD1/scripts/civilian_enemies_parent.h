class civilian_enemies_parent : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("civilian_enemies_parent", "Node", false, false);
		
		inst->AddMember(0x9fc, (char*)"true", 0);
		inst->AddMember(0x9fd, nullptr, 0);
		inst->AddMember(0x8c3, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

civilian_enemies_parent::Create();