class particle_loop : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("particle_loop", "Node", false, true);
		
		//	TODO: add members and methods to particle_loop.
		
		inst->CalculateSize();
		
		return inst;
	};
};

particle_loop::Create();