#include "AngelscriptBinds.h"
#include "Components/Border.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UBorder_State(
    TEXT("UBorder.State"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Border = Binds.ExistingClassForTarget("UBorder");
#if !WITH_UHT_ENGINE_BINDING
        Border.Method("void SetBrush(const FSlateBrush& InBrush)", METHOD_TRIVIAL(UBorder, SetBrush));
        Border.Method("void SetBrushColor(FLinearColor InBrushColor)", METHOD_TRIVIAL(UBorder, SetBrushColor));
        Border.Method("void SetContentColorAndOpacity(FLinearColor InContentColorAndOpacity)", METHOD_TRIVIAL(UBorder, SetContentColorAndOpacity));
        Border.Method("void SetPadding(FMargin InPadding)", METHOD_TRIVIAL(UBorder, SetPadding));
#endif
        Border.Method("void SetHorizontalAlignment(EHorizontalAlignment InHorizontalAlignment)", METHOD_TRIVIAL(UBorder, SetHorizontalAlignment));
        Border.Method("void SetVerticalAlignment(EVerticalAlignment InVerticalAlignment)", METHOD_TRIVIAL(UBorder, SetVerticalAlignment));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UBorder() { return 1; } }
