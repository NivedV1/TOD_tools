class ClothTextureAnimate : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("ClothTextureAnimate", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

ClothTextureAnimate::Create();