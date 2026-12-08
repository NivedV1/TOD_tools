class database_vehicle_sound_folder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_vehicle_sound_folder", "Folder", false, false);
		
		inst->AddMember(0x11b9, (char*)"9.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_vehicle_sound_folder::Create();