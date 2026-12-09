#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "Components/TileView.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UTileView_Dimensions(
    TEXT("UTileView.Dimensions"),EAngelscriptBindPhase::ExplicitBindings,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        auto View=Binds.ExistingClassForTarget("UTileView");
        View.Method("void SetEntryWidth(float32 Width)",METHOD_TRIVIAL(UTileView,SetEntryWidth));
        View.Method("void SetEntryHeight(float32 Height)",METHOD_TRIVIAL(UTileView,SetEntryHeight));
        View.Method("float32 GetEntryWidth() const",METHOD_TRIVIAL(UTileView,GetEntryWidth));
        View.Method("float32 GetEntryHeight() const",METHOD_TRIVIAL(UTileView,GetEntryHeight));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UTileView() { return 1; } }
#endif
