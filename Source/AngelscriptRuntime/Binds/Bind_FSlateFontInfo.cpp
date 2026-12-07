#include "AngelscriptBinds.h"
#include "Fonts/SlateFontInfo.h"

AS_FORCE_LINK const FAngelscriptBind Bind_FSlateFontInfo_HostFields(
    TEXT("FSlateFontInfo.HostFields"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Font = Binds.ExistingClassForTarget("FSlateFontInfo");
        Font.Property("UObject FontObject", &FSlateFontInfo::FontObject);
        Font.Property("UObject FontMaterial", &FSlateFontInfo::FontMaterial);
        Font.Property("FFontOutlineSettings OutlineSettings", &FSlateFontInfo::OutlineSettings);
        Font.Property("FName TypefaceFontName", &FSlateFontInfo::TypefaceFontName);
        Font.Property("float32 Size", &FSlateFontInfo::Size);
        Font.Property("int32 LetterSpacing", &FSlateFontInfo::LetterSpacing);
        Font.Property("float32 SkewAmount", &FSlateFontInfo::SkewAmount);
        Font.Property("bool bForceMonospaced", &FSlateFontInfo::bForceMonospaced);
        Font.Property("bool bMaterialIsStencil", &FSlateFontInfo::bMaterialIsStencil);
        Font.Property("float32 MonospacedWidth", &FSlateFontInfo::MonospacedWidth);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FSlateFontInfo() { return 1; } }
