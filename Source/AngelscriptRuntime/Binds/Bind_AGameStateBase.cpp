#include "AngelscriptBinds.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

AS_FORCE_LINK const FAngelscriptBind Bind_AGameStateBase_NativeProperties(
    TEXT("AGameStateBase.NativeProperties"),
    EAngelscriptBindPhase::PostReflectionBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        // Specialize the native object array after its element bindings are complete.
        // BlueprintReadOnly preserves native ownership of the player list.
        Binds.ExistingClassForTarget("AGameStateBase").Property(
            "const TArray<APlayerState> PlayerArray", &AGameStateBase::PlayerArray);
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_AGameStateBase() { return 1; } }
