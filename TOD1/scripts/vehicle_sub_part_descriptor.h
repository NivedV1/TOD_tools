class vehicle_sub_part_descriptor : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("vehicle_sub_part_descriptor", "Node", false, false);
		
		inst->AddMember(0x373, nullptr, 0); // Base_Type:integer
		inst->AddMember(0x36e, nullptr, 0); // Sub_Type:integer
		
		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_sub_part_descriptor::Create();