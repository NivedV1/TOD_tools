class Destroyable_Object_Sensor : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Destroyable_Object_Sensor", "Node", false, false);
		
		inst->AddMember(0x12df, (char*)"true", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Destroyable_Object_Sensor::Create();