class CollisionWarning : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("CollisionWarning", "Node", false, false);
		
		inst->AddMember(0x12d6, (char*)"3.000000", 0);
		//	TODO: unported 4 method handler(s) and 22 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

CollisionWarning::Create();