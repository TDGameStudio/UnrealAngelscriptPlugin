#include "AngelscriptBinds.h"
#include "Components/TreeView.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UTreeView_Expansion(
    TEXT("UTreeView.Expansion"),EAngelscriptBindPhase::ExplicitBindings,[](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsHostTarget())return;
        auto View=Binds.ExistingClassForTarget("UTreeView");
        View.Method("void SetItemExpansion(UObject Item, bool Expand)",METHOD_TRIVIAL(UTreeView,SetItemExpansion));
    });
