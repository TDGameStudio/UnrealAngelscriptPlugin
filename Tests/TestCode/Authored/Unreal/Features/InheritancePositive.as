/**
 * @summary Migrated Features InheritancePositive scenarios (46 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin default-arguments-override-and-named-mix
 * @summary Default, positional-override and named-partial arguments on a three-parameter formatter. C++ ExecuteIntFunction reads RunDefault, RunOverride and RunNamedPartial by those names, so they are kept. The extra observers.
 */
namespace InheritanceTest
{
	// Pack three integers as A*100 + B*10 + C, defaulting B to 5 and C to 9.
	UFUNCTION()
	int Format(int A, int B = 5, int C = 9)
	{
		return A * 100 + B * 10 + C;
	}

	// Observe the all-default path: Format(1) uses B=5 and C=9.
	UFUNCTION()
	int RunDefault()
	{
		return Format(1);
	}

	// Observe a positional override of B, leaving C at its default.
	UFUNCTION()
	int RunOverride()
	{
		return Format(1, 2);
	}

	// Observe a named-partial call that sets A and C and keeps default B.
	UFUNCTION()
	int RunNamedPartial()
	{
		return Format(A: 1, C: 3);
	}

	// Observe the zero-A boundary with default B and C.
	UFUNCTION()
	int FormatZeroA()
	{
		return Format(0);
	}

	// Observe an explicit override of B and C to zero.
	UFUNCTION()
	int FormatExplicitZeros()
	{
		return Format(1, 0, 0);
	}
}
/** @end */

/**
 * @begin begin-play-calls-another-script-u-function
 * @summary BeginPlay dispatches another script UFUNCTION that writes ScriptDispatchObserved. C++ verifies the count is 1 after BeginPlay. Direct RecordDispatch and copy independence cover the empty and second-instance boundaries.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestScriptActorBeginPlayCallsAnotherScriptUFunction : AActor
{
	UPROPERTY()
	int ScriptDispatchObserved = 0;

	// Record that a script UFUNCTION ran by setting ScriptDispatchObserved to 1.
	UFUNCTION()
	void RecordDispatch()
	{
		ScriptDispatchObserved = 1;
	}

	// WorldStory: BeginPlay calls RecordDispatch.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RecordDispatch();
	}

	// Observe that a locally constructed actor has not recorded a dispatch.
	UFUNCTION()
	bool DefaultZero()
	{
		return ScriptDispatchObserved == 0;
	}

	// Observe RecordDispatch writing ScriptDispatchObserved on this instance.
	UFUNCTION()
	int DirectRecord()
	{
		RecordDispatch();
		return ScriptDispatchObserved;
	}

	// Observe that recording on this instance leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ATestScriptActorBeginPlayCallsAnotherScriptUFunction Second)
	{
		if (Second == nullptr)
		{
			throw("BeginPlayCallsAnotherScriptUFunction setup: required Second is null");
		}
		RecordDispatch();
		if (ScriptDispatchObserved != 1)
		{
			return false;
		}
		return Second.ScriptDispatchObserved == 0;
	}
}
/** @end */

/**
 * @begin begin-play-runs-in-world
 * @summary A BeginPlay override that writes BeginPlayObserved. C++ verifies the count is 1 after the world has begun play. The observer covers the pre-BeginPlay zero.
 * @topic BeginPlay
 */
UCLASS()
class ATestScriptActorBeginPlayRunsInWorld : AActor
{
	UPROPERTY()
	int BeginPlayObserved = 0;

	// WorldStory: BeginPlay records that the world dispatched it.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayObserved = 1;
	}

	// Observe that a locally constructed actor has not begun play.
	UFUNCTION()
	bool DefaultZero()
	{
		return BeginPlayObserved == 0;
	}

	// Observe the BeginPlayObserved value after the world has begun play.
	UFUNCTION()
	int AfterBeginPlay()
	{
		return BeginPlayObserved;
	}
}
/** @end */

/**
 * @begin blueprint-override-begin-play-tick-and-super-execute
 * @summary BlueprintOverride BeginPlay/Tick Super chain. C++ verifies after BeginPlay and two 0.025 ticks: BeginPlayCount==1, ChildBeginPlayCount==1, TickCount==2, ChildTickCount==2, LastDeltaMillis==25. Tick(0.0) is the zero-delta.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageUFunctionOverrideBase : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	int LastDeltaMillis = 0;

	// WorldStory: base BeginPlay increments BeginPlayCount.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
	}

	// WorldStory: base Tick increments TickCount.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}
}

UCLASS()
class ACoverageUFunctionOverrideChild : ACoverageUFunctionOverrideBase
{
	UPROPERTY()
	int ChildBeginPlayCount = 0;

	UPROPERTY()
	int ChildTickCount = 0;

	// WorldStory: child BeginPlay calls Super then increments ChildBeginPlayCount.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();
		ChildBeginPlayCount += 1;
	}

	// WorldStory: child Tick calls Super then records LastDeltaMillis.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		Super::Tick(DeltaSeconds);
		ChildTickCount += 1;
		LastDeltaMillis = int(DeltaSeconds * 1000.0f);
	}

	// Observe that a locally constructed child has not begun play or ticked.
	UFUNCTION()
	int CountersBeforeBeginPlay()
	{
		return BeginPlayCount + TickCount + ChildBeginPlayCount + ChildTickCount + LastDeltaMillis;
	}

	// Observe Tick(0.0) writing LastDeltaMillis to 0.
	UFUNCTION()
	int TickZeroDeltaBoundary()
	{
		Tick(0.0f);
		return LastDeltaMillis;
	}

	// Observe the Super chain after BeginPlay and two 0.025 ticks.
	UFUNCTION()
	bool AfterBeginPlayAndTwoTicks()
	{
		if (BeginPlayCount != 1)
		{
			return false;
		}
		if (ChildBeginPlayCount != 1)
		{
			return false;
		}
		if (TickCount != 2)
		{
			return false;
		}
		if (ChildTickCount != 2)
		{
			return false;
		}
		return LastDeltaMillis == 25;
	}
}
/** @end */

/**
 * @begin blueprint-override-inheritance-metadata-matrix
 * @summary BlueprintOverride metadata plus virtual dispatch. C++ verifies DecoratedCompute(20,"direct")==30, DispatchDecoratedCompute(32,"dispatch")==42, BaseCallCount==0, ChildCallCount==2 and LastLabel=="dispatch:child". The.
 */
UCLASS()
class ACoverageUFunctionMetadataBase : AActor
{
	UPROPERTY()
	int BaseCallCount = 0;

	UPROPERTY()
	int ChildCallCount = 0;

	UPROPERTY()
	FString LastLabel;

	// Parent BlueprintEvent whose metadata is copied onto the override.
	UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|Override", meta=(DisplayName="Decorated Compute", Keywords="coverage override metadata", AdvancedDisplay="Label", ToolTip="Parent metadata copied to override"))
	int DecoratedCompute(int Value, FString Label)
	{
		BaseCallCount += 1;
		LastLabel = Label;
		return Value + 1;
	}

	// Dispatch through the virtual DecoratedCompute so the child override is hit.
	UFUNCTION(BlueprintCallable, Category="Coverage|Override")
	int DispatchDecoratedCompute(int Value, FString Label)
	{
		return DecoratedCompute(Value, Label);
	}
}

UCLASS()
class ACoverageUFunctionMetadataChild : ACoverageUFunctionMetadataBase
{
	// Child BlueprintOverride that replaces the parent body.
	UFUNCTION(BlueprintOverride)
	int DecoratedCompute(int Value, FString Label)
	{
		ChildCallCount += 1;
		LastLabel = Label + ":child";
		return Value + 10;
	}

	// Observe a direct child DecoratedCompute(20, "direct").
	UFUNCTION()
	int DirectChild()
	{
		return DecoratedCompute(20, "direct");
	}

	// Observe DispatchDecoratedCompute(32, "dispatch") hitting the child.
	UFUNCTION()
	int DispatchChild()
	{
		return DispatchDecoratedCompute(32, "dispatch");
	}

	// Observe that two child dispatches leave BaseCallCount at 0.
	UFUNCTION()
	bool DispatchState()
	{
		DecoratedCompute(20, "direct");
		DispatchDecoratedCompute(32, "dispatch");
		if (BaseCallCount != 0)
		{
			return false;
		}
		if (ChildCallCount != 2)
		{
			return false;
		}
		return LastLabel == "dispatch:child";
	}

	// Observe DecoratedCompute with an empty Label.
	UFUNCTION()
	FString EmptyLabelBoundary()
	{
		DecoratedCompute(0, "");
		return LastLabel;
	}
}
/** @end */

/**
 * @begin blueprint-override-native-actor-event-parameter-matrix
 * @summary Native actor event BlueprintOverride parameter matrix. C++ verifies OnReset ResetCount==1, self EndOverlap LastReason==22, ReadTransformByConstRef(10,20,12) LastTransformScore==42, and Destroy EndPlayCount==1.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionNativeEventActor : AActor
{
	UPROPERTY()
	int ConstructionCount = 0;

	UPROPERTY()
	int DestroyedCount = 0;

	UPROPERTY()
	int EndPlayCount = 0;

	UPROPERTY()
	int ResetCount = 0;

	UPROPERTY()
	int LastReason = -1;

	UPROPERTY()
	int LastTransformScore = 0;

	// WorldStory: UserConstructionScript increments ConstructionCount.
	UFUNCTION(BlueprintOverride)
	void UserConstructionScript()
	{
		ConstructionCount += 1;
	}

	// WorldStory: ActorBeginOverlap records 11 when OtherActor is this.
	UFUNCTION(BlueprintOverride)
	void ActorBeginOverlap(AActor OtherActor)
	{
		LastReason = OtherActor == this ? 11 : -11;
	}

	// WorldStory: ActorEndOverlap records 22 when OtherActor is this.
	UFUNCTION(BlueprintOverride)
	void ActorEndOverlap(AActor OtherActor)
	{
		LastReason = OtherActor == this ? 22 : -22;
	}

	// WorldStory: EndPlay increments EndPlayCount and stores the reason.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		EndPlayCount += 1;
		LastReason = int(EndPlayReason);
	}

	// WorldStory: Destroyed increments DestroyedCount.
	UFUNCTION(BlueprintOverride)
	void Destroyed()
	{
		DestroyedCount += 1;
	}

	// WorldStory: OnReset increments ResetCount.
	UFUNCTION(BlueprintOverride)
	void OnReset()
	{
		ResetCount += 1;
	}

	// Read a const-ref transform into LastTransformScore as X+Y+Z.
	UFUNCTION(BlueprintCallable, Category="Coverage|NativeEvents")
	void ReadTransformByConstRef(const FTransform&in Transform)
	{
		FVector Location = Transform.GetLocation();
		LastTransformScore = int(Location.X + Location.Y + Location.Z);
	}

	// Observe that a locally constructed actor has not been notified.
	UFUNCTION()
	int CountersBeforeNotify()
	{
		return DestroyedCount + EndPlayCount + ResetCount + LastTransformScore;
	}

	// Observe a self BeginOverlap writing LastReason 11.
	UFUNCTION()
	int SelfBeginOverlapReason()
	{
		ActorBeginOverlap(this);
		return LastReason;
	}

	// Observe a self EndOverlap writing LastReason 22.
	UFUNCTION()
	int SelfEndOverlapReason()
	{
		ActorEndOverlap(this);
		return LastReason;
	}

	// Observe OnReset incrementing ResetCount.
	UFUNCTION()
	int OnResetCount()
	{
		OnReset();
		return ResetCount;
	}

	// Observe ReadTransformByConstRef writing LastTransformScore.
	UFUNCTION()
	int ConstRefTransformScore(FTransform Transform)
	{
		ReadTransformByConstRef(Transform);
		return LastTransformScore;
	}

	// Observe a zero transform scoring 0.
	UFUNCTION()
	int ZeroTransformScoreBoundary()
	{
		FTransform Transform;
		ReadTransformByConstRef(Transform);
		return LastTransformScore;
	}
}
/** @end */

/**
 * @begin blueprint-override-out-parameter-and-super-matrix
 * @summary BlueprintOverride out-param plus Super writeback. C++ verifies ComputeOutValue(20,"abc") return 51 out 27, DispatchOutValue(15,"abcd") return 43 out 23, and BaseCallCount==2 ChildCallCount==2. Input 0 / empty Label is.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionOutOverrideBase : AActor
{
	UPROPERTY()
	int BaseCallCount = 0;

	UPROPERTY()
	int ChildCallCount = 0;

	UPROPERTY()
	int LastOutValue = 0;

	// Parent BlueprintEvent that writes OutValue = Input + Label.Len() and returns OutValue + 1.
	UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|OutOverride", meta=(AdvancedDisplay="Label", DisplayName="Compute Out Value"))
	int ComputeOutValue(int Input, FString Label, int&out OutValue)
	{
		BaseCallCount += 1;
		OutValue = Input + Label.Len();
		LastOutValue = OutValue;
		return OutValue + 1;
	}

	// Dispatch through the virtual ComputeOutValue so the child override is hit.
	UFUNCTION(BlueprintCallable, Category="Coverage|OutOverride")
	int DispatchOutValue(int Input, FString Label, int&out OutValue)
	{
		return ComputeOutValue(Input, Label, OutValue);
	}
}

UCLASS()
class ACoverageUFunctionOutOverrideChild : ACoverageUFunctionOutOverrideBase
{
	// Child BlueprintOverride that Super-calls then adds 4 to the parent out value.
	UFUNCTION(BlueprintOverride)
	int ComputeOutValue(int Input, FString Label, int&out OutValue)
	{
		ChildCallCount += 1;

		int ParentOut = 0;
		int ParentReturn = Super::ComputeOutValue(Input, Label, ParentOut);
		OutValue = ParentOut + 4;
		LastOutValue = OutValue;
		return ParentReturn + OutValue;
	}

	// Observe ComputeOutValue(20, "abc") return 51.
	UFUNCTION()
	int DirectReturn()
	{
		int OutValue = 0;
		return ComputeOutValue(20, "abc", OutValue);
	}

	// Observe ComputeOutValue(20, "abc") writing out 27.
	UFUNCTION()
	int DirectOut()
	{
		int OutValue = 0;
		ComputeOutValue(20, "abc", OutValue);
		return OutValue;
	}

	// Observe DispatchOutValue(15, "abcd") return 43.
	UFUNCTION()
	int DispatchReturn()
	{
		int OutValue = 0;
		return DispatchOutValue(15, "abcd", OutValue);
	}

	// Observe DispatchOutValue(15, "abcd") writing out 23.
	UFUNCTION()
	int DispatchOut()
	{
		int OutValue = 0;
		DispatchOutValue(15, "abcd", OutValue);
		return OutValue;
	}

	// Observe ComputeOutValue(0, "") writing the Super path boundary.
	UFUNCTION()
	int ZeroInputEmptyLabelOut()
	{
		int OutValue = 0;
		ComputeOutValue(0, "", OutValue);
		return OutValue;
	}
}
/** @end */

/**
 * @begin child-surface-includes-parent-methods
 * @summary A native child interface exposes inherited parent methods. C++ verifies after BeginPlay: ChildCastWorked==1, ChildParentResult==7, ChildAdjustedValue==29, ChildOwnResult==11 and NativeMarker==n"ChildRoute".
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativeInheritedChildSurface : AActor, UAngelscriptNativeChildInterface
{
	UPROPERTY()
	int ChildCastWorked = 0;

	UPROPERTY()
	int ChildParentResult = 0;

	UPROPERTY()
	int ChildAdjustedValue = 0;

	UPROPERTY()
	int ChildOwnResult = 0;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	// Native parent interface GetNativeValue implementation.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 7;
	}

	// Native parent interface SetNativeMarker implementation.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Native parent interface AdjustNativeValue implementation.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// Native child interface GetChildValue implementation.
	UFUNCTION()
	int GetChildValue() const
	{
		return 11;
	}

	// WorldStory: BeginPlay casts to the child interface and exercises inherited methods.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeChildInterface ChildRef = Cast<UAngelscriptNativeChildInterface>(Self);
		if (ChildRef == nullptr)
		{
			return;
		}

		ChildCastWorked = 1;
		ChildParentResult = ChildRef.GetNativeValue();
		int Value = 20;
		ChildRef.AdjustNativeValue(9, Value);
		ChildAdjustedValue = Value;
		ChildOwnResult = ChildRef.GetChildValue();
		ChildRef.SetNativeMarker(n"ChildRoute");
	}

	// Observe that a locally constructed actor has not begun play.
	UFUNCTION()
	int BeforeBeginPlay()
	{
		return ChildCastWorked + ChildParentResult + ChildAdjustedValue + ChildOwnResult;
	}

	// Observe the child surface after BeginPlay.
	UFUNCTION()
	bool AfterBeginPlay()
	{
		if (ChildCastWorked != 1)
		{
			return false;
		}
		if (ChildParentResult != 7)
		{
			return false;
		}
		if (ChildAdjustedValue != 29)
		{
			return false;
		}
		if (ChildOwnResult != 11)
		{
			return false;
		}
		return NativeMarker == n"ChildRoute";
	}

	// Observe GetNativeValue directly on the implementer.
	UFUNCTION()
	int DirectNativeValue()
	{
		return GetNativeValue();
	}

	// Observe the default NativeMarker.
	UFUNCTION()
	FName EmptyMarkerDefault()
	{
		return NativeMarker;
	}
}
/** @end */

/**
 * @begin const-blueprint-pure-override-matrix
 * @summary Const BlueprintPure override dispatch. C++ verifies ComputePureValue(4,4)==42 and DispatchPureValue(5,-3)==42 with StoredValue default 7. Default Bias and zero Scale are the extra boundaries.
 */
UCLASS()
class ACoverageUFunctionPureOverrideBase : AActor
{
	UPROPERTY()
	int StoredValue = 7;

	// Parent const BlueprintPure event: StoredValue * Scale + Bias.
	UFUNCTION(BlueprintPure, BlueprintEvent, Category="Coverage|PureOverride", meta=(DisplayName="Compute Pure Value", CompactNodeTitle="PURE", AdvancedDisplay="Bias"))
	int ComputePureValue(int Scale, int Bias = 1) const
	{
		return StoredValue * Scale + Bias;
	}

	// Dispatch through the virtual ComputePureValue so the child override is hit.
	UFUNCTION(BlueprintCallable, Category="Coverage|PureOverride")
	int DispatchPureValue(int Scale, int Bias = 1) const
	{
		return ComputePureValue(Scale, Bias);
	}
}

UCLASS()
class ACoverageUFunctionPureOverrideChild : ACoverageUFunctionPureOverrideBase
{
	// Child const BlueprintOverride that adds 10 to the parent formula.
	UFUNCTION(BlueprintOverride)
	int ComputePureValue(int Scale, int Bias = 1) const
	{
		return StoredValue * Scale + Bias + 10;
	}

	// Observe ComputePureValue(4, 4) on the child.
	UFUNCTION()
	int Direct()
	{
		return ComputePureValue(4, 4);
	}

	// Observe DispatchPureValue(5, -3) on the child.
	UFUNCTION()
	int Dispatch()
	{
		return DispatchPureValue(5, -3);
	}

	// Observe ComputePureValue(4) using the default Bias.
	UFUNCTION()
	int DefaultBias()
	{
		return ComputePureValue(4);
	}

	// Observe ComputePureValue(0, 0) at the zero Scale boundary.
	UFUNCTION()
	int ZeroScaleBoundary()
	{
		return ComputePureValue(0, 0);
	}
}
/** @end */

/**
 * @begin cross-instance-call-does-not-leak-state
 * @summary A cross-instance UFUNCTION call must not leak LocalState. C++ wires TargetActor and after BeginPlay verifies Source LocalState==11 and Target LocalState==29. An empty target leaves LocalState at 11.
 * @topic BeginPlay
 */
UCLASS()
class ATestScriptActorCrossInstanceCallDoesNotLeakState : AActor
{
	UPROPERTY()
	ATestScriptActorCrossInstanceCallDoesNotLeakState TargetActor;

	UPROPERTY()
	int LocalState = 0;

	// Receive a signal from another instance by writing LocalState to 29.
	UFUNCTION()
	void ReceiveSignal()
	{
		LocalState = 29;
	}

	// WorldStory: BeginPlay sets LocalState to 11 and optionally signals the target.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		LocalState = 11;
		if (TargetActor != null)
		{
			TargetActor.ReceiveSignal();
		}
	}

	// Observe that a locally constructed actor has no target and zero state.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (TargetActor != nullptr)
		{
			return false;
		}
		return LocalState == 0;
	}

	// Observe LocalState after BeginPlay or a direct ReceiveSignal.
	UFUNCTION()
	int ObservedLocalState()
	{
		return LocalState;
	}

	// Observe ReceiveSignal writing LocalState on this instance.
	UFUNCTION()
	int ReceiveSignalDirect()
	{
		ReceiveSignal();
		return LocalState;
	}
}
/** @end */

/**
 * @begin custom-component-lifecycle-super-calls
 * @summary Component Super:: BeginPlay and Tick. C++ verifies after spawn+BeginPlay+two 0.025 ticks: SuperProbe BaseBeginPlayCount==1, DerivedBeginPlayCount==1, BaseTickCount==2, DerivedTickCount==2, LastDeltaMillis==25. Tick(0) is.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageBaseLifecycleSuperComponent : UActorComponent
{
	UPROPERTY()
	int BaseBeginPlayCount = 0;

	UPROPERTY()
	int BaseTickCount = 0;

	// WorldStory: base component BeginPlay increments BaseBeginPlayCount.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BaseBeginPlayCount++;
	}

	// WorldStory: base component Tick increments BaseTickCount.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		BaseTickCount++;
	}
}

UCLASS()
class UCoverageDerivedLifecycleSuperComponent : UCoverageBaseLifecycleSuperComponent
{
	UPROPERTY()
	int DerivedBeginPlayCount = 0;

	UPROPERTY()
	int DerivedTickCount = 0;

	UPROPERTY()
	int LastDeltaMillis = 0;

	// WorldStory: derived BeginPlay Super-calls then increments DerivedBeginPlayCount.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();
		DerivedBeginPlayCount++;
	}

	// WorldStory: derived Tick Super-calls then records LastDeltaMillis.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		Super::Tick(DeltaTime);
		DerivedTickCount++;
		LastDeltaMillis = int(DeltaTime * 1000.0f);
	}

	// Observe BeginPlay Super counts packed as Base*10 + Derived.
	UFUNCTION()
	int BeginPlayCounts()
	{
		BeginPlay();
		return BaseBeginPlayCount * 10 + DerivedBeginPlayCount;
	}

	// Observe Tick(0.0) writing LastDeltaMillis to 0.
	UFUNCTION()
	int ZeroDeltaTick()
	{
		Tick(0.0f);
		return LastDeltaMillis;
	}

	// Observe Tick(0.025) writing LastDeltaMillis to 25.
	UFUNCTION()
	int TwentyFiveMillisTick()
	{
		Tick(0.025f);
		return LastDeltaMillis;
	}
}

UCLASS()
class ACoverageComponentLifecycleSuperActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageDerivedLifecycleSuperComponent SuperProbe;

	// Observe that a locally constructed actor has a null or zeroed SuperProbe.
	UFUNCTION()
	bool ActorDefaultEmpty()
	{
		if (SuperProbe == nullptr)
		{
			return true;
		}
		if (SuperProbe.BaseBeginPlayCount != 0)
		{
			return false;
		}
		return SuperProbe.LastDeltaMillis == 0;
	}
}
/** @end */

/**
 * @begin custom-component-reuse-inheritance-and-instantiation
 * @summary Reusable default versus runtime component. C++ verifies after BeginPlay both flags true and CombinedValue==30 (ComputeDerivedValue 10+5 twice). CombinedValue is 0 and both flags false before BeginPlay.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageReusableBaseComponent : UActorComponent
{
	UPROPERTY()
	int BaseValue = 10;

	// Return BaseValue from the reusable base component.
	UFUNCTION()
	int ComputeValue()
	{
		return BaseValue;
	}
}

UCLASS()
class UCoverageReusableDerivedComponent : UCoverageReusableBaseComponent
{
	UPROPERTY()
	int DerivedValue = 5;

	// Return ComputeValue() + DerivedValue from the reusable derived component.
	UFUNCTION()
	int ComputeDerivedValue()
	{
		return ComputeValue() + DerivedValue;
	}

	// Observe ComputeDerivedValue at the default DerivedValue.
	UFUNCTION()
	int DefaultComputeDerived()
	{
		return ComputeDerivedValue();
	}

	// Observe ComputeDerivedValue after DerivedValue is zeroed.
	UFUNCTION()
	int ZeroDerivedBoundary()
	{
		DerivedValue = 0;
		return ComputeDerivedValue();
	}
}

UCLASS()
class ACoverageComponentReusableActor : AActor
{
	UPROPERTY(DefaultComponent)
	UCoverageReusableDerivedComponent DefaultReusable;

	UPROPERTY()
	UCoverageReusableDerivedComponent DynamicReusable;

	UPROPERTY()
	bool DefaultComponentValid = false;

	UPROPERTY()
	bool DynamicComponentValid = false;

	UPROPERTY()
	int CombinedValue = 0;

	// WorldStory: BeginPlay creates a dynamic component and sums both ComputeDerivedValue results.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DynamicReusable = UCoverageReusableDerivedComponent::Create(this, n"DynamicReusable");

		DefaultComponentValid = DefaultReusable != nullptr;
		DynamicComponentValid = DynamicReusable != nullptr && DynamicReusable != DefaultReusable;

		if (DefaultReusable != nullptr && DynamicReusable != nullptr)
		{
			DefaultReusable.DerivedValue = 5;
			DynamicReusable.DerivedValue = 5;
			CombinedValue = DefaultReusable.ComputeDerivedValue() + DynamicReusable.ComputeDerivedValue();
		}
	}

	// Observe that a locally constructed actor has not created the dynamic component.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (DefaultComponentValid)
		{
			return false;
		}
		if (DynamicComponentValid)
		{
			return false;
		}
		if (CombinedValue != 0)
		{
			return false;
		}
		return DynamicReusable == nullptr;
	}

	// Observe CombinedValue after BeginPlay creates the dynamic component.
	UFUNCTION()
	int BeginPlayCombined()
	{
		BeginPlay();
		return CombinedValue;
	}
}
/** @end */

/**
 * @begin default-keyword-override
 * @summary Default keyword on a single class and on a leaf. C++ CDO Health==200, Speed==600, Name=="Single". The leaf InheritedHealth remains 100 (documented CDO boundary) while Armor==50.
 * @topic Deferred
 */
UCLASS()
class ACoverageClassFeaturesSingleDefaultActor : AActor
{
	UPROPERTY()
	int Health = 100;

	UPROPERTY()
	float Speed = 500.0f;

	UPROPERTY()
	FString Name = "Base";

	default Health = 200;
	default Speed = 600.0f;
	default Name = "Single";

	// Observe the default Health written by the default keyword.
	UFUNCTION()
	int DefaultHealth()
	{
		return Health;
	}

	// Observe the default Speed written by the default keyword.
	UFUNCTION()
	float DefaultSpeed()
	{
		return Speed;
	}

	// Observe the default Name written by the default keyword.
	UFUNCTION()
	FString DefaultName()
	{
		return Name;
	}

	// Observe that zeroing this instance leaves another actor at its defaults.
	UFUNCTION()
	bool CopyIndependence(ACoverageClassFeaturesSingleDefaultActor Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultKeywordOverride setup: required Second is null");
		}
		Health = 0;
		Speed = 0.0f;
		Name = "";
		if (Health != 0)
		{
			return false;
		}
		if (Name.Len() != 0)
		{
			return false;
		}
		if (Second.Health != 200)
		{
			return false;
		}
		return Second.Name == "Single";
	}
}

UCLASS()
class ACoverageClassFeaturesInheritedDefaultBaseActor : AActor
{
	UPROPERTY()
	int InheritedHealth = 100;
}

UCLASS()
class ACoverageClassFeaturesInheritedDefaultLeafActor : ACoverageClassFeaturesInheritedDefaultBaseActor
{
	default InheritedHealth = 300;

	UPROPERTY()
	int Armor = 50;

	// Observe the documented CDO boundary: leaf InheritedHealth remains 100.
	UFUNCTION()
	int InheritedHealthCDOBoundary()
	{
		return InheritedHealth;
	}

	// Observe the leaf Armor default.
	UFUNCTION()
	int DefaultArmor()
	{
		return Armor;
	}
}
/** @end */

/**
 * @begin default-overrides-inline-initializer-priority
 * @summary A default keyword overrides the inline initializer. C++ GetScore returns 20 (default 20 beats inline 10). A zero assign and two locals cover independence.
 * @topic Deferred
 */
UCLASS()
class UDefaultPriorityCarrier : UObject
{
	UPROPERTY()
	int Score = 10;

	default Score = 20;

	// Read Score, which the default keyword sets to 20 on a fresh instance.
	UFUNCTION()
	int GetScore()
	{
		return Score;
	}

	// Observe that assigning Score to 0 is visible through GetScore.
	UFUNCTION()
	int ZeroBoundary()
	{
		Score = 0;
		return GetScore();
	}

	// Observe that writing Score on this instance leaves another carrier untouched.
	UFUNCTION()
	bool CopyIndependence(UDefaultPriorityCarrier Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultOverridesInlineInitializerPriority setup: required Second is null");
		}
		Score = 0;
		if (GetScore() != 0)
		{
			return false;
		}
		return Second.GetScore() == 20;
	}
}
/** @end */

/**
 * @begin default-statements-affect-component-cd-os
 * @summary Default statements write DefaultComponent CDO values. C++ verifies Sphere radius 128, Mesh hidden, CastShadow false and relative yaw 45. A zero radius mutation is copy-independent.
 * @topic Deferred
 */
UCLASS()
class AFunctionalDefaultOverrideActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Sphere;

	UPROPERTY(DefaultComponent, Attach = Sphere)
	UStaticMeshComponent Mesh;

	default Sphere.SphereRadius = 128.0;
	default Mesh.SetHiddenInGame(true);
	default Mesh.SetCastShadow(false);
	default Mesh.SetRelativeRotation(FRotator(0.0f, 45.0f, 0.0f));

	// Observe the Sphere CDO radius written by the default statement.
	UFUNCTION()
	float SphereRadius()
	{
		if (Sphere == nullptr)
		{
			throw("DefaultStatementsAffectComponentCDOs setup: required Sphere component is null");
		}
		return Sphere.SphereRadius;
	}

	// Observe the Mesh relative yaw written by the default statement.
	UFUNCTION()
	float MeshYaw()
	{
		if (Mesh == nullptr)
		{
			throw("DefaultStatementsAffectComponentCDOs setup: required Mesh component is null");
		}
		return Mesh.GetRelativeRotation().Yaw;
	}

	// Observe that zeroing this Sphere radius leaves another actor at 128.
	UFUNCTION()
	bool CopyIndependence(AFunctionalDefaultOverrideActor Second)
	{
		if (Second == nullptr || Sphere == nullptr || Second.Sphere == nullptr)
		{
			throw("DefaultStatementsAffectComponentCDOs setup: required actors are null");
		}
		Sphere.SphereRadius = 0.0;
		if (Math::Abs(Second.Sphere.SphereRadius - 128.0) >= 0.001)
		{
			return false;
		}
		return Math::Abs(Sphere.SphereRadius) < 0.001;
	}
}
/** @end */

/**
 * @begin destroyed-actor-invocation-fails-safely
 * @summary A script IsValid guard after DestroyActor. C++ destroys the target then calls TriggerCallAfterDestroy and verifies FailedSafelyObserved==1 and UnexpectedInvocationObserved==0. A live target still receives 33.
 * @topic Deferred
 */
UCLASS()
class ATestScriptActorDestroyedInvocationTarget : AActor
{
	UPROPERTY()
	int InvocationValue = 0;

	// Store a value received from the source actor.
	UFUNCTION()
	void ReceiveInvocation(int Value)
	{
		InvocationValue = Value;
	}

	// Observe the default InvocationValue on a locally constructed target.
	UFUNCTION()
	int DefaultInvocationValue()
	{
		return InvocationValue;
	}
}

UCLASS()
class ATestScriptActorDestroyedInvocationSource : AActor
{
	UPROPERTY()
	ATestScriptActorDestroyedInvocationTarget TargetActor;

	UPROPERTY()
	int FailedSafelyObserved = 0;

	UPROPERTY()
	int UnexpectedInvocationObserved = 0;

	// Call the target only when it is still valid; otherwise record a safe failure.
	UFUNCTION()
	void TriggerCallAfterDestroy()
	{
		if (TargetActor == null || !IsValid(TargetActor))
		{
			FailedSafelyObserved = 1;
			return;
		}

		TargetActor.ReceiveInvocation(33);
		UnexpectedInvocationObserved = 1;
	}

	// Observe that an empty target fails safely and does not invoke.
	UFUNCTION()
	int EmptyTargetFailsSafely()
	{
		TriggerCallAfterDestroy();
		return FailedSafelyObserved;
	}

	// Observe that an empty target does not set UnexpectedInvocationObserved.
	UFUNCTION()
	int EmptyTargetDoesNotInvoke()
	{
		TriggerCallAfterDestroy();
		return UnexpectedInvocationObserved;
	}

	// Observe that a live target still receives 33.
	UFUNCTION()
	int LiveTargetValue()
	{
		if (TargetActor == nullptr)
		{
			throw("DestroyedActorInvocationFailsSafely setup: required live target is null");
		}
		TriggerCallAfterDestroy();
		return TargetActor.InvocationValue;
	}
}
/** @end */

/**
 * @begin inheritance-chain
 * @summary Super:: chain on RunChain. C++ verifies after ExecuteDeepChain: CallChain==1234 and BaseValue==1, while MidValue/DerivedValue/DeepValue stay 0 (documented deep-inheritance initializer boundary). ExecuteChain on derived.
 * @topic Deferred
 */
UCLASS()
class ACoverageClassFeaturesInheritanceBase : AActor
{
	UPROPERTY()
	int BaseValue = 1;

	UPROPERTY()
	int CallChain = 0;

	// Base RunChain step that appends digit 1.
	void RunChain()
	{
		CallChain = CallChain * 10 + 1;
	}
}

UCLASS()
class ACoverageClassFeaturesInheritanceMid : ACoverageClassFeaturesInheritanceBase
{
	UPROPERTY()
	int MidValue = 2;

	// Mid RunChain step that Super-calls then appends digit 2.
	void RunChain()
	{
		Super::RunChain();
		CallChain = CallChain * 10 + 2;
	}
}

UCLASS()
class ACoverageClassFeaturesInheritanceDerived : ACoverageClassFeaturesInheritanceMid
{
	UPROPERTY()
	int DerivedValue = 3;

	// Derived RunChain step that Super-calls then appends digit 3.
	void RunChain()
	{
		Super::RunChain();
		CallChain = CallChain * 10 + 3;
	}

	// Execute the Super chain through derived RunChain.
	UFUNCTION()
	void ExecuteChain()
	{
		RunChain();
	}

	// Observe ExecuteChain writing CallChain 123.
	UFUNCTION()
	int DerivedExecute()
	{
		ExecuteChain();
		return CallChain;
	}
}

UCLASS()
class ACoverageClassFeaturesInheritanceDeep : ACoverageClassFeaturesInheritanceDerived
{
	UPROPERTY()
	int DeepValue = 4;

	// Deep RunChain step that Super-calls then appends digit 4.
	void RunChain()
	{
		Super::RunChain();
		CallChain = CallChain * 10 + 4;
	}

	// Execute the Super chain through deep RunChain.
	UFUNCTION()
	void ExecuteDeepChain()
	{
		RunChain();
	}

	// Observe that a locally constructed deep actor has CallChain 0.
	UFUNCTION()
	int DefaultEmpty()
	{
		return CallChain;
	}

	// Observe ExecuteDeepChain writing CallChain 1234.
	UFUNCTION()
	int DeepExecute()
	{
		ExecuteDeepChain();
		return CallChain;
	}

	// Observe BaseValue on the deep actor.
	UFUNCTION()
	int ObservedBaseValue()
	{
		return BaseValue;
	}

	// Observe that executing this instance leaves another deep actor at CallChain 0.
	UFUNCTION()
	bool CopyIndependence(ACoverageClassFeaturesInheritanceDeep Second)
	{
		if (Second == nullptr)
		{
			throw("InheritanceChain setup: required Second is null");
		}
		ExecuteDeepChain();
		if (CallChain != 1234)
		{
			return false;
		}
		return Second.CallChain == 0;
	}
}
/** @end */

/**
 * @begin inheritance-child-overrides-blueprint-event
 * @summary A child BlueprintOverride replaces parent OnPickedUp. C++ verifies after child BeginPlay: ChildOnPickedUpCallCount==1, ChildLastCollectorHash==99, parent counts stay 0, PickupValue==10 and HealAmount==0 (current.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInhParentBase2 : AActor
{
	UPROPERTY()
	int PickupValue = 10;

	UPROPERTY()
	int OnPickedUpCallCount = 0;

	UPROPERTY()
	int LastPickedUpActorHash = 0;

	// Parent BlueprintEvent that records the collector hash.
	UFUNCTION(BlueprintEvent)
	void OnPickedUp(int CollectorHash)
	{
		OnPickedUpCallCount += 1;
		LastPickedUpActorHash = CollectorHash;
	}

	// WorldStory: parent BeginPlay dispatches OnPickedUp(42).
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnPickedUp(42);
	}

	// Observe that a parent instance still dispatches the parent OnPickedUp.
	UFUNCTION()
	int ParentStillDispatches()
	{
		OnPickedUp(42);
		return OnPickedUpCallCount;
	}
}

UCLASS()
class ATestInhHealthPickup2 : ATestInhParentBase2
{
	UPROPERTY()
	int HealAmount = 25;

	UPROPERTY()
	int ChildOnPickedUpCallCount = 0;

	UPROPERTY()
	int ChildLastCollectorHash = 0;

	default PickupValue = 25;

	// Child BlueprintOverride that replaces parent OnPickedUp.
	UFUNCTION(BlueprintOverride)
	void OnPickedUp(int CollectorHash)
	{
		ChildOnPickedUpCallCount += 1;
		ChildLastCollectorHash = CollectorHash;
	}

	// WorldStory: child BeginPlay dispatches OnPickedUp(99).
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnPickedUp(99);
	}

	// Observe the child override state after BeginPlay.
	UFUNCTION()
	bool AfterBeginPlay()
	{
		if (ChildOnPickedUpCallCount != 1)
		{
			return false;
		}
		if (ChildLastCollectorHash != 99)
		{
			return false;
		}
		if (OnPickedUpCallCount != 0)
		{
			return false;
		}
		if (LastPickedUpActorHash != 0)
		{
			return false;
		}
		if (PickupValue != 10)
		{
			return false;
		}
		return HealAmount == 0;
	}

	// Observe OnPickedUp(0) writing the zero collector boundary on the child.
	UFUNCTION()
	int ZeroCollectorBoundary()
	{
		OnPickedUp(0);
		return ChildLastCollectorHash;
	}
}
/** @end */

/**
 * @begin inheritance-parent-blueprint-event-dispatches
 * @summary A parent BlueprintEvent dispatched from BeginPlay. C++ verifies OnPickedUpCallCount==1, LastPickedUpActorHash==42 and PickupValue==10. A zero collector is the boundary.
 * @topic BeginPlay
 */
UCLASS()
class ATestInhParentBase1 : AActor
{
	UPROPERTY()
	int PickupValue = 10;

	UPROPERTY()
	int OnPickedUpCallCount = 0;

	UPROPERTY()
	int LastPickedUpActorHash = 0;

	// Parent BlueprintEvent that records the collector hash.
	UFUNCTION(BlueprintEvent)
	void OnPickedUp(int CollectorHash)
	{
		OnPickedUpCallCount += 1;
		LastPickedUpActorHash = CollectorHash;
	}

	// WorldStory: BeginPlay dispatches OnPickedUp(42).
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnPickedUp(42);
	}

	// Observe that a locally constructed actor has not dispatched OnPickedUp.
	UFUNCTION()
	int BeforeBeginPlay()
	{
		return OnPickedUpCallCount + LastPickedUpActorHash;
	}

	// Observe the default PickupValue.
	UFUNCTION()
	int DefaultPickupValue()
	{
		return PickupValue;
	}

	// Observe the parent event state after BeginPlay.
	UFUNCTION()
	bool AfterBeginPlay()
	{
		if (OnPickedUpCallCount != 1)
		{
			return false;
		}
		if (LastPickedUpActorHash != 42)
		{
			return false;
		}
		return PickupValue == 10;
	}

	// Observe OnPickedUp(0) writing the zero collector boundary.
	UFUNCTION()
	int ZeroCollectorBoundary()
	{
		OnPickedUp(0);
		return LastPickedUpActorHash;
	}
}
/** @end */

/**
 * @begin inheritance-process-event-dispatches-to-child-override
 * @summary ProcessEvent routes OnPickedUp to the child override. C++ verifies after ProcessEvent(777): ChildOnPickedUpCallCount==1, ChildLastCollectorHash==777 and parent OnPickedUpCallCount==0. Direct OnPickedUp(0) is the.
 */
UCLASS()
class ATestInhParentBase3 : AActor
{
	UPROPERTY()
	int OnPickedUpCallCount = 0;

	// Parent BlueprintEvent that would count if ProcessEvent did not hit the child.
	UFUNCTION(BlueprintEvent)
	void OnPickedUp(int CollectorHash)
	{
		OnPickedUpCallCount += 1;
	}
}

UCLASS()
class ATestInhHealthPickup3 : ATestInhParentBase3
{
	UPROPERTY()
	int ChildOnPickedUpCallCount = 0;

	UPROPERTY()
	int ChildLastCollectorHash = 0;

	// Child BlueprintOverride that ProcessEvent must dispatch to.
	UFUNCTION(BlueprintOverride)
	void OnPickedUp(int CollectorHash)
	{
		ChildOnPickedUpCallCount += 1;
		ChildLastCollectorHash = CollectorHash;
	}

	// Observe that a locally constructed child has not been dispatched.
	UFUNCTION()
	int Defaults()
	{
		return OnPickedUpCallCount + ChildOnPickedUpCallCount + ChildLastCollectorHash;
	}

	// Observe a direct OnPickedUp(777) writing the child hash.
	UFUNCTION()
	int Direct777()
	{
		OnPickedUp(777);
		return ChildLastCollectorHash;
	}

	// Observe that a child dispatch leaves the parent count at 0.
	UFUNCTION()
	int ParentStaysZero()
	{
		OnPickedUp(777);
		return OnPickedUpCallCount;
	}

	// Observe OnPickedUp(0) writing the zero collector boundary on the child.
	UFUNCTION()
	int ZeroCollectorBoundary()
	{
		OnPickedUp(0);
		return ChildLastCollectorHash;
	}
}
/** @end */

/**
 * @begin inherited-replication-lifetime-list
 * @summary Inherited Replicated and ReplicatedUsing properties. C++ verifies parent/child compile, ParentReplicatedValue COND_None, ParentTrackedValue RepNotify OnRep_ParentTrackedValue, and child OwnerOnly/SkipOwner RepNotify.
 * @topic Deferred
 */
UCLASS()
class ACoverageNetworkingReplicationParent : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated)
	int ParentReplicatedValue = 11;

	UPROPERTY(ReplicatedUsing=OnRep_ParentTrackedValue)
	int ParentTrackedValue = 12;

	// RepNotify for ParentTrackedValue.
	UFUNCTION()
	void OnRep_ParentTrackedValue()
	{
	}

	// Observe parent replicated defaults packed as ParentReplicatedValue*100 + ParentTrackedValue.
	UFUNCTION()
	int ParentDefault()
	{
		return ParentReplicatedValue * 100 + ParentTrackedValue;
	}
}

UCLASS()
class ACoverageNetworkingReplicationChild : ACoverageNetworkingReplicationParent
{
	UPROPERTY(Replicated, ReplicationCondition=OwnerOnly)
	int ChildOwnerOnlyValue = 21;

	UPROPERTY(ReplicatedUsing=OnRep_ChildTrackedValue, ReplicationCondition=SkipOwner)
	int ChildTrackedValue = 22;

	// RepNotify for ChildTrackedValue.
	UFUNCTION()
	void OnRep_ChildTrackedValue()
	{
	}

	// Observe child defaults packed as Parent*1000 + OwnerOnly*10 + Tracked.
	UFUNCTION()
	int ChildDefaults()
	{
		return ParentReplicatedValue * 1000 + ChildOwnerOnlyValue * 10 + ChildTrackedValue;
	}

	// Observe zeroing the replicated values on this child.
	UFUNCTION()
	int ZeroBoundary()
	{
		ParentReplicatedValue = 0;
		ChildOwnerOnlyValue = 0;
		ChildTrackedValue = 0;
		return ParentReplicatedValue + ChildOwnerOnlyValue + ChildTrackedValue;
	}

	// Observe that writing ParentReplicatedValue on this child leaves another child untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageNetworkingReplicationChild Second)
	{
		if (Second == nullptr)
		{
			throw("InheritedReplicationLifetimeList setup: required Second is null");
		}
		ParentReplicatedValue = 0;
		if (ParentReplicatedValue != 0)
		{
			return false;
		}
		return Second.ParentReplicatedValue == 11;
	}
}
/** @end */

/**
 * @begin inherits-begin-play
 * @summary A Blueprint child inherits a script BeginPlay that increments BeginPlayCount. C++ verifies the count is 1 after the BP child has begun play.
 * @topic BeginPlay
 */
UCLASS()
class ATestBPChildInheritsBeginPlayParent : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	// WorldStory: BeginPlay counts each dispatch so a Blueprint child inherits it.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
	}

	// Observe that a locally constructed parent has not begun play.
	UFUNCTION()
	int BeforeBeginPlay()
	{
		return BeginPlayCount;
	}

	// Observe BeginPlayCount after the world has begun play.
	UFUNCTION()
	int AfterBeginPlay()
	{
		return BeginPlayCount;
	}
}
/** @end */

/**
 * @begin inherits-tick
 * @summary A Blueprint child inherits a script Tick that increments TickCount. C++ verifies TickCount is at least DefaultTickCount (3) after world ticks. The zero-delta call still increments.
 * @topic Deferred
 */
UCLASS()
class ATestBPChildInheritsTickParent : AActor
{
	UPROPERTY()
	int TickCount = 0;

	// WorldStory: Tick counts each dispatch so a Blueprint child inherits it.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		TickCount += 1;
	}

	// Observe that a locally constructed parent has not ticked.
	UFUNCTION()
	int DefaultCount()
	{
		return TickCount;
	}

	// Observe that Tick(0.0) still increments the count.
	UFUNCTION()
	int ZeroDeltaBoundary()
	{
		Tick(0.0f);
		return TickCount;
	}

	// Observe TickCount after the world has ticked.
	UFUNCTION()
	int AfterWorldTicks()
	{
		return TickCount;
	}
}
/** @end */

/**
 * @begin is-a-baseline
 * @summary Empty-actor baseline (Before) of the IsA reload pair. C++ compiles ATestInheritanceIsABaseline before AnalyzeReloadFromMemory of the After program. The observer checks that a spawned instance is an AActor.
 */
UCLASS()
class ATestInheritanceIsABaseline : AActor
{
	// Observe that a spawned baseline instance is an AActor.
	UFUNCTION()
	bool SpawnedIsActor()
	{
		return IsA(AActor::StaticClass());
	}
}
/** @end */

/**
 * @begin is-a-derived-cast
 * @summary IsA/Cast After of the reload pair. C++ AnalyzeReloadFromMemory succeeds and requires a full reload. VerifyBaseCast returns 1 on a derived instance and 0 when the source is null.
 */
UCLASS()
class ATestInheritanceIsABase : AActor
{
}

UCLASS()
class ATestInheritanceIsADerived : ATestInheritanceIsABase
{
	// Cast this derived instance to the base class and report whether it succeeded.
	UFUNCTION()
	int VerifyBaseCast()
	{
		ATestInheritanceIsABase BaseRef = Cast<ATestInheritanceIsABase>(this);
		return BaseRef == null ? 0 : 1;
	}

	// Observe that casting a null source to the base class stays 0.
	UFUNCTION()
	int NullCastBoundary()
	{
		ATestInheritanceIsABase BaseRef = Cast<ATestInheritanceIsABase>(nullptr);
		return BaseRef == null ? 0 : 1;
	}
}
/** @end */

/**
 * @begin lifetime-script-replication-list-includes-inherited-replicated-properties
 * @summary Inherited plus child replicated UPROPERTY surface. C++ verifies ParentValue 7, ChildValue 11, ChildNotifiedValue 29 and OnRep_ChildNotifiedValue exists. Zeroing a copy is independent of a second instance.
 * @topic Deferred
 */
UCLASS()
class AReplicationParent : AActor
{
	default SetReplicates(true);

	UPROPERTY(Replicated)
	int ParentValue = 7;

	// Observe the parent replicated default.
	UFUNCTION()
	int ParentDefault()
	{
		return ParentValue;
	}
}

UCLASS()
class AReplicationChild : AReplicationParent
{
	UPROPERTY(Replicated)
	int ChildValue = 11;

	UPROPERTY(ReplicatedUsing=OnRep_ChildNotifiedValue)
	int ChildNotifiedValue = 29;

	// RepNotify for ChildNotifiedValue.
	UFUNCTION()
	void OnRep_ChildNotifiedValue()
	{
	}

	// Observe inherited and child replicated defaults.
	UFUNCTION()
	bool Defaults()
	{
		if (ParentValue != 7)
		{
			return false;
		}
		if (ChildValue != 11)
		{
			return false;
		}
		return ChildNotifiedValue == 29;
	}

	// Observe that zeroing this child leaves another child at its defaults.
	UFUNCTION()
	bool CopyIndependence(AReplicationChild Second)
	{
		if (Second == nullptr)
		{
			throw("LifetimeScriptReplicationListIncludesInheritedReplicatedProperties setup: required Second is null");
		}
		ParentValue = 0;
		ChildValue = 0;
		ChildNotifiedValue = 0;
		OnRep_ChildNotifiedValue();
		if (Second.ParentValue != 7)
		{
			return false;
		}
		if (Second.ChildValue != 11)
		{
			return false;
		}
		return Second.ChildNotifiedValue == 29;
	}
}
/** @end */

/**
 * @begin missing-function-reports-explicit-failure
 * @summary A missing UFUNCTION name fails closed while actor state stays readable. C++ compiles and spawns, then CallFunctionByNameWithArguments("DoesNotExist") returns false and StableValue stays 1. Copy independence covers a zero.
 * @topic Deferred
 */
UCLASS()
class ATestScriptActorMissingFunctionReportsExplicitFailure : AActor
{
	UPROPERTY()
	int StableValue = 1;

	// Observe the default StableValue that remains readable after a missing-name call.
	UFUNCTION()
	int DefaultStableValue()
	{
		return StableValue;
	}

	// Observe that writing StableValue on this instance leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ATestScriptActorMissingFunctionReportsExplicitFailure Second)
	{
		if (Second == nullptr)
		{
			throw("MissingFunctionReportsExplicitFailure setup: required Second is null");
		}
		StableValue = 0;
		if (Second.StableValue != 1)
		{
			return false;
		}
		return StableValue == 0;
	}
}
/** @end */

/**
 * @begin multi-level-inheritance-lifecycle
 * @summary Super:: BeginPlay/Tick/EndPlay order. C++ verifies after BeginPlay: BaseBeginPlayOrder==1, MidBeginPlayOrder==2, DeepBeginPlayOrder==3. Tick and EndPlay stay 0 unless the world dispatches them.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ABaseLifecycleActor : AActor
{
	UPROPERTY()
	int BaseBeginPlayOrder = 0;

	UPROPERTY()
	int BaseTickOrder = 0;

	UPROPERTY()
	int BaseEndPlayOrder = 0;

	// WorldStory: base BeginPlay records order 1.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BaseBeginPlayOrder = 1;
	}

	// WorldStory: base Tick records order 1.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		BaseTickOrder = 1;
	}

	// WorldStory: base EndPlay records order 1.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		BaseEndPlayOrder = 1;
	}
}

UCLASS()
class AMidLifecycleActor : ABaseLifecycleActor
{
	UPROPERTY()
	int MidBeginPlayOrder = 0;

	UPROPERTY()
	int MidTickOrder = 0;

	UPROPERTY()
	int MidEndPlayOrder = 0;

	// WorldStory: mid BeginPlay Super-calls then records order 2.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();
		MidBeginPlayOrder = 2;
	}

	// WorldStory: mid Tick Super-calls then records order 2.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		Super::Tick(DeltaSeconds);
		MidTickOrder = 2;
	}

	// WorldStory: mid EndPlay Super-calls then records order 2.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		Super::EndPlay(EndPlayReason);
		MidEndPlayOrder = 2;
	}
}

UCLASS()
class ADeepLifecycleActor : AMidLifecycleActor
{
	UPROPERTY()
	int DeepBeginPlayOrder = 0;

	UPROPERTY()
	int DeepTickOrder = 0;

	UPROPERTY()
	int DeepEndPlayOrder = 0;

	// WorldStory: deep BeginPlay Super-calls then records order 3.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Super::BeginPlay();
		DeepBeginPlayOrder = 3;
	}

	// WorldStory: deep Tick Super-calls then records order 3.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		Super::Tick(DeltaSeconds);
		DeepTickOrder = 3;
	}

	// WorldStory: deep EndPlay Super-calls then records order 3.
	UFUNCTION(BlueprintOverride)
	void EndPlay(EEndPlayReason EndPlayReason)
	{
		Super::EndPlay(EndPlayReason);
		DeepEndPlayOrder = 3;
	}

	// Observe that a locally constructed deep actor has all orders at 0.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (BaseBeginPlayOrder != 0)
		{
			return false;
		}
		if (MidBeginPlayOrder != 0)
		{
			return false;
		}
		if (DeepBeginPlayOrder != 0)
		{
			return false;
		}
		if (BaseTickOrder != 0)
		{
			return false;
		}
		return DeepEndPlayOrder == 0;
	}

	// Observe the BeginPlay Super chain writing 1/2/3.
	UFUNCTION()
	int BeginPlayChain()
	{
		BeginPlay();
		return BaseBeginPlayOrder * 100 + MidBeginPlayOrder * 10 + DeepBeginPlayOrder;
	}

	// Observe the Tick Super chain writing 1/2/3.
	UFUNCTION()
	int TickChain()
	{
		Tick(0.0);
		return BaseTickOrder * 100 + MidTickOrder * 10 + DeepTickOrder;
	}

	// Observe that BeginPlay on this instance leaves another deep actor at order 0.
	UFUNCTION()
	bool CopyIndependence(ADeepLifecycleActor Second)
	{
		if (Second == nullptr)
		{
			throw("MultiLevelInheritanceLifecycle setup: required Second is null");
		}
		BeginPlay();
		if (DeepBeginPlayOrder != 3)
		{
			return false;
		}
		return Second.DeepBeginPlayOrder == 0;
	}
}
/** @end */

/**
 * @begin multi-level-script-inheritance
 * @summary Multi-level script inheritance plus a Blueprint child CDO. C++ verifies GrandParentValue==100, GetGrandParentValue()==100, GetParentValue()==200 and child BeginPlay writes BeginPlayChain==10 (no Super).
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestBPMultiLevelGrandParent : AActor
{
	UPROPERTY()
	int GrandParentValue = 100;

	UPROPERTY()
	int BeginPlayChain = 0;

	// WorldStory: grandparent BeginPlay adds 1 to BeginPlayChain.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayChain += 1;
	}

	// Return the grandparent value a child must still see.
	UFUNCTION()
	int GetGrandParentValue()
	{
		return GrandParentValue;
	}
}

UCLASS()
class ATestBPMultiLevelParent : ATestBPMultiLevelGrandParent
{
	UPROPERTY()
	int ParentValue = 200;

	// WorldStory: parent BeginPlay adds 10 and does not call Super.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayChain += 10;
	}

	// Return the parent value a Blueprint child must still see.
	UFUNCTION()
	int GetParentValue()
	{
		return ParentValue;
	}

	// Observe BeginPlayChain before the world has begun play.
	UFUNCTION()
	int BeginPlayChainBefore()
	{
		return BeginPlayChain;
	}

	// Observe BeginPlayChain after the world has begun play.
	UFUNCTION()
	int BeginPlayChainAfter()
	{
		return BeginPlayChain;
	}

	// Observe that writing values on this instance leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ATestBPMultiLevelParent Second)
	{
		if (Second == nullptr)
		{
			throw("MultiLevelScriptInheritance setup: required Second is null");
		}
		GrandParentValue = 0;
		ParentValue = 0;
		if (Second.GrandParentValue != 100)
		{
			return false;
		}
		return Second.ParentValue == 200;
	}
}
/** @end */

/**
 * @begin native-inherited-implement
 * @summary A script actor implements native child and parent interfaces. C++ verifies after BeginPlay: ParentCastWorked==1, ChildCastWorked==1, ParentResult==7, ChildResult==11 and NativeMarker==n"ParentRoute".
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestInterfaceNativeInheritedImplement : AActor, UAngelscriptNativeChildInterface
{
	UPROPERTY()
	int ParentCastWorked = 0;

	UPROPERTY()
	int ChildCastWorked = 0;

	UPROPERTY()
	int ParentResult = 0;

	UPROPERTY()
	int ChildResult = 0;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	// Native parent interface GetNativeValue implementation.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 7;
	}

	// Native parent interface SetNativeMarker implementation.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Native parent interface AdjustNativeValue implementation.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// Native child interface GetChildValue implementation.
	UFUNCTION()
	int GetChildValue() const
	{
		return 11;
	}

	// WorldStory: BeginPlay casts to parent and child interfaces and records both.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UObject Self = this;
		UAngelscriptNativeParentInterface ParentRef = Cast<UAngelscriptNativeParentInterface>(Self);
		if (ParentRef != nullptr)
		{
			ParentCastWorked = 1;
			ParentResult = ParentRef.GetNativeValue();
			ParentRef.SetNativeMarker(n"ParentRoute");
		}

		UAngelscriptNativeChildInterface ChildRef = Cast<UAngelscriptNativeChildInterface>(Self);
		if (ChildRef != nullptr)
		{
			ChildCastWorked = 1;
			ChildResult = ChildRef.GetChildValue();
		}
	}

	// Observe that a locally constructed actor has not begun play.
	UFUNCTION()
	int BeforeBeginPlay()
	{
		return ParentCastWorked + ChildCastWorked + ParentResult + ChildResult;
	}

	// Observe the native inherited implementer after BeginPlay.
	UFUNCTION()
	bool AfterBeginPlay()
	{
		if (ParentCastWorked != 1)
		{
			return false;
		}
		if (ChildCastWorked != 1)
		{
			return false;
		}
		if (ParentResult != 7)
		{
			return false;
		}
		if (ChildResult != 11)
		{
			return false;
		}
		return NativeMarker == n"ParentRoute";
	}

	// Observe AdjustNativeValue(0) leaving a zero payload unchanged.
	UFUNCTION()
	int AdjustZeroBoundary()
	{
		int Value = 0;
		AdjustNativeValue(0, Value);
		return Value;
	}
}
/** @end */

/**
 * @begin native-inherited-parent-bridge-setter-and-ref
 * @summary Parent Execute_ bridge through a child implementation. C++ verifies after Execute_SetNativeMarker("FromParentExecute") and AdjustNativeValue(9) on 20: NativeMarker==n"FromParentExecute", AdjustedValue==29.
 * @topic Deferred
 */
UCLASS()
class ATestInterfaceNativeInheritedParentBridge : AActor, UAngelscriptNativeChildInterface
{
	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	int ParentAdjustedValue = 0;

	// Native parent interface GetNativeValue implementation.
	UFUNCTION()
	int GetNativeValue() const
	{
		return 0;
	}

	// Native parent interface SetNativeMarker implementation.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Native parent interface AdjustNativeValue implementation that also stores ParentAdjustedValue.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
		ParentAdjustedValue = Value;
	}

	// Native child interface GetChildValue implementation.
	UFUNCTION()
	int GetChildValue() const
	{
		return 11;
	}

	// Observe the default NativeMarker.
	UFUNCTION()
	FName DefaultMarker()
	{
		return NativeMarker;
	}

	// Observe AdjustNativeValue(9) on 20 writing 29.
	UFUNCTION()
	int ScriptAdjustFrom20()
	{
		int Value = 20;
		AdjustNativeValue(9, Value);
		return Value;
	}

	// Observe ParentAdjustedValue after AdjustNativeValue(9) on 20.
	UFUNCTION()
	int PersistedAdjusted()
	{
		int Value = 20;
		AdjustNativeValue(9, Value);
		return ParentAdjustedValue;
	}

	// Observe SetNativeMarker(n"FromParentExecute") writing NativeMarker.
	UFUNCTION()
	FName SetFromParentExecute()
	{
		SetNativeMarker(n"FromParentExecute");
		return NativeMarker;
	}

	// Observe AdjustNativeValue(0) leaving 20 unchanged.
	UFUNCTION()
	int ZeroDeltaBoundary()
	{
		int Value = 20;
		AdjustNativeValue(0, Value);
		return Value;
	}
}
/** @end */

/**
 * @begin native-u-function-can-be-invoked
 * @summary A native CallFunctionByNameWithArguments path into ReceiveNativeValue. C++ invokes 77 and verifies NativeInvokeObserved==1 and LastNativeValue==77. The observers cover the default zero and the zero-value boundary.
 */
UCLASS()
class ATestScriptActorNativeUFunctionCanBeInvoked : AActor
{
	UPROPERTY()
	int NativeInvokeObserved = 0;

	UPROPERTY()
	int LastNativeValue = 0;

	// Record a native invoke by storing the value and setting the observed flag.
	UFUNCTION()
	void ReceiveNativeValue(int Value)
	{
		NativeInvokeObserved = 1;
		LastNativeValue = Value;
	}

	// Observe that a locally constructed actor has received no native value.
	UFUNCTION()
	int DefaultLastValue()
	{
		return LastNativeValue;
	}

	// Observe ReceiveNativeValue(77) writing LastNativeValue.
	UFUNCTION()
	int Receive77()
	{
		ReceiveNativeValue(77);
		return LastNativeValue;
	}

	// Observe ReceiveNativeValue(0) writing the zero boundary.
	UFUNCTION()
	int ZeroBoundary()
	{
		ReceiveNativeValue(0);
		return LastNativeValue;
	}
}
/** @end */

/**
 * @begin override-chain
 * @summary Parent and child BeginPlay/Tick step chain. C++ verifies after BeginPlay ParentBeginPlayCount==1 and ChildBeginPlayCount==1, and after ticks both tick counts are at least OverrideChainTickCount. Tick(0.0) increments both.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestBPChildOverrideChainParent : AActor
{
	UPROPERTY()
	int ParentBeginPlayCount = 0;

	UPROPERTY()
	int ParentTickCount = 0;

	// Parent BeginPlay step used by both parent and child BeginPlay.
	UFUNCTION()
	void ParentBeginPlayStep()
	{
		ParentBeginPlayCount += 1;
	}

	// Parent Tick step used by both parent and child Tick.
	UFUNCTION()
	void ParentTickStep()
	{
		ParentTickCount += 1;
	}

	// WorldStory: parent BeginPlay runs ParentBeginPlayStep.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ParentBeginPlayStep();
	}

	// WorldStory: parent Tick runs ParentTickStep.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		ParentTickStep();
	}
}

UCLASS()
class ATestBPChildOverrideChainScriptChild : ATestBPChildOverrideChainParent
{
	UPROPERTY()
	int ChildBeginPlayCount = 0;

	UPROPERTY()
	int ChildTickCount = 0;

	// Child BeginPlay step run after the parent step.
	UFUNCTION()
	void ChildBeginPlayStep()
	{
		ChildBeginPlayCount += 1;
	}

	// Child Tick step run after the parent step.
	UFUNCTION()
	void ChildTickStep()
	{
		ChildTickCount += 1;
	}

	// WorldStory: child BeginPlay runs parent then child steps.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ParentBeginPlayStep();
		ChildBeginPlayStep();
	}

	// WorldStory: child Tick runs parent then child steps.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		ParentTickStep();
		ChildTickStep();
	}

	// Observe that a locally constructed child has not begun play or ticked.
	UFUNCTION()
	int BeforeLifecycle()
	{
		return ParentBeginPlayCount + ChildBeginPlayCount + ParentTickCount + ChildTickCount;
	}

	// Observe that Tick(0.0) increments both parent and child tick steps.
	UFUNCTION()
	int ZeroDeltaTick()
	{
		Tick(0.0f);
		return ParentTickCount + ChildTickCount;
	}

	// Observe the BeginPlay chain after the world has begun play.
	UFUNCTION()
	bool AfterBeginPlay()
	{
		if (ParentBeginPlayCount != 1)
		{
			return false;
		}
		return ChildBeginPlayCount == 1;
	}
}
/** @end */

/**
 * @begin recursion-and-virtual-override-dispatch
 * @summary Recursive UFUNCTION plus virtual BlueprintOverride dispatch. C++ verifies base DispatchVirtual(7)==8 TraceValue==1, child DispatchVirtual(7)==17 TraceValue==2 and Factorial(5)==120. Factorial(1) and Factorial(0) are the.
 */
UCLASS()
class ACoverageUFunctionVirtualBase : AActor
{
	UPROPERTY()
	int TraceValue = 0;

	// Parent BlueprintEvent that traces 1 and returns Value + 1.
	UFUNCTION(BlueprintEvent)
	int ComputeVirtual(int Value)
	{
		TraceValue = TraceValue * 10 + 1;
		return Value + 1;
	}

	// Recursive factorial with base case Value <= 1.
	UFUNCTION()
	int Factorial(int Value)
	{
		if (Value <= 1)
		{
			return 1;
		}

		return Value * Factorial(Value - 1);
	}

	// Dispatch through the virtual ComputeVirtual.
	UFUNCTION()
	int DispatchVirtual(int Value)
	{
		return ComputeVirtual(Value);
	}

	// Observe DispatchVirtual(7) on a base instance.
	UFUNCTION()
	int BaseReturn()
	{
		return DispatchVirtual(7);
	}

	// Observe TraceValue after DispatchVirtual(7) on a base instance.
	UFUNCTION()
	int BaseTrace()
	{
		DispatchVirtual(7);
		return TraceValue;
	}
}

UCLASS()
class ACoverageUFunctionVirtualChild : ACoverageUFunctionVirtualBase
{
	// Child BlueprintOverride that traces 2 and returns Value + 10.
	UFUNCTION(BlueprintOverride)
	int ComputeVirtual(int Value)
	{
		TraceValue = TraceValue * 10 + 2;
		return Value + 10;
	}

	// Observe DispatchVirtual(7) on a child instance.
	UFUNCTION()
	int ChildReturn()
	{
		return DispatchVirtual(7);
	}

	// Observe TraceValue after DispatchVirtual(7) on a child instance.
	UFUNCTION()
	int ChildTrace()
	{
		DispatchVirtual(7);
		return TraceValue;
	}

	// Observe Factorial(5) on the child.
	UFUNCTION()
	int FactorialFive()
	{
		return Factorial(5);
	}

	// Observe Factorial(1) + Factorial(0) base cases.
	UFUNCTION()
	int FactorialBaseCases()
	{
		return Factorial(1) + Factorial(0);
	}
}
/** @end */

/**
 * @begin script-inheritance-preserves-parent-property-and-override
 * @summary A parent UPROPERTY flows to the child and GetValue override dispatches. C++ verifies child ParentValue==21, parent GetValue()==21 and child GetValue()==217. A zero assign is copy-independent.
 * @topic Deferred
 */
UCLASS()
class ATestScriptInheritanceParent : AActor
{
	UPROPERTY()
	int ParentValue = 21;

	// Parent BlueprintEvent that returns ParentValue.
	UFUNCTION(BlueprintEvent)
	int GetValue()
	{
		return ParentValue;
	}

	// Observe parent GetValue on a parent instance.
	UFUNCTION()
	int ParentGetValue()
	{
		return GetValue();
	}
}

UCLASS()
class ATestScriptInheritanceChild : ATestScriptInheritanceParent
{
	// Child BlueprintOverride that returns ParentValue * 10 + 7.
	UFUNCTION(BlueprintOverride)
	int GetValue()
	{
		return ParentValue * 10 + 7;
	}

	// Observe the inherited ParentValue on the child.
	UFUNCTION()
	int InheritedParentValue()
	{
		return ParentValue;
	}

	// Observe child GetValue dispatch.
	UFUNCTION()
	int ChildGetValue()
	{
		return GetValue();
	}

	// Observe that writing ParentValue on this child leaves another child untouched.
	UFUNCTION()
	bool CopyIndependence(ATestScriptInheritanceChild Second)
	{
		if (Second == nullptr)
		{
			throw("ScriptInheritancePreservesParentPropertyAndOverride setup: required Second is null");
		}
		ParentValue = 0;
		if (Second.ParentValue != 21)
		{
			return false;
		}
		return GetValue() == 7;
	}
}
/** @end */

/**
 * @begin script-interface-inheritance
 * @summary Script methods remain on a Blueprint child. C++ verifies GetInterfaceValue()==42, GetLabel()=="InterfaceActor" and InterfaceResult==42. Zeroing InterfaceResult is copy-independent.
 * @topic Deferred
 */
UCLASS()
class ATestBPChildScriptInterfaceActor : AActor
{
	UPROPERTY()
	int InterfaceResult = 42;

	// Return the script interface value a Blueprint child must still see.
	UFUNCTION()
	int GetInterfaceValue()
	{
		return InterfaceResult;
	}

	// Return the script label a Blueprint child must still see.
	UFUNCTION()
	FString GetLabel()
	{
		return "InterfaceActor";
	}

	// Observe GetInterfaceValue after InterfaceResult is zeroed.
	UFUNCTION()
	int ZeroResultBoundary()
	{
		InterfaceResult = 0;
		return GetInterfaceValue();
	}

	// Observe that writing InterfaceResult on this instance leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependence(ATestBPChildScriptInterfaceActor Second)
	{
		if (Second == nullptr)
		{
			throw("ScriptInterfaceInheritance setup: required Second is null");
		}
		InterfaceResult = 0;
		if (Second.GetInterfaceValue() != 42)
		{
			return false;
		}
		return GetInterfaceValue() == 0;
	}
}
/** @end */

/**
 * @begin script-to-script-baseline
 * @summary Empty-actor baseline (Before) of the ScriptToScript reload pair. C++ compiles ATestInheritanceBaseline before AnalyzeReloadFromMemory of the After program. The observer checks that a spawned instance is an AActor.
 */
UCLASS()
class ATestInheritanceBaseline : AActor
{
	// Observe that a spawned baseline instance is an AActor.
	UFUNCTION()
	bool SpawnedIsActor()
	{
		return IsA(AActor::StaticClass());
	}
}
/** @end */

/**
 * @begin super-baseline
 * @summary Empty-actor baseline (Before) of the Super reload pair. C++ compiles ATestInheritanceSuperBaseline before AnalyzeReloadFromMemory of the After program. The observer checks that a spawned instance is an AActor.
 */
UCLASS()
class ATestInheritanceSuperBaseline : AActor
{
	// Observe that a spawned baseline instance is an AActor.
	UFUNCTION()
	bool SpawnedIsActor()
	{
		return IsA(AActor::StaticClass());
	}
}
/** @end */

/**
 * @begin tick-runs-n-times
 * @summary Tick advances one logical count per world-time step. C++ verifies FinalLogicalTickCount - InitialLogicalTickCount == DefaultActorTestTickCount (3). LastTickWorldTime starts at -1.0 so a Tick with no world keeps the count.
 */
UCLASS()
class ATestScriptActorTickRunsNTimes : AActor
{
	UPROPERTY()
	int LogicalTickCount = 0;

	UPROPERTY()
	float LastTickWorldTime = -1.0f;

	// WorldStory: Tick increments LogicalTickCount only when world time advances.
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		float CurrentTime = -1.0f;
		if (GetWorld() != null)
		{
			CurrentTime = GetWorld().GetTimeSeconds();
		}

		if (CurrentTime > LastTickWorldTime)
		{
			LogicalTickCount += 1;
			LastTickWorldTime = CurrentTime;
		}
	}

	// Observe that a locally constructed actor has not ticked.
	UFUNCTION()
	int DefaultCount()
	{
		return LogicalTickCount;
	}

	// Observe the default LastTickWorldTime sentinel.
	UFUNCTION()
	float DefaultLastWorldTime()
	{
		return LastTickWorldTime;
	}

	// Observe LogicalTickCount after the world has ticked.
	UFUNCTION()
	int AfterWorldTicks()
	{
		return LogicalTickCount;
	}
}
/** @end */

/**
 * @begin u-class-abstract-inheritance-and-casting-runtime
 * @summary Abstract UCLASS inheritance plus upcast/downcast at runtime. C++ CompileUClassFixture plus spawn plus VerifyByPath. After BeginPlay CallChain==123, UpcastWorked==1, DowncastWorked==1 and InvalidCastFailed==1.
 * @topic BeginPlay
 */
UCLASS(Abstract, Blueprintable)
class ACoverageUClassRuntimeAbstractBase : AActor
{
	UPROPERTY()
	int CallChain = 0;

	// Base ApplyStep that appends digit 1.
	void ApplyStep()
	{
		CallChain = CallChain * 10 + 1;
	}
}

UCLASS()
class ACoverageUClassRuntimeMid : ACoverageUClassRuntimeAbstractBase
{
	// Mid ApplyStep that Super-calls then appends digit 2.
	void ApplyStep()
	{
		Super::ApplyStep();
		CallChain = CallChain * 10 + 2;
	}
}

UCLASS()
class ACoverageUClassRuntimeLeaf : ACoverageUClassRuntimeMid
{
	UPROPERTY()
	int UpcastWorked = 0;

	UPROPERTY()
	int DowncastWorked = 0;

	UPROPERTY()
	int InvalidCastFailed = 0;

	// Leaf ApplyStep that Super-calls then appends digit 3.
	void ApplyStep()
	{
		Super::ApplyStep();
		CallChain = CallChain * 10 + 3;
	}

	// WorldStory: BeginPlay runs ApplyStep then records upcast, downcast and invalid-cast sentinels.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ApplyStep();

		ACoverageUClassRuntimeAbstractBase BaseRef = this;
		if (BaseRef != nullptr && BaseRef.CallChain == 123)
		{
			UpcastWorked = 1;
		}

		ACoverageUClassRuntimeLeaf LeafRef = Cast<ACoverageUClassRuntimeLeaf>(BaseRef);
		if (LeafRef != nullptr)
		{
			DowncastWorked = 1;
		}

		ACoverageUClassRuntimeMid SpawnedMid = Cast<ACoverageUClassRuntimeMid>(SpawnActor(ACoverageUClassRuntimeMid::StaticClass()));
		ACoverageUClassRuntimeLeaf InvalidLeaf = Cast<ACoverageUClassRuntimeLeaf>(SpawnedMid);
		if (SpawnedMid != nullptr && InvalidLeaf == nullptr)
		{
			InvalidCastFailed = 1;
		}
	}

	// Observe that a locally constructed leaf has not begun play.
	UFUNCTION()
	int CountersBeforeBeginPlay()
	{
		return CallChain + UpcastWorked + DowncastWorked + InvalidCastFailed;
	}

	// Observe the abstract inheritance and casting sentinels after BeginPlay.
	UFUNCTION()
	bool AfterBeginPlay()
	{
		if (CallChain != 123)
		{
			return false;
		}
		if (UpcastWorked != 1)
		{
			return false;
		}
		if (DowncastWorked != 1)
		{
			return false;
		}
		return InvalidCastFailed == 1;
	}
}
/** @end */

/**
 * @begin u-class-default-inheritance-property-surface
 * @summary UCLASS default inheritance CDO versus spawned surface. C++ verifies leaf CDO Health==100, Label==n"Base", ActorClass CDO null, spawned leaf GetIsReplicated true and tags accumulate BaseTag/MidTag/LeafTag. Health 0 on a.
 * @topic Deferred
 */
UCLASS()
class ACoverageUClassDefaultBaseActor : AActor
{
	default Tags.Add(n"BaseTag");
	default SetReplicates(false);

	UPROPERTY()
	int Health = 100;

	UPROPERTY()
	FName Label = n"Base";
}

UCLASS()
class ACoverageUClassDefaultMidActor : ACoverageUClassDefaultBaseActor
{
	default Health = 200;
	default Label = n"Mid";
	default Tags.Add(n"MidTag");
}

UCLASS()
class ACoverageUClassDefaultLeafActor : ACoverageUClassDefaultMidActor
{
	default Health = 300;
	default Tags.Add(n"LeafTag");
	default SetReplicates(true);

	UPROPERTY()
	TSubclassOf<AActor> ActorClass = ACoverageUClassDefaultBaseActor::StaticClass();

	UPROPERTY()
	ACoverageUClassDefaultBaseActor ActorRef;

	// Observe that a locally constructed leaf has a null ActorRef.
	UFUNCTION()
	bool EmptyActorRef()
	{
		return ActorRef == nullptr;
	}

	// Observe the documented CDO boundary: Health 100 and Label n"Base".
	UFUNCTION()
	bool CDOBoundary()
	{
		if (Health != 100)
		{
			return false;
		}
		return Label == n"Base";
	}

	// Observe that writing Health and Label on this leaf leaves another leaf untouched.
	UFUNCTION()
	bool CopyIndependence(ACoverageUClassDefaultLeafActor Second)
	{
		if (Second == nullptr)
		{
			throw("UClassDefaultInheritancePropertySurface setup: required Second is null");
		}
		Health = 0;
		Label = n"";
		if (Second.Health != 100)
		{
			return false;
		}
		if (Second.Label != n"Base")
		{
			return false;
		}
		return Health == 0;
	}
}
/** @end */

/**
 * @begin u-class-inherited-flags-and-config
 * @summary Inherited class flags, Config and HideDropdown. C++ verifies CLASS_Config, DefaultConfig, Transient, Deprecated and DefaultToInstanced on the base, a child Config property, and HideDropdown base versus visible child.
 * @topic Deferred
 */
UCLASS(Transient, Deprecated, DefaultToInstanced, EditInlineNew, Config=Game, DefaultConfig)
class UCoverageUClassInheritedFlagBaseObject : UObject
{
	UPROPERTY(Config)
	int BaseConfigValue = 13;

	// Observe the base Config default.
	UFUNCTION()
	int BaseConfigDefault()
	{
		return BaseConfigValue;
	}
}

UCLASS()
class UCoverageUClassInheritedFlagChildObject : UCoverageUClassInheritedFlagBaseObject
{
	UPROPERTY(Config)
	int ChildConfigValue = 17;

	// Observe the child Config default.
	UFUNCTION()
	int ChildConfigDefault()
	{
		return ChildConfigValue;
	}

	// Observe zeroing both Config values on this child.
	UFUNCTION()
	int ZeroBoundary()
	{
		BaseConfigValue = 0;
		ChildConfigValue = 0;
		return BaseConfigValue + ChildConfigValue;
	}

	// Observe that writing ChildConfigValue on this child leaves another child untouched.
	UFUNCTION()
	bool CopyIndependence(UCoverageUClassInheritedFlagChildObject Second)
	{
		if (Second == nullptr)
		{
			throw("UClassInheritedFlagsAndConfig setup: required Second is null");
		}
		ChildConfigValue = 0;
		if (ChildConfigValue != 0)
		{
			return false;
		}
		if (Second.ChildConfigValue != 17)
		{
			return false;
		}
		return Second.BaseConfigValue == 13;
	}
}

UCLASS(HideDropdown)
class UCoverageUClassHiddenDropdownBaseObject : UObject
{
}

UCLASS()
class UCoverageUClassVisibleDropdownChildObject : UCoverageUClassHiddenDropdownBaseObject
{
	// Observe that locally constructed HideDropdown handles stay null.
	UFUNCTION()
	bool LocalConstructHandlesAreNull()
	{
		UCoverageUClassHiddenDropdownBaseObject Hidden;
		UCoverageUClassVisibleDropdownChildObject Visible;
		if (Hidden != nullptr)
		{
			return false;
		}
		return Visible == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-special-and-inherited-metadata
 * @summary UCLASS metadata plus an empty child inherit. C++ verifies both classes generate with ComponentWrapperClass, ConversionRoot, HideFunctions, SparseClassDataTypes, AutoExpandCategories, CollapseCategories and.
 */
UCLASS(ComponentWrapperClass, meta=(ConversionRoot, HideFunctions="CoverageHiddenFunction", SparseClassDataTypes="CoverageSparseData", AutoExpandCategories="CoverageExpanded", CollapseCategories, DontCollapseCategories))
class UCoverageUClassSpecialMetadataBaseObject : UObject
{
}

UCLASS()
class UCoverageUClassInheritedMetadataObject : UCoverageUClassSpecialMetadataBaseObject
{
	// Observe that locally constructed metadata handles stay null.
	UFUNCTION()
	bool LocalConstructHandlesAreNull()
	{
		UCoverageUClassSpecialMetadataBaseObject Base;
		UCoverageUClassInheritedMetadataObject Child;
		if (Base != nullptr)
		{
			return false;
		}
		return Child == nullptr;
	}

	// Observe that two child locals are distinct when both are non-null.
	UFUNCTION()
	bool TwoChildLocalsIndependent()
	{
		UCoverageUClassInheritedMetadataObject First;
		UCoverageUClassInheritedMetadataObject Second;
		if (First == nullptr)
		{
			return false;
		}
		if (Second == nullptr)
		{
			return false;
		}
		return First != Second;
	}
}
/** @end */

/**
 * @begin u-function-recursive-virtual-override-and-super-call
 * @summary BlueprintEvent override, recursion and Super::. C++ verifies DispatchVirtual(7) base==8 child==17, Factorial(5)==120, CallParentCompute(7)==111, base TraceValue 1 and child TraceValue 24 after dispatch then.
 */
UCLASS()
class ACoverageMacrosFunctionVirtualBase : AActor
{
	UPROPERTY()
	int TraceValue = 0;

	// Parent BlueprintEvent that traces 1 and returns Value + 1.
	UFUNCTION(BlueprintEvent)
	int ComputeVirtual(int Value)
	{
		TraceValue = TraceValue * 10 + 1;
		return Value + 1;
	}

	// Recursive factorial with base case Value <= 1.
	UFUNCTION()
	int Factorial(int Value)
	{
		if (Value <= 1)
		{
			return 1;
		}

		return Value * Factorial(Value - 1);
	}

	// Dispatch through the virtual ComputeVirtual.
	UFUNCTION()
	int DispatchVirtual(int Value)
	{
		return ComputeVirtual(Value);
	}

	// Parent-only compute that traces 4 and returns Value + 4.
	UFUNCTION()
	int BaseOnlyCompute(int Value)
	{
		TraceValue = TraceValue * 10 + 4;
		return Value + 4;
	}

	// Observe DispatchVirtual(7) on a base instance.
	UFUNCTION()
	int BaseDispatchSeven()
	{
		return DispatchVirtual(7);
	}
}

UCLASS()
class ACoverageMacrosFunctionVirtualChild : ACoverageMacrosFunctionVirtualBase
{
	// Child BlueprintOverride that traces 2 and returns Value + 10.
	UFUNCTION(BlueprintOverride)
	int ComputeVirtual(int Value)
	{
		TraceValue = TraceValue * 10 + 2;
		return Value + 10;
	}

	// Super-call BaseOnlyCompute and add 100.
	UFUNCTION()
	int CallParentCompute(int Value)
	{
		return Super::BaseOnlyCompute(Value) + 100;
	}

	// Observe the default TraceValue on a child.
	UFUNCTION()
	int DefaultTrace()
	{
		return TraceValue;
	}

	// Observe Factorial(0) on the child.
	UFUNCTION()
	int FactorialZeroBoundary()
	{
		return Factorial(0);
	}

	// Observe Factorial(1) on the child.
	UFUNCTION()
	int FactorialOne()
	{
		return Factorial(1);
	}

	// Observe Factorial(5) on the child.
	UFUNCTION()
	int FactorialFive()
	{
		return Factorial(5);
	}

	// Observe DispatchVirtual(7) on a child instance.
	UFUNCTION()
	int ChildDispatchSeven()
	{
		return DispatchVirtual(7);
	}

	// Observe CallParentCompute(7) Super-calling BaseOnlyCompute.
	UFUNCTION()
	int CallParentComputeSeven()
	{
		return CallParentCompute(7);
	}
}
/** @end */

/**
 * @begin widget-input-event-override-reflection
 * @summary UUserWidget input-event BlueprintOverride reflection. C++ compiles and looks up the sentinel properties and UFunctions. Counts default to 0 until events fire. Copy independence covers a mutated MouseDownCount.
 * @topic Deferred
 */
UCLASS()
class UCoverageInputEventWidget : UUserWidget
{
	UPROPERTY()
	int MouseDownCount = 0;

	UPROPERTY()
	int MouseUpCount = 0;

	UPROPERTY()
	int MouseMoveCount = 0;

	UPROPERTY()
	int MouseEnterCount = 0;

	UPROPERTY()
	int MouseLeaveCount = 0;

	UPROPERTY()
	int KeyDownCount = 0;

	UPROPERTY()
	int KeyUpCount = 0;

	// WorldStory: OnMouseButtonDown increments MouseDownCount and returns Handled.
	UFUNCTION(BlueprintOverride)
	FEventReply OnMouseButtonDown(FGeometry MyGeometry, const FPointerEvent&in MouseEvent)
	{
		MouseDownCount++;
		return FEventReply::Handled();
	}

	// WorldStory: OnMouseButtonUp increments MouseUpCount and returns Handled.
	UFUNCTION(BlueprintOverride)
	FEventReply OnMouseButtonUp(FGeometry MyGeometry, const FPointerEvent&in MouseEvent)
	{
		MouseUpCount++;
		return FEventReply::Handled();
	}

	// WorldStory: OnMouseMove increments MouseMoveCount and returns Unhandled.
	UFUNCTION(BlueprintOverride)
	FEventReply OnMouseMove(FGeometry MyGeometry, const FPointerEvent&in MouseEvent)
	{
		MouseMoveCount++;
		return FEventReply::Unhandled();
	}

	// WorldStory: OnMouseEnter increments MouseEnterCount.
	UFUNCTION(BlueprintOverride)
	void OnMouseEnter(FGeometry MyGeometry, const FPointerEvent&in MouseEvent)
	{
		MouseEnterCount++;
	}

	// WorldStory: OnMouseLeave increments MouseLeaveCount.
	UFUNCTION(BlueprintOverride)
	void OnMouseLeave(const FPointerEvent&in MouseEvent)
	{
		MouseLeaveCount++;
	}

	// WorldStory: OnKeyDown increments KeyDownCount and returns Handled.
	UFUNCTION(BlueprintOverride)
	FEventReply OnKeyDown(FGeometry MyGeometry, FKeyEvent InKeyEvent)
	{
		KeyDownCount++;
		return FEventReply::Handled();
	}

	// WorldStory: OnKeyUp increments KeyUpCount and returns Unhandled.
	UFUNCTION(BlueprintOverride)
	FEventReply OnKeyUp(FGeometry MyGeometry, FKeyEvent InKeyEvent)
	{
		KeyUpCount++;
		return FEventReply::Unhandled();
	}

	// Observe that a locally constructed widget has all event counts at 0.
	UFUNCTION()
	int DefaultCounts()
	{
		return MouseDownCount
			+ MouseUpCount
			+ MouseMoveCount
			+ MouseEnterCount
			+ MouseLeaveCount
			+ KeyDownCount
			+ KeyUpCount;
	}

	// Observe that writing MouseDownCount on this widget leaves another widget untouched.
	UFUNCTION()
	bool CopyIndependence(UCoverageInputEventWidget Second)
	{
		if (Second == nullptr)
		{
			throw("WidgetInputEventOverrideReflection setup: required Second is null");
		}
		MouseDownCount = 9;
		if (Second.MouseDownCount != 0)
		{
			return false;
		}
		return MouseDownCount == 9;
	}
}
/** @end */

/**
 * @begin widget-lifecycle-and-animation-override-reflection
 * @summary UUserWidget lifecycle and animation BlueprintOverride reflection. C++ compiles and looks up the sentinel properties and UFunctions. Defaults are false/0/null until Construct, Tick or animation callbacks fire.
 * @topic Deferred
 */
UCLASS()
class UCoverageLifecycleAnimationWidget : UUserWidget
{
	UPROPERTY()
	bool bInitialized = false;

	UPROPERTY()
	bool bConstructed = false;

	UPROPERTY()
	bool bDestructed = false;

	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	UWidgetAnimation LastStartedAnimation;

	UPROPERTY()
	UWidgetAnimation LastFinishedAnimation;

	// WorldStory: OnInitialized records that the widget was initialized.
	UFUNCTION(BlueprintOverride)
	void OnInitialized()
	{
		bInitialized = true;
	}

	// WorldStory: Construct records that the widget was built.
	UFUNCTION(BlueprintOverride)
	void Construct()
	{
		bConstructed = true;
	}

	// WorldStory: Destruct records that the widget was torn down.
	UFUNCTION(BlueprintOverride)
	void Destruct()
	{
		bDestructed = true;
	}

	// WorldStory: Tick increments TickCount.
	UFUNCTION(BlueprintOverride)
	void Tick(FGeometry MyGeometry, float DeltaTime)
	{
		TickCount++;
	}

	// WorldStory: OnAnimationStarted records initialization as the original sentinel.
	UFUNCTION(BlueprintOverride)
	void OnAnimationStarted(const UWidgetAnimation Animation)
	{
		bInitialized = true;
	}

	// WorldStory: OnAnimationFinished records construction as the original sentinel.
	UFUNCTION(BlueprintOverride)
	void OnAnimationFinished(const UWidgetAnimation Animation)
	{
		bConstructed = true;
	}

	// Observe that a locally constructed widget has all sentinels at their defaults.
	UFUNCTION()
	bool DefaultSentinels()
	{
		if (bInitialized)
		{
			return false;
		}
		if (bConstructed)
		{
			return false;
		}
		if (bDestructed)
		{
			return false;
		}
		if (TickCount != 0)
		{
			return false;
		}
		if (LastStartedAnimation != nullptr)
		{
			return false;
		}
		return LastFinishedAnimation == nullptr;
	}

	// Observe OnInitialized writing bInitialized.
	UFUNCTION()
	int OnInitializedBoundary()
	{
		OnInitialized();
		return bInitialized ? 1 : 0;
	}
}
/** @end */
