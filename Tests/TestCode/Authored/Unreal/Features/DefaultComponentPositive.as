/**
 * @summary Migrated Features DefaultComponentPositive scenarios (26 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin override-mixed-positive-override-parent
 * @summary OverrideComponent from a parent Root compiles as a script class pair. The child replaces Root with a static mesh; a local construct leaves that handle null. C++ AssertCompiles is currently #if 0 (#as-engine-behavior).
 * @topic Deferred
 */
namespace DefaultComponentTest
{
	class ADefCompBaseActor : AActor
	{
		UPROPERTY(DefaultComponent, RootComponent)
		USceneComponent Root;
	}

	class ADefCompChildActor : ADefCompBaseActor
	{
		UPROPERTY(OverrideComponent = Root)
		UStaticMeshComponent Root;

		// Observe that a locally constructed child has no Root component.
		UFUNCTION()
		bool DefaultEmpty()
		{
			return Root == nullptr;
		}
	}
}
/** @end */

/**
 * @begin positive-attach
 * @summary A RootComponent plus an attached DefaultComponent compiles. Mesh names Root as its Attach parent; a local construct leaves that handle null.
 * @topic Deferred
 */
namespace DefaultComponentTest
{
	class ADefCompAttachActor : AActor
	{
		UPROPERTY(DefaultComponent, RootComponent)
		USceneComponent Root;

		UPROPERTY(DefaultComponent, Attach = Root)
		UStaticMeshComponent Mesh;

		// Observe that a locally constructed actor has no Mesh component.
		UFUNCTION()
		bool DefaultEmpty()
		{
			return Mesh == nullptr;
		}
	}
}
/** @end */

/**
 * @begin positive-basic-default-component
 * @summary A basic DefaultComponent on an actor compiles. Root is a scene component created with the actor; a local construct leaves that handle null.
 * @topic Deferred
 */
namespace DefaultComponentTest
{
	class ADefCompBasicActor : AActor
	{
		UPROPERTY(DefaultComponent)
		USceneComponent Root;

		// Observe that a locally constructed actor has no Root component.
		UFUNCTION()
		bool DefaultEmpty()
		{
			return Root == nullptr;
		}
	}
}
/** @end */

/**
 * @begin positive-multiple-components
 * @summary Two children attached to one root compile. Child1 and Child2 both name Root as their Attach parent; a local construct leaves those handles null.
 * @topic Deferred
 */
namespace DefaultComponentTest
{
	class ADefCompMultiActor : AActor
	{
		UPROPERTY(DefaultComponent, RootComponent)
		USceneComponent Root;

		UPROPERTY(DefaultComponent, Attach = Root)
		USceneComponent Child1;

		UPROPERTY(DefaultComponent, Attach = Root)
		USceneComponent Child2;

		// Observe that a locally constructed actor has neither child component.
		UFUNCTION()
		bool DefaultEmpty()
		{
			if (Child1 != nullptr)
			{
				return false;
			}
			return Child2 == nullptr;
		}
	}
}
/** @end */

/**
 * @begin additional-default-component-types
 * @summary Extra native DefaultComponent types on one actor. C++ checks after BeginPlay that ArrowValid, AudioValid, InputValid, PointLightValid, SkeletalMeshValid and SceneTypesAttached are all true. The observers cover the local.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageSpecialAdditionalTypesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UArrowComponent Arrow;

	UPROPERTY(DefaultComponent, Attach=Root)
	UAudioComponent Audio;

	UPROPERTY(DefaultComponent)
	UInputComponent Input;

	UPROPERTY(DefaultComponent, Attach=Root)
	UPointLightComponent PointLight;

	UPROPERTY(DefaultComponent, Attach=Root)
	USkeletalMeshComponent SkeletalMesh;

	UPROPERTY()
	bool ArrowValid = false;

	UPROPERTY()
	bool AudioValid = false;

	UPROPERTY()
	bool InputValid = false;

	UPROPERTY()
	bool PointLightValid = false;

	UPROPERTY()
	bool SkeletalMeshValid = false;

	UPROPERTY()
	bool SceneTypesAttached = false;

	/*
	 * WorldStory: BeginPlay records that each extra native component materialized
	 * and that the scene types attached to Root.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ArrowValid = Arrow != nullptr;
		AudioValid = Audio != nullptr;
		InputValid = Input != nullptr;
		PointLightValid = PointLight != nullptr;
		SkeletalMeshValid = SkeletalMesh != nullptr;

		if (Arrow != nullptr && Audio != nullptr && PointLight != nullptr && SkeletalMesh != nullptr)
		{
			SceneTypesAttached =
				Arrow.GetAttachParent() == Root
				&& Audio.GetAttachParent() == Root
				&& PointLight.GetAttachParent() == Root
				&& SkeletalMesh.GetAttachParent() == Root;
		}
	}

	// Observe that a locally constructed actor has not recorded any extra types.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ArrowValid)
		{
			return false;
		}
		if (AudioValid)
		{
			return false;
		}
		if (InputValid)
		{
			return false;
		}
		if (PointLightValid)
		{
			return false;
		}
		if (SkeletalMeshValid)
		{
			return false;
		}
		return !SceneTypesAttached;
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialAdditionalTypesActor Second)
	{
		if (Second is null)
		{
			throw("AdditionalDefaultComponentTypes setup: required Second is null");
		}
		bool Saved = Second.ArrowValid;
		ArrowValid = false;
		return Second.ArrowValid == Saved;
	}
}
/** @end */

/**
 * @begin asset-with-default-component-coexist
 * @summary A literal asset coexists with a DefaultComponent actor. C++ materializes AAssetAndComponentActor and UAssetCarrier; MyCoexistAsset CoexistMarker is 99. The observers cover the local construct default of both types.
 * @topic Deferred
 */
UCLASS()
class UAssetCarrier : UObject
{
	UPROPERTY()
	int CoexistMarker = 0;

	// Observe the class default of CoexistMarker on a locally constructed carrier.
	UFUNCTION()
	int CoexistMarkerDefault()
	{
		return CoexistMarker;
	}
}

UCLASS()
class AAssetAndComponentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	// Observe that a locally constructed actor has no RootScene.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return RootScene == nullptr;
	}
}

asset MyCoexistAsset of UAssetCarrier
{
	CoexistMarker = 99;
}
/** @end */

/**
 * @begin basic
 * @summary A scripted root DefaultComponent. C++ spawns the actor and checks that the actor root IsA UTestDefaultComponentBasicRoot. The observer covers the local construct default.
 */
UCLASS()
class UTestDefaultComponentBasicRoot : USceneComponent
{
}

UCLASS()
class ATestDefaultComponentBasic : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestDefaultComponentBasicRoot RootScene;

	// Observe that a locally constructed actor has no root scene component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return RootScene == nullptr;
	}
}
/** @end */

/**
 * @begin deep-attach-chain
 * @summary A RootScene -> MidScene -> LeafScene attach chain. C++ checks that MidScene and LeafScene properties exist on the generated class. The observers cover the local construct default.
 */
UCLASS()
class ADeepAttachActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	USceneComponent MidScene;

	UPROPERTY(DefaultComponent, Attach = MidScene)
	USceneComponent LeafScene;

	// Observe that a locally constructed actor has no mid or leaf component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (MidScene != nullptr)
		{
			return false;
		}
		return LeafScene == nullptr;
	}
}
/** @end */

/**
 * @begin default-component-implicit-root-and-delayed-attach-matrix
 * @summary Implicit root, delayed Attach, and non-scene ownership. C++ checks after BeginPlay that FirstSceneBecameRoot, SecondSceneAttachedToRoot, LogicHasNoSceneAttachment and DelayedAttachResolved are all true. The observers.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassDefaultComponentImplicitLogic : UActorComponent
{
}

UCLASS()
class ACoverageUClassDefaultComponentImplicitRoot : AActor
{
	UPROPERTY(DefaultComponent)
	USceneComponent FirstScene;

	UPROPERTY(DefaultComponent)
	UCoverageUClassDefaultComponentImplicitLogic Logic;

	UPROPERTY(DefaultComponent, Attach=SecondScene, AttachSocket="DelayedSocket")
	USceneComponent DelayedChild;

	UPROPERTY(DefaultComponent)
	USceneComponent SecondScene;

	UPROPERTY()
	bool FirstSceneBecameRoot = false;

	UPROPERTY()
	bool SecondSceneAttachedToRoot = false;

	UPROPERTY()
	bool LogicHasNoSceneAttachment = false;

	UPROPERTY()
	bool DelayedAttachResolved = false;

	/*
	 * WorldStory: BeginPlay records the implicit root, delayed attach, and
	 * non-scene ownership outcomes.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FirstSceneBecameRoot =
			FirstScene != nullptr &&
			FirstScene.GetAttachParent() == nullptr;

		SecondSceneAttachedToRoot =
			SecondScene != nullptr &&
			FirstScene != nullptr &&
			SecondScene.GetAttachParent() == FirstScene;

		LogicHasNoSceneAttachment =
			Logic != nullptr &&
			Logic.GetOwner() == this;

		DelayedAttachResolved =
			DelayedChild != nullptr &&
			SecondScene != nullptr &&
			DelayedChild.GetAttachParent() == SecondScene &&
			DelayedChild.GetAttachSocketName() == n"DelayedSocket";
	}

	/*
	 * Observe that a locally constructed actor has not recorded any of the four
	 * implicit-root outcomes.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FirstSceneBecameRoot)
		{
			return false;
		}
		if (SecondSceneAttachedToRoot)
		{
			return false;
		}
		if (LogicHasNoSceneAttachment)
		{
			return false;
		}
		return !DelayedAttachResolved;
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultComponentImplicitRoot Second)
	{
		if (Second is null)
		{
			throw("DefaultComponentImplicitRootAndDelayedAttachMatrix setup: required Second is null");
		}
		bool Saved = Second.FirstSceneBecameRoot;
		FirstSceneBecameRoot = false;
		return Second.FirstSceneBecameRoot == Saved;
	}
}
/** @end */

/**
 * @begin default-component-inheritance-and-forward-attach-matrix
 * @summary Inherited and forward-declared Attach targets. C++ checks after BeginPlay that BaseAttachmentsPreserved and ImplicitSceneAttached are true. The observers cover the local construct default, the forward-child socket, and.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageUClassDefaultComponentBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="BaseSocket")
	USceneComponent BaseChild;
}

UCLASS()
class ACoverageUClassDefaultComponentDerivedActor : ACoverageUClassDefaultComponentBaseActor
{
	UPROPERTY(DefaultComponent)
	USceneComponent FirstImplicitScene;

	UPROPERTY(DefaultComponent)
	USceneComponent ForwardParent;

	UPROPERTY(DefaultComponent, Attach=ForwardParent, AttachSocket="ForwardSocket")
	USceneComponent ForwardChild;

	UPROPERTY(DefaultComponent)
	USceneComponent DerivedChild;

	UPROPERTY()
	bool BaseAttachmentsPreserved = false;

	UPROPERTY()
	bool ImplicitSceneAttached = false;

	/*
	 * WorldStory: BeginPlay records that the inherited root/child attachments
	 * survived and that the first implicit scene attached to Root.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BaseAttachmentsPreserved =
			Root != nullptr &&
			BaseChild != nullptr &&
			Root.GetAttachParent() == nullptr &&
			BaseChild.GetAttachParent() == Root &&
			BaseChild.GetAttachSocketName() == n"BaseSocket";

		ImplicitSceneAttached =
			FirstImplicitScene != nullptr &&
			Root != nullptr &&
			FirstImplicitScene.GetAttachParent() == Root;
	}

	/*
	 * Observe that a locally constructed derived actor has not recorded either
	 * inheritance flag.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (BaseAttachmentsPreserved)
		{
			return false;
		}
		return !ImplicitSceneAttached;
	}

	// Observe that ForwardChild attaches to ForwardParent at ForwardSocket.
	UFUNCTION()
	bool ForwardChildSocket()
	{
		if (ForwardChild == nullptr)
		{
			return false;
		}
		if (ForwardParent == nullptr)
		{
			return false;
		}
		if (ForwardChild.GetAttachParent() != ForwardParent)
		{
			return false;
		}
		return ForwardChild.GetAttachSocketName() == n"ForwardSocket";
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultComponentDerivedActor Second)
	{
		if (Second is null)
		{
			throw("DefaultComponentInheritanceAndForwardAttachMatrix setup: required Second is null");
		}
		bool Saved = Second.BaseAttachmentsPreserved;
		BaseAttachmentsPreserved = false;
		return Second.BaseAttachmentsPreserved == Saved;
	}
}
/** @end */

/**
 * @begin default-component-metadata-captures-root-and-attach-layout
 * @summary DefaultComponent plus OverrideComponent metadata. C++ records two default components on the base (RootScene is root, Billboard attaches to RootScene) and one override on the derived (ReplacementBillboard overrides.
 */
UCLASS()
class UMetadataRootComponent : USceneComponent
{
}

UCLASS()
class UMetadataBillboardComponent : UBillboardComponent
{
}

UCLASS()
class UMetadataReplacementBillboardComponent : UMetadataBillboardComponent
{
}

UCLASS()
class AMetadataBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UMetadataRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UMetadataBillboardComponent Billboard;

	// Observe that a locally constructed base actor has neither default component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		return Billboard == nullptr;
	}
}

UCLASS()
class AMetadataDerivedActor : AMetadataBaseActor
{
	UPROPERTY(OverrideComponent = Billboard)
	UMetadataReplacementBillboardComponent ReplacementBillboard;

	// Observe that a locally constructed derived actor has no replacement billboard.
	UFUNCTION()
	bool ReplacementDefaultEmpty()
	{
		return ReplacementBillboard == nullptr;
	}
}
/** @end */

/**
 * @begin default-component-native-component-type-matrix
 * @summary A native DefaultComponent type matrix. C++ checks after BeginPlay that AllNativeComponentsCreated, NativeSceneAttachmentsValid and NativeNonSceneComponentValid are true. The observers cover the local construct default.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassNativeMatrixLogic : UActorComponent
{
}

UCLASS()
class ACoverageUClassDefaultComponentNativeTypes : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="MeshSocket")
	UStaticMeshComponent StaticMesh;

	UPROPERTY(DefaultComponent, Attach=StaticMesh)
	USkeletalMeshComponent SkeletalMesh;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCapsuleComponent Capsule;

	UPROPERTY(DefaultComponent, Attach=Capsule)
	UBoxComponent Box;

	UPROPERTY(DefaultComponent, Attach=Root)
	USphereComponent Sphere;

	UPROPERTY(DefaultComponent, Attach=Root)
	USpringArmComponent SpringArm;

	UPROPERTY(DefaultComponent, Attach=SpringArm)
	UCameraComponent Camera;

	UPROPERTY(DefaultComponent, Attach=Root)
	UPointLightComponent PointLight;

	UPROPERTY(DefaultComponent, Attach=Root)
	UArrowComponent Arrow;

	UPROPERTY(DefaultComponent)
	UCoverageUClassNativeMatrixLogic LogicNonScene;

	UPROPERTY()
	bool AllNativeComponentsCreated = false;

	UPROPERTY()
	bool NativeSceneAttachmentsValid = false;

	UPROPERTY()
	bool NativeNonSceneComponentValid = false;

	/*
	 * WorldStory: BeginPlay records that every native component materialized,
	 * that the scene attachments match the specifier matrix, and that the
	 * non-scene logic component is owned by this actor.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Root == nullptr ||
			StaticMesh == nullptr ||
			SkeletalMesh == nullptr ||
			Capsule == nullptr ||
			Box == nullptr ||
			Sphere == nullptr ||
			SpringArm == nullptr ||
			Camera == nullptr ||
			PointLight == nullptr ||
			Arrow == nullptr ||
			LogicNonScene == nullptr)
		{
			return;
		}

		AllNativeComponentsCreated = true;

		NativeSceneAttachmentsValid =
			StaticMesh.GetAttachParent() == Root &&
			StaticMesh.GetAttachSocketName() == n"MeshSocket" &&
			SkeletalMesh.GetAttachParent() == StaticMesh &&
			Capsule.GetAttachParent() == Root &&
			Box.GetAttachParent() == Capsule &&
			Sphere.GetAttachParent() == Root &&
			SpringArm.GetAttachParent() == Root &&
			Camera.GetAttachParent() == SpringArm &&
			PointLight.GetAttachParent() == Root &&
			Arrow.GetAttachParent() == Root;

		NativeNonSceneComponentValid =
			LogicNonScene.GetOwner() == this;
	}

	/*
	 * Observe that a locally constructed actor has not recorded any native-type
	 * outcomes.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (AllNativeComponentsCreated)
		{
			return false;
		}
		if (NativeSceneAttachmentsValid)
		{
			return false;
		}
		return !NativeNonSceneComponentValid;
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultComponentNativeTypes Second)
	{
		if (Second is null)
		{
			throw("DefaultComponentNativeComponentTypeMatrix setup: required Second is null");
		}
		bool Saved = Second.AllNativeComponentsCreated;
		AllNativeComponentsCreated = false;
		return Second.AllNativeComponentsCreated == Saved;
	}
}
/** @end */

/**
 * @begin default-component-properties-point-to-instances
 * @summary Root and Child DefaultComponent properties point at instances. C++ checks Root == GetRootComponent(), Child.GetAttachParent() == Root, and names Root/Child. The observers cover the local construct default, those instance.
 * @topic Deferred
 */
UCLASS()
class ATestDefaultComponentExtendedProperties : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USceneComponent Child;

	// Observe that a locally constructed actor has neither Root nor Child.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Root != nullptr)
		{
			return false;
		}
		return Child == nullptr;
	}

	// Observe that Root is the actor's root component.
	UFUNCTION()
	bool RootIsActorRoot()
	{
		if (Root == nullptr)
		{
			return false;
		}
		return Root == GetRootComponent();
	}

	// Observe that Child is attached to Root.
	UFUNCTION()
	bool ChildAttachedToRoot()
	{
		if (Child == nullptr)
		{
			return false;
		}
		if (Root == nullptr)
		{
			return false;
		}
		return Child.GetAttachParent() == Root;
	}

	// Observe that the scripted component names are Root and Child.
	UFUNCTION()
	bool ScriptedNames()
	{
		if (Root == nullptr)
		{
			return false;
		}
		if (Child == nullptr)
		{
			return false;
		}
		if (Root.GetName() != n"Root")
		{
			return false;
		}
		return Child.GetName() == n"Child";
	}

	// Observe that a second instance keeps its own distinct Root.
	UFUNCTION()
	bool CopyIndependence(ATestDefaultComponentExtendedProperties Second)
	{
		if (Second is null)
		{
			throw("DefaultComponentPropertiesPointToInstances setup: required Second is null");
		}
		if (Root == nullptr)
		{
			return false;
		}
		if (Second.Root == nullptr)
		{
			return false;
		}
		return Root != Second.Root;
	}
}
/** @end */

/**
 * @begin default-component-show-on-actor-specifier-surface
 * @summary ShowOnActor, hidden and editable default components. C++ checks after BeginPlay that VisibleArrowAttached, HiddenSceneAttached and EditableSceneAttached are all true. The observers cover the local construct default and.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageUClassDefaultComponentShowOnActor : AActor
{
	UPROPERTY(ShowOnActor, DefaultComponent, RootComponent, EditAnywhere, BlueprintReadOnly, Category="Coverage|Root")
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, ShowOnActor, EditAnywhere, BlueprintReadWrite, Category="Coverage|Visible")
	UArrowComponent VisibleArrow;

	UPROPERTY(DefaultComponent, Attach=Root, BlueprintReadOnly, Category="Coverage|Hidden")
	USceneComponent HiddenScene;

	UPROPERTY(DefaultComponent, Attach=Root, EditAnywhere, Category="Coverage|Editable")
	USceneComponent EditableScene;

	UPROPERTY()
	bool VisibleArrowAttached = false;

	UPROPERTY()
	bool HiddenSceneAttached = false;

	UPROPERTY()
	bool EditableSceneAttached = false;

	/*
	 * WorldStory: BeginPlay records that the visible, hidden and editable scene
	 * components all attached to Root.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		VisibleArrowAttached =
			VisibleArrow != nullptr &&
			Root != nullptr &&
			VisibleArrow.GetAttachParent() == Root;

		HiddenSceneAttached =
			HiddenScene != nullptr &&
			Root != nullptr &&
			HiddenScene.GetAttachParent() == Root;

		EditableSceneAttached =
			EditableScene != nullptr &&
			Root != nullptr &&
			EditableScene.GetAttachParent() == Root;
	}

	// Observe that a locally constructed actor has not recorded any attachments.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (VisibleArrowAttached)
		{
			return false;
		}
		if (HiddenSceneAttached)
		{
			return false;
		}
		return !EditableSceneAttached;
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultComponentShowOnActor Second)
	{
		if (Second is null)
		{
			throw("DefaultComponentShowOnActorSpecifierSurface setup: required Second is null");
		}
		bool Saved = Second.VisibleArrowAttached;
		VisibleArrowAttached = false;
		return Second.VisibleArrowAttached == Saved;
	}
}
/** @end */

/**
 * @begin multiple
 * @summary A root plus an attached billboard DefaultComponent. C++ spawns the actor and checks that Billboard's attach parent is RootScene. The observer covers the local construct default.
 */
UCLASS()
class UTestDefaultComponentMultipleRoot : USceneComponent
{
}

UCLASS()
class UTestDefaultComponentMultipleBillboard : UBillboardComponent
{
}

UCLASS()
class ATestDefaultComponentMultiple : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestDefaultComponentMultipleRoot RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UTestDefaultComponentMultipleBillboard Billboard;

	// Observe that a locally constructed actor has neither default component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		return Billboard == nullptr;
	}
}
/** @end */

/**
 * @begin native-actor-extra-component-attaches-to-inherited-root
 * @summary An extra DefaultComponent on a native Character. C++ checks that ExtraMarker is not the inherited root, attaches to that root, and is named ExtraMarker. The observer covers the local construct default.
 */
UCLASS()
class ATestDefaultComponentExtendedNativeRoot : ACharacter
{
	UPROPERTY(DefaultComponent)
	USceneComponent ExtraMarker;

	// Observe that a locally constructed character has no ExtraMarker.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return ExtraMarker == nullptr;
	}
}
/** @end */

/**
 * @begin native-actor-with-extra-script-component
 * @summary An extra DefaultComponent on ACharacter. C++ checks that AExtendedCharacter compiles and materializes. The observer covers the local construct default.
 */
UCLASS()
class AExtendedCharacter : ACharacter
{
	UPROPERTY(DefaultComponent)
	USceneComponent ExtraMarker;

	// Observe that a locally constructed character has no ExtraMarker.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return ExtraMarker == nullptr;
	}
}
/** @end */

/**
 * @begin native-types
 * @summary A native UStaticMeshComponent root plus an attached billboard. C++ spawns the actor and checks that Billboard's attach parent is the native mesh root. The observer covers the local construct default.
 */
UCLASS()
class ATestDefaultComponentNativeTypes : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent Mesh;

	UPROPERTY(DefaultComponent, Attach = Mesh)
	UBillboardComponent Billboard;

	// Observe that a locally constructed actor has neither Mesh nor Billboard.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Mesh != nullptr)
		{
			return false;
		}
		return Billboard == nullptr;
	}
}
/** @end */

/**
 * @begin scripted-root-and-attached-billboard-materialize
 * @summary A scripted root plus an attached billboard. C++ checks ScriptedRoot == GetRootComponent() and AttachedBillboard.GetAttachParent() == ScriptedRoot. The observers cover the local construct default, those instance links.
 * @topic Deferred
 */
UCLASS()
class UTestCoverageRootComponent : USceneComponent
{
}

UCLASS()
class UTestCoverageBillboardComponent : UBillboardComponent
{
}

UCLASS()
class ATestDefaultComponentCoverageHierarchy : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestCoverageRootComponent ScriptedRoot;

	UPROPERTY(DefaultComponent, Attach = ScriptedRoot)
	UTestCoverageBillboardComponent AttachedBillboard;

	// Observe that a locally constructed actor has neither scripted component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ScriptedRoot != nullptr)
		{
			return false;
		}
		return AttachedBillboard == nullptr;
	}

	// Observe that ScriptedRoot is the actor's root component.
	UFUNCTION()
	bool ScriptedRootIsActorRoot()
	{
		if (ScriptedRoot == nullptr)
		{
			return false;
		}
		return ScriptedRoot == GetRootComponent();
	}

	// Observe that AttachedBillboard is attached to ScriptedRoot.
	UFUNCTION()
	bool BillboardAttached()
	{
		if (AttachedBillboard == nullptr)
		{
			return false;
		}
		if (ScriptedRoot == nullptr)
		{
			return false;
		}
		return AttachedBillboard.GetAttachParent() == ScriptedRoot;
	}

	// Observe that a second instance keeps its own distinct ScriptedRoot.
	UFUNCTION()
	bool CopyIndependence(ATestDefaultComponentCoverageHierarchy Second)
	{
		if (Second is null)
		{
			throw("ScriptedRootAndAttachedBillboardMaterialize setup: required Second is null");
		}
		if (ScriptedRoot == nullptr)
		{
			return false;
		}
		if (Second.ScriptedRoot == nullptr)
		{
			return false;
		}
		return ScriptedRoot != Second.ScriptedRoot;
	}
}
/** @end */

/**
 * @begin show-on-actor-with-default-component
 * @summary ShowOnActor together with DefaultComponent is valid. C++ preprocesses this successfully despite the CSV NegativeDiagnostic heuristic. RootScene is part of the contract and is kept verbatim.
 */
UCLASS()
class AShowOnActorValidCarrier : AActor
{
	UPROPERTY(DefaultComponent, ShowOnActor, RootComponent)
	USceneComponent RootScene;

	// Observe that constructing a carrier without spawn yields a null handle.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AShowOnActorValidCarrier Actor;
		return Actor == nullptr;
	}

	// Observe that RootScene is null before spawn.
	UFUNCTION()
	bool RootDefaultIsNull()
	{
		return RootScene == nullptr;
	}
}
/** @end */

/**
 * @begin soft-reload-metadata-version1
 * @summary HotReload version pair V1. C++ records two default-component entries and one override entry, with GetVersion() == 1. The layout RootScene / Billboard / ReplacementBillboard is retained after reload; GetVersion is.
 */
UCLASS()
class USoftMetadataRootComponent : USceneComponent
{
}

UCLASS()
class USoftMetadataBillboardComponent : UBillboardComponent
{
}

UCLASS()
class USoftMetadataReplacementBillboardComponent : USoftMetadataBillboardComponent
{
}

UCLASS()
class ASoftMetadataBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USoftMetadataRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	USoftMetadataBillboardComponent Billboard;
}

UCLASS()
class ASoftMetadataDerivedActor : ASoftMetadataBaseActor
{
	UPROPERTY(OverrideComponent = Billboard)
	USoftMetadataReplacementBillboardComponent ReplacementBillboard;

	// Report the V1 metadata version.
	UFUNCTION()
	int GetVersion()
	{
		return 1;
	}

	// Observe that a locally constructed derived actor has no replacement billboard.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return ReplacementBillboard == nullptr;
	}
}
/** @end */

/**
 * @begin soft-reload-metadata-version2
 * @summary HotReload version pair V2. C++ records that default/override metadata counts stay 2/1 and GetVersion() == 2. The layout RootScene / Billboard / ReplacementBillboard is retained; only the GetVersion body changes from 1 to.
 * @topic Deferred
 */
UCLASS()
class USoftMetadataRootComponent : USceneComponent
{
}

UCLASS()
class USoftMetadataBillboardComponent : UBillboardComponent
{
}

UCLASS()
class USoftMetadataReplacementBillboardComponent : USoftMetadataBillboardComponent
{
}

UCLASS()
class ASoftMetadataBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USoftMetadataRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	USoftMetadataBillboardComponent Billboard;
}

UCLASS()
class ASoftMetadataDerivedActor : ASoftMetadataBaseActor
{
	UPROPERTY(OverrideComponent = Billboard)
	USoftMetadataReplacementBillboardComponent ReplacementBillboard;

	// Report the V2 metadata version.
	UFUNCTION()
	int GetVersion()
	{
		return 2;
	}

	// Observe that a locally constructed derived actor has no replacement billboard.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return ReplacementBillboard == nullptr;
	}
}
/** @end */

/**
 * @begin spline-default-component-registers-and-materializes
 * @summary A spline DefaultComponent attached to a scripted root. C++ checks after BeginPlay that RootChildCountAtBeginPlay >= 1 and bSawSplineAtBeginPlay is true. The observers cover the local construct default.
 * @topic BeginPlay
 */
UCLASS()
class AFunctionalSplineActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USplineComponent Spline;

	UPROPERTY()
	int RootChildCountAtBeginPlay = 0;

	UPROPERTY()
	bool bSawSplineAtBeginPlay = false;

	/*
	 * WorldStory: BeginPlay records how many children Root has and whether Spline
	 * materialized.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RootChildCountAtBeginPlay = Root.GetNumChildrenComponents();
		bSawSplineAtBeginPlay = Spline != null;
	}

	/*
	 * Observe that a locally constructed actor has not seen a spline and has a
	 * zero child count.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootChildCountAtBeginPlay != 0)
		{
			return false;
		}
		return !bSawSplineAtBeginPlay;
	}

	// Observe the child count recorded at BeginPlay, which stays 0 until then.
	UFUNCTION()
	int ChildCountBeforeBeginPlay()
	{
		return RootChildCountAtBeginPlay;
	}

	// Observe whether BeginPlay saw the spline, which stays false until then.
	UFUNCTION()
	bool SawSplineDefaultFalse()
	{
		return bSawSplineAtBeginPlay;
	}
}
/** @end */

/**
 * @begin u-class-default-component-implicit-root-permutation
 * @summary An implicit-root DefaultComponent permutation. C++ checks after BeginPlay that FirstSceneBecameRoot, SecondSceneAttachedToRoot, LogicHasNoSceneAttachment and DelayedAttachResolved are all true. The observers cover the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassImplicitLogicComponent : UActorComponent
{
}

UCLASS()
class ACoverageUClassImplicitDefaultComponentActor : AActor
{
	UPROPERTY(DefaultComponent)
	USceneComponent FirstScene;

	UPROPERTY(DefaultComponent)
	USceneComponent SecondScene;

	UPROPERTY(DefaultComponent)
	UCoverageUClassImplicitLogicComponent Logic;

	UPROPERTY(DefaultComponent, Attach=SecondScene, AttachSocket="DelayedSocket")
	USceneComponent DelayedChild;

	UPROPERTY()
	bool FirstSceneBecameRoot = false;

	UPROPERTY()
	bool SecondSceneAttachedToRoot = false;

	UPROPERTY()
	bool LogicHasNoSceneAttachment = false;

	UPROPERTY()
	bool DelayedAttachResolved = false;

	// WorldStory: BeginPlay records the implicit-root permutation outcomes.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (FirstScene == nullptr ||
			SecondScene == nullptr ||
			Logic == nullptr ||
			DelayedChild == nullptr)
		{
			return;
		}

		FirstSceneBecameRoot =
			FirstScene.GetAttachParent() == nullptr;
		SecondSceneAttachedToRoot =
			SecondScene.GetAttachParent() == FirstScene;
		LogicHasNoSceneAttachment =
			Logic.GetOwner() == this;
		DelayedAttachResolved =
			DelayedChild.GetAttachParent() == SecondScene &&
			DelayedChild.GetAttachSocketName() == n"DelayedSocket";
	}

	/*
	 * Observe that a locally constructed actor has not recorded any permutation
	 * outcomes.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FirstSceneBecameRoot)
		{
			return false;
		}
		if (SecondSceneAttachedToRoot)
		{
			return false;
		}
		if (LogicHasNoSceneAttachment)
		{
			return false;
		}
		return !DelayedAttachResolved;
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassImplicitDefaultComponentActor Second)
	{
		if (Second is null)
		{
			throw("UClassDefaultComponentImplicitRootPermutation setup: required Second is null");
		}
		bool Saved = Second.FirstSceneBecameRoot;
		FirstSceneBecameRoot = false;
		return Second.FirstSceneBecameRoot == Saved;
	}
}
/** @end */

/**
 * @begin u-class-default-component-specifier-permutation-matrix
 * @summary A DefaultComponent specifier permutation matrix. C++ checks after BeginPlay that AllComponentsCreated, AttachmentPermutationValid, NonSceneComponentsValid and ScriptComponentsValid are all true. The observers cover the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassPermutationSceneComponent : USceneComponent
{
	UPROPERTY()
	int SceneMarker = 5;
}

UCLASS()
class UCoverageUClassPermutationLogicComponent : UActorComponent
{
	UPROPERTY()
	int LogicMarker = 7;
}

UCLASS()
class ACoverageUClassDefaultComponentPermutationsActor : AActor
{
	UPROPERTY(ShowOnActor, DefaultComponent, RootComponent, EditAnywhere, BlueprintReadOnly)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="MeshSocket")
	UStaticMeshComponent Mesh;

	UPROPERTY(DefaultComponent, Attach=Mesh)
	USkeletalMeshComponent Skeletal;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCapsuleComponent Capsule;

	UPROPERTY(DefaultComponent, Attach=Capsule)
	UBoxComponent Box;

	UPROPERTY(DefaultComponent, Attach=Root)
	USphereComponent Sphere;

	UPROPERTY(DefaultComponent, Attach=Root)
	USpringArmComponent SpringArm;

	UPROPERTY(DefaultComponent, Attach=SpringArm)
	UCameraComponent Camera;

	UPROPERTY(DefaultComponent, Attach=Root)
	UPointLightComponent Light;

	UPROPERTY(DefaultComponent, Attach=Root)
	UArrowComponent Arrow;

	UPROPERTY(DefaultComponent)
	UCoverageUClassPermutationLogicComponent Logic;

	UPROPERTY(DefaultComponent, Attach=Root)
	UCoverageUClassPermutationSceneComponent ScriptScene;

	UPROPERTY()
	bool AllComponentsCreated = false;

	UPROPERTY()
	bool AttachmentPermutationValid = false;

	UPROPERTY()
	bool NonSceneComponentsValid = false;

	UPROPERTY()
	bool ScriptComponentsValid = false;

	/*
	 * WorldStory: BeginPlay records that every component materialized, that the
	 * attachment permutation matches the specifiers, and that script markers
	 * survived.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Root == nullptr ||
			Mesh == nullptr ||
			Skeletal == nullptr ||
			Capsule == nullptr ||
			Box == nullptr ||
			Sphere == nullptr ||
			SpringArm == nullptr ||
			Camera == nullptr ||
			Light == nullptr ||
			Arrow == nullptr ||
			Logic == nullptr ||
			ScriptScene == nullptr)
		{
			return;
		}

		AllComponentsCreated =
			true;

		AttachmentPermutationValid =
			Mesh.GetAttachParent() == Root &&
			Mesh.GetAttachSocketName() == n"MeshSocket" &&
			Skeletal.GetAttachParent() == Mesh &&
			Capsule.GetAttachParent() == Root &&
			Box.GetAttachParent() == Capsule &&
			Sphere.GetAttachParent() == Root &&
			SpringArm.GetAttachParent() == Root &&
			Camera.GetAttachParent() == SpringArm &&
			Light.GetAttachParent() == Root &&
			Arrow.GetAttachParent() == Root &&
			ScriptScene.GetAttachParent() == Root;

		NonSceneComponentsValid =
			Logic.GetOwner() == this &&
			Logic.LogicMarker == 7;

		ScriptComponentsValid =
			ScriptScene.GetOwner() == this &&
			ScriptScene.SceneMarker == 5;
	}

	/*
	 * Observe that a locally constructed actor has not recorded any permutation
	 * outcomes.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (AllComponentsCreated)
		{
			return false;
		}
		if (AttachmentPermutationValid)
		{
			return false;
		}
		if (NonSceneComponentsValid)
		{
			return false;
		}
		return !ScriptComponentsValid;
	}

	// Observe the zero boundary of LogicMarker.
	UFUNCTION()
	int LogicMarkerZeroBoundary()
	{
		if (Logic is null)
		{
			throw("UClassDefaultComponentSpecifierPermutationMatrix setup: required Logic component is null");
		}
		Logic.LogicMarker = 0;
		return Logic.LogicMarker;
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultComponentPermutationsActor Second)
	{
		if (Second is null)
		{
			throw("UClassDefaultComponentSpecifierPermutationMatrix setup: required Second is null");
		}
		bool Saved = Second.AllComponentsCreated;
		AllComponentsCreated = false;
		return Second.AllComponentsCreated == Saved;
	}
}
/** @end */

/**
 * @begin u-class-default-component-tree-and-reference-surface
 * @summary A default-component tree plus object and class references. C++ checks after BeginPlay that RootValid, ChildAttached, GrandchildAttached, GrandchildReadable, LogicValid, ObjectReferenceValid, ActorReferenceValid.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassReferenceObject : UObject
{
	UPROPERTY()
	int ObjectValue = 31;

	// Read the stored object value.
	UFUNCTION()
	int ReadValue()
	{
		return ObjectValue;
	}
}

UCLASS()
class UCoverageUClassReferenceComponent : UActorComponent
{
	UPROPERTY()
	int ComponentValue = 41;

	// Multiply the stored component value by a factor.
	UFUNCTION()
	int Multiply(int Factor)
	{
		return ComponentValue * Factor;
	}
}

UCLASS()
class UCoverageUClassReferenceSceneComponent : USceneComponent
{
	UPROPERTY()
	int SceneValue = 53;

	// Read the stored scene value.
	UFUNCTION()
	int ReadSceneValue()
	{
		return SceneValue;
	}
}

UCLASS()
class ACoverageUClassReferenceActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="CoverageSocket")
	USceneComponent Child;

	UPROPERTY(DefaultComponent, Attach=Child, ShowOnActor, EditAnywhere, BlueprintReadOnly)
	UCoverageUClassReferenceSceneComponent VisibleGrandchild;

	UPROPERTY(DefaultComponent)
	UCoverageUClassReferenceComponent Logic;

	UPROPERTY()
	UCoverageUClassReferenceObject MemberObject;

	UPROPERTY()
	AActor ActorRef;

	UPROPERTY()
	UCoverageUClassReferenceComponent ComponentRef;

	UPROPERTY()
	TSubclassOf<AActor> ActorClass;

	UPROPERTY()
	bool RootValid = false;

	UPROPERTY()
	bool ChildAttached = false;

	UPROPERTY()
	bool GrandchildAttached = false;

	UPROPERTY()
	bool GrandchildReadable = false;

	UPROPERTY()
	bool LogicValid = false;

	UPROPERTY()
	bool ObjectReferenceValid = false;

	UPROPERTY()
	bool ActorReferenceValid = false;

	UPROPERTY()
	bool ComponentReferenceValid = false;

	UPROPERTY()
	bool ClassReferenceValid = false;

	/*
	 * WorldStory: BeginPlay wires object, actor, component and class references,
	 * then records the tree and reference flags.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MemberObject = Cast<UCoverageUClassReferenceObject>(
			NewObject(this, UCoverageUClassReferenceObject::StaticClass(), n"CoverageUClassReferenceObject"));
		ActorRef = this;
		ComponentRef = Logic;
		ActorClass = ACoverageUClassReferenceActor::StaticClass();

		RootValid = Root != nullptr && Root.GetOwner() == this;
		ChildAttached = Child != nullptr && Root != nullptr &&
			Child.GetAttachParent() == Root &&
			Child.GetAttachSocketName() == n"CoverageSocket";
		GrandchildAttached = VisibleGrandchild != nullptr && Child != nullptr &&
			VisibleGrandchild.GetAttachParent() == Child;
		GrandchildReadable = VisibleGrandchild != nullptr &&
			VisibleGrandchild.GetOwner() == this &&
			VisibleGrandchild.ReadSceneValue() == 53;
		LogicValid = Logic != nullptr &&
			Logic.GetOwner() == this &&
			Logic.ComponentValue == 41;
		ObjectReferenceValid = MemberObject != nullptr &&
			MemberObject.GetOuter() == this &&
			MemberObject.ReadValue() == 31;
		ActorReferenceValid = ActorRef == this;
		ComponentReferenceValid = ComponentRef == Logic &&
			ComponentRef.Multiply(2) == 82;
		ClassReferenceValid = ActorClass.Get() == ACoverageUClassReferenceActor::StaticClass() &&
			ActorClass.IsChildOf(AActor::StaticClass());
	}

	/*
	 * Observe that a locally constructed actor has no MemberObject and has not
	 * recorded ObjectReferenceValid.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (MemberObject != nullptr)
		{
			return false;
		}
		return !ObjectReferenceValid;
	}

	// Observe the zero boundary of Logic.Multiply.
	UFUNCTION()
	int MultiplyZeroBoundary()
	{
		if (Logic is null)
		{
			throw("UClassDefaultComponentTreeAndReferenceSurface setup: required Logic component is null");
		}
		return Logic.Multiply(0);
	}

	// Observe that writing this actor leaves a second actor's flags untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassReferenceActor Second)
	{
		if (Second is null)
		{
			throw("UClassDefaultComponentTreeAndReferenceSurface setup: required Second is null");
		}
		bool Saved = Second.RootValid;
		RootValid = false;
		return Second.RootValid == Saved;
	}
}
/** @end */
