class vehicle_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_placeholder", "PlaceHolder", false, false);
		
		//	TODO: add members and methods to vehicle_placeholder.
		
		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_placeholder::Create();