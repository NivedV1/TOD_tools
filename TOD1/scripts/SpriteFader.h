class SpriteFader : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("SpriteFader", "Sprite", false, true);
		
		//	TODO: add members and methods to SpriteFader.
		
		inst->CalculateSize();
		
		return inst;
	};
};

SpriteFader::Create();