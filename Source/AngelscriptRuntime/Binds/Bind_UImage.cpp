#include "AngelscriptBinds.h"
#include "Components/Image.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UImage_CommonControls(
    TEXT("UImage.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UImage");
        Control.Method("void SetBrushFromTexture(UTexture2D Texture, bool bMatchSize = false)", METHOD_TRIVIAL(UImage, SetBrushFromTexture));
#if !WITH_UHT_ENGINE_BINDING
        Control.Method("void SetBrushFromMaterial(UMaterialInterface Material)", METHOD_TRIVIAL(UImage, SetBrushFromMaterial));
        Control.Method("void SetColorAndOpacity(FLinearColor InColorAndOpacity)", METHOD_TRIVIAL(UImage, SetColorAndOpacity));
        Control.Method("void SetBrushTintColor(FSlateColor TintColor)", METHOD_TRIVIAL(UImage, SetBrushTintColor));
        Control.Method("void SetDesiredSizeOverride(FVector2D DesiredSize)", METHOD_TRIVIAL(UImage, SetDesiredSizeOverride));
        Control.Method("void SetBrush(const FSlateBrush& InBrush)", METHOD_TRIVIAL(UImage, SetBrush));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UImage() { return 1; } }
