class car_collide : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("car_collide", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

car_collide::Create();