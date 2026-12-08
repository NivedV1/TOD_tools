class default_grenade : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_grenade", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_grenade::Create();