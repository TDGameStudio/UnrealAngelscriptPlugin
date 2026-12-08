/**
 * @version v1
 * @summary Input fixture suite part 5 split from Input.as.
 * @topic Unreal
 * @topic Input
 */
/**
 * @begin unmap-all
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveUnmapAllNominal
 * @summary failure.
 * @covers UInputMappingContext.unmap-all
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveUnmapAllNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.UnmapAll"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.UnmapAllContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Behavior_01 setup: required Context is null");
	}
	Context.MapKey(Action, EKeys::W);
	Context.MapKey(Action, EKeys::S);
	Context.UnmapAll();
	int32 AfterClear = Context.GetMappingCount();
	Context.UnmapAll();
	int32 AfterRepeat = Context.GetMappingCount();
	return AfterClear == 0 && AfterRepeat == 0;
}
/** @end */
/**
 * @begin set-value-type
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveSetValueTypeNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.set-value-type
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetValueTypeNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.SetValueType"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	Action.SetValueType(EInputActionValueType::Axis1D);
	EInputActionValueType AfterFirst = Action.GetValueType();
	Action.SetValueType(EInputActionValueType::Axis1D);
	EInputActionValueType AfterRepeat = Action.GetValueType();
	Action.SetValueType(EInputActionValueType::Boolean);
	EInputActionValueType Restored = Action.GetValueType();
	return AfterFirst == EInputActionValueType::Axis1D &&
		AfterRepeat == EInputActionValueType::Axis1D &&
		Restored == EInputActionValueType::Boolean;
}
/** @end */
/**
 * @begin set-accumulation-behavior
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveSetAccumulationBehaviorNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.set-accumulation-behavior
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetAccumulationBehaviorNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.SetAccumulation"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
	EInputActionAccumulationBehavior AfterFirst = Action.GetAccumulationBehavior();
	Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
	EInputActionAccumulationBehavior AfterRepeat = Action.GetAccumulationBehavior();
	Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::TakeHighestAbsoluteValue);
	EInputActionAccumulationBehavior Restored = Action.GetAccumulationBehavior();
	return AfterFirst == EInputActionAccumulationBehavior::Cumulative &&
		AfterRepeat == EInputActionAccumulationBehavior::Cumulative &&
		Restored == EInputActionAccumulationBehavior::TakeHighestAbsoluteValue;
}
/** @end */
/**
 * @begin set-action
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveSetActionNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.set-action
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetActionNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.SetAction"), true));
	UInputAction Other = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.SetActionOther"), true));
	if (Action == nullptr || Other == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
	Mapping.SetAction(Other);
	UInputAction AfterFirst = Mapping.GetAction();
	Mapping.SetAction(Other);
	UInputAction AfterRepeat = Mapping.GetAction();
	Mapping.SetAction(Action);
	UInputAction Restored = Mapping.GetAction();
	UInputAction NullAction = nullptr;
	Mapping.SetAction(NullAction);
	UInputAction AfterNull = Mapping.GetAction();
	return AfterFirst == Other && AfterRepeat == Other && Restored == Action && AfterNull == nullptr;
}
/** @end */
/**
 * @begin set-key
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveSetKeyNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.set-key
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetKeyNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.SetKey"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
	Mapping.SetKey(EKeys::S);
	FKey AfterFirst = Mapping.GetKey();
	Mapping.SetKey(EKeys::S);
	FKey AfterRepeat = Mapping.GetKey();
	Mapping.SetKey(EKeys::W);
	FKey Restored = Mapping.GetKey();
	Mapping.SetKey(EKeys::Invalid);
	FKey AfterInvalid = Mapping.GetKey();
	return AfterFirst == EKeys::S && AfterRepeat == EKeys::S && Restored == EKeys::W && !AfterInvalid.IsValid();
}
/** @end */
/**
 * @begin add-modifier
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveAddModifierNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.add-modifier
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddModifierNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.AddModifier"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.AddModifierContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
	UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(Context, UInputModifierNegate::StaticClass(), FName("TestSource.Mapping.AddNegate"), true));
	UInputModifierScalar Scalar = Cast<UInputModifierScalar>(NewObject(Context, UInputModifierScalar::StaticClass(), FName("TestSource.Mapping.AddScalar"), true));
	if (Negate == nullptr || Scalar == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Modifier is null");
	}
	Mapping.AddModifier(Negate);
	int32 AfterFirst = Mapping.GetModifierCount();
	Mapping.AddModifier(Negate);
	int32 AfterRepeat = Mapping.GetModifierCount();
	Mapping.AddModifier(Scalar);
	int32 AfterSecond = Mapping.GetModifierCount();
	UInputModifier NullModifier = nullptr;
	Mapping.AddModifier(NullModifier);
	int32 AfterNull = Mapping.GetModifierCount();
	return AfterFirst == 1 && AfterRepeat == 2 && AfterSecond == 3 && AfterNull == 3;
}
/** @end */
/**
 * @begin clear-modifiers
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveClearModifiersNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.clear-modifiers
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveClearModifiersNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.ClearModifiers"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.ClearModifiersContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
	UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(Context, UInputModifierNegate::StaticClass(), FName("TestSource.Mapping.ClearNegate"), true));
	if (Negate == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Modifier is null");
	}
	Mapping.AddModifier(Negate);
	Mapping.ClearModifiers();
	int32 AfterClear = Mapping.GetModifierCount();
	Mapping.ClearModifiers();
	int32 AfterRepeat = Mapping.GetModifierCount();
	return AfterClear == 0 && AfterRepeat == 0;
}
/** @end */
/**
 * @begin add-trigger
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveAddTriggerNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.add-trigger
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddTriggerNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.AddTrigger"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.AddTriggerContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
	UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(Context, UInputTriggerDown::StaticClass(), FName("TestSource.Mapping.AddDown"), true));
	UInputTriggerPressed Pressed = Cast<UInputTriggerPressed>(NewObject(Context, UInputTriggerPressed::StaticClass(), FName("TestSource.Mapping.AddPressed"), true));
	if (Down == nullptr || Pressed == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Trigger is null");
	}
	Mapping.AddTrigger(Down);
	int32 AfterFirst = Mapping.GetTriggerCount();
	Mapping.AddTrigger(Down);
	int32 AfterRepeat = Mapping.GetTriggerCount();
	Mapping.AddTrigger(Pressed);
	int32 AfterSecond = Mapping.GetTriggerCount();
	UInputTrigger NullTrigger = nullptr;
	Mapping.AddTrigger(NullTrigger);
	int32 AfterNull = Mapping.GetTriggerCount();
	return AfterFirst == 1 && AfterRepeat == 2 && AfterSecond == 3 && AfterNull == 3;
}
/** @end */
/**
 * @begin clear-triggers
 * @summary results are setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveClearTriggersNominal
 * @summary results are setup failure.
 * @covers UInputMappingContext.clear-triggers
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveClearTriggersNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.ClearTriggers"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.ClearTriggersContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
	UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(Context, UInputTriggerDown::StaticClass(), FName("TestSource.Mapping.ClearDown"), true));
	if (Down == nullptr)
	{
		throw("TS_UInputMappingContext_MutationAndLifecycle_01 setup: required Trigger is null");
	}
	Mapping.AddTrigger(Down);
	Mapping.ClearTriggers();
	int32 AfterClear = Mapping.GetTriggerCount();
	Mapping.ClearTriggers();
	int32 AfterRepeat = Mapping.GetTriggerCount();
	return AfterClear == 0 && AfterRepeat == 0;
}
/** @end */
/**
 * @begin equality-host-x-x
 * @summary take ownership of the action.
 * @topic Unreal
 */
/**
 * @function ObserveEqualityNominal
 * @summary take ownership of the action.
 * @covers UInputMappingContext.equality
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEqualityNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.EqualityAction"), true));
	UInputAction OtherAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.EqualityOtherAction"), true));
	if (Action == nullptr || OtherAction == nullptr)
	{
		throw("TS_UInputMappingContext_Operators_01 setup: required Action is null");
	}
	FEnhancedActionKeyMapping Left(Action, EKeys::W);
	FEnhancedActionKeyMapping Right(Action, EKeys::W);
	FEnhancedActionKeyMapping DifferentKey(Action, EKeys::S);
	FEnhancedActionKeyMapping DifferentAction(OtherAction, EKeys::W);
	FEnhancedActionKeyMapping EmptyLeft;
	FEnhancedActionKeyMapping EmptyRight;
	return Left == Right &&
		!(Left == DifferentKey) &&
		!(Left == DifferentAction) &&
		!(Left == EmptyLeft) &&
		EmptyLeft == EmptyRight;
}
/** @end */
/**
 * @begin get-value-type
 * @summary Observe Input get value type behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetValueTypeNominal
 * @summary Observe Input get value type behavior.
 * @covers UInputMappingContext.get-value-type
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a
// later GetMapping(0).
// Boundary/ownership: GetMapping returns a reference into the context. Invalid
// indices follow the native TArray bounds policy. Null NewObject results are
// setup failure.
bool ObserveGetValueTypeNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.ValueType"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	EInputActionValueType DefaultType = Action.GetValueType();
	Action.SetValueType(EInputActionValueType::Axis2D);
	EInputActionValueType AxisType = Action.GetValueType();
	Action.SetValueType(EInputActionValueType::Boolean);
	EInputActionValueType BooleanType = Action.GetValueType();
	return DefaultType == EInputActionValueType::Boolean &&
		AxisType == EInputActionValueType::Axis2D &&
		BooleanType == EInputActionValueType::Boolean;
}
/** @end */
/**
 * @begin get-accumulation-behavior
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetAccumulationBehaviorNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-accumulation-behavior
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetAccumulationBehaviorNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.Accumulation"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	EInputActionAccumulationBehavior DefaultBehavior = Action.GetAccumulationBehavior();
	Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
	EInputActionAccumulationBehavior Cumulative = Action.GetAccumulationBehavior();
	Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::TakeHighestAbsoluteValue);
	EInputActionAccumulationBehavior Highest = Action.GetAccumulationBehavior();
	return DefaultBehavior == EInputActionAccumulationBehavior::TakeHighestAbsoluteValue &&
		Cumulative == EInputActionAccumulationBehavior::Cumulative &&
		Highest == EInputActionAccumulationBehavior::TakeHighestAbsoluteValue;
}
/** @end */
/**
 * @begin get-action-host
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetActionNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-action
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetActionNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.GetAction"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
	FEnhancedActionKeyMapping Empty;
	return Mapping.GetAction() == Action && Empty.GetAction() == nullptr;
}
/** @end */
/**
 * @begin get-key-host
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetKeyNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-key
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetKeyNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.GetKey"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
	FEnhancedActionKeyMapping Empty;
	return Mapping.GetKey() == EKeys::W && !Empty.GetKey().IsValid();
}
/** @end */
/**
 * @begin get-modifier-count
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetModifierCountNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-modifier-count
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetModifierCountNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.ModifierCount"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.ModifierCountContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
	int32 EmptyCount = Mapping.GetModifierCount();
	UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(Context, UInputModifierNegate::StaticClass(), FName("TestSource.Mapping.Negate"), true));
	if (Negate == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Modifier is null");
	}
	Mapping.AddModifier(Negate);
	int32 PopulatedCount = Mapping.GetModifierCount();
	return EmptyCount == 0 && PopulatedCount == 1;
}
/** @end */
/**
 * @begin get-trigger-count
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetTriggerCountNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-trigger-count
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetTriggerCountNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.TriggerCount"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.TriggerCountContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
	}
	FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
	int32 EmptyCount = Mapping.GetTriggerCount();
	UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(Context, UInputTriggerDown::StaticClass(), FName("TestSource.Mapping.Down"), true));
	if (Down == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Trigger is null");
	}
	Mapping.AddTrigger(Down);
	int32 PopulatedCount = Mapping.GetTriggerCount();
	return EmptyCount == 0 && PopulatedCount == 1;
}
/** @end */
/**
 * @begin has-mapping-for-input-action
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveHasMappingForInputActionNominal
 * @summary setup failure.
 * @covers UInputMappingContext.has-mapping-for-input-action
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveHasMappingForInputActionNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.HasMapping"), true));
	UInputAction Other = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.HasMappingOther"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.HasMappingContext"), true));
	if (Action == nullptr || Other == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
	}
	UInputAction NullAction = nullptr;
	bool bEmpty = Context.HasMappingForInputAction(Action);
	bool bNull = Context.HasMappingForInputAction(NullAction);
	Context.MapKey(Action, EKeys::W);
	bool bMapped = Context.HasMappingForInputAction(Action);
	bool bOther = Context.HasMappingForInputAction(Other);
	return !bEmpty && !bNull && bMapped && !bOther;
}
/** @end */
/**
 * @begin get-mapping-count
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetMappingCountNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-mapping-count
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetMappingCountNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.Count"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.CountContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
	}
	int32 EmptyCount = Context.GetMappingCount();
	Context.MapKey(Action, EKeys::W);
	int32 FirstCount = Context.GetMappingCount();
	Context.MapKey(Action, EKeys::S);
	int32 LastCount = Context.GetMappingCount();
	return EmptyCount == 0 && FirstCount == 1 && LastCount == 2;
}
/** @end */
/**
 * @begin get-mapping
 * @summary setup failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetMappingNominal
 * @summary setup failure.
 * @covers UInputMappingContext.get-mapping
 * @inputs UInputMappingContext values exercised by this observe
 * @return true when the observe comparison holds
 */
// a

bool ObserveGetMappingNominal()
{
	UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("TestSource.Mapping.GetMapping"), true));
	UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("TestSource.Mapping.GetMappingContext"), true));
	if (Action == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
	}
	if (Context == nullptr)
	{
		throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
	}
	Context.MapKey(Action, EKeys::W);
	Context.MapKey(Action, EKeys::S);
	FEnhancedActionKeyMapping& First = Context.GetMapping(0);
	FKey FirstKey = First.GetKey();
	First.SetKey(EKeys::A);
	FEnhancedActionKeyMapping& Alias = Context.GetMapping(0);
	FKey AliasKey = Alias.GetKey();
	FEnhancedActionKeyMapping& Last = Context.GetMapping(1);
	FKey LastKey = Last.GetKey();
	return FirstKey == EKeys::W && AliasKey == EKeys::A && LastKey == EKeys::S;
}
/** @end */
/**
 * @begin does-action-exist
 * @summary lookup is the legacy speech-mapping table.
 * @topic Unreal
 */
/**
 * @function ObserveDoesActionExistNominal
 * @summary lookup is the legacy speech-mapping table.
 * @covers UInputSettings.does-action-exist
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveDoesActionExistNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Behavior_01 setup: required Settings is null");
	}
	bool bMissing = Settings.DoesActionExist(FName("TestSource.MissingAction"));
	bool bNone = Settings.DoesActionExist(NAME_None);
	const TArray<FInputActionKeyMapping>& Mappings = Settings.GetActionMappings();
	if (Mappings.Num() > 0)
	{
		return !bMissing && !bNone && Settings.DoesActionExist(Mappings[0].ActionName);
	}
	return !bMissing && !bNone;
}
/** @end */
/**
 * @begin does-axis-exist
 * @summary lookup is the legacy speech-mapping table.
 * @topic Unreal
 */
/**
 * @function ObserveDoesAxisExistNominal
 * @summary lookup is the legacy speech-mapping table.
 * @covers UInputSettings.does-axis-exist
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveDoesAxisExistNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Behavior_01 setup: required Settings is null");
	}
	bool bMissing = Settings.DoesAxisExist(FName("TestSource.MissingAxis"));
	bool bNone = Settings.DoesAxisExist(NAME_None);
	const TArray<FInputAxisKeyMapping>& Mappings = Settings.GetAxisMappings();
	if (Mappings.Num() > 0)
	{
		return !bMissing && !bNone && Settings.DoesAxisExist(Mappings[0].AxisName);
	}
	return !bMissing && !bNone;
}
/** @end */
/**
 * @begin does-speech-exist
 * @summary lookup is the legacy speech-mapping table.
 * @topic Unreal
 */
/**
 * @function ObserveDoesSpeechExistNominal
 * @summary lookup is the legacy speech-mapping table.
 * @covers UInputSettings.does-speech-exist
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveDoesSpeechExistNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Behavior_01 setup: required Settings is null");
	}
	bool bMissing = Settings.DoesSpeechExist(FName("TestSource.MissingSpeech"));
	bool bNone = Settings.DoesSpeechExist(NAME_None);
	return !bMissing && !bNone;
}
/** @end */
/**
 * @begin get-unique-action-name
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetUniqueActionNameNominal
 * @summary failure.
 * @covers UInputSettings.get-unique-action-name
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetUniqueActionNameNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Queries_01 setup: required Settings is null");
	}
	FName Unique = Settings.GetUniqueActionName(FName("TestSource.Action"));
	FName Again = Settings.GetUniqueActionName(FName("TestSource.Action"));
	FName FromNone = Settings.GetUniqueActionName(NAME_None);
	return !Unique.IsNone() && !Again.IsNone() && FromNone != Unique;
}
/** @end */
/**
 * @begin get-unique-axis-name
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetUniqueAxisNameNominal
 * @summary failure.
 * @covers UInputSettings.get-unique-axis-name
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetUniqueAxisNameNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Queries_01 setup: required Settings is null");
	}
	FName Unique = Settings.GetUniqueAxisName(FName("TestSource.Axis"));
	FName Again = Settings.GetUniqueAxisName(FName("TestSource.Axis"));
	FName FromNone = Settings.GetUniqueAxisName(NAME_None);
	return !Unique.IsNone() && !Again.IsNone() && FromNone != Unique;
}
/** @end */
/**
 * @begin get-action-mappings
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetActionMappingsNominal
 * @summary failure.
 * @covers UInputSettings.get-action-mappings
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetActionMappingsNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Queries_01 setup: required Settings is null");
	}
	const TArray<FInputActionKeyMapping>& Mappings = Settings.GetActionMappings();
	const TArray<FInputActionKeyMapping>& Alias = Settings.GetActionMappings();
	int32 Count = Mappings.Num();
	if (Count > 0)
	{
		return Count == Alias.Num() && Mappings[0].ActionName == Alias[0].ActionName;
	}
	return Count == Alias.Num();
}
/** @end */
/**
 * @begin get-axis-mappings
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetAxisMappingsNominal
 * @summary failure.
 * @covers UInputSettings.get-axis-mappings
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetAxisMappingsNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Queries_01 setup: required Settings is null");
	}
	const TArray<FInputAxisKeyMapping>& Mappings = Settings.GetAxisMappings();
	const TArray<FInputAxisKeyMapping>& Alias = Settings.GetAxisMappings();
	int32 Count = Mappings.Num();
	if (Count > 0)
	{
		return Count == Alias.Num() && Mappings[0].AxisName == Alias[0].AxisName;
	}
	return Count == Alias.Num();
}
/** @end */
/**
 * @begin get-speech-mappings
 * @summary failure.
 * @topic Unreal
 */
/**
 * @function ObserveGetSpeechMappingsNominal
 * @summary failure.
 * @covers UInputSettings.get-speech-mappings
 * @inputs UInputSettings values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetSpeechMappingsNominal()
{
	UInputSettings Settings = UInputSettings::GetInputSettings();
	if (Settings == nullptr)
	{
		throw("TS_UInputSettings_Queries_01 setup: required Settings is null");
	}
	const TArray<FInputActionSpeechMapping>& Mappings = Settings.GetSpeechMappings();
	const TArray<FInputActionSpeechMapping>& Alias = Settings.GetSpeechMappings();
	int32 Count = Mappings.Num();
	return Count == Alias.Num();
}
/** @end */
