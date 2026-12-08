class TraficLight_Blocker : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("TraficLight_Blocker", "Node", false, true);
		
		//	TODO: add members and methods to TraficLight_Blocker.
		
		inst->CalculateSize();
		
		return inst;
	};
};

TraficLight_Blocker::Create();