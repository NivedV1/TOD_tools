class character_health_bar : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_health_bar", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_health_bar::Create();