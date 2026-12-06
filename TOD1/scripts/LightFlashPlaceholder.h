class LightFlashPlaceholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("LightFlashPlaceholder", "Node", false, false);
		
		inst->AddMember(0xaaa, nullptr, 0);
		inst->AddMember(0xaab, nullptr, 0);
		inst->AddMember(0x91b, nullptr, 0);
		inst->AddMember(0xaac, nullptr, 0);
		//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

LightFlashPlaceholder::Create();