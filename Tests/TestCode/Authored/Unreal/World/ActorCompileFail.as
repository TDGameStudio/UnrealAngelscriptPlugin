/**
 * @summary World actor forms that do not compile.
 * @topic Unreal, World, GameHost, CompileFail
 */

/**
 * @begin old-instigator-controller-alias-rejected
 * @summary The old GetActorInstigatorController alias is no longer bound, so this program is rejected. C++ compiles it as the module TestActorOldInstigatorControllerAliasRejected and expects the diagnostic to name.
 */
UCLASS()
class ATestActorOldInstigatorControllerAliasRejected : AActor
{
	/*
	 * The isolated failing program: the GetActorInstigatorController alias has no
	 * matching signature.
	 */
	UFUNCTION()
	bool CheckOldControllerAlias()
	{
		return GetActorInstigatorController() == nullptr;
	}
}
/** @end */

/**
 * @begin old-instigator-pawn-alias-rejected
 * @summary The old GetActorInstigator alias is no longer bound, so this program is rejected. C++ compiles it as the module TestActorOldInstigatorPawnAliasRejected and expects the diagnostic to name GetActorInstigator. Its companion.
 */
UCLASS()
class ATestActorOldInstigatorPawnAliasRejected : AActor
{
	/*
	 * The isolated failing program: the GetActorInstigator alias has no matching
	 * signature.
	 */
	UFUNCTION()
	bool CheckOldPawnAlias()
	{
		return GetActorInstigator() == nullptr;
	}
}
/** @end */

/**
 * @begin remote-role-property-unsupported
 * @summary Reading AActor.RemoteRole is not bound, so this program is rejected. C++ compiles it as the module ASCoverageNetworking_RemoteRolePropertyUnsupported and expects the diagnostic to name RemoteRole. Its companion isolates.
 */
// The isolated failing program: AActor.RemoteRole has no matching signature.
bool ProbeRemoteRoleProperty(AActor Actor)
{
	return Actor.RemoteRole == ENetRole::ROLE_AutonomousProxy;
}
/** @end */

/**
 * @begin role-property-unsupported
 * @summary Reading AActor.Role is not bound, so this program is rejected. C++ compiles it as the module ASCoverageNetworking_RolePropertyUnsupported and expects the diagnostic to name Role. Its companion isolates RemoteRole.
 */
// The isolated failing program: AActor.Role has no matching signature.
bool ProbeRoleProperty(AActor Actor)
{
	return Actor.Role == ENetRole::ROLE_Authority;
}
/** @end */
