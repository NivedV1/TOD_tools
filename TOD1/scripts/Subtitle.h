class Subtitle : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Subtitle", "SoundSlot", false, true);
		
		//	TODO: add members and methods to Subtitle.
		
		inst->CalculateSize();
		
		return inst;
	};
};

Subtitle::Create();