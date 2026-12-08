class VehicleRepulsor : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("VehicleRepulsor", "Node", false, true);
		
		//	TODO: add members and methods to VehicleRepulsor.
		
		inst->CalculateSize();
		
		return inst;
	};
};

VehicleRepulsor::Create();