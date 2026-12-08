class Pedestriansystem : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Pedestriansystem", "Folder", false, true);
		
		//	TODO: add members and methods to Pedestriansystem.
		
		inst->CalculateSize();
		
		return inst;
	};
};

Pedestriansystem::Create();