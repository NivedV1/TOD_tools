class global_weapon_list : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("global_weapon_list", "Node", false, false);
		
		//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

global_weapon_list::Create();