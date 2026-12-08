class weapon_shell : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_shell", "Model", false, false);
		
		//	TODO: add members and methods to weapon_shell.
		
		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell::Create();