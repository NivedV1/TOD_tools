class master_control_gamelog_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_gamelog_ctrl", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_gamelog_ctrl::Create();