class weapon_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_placeholder", "WeaponPlaceHolder", false, false);
		
		//	TODO: add members and methods to weapon_placeholder.
		
		inst->CalculateSize();
		
		return inst;
	};
};

weapon_placeholder::Create();