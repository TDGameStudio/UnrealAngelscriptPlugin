/**
 * @summary UActorComponent host API observes merged from Bindings leftovers.
 * @topic Unreal, GameFramework, GameTest
 */

/**
 * @begin activate
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveActivateNominal(UActorComponent Component, AActor ExpectedOwner)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Component is null");
	}
	Component.Activate();
	Component.Activate(false);
	Component.Activate(true);
	return Component.GetOwner() == ExpectedOwner;
}
/** @end */

/**
 * @begin deactivate
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveDeactivateNominal(UActorComponent Component, AActor ExpectedOwner)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Component is null");
	}
	Component.Activate(true);
	Component.Deactivate();
	Component.Deactivate();
	return Component.GetOwner() == ExpectedOwner;
}
/** @end */

/**
 * @begin component-has-tag
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveComponentHasTagNominal(UActorComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Component is null");
	}
	bool bNoneTag = Component.ComponentHasTag(NAME_None);
	bool bMissing = Component.ComponentHasTag(FName("Missing"));
	Component.ComponentTags.Add(FName("Probe"));
	bool bHasProbe = Component.ComponentHasTag(FName("Probe"));
	Component.ComponentTags.Remove(FName("Probe"));
	return !bNoneTag && !bMissing && bHasProbe && !Component.ComponentHasTag(FName("Probe"));
}
/** @end */

/**
 * @begin actor-get-component-by-class
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveActorGetComponentByClassNominal(AActor Actor, USceneComponent ExpectedAny, USceneComponent ExpectedRoot)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Actor is null");
	}
	USceneComponent OutComponent;
	__Actor_GetComponentByClass(Actor, USceneComponent::StaticClass(), OutComponent, NAME_None);
	USceneComponent Named;
	__Actor_GetComponentByClass(Actor, USceneComponent::StaticClass(), Named, FName("Root"));
	return OutComponent == ExpectedAny && Named == ExpectedRoot;
}
/** @end */

/**
 * @begin actor-get-or-create-component-by-class
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveActorGetOrCreateComponentByClassNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Actor is null");
	}
	USceneComponent OutComponent;
	__Actor_GetOrCreateComponentByClass(Actor, USceneComponent::StaticClass(), OutComponent, NAME_None);
	USceneComponent Named;
	__Actor_GetOrCreateComponentByClass(Actor, USceneComponent::StaticClass(), Named, FName("TS_HelperOrCreate"));
	USceneComponent Again;
	__Actor_GetOrCreateComponentByClass(Actor, USceneComponent::StaticClass(), Again, FName("TS_HelperOrCreate"));
	bool bCreated = OutComponent != nullptr && Named != nullptr && Again == Named;
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	return bCreated;
}
/** @end */

/**
 * @begin actor-get-all-components-by-class
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveActorGetAllComponentsByClassNominal(AActor Actor, USceneComponent Sentinel)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Actor is null");
	}
	TArray<USceneComponent> OutComponents;
	OutComponents.Add(Sentinel);
	int32 SeededNum = OutComponents.Num();
	__Actor_GetAllComponentsByClass(Actor, USceneComponent::StaticClass(), OutComponents);
	return OutComponents.Num() >= SeededNum && OutComponents[0] == Sentinel;
}
/** @end */

/**
 * @begin actor-create-component-by-class
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveActorCreateComponentByClassNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Actor is null");
	}
	USceneComponent OutComponent;
	__Actor_CreateComponentByClass(Actor, USceneComponent::StaticClass(), OutComponent, NAME_None);
	USceneComponent Named;
	__Actor_CreateComponentByClass(Actor, USceneComponent::StaticClass(), Named, FName("TS_HelperCreate"));
	bool bCreated = OutComponent != nullptr && Named != nullptr;
	if (OutComponent != nullptr)
	{
		OutComponent.DestroyComponent();
	}
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	return bCreated;
}
/** @end */

/**
 * @begin treated-as-no-tag
 * @summary treated as no tag.
 * @topic Deferred
 */
//

bool ObserveValueNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Behavior_01 setup: required Actor is null");
	}
	USceneComponent Unnamed = USceneComponent(Actor);
	USceneComponent Named = USceneComponent(Actor, FName("TS_Factory"));
	USceneComponent NoneName = USceneComponent(Actor, NAME_None);
	bool bCreated = Unnamed != nullptr && Named != nullptr && NoneName != nullptr;
	if (Unnamed != nullptr)
	{
		Unnamed.DestroyComponent();
	}
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	if (NoneName != nullptr)
	{
		NoneName.DestroyComponent();
	}
	return bCreated;
}
/** @end */

/**
 * @begin destroy-component
 * @summary this file.
 * @topic Deferred
 */
bool ObserveDestroyComponentNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: required Actor is null");
	}
	TSubclassOf<UActorComponent> SceneClass = USceneComponent::StaticClass();
	UActorComponent DefaultDestroy = Actor.CreateComponent(SceneClass, FName("TS_DefaultDestroy"));
	if (DefaultDestroy == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: CreateComponent DefaultDestroy returned null");
	}
	DefaultDestroy.DestroyComponent();

	UActorComponent Promoted = Actor.CreateComponent(SceneClass, FName("TS_PromoteDestroy"));
	if (Promoted == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: CreateComponent PromoteDestroy returned null");
	}
	Promoted.DestroyComponent(true);

	UActorComponent Unpromoted = Actor.CreateComponent(SceneClass, FName("TS_UnpromoteDestroy"));
	if (Unpromoted == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: CreateComponent UnpromoteDestroy returned null");
	}
	Unpromoted.DestroyComponent(false);

	return Actor.GetComponent(SceneClass, FName("TS_DefaultDestroy")) == nullptr &&
		Actor.GetComponent(SceneClass, FName("TS_PromoteDestroy")) == nullptr &&
		Actor.GetComponent(SceneClass, FName("TS_UnpromoteDestroy")) == nullptr;
}
/** @end */

/**
 * @begin setb-tick-in-editor
 * @summary this file.
 * @topic Deferred
 */
bool ObserveSetbTickInEditorNominal(UActorComponent Component, AActor ExpectedOwner)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	Component.SetbTickInEditor(true);
	Component.SetbTickInEditor(true);
	Component.SetbTickInEditor(false);
	return Component.GetOwner() == ExpectedOwner;
}
/** @end */

/**
 * @begin setb-is-editor-only
 * @summary this file.
 * @topic Deferred
 */
bool ObserveSetbIsEditorOnlyNominal(UActorComponent Component)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	bool bBefore = Component.IsEditorOnly();
	Component.SetbIsEditorOnly(true);
	bool bMarked = Component.IsEditorOnly();
	Component.SetbIsEditorOnly(true);
	bool bRepeated = Component.IsEditorOnly();
	Component.SetbIsEditorOnly(false);
	bool bCleared = Component.IsEditorOnly();
	Component.SetbIsEditorOnly(bBefore);
	return bMarked && bRepeated && !bCleared;
}
/** @end */

/**
 * @begin set-is-visualization-component
 * @summary this file.
 * @topic Deferred
 */
bool ObserveSetIsVisualizationComponentNominal(UActorComponent Component, bool bExpectVisualizationTrue)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: required Component is null");
	}
	bool bBefore = Component.IsVisualizationComponent();
	Component.SetIsVisualizationComponent(true);
	bool bMarked = Component.IsVisualizationComponent();
	Component.SetIsVisualizationComponent(false);
	bool bCleared = Component.IsVisualizationComponent();
	Component.SetIsVisualizationComponent(bBefore);
	return bMarked == bExpectVisualizationTrue && !bCleared;
}
/** @end */

/**
 * @begin create-component
 * @summary this file.
 * @topic Deferred
 */
bool ObserveCreateComponentNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: required Actor is null");
	}
	TSubclassOf<UActorComponent> SceneClass = USceneComponent::StaticClass();
	UActorComponent Unnamed = Actor.CreateComponent(SceneClass);
	UActorComponent Named = Actor.CreateComponent(SceneClass, FName("TS_Created"));
	UActorComponent NoneName = Actor.CreateComponent(SceneClass, NAME_None);
	bool bCreated = Unnamed != nullptr && Named != nullptr && NoneName != nullptr;
	if (Unnamed != nullptr)
	{
		Unnamed.DestroyComponent();
	}
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	if (NoneName != nullptr)
	{
		NoneName.DestroyComponent();
	}
	return bCreated;
}
/** @end */

/**
 * @begin create
 * @summary this file.
 * @topic Deferred
 */
bool ObserveCreateNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_MutationAndLifecycle_01 setup: required Actor is null");
	}
	USceneComponent Unnamed = USceneComponent::Create(Actor);
	USceneComponent Named = USceneComponent::Create(Actor, FName("TS_TypedCreate"));
	USceneComponent NoneName = USceneComponent::Create(Actor, NAME_None);
	bool bCreated = Unnamed != nullptr && Named != nullptr && NoneName != nullptr;
	if (Unnamed != nullptr)
	{
		Unnamed.DestroyComponent();
	}
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	if (NoneName != nullptr)
	{
		NoneName.DestroyComponent();
	}
	return bCreated;
}
/** @end */

/**
 * @begin has-begun-play
 * @summary Verify UActorComponent has begun play behavior.
 * @topic Deferred
 */
bool ObserveHasBegunPlayNominal(UActorComponent Component, bool bExpectBegunPlay)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Component is null");
	}
	return Component.HasBegunPlay() == bExpectBegunPlay;
}
/** @end */

/**
 * @begin get-owner
 * @summary Verify UActorComponent get owner behavior.
 * @topic Deferred
 */
bool ObserveGetOwnerNominal(UActorComponent Component, AActor ExpectedOwner)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Component is null");
	}
	return Component.GetOwner() == ExpectedOwner;
}
/** @end */

/**
 * @begin get-component-creation-method
 * @summary Verify UActorComponent get component creation method behavior.
 * @topic Deferred
 */
bool ObserveGetComponentCreationMethodNominal(UActorComponent Component, EComponentCreationMethod Expected)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Component is null");
	}
	return Component.GetComponentCreationMethod() == Expected;
}
/** @end */

/**
 * @begin is-visualization-component
 * @summary Verify UActorComponent is visualization component behavior.
 * @topic Deferred
 */
bool ObserveIsVisualizationComponentNominal(UActorComponent Component, bool bExpectVisualization)
{
	if (Component == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Component is null");
	}
	return Component.IsVisualizationComponent() == bExpectVisualization;
}
/** @end */

/**
 * @begin get-component
 * @summary Verify UActorComponent get component behavior.
 * @topic Deferred
 */
bool ObserveGetComponentNominal(AActor Actor, UActorComponent ExpectedAny, UActorComponent ExpectedRoot)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Actor is null");
	}
	FComponentReference Reference;
	UActorComponent FromReference = Reference.GetComponent(Actor);
	UActorComponent FromNullOwner = Reference.GetComponent(nullptr);
	TSubclassOf<UActorComponent> SceneClass = USceneComponent::StaticClass();
	UActorComponent AnyName = Actor.GetComponent(SceneClass);
	UActorComponent Named = Actor.GetComponent(SceneClass, FName("Root"));
	UActorComponent NoneName = Actor.GetComponent(SceneClass, NAME_None);
	return FromReference == nullptr &&
		FromNullOwner == nullptr &&
		AnyName == ExpectedAny &&
		Named == ExpectedRoot &&
		NoneName == ExpectedAny;
}
/** @end */

/**
 * @begin get-or-create-component
 * @summary Verify UActorComponent get or create component behavior.
 * @topic Deferred
 */
bool ObserveGetOrCreateComponentNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Actor is null");
	}
	TSubclassOf<UActorComponent> SceneClass = USceneComponent::StaticClass();
	UActorComponent Created = Actor.GetOrCreateComponent(SceneClass);
	UActorComponent Named = Actor.GetOrCreateComponent(SceneClass, FName("TS_OrCreate"));
	UActorComponent Again = Actor.GetOrCreateComponent(SceneClass, FName("TS_OrCreate"));
	bool bCreated = Created != nullptr && Named != nullptr && Again == Named;
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	return bCreated;
}
/** @end */

/**
 * @begin get-all-components
 * @summary Verify UActorComponent get all components behavior.
 * @topic Deferred
 */
bool ObserveGetAllComponentsNominal(AActor Actor, UActorComponent Sentinel)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Actor is null");
	}
	TArray<UActorComponent> OutComponents;
	OutComponents.Add(Sentinel);
	int32 SeededNum = OutComponents.Num();
	Actor.GetAllComponents(USceneComponent::StaticClass(), OutComponents);
	return OutComponents.Num() >= SeededNum && OutComponents[0] == Sentinel;
}
/** @end */

/**
 * @begin get
 * @summary Verify UActorComponent get behavior.
 * @topic Deferred
 */
bool ObserveGetNominal(AActor Actor, USceneComponent ExpectedAny, USceneComponent ExpectedRoot)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Actor is null");
	}
	USceneComponent AnyName = USceneComponent::Get(Actor);
	USceneComponent Named = USceneComponent::Get(Actor, FName("Root"));
	USceneComponent NoneName = USceneComponent::Get(Actor, NAME_None);
	return AnyName == ExpectedAny && Named == ExpectedRoot && NoneName == ExpectedAny;
}
/** @end */

/**
 * @begin get-or-create
 * @summary Verify UActorComponent get or create behavior.
 * @topic Deferred
 */
bool ObserveGetOrCreateNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_UActorComponent_Queries_01 setup: required Actor is null");
	}
	USceneComponent Created = USceneComponent::GetOrCreate(Actor);
	USceneComponent Named = USceneComponent::GetOrCreate(Actor, FName("TS_TypedOrCreate"));
	USceneComponent Again = USceneComponent::GetOrCreate(Actor, FName("TS_TypedOrCreate"));
	bool bCreated = Created != nullptr && Named != nullptr && Again == Named;
	if (Named != nullptr)
	{
		Named.DestroyComponent();
	}
	return bCreated;
}
/** @end */
