class virgilio_sign : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("virgilio_sign", "Node", false, true);
		
		//	TODO: add members and methods to virgilio_sign.
		
		inst->CalculateSize();
		
		return inst;
	};
};

virgilio_sign::Create();