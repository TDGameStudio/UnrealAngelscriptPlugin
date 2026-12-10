/**
 * @summary Migrated Features DefaultComponentCompileFail scenarios (23 cases).
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin abstract-default
 * @summary DefaultComponent of an abstract class is rejected. An abstract component class cannot be added as a default component; this file is the illegal program itself.
 */
UCLASS(Abstract)
class UCoverageUClassDefaultComponentAbstractScene : USceneComponent
{
}

UCLASS()
class ACoverageUClassDefaultComponentAbstractDefault : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageUClassDefaultComponentAbstractScene AbstractScene;
}
/** @end */

/**
 * @begin attach-socket-without-default
 * @summary AttachSocket without DefaultComponent is rejected. Attachments can only be specified on DefaultComponents; this file is the illegal program itself.
 */
UCLASS()
class ACoverageUClassDefaultComponentAttachSocketWithoutDefault : AActor
{
	UPROPERTY(AttachSocket="LooseSocket")
	USceneComponent Child;
}
/** @end */

/**
 * @begin attach-to-non-scene-parent
 * @summary Attach whose parent is not a SceneComponent is rejected. The named Attach parent must itself be a scene component; this file is the illegal program.
 * @topic Deferred
 */
UCLASS()
class UCoverageUClassDefaultComponentAttachParentLogic : UActorComponent
{
}

UCLASS()
class ACoverageUClassDefaultComponentAttachToNonSceneParent : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageUClassDefaultComponentAttachParentLogic Logic;

	UPROPERTY(DefaultComponent, Attach=Logic)
	USceneComponent Child;
}
/** @end */

/**
 * @begin attach-without-default
 * @summary Attach without DefaultComponent is rejected. Attachments can only be specified on DefaultComponents; this file is the illegal program itself.
 */
UCLASS()
class ACoverageUClassDefaultComponentAttachWithoutDefault : AActor
{
	UPROPERTY(Attach=Root)
	USceneComponent Child;
}
/** @end */

/**
 * @begin duplicate-root
 * @summary Two RootComponent default components on one actor are rejected. An actor may only name one root; this file is the illegal program itself.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassDefaultComponentDuplicateRoot : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent OtherRoot;
}
/** @end */

/**
 * @begin missing-attach-parent
 * @summary Attach to a parent that does not exist is rejected. The named Attach parent must be a declared DefaultComponent; this file is the illegal program itself.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassDefaultComponentMissingAttachParent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=MissingParent)
	USceneComponent Child;
}
/** @end */

/**
 * @begin negative-attach-to-non-existent
 * @summary Attach to a component that does not exist is rejected. The named Attach target must be a declared default component; this file is the illegal program.
 * @topic Deferred
 */
class ADefCompBadAttachActor : AActor
{
	UPROPERTY(DefaultComponent, Attach = NonExistent)
	USceneComponent Child;
}
/** @end */

/**
 * @begin negative-attach-to-self
 * @summary Attach to self is rejected. A DefaultComponent may not name itself as its Attach parent; this file is the illegal program itself.
 * @topic Deferred
 */
class ADefCompSelfActor : AActor
{
	UPROPERTY(DefaultComponent, Attach = Myself)
	USceneComponent Myself;
}
/** @end */

/**
 * @begin negative-bad-component-type
 * @summary DefaultComponent on a non-UActorComponent type is rejected. The property type must be a component; this file is the illegal program itself.
 */
class ADefCompBadTypeActor : AActor
{
	UPROPERTY(DefaultComponent)
	AActor SubActor;
}
/** @end */

/**
 * @begin negative-circular-attach
 * @summary Circular attachment is rejected. Two DefaultComponents may not Attach to each other; this file is the illegal program itself.
 * @topic Deferred
 */
class ADefCompCircularActor : AActor
{
	UPROPERTY(DefaultComponent, Attach = CompB)
	USceneComponent CompA;

	UPROPERTY(DefaultComponent, Attach = CompA)
	USceneComponent CompB;
}
/** @end */

/**
 * @begin negative-default-component-on-non-existent-type
 * @summary DefaultComponent of a type that does not exist is rejected. The property type must name a real component class; this file is the illegal program itself.
 */
class ADefCompBadTypeNameActor : AActor
{
	UPROPERTY(DefaultComponent)
	UNonExistentComponent Comp;
}
/** @end */

/**
 * @begin negative-default-component-on-non-uproperty
 * @summary DefaultComponent on a non-UPROPERTY field is rejected. The specifier belongs on a UPROPERTY, not a default-assignment; this file is the illegal program.
 */
class ADefCompNoUPropActor : AActor
{
	USceneComponent Root;
	default Root = DefaultComponent;
}
/** @end */

/**
 * @begin negative-in-non-actor-class
 * @summary DefaultComponent in a non-Actor class is rejected. The specifier is only valid on actor properties; this file is the illegal program itself.
 * @topic Deferred
 */
struct FDefCompStruct
{
	UPROPERTY(DefaultComponent)
	USceneComponent Root;
}
/** @end */

/**
 * @begin negative-on-non-component-type
 * @summary DefaultComponent on a non-component type is rejected. The property type must be a component, not a primitive; this file is the illegal program itself.
 */
class ADefCompNonCompActor : AActor
{
	UPROPERTY(DefaultComponent)
	int X;
}
/** @end */

/**
 * @begin negative-outside-class
 * @summary DefaultComponent at global scope is rejected. The specifier belongs on a class property, not a file-scope declaration; this file is the illegal program.
 * @topic Deferred
 */
UPROPERTY(DefaultComponent) USceneComponent Root;
/** @end */

/**
 * @begin non-component-default
 * @summary DefaultComponent on a plain UObject is rejected. The property type must derive from UActorComponent; this file is the illegal program itself.
 */
UCLASS()
class UCoverageUClassDefaultComponentPlainObject : UObject
{
}

UCLASS()
class ACoverageUClassDefaultComponentNonComponent : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageUClassDefaultComponentPlainObject PlainObject;
}
/** @end */

/**
 * @begin non-scene-attach
 * @summary Attach on a non-scene component is rejected. A DefaultComponent with Attach must be a scene component; this file is the illegal program itself.
 */
UCLASS()
class UCoverageUClassDefaultComponentLogicAttach : UActorComponent
{
}

UCLASS()
class ACoverageUClassDefaultComponentNonSceneAttach : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCoverageUClassDefaultComponentLogicAttach Logic;
}
/** @end */

/**
 * @begin non-scene-root
 * @summary RootComponent on a non-scene component is rejected. A RootComponent default component must be a scene component; this file is the illegal program itself.
 */
UCLASS()
class UCoverageUClassDefaultComponentLogicRoot : UActorComponent
{
}

UCLASS()
class ACoverageUClassDefaultComponentNonSceneRoot : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCoverageUClassDefaultComponentLogicRoot LogicRoot;
}
/** @end */

/**
 * @begin not-angelscript-spawnable-component-rejected-as-default-component
 * @summary A NotAngelscriptSpawnable component is rejected as a DefaultComponent. The generated actor is not published; this file is the illegal program itself.
 */
UCLASS()
class AComponentVerifyClassNotSpawnableActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UAngelscriptVerifyClassNotSpawnableSceneComponent BlockedRoot;
}
/** @end */

/**
 * @begin override-mixed-negative-override-non-existent
 * @summary OverrideComponent of a name that does not exist is rejected. The override target must be a parent default component; this file is the illegal program.
 * @topic Deferred
 */
class ADefCompBaseBadActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;
}

class ADefCompChildBadActor : ADefCompBaseBadActor
{
	UPROPERTY(OverrideComponent = NonExistent)
	UStaticMeshComponent Mesh;
}
/** @end */

/**
 * @begin root-without-default
 * @summary RootComponent without DefaultComponent is rejected. RootComponent can only be specified on DefaultComponents; this file is the illegal program itself.
 */
UCLASS()
class ACoverageUClassDefaultComponentRootWithoutDefault : AActor
{
	UPROPERTY(RootComponent)
	USceneComponent Root;
}
/** @end */

/**
 * @begin show-on-actor-on-plain-value
 * @summary ShowOnActor on a non-component property is rejected. ShowOnActor can only be used on default components in actors; this file is the illegal program itself.
 */
UCLASS()
class AShowOnActorInvalidCarrier : AActor
{
	UPROPERTY(ShowOnActor)
	int PlainValue;
}
/** @end */

/**
 * @begin show-on-actor-without-default
 * @summary ShowOnActor without DefaultComponent is rejected. ShowOnActor can only be used on default components in actors; this file is the illegal program itself.
 */
UCLASS()
class ACoverageUClassDefaultComponentShowOnActorWithoutDefault : AActor
{
	UPROPERTY(ShowOnActor)
	USceneComponent VisibleChild;
}
/** @end */
