#include "AngelscriptBinds.h"
#include "Components/ListViewBase.h"
#include "Blueprint/UserWidget.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UListViewBase_Entries(
    TEXT("UListViewBase.Entries"),EAngelscriptBindPhase::ExplicitBindings,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        auto View=Binds.ExistingClassForTarget("UListViewBase");
        View.Method("TSubclassOf<UUserWidget> GetEntryWidgetClass() const",METHOD_TRIVIAL(UListViewBase,GetEntryWidgetClass));
#if !WITH_UHT_ENGINE_BINDING
        View.Method("void RegenerateAllEntries()",METHOD_TRIVIAL(UListViewBase,RegenerateAllEntries));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UListViewBase() { return 1; } }
