class trailer_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("trailer_ctrl", "Model", false, false);
		
		//	TODO: add members and methods to trailer_ctrl.
		
		inst->CalculateSize();
		
		return inst;
	};
};

trailer_ctrl::Create();