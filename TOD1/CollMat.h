#pragma once

//  Collision-material types parsed from CollMat.txt / FaceColl.mat by
//  KapowEngineClass.cpp (EnumMaterialsInCollmat @87D330,
//  EnumFaceColMaterials @87D100). The CollMat file globals themselves
//  (CollMatFile, CollMatProperties, CollMatMaterialsTypes, FaceCollList)
//  stay declared in KapowEngineClass.h next to their loader functions;
//  only the material-id enum lives here.
enum FaceColl
{
    FACECOLL_METAL = 1,
    FACECOLL_WOOD = 2,
    FACECOLL_DIRT = 3,
    FACECOLL_STONE = 4,
    FACECOLL_BUSH = 5,
    FACECOLL_GLASS = 6,
    FACECOLL_WIREFENCE = 7,
    FACECOLL_GRASS = 8,
    FACECOLL_ASPHALT = 9,
    FACECOLL_WATER = 10,
    FACECOLL_CLOTH = 11,
    FACECOLL_ALLROUND = 12,

    FACECOLL_CONCRETE,
    FACECOLL_SOLIDGLASS,
    FACECOLL_BROKENWINDOW_ELVEZ,
    FACECOLL_BROKENWINDOW_BURGERBAR,
    FACECOLL_BROKENWINDOW_SHOPPINGMALL,
    FACECOLL_BROKENWINDOW_VIRGILLO,
    FACECOLL_DEFAULT_NO_DECAL
};
