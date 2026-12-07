#include "AngelscriptBinds.h"
#include "Bind_UUserWidget.h"
#include "Types/SlateVector2.h"

static_assert(sizeof(FDeprecateSlateVector2D) == sizeof(FVector2f));
static_assert(alignof(FDeprecateSlateVector2D) == alignof(FVector2f));

AS_FORCE_LINK const FAngelscriptBind Bind_FSlateBrush_HostResources(
    TEXT("FSlateBrush.HostResources"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Brush = Binds.ExistingClassForTarget("FSlateBrush");
        Brush.Property("FVector2f ImageSize", static_cast<size_t>(STRUCT_OFFSET(FSlateBrush, ImageSize)));
        Brush.Property("ESlateBrushDrawType DrawAs", &FSlateBrush::DrawAs);
        Brush.Property("FSlateColor TintColor", &FSlateBrush::TintColor);
        Brush.Property("FMargin Margin", &FSlateBrush::Margin);
        Brush.ImplicitConstructor("void f(const FName& BrushStyleName)",
            &FAngelscriptUUserWidgetBinds::ConstructSlateBrushStyle).NoDiscard();
        Brush.ImplicitConstructor("void f(const FLinearColor& Color)",
            &FAngelscriptUUserWidgetBinds::ConstructSlateBrushColor).NoDiscard();
        Brush.Constructor("void f(UTexture2D Texture, const FVector2D& ImageSize, const FLinearColor& Tint = FLinearColor::White)",
            &FAngelscriptUUserWidgetBinds::ConstructSlateBrushTexture).NoDiscard();
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FSlateBrush() { return 1; } }
