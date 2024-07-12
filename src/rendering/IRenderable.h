#ifndef _IRENDERABLE
#define _IRENDERABLE

enum class AssetType {
    Mesh,
    GroundPlane
};

class IRenderable {
    public:
        virtual AssetType getAssetType() = 0;
}

#endif