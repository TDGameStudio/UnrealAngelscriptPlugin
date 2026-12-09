#if !WITH_UHT_ENGINE_BINDING
#include "AngelscriptBinds.h"
#include "GameFramework/PlayerState.h"

AS_FORCE_LINK const FAngelscriptBind Bind_APlayerState(
    TEXT("APlayerState.Functions"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto PlayerState = Binds.ExistingClassForTarget("APlayerState");
        PlayerState.Method("FString GetPlayerName() const", METHOD_TRIVIAL(APlayerState, GetPlayerName));
        PlayerState.Method("float32 GetScore() const", METHOD_TRIVIAL(APlayerState, GetScore));
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_APlayerState() { return 1; } }
#endif
