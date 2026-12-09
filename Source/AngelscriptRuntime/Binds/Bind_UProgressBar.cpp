#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/ProgressBar.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UProgressBar_CommonControls(
    TEXT("UProgressBar.CommonControls"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Control = Binds.ExistingClassForTarget("UProgressBar");
        Control.Method("void SetPercent(float32 InPercent)", METHOD_TRIVIAL(UProgressBar, SetPercent));
        Control.Method("void SetFillColorAndOpacity(FLinearColor InColor)", METHOD_TRIVIAL(UProgressBar, SetFillColorAndOpacity));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UProgressBar() { return 1; } }
#endif
