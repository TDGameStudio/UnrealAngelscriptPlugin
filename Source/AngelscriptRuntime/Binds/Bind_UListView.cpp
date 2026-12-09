#include "AngelscriptBinds.h"
#include "Components/ListView.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UListView_Items(
    TEXT("UListView.Items"),EAngelscriptBindPhase::ExplicitBindings,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        auto View=Binds.ExistingClassForTarget("UListView");
        View.Method("void SetListItems(const TArray<UObject>& Items)",[](UListView* Self,const TArray<UObject*>& Items){Self->SetListItems(Items);});
#if !WITH_UHT_ENGINE_BINDING
        View.Method("int32 GetNumItems() const",METHOD_TRIVIAL(UListView,GetNumItems));
        View.Method("UObject GetItemAt(int32 Index) const",METHOD_TRIVIAL(UListView,GetItemAt));
        View.Method("void AddItem(UObject Item)",METHOD_TRIVIAL(UListView,AddItem));
        View.Method("void RemoveItem(UObject Item)",METHOD_TRIVIAL(UListView,RemoveItem));
        View.Method("void ClearListItems()",METHOD_TRIVIAL(UListView,ClearListItems));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UListView() { return 1; } }
