class cutscene_map_change : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("cutscene_map_change", "Node", false, false);
		
		inst->AddMember(0x14c5, nullptr, 0);
		//	TODO: unported 21 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

cutscene_map_change::Create();