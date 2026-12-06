class Database_Sound_CharacterMovement_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Database_Sound_CharacterMovement_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"83", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Database_Sound_CharacterMovement_ID::Create();