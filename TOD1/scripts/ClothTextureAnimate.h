class ClothTextureAnimate : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("ClothTextureAnimate", "Node", false, false);
		
		inst->CalculateSize();
		
		return inst;
	};
};

ClothTextureAnimate::Create();