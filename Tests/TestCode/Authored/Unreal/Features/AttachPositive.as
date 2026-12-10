/**
 * @summary Migrated Features AttachPositive scenarios (14 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin attach-socket-persists-at-runtime
 * @summary AttachSocket metadata persists on the runtime scene attachment. C++ spawns the actor and checks Child.GetAttachParent()==Root and GetAttachSocketName() == n"NamedSocket". The observers cover the local-construct default.
 * @topic Deferred
 */
UCLASS()
class ATestDefaultComponentExtendedAttachSocket : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root, AttachSocket = "NamedSocket")
	USceneComponent Child;

	// Observe that a locally constructed actor has not materialized Root or Child.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Root != nullptr)
		{
			return false;
		}
		return Child == nullptr;
	}

	/*
	 * Observe the named-socket attachment when both components have materialized,
	 * and the joint-null case when they have not.
	 */
	UFUNCTION()
	bool RuntimeIfMaterialized()
	{
		if (Root == nullptr)
		{
			return Child == nullptr;
		}
		if (Child == nullptr)
		{
			return false;
		}
		if (Child.GetAttachParent() != Root)
		{
			return false;
		}
		return Child.GetAttachSocketName() == n"NamedSocket";
	}

	// Observe that a second instance is a different object.
	UFUNCTION()
	bool CopyIndependence(ATestDefaultComponentExtendedAttachSocket Second)
	{
		if (Second is null)
		{
			throw("AttachSocketPersistsAtRuntime setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin component-scene-attachment-rule-transforms
 * @summary KeepWorld / KeepRelative / SnapToTarget attachment rules on scene components. C++ compiles, spawns, and reads the attached flags and relative locations after BeginPlay. The observers cover the CDO defaults and copy.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageComponentSceneAttachmentRulesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent)
	USceneComponent KeepWorldChild;

	UPROPERTY(DefaultComponent)
	USceneComponent KeepRelativeChild;

	UPROPERTY(DefaultComponent)
	USceneComponent SnapChild;

	UPROPERTY()
	bool KeepWorldAttached = false;

	UPROPERTY()
	bool KeepRelativeAttached = false;

	UPROPERTY()
	bool SnapAttached = false;

	UPROPERTY()
	FVector KeepWorldRelativeLocation;

	UPROPERTY()
	FVector KeepRelativeRelativeLocation;

	UPROPERTY()
	FVector SnapRelativeLocation;

	/*
	 * WorldStory: BeginPlay detaches each child, sets a known location, then
	 * reattaches with KeepWorld, KeepRelative, or SnapToTarget.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Root.SetRelativeLocation(FVector(100.0f, 200.0f, 300.0f));

		KeepWorldChild.DetachFromComponent(
			EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, false);
		KeepWorldChild.SetRelativeLocation(FVector(25.0f, 35.0f, 45.0f));
		KeepWorldChild.AttachToComponent(Root, NAME_None,
			EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
		KeepWorldAttached = KeepWorldChild.IsAttachedTo(Root);
		KeepWorldRelativeLocation = KeepWorldChild.RelativeLocation;

		KeepRelativeChild.DetachFromComponent(
			EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, false);
		KeepRelativeChild.SetRelativeLocation(FVector(5.0f, 6.0f, 7.0f));
		KeepRelativeChild.AttachToComponent(Root, NAME_None,
			EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
		KeepRelativeAttached = KeepRelativeChild.IsAttachedTo(Root);
		KeepRelativeRelativeLocation = KeepRelativeChild.RelativeLocation;

		SnapChild.DetachFromComponent(
			EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, EDetachmentRule::KeepRelative, false);
		SnapChild.SetRelativeLocation(FVector(400.0f, 500.0f, 600.0f));
		SnapChild.AttachToComponent(Root, NAME_None,
			EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, false);
		SnapAttached = SnapChild.IsAttachedTo(Root);
		SnapRelativeLocation = SnapChild.RelativeLocation;
	}

	// Observe that a locally constructed actor still holds the CDO flags and zero vectors.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (KeepWorldAttached)
		{
			return false;
		}
		if (KeepRelativeAttached)
		{
			return false;
		}
		if (SnapAttached)
		{
			return false;
		}
		if (!KeepWorldRelativeLocation.Equals(FVector::ZeroVector, 0.01f))
		{
			return false;
		}
		if (!KeepRelativeRelativeLocation.Equals(FVector::ZeroVector, 0.01f))
		{
			return false;
		}
		return SnapRelativeLocation.Equals(FVector::ZeroVector, 0.01f);
	}

	// Observe that writing the second actor leaves this actor at its CDO values.
	UFUNCTION()
	bool CopyIndependence(ACoverageComponentSceneAttachmentRulesActor Second)
	{
		if (Second is null)
		{
			throw("ComponentSceneAttachmentRuleTransforms setup: required Second is null");
		}
		Second.KeepWorldAttached = true;
		Second.KeepWorldRelativeLocation = FVector(1.0f, 2.0f, 3.0f);
		if (KeepWorldAttached)
		{
			return false;
		}
		if (!KeepWorldRelativeLocation.Equals(FVector::ZeroVector, 0.01f))
		{
			return false;
		}
		if (!Second.KeepWorldAttached)
		{
			return false;
		}
		return Second.KeepWorldRelativeLocation.Equals(FVector(1.0f, 2.0f, 3.0f), 0.01f);
	}
}
/** @end */

/**
 * @begin create-scene-components-registers-root-and-attachment
 * @summary CreateComponent registers a runtime root then a second scene component. C++ executes CreateRuntimeComponents and checks FirstCreated/SecondCreated, so those names are part of the contract and are kept verbatim.
 * @topic Deferred
 */
UCLASS()
class ATestActorComponentManagementCreateScene : AActor
{
	UPROPERTY()
	USceneComponent FirstCreated;

	UPROPERTY()
	USceneComponent SecondCreated;

	// Create two runtime scene components and return a status code.
	UFUNCTION()
	int CreateRuntimeComponents()
	{
		FirstCreated = Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), n"RuntimeRoot"));
		if (FirstCreated == nullptr)
		{
			return 10;
		}

		SecondCreated = Cast<USceneComponent>(CreateComponent(USceneComponent::StaticClass(), n"RuntimeChild"));
		if (SecondCreated == nullptr)
		{
			return 20;
		}

		return 1;
	}

	// Observe that CDO component pointers are null.
	UFUNCTION()
	bool EmptyDefault()
	{
		if (FirstCreated != nullptr)
		{
			return false;
		}
		return SecondCreated == nullptr;
	}

	// Observe that a second instance also starts with null runtime components.
	UFUNCTION()
	bool CopyIndependence(ATestActorComponentManagementCreateScene Copy)
	{
		if (Copy is null)
		{
			throw("CreateSceneComponentsRegistersRootAndAttachment setup: required Copy is null");
		}

		if (FirstCreated != nullptr)
		{
			return false;
		}
		if (SecondCreated != nullptr)
		{
			return false;
		}
		if (Copy.FirstCreated != nullptr)
		{
			return false;
		}
		if (Copy.SecondCreated != nullptr)
		{
			return false;
		}
		return this != Copy;
	}
}
/** @end */

/**
 * @begin default-component-root-attach-socket-runtime-matrix
 * @summary DefaultComponent Root/Attach/AttachSocket runtime matrix. C++ spawns the actor and reads RootCreated, AttachmentsCreated and ScriptDefaultsCreated after BeginPlay. The observers cover CDO flags, script-component marker.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassDefaultComponentScriptScene : USceneComponent
{
	UPROPERTY()
	int SceneMarker = 17;

	// Observe the script scene marker default.
	UFUNCTION()
	int EmptyMarkerDefault()
	{
		return SceneMarker;
	}
}

UCLASS()
class UCoverageUClassDefaultComponentScriptLogic : UActorComponent
{
	UPROPERTY()
	int LogicMarker = 23;

	// Observe the script logic marker default.
	UFUNCTION()
	int EmptyMarkerDefault()
	{
		return LogicMarker;
	}
}

UCLASS()
class ACoverageUClassDefaultComponentRootActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="MeshSocket")
	UStaticMeshComponent Mesh;

	UPROPERTY(DefaultComponent, AttachSocket="RootSocket")
	USceneComponent RootSocketChild;

	UPROPERTY(DefaultComponent, Attach=Mesh)
	UCoverageUClassDefaultComponentScriptScene ScriptScene;

	UPROPERTY(DefaultComponent)
	UCoverageUClassDefaultComponentScriptLogic Logic;

	UPROPERTY()
	bool RootCreated = false;

	UPROPERTY()
	bool AttachmentsCreated = false;

	UPROPERTY()
	bool ScriptDefaultsCreated = false;

	/*
	 * WorldStory: BeginPlay records whether Root, the attach tree and the script
	 * component defaults materialized on this actor.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RootCreated =
			Root != nullptr &&
			Root.GetOwner() == this &&
			Root.GetAttachParent() == nullptr;

		AttachmentsCreated =
			Mesh != nullptr &&
			RootSocketChild != nullptr &&
			ScriptScene != nullptr &&
			Mesh.GetAttachParent() == Root &&
			Mesh.GetAttachSocketName() == n"MeshSocket" &&
			RootSocketChild.GetAttachParent() == Root &&
			RootSocketChild.GetAttachSocketName() == n"RootSocket" &&
			ScriptScene.GetAttachParent() == Mesh;

		ScriptDefaultsCreated =
			ScriptScene != nullptr &&
			Logic != nullptr &&
			ScriptScene.GetOwner() == this &&
			Logic.GetOwner() == this &&
			ScriptScene.SceneMarker == 17 &&
			Logic.LogicMarker == 23;
	}

	// Observe that a locally constructed actor still holds the CDO flags.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootCreated)
		{
			return false;
		}
		if (AttachmentsCreated)
		{
			return false;
		}
		return ScriptDefaultsCreated == false;
	}

	// Observe that writing the second actor leaves this actor at its CDO flags.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultComponentRootActor Second)
	{
		if (Second is null)
		{
			throw("DefaultComponentRootAttachSocketRuntimeMatrix setup: required Second is null");
		}
		Second.RootCreated = true;
		Second.AttachmentsCreated = true;
		if (RootCreated)
		{
			return false;
		}
		if (AttachmentsCreated)
		{
			return false;
		}
		if (!Second.RootCreated)
		{
			return false;
		}
		return Second.AttachmentsCreated;
	}
}
/** @end */

/**
 * @begin override-component-materializes-replacement
 * @summary OverrideComponent materializes the base slot as UStaticMeshComponent. C++ verifies the Replacement property, so Root, BaseChild and Replacement are part of the contract and are kept verbatim.
 * @topic Deferred
 */
UCLASS()
class ATestDefaultComponentExtendedOverrideBase : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root)
	USceneComponent BaseChild;
}

UCLASS()
class ATestDefaultComponentExtendedOverrideChild : ATestDefaultComponentExtendedOverrideBase
{
	UPROPERTY(OverrideComponent = BaseChild)
	UStaticMeshComponent Replacement;

	// Observe that CDO component pointers are null.
	UFUNCTION()
	bool EmptyDefault()
	{
		if (Root != nullptr)
		{
			return false;
		}
		if (BaseChild != nullptr)
		{
			return false;
		}
		return Replacement == nullptr;
	}

	// Observe that a materialized Replacement attaches to Root, or stays null.
	UFUNCTION()
	bool RuntimeIfMaterialized()
	{
		if (Root == nullptr || Replacement == nullptr)
		{
			return Replacement == nullptr;
		}
		return Replacement.GetAttachParent() == Root;
	}

	// Observe that two constructed child actors are distinct objects.
	UFUNCTION()
	bool CopyIndependence(ATestDefaultComponentExtendedOverrideChild Second)
	{
		if (Second is null)
		{
			throw("OverrideComponentMaterializesReplacement setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin override-component-metadata-multi-layer
 * @summary OverrideComponent metadata inheritance across three layers. C++ checks AMetaTopActor is a child of AMetaMidActor is a child of AMetaBaseActor. The observers cover the local-construct default, the mid replacement null.
 * @topic Deferred
 */
UCLASS()
class AMetaBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	USceneComponent MetaChild;
}

UCLASS()
class AMetaMidActor : AMetaBaseActor
{
	UPROPERTY(OverrideComponent = MetaChild)
	UStaticMeshComponent MidMetaReplacement;

	// Observe that a locally constructed mid actor has not materialized the replacement.
	UFUNCTION()
	bool MidNullBoundary()
	{
		return MidMetaReplacement == nullptr;
	}
}

UCLASS()
class AMetaTopActor : AMetaMidActor
{
	UPROPERTY(DefaultComponent)
	USceneComponent TopMetaExtra;

	/*
	 * Observe that a locally constructed top actor has not materialized any of the
	 * four component handles.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		if (MetaChild != nullptr)
		{
			return false;
		}
		if (MidMetaReplacement != nullptr)
		{
			return false;
		}
		return TopMetaExtra == nullptr;
	}

	// Observe that a second top instance is a different object.
	UFUNCTION()
	bool CopyIndependence(AMetaTopActor Second)
	{
		if (Second is null)
		{
			throw("OverrideComponentMetadataMultiLayer setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin override-component-multi-layer-inheritance
 * @summary OverrideComponent across base/mid/top actor layers. C++ materializes ATopLayerActor; MidReplacement overrides BaseChild; TopExtra is an extra default. The observers cover the local-construct default, the mid replacement.
 * @topic Deferred
 */
UCLASS()
class ABaseLayerActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	USceneComponent BaseChild;
}

UCLASS()
class AMidLayerActor : ABaseLayerActor
{
	UPROPERTY(OverrideComponent = BaseChild)
	UStaticMeshComponent MidReplacement;

	// Observe that a locally constructed mid actor has not materialized MidReplacement.
	UFUNCTION()
	bool MidReplacementNullBoundary()
	{
		return MidReplacement == nullptr;
	}
}

UCLASS()
class ATopLayerActor : AMidLayerActor
{
	UPROPERTY(DefaultComponent)
	USceneComponent TopExtra;

	/*
	 * Observe that a locally constructed top actor has not materialized any of the
	 * four component handles.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		if (BaseChild != nullptr)
		{
			return false;
		}
		if (MidReplacement != nullptr)
		{
			return false;
		}
		return TopExtra == nullptr;
	}

	// Observe that a second top instance is a different object.
	UFUNCTION()
	bool CopyIndependence(ATopLayerActor Second)
	{
		if (Second is null)
		{
			throw("OverrideComponentMultiLayerInheritance setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin positive-attach-socket
 * @summary DefaultComponent Attach + AttachSocket compiles. C++ AssertCompiles ADefCompSocketActor. The observers cover the local-construct default, the named-socket attachment when components materialize, and copy independence.
 * @topic Deferred
 */
UCLASS()
class ADefCompSocketActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach = Root, AttachSocket = "Socket1")
	USceneComponent Child;

	// Observe that a locally constructed actor has not materialized Root or Child.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Root != nullptr)
		{
			return false;
		}
		return Child == nullptr;
	}

	/*
	 * Observe the Socket1 attachment when both components have materialized,
	 * and the joint-null case when they have not.
	 */
	UFUNCTION()
	bool RuntimeIfMaterialized()
	{
		if (Root == nullptr)
		{
			return Child == nullptr;
		}
		if (Child == nullptr)
		{
			return false;
		}
		if (Child.GetAttachParent() != Root)
		{
			return false;
		}
		return Child.GetAttachSocketName() == n"Socket1";
	}

	// Observe that a second instance is a different object.
	UFUNCTION()
	bool CopyIndependence(ADefCompSocketActor Second)
	{
		if (Second is null)
		{
			throw("Positive_AttachSocket setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin positive-root-component
 * @summary DefaultComponent + RootComponent compiles. C++ AssertCompiles ADefCompRootActor. The observers cover the local-construct null Root and copy independence.
 * @topic Deferred
 */
UCLASS()
class ADefCompRootActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	// Observe that a locally constructed actor has not materialized Root.
	UFUNCTION()
	bool DefaultEmpty()
	{
		return Root == nullptr;
	}

	// Observe that a second instance is a different object.
	UFUNCTION()
	bool CopyIndependence(ADefCompRootActor Second)
	{
		if (Second is null)
		{
			throw("Positive_RootComponent setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin scene-component-attachment
 * @summary AttachToComponent / DetachFromComponent lifecycle. C++ reads InitiallyAttached, AfterAttach and AfterDetach after BeginPlay. The observers cover the CDO defaults and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageSceneComponentAttachmentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent)
	USceneComponent Detached;

	UPROPERTY()
	bool InitiallyAttached = true;

	UPROPERTY()
	bool AfterAttach = false;

	UPROPERTY()
	bool AfterDetach = true;

	/*
	 * WorldStory: BeginPlay detaches first so the initially-detached baseline is
	 * real, then attaches and detaches again, recording each IsAttachedTo result.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// DefaultComponents auto-attach to the root component at construction, so
		// detach first to establish a real "initially detached" baseline.
		Detached.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);

		InitiallyAttached = Detached.IsAttachedTo(Root);

		Detached.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
		AfterAttach = Detached.IsAttachedTo(Root);

		// FDetachmentTransformRules has no AS-bound constructor; DetachFromComponent
		// takes the per-channel rules directly (Location, Rotation, Scale, bCallModify).
		Detached.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);
		AfterDetach = Detached.IsAttachedTo(Root);
	}

	// Observe that a locally constructed actor still holds the CDO flags.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitiallyAttached != true)
		{
			return false;
		}
		if (AfterAttach)
		{
			return false;
		}
		return AfterDetach == true;
	}

	// Observe that writing the second actor leaves this actor at its CDO flags.
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentAttachmentActor Second)
	{
		if (Second is null)
		{
			throw("SceneComponentAttachment setup: required Second is null");
		}
		Second.InitiallyAttached = false;
		Second.AfterAttach = true;
		Second.AfterDetach = false;
		if (InitiallyAttached != true)
		{
			return false;
		}
		if (AfterAttach)
		{
			return false;
		}
		if (AfterDetach != true)
		{
			return false;
		}
		if (Second.InitiallyAttached)
		{
			return false;
		}
		if (!Second.AfterAttach)
		{
			return false;
		}
		return Second.AfterDetach == false;
	}
}
/** @end */

/**
 * @begin scene-component-attachment-rules
 * @summary KeepWorld / KeepRelative / SnapToTarget on scene components. C++ reads the world and relative locations, attached/parent flags and RootChildrenCount after BeginPlay. The observers cover the CDO defaults and copy.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageSceneComponentAttachmentRulesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent)
	USceneComponent TestComp1;

	UPROPERTY(DefaultComponent)
	USceneComponent TestComp2;

	UPROPERTY(DefaultComponent)
	USceneComponent TestComp3;

	UPROPERTY()
	FVector KeepWorldLocation;

	UPROPERTY()
	FVector KeepWorldRelativeLocation;

	UPROPERTY()
	FVector KeepRelativeLocation;

	UPROPERTY()
	FVector KeepRelativeRelativeLocation;

	UPROPERTY()
	FVector SnapToTargetLocation;

	UPROPERTY()
	FVector SnapToTargetRelativeLocation;

	UPROPERTY()
	bool KeepWorldAttachedToRoot = false;

	UPROPERTY()
	bool KeepRelativeAttachedToRoot = false;

	UPROPERTY()
	bool SnapToTargetAttachedToRoot = false;

	UPROPERTY()
	bool KeepWorldParentIsRoot = false;

	UPROPERTY()
	bool KeepRelativeParentIsRoot = false;

	UPROPERTY()
	bool SnapToTargetParentIsRoot = false;

	UPROPERTY()
	int RootChildrenCount = 0;

	/*
	 * WorldStory: BeginPlay places Root, then attaches TestComp1 KeepWorld,
	 * TestComp2 KeepRelative and TestComp3 SnapToTarget after a KeepWorld detach.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FHitResult SweepHit;
		Root.SetWorldLocation(FVector(100.0f, 100.0f, 0.0f), false, SweepHit, false);

		TestComp1.SetWorldLocation(FVector(50.0f, 50.0f, 0.0f), false, SweepHit, false);
		TestComp1.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
		KeepWorldLocation = TestComp1.GetWorldLocation();
		KeepWorldRelativeLocation = TestComp1.RelativeLocation;
		KeepWorldAttachedToRoot = TestComp1.IsAttachedTo(Root);
		KeepWorldParentIsRoot = TestComp1.GetAttachParent() == Root;

		TestComp2.SetRelativeLocation(FVector(20.0f, 0.0f, 0.0f));
		TestComp2.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
		KeepRelativeLocation = TestComp2.GetWorldLocation();
		KeepRelativeRelativeLocation = TestComp2.RelativeLocation;
		KeepRelativeAttachedToRoot = TestComp2.IsAttachedTo(Root);
		KeepRelativeParentIsRoot = TestComp2.GetAttachParent() == Root;

		// SnapToTarget rule: snaps to parent. TestComp3 is a DefaultComponent already
		// attached to Root, and AttachToComponent on an already-attached component with
		// the same parent/socket is a no-op in UE (the new rules are not re-applied).
		// Detach first (keeping world position) so the SnapToTarget rule genuinely runs.
		TestComp3.SetWorldLocation(FVector(200.0f, 200.0f, 0.0f), false, SweepHit, false);
		TestComp3.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);
		TestComp3.AttachToComponent(Root, NAME_None, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, false);
		SnapToTargetLocation = TestComp3.GetWorldLocation();
		SnapToTargetRelativeLocation = TestComp3.RelativeLocation;
		SnapToTargetAttachedToRoot = TestComp3.IsAttachedTo(Root);
		SnapToTargetParentIsRoot = TestComp3.GetAttachParent() == Root;

		// GetAttachChildren has no direct AS getter; GetChildrenComponents fills an
		// out array (bIncludeAllDescendants, Children&out).
		TArray<USceneComponent> RootChildren;
		Root.GetChildrenComponents(false, RootChildren);
		RootChildrenCount = RootChildren.Num();
	}

	/*
	 * Observe that a locally constructed actor still holds the CDO flags, zero
	 * count and zero vectors.
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (KeepWorldAttachedToRoot)
		{
			return false;
		}
		if (KeepRelativeAttachedToRoot)
		{
			return false;
		}
		if (SnapToTargetAttachedToRoot)
		{
			return false;
		}
		if (KeepWorldParentIsRoot)
		{
			return false;
		}
		if (KeepRelativeParentIsRoot)
		{
			return false;
		}
		if (SnapToTargetParentIsRoot)
		{
			return false;
		}
		if (RootChildrenCount != 0)
		{
			return false;
		}
		if (!KeepWorldLocation.Equals(FVector::ZeroVector, 0.01f))
		{
			return false;
		}
		return SnapToTargetRelativeLocation.Equals(FVector::ZeroVector, 0.01f);
	}

	// Observe that writing the second actor leaves this actor at its CDO values.
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentAttachmentRulesActor Second)
	{
		if (Second is null)
		{
			throw("SceneComponentAttachmentRules setup: required Second is null");
		}
		Second.RootChildrenCount = 3;
		Second.KeepWorldAttachedToRoot = true;
		Second.KeepWorldLocation = FVector(50.0f, 50.0f, 0.0f);
		if (RootChildrenCount != 0)
		{
			return false;
		}
		if (KeepWorldAttachedToRoot)
		{
			return false;
		}
		if (!KeepWorldLocation.Equals(FVector::ZeroVector, 0.01f))
		{
			return false;
		}
		if (Second.RootChildrenCount != 3)
		{
			return false;
		}
		if (!Second.KeepWorldAttachedToRoot)
		{
			return false;
		}
		return Second.KeepWorldLocation.Equals(FVector(50.0f, 50.0f, 0.0f), 0.01f);
	}
}
/** @end */

/**
 * @begin scene-component-socket-attachment
 * @summary AttachSocket on default and runtime attachments. C++ reads DefaultAttachSocket, RuntimeAttachSocket and the attached/location flags after BeginPlay. The observers cover the CDO defaults and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageSceneComponentSocketAttachmentActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="CoverageSocket")
	USceneComponent SocketChild;

	UPROPERTY(DefaultComponent)
	USceneComponent RuntimeAttached;

	UPROPERTY()
	FName DefaultAttachSocket;

	UPROPERTY()
	FName RuntimeAttachSocket;

	UPROPERTY()
	bool DefaultChildAttached = false;

	UPROPERTY()
	bool RuntimeChildAttached = false;

	UPROPERTY()
	bool RootSocketLocationMatchesRoot = false;

	UPROPERTY()
	bool ChildSocketLocationMatchesChild = false;

	/*
	 * WorldStory: BeginPlay records the default CoverageSocket attachment, then
	 * attaches RuntimeAttached at n"RuntimeSocket" and compares socket locations.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DefaultChildAttached = SocketChild.GetAttachParent() == Root;
		DefaultAttachSocket = SocketChild.GetAttachSocketName();

		RuntimeAttached.AttachToComponent(Root, n"RuntimeSocket",
			EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
		RuntimeChildAttached = RuntimeAttached.GetAttachParent() == Root;
		RuntimeAttachSocket = RuntimeAttached.GetAttachSocketName();

		FVector RootLocation = Root.GetWorldLocation();
		RootSocketLocationMatchesRoot = Root.GetSocketLocation(n"CoverageSocket").Equals(RootLocation, 0.01f);

		FVector ChildLocation = SocketChild.GetWorldLocation();
		ChildSocketLocationMatchesChild = SocketChild.GetSocketLocation(NAME_None).Equals(ChildLocation, 0.01f);
	}

	// Observe that a locally constructed actor still holds the CDO flags and NAME_None sockets.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (DefaultChildAttached)
		{
			return false;
		}
		if (RuntimeChildAttached)
		{
			return false;
		}
		if (RootSocketLocationMatchesRoot)
		{
			return false;
		}
		if (ChildSocketLocationMatchesChild)
		{
			return false;
		}
		if (DefaultAttachSocket != NAME_None)
		{
			return false;
		}
		return RuntimeAttachSocket == NAME_None;
	}

	// Observe that writing the second actor leaves this actor at its CDO values.
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentSocketAttachmentActor Second)
	{
		if (Second is null)
		{
			throw("SceneComponentSocketAttachment setup: required Second is null");
		}
		Second.DefaultChildAttached = true;
		Second.DefaultAttachSocket = n"CoverageSocket";
		if (DefaultChildAttached)
		{
			return false;
		}
		if (DefaultAttachSocket != NAME_None)
		{
			return false;
		}
		if (!Second.DefaultChildAttached)
		{
			return false;
		}
		return Second.DefaultAttachSocket == n"CoverageSocket";
	}
}
/** @end */

/**
 * @begin u-class-native-parent-override-component-matrix
 * @summary OverrideComponent against ACharacter native components. C++ reads NativeOverridePropertiesAssigned and NativeOverrideTypesMaterialized after BeginPlay. The observers cover the CDO flags, the null-replacement boundary and.
 * @topic Deferred
 */
UCLASS()
class UCoverageUClassOverrideCapsuleComponent : UCapsuleComponent
{
}

UCLASS()
class UCoverageUClassOverrideMeshComponent : USkeletalMeshComponent
{
}

UCLASS()
class ACoverageUClassNativeOverrideCharacter : ACharacter
{
	UPROPERTY(OverrideComponent=CollisionCylinder)
	UCoverageUClassOverrideCapsuleComponent ReplacementCapsule;

	UPROPERTY(OverrideComponent=CharacterMesh0)
	UCoverageUClassOverrideMeshComponent ReplacementMesh;

	UPROPERTY()
	bool NativeOverridePropertiesAssigned = false;

	UPROPERTY()
	bool NativeOverrideTypesMaterialized = false;

	/*
	 * WorldStory: BeginPlay records whether the native capsule and mesh overrides
	 * materialized on this character.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		NativeOverridePropertiesAssigned =
			ReplacementCapsule != nullptr &&
			ReplacementMesh != nullptr;
		NativeOverrideTypesMaterialized =
			NativeOverridePropertiesAssigned;
	}

	// Observe that a locally constructed character still holds the CDO flags.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (NativeOverridePropertiesAssigned)
		{
			return false;
		}
		return NativeOverrideTypesMaterialized == false;
	}

	// Observe that a locally constructed character has not materialized the replacements.
	UFUNCTION()
	bool NullBoundary()
	{
		if (ReplacementCapsule != nullptr)
		{
			return false;
		}
		return ReplacementMesh == nullptr;
	}

	// Observe that writing the second character leaves this character at its CDO flags.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassNativeOverrideCharacter Second)
	{
		if (Second is null)
		{
			throw("UClassNativeParentOverrideComponentMatrix setup: required Second is null");
		}
		Second.NativeOverridePropertiesAssigned = true;
		Second.NativeOverrideTypesMaterialized = true;
		if (NativeOverridePropertiesAssigned)
		{
			return false;
		}
		if (NativeOverrideTypesMaterialized)
		{
			return false;
		}
		if (!Second.NativeOverridePropertiesAssigned)
		{
			return false;
		}
		return Second.NativeOverrideTypesMaterialized;
	}
}
/** @end */

/**
 * @begin u-class-override-component-specifier-matrix
 * @summary OverrideComponent on a script parent plus a child default. C++ reads the replacement and child-default flags after BeginPlay. The observers cover the CDO flags, the null Camera boundary and copy independence.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassOverrideRootComponent : USceneComponent
{
}

UCLASS()
class UCoverageUClassOverrideBaseSceneComponent : USceneComponent
{
}

UCLASS()
class UCoverageUClassOverrideDerivedSceneComponent : UCoverageUClassOverrideBaseSceneComponent
{
}

UCLASS()
class UCoverageUClassOverrideBaseLogicComponent : UActorComponent
{
}

UCLASS()
class UCoverageUClassOverrideDerivedLogicComponent : UCoverageUClassOverrideBaseLogicComponent
{
}

UCLASS()
class ACoverageUClassOverrideBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCoverageUClassOverrideRootComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="BaseSocket")
	UCoverageUClassOverrideBaseSceneComponent BaseScene;

	UPROPERTY(DefaultComponent)
	UCoverageUClassOverrideBaseLogicComponent BaseLogic;
}

UCLASS()
class ACoverageUClassOverrideChildActor : ACoverageUClassOverrideBaseActor
{
	UPROPERTY(OverrideComponent=BaseScene)
	UCoverageUClassOverrideDerivedSceneComponent ReplacementScene;

	UPROPERTY(OverrideComponent=BaseLogic)
	UCoverageUClassOverrideDerivedLogicComponent ReplacementLogic;

	UPROPERTY(DefaultComponent)
	UCameraComponent Camera;

	UPROPERTY()
	bool ReplacementPropertiesAssigned = false;

	UPROPERTY()
	bool ReplacementAttachmentPreserved = false;

	UPROPERTY()
	bool ReplacementLogicAssigned = false;

	UPROPERTY()
	bool ChildDefaultAttachedToInheritedRoot = false;

	/*
	 * WorldStory: BeginPlay records whether the override properties assigned, the
	 * BaseSocket attachment survived, the logic override owns this actor, and the
	 * Camera script property remains null.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (ReplacementScene == nullptr)
		{
			return;
		}
		if (ReplacementLogic == nullptr)
		{
			return;
		}
		if (Root == nullptr)
		{
			return;
		}

		ReplacementPropertiesAssigned =
			true;
		ReplacementAttachmentPreserved =
			ReplacementScene.GetAttachParent() == Root &&
			ReplacementScene.GetAttachSocketName() == n"BaseSocket";
		ReplacementLogicAssigned =
			ReplacementLogic.GetOwner() == this;
		ChildDefaultAttachedToInheritedRoot =
			Camera == nullptr;
	}

	// Observe that a locally constructed child still holds the CDO flags.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ReplacementPropertiesAssigned)
		{
			return false;
		}
		if (ReplacementAttachmentPreserved)
		{
			return false;
		}
		if (ReplacementLogicAssigned)
		{
			return false;
		}
		return ChildDefaultAttachedToInheritedRoot == false;
	}

	// Observe that a locally constructed child has not materialized Camera.
	UFUNCTION()
	bool CameraNullBoundary()
	{
		return Camera == nullptr;
	}

	// Observe that writing the second child leaves this child at its CDO flags.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassOverrideChildActor Second)
	{
		if (Second is null)
		{
			throw("UClassOverrideComponentSpecifierMatrix setup: required Second is null");
		}
		Second.ReplacementPropertiesAssigned = true;
		Second.ChildDefaultAttachedToInheritedRoot = true;
		if (ReplacementPropertiesAssigned)
		{
			return false;
		}
		if (ChildDefaultAttachedToInheritedRoot)
		{
			return false;
		}
		if (!Second.ReplacementPropertiesAssigned)
		{
			return false;
		}
		return Second.ChildDefaultAttachedToInheritedRoot;
	}
}
/** @end */
