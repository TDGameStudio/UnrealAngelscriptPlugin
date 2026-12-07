#include "AngelscriptBinds.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UPhysicalMaterial_NativeProperties(
    TEXT("UPhysicalMaterial.NativeProperties"), EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Material = Binds.ExistingClassForTarget("UPhysicalMaterial");
        Material.Property("const float32 Friction", &UPhysicalMaterial::Friction);
        Material.Property("const float32 Restitution", &UPhysicalMaterial::Restitution);
        Material.Property("const float32 Density", &UPhysicalMaterial::Density);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UPhysicalMaterial() { return 1; } }
