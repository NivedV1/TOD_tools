class wind_mill : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wind_mill", "Node", false, true);
		
		//	TODO: add members and methods to wind_mill.
		
		inst->CalculateSize();
		
		return inst;
	};
};

wind_mill::Create();