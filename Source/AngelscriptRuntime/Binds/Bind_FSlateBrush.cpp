#include "AngelscriptBinds.h"
#include "Bind_UUserWidget.h"

AS_FORCE_LINK const FAngelscriptBind Bind_FSlateBrush_HostResources(
    TEXT("FSlateBrush.HostResources"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsHostTarget()) return;
        auto Brush = Binds.ExistingClassForTarget("FSlateBrush");
        Brush.ImplicitConstructor("void f(const FLinearColor& Color)",
            &FAngelscriptUUserWidgetBinds::ConstructSlateBrushColor).NoDiscard();
        Brush.Constructor("void f(UTexture2D Texture, const FVector2D& ImageSize, const FLinearColor& Tint = FLinearColor::White)",
            &FAngelscriptUUserWidgetBinds::ConstructSlateBrushTexture).NoDiscard();
    });
