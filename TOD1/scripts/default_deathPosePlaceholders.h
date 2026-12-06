class default_deathPosePlaceholders : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_deathPosePlaceholders", "Node", false, false);
		
		inst->AddMember(0x1286, nullptr, 0);
		inst->AddMember(0x1287, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x127b, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_deathPosePlaceholders::Create();