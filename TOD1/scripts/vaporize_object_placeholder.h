class vaporize_object_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vaporize_object_placeholder", "PlaceHolder", false, true);
		
		//	TODO: add members and methods to vaporize_object_placeholder.
		
		inst->CalculateSize();
		
		return inst;
	};
};

vaporize_object_placeholder::Create();