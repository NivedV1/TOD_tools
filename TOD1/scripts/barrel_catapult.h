class barrel_catapult : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("barrel_catapult", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

barrel_catapult::Create();