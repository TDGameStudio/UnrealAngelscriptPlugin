/**
 * @summary Native UInterface, BlueprintNativeEvent, and BlueprintImplementableEvent round-trip probes across C++ and AngelScript.
 * @topic Unreal, RoundTrip, GameTest
 */

/**
 * @begin ScriptImplementsNativeProbeInterface
 * @summary C++ CallProbeInterface dispatches ComputeProbeScore to an AngelScript class implementing UAngelscriptInteropProbeInterface.
 */
UCLASS()
class UScriptProbeImplementer : UObject, UAngelscriptInteropProbeInterface
{
	UPROPERTY()
	int32 Bias = 5;

	UFUNCTION()
	int32 ComputeProbeScore(int32 Seed) const
	{
		return Seed * 3 + Bias;
	}
}

bool ScriptImplementsNativeProbeInterface()
{
	UScriptProbeImplementer Impl = Cast<UScriptProbeImplementer>(NewObject(GetTransientPackage(), UScriptProbeImplementer::StaticClass()));
	if (Impl == nullptr)
	{
		return false;
	}

	int32 Score = UAngelscriptInteropRoundTripLibrary::CallProbeInterface(Impl, 10);
	int32 NullScore = UAngelscriptInteropRoundTripLibrary::CallProbeInterface(nullptr, 10);
	int32 NonImplScore = UAngelscriptInteropRoundTripLibrary::CallProbeInterface(GetTransientPackage(), 10);
	return Score == 35 && NullScore == -1 && NonImplScore == -1;
}
/** @end */

/**
 * @begin ProbeBaseNativeDefaultsAndScriptOverrides
 * @summary Native UAngelscriptInteropProbeBase defaults execute when unoverridden and dispatch BlueprintOverride for native and implementable events.
 */
UCLASS()
class UScriptProbeChild : UAngelscriptInteropProbeBase
{
	UFUNCTION(BlueprintOverride)
	int32 TransformValue(int32 Input)
	{
		return Super::TransformValue(Input) * 2;
	}

	UFUNCTION(BlueprintOverride)
	FString FormatSummary(int32 Value)
	{
		return "Value=" + Value;
	}
}

bool ProbeBaseNativeDefaultsAndScriptOverrides()
{
	UAngelscriptInteropProbeBase Base = Cast<UAngelscriptInteropProbeBase>(NewObject(GetTransientPackage(), UAngelscriptInteropProbeBase::StaticClass()));
	UScriptProbeChild Child = Cast<UScriptProbeChild>(NewObject(GetTransientPackage(), UScriptProbeChild::StaticClass()));
	if (Base == nullptr || Child == nullptr)
	{
		return false;
	}

	int32 BaseInterfaceScore = UAngelscriptInteropRoundTripLibrary::CallProbeInterface(Base, 6);
	int32 BaseTransform = UAngelscriptInteropRoundTripLibrary::CallProbeBaseTransform(Base, 7);
	int32 ChildInterfaceScore = UAngelscriptInteropRoundTripLibrary::CallProbeInterface(Child, 6);
	int32 ChildTransform = UAngelscriptInteropRoundTripLibrary::CallProbeBaseTransform(Child, 7);
	FString ChildSummary = UAngelscriptInteropRoundTripLibrary::CallProbeBaseFormat(Child, 42);

	return BaseInterfaceScore == 12
		&& BaseTransform == 17
		&& ChildInterfaceScore == 12
		&& ChildTransform == 34
		&& ChildSummary == "Value=42";
}
/** @end */

/**
 * @begin ProbeChildOverridesInterfaceEvent
 * @summary An AngelScript subclass of UAngelscriptInteropProbeBase overrides TransformValue and FormatSummary when invoked from C++.
 */
UCLASS()
class UScriptProbeInterfaceOverride : UAngelscriptInteropProbeBase
{
	UFUNCTION(BlueprintOverride)
	int32 TransformValue(int32 Input)
	{
		return Input * 10 + 1;
	}

	UFUNCTION(BlueprintOverride)
	FString FormatSummary(int32 Value)
	{
		return "Score=" + Value;
	}
}

bool ProbeChildOverridesInterfaceEvent()
{
	UScriptProbeInterfaceOverride OverrideObj = Cast<UScriptProbeInterfaceOverride>(NewObject(GetTransientPackage(), UScriptProbeInterfaceOverride::StaticClass()));
	if (OverrideObj == nullptr)
	{
		return false;
	}

	int32 Score = UAngelscriptInteropRoundTripLibrary::CallProbeBaseTransform(OverrideObj, 4);
	FString Summary = UAngelscriptInteropRoundTripLibrary::CallProbeBaseFormat(OverrideObj, Score);
	return Score == 41 && Summary == "Score=41";
}
/** @end */
