class database_menu_gfx_index : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_menu_gfx_index", "Node", false, false);
		
		inst->AddMember(0x1469, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_menu_gfx_index::Create();