#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/TextBlock.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UTextBlock_TextAndColor(
    TEXT("UTextBlock.TextAndColor"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto TextBlock = Binds.ExistingClassForTarget("UTextBlock");
        TextBlock.Method("void SetText(FText InText)", METHOD_TRIVIAL(UTextBlock, SetText));
        TextBlock.Method("FText GetText() const", METHOD_TRIVIAL(UTextBlock, GetText));
        TextBlock.Method("void SetColorAndOpacity(FSlateColor InColorAndOpacity)", METHOD_TRIVIAL(UTextBlock, SetColorAndOpacity));
        TextBlock.Method("void SetFont(FSlateFontInfo InFontInfo)", METHOD_TRIVIAL(UTextBlock, SetFont));
        TextBlock.Method("void SetFontSize(float32 DisplayFontSize)", METHOD_TRIVIAL(UTextBlock, SetFontSize));
        TextBlock.Method("void SetMinDesiredWidth(float32 InMinDesiredWidth)", METHOD_TRIVIAL(UTextBlock, SetMinDesiredWidth));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UTextBlock() { return 1; } }
#endif
