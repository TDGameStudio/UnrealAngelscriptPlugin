/**
 * @version v1
 * @summary Component fixture suite part 6 split from Component.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin scene-component-hierarchy
 * @summary GetAttachParent and GetChildrenComponents across a root with two children and one grandchild. C++ verifies both parent links and both child counts. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSceneComponentHierarchyActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child1;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child2;

	UPROPERTY(DefaultComponent, Attach=Child1)
	USceneComponent GrandChild;

	UPROPERTY()
	bool Child1HasParent = false;

	UPROPERTY()
	bool GrandChildParentIsChild1 = false;

	UPROPERTY()
	int RootChildrenCount = 0;

	UPROPERTY()
	int Child1ChildrenCount = 0;

	/**
	 * WorldStory: BeginPlay walks both attach parents and counts the children at two
	 * levels of the hierarchy.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SceneComponentHierarchy
	 * @Inputs four default-attached scene components
	 * @Return both parent flags true, RootChildrenCount 2, Child1ChildrenCount 1
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		USceneComponent Child1Parent = Child1.GetAttachParent();
		Child1HasParent = (Child1Parent == Root);

		USceneComponent GrandChildParent = GrandChild.GetAttachParent();
		GrandChildParentIsChild1 = (GrandChildParent == Child1);

		TArray<USceneComponent> RootChildren;
		Root.GetChildrenComponents(false, RootChildren);
		RootChildrenCount = RootChildren.Num();

		TArray<USceneComponent> Child1Children;
		Child1.GetChildrenComponents(false, Child1Children);
		Child1ChildrenCount = Child1Children.Num();
	}

	/**
	 * Observe that a locally constructed actor has no counts, no flags and no handles.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentHierarchy
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both flags are clear, both counts are 0 and all four handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (Child1HasParent)
		{
			return false;
		}
		if (GrandChildParentIsChild1)
		{
			return false;
		}
		if (RootChildrenCount != 0)
		{
			return false;
		}
		if (Child1ChildrenCount != 0)
		{
			return false;
		}
		if (Root != nullptr)
		{
			return false;
		}
		if (Child1 != nullptr)
		{
			return false;
		}
		if (Child2 != nullptr)
		{
			return false;
		}
		return GrandChild == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentHierarchy
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the walked state and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentHierarchyActor Second)
	{
		if (Second == nullptr)
		{
			throw("SceneComponentHierarchy setup: required Second is null");
		}
		RootChildrenCount = 2;
		Child1HasParent = true;

		if (RootChildrenCount != 2)
		{
			return false;
		}
		if (!Child1HasParent)
		{
			return false;
		}
		if (Second.RootChildrenCount != 0)
		{
			return false;
		}
		return !Second.Child1HasParent;
	}
}
/** @end */
/**
 * @begin scene-component-relative-transform
 * @summary A child component's relative location and rotation versus the world location it resolves to. C++ verifies all three. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSceneComponentRelativeTransformActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child;

	UPROPERTY()
	FVector ChildRelativeLocation;

	UPROPERTY()
	FRotator ChildRelativeRotation;

	UPROPERTY()
	FVector ChildWorldLocation;

	/**
	 * WorldStory: BeginPlay moves the root to a known position, sets the child's
	 * relative transform, then reads both back along with the resolved world
	 * location.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SceneComponentRelativeTransform
	 * @Inputs a root and an attached child scene component
	 * @Return ChildRelativeLocation (50, 0, 0), ChildRelativeRotation yaw 45, ChildWorldLocation (150, 0, 0)
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Set root to known position
		FHitResult SweepHit;
		Root.SetWorldLocation(FVector(100.0f, 0.0f, 0.0f), false, SweepHit, false);

		// Set child relative transform
		Child.SetRelativeLocation(FVector(50.0f, 0.0f, 0.0f));
		Child.SetRelativeRotation(FRotator(0.0f, 45.0f, 0.0f));

		// Read back
		ChildRelativeLocation = Child.RelativeLocation;
		ChildRelativeRotation = Child.RelativeRotation;
		ChildWorldLocation = Child.GetWorldLocation();
	}

	/**
	 * Observe that a locally constructed actor holds no transform and no components.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentRelativeTransform
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all three transforms are zero and both handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ChildRelativeLocation.X != 0.0f)
		{
			return false;
		}
		if (ChildRelativeRotation.Yaw != 0.0f)
		{
			return false;
		}
		if (ChildWorldLocation.X != 0.0f)
		{
			return false;
		}
		if (Root != nullptr)
		{
			return false;
		}
		return Child == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentRelativeTransform
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the relative location and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentRelativeTransformActor Second)
	{
		if (Second == nullptr)
		{
			throw("SceneComponentRelativeTransform setup: required Second is null");
		}
		ChildRelativeLocation = FVector(50.0f, 0.0f, 0.0f);

		if (ChildRelativeLocation.X != 50.0f)
		{
			return false;
		}
		return Second.ChildRelativeLocation.X == 0.0f;
	}
}
/** @end */
/**
 * @begin scene-component-tags
 * @summary Component tags added to a root and a child scene component, then queried and counted. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this actor and verifies the results by path, so this is a value oracle.
 * @topic Component
 */
UCLASS()
class ACoverageSceneComponentTagsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USceneComponent Child;

	UPROPERTY()
	bool RootHasCoverageTag = false;

	UPROPERTY()
	bool ChildHasCoverageTag = false;

	UPROPERTY()
	bool ChildRejectsMissingTag = false;

	UPROPERTY()
	int RootTagCount = 0;

	UPROPERTY()
	int ChildTagCount = 0;

	/**
	 * WorldStory: BeginPlay tags the root once and the child twice, then queries both
	 * plus a tag that was never added.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SceneComponentTags
	 * @Inputs a root and an attached child scene component
	 * @Return both present tags found, the missing tag rejected, RootTagCount 1, ChildTagCount 2
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Root.ComponentTags.Add(FName("RootCoverageTag"));
		Child.ComponentTags.Add(FName("SceneCoverageTag"));
		Child.ComponentTags.Add(FName("SharedCoverageTag"));

		RootHasCoverageTag = Root.ComponentHasTag(FName("RootCoverageTag"));
		ChildHasCoverageTag = Child.ComponentHasTag(FName("SceneCoverageTag"));
		ChildRejectsMissingTag = !Child.ComponentHasTag(FName("MissingCoverageTag"));
		RootTagCount = Root.ComponentTags.Num();
		ChildTagCount = Child.ComponentTags.Num();
	}

	/**
	 * Observe that a locally constructed actor holds no tags and no components.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentTags
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear, both counts are 0 and both handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (RootHasCoverageTag)
		{
			return false;
		}
		if (ChildHasCoverageTag)
		{
			return false;
		}
		if (ChildRejectsMissingTag)
		{
			return false;
		}
		if (RootTagCount != 0)
		{
			return false;
		}
		if (ChildTagCount != 0)
		{
			return false;
		}
		if (Root != nullptr)
		{
			return false;
		}
		return Child == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentTags
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the tagged state and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentTagsActor Second)
	{
		if (Second == nullptr)
		{
			throw("SceneComponentTags setup: required Second is null");
		}
		RootHasCoverageTag = true;
		ChildTagCount = 2;

		if (!RootHasCoverageTag)
		{
			return false;
		}
		if (ChildTagCount != 2)
		{
			return false;
		}
		if (Second.RootHasCoverageTag)
		{
			return false;
		}
		return Second.ChildTagCount == 0;
	}
}
/** @end */
/**
 * @begin scene-component-world-transform
 * @summary World location, rotation and scale set with explicit sweep arguments, then read back. SetWorldLocation and SetWorldRotation are reflective K2_ binds whose FHitResult& sweep parameter has no script default, so all four.
 * @topic Component
 */
UCLASS()
class ACoverageSceneComponentWorldTransformActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY()
	FVector InitialLocation;

	UPROPERTY()
	FVector NewLocation;

	UPROPERTY()
	FRotator NewRotation;

	UPROPERTY()
	FVector NewScale;

	/**
	 * WorldStory: BeginPlay reads the starting location, writes all three world
	 * transform parts, then reads them back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SceneComponentWorldTransform
	 * @Inputs a default-attached USceneComponent
	 * @Return NewLocation (100, 200, 300), NewRotation (0, 90, 0), NewScale (2, 2, 2)
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitialLocation = Root.GetWorldLocation();

		// Set world transform. SetWorldLocation/SetWorldRotation are reflective
		// K2_ binds with a required FHitResult& sweep param (no AS defaults on
		// out params), so all four arguments must be supplied explicitly.
		FHitResult SweepHit;
		Root.SetWorldLocation(FVector(100.0f, 200.0f, 300.0f), false, SweepHit, false);
		Root.SetWorldRotation(FRotator(0.0f, 90.0f, 0.0f), false, SweepHit, false);
		Root.SetWorldScale3D(FVector(2.0f, 2.0f, 2.0f));

		// Read back
		NewLocation = Root.GetWorldLocation();
		NewRotation = Root.GetWorldRotation();
		// No direct world-scale getter is AS-bound; derive it from the world transform.
		NewScale = Root.GetComponentTransform().GetScale3D();
	}

	/**
	 * Observe that a locally constructed actor holds no transform and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentWorldTransform
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when location, rotation and scale are all zero and Root is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (NewLocation.X != 0.0f)
		{
			return false;
		}
		if (NewLocation.Y != 0.0f)
		{
			return false;
		}
		if (NewLocation.Z != 0.0f)
		{
			return false;
		}
		if (NewRotation.Yaw != 0.0f)
		{
			return false;
		}
		if (NewScale.X != 0.0f)
		{
			return false;
		}
		return Root == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SceneComponentWorldTransform
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the new location and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSceneComponentWorldTransformActor Second)
	{
		if (Second == nullptr)
		{
			throw("SceneComponentWorldTransform setup: required Second is null");
		}
		NewLocation = FVector(100.0f, 200.0f, 300.0f);

		if (NewLocation.X != 100.0f)
		{
			return false;
		}
		if (Second.NewLocation.X != 0.0f)
		{
			return false;
		}
		return Second.NewScale.X == 0.0f;
	}
}
/** @end */
/**
 * @begin special-component-operations
 * @summary Arrow, audio and input components tagged and looked up by class, plus a runtime arrow built with NewObject that is attached, activated, deactivated and destroyed. C++ verifies the flags and the tagged count. The.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialComponentOperationsActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	UArrowComponent Arrow;

	UPROPERTY(DefaultComponent, Attach=Root)
	UAudioComponent Audio;

	UPROPERTY(DefaultComponent)
	UInputComponent Input;

	UPROPERTY()
	UArrowComponent RuntimeArrow;

	UPROPERTY()
	bool FoundAudioByClass = false;

	UPROPERTY()
	int TaggedSpecialComponentCount = 0;

	UPROPERTY()
	bool ArrowHasTag = false;

	UPROPERTY()
	bool AudioOwnerMatched = false;

	UPROPERTY()
	bool InputOwnerMatched = false;

	UPROPERTY()
	bool AudioWorldMatched = false;

	UPROPERTY()
	bool RuntimeArrowCreated = false;

	UPROPERTY()
	bool RuntimeArrowActivated = false;

	UPROPERTY()
	bool RuntimeArrowDeactivated = false;

	UPROPERTY()
	bool RuntimeArrowDestroyed = false;

	/**
	 * WorldStory: BeginPlay tags all three special components, resolves the audio one
	 * by class, counts the tagged components, then walks a runtime arrow through its
	 * whole lifecycle.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SpecialComponentOperations
	 * @Inputs three default components plus a NewObject arrow
	 * @Return all flags true and TaggedSpecialComponentCount == 3
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Arrow != nullptr)
		{
			Arrow.ComponentTags.Add(FName("SpecialCoverage"));
			ArrowHasTag = Arrow.ComponentHasTag(FName("SpecialCoverage"));
		}

		if (Audio != nullptr)
		{
			Audio.ComponentTags.Add(FName("SpecialCoverage"));
			Audio.SetVolumeMultiplier(0.25f);
			Audio.Stop();
			AudioOwnerMatched = Audio.GetOwner() == this;
			AudioWorldMatched = Audio.GetWorld() == GetWorld();
		}

		if (Input != nullptr)
		{
			Input.ComponentTags.Add(FName("SpecialCoverage"));
			InputOwnerMatched = Input.GetOwner() == this;
		}

		FoundAudioByClass = Cast<UAudioComponent>(GetComponentByClass(UAudioComponent::StaticClass())) == Audio;

		TArray<UActorComponent> TaggedComponents = GetComponentsByTag(UActorComponent::StaticClass(), FName("SpecialCoverage"));
		TaggedSpecialComponentCount = TaggedComponents.Num();

		RuntimeArrow = Cast<UArrowComponent>(NewObject(this, UArrowComponent::StaticClass(), FName("RuntimeArrow"), true));
		RuntimeArrowCreated = RuntimeArrow != nullptr;
		if (RuntimeArrow == nullptr)
		{
			return;
		}

		RuntimeArrow.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);

		RuntimeArrow.Activate(true);
		RuntimeArrowActivated = RuntimeArrow.IsActive();

		RuntimeArrow.Deactivate();
		RuntimeArrowDeactivated = !RuntimeArrow.IsActive();

		RuntimeArrow.DestroyComponent();
		RuntimeArrowDestroyed = RuntimeArrow.IsBeingDestroyed();
	}

	/**
	 * Observe that a locally constructed actor has no flags, no count and no components.
	 *
	 * @Kind Observe
	 * @Covers Component.SpecialComponentOperations
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear, the count is 0 and all five handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FoundAudioByClass)
		{
			return false;
		}
		if (TaggedSpecialComponentCount != 0)
		{
			return false;
		}
		if (ArrowHasTag)
		{
			return false;
		}
		if (AudioOwnerMatched)
		{
			return false;
		}
		if (InputOwnerMatched)
		{
			return false;
		}
		if (AudioWorldMatched)
		{
			return false;
		}
		if (RuntimeArrowCreated)
		{
			return false;
		}
		if (RuntimeArrowActivated)
		{
			return false;
		}
		if (RuntimeArrowDeactivated)
		{
			return false;
		}
		if (RuntimeArrowDestroyed)
		{
			return false;
		}
		if (RuntimeArrow != nullptr)
		{
			return false;
		}
		if (Root != nullptr)
		{
			return false;
		}
		if (Arrow != nullptr)
		{
			return false;
		}
		if (Audio != nullptr)
		{
			return false;
		}
		return Input == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SpecialComponentOperations
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the found state and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialComponentOperationsActor Second)
	{
		if (Second == nullptr)
		{
			throw("SpecialComponentOperations setup: required Second is null");
		}
		FoundAudioByClass = true;
		TaggedSpecialComponentCount = 3;

		if (!FoundAudioByClass)
		{
			return false;
		}
		if (TaggedSpecialComponentCount != 3)
		{
			return false;
		}
		if (Second.FoundAudioByClass)
		{
			return false;
		}
		return Second.TaggedSpecialComponentCount == 0;
	}
}
/** @end */
/**
 * @begin sphere-component
 * @summary SetSphereRadius and GetUnscaledSphereRadius on a sphere component. C++ verifies the new radius. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialSphereActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	float InitialRadius = 0.0f;

	UPROPERTY()
	float NewRadius = 0.0f;

	/**
	 * WorldStory: BeginPlay reads the starting radius, resizes the sphere, then reads
	 * it back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SphereComponent
	 * @Inputs a default-attached USphereComponent
	 * @Return NewRadius == 150
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		InitialRadius = SphereComp.GetUnscaledSphereRadius();

		SphereComp.SetSphereRadius(150.0f);

		NewRadius = SphereComp.GetUnscaledSphereRadius();
	}

	/**
	 * Observe that a locally constructed actor has no radii and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.SphereComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both radii are 0 and SphereComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitialRadius != 0.0f)
		{
			return false;
		}
		if (NewRadius != 0.0f)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SphereComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the new radius and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialSphereActor Second)
	{
		if (Second == nullptr)
		{
			throw("SphereComponent setup: required Second is null");
		}
		NewRadius = 150.0f;

		if (NewRadius != 150.0f)
		{
			return false;
		}
		return Second.NewRadius == 0.0f;
	}
}
/** @end */
/**
 * @begin spring-arm-component
 * @summary TargetArmLength and CameraLagSpeed written and read on a spring arm component. C++ verifies both. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialSpringArmActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root)
	USpringArmComponent SpringArmComp;

	UPROPERTY()
	float InitialArmLength = 0.0f;

	UPROPERTY()
	float NewArmLength = 0.0f;

	UPROPERTY()
	float CameraLagSpeed = 0.0f;

	/**
	 * WorldStory: BeginPlay reads the starting arm length, writes both properties,
	 * then reads them back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.SpringArmComponent
	 * @Inputs an attached USpringArmComponent
	 * @Return NewArmLength == 500 and CameraLagSpeed == 8
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (SpringArmComp != nullptr)
		{
			InitialArmLength = SpringArmComp.TargetArmLength;

			SpringArmComp.TargetArmLength = 500.0f;
			SpringArmComp.CameraLagSpeed = 8.0f;

			NewArmLength = SpringArmComp.TargetArmLength;
			CameraLagSpeed = SpringArmComp.CameraLagSpeed;
		}
	}

	/**
	 * Observe that a locally constructed actor has no values and no components.
	 *
	 * @Kind Observe
	 * @Covers Component.SpringArmComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all three values are 0 and both handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitialArmLength != 0.0f)
		{
			return false;
		}
		if (NewArmLength != 0.0f)
		{
			return false;
		}
		if (CameraLagSpeed != 0.0f)
		{
			return false;
		}
		if (SpringArmComp != nullptr)
		{
			return false;
		}
		return Root == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.SpringArmComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both values and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialSpringArmActor Second)
	{
		if (Second == nullptr)
		{
			throw("SpringArmComponent setup: required Second is null");
		}
		NewArmLength = 500.0f;
		CameraLagSpeed = 8.0f;

		if (NewArmLength != 500.0f)
		{
			return false;
		}
		if (CameraLagSpeed != 8.0f)
		{
			return false;
		}
		if (Second.NewArmLength != 0.0f)
		{
			return false;
		}
		return Second.CameraLagSpeed == 0.0f;
	}
}
/** @end */
/**
 * @begin static-mesh-component
 * @summary GetNumMaterials on a static mesh component that has no asset assigned. C++ verifies the count and the native null mesh. The observers cover the declared defaults and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialStaticMeshActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent MeshComp;

	UPROPERTY()
	bool MeshWasNull = true;

	UPROPERTY()
	int MaterialCount = 0;

	/**
	 * WorldStory: BeginPlay reads the material count off a component with no mesh
	 * assigned.
	 *
	 * @Kind WorldStory
	 * @Covers Component.StaticMeshComponent
	 * @Inputs a default-attached UStaticMeshComponent with no asset
	 * @Return MaterialCount == 0
	 * @Boundary no asset assigned
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Get material count
		MaterialCount = MeshComp.GetNumMaterials();
	}

	/**
	 * Observe that a locally constructed actor keeps its declared defaults.
	 *
	 * @Kind Observe
	 * @Covers Component.StaticMeshComponent
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when MeshWasNull is true, the count is 0 and MeshComp is null
	 * @Boundary declared defaults
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (!MeshWasNull)
		{
			return false;
		}
		if (MaterialCount != 0)
		{
			return false;
		}
		return MeshComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.StaticMeshComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flipped and the other keeps its declared defaults
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialStaticMeshActor Second)
	{
		if (Second == nullptr)
		{
			throw("StaticMeshComponent setup: required Second is null");
		}
		MeshWasNull = false;
		MaterialCount = 1;

		if (MeshWasNull)
		{
			return false;
		}
		if (MaterialCount != 1)
		{
			return false;
		}
		if (!Second.MeshWasNull)
		{
			return false;
		}
		return Second.MaterialCount == 0;
	}
}
/** @end */
/**
 * @begin static-typed-accessors-create-get-and-reuse
 * @summary Typed Create, Get and GetOrCreate accessors, where the latter two must return the same object the first one made. C++ runs the entrypoint and expects 1. The observers cover the local-construct default and copy.
 * @topic Component
 */
UCLASS()
class UTestActorComponentManagementTypedScene : USceneComponent
{
}

UCLASS()
class ATestActorComponentManagementTypedAccessors : AActor
{
	UPROPERTY()
	UTestActorComponentManagementTypedScene Created;

	UPROPERTY()
	UTestActorComponentManagementTypedScene Found;

	UPROPERTY()
	UTestActorComponentManagementTypedScene Reused;

	/**
	 * Create a typed component, then resolve it twice more and confirm all three
	 * handles are the same object.
	 *
	 * @Kind Observe
	 * @Covers Component.StaticTypedAccessorsCreateGetAndReuse
	 * @Inputs none
	 * @Return 1 on success; 10, 20 or 30 naming the step that failed
	 */
	UFUNCTION()
	int RunTypedAccessorTest()
	{
		Created = UTestActorComponentManagementTypedScene::Create(this, FName("TypedScene"));
		if (Created == nullptr)
		{
			return 10;
		}

		Found = UTestActorComponentManagementTypedScene::Get(this, FName("TypedScene"));
		if (Found == nullptr || Found != Created)
		{
			return 20;
		}

		Reused = UTestActorComponentManagementTypedScene::GetOrCreate(this, FName("TypedScene"));
		if (Reused == nullptr || Reused != Created)
		{
			return 30;
		}

		return 1;
	}

	/**
	 * Observe that a locally constructed actor holds none of the three handles.
	 *
	 * @Kind Observe
	 * @Covers Component.StaticTypedAccessorsCreateGetAndReuse
	 * @Inputs an actor that has not run the entrypoint
	 * @Return true when all three handles are null
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (Created != nullptr)
		{
			return false;
		}
		if (Found != nullptr)
		{
			return false;
		}
		return Reused == nullptr;
	}

	/**
	 * Observe that a second instance keeps its own independent null handles.
	 *
	 * @Kind Observe
	 * @Covers Component.StaticTypedAccessorsCreateGetAndReuse
	 * @Inputs this actor plus a second actor
	 * @Return true when all six handles are null
	 * @Param Second the other actor, also expected to hold null handles
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ATestActorComponentManagementTypedAccessors Second)
	{
		if (Second == nullptr)
		{
			throw("StaticTypedAccessorsCreateGetAndReuse setup: required Second is null");
		}
		Created = Found;

		if (Created != nullptr)
		{
			return false;
		}
		if (Second.Created != nullptr)
		{
			return false;
		}
		if (Second.Found != nullptr)
		{
			return false;
		}
		return Second.Reused == nullptr;
	}
}
/** @end */
/**
 * @begin tick
 * @summary A component Tick override incrementing a counter. C++ enables ticking, ticks the world five times and verifies the count by path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class UTestComponentTick : UActorComponent
{
	UPROPERTY()
	int TickCount = 0;

	/**
	 * WorldStory: Tick increments the counter once per dispatch.
	 *
	 * @Kind WorldStory
	 * @Covers Component.Tick
	 * @Inputs the frame delta, unused
	 * @Return TickCount incremented once per tick
	 * @Param DeltaSeconds the frame delta
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}

	/**
	 * Observe that a locally constructed component has not ticked.
	 *
	 * @Kind Observe
	 * @Covers Component.Tick
	 * @Inputs a component that has not been ticked
	 * @Return true when TickCount is 0
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultZero()
	{
		return TickCount == 0;
	}

	/**
	 * Observe that writing this component leaves another component untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.Tick
	 * @Inputs this component plus a second component
	 * @Return true when this counts 5 and the other stays at 0
	 * @Param Second the other component, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(UTestComponentTick Second)
	{
		if (Second == nullptr)
		{
			throw("Tick setup: required Second is null");
		}
		TickCount = 5;

		if (TickCount != 5)
		{
			return false;
		}
		return Second.TickCount == 0;
	}
}
/** @end */
/**
 * @begin timer-compile-stable-actor-and-component-call-sites
 * @summary UKismetSystemLibrary::SetTimer call sites on both a component and an actor, compiled and run to confirm the call shapes stay stable. The CSV NegativeDiagnostic label is a heuristic: C++ compiles these and verifies the flags by path.
 * @topic Component
 */
UCLASS()
class UCoverageTimerComponentCallSite : UActorComponent
{
	FTimerHandle ComponentHandle;

	/**
	 * The callback the component timer fires into.
	 *
	 * @Kind EventHandler
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs none
	 * @Return nothing; the timer reaching it is what the test observes
	 */
	UFUNCTION()
	void ComponentCallback()
	{
	}

	/**
	 * Set up the component timer, walk the pause and clear calls, and confirm the
	 * reported state at each step.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs none
	 * @Return true when the timer was active, paused on request, reported sane
	 * remaining and elapsed times, and no longer exists after being cleared
	 */
	UFUNCTION()
	bool ConfigureComponentTimer()
	{
		ComponentHandle = UKismetSystemLibrary::SetTimer(this, FName("ComponentCallback"), 1.0f, true);
		bool bActive = UKismetSystemLibrary::IsTimerActiveHandle(ComponentHandle);
		float Remaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(ComponentHandle);
		float Elapsed = UKismetSystemLibrary::GetTimerElapsedTimeHandle(ComponentHandle);

		UKismetSystemLibrary::PauseTimerHandle(ComponentHandle);
		bool bPaused = UKismetSystemLibrary::IsTimerPausedHandle(ComponentHandle);
		UKismetSystemLibrary::UnPauseTimerHandle(ComponentHandle);
		UKismetSystemLibrary::ClearAndInvalidateTimerHandle(ComponentHandle);

		if (!bActive)
		{
			return false;
		}
		if (!bPaused)
		{
			return false;
		}
		if (Remaining < 0.0f)
		{
			return false;
		}
		if (Elapsed < 0.0f)
		{
			return false;
		}
		return !UKismetSystemLibrary::TimerExistsHandle(ComponentHandle);
	}
}

UCLASS()
class ACoverageTimerCompileStableActor : AActor
{
	FTimerHandle NextTickHandle;
	FTimerHandle FunctionNameHandle;

	UPROPERTY()
	bool bNextTickCallSiteCompiled = false;

	UPROPERTY()
	bool bFunctionNameCallSiteCompiled = false;

	/**
	 * The callback the zero-delay timer fires into.
	 *
	 * @Kind EventHandler
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs none
	 * @Return nothing; the call site compiling is what the test observes
	 */
	UFUNCTION()
	void NextTickCallback()
	{
	}

	/**
	 * The callback the repeating timer fires into.
	 *
	 * @Kind EventHandler
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs none
	 * @Return nothing; the call site compiling is what the test observes
	 */
	UFUNCTION()
	void FunctionNameCallback()
	{
	}

	/**
	 * WorldStory: BeginPlay sets a zero-delay timer and a repeating timer, records
	 * that each call site compiled, then clears both.
	 *
	 * @Kind WorldStory
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs none
	 * @Return both flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		NextTickHandle = UKismetSystemLibrary::SetTimer(this, FName("NextTickCallback"), 0.0f, false);
		bNextTickCallSiteCompiled = UKismetSystemLibrary::TimerExistsHandle(NextTickHandle) || !UKismetSystemLibrary::IsTimerPausedHandle(NextTickHandle);
		UKismetSystemLibrary::ClearAndInvalidateTimerHandle(NextTickHandle);

		FunctionNameHandle = UKismetSystemLibrary::SetTimer(this, FName("FunctionNameCallback"), 0.25f, true);
		bFunctionNameCallSiteCompiled = UKismetSystemLibrary::IsTimerActiveHandle(FunctionNameHandle)
			&& UKismetSystemLibrary::GetTimerRemainingTimeHandle(FunctionNameHandle) >= 0.0f
			&& UKismetSystemLibrary::GetTimerElapsedTimeHandle(FunctionNameHandle) >= 0.0f;
		UKismetSystemLibrary::ClearAndInvalidateTimerHandle(FunctionNameHandle);
	}

	/**
	 * Observe that a locally constructed actor has neither flag set.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when both flags are clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (bNextTickCallSiteCompiled)
		{
			return false;
		}
		return !bFunctionNameCallSiteCompiled;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.TimerCompileStableCallSites
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flagged and the other is not
	 * @Param Second the other actor, expected to stay unflagged
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageTimerCompileStableActor Second)
	{
		if (Second == nullptr)
		{
			throw("TimerCompileStableActorAndComponentCallSites setup: required Second is null");
		}
		bNextTickCallSiteCompiled = true;

		if (!bNextTickCallSiteCompiled)
		{
			return false;
		}
		return !Second.bNextTickCallSiteCompiled;
	}
}
/** @end */
