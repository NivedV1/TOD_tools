class Pathtype : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Pathtype", "Node", false, false);
		
		inst->AddMember(0x11a5, const_cast<char*>("0"), 0); // PathType:integer
		
		inst->CalculateSize();
		
		return inst;
	};
};

Pathtype::Create();