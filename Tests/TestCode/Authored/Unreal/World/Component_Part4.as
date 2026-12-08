/**
 * @version v1
 * @summary Component fixture suite part 4 split from Component.as.
 * @topic Unreal
 * @topic World
 */
/**
 * @begin get-all-components
 * @summary GetAllComponents filling and storing arrays by class. C++ calls the entrypoints by name and inspects the stored arrays, so both the entrypoint names and the stored-array property names are part of the contract and are.
 * @topic Component
 */
UCLASS()
class UTestCompA : USceneComponent
{
}

UCLASS()
class UTestCompB : USceneComponent
{
}

/**
 * The derived component that the base-class queries must also resolve.
 *
 * @Covers Component.GetAllComponents
 * @Inputs none
 * @Return a component derived from UTestCompB
 */
UCLASS()
class UTestCompDerivedB : UTestCompB
{
}

UCLASS()
class ATestActorGetAllComponents : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestCompA CompA;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompB CompB;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompB CompB2;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompDerivedB DerivedB;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UTestCompDerivedB DerivedB2;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UBillboardComponent Billboard;

	UPROPERTY(DefaultComponent, Attach = CompA)
	UBillboardComponent Billboard2;

	UPROPERTY()
	TArray<UActorComponent> LastBFamilyForCpp;

	UPROPERTY()
	TArray<UActorComponent> LastAllComponentsForCpp;

	UPROPERTY()
	TArray<UActorComponent> LastBillboardsForCpp;

	/**
	 * Return the root component to C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs none
	 * @Return CompA, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent ReturnRootForCpp()
	{
		return CompA;
	}

	/**
	 * Return the derived component to C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs none
	 * @Return DerivedB, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent ReturnDerivedForCpp()
	{
		return DerivedB;
	}

	/**
	 * Fill an array with every actor component.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to fill
	 * @Return every UActorComponent in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void FillAllActorComponentsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UActorComponent::StaticClass(), OutComponents);
	}

	/**
	 * Fill an array with every scene component.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to fill
	 * @Return every USceneComponent in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void FillAllSceneComponentsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(USceneComponent::StaticClass(), OutComponents);
	}

	/**
	 * Fill an array with every component of the B family, derived ones included.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to fill
	 * @Return every UTestCompB in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void FillBFamilyForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UTestCompB::StaticClass(), OutComponents);
	}

	/**
	 * Fill an array with only the derived B components.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to fill
	 * @Return every UTestCompDerivedB in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void FillDerivedBOnlyForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UTestCompDerivedB::StaticClass(), OutComponents);
	}

	/**
	 * Fill an array with the billboard components.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to fill
	 * @Return every UBillboardComponent in the actor
	 * @Param OutComponents the array to fill
	 */
	UFUNCTION()
	void FillBillboardsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	/**
	 * Fill an array with static mesh components, of which the actor has none.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to fill
	 * @Return an empty array
	 * @Param OutComponents the array to fill
	 * @Boundary no matching class
	 */
	UFUNCTION()
	void FillNoStaticMeshMatchesForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UStaticMeshComponent::StaticClass(), OutComponents);
	}

	/**
	 * Append the billboard components onto an existing array.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an array to append onto
	 * @Return the billboards appended to whatever the array already held
	 * @Param OutComponents the array to append onto
	 */
	UFUNCTION()
	void AppendBillboardsForCpp(TArray<UActorComponent>& OutComponents)
	{
		GetAllComponents(UBillboardComponent::StaticClass(), OutComponents);
	}

	/**
	 * Store three query results on the actor so C++ can inspect them afterwards.
	 *
	 * @Kind Action
	 * @Covers Component.GetAllComponents
	 * @Inputs none
	 * @Return LastBFamilyForCpp, LastAllComponentsForCpp and LastBillboardsForCpp refilled
	 */
	UFUNCTION()
	void StoreArraysForCpp()
	{
		LastBFamilyForCpp.Empty();
		GetAllComponents(UTestCompB::StaticClass(), LastBFamilyForCpp);

		LastAllComponentsForCpp.Empty();
		GetAllComponents(UActorComponent::StaticClass(), LastAllComponentsForCpp);

		LastBillboardsForCpp.Empty();
		GetAllComponents(UBillboardComponent::StaticClass(), LastBillboardsForCpp);
	}

	/**
	 * Observe that a locally constructed actor has stored nothing and holds no components.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an actor that has not been spawned
	 * @Return true when all three arrays are empty and both lookups return null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (LastBFamilyForCpp.Num() != 0)
		{
			return false;
		}
		if (LastAllComponentsForCpp.Num() != 0)
		{
			return false;
		}
		if (LastBillboardsForCpp.Num() != 0)
		{
			return false;
		}
		if (CompA != nullptr)
		{
			return false;
		}
		if (DerivedB != nullptr)
		{
			return false;
		}
		if (ReturnRootForCpp() != nullptr)
		{
			return false;
		}
		return ReturnDerivedForCpp() == nullptr;
	}

	/**
	 * Observe that querying for a class the actor does not have yields nothing.
	 *
	 * @Kind Observe
	 * @Covers Component.GetAllComponents
	 * @Inputs an actor without any static mesh component
	 * @Return true when the filled array is empty
	 * @Boundary no matching class
	 */
	UFUNCTION()
	bool NoStaticMeshEmpty()
	{
		TArray<UActorComponent> OutComponents;
		FillNoStaticMeshMatchesForCpp(OutComponents);
		return OutComponents.Num() == 0;
	}
}
/** @end */
/**
 * @begin get-component
 * @summary GetComponent by class and by name, including the missing-name, missing-class and wrong-class vectors that must all return null. C++ calls the entrypoints by name, so the names are part of the contract and are kept.
 * @topic Component
 */
UCLASS()
class UTestActorGetComponentMissing : UActorComponent
{
}

UCLASS()
class ATestActorGetComponent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UStaticMeshComponent Mesh;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UBillboardComponent Billboard;

	/**
	 * Resolve the first scene component by class for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return the first USceneComponent, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent FindFirstSceneByClassForCpp()
	{
		return GetComponent(USceneComponent::StaticClass());
	}

	/**
	 * Resolve the static mesh component by class for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return the UStaticMeshComponent, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent FindMeshByClassForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass());
	}

	/**
	 * Resolve the root by both class and name for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return the component named RootScene, or null before the actor is spawned
	 */
	UFUNCTION()
	UActorComponent FindRootByClassAndNameForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), FName("RootScene"));
	}

	/**
	 * Resolve the mesh through its parent class rather than its own for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return the component named Mesh found as a USceneComponent
	 */
	UFUNCTION()
	UActorComponent FindMeshByParentClassAndNameForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), FName("Mesh"));
	}

	/**
	 * Resolve the billboard under a type it does not have, which must not resolve.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return null
	 * @Boundary wrong class
	 */
	UFUNCTION()
	UActorComponent FindBillboardWithWrongClassForCpp()
	{
		return GetComponent(UStaticMeshComponent::StaticClass(), FName("Billboard"));
	}

	/**
	 * Resolve a name the actor does not carry, which must not resolve.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return null
	 * @Boundary missing name
	 */
	UFUNCTION()
	UActorComponent FindMissingSceneByNameForCpp()
	{
		return GetComponent(USceneComponent::StaticClass(), FName("MissingScene"));
	}

	/**
	 * Resolve a class the actor does not carry, which must not resolve.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs none
	 * @Return null
	 * @Boundary missing class
	 */
	UFUNCTION()
	UActorComponent FindMissingComponentByClassForCpp()
	{
		return GetComponent(UTestActorGetComponentMissing::StaticClass());
	}

	/**
	 * Observe that a locally constructed actor has none of the three components.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs an actor that has not been spawned
	 * @Return true when all three handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		if (Mesh != nullptr)
		{
			return false;
		}
		return Billboard == nullptr;
	}

	/**
	 * Observe that the three negative lookups all return null.
	 *
	 * @Kind Observe
	 * @Covers Component.GetComponent
	 * @Inputs an actor with a billboard but no static mesh and no missing names
	 * @Return true when all three negative lookups return null
	 * @Boundary wrong class, missing name, missing class
	 */
	UFUNCTION()
	bool MissingAndWrongClassNull()
	{
		if (FindBillboardWithWrongClassForCpp() != nullptr)
		{
			return false;
		}
		if (FindMissingSceneByNameForCpp() != nullptr)
		{
			return false;
		}
		return FindMissingComponentByClassForCpp() == nullptr;
	}
}
/** @end */
/**
 * @begin get-or-create-component
 * @summary GetOrCreateComponent reusing an existing root versus lazily creating named components. C++ calls the entrypoints by name, so the names are part of the contract and are kept verbatim. The observers cover the.
 * @topic Component
 */
UCLASS()
class ATestActorGetOrCreateComponent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	/**
	 * Get the existing root by name for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs none
	 * @Return the existing RootScene, reused rather than recreated
	 */
	UFUNCTION()
	UActorComponent GetExistingRootByNameForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass(), FName("RootScene"));
	}

	/**
	 * Get the existing root by class alone for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs none
	 * @Return the existing scene component, reused rather than recreated
	 */
	UFUNCTION()
	UActorComponent GetExistingRootByClassForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass());
	}

	/**
	 * Lazily create a named scene component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs none
	 * @Return the newly created LazyScene component
	 */
	UFUNCTION()
	USceneComponent CreateLazySceneForCpp()
	{
		return Cast<USceneComponent>(GetOrCreateComponent(USceneComponent::StaticClass(), FName("LazyScene")));
	}

	/**
	 * Look up the lazily created scene again, which must reuse it.
	 *
	 * @Kind Observe
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs none
	 * @Return the same LazyScene component rather than a second one
	 */
	UFUNCTION()
	UActorComponent GetLazySceneAgainForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass(), FName("LazyScene"));
	}

	/**
	 * Lazily create a named billboard component for C++.
	 *
	 * @Kind Action
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs none
	 * @Return the newly created LazyBillboard component
	 */
	UFUNCTION()
	UBillboardComponent CreateLazyBillboardForCpp()
	{
		return Cast<UBillboardComponent>(GetOrCreateComponent(UBillboardComponent::StaticClass(), FName("LazyBillboard")));
	}

	/**
	 * Look up the lazy billboard through a parent class for C++.
	 *
	 * @Kind Observe
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs none
	 * @Return the LazyBillboard component found as a USceneComponent
	 */
	UFUNCTION()
	UActorComponent GetLazyBillboardBySceneClassForCpp()
	{
		return GetOrCreateComponent(USceneComponent::StaticClass(), FName("LazyBillboard"));
	}

	/**
	 * Observe that a locally constructed actor has no root component.
	 *
	 * @Kind Observe
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs an actor that has not been spawned
	 * @Return true when RootScene is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		return RootScene == nullptr;
	}

	/**
	 * Observe that a second instance keeps its own independent null root.
	 *
	 * @Kind Observe
	 * @Covers Component.GetOrCreateComponent
	 * @Inputs this actor plus a second actor
	 * @Return true when both roots are null
	 * @Param Second the other actor, also expected to hold a null root
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ATestActorGetOrCreateComponent Second)
	{
		if (Second == nullptr)
		{
			throw("GetOrCreateComponent setup: required Second is null");
		}
		if (RootScene != nullptr)
		{
			return false;
		}
		return Second.RootScene == nullptr;
	}
}
/** @end */
/**
 * @begin has-begun-play-transitions-in-world
 * @summary A component HasBegunPlay transition observed from inside its own BeginPlay override. C++ spawns the actor and reads the recorded flags and owner by path. The observers cover the local-construct defaults.
 * @topic Component
 */
UCLASS()
class UTestComponentLifecycleBeginPlayProbe : UActorComponent
{
	UPROPERTY()
	bool bSawBeginPlay = false;

	UPROPERTY()
	bool bHadNotBegunPlayInsideOverride = false;

	UPROPERTY()
	AActor OwnerAtBeginPlay;

	/**
	 * WorldStory: BeginPlay records that HasBegunPlay is still false while the
	 * override is running, and captures the owner.
	 *
	 * @Kind WorldStory
	 * @Covers Component.HasBegunPlayTransitionsInWorld
	 * @Inputs none
	 * @Return bSawBeginPlay true, bHadNotBegunPlayInsideOverride true, OwnerAtBeginPlay the owning actor
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bSawBeginPlay = true;
		bHadNotBegunPlayInsideOverride = !HasBegunPlay();
		OwnerAtBeginPlay = GetOwner();
	}

	/**
	 * Observe that a locally constructed probe has not begun play.
	 *
	 * @Kind Observe
	 * @Covers Component.HasBegunPlayTransitionsInWorld
	 * @Inputs a probe that has not begun play
	 * @Return true when both flags are clear and the owner is null
	 * @Boundary declared defaults
	 */
	UFUNCTION()
	bool ProbeDefaultNull()
	{
		if (bSawBeginPlay)
		{
			return false;
		}
		if (bHadNotBegunPlayInsideOverride)
		{
			return false;
		}
		return OwnerAtBeginPlay == nullptr;
	}
}

UCLASS()
class ATestComponentLifecycleHasBegunPlay : AActor
{
	UPROPERTY(DefaultComponent)
	UTestComponentLifecycleBeginPlayProbe Probe;

	/**
	 * Observe that a locally constructed actor has no probe component.
	 *
	 * @Kind Observe
	 * @Covers Component.HasBegunPlayTransitionsInWorld
	 * @Inputs an actor that has not been spawned
	 * @Return true when Probe is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		return Probe == nullptr;
	}
}
/** @end */
/**
 * @begin interface-component-and-input
 * @summary GetComponentsByClass alongside GetInputComponent, EnableInput and DisableInput. C++ calls CheckComponentsAndInput with a spawned player controller and expects 1. The observers cover the local-construct default and the.
 * @topic Component
 */
UCLASS()
class UTestActorInterfaceRootComponent : USceneComponent
{
}

UCLASS()
class UTestActorInterfaceExtraComponent : USceneComponent
{
}

UCLASS()
class ATestActorInterfaceComponentAndInput : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestActorInterfaceRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UTestActorInterfaceExtraComponent ExtraScene;

	/**
	 * Walk the component queries and the input enable/disable round trip.
	 *
	 * @Kind Observe
	 * @Covers Component.InterfaceComponentAndInput
	 * @Inputs a player controller to enable input against
	 * @Return 1 on success; 10, 20, 30, 40 or 50 naming the step that failed
	 * @Param Controller the controller to enable and then disable input for
	 */
	UFUNCTION()
	int CheckComponentsAndInput(APlayerController Controller)
	{
		TArray<USceneComponent> SceneComponents;
		GetComponentsByClass(SceneComponents);
		if (SceneComponents.Num() != 2)
		{
			return 10;
		}

		TArray<UTestActorInterfaceExtraComponent> ExtraComponents;
		GetComponentsByClass(UTestActorInterfaceExtraComponent::StaticClass(), ExtraComponents);
		if (ExtraComponents.Num() != 1)
		{
			return 20;
		}

		TArray<UActorComponent> ActorComponents;
		GetComponentsByClass(USceneComponent::StaticClass(), ActorComponents);
		if (ActorComponents.Num() != 2)
		{
			return 30;
		}

		if (GetInputComponent() != nullptr)
		{
			return 40;
		}
		EnableInput(Controller);
		if (GetInputComponent() == nullptr)
		{
			return 50;
		}
		DisableInput(Controller);

		return 1;
	}

	/**
	 * Observe that a locally constructed actor has no components and no input component.
	 *
	 * @Kind Observe
	 * @Covers Component.InterfaceComponentAndInput
	 * @Inputs an actor that has not been spawned
	 * @Return true when both scene components and the input component are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		if (ExtraScene != nullptr)
		{
			return false;
		}
		return GetInputComponent() == nullptr;
	}

	/**
	 * Observe the entrypoint result when no controller is supplied.
	 *
	 * @Kind Observe
	 * @Covers Component.InterfaceComponentAndInput
	 * @Inputs a null player controller
	 * @Return CheckComponentsAndInput(nullptr)
	 * @Boundary null controller
	 */
	UFUNCTION()
	int NullController()
	{
		return CheckComponentsAndInput(nullptr);
	}
}
/** @end */
/**
 * @begin member-object-actor-component-references
 * @summary Member handles for a UObject, an AActor and a UActorComponent, assigned from NewObject, SpawnActor and CreateComponent. C++ verifies the four flags by path. The observers cover the local-construct default and copy.
 * @topic Component
 */
UCLASS()
class ACoverageHandleMemberReferenceActor : AActor
{
	UPROPERTY()
	UObject MemberObject;

	UPROPERTY()
	AActor MemberActor;

	UPROPERTY()
	UActorComponent MemberComponent;

	UPROPERTY()
	bool ObjectReferenceWorked = false;

	UPROPERTY()
	bool ActorReferenceWorked = false;

	UPROPERTY()
	bool ComponentReferenceWorked = false;

	UPROPERTY()
	bool ComponentOwnerWorked = false;

	/**
	 * WorldStory: BeginPlay assigns all three member handles and records that each
	 * one landed where it should.
	 *
	 * @Kind WorldStory
	 * @Covers Component.MemberObjectActorComponentReferences
	 * @Inputs none
	 * @Return all four flags true; the object is outer-ed to this, the actor is not this,
	 * the component is named and owned by this
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MemberObject = NewObject(this, UTexture2D::StaticClass(), FName("CoverageMemberObject"));
		MemberActor = SpawnActor(AActor::StaticClass());
		MemberComponent = CreateComponent(USceneComponent::StaticClass(), FName("CoverageMemberComponent"));

		ObjectReferenceWorked = MemberObject != nullptr && MemberObject.GetOuter() == this;
		ActorReferenceWorked = MemberActor != nullptr && MemberActor != this;
		ComponentReferenceWorked = MemberComponent != nullptr && MemberComponent.GetName() == FName("CoverageMemberComponent");
		ComponentOwnerWorked = MemberComponent != nullptr && MemberComponent.GetOwner() == this;
	}

	/**
	 * Observe that a locally constructed actor holds no handles and no flags.
	 *
	 * @Kind Observe
	 * @Covers Component.MemberObjectActorComponentReferences
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all three handles are null and all flags are clear
	 * @Boundary local construct
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (MemberObject != nullptr)
		{
			return false;
		}
		if (MemberActor != nullptr)
		{
			return false;
		}
		if (MemberComponent != nullptr)
		{
			return false;
		}
		if (ObjectReferenceWorked)
		{
			return false;
		}
		if (ActorReferenceWorked)
		{
			return false;
		}
		if (ComponentReferenceWorked)
		{
			return false;
		}
		return !ComponentOwnerWorked;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.MemberObjectActorComponentReferences
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds both flags and the other stays at its defaults
	 * @Param Second the other actor, expected to stay at its defaults
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageHandleMemberReferenceActor Second)
	{
		if (Second == nullptr)
		{
			throw("MemberObjectActorComponentReferences setup: required Second is null");
		}
		ObjectReferenceWorked = true;
		ActorReferenceWorked = true;

		if (!ObjectReferenceWorked)
		{
			return false;
		}
		if (!ActorReferenceWorked)
		{
			return false;
		}
		if (Second.ObjectReferenceWorked)
		{
			return false;
		}
		if (Second.ActorReferenceWorked)
		{
			return false;
		}
		return Second.MemberObject == nullptr;
	}
}
/** @end */
/**
 * @begin multiple-shape-components
 * @summary Capsule, box and sphere default components, counted through a UShapeComponent query. C++ verifies the validity flag and the count. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoverageSpecialMultipleShapesActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UCapsuleComponent CapsuleComp;

	UPROPERTY(DefaultComponent, Attach=CapsuleComp)
	UBoxComponent BoxComp;

	UPROPERTY(DefaultComponent, Attach=CapsuleComp)
	USphereComponent SphereComp;

	UPROPERTY()
	bool AllComponentsValid = false;

	UPROPERTY()
	int ShapeComponentCount = 0;

	/**
	 * WorldStory: BeginPlay sizes all three shapes, then counts the shape components
	 * the actor reports.
	 *
	 * @Kind WorldStory
	 * @Covers Component.MultipleShapeComponents
	 * @Inputs three default-attached shape components
	 * @Return AllComponentsValid true and ShapeComponentCount == 3
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AllComponentsValid = (CapsuleComp != nullptr && BoxComp != nullptr && SphereComp != nullptr);

		// Set sizes
		CapsuleComp.SetCapsuleSize(40.0f, 90.0f);
		BoxComp.SetBoxExtent(FVector(50.0f, 50.0f, 50.0f));
		SphereComp.SetSphereRadius(30.0f);

		// Count shape components
		TArray<UShapeComponent> ShapeComps;
		GetComponentsByClass(UShapeComponent::StaticClass(), ShapeComps);
		ShapeComponentCount = ShapeComps.Num();
	}

	/**
	 * Observe that a locally constructed actor has no shapes and no count.
	 *
	 * @Kind Observe
	 * @Covers Component.MultipleShapeComponents
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when the flag is clear, the count is 0 and all three handles are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (AllComponentsValid)
		{
			return false;
		}
		if (ShapeComponentCount != 0)
		{
			return false;
		}
		if (CapsuleComp != nullptr)
		{
			return false;
		}
		if (BoxComp != nullptr)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.MultipleShapeComponents
	 * @Inputs this actor plus a second actor
	 * @Return true when this holds the counted state and the other stays at zero
	 * @Param Second the other actor, expected to stay at zero
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoverageSpecialMultipleShapesActor Second)
	{
		if (Second == nullptr)
		{
			throw("MultipleShapeComponents setup: required Second is null");
		}
		AllComponentsValid = true;
		ShapeComponentCount = 3;

		if (!AllComponentsValid)
		{
			return false;
		}
		if (ShapeComponentCount != 3)
		{
			return false;
		}
		if (Second.AllComponentsValid)
		{
			return false;
		}
		return Second.ShapeComponentCount == 0;
	}
}
/** @end */
/**
 * @begin name-and-class-filtering-are-strict
 * @summary GetComponent requiring both a class and a name to agree. C++ runs RunNameClassFilterTest and expects 1. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ATestActorComponentManagementNameClassFilter : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UStaticMeshComponent MeshScene;

	/**
	 * Walk the four filtering vectors: wrong class, missing name, and both exact
	 * matches.
	 *
	 * @Kind Observe
	 * @Covers Component.NameAndClassFilteringAreStrict
	 * @Inputs none
	 * @Return 1 on success; 10, 20, 30 or 40 naming the step that failed
	 */
	UFUNCTION()
	int RunNameClassFilterTest()
	{
		if (GetComponent(UStaticMeshComponent::StaticClass(), FName("RootScene")) != nullptr)
		{
			return 10;
		}

		if (GetComponent(USceneComponent::StaticClass(), FName("MissingScene")) != nullptr)
		{
			return 20;
		}

		UActorComponent RootByExactName = GetComponent(USceneComponent::StaticClass(), FName("RootScene"));
		if (RootByExactName == nullptr || RootByExactName != RootScene)
		{
			return 30;
		}

		UActorComponent MeshByExactName = GetComponent(UStaticMeshComponent::StaticClass(), FName("MeshScene"));
		if (MeshByExactName == nullptr || MeshByExactName != MeshScene)
		{
			return 40;
		}

		return 1;
	}

	/**
	 * Observe that a locally constructed actor has neither component.
	 *
	 * @Kind Observe
	 * @Covers Component.NameAndClassFilteringAreStrict
	 * @Inputs an actor that has not been spawned
	 * @Return true when both scene components are null
	 * @Boundary null default components
	 */
	UFUNCTION()
	bool DefaultNull()
	{
		if (RootScene != nullptr)
		{
			return false;
		}
		return MeshScene == nullptr;
	}

	/**
	 * Observe that a second instance keeps its own independent null handles.
	 *
	 * @Kind Observe
	 * @Covers Component.NameAndClassFilteringAreStrict
	 * @Inputs this actor plus a second actor
	 * @Return true when all four handles are null
	 * @Param Second the other actor, also expected to hold null handles
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ATestActorComponentManagementNameClassFilter Second)
	{
		if (Second == nullptr)
		{
			throw("NameAndClassFilteringAreStrict setup: required Second is null");
		}
		if (RootScene != nullptr)
		{
			return false;
		}
		if (Second.MeshScene != nullptr)
		{
			return false;
		}
		return MeshScene == nullptr;
	}
}
/** @end */
/**
 * @begin primitive-collision-channel-matrix-readback
 * @summary The built-in object-type and trace-channel collision matrix read back off a static mesh component. C++ verifies the three flags by path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoveragePrimitiveCollisionChannelMatrixActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent MeshComp;

	UPROPERTY()
	bool BuiltInObjectTypesRoundTripped = false;

	UPROPERTY()
	bool BuiltInTraceChannelsRoundTripped = false;

	UPROPERTY()
	bool AllResponsesRoundTripped = false;

	/**
	 * WorldStory: BeginPlay walks every built-in object type, both built-in trace
	 * channels, then a blanket response reset and reads all of them back.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveCollisionChannelMatrixReadback
	 * @Inputs a default-attached UStaticMeshComponent
	 * @Return all three flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);
		bool bWorldStatic = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldStatic;
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		bool bWorldDynamic = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic;
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
		bool bPawn = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_Pawn;
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_PhysicsBody);
		bool bPhysicsBody = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_PhysicsBody;
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_Vehicle);
		bool bVehicle = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_Vehicle;
		MeshComp.SetCollisionObjectType(ECollisionChannel::ECC_Destructible);
		bool bDestructible = MeshComp.GetCollisionObjectType() == ECollisionChannel::ECC_Destructible;
		BuiltInObjectTypesRoundTripped =
			bWorldStatic
			&& bWorldDynamic
			&& bPawn
			&& bPhysicsBody
			&& bVehicle
			&& bDestructible;

		MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
		bool bVisibility = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block;
		MeshComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
		bool bCamera = MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;
		BuiltInTraceChannelsRoundTripped = bVisibility && bCamera;

		MeshComp.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		AllResponsesRoundTripped =
			MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_PhysicsBody) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Vehicle) == ECollisionResponse::ECR_Ignore
			&& MeshComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Destructible) == ECollisionResponse::ECR_Ignore;
	}

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionChannelMatrixReadback
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear and MeshComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (BuiltInObjectTypesRoundTripped)
		{
			return false;
		}
		if (BuiltInTraceChannelsRoundTripped)
		{
			return false;
		}
		if (AllResponsesRoundTripped)
		{
			return false;
		}
		return MeshComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionChannelMatrixReadback
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flagged and the other is not
	 * @Param Second the other actor, expected to stay unflagged
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveCollisionChannelMatrixActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveCollisionChannelMatrixReadback setup: required Second is null");
		}
		AllResponsesRoundTripped = true;

		if (!AllResponsesRoundTripped)
		{
			return false;
		}
		return !Second.AllResponsesRoundTripped;
	}
}
/** @end */
/**
 * @begin primitive-collision-configuration-readback
 * @summary Collision enabled state, object type and channel response all read back off a sphere component. C++ verifies the three flags by path. The observers cover the local-construct default and copy independence.
 * @topic Component
 */
UCLASS()
class ACoveragePrimitiveCollisionConfigurationReadbackActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent SphereComp;

	UPROPERTY()
	bool CollisionEnabledRoundTripped = false;

	UPROPERTY()
	bool ObjectTypeRoundTripped = false;

	UPROPERTY()
	bool ChannelResponseRoundTripped = false;

	/**
	 * WorldStory: BeginPlay walks every collision-enabled state, both object types
	 * and all three channel responses, reading each back after it is written.
	 *
	 * @Kind WorldStory
	 * @Covers Component.PrimitiveCollisionConfigurationReadback
	 * @Inputs a default-attached USphereComponent
	 * @Return all three flags true
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SphereComp.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		bool bNoCollision = SphereComp.GetCollisionEnabled() == ECollisionEnabled::NoCollision;
		SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		bool bQueryOnly = SphereComp.GetCollisionEnabled() == ECollisionEnabled::QueryOnly;
		SphereComp.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		bool bQueryAndPhysics = SphereComp.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
		CollisionEnabledRoundTripped = bNoCollision && bQueryOnly && bQueryAndPhysics;

		SphereComp.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
		bool bWorldDynamic = SphereComp.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic;
		SphereComp.SetCollisionObjectType(ECollisionChannel::ECC_Pawn);
		bool bPawn = SphereComp.GetCollisionObjectType() == ECollisionChannel::ECC_Pawn;
		ObjectTypeRoundTripped = bWorldDynamic && bPawn;

		SphereComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
		bool bPawnBlocks = SphereComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block;
		SphereComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
		bool bVisibilityOverlaps = SphereComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Overlap;
		SphereComp.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
		bool bCameraIgnores = SphereComp.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;
		ChannelResponseRoundTripped = bPawnBlocks && bVisibilityOverlaps && bCameraIgnores;
	}

	/**
	 * Observe that a locally constructed actor has no flags and no component.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionConfigurationReadback
	 * @Inputs an actor that has not run BeginPlay
	 * @Return true when all flags are clear and SphereComp is null
	 * @Boundary null default component
	 */
	UFUNCTION()
	bool DefaultFalse()
	{
		if (CollisionEnabledRoundTripped)
		{
			return false;
		}
		if (ObjectTypeRoundTripped)
		{
			return false;
		}
		if (ChannelResponseRoundTripped)
		{
			return false;
		}
		return SphereComp == nullptr;
	}

	/**
	 * Observe that writing this actor leaves another actor untouched.
	 *
	 * @Kind Observe
	 * @Covers Component.PrimitiveCollisionConfigurationReadback
	 * @Inputs this actor plus a second actor
	 * @Return true when this is flagged and the other is not
	 * @Param Second the other actor, expected to stay unflagged
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool CopyIndependence(ACoveragePrimitiveCollisionConfigurationReadbackActor Second)
	{
		if (Second == nullptr)
		{
			throw("PrimitiveCollisionConfigurationReadback setup: required Second is null");
		}
		CollisionEnabledRoundTripped = true;

		if (!CollisionEnabledRoundTripped)
		{
			return false;
		}
		return !Second.CollisionEnabledRoundTripped;
	}
}
/** @end */
