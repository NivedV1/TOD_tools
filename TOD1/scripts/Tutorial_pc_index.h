class Tutorial_pc_index : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Tutorial_pc_index", "Node", false, false);
		
		inst->AddMember(0x886, const_cast<char*>("-1"), 0); // SignIndex:integer
		inst->AddMember(0x887, const_cast<char*>("false"), 0); // is_alt_text:truth
		
		inst->CalculateSize();
		
		return inst;
	};
};

Tutorial_pc_index::Create();