class node_collision_damage : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("node_collision_damage", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

node_collision_damage::Create();