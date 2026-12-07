#include "AngelscriptBinds.h"
#include "Camera/CameraComponent.h"

// Bind actual native float storage; script conversions use the declared float32 width.
AS_FORCE_LINK const FAngelscriptBind Bind_UCameraComponent_NativeProperties(
    TEXT("UCameraComponent.NativeProperties"), EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        auto Component=Binds.ReferenceClassForTarget("UCameraComponent",UCameraComponent::StaticClass());
        Component.Property("float32 FieldOfView",&UCameraComponent::FieldOfView);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UCameraComponent() { return 1; } }
