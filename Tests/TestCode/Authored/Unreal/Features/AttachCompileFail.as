/**
 * @summary Migrated Features AttachCompileFail scenarios (4 cases).
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin attach-parent-must-be-scene-component
 * @summary DefaultComponent Attach parent must be a scene component. Attaching a billboard to a plain actor component is rejected. This file is the illegal program itself; do not change PlainParent to a scene component.
 */
UCLASS()
class AComponentVerifyClassNonSceneParentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent)
	UAngelscriptVerifyClassPlainActorComponent PlainParent;

	UPROPERTY(DefaultComponent, Attach = PlainParent)
	UBillboardComponent Billboard;
}
/** @end */

/**
 * @begin negative-attach-socket-without-attach
 * @summary AttachSocket without Attach is rejected. Socket names only apply to an attachment, so this DefaultComponent is illegal. Do not add Attach.
 * @topic Deferred
 */
class ADefCompSocketNoAttachActor : AActor
{
	UPROPERTY(DefaultComponent, AttachSocket = "Socket1")
	USceneComponent Child;
}
/** @end */

/**
 * @begin negative-multiple-root-components
 * @summary More than one RootComponent on an actor is rejected. An actor already has a root. Do not drop RootComponent from Root2.
 * @topic Deferred
 */
class ADefCompMultiRootActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root1;

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root2;
}
/** @end */

/**
 * @begin negative-root-component-without-default-component
 * @summary RootComponent without DefaultComponent is rejected. RootComponent can only be specified on DefaultComponents. Do not add DefaultComponent.
 */
class ADefCompRootOnlyActor : AActor
{
	UPROPERTY(RootComponent)
	USceneComponent Root;
}
/** @end */
