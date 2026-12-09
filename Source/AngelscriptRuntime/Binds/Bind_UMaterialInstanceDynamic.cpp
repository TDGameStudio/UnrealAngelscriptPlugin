#include "AngelscriptBinds.h"
#include "Materials/MaterialInstanceDynamic.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UMaterialInstanceDynamic(
    TEXT("UMaterialInstanceDynamic.Parameters"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Material = Binds.ExistingClassForTarget("UMaterialInstanceDynamic");
#if !WITH_UHT_ENGINE_BINDING
        Material.Method("void SetScalarParameterValue(FName ParameterName, float32 Value)", METHOD_TRIVIAL(UMaterialInstanceDynamic, SetScalarParameterValue));
        Material.Method("void SetVectorParameterValue(FName ParameterName, FLinearColor Value)", METHODPR_TRIVIAL(void, UMaterialInstanceDynamic, SetVectorParameterValue, (FName, FLinearColor)));
#endif
        // Preserve the K2_-stripped method names exposed by reflection.
        Material.Method("float32 GetScalarParameterValue(FName ParameterName)", METHOD_TRIVIAL(UMaterialInstanceDynamic, K2_GetScalarParameterValue));
        Material.Method("FLinearColor GetVectorParameterValue(FName ParameterName)", METHOD_TRIVIAL(UMaterialInstanceDynamic, K2_GetVectorParameterValue));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UMaterialInstanceDynamic() { return 1; } }
