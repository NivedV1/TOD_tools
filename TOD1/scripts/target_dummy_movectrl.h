class target_dummy_movectrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("target_dummy_movectrl", "Node", false, false);
		
		inst->AddMember(0x696, const_cast<char*>("0"), 0); // MoveState:integer
		
		inst->CalculateSize();
		
		return inst;
	};
};

target_dummy_movectrl::Create();