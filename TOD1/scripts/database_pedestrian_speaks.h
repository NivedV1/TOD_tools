class database_pedestrian_speaks : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_pedestrian_speaks", "Folder", false, false);
		
		//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_pedestrian_speaks::Create();