class traffic_vehicle_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("traffic_vehicle_placeholder", "PlaceHolder", false, false);
		
		//	TODO: add members and methods to traffic_vehicle_placeholder.
		
		inst->CalculateSize();
		
		return inst;
	};
};

traffic_vehicle_placeholder::Create();