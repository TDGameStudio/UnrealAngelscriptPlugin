#if !WITH_UHT_ENGINE_BINDING
#include "Components/SkinnedMeshComponent.h"

#include "AngelscriptBinds.h"

/**
 * USkinnedMeshComponent manual binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USkinnedMeshComponent.UpdateLODStatus();                                              | Refreshes the component LOD status.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USkinnedMeshComponent.InvalidateCachedBounds();                                       | Invalidates cached bounds so they are recalculated.                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_USkinnedMeshComponent(
	TEXT("USkinnedMeshComponent"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		FAngelscriptBinds USkinnedMeshComponent_ = Binds.ExistingClassForTarget("USkinnedMeshComponent");

		USkinnedMeshComponent_.Method("void UpdateLODStatus()", METHOD_TRIVIAL(USkinnedMeshComponent, UpdateLODStatus));
		USkinnedMeshComponent_.Method("void InvalidateCachedBounds()", METHOD_TRIVIAL(USkinnedMeshComponent, InvalidateCachedBounds));
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_USkinnedMeshComponent() { return 1; } }
#endif
