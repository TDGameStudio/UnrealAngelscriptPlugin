#include "AngelscriptBinds.h"
#include "Fonts/SlateFontInfo.h"

AS_FORCE_LINK const FAngelscriptBind Bind_FFontOutlineSettings_HostFields(
    TEXT("FFontOutlineSettings.HostFields"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Font = Binds.ExistingClassForTarget("FFontOutlineSettings");
        Font.Property("int32 OutlineSize", &FFontOutlineSettings::OutlineSize);
        Font.Property("bool bMiteredCorners", &FFontOutlineSettings::bMiteredCorners);
        Font.Property("bool bSeparateFillAlpha", &FFontOutlineSettings::bSeparateFillAlpha);
        Font.Property("bool bApplyOutlineToDropShadows", &FFontOutlineSettings::bApplyOutlineToDropShadows);
        Font.Property("UObject OutlineMaterial", &FFontOutlineSettings::OutlineMaterial);
        Font.Property("FLinearColor OutlineColor", &FFontOutlineSettings::OutlineColor);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FFontOutlineSettings() { return 1; } }
