#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/SizeBox.h"

AS_FORCE_LINK const FAngelscriptBind Bind_USizeBox_Layout(
    TEXT("USizeBox.Layout"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("USizeBox");
        Control.Method("void SetWidthOverride(float32 InWidthOverride)", METHOD_TRIVIAL(USizeBox, SetWidthOverride));
        Control.Method("void SetHeightOverride(float32 InHeightOverride)", METHOD_TRIVIAL(USizeBox, SetHeightOverride));
        Control.Method("void SetMinDesiredWidth(float32 InMinDesiredWidth)", METHOD_TRIVIAL(USizeBox, SetMinDesiredWidth));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_USizeBox() { return 1; } }
#endif
