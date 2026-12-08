class wear_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wear_placeholder", "PlaceHolder", false, true);
		
		//	TODO: add members and methods to wear_placeholder.
		
		inst->CalculateSize();
		
		return inst;
	};
};

wear_placeholder::Create();