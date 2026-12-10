/**
 * @summary Migrated Definitions UFunctionPositive scenarios (78 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin basic-u-function
 * @summary A basic UFUNCTION() on an actor method. DoSomething is a valid empty method, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncBasicActor : AActor
{
	// Empty UFUNCTION used to prove the specifier compiles and is callable.
	UFUNCTION()
	void DoSomething()
	{
	}
}

namespace UFunctionTest
{
	// Observe that DoSomething can be invoked on a live actor handle.
	UFUNCTION()
	int DoSomethingCallCompletes(AUFuncBasicActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.DoSomething();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncBasicActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncBasicActor First;
		AUFuncBasicActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin blueprint-callable-specifier
 * @summary BlueprintCallable on an actor method. DoWork is a valid callable UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncBPCallActor : AActor
{
	// BlueprintCallable UFUNCTION used to prove the specifier compiles.
	UFUNCTION(BlueprintCallable)
	void DoWork()
	{
	}
}

namespace UFunctionTest
{
	// Observe that DoWork can be invoked on a live actor handle.
	UFUNCTION()
	int DoWorkCallCompletes(AUFuncBPCallActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.DoWork();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncBPCallActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncBPCallActor First;
		AUFuncBPCallActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin blueprint-event-specifier
 * @summary BlueprintEvent on an actor method. OnDamageReceived is a valid event UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncBPEventActor : AActor
{
	// BlueprintEvent UFUNCTION used to prove the specifier compiles.
	UFUNCTION(BlueprintEvent)
	void OnDamageReceived()
	{
	}
}

namespace UFunctionTest
{
	// Observe that OnDamageReceived can be invoked on a live actor handle.
	UFUNCTION()
	int OnDamageReceivedCallCompletes(AUFuncBPEventActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.OnDamageReceived();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncBPEventActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncBPEventActor First;
		AUFuncBPEventActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin blueprint-override-receive-begin-play
 * @summary BlueprintOverride of ReceiveBeginPlay on an actor. The class is an AActor subclass, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncBPOverrideActor : AActor
{
	// BlueprintOverride of ReceiveBeginPlay.
	UFUNCTION(BlueprintOverride)
	void ReceiveBeginPlay()
	{
	}
}

namespace UFunctionTest
{
	// Observe that a constructed override actor is an AActor.
	UFUNCTION()
	int OverrideActorIsAActorWhenSet()
	{
		AUFuncBPOverrideActor Actor;
		if (Actor is AActor)
		{
			return 1;
		}
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncBPOverrideActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncBPOverrideActor First;
		AUFuncBPOverrideActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin blueprint-pure-specifier
 * @summary BlueprintPure on a const getter. GetHealth returns 100, a second instance also returns 100, and a default handle is null.
 */
class AUFuncBPPureActor : AActor
{
	// BlueprintPure const getter that always returns 100.
	UFUNCTION(BlueprintPure)
	int GetHealth() const
	{
		return 100;
	}
}

namespace UFunctionTest
{
	// Observe that GetHealth returns 100 on a live actor.
	UFUNCTION()
	int GetHealthReturnsHundred(AUFuncBPPureActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		return Actor.GetHealth();
	}

	// Observe that a second instance also returns 100.
	UFUNCTION()
	int SecondInstanceReturnsHundred(AUFuncBPPureActor Second)
	{
		if (Second == nullptr)
		{
			return -1;
		}
		AUFuncBPPureActor First;
		return Second.GetHealth();
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncBPPureActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin callable-with-parameters
 * @summary BlueprintCallable with parameters. SetHealth(int, bool) is a valid parameterized UFUNCTION, SetHealth(0, false) is the zero/false boundary, and a default handle is null.
 */
class AUFuncParamsActor : AActor
{
	// BlueprintCallable UFUNCTION with int and bool parameters.
	UFUNCTION(BlueprintCallable)
	void SetHealth(int NewHealth, bool bNotify)
	{
	}
}

namespace UFunctionTest
{
	// Observe that SetHealth can be invoked with a live value pair.
	UFUNCTION()
	int SetHealthCallCompletes(AUFuncParamsActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.SetHealth(100, true);
		return 0;
	}

	// Observe the zero/false boundary of SetHealth.
	UFUNCTION()
	int SetHealthZeroFalseBoundary(AUFuncParamsActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.SetHealth(0, false);
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncParamsActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin callable-with-return-type
 * @summary BlueprintCallable with an int return. GetScore returns 42, a second instance also returns 42, and a default handle is null.
 */
class AUFuncReturnActor : AActor
{
	// BlueprintCallable UFUNCTION that returns 42.
	UFUNCTION(BlueprintCallable)
	int GetScore()
	{
		return 42;
	}
}

namespace UFunctionTest
{
	// Observe that GetScore returns 42 on a live actor.
	UFUNCTION()
	int GetScoreReturnsFortyTwo(AUFuncReturnActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		return Actor.GetScore();
	}

	// Observe that a second instance also returns 42.
	UFUNCTION()
	int SecondInstanceReturnsFortyTwo(AUFuncReturnActor Second)
	{
		if (Second == nullptr)
		{
			return -1;
		}
		AUFuncReturnActor First;
		return Second.GetScore();
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncReturnActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */

/**
 * @begin category-specifier
 * @summary Category on an actor method. Attack is a valid Category = "Combat" UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncCategoryActor : AActor
{
	// Category UFUNCTION used to prove the specifier compiles.
	UFUNCTION(Category = "Combat")
	void Attack()
	{
	}
}

namespace UFunctionTest
{
	// Observe that Attack can be invoked on a live actor handle.
	UFUNCTION()
	int AttackCallCompletes(AUFuncCategoryActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.Attack();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncCategoryActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncCategoryActor First;
		AUFuncCategoryActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin client-specifier
 * @summary Client on an actor method. ClientReceiveData is a valid Client UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncClientActor : AActor
{
	// Client UFUNCTION used to prove the specifier compiles.
	UFUNCTION(Client)
	void ClientReceiveData()
	{
	}
}

namespace UFunctionTest
{
	// Observe that ClientReceiveData can be invoked on a live actor handle.
	UFUNCTION()
	int ClientReceiveDataCallCompletes(AUFuncClientActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.ClientReceiveData();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncClientActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncClientActor First;
		AUFuncClientActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin combined-callable-and-category
 * @summary BlueprintCallable combined with Category. MoveForward is a valid multi-specifier UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncMultiSpecActor : AActor
{
	// Combined BlueprintCallable and Category UFUNCTION.
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void MoveForward()
	{
	}
}

namespace UFunctionTest
{
	// Observe that MoveForward can be invoked on a live actor handle.
	UFUNCTION()
	int MoveForwardCallCompletes(AUFuncMultiSpecActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.MoveForward();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncMultiSpecActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncMultiSpecActor First;
		AUFuncMultiSpecActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin global-u-function-creates-statics-class
 * @summary A global UFUNCTION materializes a statics class. GetGlobalValue returns 42, 0 is a distinct unused boundary, and repeating the call is stable.
 */
// Global BlueprintCallable UFUNCTION that always returns 42.
UFUNCTION(BlueprintCallable)
int GetGlobalValue()
{
	return 42;
}

namespace UFunctionTest
{
	// Observe that GetGlobalValue returns 42.
	UFUNCTION()
	bool GlobalValueIsFortyTwo()
	{
		return GetGlobalValue() == 42;
	}

	// Observe that GetGlobalValue is not the unused zero boundary.
	UFUNCTION()
	bool GlobalValueIsNotZero()
	{
		return GetGlobalValue() != 0;
	}

	// Observe that repeating GetGlobalValue is stable.
	UFUNCTION()
	bool GlobalValueRepeatCallIsStable()
	{
		int First = GetGlobalValue();
		if (First != 42)
		{
			return false;
		}
		return GetGlobalValue() == 42;
	}
}
/** @end */

/**
 * @begin global-u-function-sanitizes-module-name-for-statics-class
 * @summary A global UFUNCTION with a sanitizable module path still returns a stable value. GetSanitizedGlobalValue returns 77, 0 is unused, and repeating the call is stable.
 */
// Global BlueprintCallable UFUNCTION that always returns 77.
UFUNCTION(BlueprintCallable)
int GetSanitizedGlobalValue()
{
	return 77;
}

namespace UFunctionTest
{
	// Observe that GetSanitizedGlobalValue returns 77.
	UFUNCTION()
	bool SanitizedGlobalValueIsSeventySeven()
	{
		return GetSanitizedGlobalValue() == 77;
	}

	// Observe that GetSanitizedGlobalValue is not the unused zero boundary.
	UFUNCTION()
	bool SanitizedGlobalValueIsNotZero()
	{
		return GetSanitizedGlobalValue() != 0;
	}

	// Observe that repeating GetSanitizedGlobalValue is stable.
	UFUNCTION()
	bool SanitizedGlobalValueRepeatCallIsStable()
	{
		int First = GetSanitizedGlobalValue();
		if (First != 77)
		{
			return false;
		}
		return GetSanitizedGlobalValue() == 77;
	}
}
/** @end */

/**
 * @begin net-multicast-specifier
 * @summary NetMulticast on an actor method. MulticastEffect is a valid NetMulticast UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncNetMCActor : AActor
{
	// NetMulticast UFUNCTION used to prove the specifier compiles.
	UFUNCTION(NetMulticast)
	void MulticastEffect()
	{
	}
}

namespace UFunctionTest
{
	// Observe that MulticastEffect can be invoked on a live actor handle.
	UFUNCTION()
	int MulticastEffectCallCompletes(AUFuncNetMCActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.MulticastEffect();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncNetMCActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncNetMCActor First;
		AUFuncNetMCActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin server-specifier
 * @summary Server on an actor method. ServerDoAction is a valid Server UFUNCTION, a default handle is null, and assigning one handle to another aliases the same object.
 * @topic Deferred
 */
class AUFuncServerActor : AActor
{
	// Server UFUNCTION used to prove the specifier compiles.
	UFUNCTION(Server)
	void ServerDoAction()
	{
	}
}

namespace UFunctionTest
{
	// Observe that ServerDoAction can be invoked on a live actor handle.
	UFUNCTION()
	int ServerDoActionCallCompletes(AUFuncServerActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.ServerDoAction();
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncServerActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}

	// Observe that assigning one handle to another aliases the same object.
	UFUNCTION()
	bool AssignAliasesHandle()
	{
		AUFuncServerActor First;
		AUFuncServerActor Second;
		First = Second;
		return First is Second;
	}
}
/** @end */

/**
 * @begin static-global-advanced-metadata-and-namespace-matrix
 * @summary Static UFUNCTION metadata plus a helper namespace. StaticMetadataAction(20) is 42, StaticPureAlias(30, 9) is 42, and StaticOutAction(16) writes 42. Scale(0) is 0, Mix(0, 0) is 3, StaticPureAlias default Bias Mix(0, 1) is.
 * @topic Deferred
 */
namespace CoverageUFunctionStaticHelpers
{
	// Doubles the incoming value.
	int Scale(int Value)
	{
		return Value * 2;
	}

	// Mixes two values with a constant offset of 3.
	int Mix(int A, int B)
	{
		return A + B + 3;
	}
}

// Static metadata-rich UFUNCTION that scales Value and adds 2.
UFUNCTION(BlueprintCallable, Category="Coverage|StaticMeta", meta=(DisplayName="Static Meta Action", Keywords="static meta coverage", ToolTip="Static meta tooltip", ShortToolTip="Static short tooltip", CompactNodeTitle="SMA", DeprecatedFunction, DeprecationMessage="Use StaticMetaReplacement", DevelopmentOnly, BlueprintInternalUseOnly, CustomCoverageKey="StaticCustom"))
int StaticMetadataAction(int Value)
{
	return CoverageUFunctionStaticHelpers::Scale(Value) + 2;
}

// Static BlueprintPure UFUNCTION with a default Bias of 1.
UFUNCTION(BlueprintPure, Category="Coverage|StaticMeta", meta=(ScriptName="StaticAliasName", ReturnDisplayName="Coverage Return", AdvancedDisplay="Bias"))
int StaticPureAlias(int Value, int Bias = 1)
{
	return CoverageUFunctionStaticHelpers::Mix(Value, Bias);
}

// Static UFUNCTION that writes Scale(Input) + 10 to an out parameter.
UFUNCTION(BlueprintCallable, Category="Coverage|StaticMeta")
void StaticOutAction(int Input, int&out Output)
{
	Output = CoverageUFunctionStaticHelpers::Scale(Input) + 10;
}

namespace UFunctionTest
{
	// Observe StaticMetadataAction(20).
	UFUNCTION()
	int MetadataActionTwenty()
	{
		return StaticMetadataAction(20);
	}

	// Observe StaticPureAlias with an explicit Bias of 9.
	UFUNCTION()
	int PureAliasExplicitBias()
	{
		return StaticPureAlias(30, 9);
	}

	// Observe StaticOutAction writing 42 for Input 16.
	UFUNCTION()
	int OutActionSixteen()
	{
		int Output = 0;
		StaticOutAction(16, Output);
		return Output;
	}

	// Observe Scale at the zero boundary.
	UFUNCTION()
	int ScaleZero()
	{
		return CoverageUFunctionStaticHelpers::Scale(0);
	}

	// Observe Mix of two zeros.
	UFUNCTION()
	int MixZeros()
	{
		return CoverageUFunctionStaticHelpers::Mix(0, 0);
	}

	// Observe StaticPureAlias using the default Bias with Value 0.
	UFUNCTION()
	int PureAliasDefaultBiasZeroValue()
	{
		return StaticPureAlias(0);
	}

	// Observe StaticOutAction at the zero boundary.
	UFUNCTION()
	int OutActionZeroBoundary()
	{
		int Output = -1;
		StaticOutAction(0, Output);
		return Output;
	}
}
/** @end */

/**
 * @begin static-global-complex-parameter-matrix
 * @summary Global UFUNCTION struct, array, out, and return matrix. Scoring a live payload with Count 10, "Payload", and {7,8,9} yields 42. Filling a live payload writes Count 17, Label GlobalPayload, and OutScore 30. Returning a.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FUFunctionGlobalPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

// Score a payload plus array, gated by whether WorldContextObject is live.
UFUNCTION(BlueprintCallable, Category="Coverage|GlobalComplex")
int StaticScorePayload(UObject WorldContextObject, const FUFunctionGlobalPayload&in Payload, const TArray<int>&in Values)
{
	int Sum = 0;
	for (int Value : Values)
	{
		Sum += Value;
	}

	return (WorldContextObject != nullptr ? 1 : 0) + Payload.Count + Payload.Label.Len() + Sum;
}

// Fill an out payload and out score from the world-context gate.
UFUNCTION(BlueprintCallable, Category="Coverage|GlobalComplex")
void StaticFillPayload(UObject WorldContextObject, FUFunctionGlobalPayload&out OutPayload, int&out OutScore)
{
	OutPayload.Count = WorldContextObject != nullptr ? 17 : -17;
	OutPayload.Label = "GlobalPayload";
	OutScore = OutPayload.Count + OutPayload.Label.Len();
}

// Return a payload whose Count is Value or -Value depending on the context.
UFUNCTION(BlueprintPure, Category="Coverage|GlobalComplex")
FUFunctionGlobalPayload StaticReturnPayload(UObject WorldContextObject, int Value)
{
	FUFunctionGlobalPayload Payload;
	Payload.Count = WorldContextObject != nullptr ? Value : -Value;
	Payload.Label = "ReturnedGlobal";
	return Payload;
}

namespace UFunctionTest
{
	// Observe scoring a live payload of Count 10, "Payload", and {7,8,9}.
	UFUNCTION()
	int ScoreLivePayload(UObject WorldContextObject)
	{
		FUFunctionGlobalPayload Payload;
		Payload.Count = 10;
		Payload.Label = "Payload";
		TArray<int> Values;
		Values.Add(7);
		Values.Add(8);
		Values.Add(9);
		return StaticScorePayload(WorldContextObject, Payload, Values);
	}

	// Observe scoring an empty payload against a null world context.
	UFUNCTION()
	int ScoreEmptyNullWorld()
	{
		FUFunctionGlobalPayload Payload;
		TArray<int> Values;
		return StaticScorePayload(nullptr, Payload, Values);
	}

	// Observe filling a payload against a live world context.
	UFUNCTION()
	bool FillLivePayload(UObject WorldContextObject)
	{
		FUFunctionGlobalPayload OutPayload;
		int OutScore = 0;
		StaticFillPayload(WorldContextObject, OutPayload, OutScore);
		if (OutPayload.Count != 17)
		{
			return false;
		}
		if (OutPayload.Label != "GlobalPayload")
		{
			return false;
		}
		return OutScore == 30;
	}

	// Observe filling a payload against a null world context.
	UFUNCTION()
	bool FillNullWorld()
	{
		FUFunctionGlobalPayload OutPayload;
		int OutScore = 0;
		StaticFillPayload(nullptr, OutPayload, OutScore);
		if (OutPayload.Count != -17)
		{
			return false;
		}
		if (OutPayload.Label != "GlobalPayload")
		{
			return false;
		}
		return OutScore == -4;
	}

	// Observe returning a payload against a live world context.
	UFUNCTION()
	bool ReturnLivePayload(UObject WorldContextObject)
	{
		FUFunctionGlobalPayload Payload = StaticReturnPayload(WorldContextObject, 42);
		if (Payload.Count != 42)
		{
			return false;
		}
		return Payload.Label == "ReturnedGlobal";
	}

	// Observe that a null world context negates the returned Count.
	UFUNCTION()
	bool ReturnNullNegatesValue()
	{
		FUFunctionGlobalPayload Payload = StaticReturnPayload(nullptr, 42);
		if (Payload.Count != -42)
		{
			return false;
		}
		return Payload.Label == "ReturnedGlobal";
	}
}
/** @end */

/**
 * @begin static-global-function-reflection-and-runtime-call
 * @summary A global UFUNCTION on the generated statics class. CoverageGlobalAdd adds 34 when WorldContext is live, returns -1 for a null context, and Value 0 returns 34.
 */
// Global add that uses WorldContextObject as a live-context gate.
UFUNCTION(BlueprintCallable, Category="Coverage|Global", meta=(WorldContext="WorldContextObject", DisplayName="Coverage Global Add"))
int CoverageGlobalAdd(UObject WorldContextObject, int Value)
{
	return WorldContextObject != nullptr ? Value + 34 : -1;
}

namespace UFunctionTest
{
	// Observe CoverageGlobalAdd with a live world context and Value 8.
	UFUNCTION()
	int CoverageGlobalAddLiveContext(UObject WorldContextObject)
	{
		return CoverageGlobalAdd(WorldContextObject, 8);
	}

	// Observe CoverageGlobalAdd with a null world context.
	UFUNCTION()
	int CoverageGlobalAddNullWorldContext()
	{
		return CoverageGlobalAdd(nullptr, 8);
	}

	// Observe CoverageGlobalAdd with a live context and Value 0.
	UFUNCTION()
	int CoverageGlobalAddZeroValue(UObject WorldContextObject)
	{
		return CoverageGlobalAdd(WorldContextObject, 0);
	}
}
/** @end */

/**
 * @begin static-world-context-generation-matrix
 * @summary Generated versus explicit WorldContext on static UFUNCTION. A generated context adds 10, an explicit matching actor adds 20, a null explicit context returns -20, and Value 0 is 10 with a live generated context.
 */
// Static UFUNCTION that relies on the generated __WorldContext().
UFUNCTION(BlueprintCallable, Category="Coverage|StaticWorld")
int StaticNeedsGeneratedWorldContext(int Value)
{
	return __WorldContext() != nullptr ? Value + 10 : -10;
}

/*
 * Static UFUNCTION that takes an explicit WorldContextObject and checks it
 * against __WorldContext and GetCurrentWorld.
 */
UFUNCTION(BlueprintCallable, Category="Coverage|StaticWorld", meta=(WorldContext="WorldContextObject"))
int StaticUsesExplicitWorldContext(AActor WorldContextObject, int Value)
{
	if (__WorldContext() != WorldContextObject)
	{
		return -20;
	}

	UWorld CurrentWorld = GetCurrentWorld();
	if (CurrentWorld == nullptr || CurrentWorld != WorldContextObject.GetWorld())
	{
		return -30;
	}

	return Value + 20;
}

namespace UFunctionTest
{
	// Observe the generated-context path with Value 32.
	UFUNCTION()
	int GeneratedWorldContextLive()
	{
		return StaticNeedsGeneratedWorldContext(32);
	}

	// Observe the explicit-context path with Value 22.
	UFUNCTION()
	int ExplicitWorldContextLive(AActor WorldContextObject)
	{
		return StaticUsesExplicitWorldContext(WorldContextObject, 22);
	}

	// Observe the explicit-context path with a null actor.
	UFUNCTION()
	int ExplicitWorldContextNullMismatch()
	{
		return StaticUsesExplicitWorldContext(nullptr, 22);
	}

	// Observe the generated-context zero boundary.
	UFUNCTION()
	int GeneratedWorldContextZeroBoundary()
	{
		return StaticNeedsGeneratedWorldContext(0);
	}
}
/** @end */

/**
 * @begin access-modifier-function-flag-matrix
 * @summary Private, protected, and public UFUNCTION access matrix. CallAccessMatrix returns 969 and StoredValue 321. Default StoredValue is 0, and a second instance stays 0 after the first dispatch.
 */
UCLASS()
class ACoverageUFunctionAccessActor : AActor
{
	UPROPERTY()
	int StoredValue = 0;

	// Private callable that adds Value to StoredValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|Access")
	private void PrivateCallable(int Value)
	{
		StoredValue += Value;
	}

	// Private pure getter that returns StoredValue + 1.
	UFUNCTION(BlueprintPure, Category="Coverage|Access")
	private int PrivatePureValue() const
	{
		return StoredValue + 1;
	}

	// Protected callable that adds Value * 10 to StoredValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|Access")
	protected void ProtectedCallable(int Value)
	{
		StoredValue += Value * 10;
	}

	// Protected pure getter that returns StoredValue + 2.
	UFUNCTION(BlueprintPure, Category="Coverage|Access")
	protected int ProtectedPureValue() const
	{
		return StoredValue + 2;
	}

	// Public callable that adds Value * 100 to StoredValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|Access")
	void PublicCallable(int Value)
	{
		StoredValue += Value * 100;
	}

	// Public pure getter that returns StoredValue + 3.
	UFUNCTION(BlueprintPure, Category="Coverage|Access")
	int PublicPureValue() const
	{
		return StoredValue + 3;
	}

	// Dispatch private, protected, and public callables then sum the pure getters.
	UFUNCTION(BlueprintCallable, Category="Coverage|Access")
	int CallAccessMatrix()
	{
		PrivateCallable(1);
		ProtectedCallable(2);
		PublicCallable(3);
		return PrivatePureValue() + ProtectedPureValue() + PublicPureValue();
	}

	// Observe CallAccessMatrix returning 969.
	UFUNCTION()
	int AccessMatrixResult()
	{
		return CallAccessMatrix();
	}

	// Observe StoredValue after CallAccessMatrix.
	UFUNCTION()
	int AccessMatrixStoredValue()
	{
		CallAccessMatrix();
		return StoredValue;
	}

	// Observe the default StoredValue of 0.
	UFUNCTION()
	int DefaultStoredValue()
	{
		return StoredValue;
	}

	// Observe that dispatching this instance leaves another at 0.
	UFUNCTION()
	bool AccessMatrixIsIndependentAcrossInstances(ACoverageUFunctionAccessActor Other)
	{
		int FirstResult = CallAccessMatrix();
		if (FirstResult != 969)
		{
			return false;
		}
		if (StoredValue != 321)
		{
			return false;
		}
		return Other.StoredValue == 0;
	}
}
/** @end */

/**
 * @begin advanced-function-metadata-and-runtime-matrix
 * @summary Rich UFUNCTION metadata plus an EditorOnly companion. C++ verifies MetadataRichAction(this, class, "Meta", 30, 5) == 42, so those names are part of the contract and are kept verbatim.
 */
UCLASS()
class ACoverageUFunctionAdvancedMetadataActor : AActor
{
	UPROPERTY()
	int LastScore = 0;

	// Score a rich-metadata action from target, class, label length, required and optional values.
	UFUNCTION(BlueprintCallable, BlueprintProtected, Category="Coverage|AdvancedMeta", meta=(ScriptName="CoverageRenamedAction", DeprecatedFunction, DeprecationMessage="Use ReplacementAction", DevelopmentOnly, BlueprintInternalUseOnly, DefaultToSelf="Target", HidePin="Target", AutoCreateRefTerm="Label", DeterminesOutputType="RequestedClass", ExpandEnumAsExecs="ExecResult", CustomCoverageKey="CustomValue"))
	int MetadataRichAction(UObject Target, UClass RequestedClass, FString Label, int RequiredValue, int OptionalValue = 5)
	{
		LastScore = (Target != nullptr ? 1 : 0)
			+ (RequestedClass != nullptr ? 2 : 0)
			+ Label.Len()
			+ RequiredValue
			+ OptionalValue;
		return LastScore;
	}

	// Editor-only companion action with no runtime state.
	UFUNCTION(BlueprintCallable, meta=(EditorOnly))
	void EditorOnlyMetaAction()
	{
	}

	// Observe that the nominal metadata-rich call scores 42.
	UFUNCTION()
	int Nominal42()
	{
		return MetadataRichAction(
			this,
			ACoverageUFunctionAdvancedMetadataActor::StaticClass(),
			"Meta",
			30,
			5);
	}

	// Observe that nulls, an empty label and the default optional value score 5.
	UFUNCTION()
	int NullEmptyDefaultOptional()
	{
		return MetadataRichAction(nullptr, nullptr, "", 0);
	}

	// Observe that an untouched actor has LastScore 0.
	UFUNCTION()
	int DefaultScore()
	{
		return LastScore;
	}
}
/** @end */

/**
 * @begin basic-member-and-const-reflection-call
 * @summary A plain member setter plus a const getter. SetStoredValue(123) then GetStoredValue returns 123. The default StoredValue is 5, SetStoredValue(0) writes 0, and a second instance stays at 5.
 */
UCLASS()
class ACoverageUFunctionBasicActor : AActor
{
	UPROPERTY()
	int StoredValue = 5;

	// Write StoredValue.
	UFUNCTION()
	void SetStoredValue(int Value)
	{
		StoredValue = Value;
	}

	// Read StoredValue through a const UFUNCTION.
	UFUNCTION()
	int GetStoredValue() const
	{
		return StoredValue;
	}

	// Observe SetStoredValue(123) then GetStoredValue.
	UFUNCTION()
	int SetThenGetStoredValue()
	{
		SetStoredValue(123);
		return GetStoredValue();
	}

	// Observe the default StoredValue of 5.
	UFUNCTION()
	int DefaultStoredValueIsFive()
	{
		return GetStoredValue();
	}

	// Observe SetStoredValue at the zero boundary.
	UFUNCTION()
	int ZeroStoredValueBoundary()
	{
		SetStoredValue(0);
		return GetStoredValue();
	}

	// Observe that writing this instance leaves another at 5.
	UFUNCTION()
	bool StoredValueIsIndependentAcrossInstances(ACoverageUFunctionBasicActor Other)
	{
		SetStoredValue(123);
		if (GetStoredValue() != 123)
		{
			return false;
		}
		return Other.GetStoredValue() == 5;
	}
}
/** @end */

/**
 * @begin blueprint-authority-only-specifier-sets-flag
 * @summary BlueprintAuthorityOnly compiles and is callable. AuthorityAction exists so C++ can check FUNC_BlueprintAuthorityOnly. A nullptr handle is the empty vector, and a second call remains a no-op.
 */
UCLASS()
class UAuthorityOnlyTestObj : UObject
{
	// BlueprintAuthorityOnly UFUNCTION used to prove the specifier compiles.
	UFUNCTION(BlueprintAuthorityOnly)
	void AuthorityAction()
	{
	}

	// Observe that AuthorityAction can be invoked once.
	UFUNCTION()
	int AuthorityActionEmptyCall()
	{
		AuthorityAction();
		return 1;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		UAuthorityOnlyTestObj Object = nullptr;
		return Object == nullptr;
	}

	// Observe that a second AuthorityAction call remains a no-op.
	UFUNCTION()
	int AuthorityActionRepeatCall()
	{
		AuthorityAction();
		AuthorityAction();
		return 1;
	}
}
/** @end */

/**
 * @begin blueprint-callable-suppression-and-specifier-order-matrix
 * @summary Last specifier wins for BlueprintCallable and BlueprintPure. CallableThenHidden(10) writes 11, HiddenThenCallable(20) writes 22, HiddenExecCommand(30) writes 35, PureThenHidden(4) is 42, HiddenThenPure(5) is 44. Default.
 */
UCLASS()
class ACoverageUFunctionCallableOrderActor : AActor
{
	UPROPERTY()
	int StoredValue = 0;

	// BlueprintCallable then NotBlueprintCallable writes Value + 1.
	UFUNCTION(BlueprintCallable, NotBlueprintCallable, Category="Coverage|CallableOrder")
	void CallableThenHidden(int Value)
	{
		StoredValue = Value + 1;
	}

	// NotBlueprintCallable then BlueprintCallable writes Value + 2.
	UFUNCTION(NotBlueprintCallable, BlueprintCallable, Category="Coverage|CallableOrder")
	void HiddenThenCallable(int Value)
	{
		StoredValue = Value + 2;
	}

	// BlueprintPure then NotBlueprintCallable returns StoredValue + Value + 3.
	UFUNCTION(BlueprintPure, NotBlueprintCallable, Category="Coverage|CallableOrder")
	int PureThenHidden(int Value) const
	{
		return StoredValue + Value + 3;
	}

	// NotBlueprintCallable then BlueprintPure returns StoredValue + Value + 4.
	UFUNCTION(NotBlueprintCallable, BlueprintPure, Category="Coverage|CallableOrder")
	int HiddenThenPure(int Value) const
	{
		return StoredValue + Value + 4;
	}

	// Hidden Exec command that writes Value + 5.
	UFUNCTION(NotBlueprintCallable, Exec, Category="Coverage|CallableOrder")
	void HiddenExecCommand(int Value)
	{
		StoredValue = Value + 5;
	}

	// Read StoredValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|CallableOrder")
	int ReadStoredValue() const
	{
		return StoredValue;
	}

	// Observe CallableThenHidden(10), HiddenThenCallable(20), HiddenExecCommand(30).
	UFUNCTION()
	int VoidSequence()
	{
		CallableThenHidden(10);
		if (ReadStoredValue() != 11)
		{
			return -1;
		}
		HiddenThenCallable(20);
		if (ReadStoredValue() != 22)
		{
			return -2;
		}
		HiddenExecCommand(30);
		return ReadStoredValue();
	}

	// Observe PureThenHidden(4) after HiddenExecCommand(30).
	UFUNCTION()
	int PureAfterExec()
	{
		HiddenExecCommand(30);
		return PureThenHidden(4);
	}

	// Observe HiddenThenPure(5) after HiddenExecCommand(30).
	UFUNCTION()
	int HiddenThenPureAfterExec()
	{
		HiddenExecCommand(30);
		return HiddenThenPure(5);
	}

	// Observe the default StoredValue of 0.
	UFUNCTION()
	int DefaultZero()
	{
		return ReadStoredValue();
	}

	// Observe PureThenHidden(0) at the default StoredValue.
	UFUNCTION()
	int PureAtDefaultZero()
	{
		return PureThenHidden(0);
	}

	// Observe that writing this instance leaves another at 0.
	UFUNCTION()
	bool CallableOrderIsIndependentAcrossInstances(ACoverageUFunctionCallableOrderActor Other)
	{
		CallableThenHidden(10);
		if (ReadStoredValue() != 11)
		{
			return false;
		}
		return Other.ReadStoredValue() == 0;
	}
}
/** @end */

/**
 * @begin blueprint-event-callable-pure-and-out-parameter-matrix
 * @summary BlueprintEvent callable, pure, and out combinations. Direct OutEvent(25, "Direct") returns 36 and writes 31. DispatchEventCombinationMatrix returns 131. After dispatch-only, each call count is 1. PureConstEvent(0) is 20.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionEventCombinationActor : AActor
{
	UPROPERTY()
	int PlainEventCalls = 0;

	UPROPERTY()
	int CallableEventCalls = 0;

	UPROPERTY()
	int OutEventCalls = 0;

	// Plain BlueprintEvent that increments PlainEventCalls.
	UFUNCTION(BlueprintEvent, Category="Coverage|EventCombos")
	void PlainEvent()
	{
		PlainEventCalls += 1;
	}

	// Callable BlueprintEvent that returns Value + 10.
	UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventCombos", meta=(DisplayName="Callable Event", Keywords="event callable"))
	int CallableEvent(int Value)
	{
		CallableEventCalls += 1;
		return Value + 10;
	}

	// Pure const BlueprintEvent that returns Value + 20.
	UFUNCTION(BlueprintEvent, BlueprintPure, Category="Coverage|EventCombos", meta=(CompactNodeTitle="PEV"))
	int PureConstEvent(int Value) const
	{
		return Value + 20;
	}

	// Callable BlueprintEvent that writes Value + Label.Len() and returns that plus 5.
	UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventCombos", meta=(AdvancedDisplay="Label"))
	int OutEvent(int Value, FString Label, int&out OutValue)
	{
		OutEventCalls += 1;
		OutValue = Value + Label.Len();
		return OutValue + 5;
	}

	// Dispatch the four event forms and score the results.
	UFUNCTION(BlueprintCallable, Category="Coverage|EventCombos")
	int DispatchEventCombinationMatrix()
	{
		PlainEvent();
		int Score = CallableEvent(12);
		Score += PureConstEvent(10);
		int OutValue = 0;
		Score += OutEvent(30, "Seven!!", OutValue);
		return Score + OutValue;
	}

	// Observe OutEvent(25, "Direct").
	UFUNCTION()
	int DirectOutEvent()
	{
		int OutValue = 0;
		int Result = OutEvent(25, "Direct", OutValue);
		if (OutValue != 31)
		{
			return -1;
		}
		return Result;
	}

	// Observe DispatchEventCombinationMatrix.
	UFUNCTION()
	int DispatchScore()
	{
		return DispatchEventCombinationMatrix();
	}

	// Observe call counts after a dispatch-only run.
	UFUNCTION()
	bool DispatchCallCounts()
	{
		DispatchEventCombinationMatrix();
		if (PlainEventCalls != 1)
		{
			return false;
		}
		if (CallableEventCalls != 1)
		{
			return false;
		}
		return OutEventCalls == 1;
	}

	// Observe PureConstEvent(0).
	UFUNCTION()
	int PureZeroBoundary()
	{
		return PureConstEvent(0);
	}

	// Observe the default call-count sum of 0.
	UFUNCTION()
	int DefaultCallCounts()
	{
		return PlainEventCalls + CallableEventCalls + OutEventCalls;
	}

	// Observe OutEvent(0, "") writing 0 and returning 5.
	UFUNCTION()
	int EmptyOutBoundary()
	{
		int OutValue = -1;
		int Result = OutEvent(0, "", OutValue);
		if (OutValue != 0)
		{
			return -1;
		}
		return Result;
	}
}
/** @end */

/**
 * @begin blueprint-event-default-arguments-and-ref-parameter-matrix
 * @summary BlueprintEvent defaults and a mutable ref. EventWithDefaults() is 23 and LastLabel DefaultLabel. EventWithMutableRef(20) writes 25 and returns 26. DispatchDefaultEvents is 74. EventWithDefaults(0,"") is 0. Default.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionEventDefaultRefActor : AActor
{
	UPROPERTY()
	int LastMutable = 0;

	UPROPERTY()
	FString LastLabel;

	UPROPERTY()
	int EventCallCount = 0;

	// BlueprintEvent with default Value 11 and Label DefaultLabel.
	UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventDefaults", meta=(AutoCreateRefTerm="Label"))
	int EventWithDefaults(int Value = 11, const FString&in Label = "DefaultLabel")
	{
		EventCallCount += 1;
		LastLabel = Label;
		return Value + Label.Len();
	}

	// BlueprintEvent that mutates an inout integer by Bonus, default 5.
	UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventDefaults", meta=(DisplayName="Mutable Ref Event"))
	int EventWithMutableRef(int&inout MutableValue, int Bonus = 5)
	{
		EventCallCount += 1;
		MutableValue += Bonus;
		LastMutable = MutableValue;
		return MutableValue + 1;
	}

	// Dispatch EventWithDefaults() then EventWithMutableRef(20).
	UFUNCTION(BlueprintCallable, Category="Coverage|EventDefaults")
	int DispatchDefaultEvents()
	{
		int Score = EventWithDefaults();
		int Mutable = 20;
		Score += EventWithMutableRef(Mutable);
		return Score + Mutable;
	}

	// Observe EventWithDefaults with omitted arguments.
	UFUNCTION()
	int OmittedArgs()
	{
		return EventWithDefaults();
	}

	// Observe EventWithMutableRef of 20 writing 25 and returning 26.
	UFUNCTION()
	int MutableRefTwenty()
	{
		int Mutable = 20;
		int Result = EventWithMutableRef(Mutable);
		if (Mutable != 25 || LastMutable != 25)
		{
			return -1;
		}
		return Result;
	}

	// Observe DispatchDefaultEvents.
	UFUNCTION()
	int DispatchScore()
	{
		return DispatchDefaultEvents();
	}

	// Observe EventCallCount, LastMutable, and LastLabel after dispatch.
	UFUNCTION()
	bool DispatchState()
	{
		DispatchDefaultEvents();
		if (EventCallCount != 2)
		{
			return false;
		}
		if (LastMutable != 25)
		{
			return false;
		}
		return LastLabel == "DefaultLabel";
	}

	// Observe EventWithDefaults(0, "").
	UFUNCTION()
	int EmptyZeroBoundary()
	{
		return EventWithDefaults(0, "");
	}

	// Observe the default EventCallCount of 0.
	UFUNCTION()
	int DefaultCallCount()
	{
		return EventCallCount;
	}
}
/** @end */

/**
 * @begin blueprint-event-reflects-and-invokes-implementation
 * @summary A BlueprintEvent implementation plus a script caller. ComputeEventValue(25) is 42 and LastInputValue 25. CallEventFromScript(5) is 22. ComputeEventValue(0) is 17. Default EventCallCount is 0, and a second instance stays.
 */
UCLASS()
class ACoverageUFunctionEventActor : AActor
{
	UPROPERTY()
	int EventCallCount = 0;

	UPROPERTY()
	int LastInputValue = 0;

	// BlueprintEvent that records Value and returns Value + 17.
	UFUNCTION(BlueprintEvent, Category="Coverage|Events", meta=(DisplayName="Compute Event Value"))
	int ComputeEventValue(int Value)
	{
		EventCallCount += 1;
		LastInputValue = Value;
		return Value + 17;
	}

	// Script caller that forwards to ComputeEventValue.
	UFUNCTION()
	int CallEventFromScript(int Value)
	{
		return ComputeEventValue(Value);
	}

	// Observe ComputeEventValue(25).
	UFUNCTION()
	int DirectTwentyFive()
	{
		return ComputeEventValue(25);
	}

	// Observe CallEventFromScript(5) after ComputeEventValue(25).
	UFUNCTION()
	int ScriptCallerFive()
	{
		ComputeEventValue(25);
		return CallEventFromScript(5);
	}

	// Observe EventCallCount after both the direct and script calls.
	UFUNCTION()
	int CallCountAfterBoth()
	{
		ComputeEventValue(25);
		CallEventFromScript(5);
		return EventCallCount;
	}

	// Observe ComputeEventValue(0).
	UFUNCTION()
	int ZeroBoundary()
	{
		return ComputeEventValue(0);
	}

	// Observe the default EventCallCount of 0.
	UFUNCTION()
	int DefaultCallCount()
	{
		return EventCallCount;
	}

	// Observe that dispatching this instance leaves another at 0.
	UFUNCTION()
	bool EventIsIndependentAcrossInstances(ACoverageUFunctionEventActor Other)
	{
		ComputeEventValue(25);
		if (EventCallCount != 1)
		{
			return false;
		}
		if (LastInputValue != 25)
		{
			return false;
		}
		return Other.EventCallCount == 0;
	}
}
/** @end */

/**
 * @begin blueprint-pure-out-only-and-inout-runtime-matrix
 * @summary BlueprintPure out-only and inout with no return property. FillPureOut(5) writes 22 / "Base:5". MutatePureInout(4,"Seed") writes 21 / "Seed:Base". DispatchPureOutMatrix is 59 and StoredLabel "Base:5|Input:Base".
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionPureOutActor : AActor
{
	UPROPERTY()
	int StoredValue = 17;

	UPROPERTY()
	FString StoredLabel = "Base";

	// Fill out value and label from StoredValue + Seed.
	UFUNCTION(BlueprintPure, Category="Coverage|PureOut", meta=(DisplayName="Fill Pure Out"))
	void FillPureOut(int Seed, int&out OutValue, FString&out OutLabel) const
	{
		OutValue = StoredValue + Seed;
		OutLabel = StoredLabel + ":" + Seed;
	}

	// Mutate inout value and label using StoredValue and StoredLabel.
	UFUNCTION(BlueprintPure, Category="Coverage|PureOut")
	void MutatePureInout(int&inout Value, FString&inout Label) const
	{
		Value += StoredValue;
		Label = Label + ":" + StoredLabel;
	}

	// Dispatch FillPureOut(5) and MutatePureInout(3,"Input") and score the results.
	UFUNCTION(BlueprintCallable, Category="Coverage|PureOut")
	int DispatchPureOutMatrix()
	{
		int OutValue = 0;
		FString OutLabel;
		FillPureOut(5, OutValue, OutLabel);

		int InOutValue = 3;
		FString InOutLabel = "Input";
		MutatePureInout(InOutValue, InOutLabel);
		StoredLabel = OutLabel + "|" + InOutLabel;
		return OutValue + InOutValue + StoredLabel.Len();
	}

	// Observe FillPureOut(5).
	UFUNCTION()
	bool FillSeedFive()
	{
		int OutValue = 0;
		FString OutLabel;
		FillPureOut(5, OutValue, OutLabel);
		if (OutValue != 22)
		{
			return false;
		}
		return OutLabel == "Base:5";
	}

	// Observe MutatePureInout of 4 / "Seed".
	UFUNCTION()
	bool MutateSeed()
	{
		int Value = 4;
		FString Label = "Seed";
		MutatePureInout(Value, Label);
		if (Value != 21)
		{
			return false;
		}
		return Label == "Seed:Base";
	}

	// Observe DispatchPureOutMatrix.
	UFUNCTION()
	int DispatchScore()
	{
		return DispatchPureOutMatrix();
	}

	// Observe StoredLabel after DispatchPureOutMatrix.
	UFUNCTION()
	FString DispatchStoredLabel()
	{
		DispatchPureOutMatrix();
		return StoredLabel;
	}

	// Observe FillPureOut(0) writing StoredValue.
	UFUNCTION()
	int FillZeroBoundary()
	{
		int OutValue = -1;
		FString OutLabel;
		FillPureOut(0, OutValue, OutLabel);
		return OutValue;
	}

	// Observe the default StoredValue 17 and StoredLabel Base.
	UFUNCTION()
	bool DefaultStored()
	{
		if (StoredValue != 17)
		{
			return false;
		}
		return StoredLabel == "Base";
	}
}
/** @end */

/**
 * @begin call-in-editor-specifier-sets-flag
 * @summary CallInEditor compiles and is callable. EditorOnlyAction exists so C++ can check CallInEditor metadata. A nullptr handle is the empty vector, and a second call remains a no-op.
 */
UCLASS()
class UCallInEditorTestObj : UObject
{
	// CallInEditor UFUNCTION used to prove the specifier compiles.
	UFUNCTION(CallInEditor)
	void EditorOnlyAction()
	{
	}

	// Observe that EditorOnlyAction can be invoked once.
	UFUNCTION()
	int EditorOnlyActionEmptyCall()
	{
		EditorOnlyAction();
		return 1;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		UCallInEditorTestObj Object = nullptr;
		return Object == nullptr;
	}

	// Observe that a second EditorOnlyAction call remains a no-op.
	UFUNCTION()
	int EditorOnlyActionRepeatCall()
	{
		EditorOnlyAction();
		EditorOnlyAction();
		return 1;
	}
}
/** @end */

/**
 * @begin component-begin-overlap-add-u-function
 * @summary AddUFunction binds a component begin-overlap handler. After BeginPlay and a broadcast, BeginOverlapCount is 1 and LastOtherActor is the other actor. Defaults are count 0 / LastOtherActor null, and a direct handler with a.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UTestComponentBeginOverlapReceiver : USphereComponent
{
	UPROPERTY()
	int BeginOverlapCount = 0;

	UPROPERTY()
	AActor LastOtherActor = nullptr;

	// Bind HandleComponentBeginOverlap onto OnComponentBeginOverlap.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		OnComponentBeginOverlap.AddUFunction(this, n"HandleComponentBeginOverlap");
	}

	// Record the other actor and increment BeginOverlapCount.
	UFUNCTION()
	void HandleComponentBeginOverlap(
		UPrimitiveComponent OverlappedComponent,
		AActor OtherActor,
		UPrimitiveComponent OtherComponent,
		int OtherBodyIndex,
		bool bFromSweep,
		const FHitResult&in Hit)
	{
		LastOtherActor = OtherActor;
		BeginOverlapCount += 1;
	}

	// Observe the default BeginOverlapCount of 0.
	UFUNCTION()
	int DefaultBeginOverlapCount()
	{
		return BeginOverlapCount;
	}

	// Observe the default LastOtherActor of null.
	UFUNCTION()
	bool DefaultLastOtherActorIsNull()
	{
		return LastOtherActor == nullptr;
	}

	// Observe a direct HandleComponentBeginOverlap with a live other actor.
	UFUNCTION()
	bool DirectHandleRecordsOther(AActor OtherActor)
	{
		FHitResult Hit;
		HandleComponentBeginOverlap(nullptr, OtherActor, nullptr, 0, false, Hit);
		if (BeginOverlapCount != 1)
		{
			return false;
		}
		return LastOtherActor is OtherActor;
	}

	// Observe a direct handler with a null other actor.
	UFUNCTION()
	bool DirectHandleNullOtherBoundary()
	{
		FHitResult Hit;
		HandleComponentBeginOverlap(nullptr, nullptr, nullptr, 0, false, Hit);
		if (BeginOverlapCount != 1)
		{
			return false;
		}
		return LastOtherActor == nullptr;
	}
}

UCLASS()
class ATestComponentBeginOverlapOwner : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestComponentBeginOverlapReceiver Trigger;
}

UCLASS()
class ATestComponentBeginOverlapOther : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USphereComponent Trigger;
}
/** @end */

/**
 * @begin const-override-boundary
 * @summary A non-const AngelScript BlueprintOverride of a const BlueprintEvent is accepted as a fork boundary. The child keeps FUNC_Const. Base ReadConstEvent(5) is 5; child (5) is 6. ReadConstEvent(0) is 0 on the base and 1 on the.
 */
UCLASS()
class ACoverageUFunctionConstBoundaryBaseActor : AActor
{
	// Const BlueprintPure event that returns Value unchanged.
	UFUNCTION(BlueprintPure, BlueprintEvent)
	int ReadConstEvent(int Value) const
	{
		return Value;
	}

	// Observe the base event with Value 5.
	UFUNCTION()
	int BaseFive()
	{
		return ReadConstEvent(5);
	}

	// Observe the base event at the zero boundary.
	UFUNCTION()
	int BaseZero()
	{
		return ReadConstEvent(0);
	}
}

UCLASS()
class ACoverageUFunctionConstBoundaryChildActor : ACoverageUFunctionConstBoundaryBaseActor
{
	// Non-const BlueprintOverride that returns Value + 1.
	UFUNCTION(BlueprintOverride)
	int ReadConstEvent(int Value)
	{
		return Value + 1;
	}

	// Observe the child override with Value 5.
	UFUNCTION()
	int ChildFive()
	{
		return ReadConstEvent(5);
	}

	// Observe the child override at the zero boundary.
	UFUNCTION()
	int ChildZero()
	{
		return ReadConstEvent(0);
	}
}
/** @end */

/**
 * @begin const-u-function-and-property-reflection
 * @summary A const UFUNCTION plus a const &in parameter. After BeginPlay, Observed is 21 + (21+8) == 50 and Value stays 21. AddConstParam(0) is the empty addend, a nullptr actor is the empty handle, and mutating Observed does not.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageConstActor : AActor
{
	UPROPERTY()
	int Value = 21;

	UPROPERTY()
	int Observed = 0;

	// Const getter for Value.
	UFUNCTION()
	int GetValue() const
	{
		return Value;
	}

	// Add a const &in Amount to Value without writing members.
	UFUNCTION()
	int AddConstParam(const int&in Amount) const
	{
		return Value + Amount;
	}

	// Record GetValue plus AddConstParam(8) into Observed at play time.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		const int Bonus = 8;
		Observed = GetValue() + AddConstParam(Bonus);
	}

	// Observe the BeginPlay oracle: Observed 50 and Value 21.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (Observed != 50)
		{
			return false;
		}
		return Value == 21;
	}

	// Observe AddConstParam(0) as the empty addend.
	UFUNCTION()
	bool AddZeroEmptyAddend()
	{
		if (AddConstParam(0) != 21)
		{
			return false;
		}
		return GetValue() == 21;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageConstActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that clearing this instance leaves another at Value 21.
	UFUNCTION()
	bool ConstStateIsIndependentAcrossInstances(ACoverageConstActor Other)
	{
		Observed = 0;
		Value = 0;
		if (Other.Value != 21)
		{
			return false;
		}
		return Other.GetValue() == 21;
	}
}
/** @end */

/**
 * @begin container-parameter-and-return-reflection-matrix
 * @summary TArray/TMap/TSet in, out, inout, and return. CountArray({10,15,17}) is 42 and LastArrayCount 3. FillArray writes 7,11,13. ScoreMap Alpha20+Beta20 is 42 and LastMapScore 40. FillMap writes Gamma17 Delta19. MutateSet({5}).
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionContainerActor : AActor
{
	UPROPERTY()
	int LastArrayCount = 0;

	UPROPERTY()
	int LastMapScore = 0;

	UPROPERTY()
	bool bSetInoutSawOriginal = false;

	// Sum Values and store LastArrayCount.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	int CountArray(const TArray<int>&in Values)
	{
		LastArrayCount = Values.Num();
		int Total = 0;
		for (int Index = 0; Index < Values.Num(); ++Index)
		{
			Total += Values[Index];
		}
		return Total;
	}

	// Fill an out array with 7, 11, and 13.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	void FillArray(TArray<int>&out Values)
	{
		Values.Add(7);
		Values.Add(11);
		Values.Add(13);
	}

	// Score Alpha plus Beta and return that plus Num.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	int ScoreMap(TMap<FName, int> Scores)
	{
		int Alpha = 0;
		int Beta = 0;
		Scores.Find(n"Alpha", Alpha);
		Scores.Find(n"Beta", Beta);
		LastMapScore = Alpha + Beta;
		return LastMapScore + Scores.Num();
	}

	// Fill an out map with Gamma 17 and Delta 19.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	void FillMap(TMap<FName, int>&out Scores)
	{
		Scores.Add(n"Gamma", 17);
		Scores.Add(n"Delta", 19);
	}

	// Add 42 into Values and report whether 5 was already present.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	int MutateSet(TSet<int>&inout Values)
	{
		bSetInoutSawOriginal = Values.Contains(5);
		Values.Add(42);
		return Values.Num();
	}

	// Return {3, 4, 5}.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	TArray<int> ReturnArray()
	{
		TArray<int> Values;
		Values.Add(3);
		Values.Add(4);
		Values.Add(5);
		return Values;
	}

	// Return ReturnA 23 and ReturnB 29.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	TMap<FName, int> ReturnMap()
	{
		TMap<FName, int> Scores;
		Scores.Add(n"ReturnA", 23);
		Scores.Add(n"ReturnB", 29);
		return Scores;
	}

	// Return {31, 37}.
	UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
	TSet<int> ReturnSet()
	{
		TSet<int> Values;
		Values.Add(31);
		Values.Add(37);
		return Values;
	}

	// Observe CountArray({10, 15, 17}).
	UFUNCTION()
	int ContainerCountArrayLive()
	{
		TArray<int> Values;
		Values.Add(10);
		Values.Add(15);
		Values.Add(17);
		return CountArray(Values);
	}

	// Observe CountArray of an empty array.
	UFUNCTION()
	int ContainerCountArrayEmpty()
	{
		TArray<int> Values;
		return CountArray(Values);
	}

	// Observe FillArray writing 7, 11, and 13.
	UFUNCTION()
	bool ContainerFillArray()
	{
		TArray<int> Values;
		FillArray(Values);
		if (Values.Num() != 3)
		{
			return false;
		}
		if (Values[0] != 7)
		{
			return false;
		}
		if (Values[1] != 11)
		{
			return false;
		}
		return Values[2] == 13;
	}

	// Observe ScoreMap Alpha 20 and Beta 20.
	UFUNCTION()
	int ContainerScoreMapLive()
	{
		TMap<FName, int> Scores;
		Scores.Add(n"Alpha", 20);
		Scores.Add(n"Beta", 20);
		return ScoreMap(Scores);
	}

	// Observe FillMap writing Gamma 17 and Delta 19.
	UFUNCTION()
	bool ContainerFillMap()
	{
		TMap<FName, int> Scores;
		FillMap(Scores);
		int Gamma = 0;
		int Delta = 0;
		Scores.Find(n"Gamma", Gamma);
		Scores.Find(n"Delta", Delta);
		if (Scores.Num() != 2)
		{
			return false;
		}
		if (Gamma != 17)
		{
			return false;
		}
		return Delta == 19;
	}

	// Observe MutateSet starting with {5}.
	UFUNCTION()
	int ContainerMutateSetLive()
	{
		TSet<int> Values;
		Values.Add(5);
		int Num = MutateSet(Values);
		if (!bSetInoutSawOriginal)
		{
			return -1;
		}
		if (!Values.Contains(42))
		{
			return -1;
		}
		return Num;
	}

	// Observe MutateSet starting empty.
	UFUNCTION()
	int ContainerMutateSetEmptyBoundary()
	{
		TSet<int> Values;
		int Num = MutateSet(Values);
		if (bSetInoutSawOriginal)
		{
			return -1;
		}
		return Num;
	}

	// Observe ReturnArray, ReturnMap, and ReturnSet together.
	UFUNCTION()
	bool ContainerReturnContainers()
	{
		TArray<int> Values = ReturnArray();
		TMap<FName, int> Scores = ReturnMap();
		TSet<int> Unique = ReturnSet();
		int ReturnA = 0;
		int ReturnB = 0;
		Scores.Find(n"ReturnA", ReturnA);
		Scores.Find(n"ReturnB", ReturnB);
		if (Values.Num() != 3)
		{
			return false;
		}
		if (Values[0] != 3)
		{
			return false;
		}
		if (Values[1] != 4)
		{
			return false;
		}
		if (Values[2] != 5)
		{
			return false;
		}
		if (ReturnA != 23)
		{
			return false;
		}
		if (ReturnB != 29)
		{
			return false;
		}
		if (!Unique.Contains(31))
		{
			return false;
		}
		return Unique.Contains(37);
	}

	// Observe the default LastArrayCount.
	UFUNCTION()
	int ContainerDefaultArrayCount()
	{
		return LastArrayCount;
	}
}
/** @end */

/**
 * @begin default-arguments-and-out-flag-layout
 * @summary Default arguments plus int &out writeback. AddDefaults(20,11,11) is 42 and LastInput 42. WriteOutput(37) writes LastOutput 42. Omitted defaults are 20+7+3==30. AddDefaults(0,0,0) is 0. Default LastInput is 0.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionDefaultOutActor : AActor
{
	UPROPERTY()
	int LastInput = 0;

	UPROPERTY()
	int LastOutput = 0;

	// Store Base + Delta + Extra as LastInput and return it.
	UFUNCTION(BlueprintCallable, Category="Coverage|Defaults")
	int AddDefaults(int Base, int Delta = 7, int Extra = 3)
	{
		LastInput = Base + Delta + Extra;
		return LastInput;
	}

	// Write Input + 5 into Output and LastOutput.
	UFUNCTION(BlueprintCallable, Category="Coverage|Out")
	void WriteOutput(int Input, int&out Output)
	{
		Output = Input + 5;
		LastOutput = Output;
	}

	// Observe AddDefaults(20, 11, 11).
	UFUNCTION()
	int DefaultOutExplicit42()
	{
		return AddDefaults(20, 11, 11);
	}

	// Observe AddDefaults(20) with omitted optional arguments.
	UFUNCTION()
	int DefaultOutOmittedDefaults()
	{
		return AddDefaults(20);
	}

	// Observe WriteOutput(37) and LastOutput.
	UFUNCTION()
	int DefaultOutWrite37()
	{
		int Output = 0;
		WriteOutput(37, Output);
		if (Output != 42)
		{
			return -1;
		}
		return LastOutput;
	}

	// Observe AddDefaults(0, 0, 0).
	UFUNCTION()
	int DefaultOutZeroBoundary()
	{
		return AddDefaults(0, 0, 0);
	}

	// Observe the default LastInput.
	UFUNCTION()
	int DefaultOutDefaultLastInput()
	{
		return LastInput;
	}
}
/** @end */

/**
 * @begin default-argument-type-conversion-matrix
 * @summary Default conversion for bool, name, string, enum, object, and struct. ApplyDefaultTypeMatrix(false, RuntimeName, RuntimeLabel, Third, this, class) is 56 and LastSummary RuntimeName:RuntimeLabel.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum EUFunctionDefaultChoice
{
	First = 1,
	Second = 2,
	Third = 3,
}

UCLASS()
class ACoverageUFunctionDefaultTypeActor : AActor
{
	UPROPERTY()
	FString LastSummary;

	UPROPERTY()
	int LastScore = 0;

	// Score default-converted bool, name, string, enum, object, and subclass arguments.
	UFUNCTION(BlueprintCallable, Category="Coverage|Defaults")
	int ApplyDefaultTypeMatrix(bool bEnabled = true, FName NameValue = n"DefaultName", FString Label = "DefaultLabel", EUFunctionDefaultChoice Choice = EUFunctionDefaultChoice::Second, UObject ObjectValue = nullptr, TSubclassOf<AActor> ActorClass = nullptr)
	{
		LastScore = (bEnabled ? 1 : 0)
			+ NameValue.ToString().Len()
			+ Label.Len()
			+ int(Choice)
			+ (ObjectValue != nullptr ? 10 : 0)
			+ (ActorClass != nullptr ? 20 : 0);
		LastSummary = NameValue.ToString() + ":" + Label;
		return LastScore;
	}

	// Score default-converted FVector and FLinearColor arguments.
	UFUNCTION(BlueprintCallable, Category="Coverage|Defaults")
	int ApplyStructDefaultMatrix(FVector Location = FVector(1.0, 2.0, 3.0), FLinearColor Color = FLinearColor::Red)
	{
		LastScore = int(Location.X + Location.Y + Location.Z + Color.R + Color.G + Color.B + Color.A);
		return LastScore;
	}

	// Observe ApplyDefaultTypeMatrix of runtime values scoring 56.
	UFUNCTION()
	int RuntimeFiftySix()
	{
		return ApplyDefaultTypeMatrix(
			false,
			n"RuntimeName",
			"RuntimeLabel",
			EUFunctionDefaultChoice::Third,
			this,
			ACoverageUFunctionDefaultTypeActor::StaticClass());
	}

	// Observe LastSummary after the runtime ApplyDefaultTypeMatrix.
	UFUNCTION()
	FString RuntimeSummary()
	{
		ApplyDefaultTypeMatrix(
			false,
			n"RuntimeName",
			"RuntimeLabel",
			EUFunctionDefaultChoice::Third,
			this,
			ACoverageUFunctionDefaultTypeActor::StaticClass());
		return LastSummary;
	}

	// Observe ApplyDefaultTypeMatrix with omitted defaults.
	UFUNCTION()
	int OmittedDefaults()
	{
		return ApplyDefaultTypeMatrix();
	}

	// Observe ApplyStructDefaultMatrix of (10,20,5) and (1,2,3,1).
	UFUNCTION()
	int StructExplicitFortyTwo()
	{
		return ApplyStructDefaultMatrix(FVector(10.0, 20.0, 5.0), FLinearColor(1.0f, 2.0f, 3.0f, 1.0f));
	}

	// Observe ApplyStructDefaultMatrix with omitted defaults.
	UFUNCTION()
	int StructOmittedDefaults()
	{
		return ApplyStructDefaultMatrix();
	}

	// Observe the default empty LastSummary.
	UFUNCTION()
	FString EmptySummary()
	{
		return LastSummary;
	}
}
/** @end */

/**
 * @begin enum-parameter-return-and-container-matrix
 * @summary UENUM parameter, return, and container matrix. EvaluateEnumMatrix(Ready=4, {Armed=10, Fired=28}) is 42 and LastScore 42. ReturnState(true) is Fired. ReturnStateArray is Ready+Fired. ReturnStateMap is Armed 14 Fired 28.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum ECoverageUFunctionState
{
	UFunctionStateIdle = 0,
	UFunctionStateReady = 4,
	UFunctionStateArmed = 10,
	UFunctionStateFired = 28
}

UCLASS()
class ACoverageUFunctionEnumActor : AActor
{
	UPROPERTY()
	ECoverageUFunctionState LastState = ECoverageUFunctionState::UFunctionStateIdle;

	UPROPERTY()
	int LastScore = 0;

	// Score State plus each States value and store LastState/LastScore.
	UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
	int EvaluateEnumMatrix(ECoverageUFunctionState State, const TArray<ECoverageUFunctionState>&in States)
	{
		LastState = State;

		int Score = int(State);
		for (int Index = 0; Index < States.Num(); ++Index)
		{
			Score += int(States[Index]);
		}

		LastScore = Score;
		return Score;
	}

	// Return Fired when bUseFired is true, otherwise Ready.
	UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
	ECoverageUFunctionState ReturnState(bool bUseFired)
	{
		return bUseFired ? ECoverageUFunctionState::UFunctionStateFired : ECoverageUFunctionState::UFunctionStateReady;
	}

	// Return Ready then Fired.
	UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
	TArray<ECoverageUFunctionState> ReturnStateArray()
	{
		TArray<ECoverageUFunctionState> States;
		States.Add(ECoverageUFunctionState::UFunctionStateReady);
		States.Add(ECoverageUFunctionState::UFunctionStateFired);
		return States;
	}

	// Return Armed 14 and Fired 28.
	UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
	TMap<ECoverageUFunctionState, int> ReturnStateMap()
	{
		TMap<ECoverageUFunctionState, int> Scores;
		Scores.Add(ECoverageUFunctionState::UFunctionStateArmed, 14);
		Scores.Add(ECoverageUFunctionState::UFunctionStateFired, 28);
		return Scores;
	}

	// Return Ready and Fired.
	UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
	TSet<ECoverageUFunctionState> ReturnStateSet()
	{
		TSet<ECoverageUFunctionState> States;
		States.Add(ECoverageUFunctionState::UFunctionStateReady);
		States.Add(ECoverageUFunctionState::UFunctionStateFired);
		return States;
	}

	// Observe EvaluateEnumMatrix(Ready, {Armed, Fired}).
	UFUNCTION()
	int EnumMatrixReadyArmedFired()
	{
		TArray<ECoverageUFunctionState> States;
		States.Add(ECoverageUFunctionState::UFunctionStateArmed);
		States.Add(ECoverageUFunctionState::UFunctionStateFired);
		return EvaluateEnumMatrix(ECoverageUFunctionState::UFunctionStateReady, States);
	}

	// Observe EvaluateEnumMatrix(Idle, empty).
	UFUNCTION()
	int EnumMatrixIdleEmptyArray()
	{
		TArray<ECoverageUFunctionState> States;
		return EvaluateEnumMatrix(ECoverageUFunctionState::UFunctionStateIdle, States);
	}

	// Observe ReturnState(true) and ReturnState(false).
	UFUNCTION()
	bool EnumMatrixReturnStateTrueFalse()
	{
		if (ReturnState(true) != ECoverageUFunctionState::UFunctionStateFired)
		{
			return false;
		}
		return ReturnState(false) == ECoverageUFunctionState::UFunctionStateReady;
	}

	// Observe ReturnStateArray, ReturnStateMap, and ReturnStateSet.
	UFUNCTION()
	bool EnumMatrixReturnContainers()
	{
		TArray<ECoverageUFunctionState> States = ReturnStateArray();
		TMap<ECoverageUFunctionState, int> Scores = ReturnStateMap();
		TSet<ECoverageUFunctionState> Unique = ReturnStateSet();
		int Armed = 0;
		int Fired = 0;
		Scores.Find(ECoverageUFunctionState::UFunctionStateArmed, Armed);
		Scores.Find(ECoverageUFunctionState::UFunctionStateFired, Fired);
		if (States.Num() != 2)
		{
			return false;
		}
		if (States[0] != ECoverageUFunctionState::UFunctionStateReady)
		{
			return false;
		}
		if (States[1] != ECoverageUFunctionState::UFunctionStateFired)
		{
			return false;
		}
		if (Armed != 14)
		{
			return false;
		}
		if (Fired != 28)
		{
			return false;
		}
		if (!Unique.Contains(ECoverageUFunctionState::UFunctionStateReady))
		{
			return false;
		}
		return Unique.Contains(ECoverageUFunctionState::UFunctionStateFired);
	}

	// Observe the default LastScore.
	UFUNCTION()
	int EnumMatrixDefaultScore()
	{
		return LastScore;
	}
}
/** @end */

/**
 * @begin exec-specifier-sets-flag
 * @summary Exec compiles and is callable. ConsoleCommand exists so C++ can check FUNC_Exec. A nullptr handle is the empty vector, and a second call remains a no-op.
 */
UCLASS()
class UExecTestObj : UObject
{
	// Exec UFUNCTION used to prove the specifier compiles.
	UFUNCTION(Exec)
	void ConsoleCommand()
	{
	}

	// Observe that ConsoleCommand can be invoked once.
	UFUNCTION()
	int ConsoleCommandEmptyCall()
	{
		ConsoleCommand();
		return 1;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		UExecTestObj Object = nullptr;
		return Object == nullptr;
	}

	// Observe that a second ConsoleCommand call remains a no-op.
	UFUNCTION()
	int ConsoleCommandRepeatCall()
	{
		ConsoleCommand();
		ConsoleCommand();
		return 1;
	}
}
/** @end */

/**
 * @begin function-dispatch-subclass-shape-matrix
 * @summary Dispatch subclass shapes by return and argument type. ReturnVoid writes StoredValue 1. ReturnBool is true. ReturnByte/Int are 42. ReturnFloat/Double are 42. ReturnString is "shape". AcceptInt 39, AcceptDouble 40.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionDispatchShapeActor : AActor
{
	UPROPERTY()
	int StoredValue = 0;

	// Void return that writes StoredValue 1.
	UFUNCTION()
	void ReturnVoid()
	{
		StoredValue = 1;
	}

	// Bool return of true.
	UFUNCTION()
	bool ReturnBool()
	{
		return true;
	}

	// Byte return of 42.
	UFUNCTION()
	uint8 ReturnByte()
	{
		return 42;
	}

	// Int return of 42.
	UFUNCTION()
	int ReturnInt()
	{
		return 42;
	}

	// Float return of 42.
	UFUNCTION()
	float ReturnFloat()
	{
		return 42.0f;
	}

	// Double return of 42.
	UFUNCTION()
	double ReturnDouble()
	{
		return 42.0;
	}

	// Object return of this.
	UFUNCTION()
	AActor ReturnObject()
	{
		return this;
	}

	// String return of "shape".
	UFUNCTION()
	FString ReturnString()
	{
		return "shape";
	}

	// Accept an int into StoredValue.
	UFUNCTION()
	void AcceptInt(int Value)
	{
		StoredValue = Value;
	}

	// Accept a double truncated into StoredValue.
	UFUNCTION()
	void AcceptDouble(double Value)
	{
		StoredValue = int(Value);
	}

	// Accept a byte into StoredValue.
	UFUNCTION()
	void AcceptByte(uint8 Value)
	{
		StoredValue = int(Value);
	}

	// Write 42 to an out integer and StoredValue.
	UFUNCTION()
	void AcceptRef(int&out Value)
	{
		Value = 42;
		StoredValue = Value;
	}

	// Observe ReturnVoid writing StoredValue 1.
	UFUNCTION()
	int ReturnVoidStoredValue()
	{
		ReturnVoid();
		return StoredValue;
	}

	// Observe typed returns plus AcceptRef writing 42.
	UFUNCTION()
	bool TypedReturns()
	{
		int OutValue = 0;
		AcceptRef(OutValue);
		if (!ReturnBool())
		{
			return false;
		}
		if (ReturnByte() != 42)
		{
			return false;
		}
		if (ReturnInt() != 42)
		{
			return false;
		}
		if (ReturnFloat() != 42.0f)
		{
			return false;
		}
		if (ReturnDouble() != 42.0)
		{
			return false;
		}
		if (ReturnString() != "shape")
		{
			return false;
		}
		if (OutValue != 42)
		{
			return false;
		}
		return StoredValue == 42;
	}

	// Observe AcceptInt(39).
	UFUNCTION()
	int AcceptIntThirtyNine()
	{
		AcceptInt(39);
		return StoredValue;
	}

	// Observe AcceptDouble(40.0).
	UFUNCTION()
	int AcceptDoubleForty()
	{
		AcceptDouble(40.0);
		return StoredValue;
	}

	// Observe AcceptByte(41).
	UFUNCTION()
	int AcceptByteFortyOne()
	{
		AcceptByte(41);
		return StoredValue;
	}

	// Observe the default StoredValue of 0.
	UFUNCTION()
	int DefaultZero()
	{
		return StoredValue;
	}

	// Observe AcceptInt(0).
	UFUNCTION()
	int AcceptIntZeroBoundary()
	{
		AcceptInt(0);
		return StoredValue;
	}

	// Observe that ReturnObject aliases this.
	UFUNCTION()
	bool ReturnObjectAlias()
	{
		return ReturnObject() == this;
	}
}
/** @end */

/**
 * @begin f-vector-u-function-property-round-trip
 * @summary FVector stored-property UFUNCTION round trip. StoreAndReturn((-1,1000,-3000)) yields (9,1020,-2970). CallDefaultParameter yields (1,0,1) from Up+Forward. StoreAndReturn of ZeroVector writes (10,20,30), and a nullptr.
 */
UCLASS()
class ACoverageFVectorUFunctionPropertyActor : AActor
{
	UPROPERTY()
	FVector StoredVector = FVector(1, 2, 3);

	// Store Input plus (10,20,30) and return the stored vector.
	UFUNCTION()
	FVector StoreAndReturn(FVector Input)
	{
		StoredVector = Input + FVector(10, 20, 30);
		return StoredVector;
	}

	// Store Input, defaulting to UpVector, and return it plus ForwardVector.
	UFUNCTION()
	FVector UseDefaultParameter(FVector Input = FVector::UpVector)
	{
		StoredVector = Input;
		return StoredVector + FVector::ForwardVector;
	}

	// Call UseDefaultParameter with no arguments.
	UFUNCTION()
	FVector CallDefaultParameter()
	{
		return UseDefaultParameter();
	}

	// Observe StoreAndReturn of (-1,1000,-3000).
	UFUNCTION()
	bool StoreAndReturnNominal()
	{
		FVector Stored = StoreAndReturn(FVector(-1, 1000, -3000));
		if (!Stored.Equals(FVector(9, 1020, -2970), 0.01))
		{
			return false;
		}
		return StoredVector.Equals(FVector(9, 1020, -2970), 0.01);
	}

	// Observe StoreAndReturn of ZeroVector.
	UFUNCTION()
	bool StoreAndReturnZeroVector()
	{
		FVector Stored = StoreAndReturn(FVector::ZeroVector);
		if (!Stored.Equals(FVector(10, 20, 30), 0.01))
		{
			return false;
		}
		return StoredVector.Equals(FVector(10, 20, 30), 0.01);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFVectorUFunctionPropertyActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe CallDefaultParameter yielding Up plus Forward.
	UFUNCTION()
	bool DefaultParameterBoundary()
	{
		FVector Defaulted = CallDefaultParameter();
		if (!Defaulted.Equals(FVector(1, 0, 1), 0.01))
		{
			return false;
		}
		return StoredVector.Equals(FVector::UpVector, 0.01);
	}
}
/** @end */

/**
 * @begin handle-parameter-and-return-reflection-matrix
 * @summary TSoftObjectPtr / TSoftClassPtr / TWeakObjectPtr matrix. AcceptHandleMatrix (DefaultTexture, Engine.Actor, this) is 7 and bWeakWasValid true. Empty handles score 0 and leave bWeakWasValid false. ReturnWeakSelf aliases.
 */
UCLASS()
class ACoverageUFunctionHandleActor : AActor
{
	UPROPERTY()
	TSoftObjectPtr<UObject> LastSoftObject;

	UPROPERTY()
	TSoftClassPtr<AActor> LastSoftClass;

	UPROPERTY()
	TWeakObjectPtr<AActor> LastWeakActor;

	UPROPERTY()
	bool bWeakWasValid = false;

	// Score DefaultTexture, Actor class, and a weak this, storing the handles.
	UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
	int AcceptHandleMatrix(TSoftObjectPtr<UObject> SoftObject, TSoftClassPtr<AActor> SoftClass, TWeakObjectPtr<AActor> WeakActor)
	{
		LastSoftObject = SoftObject;
		LastSoftClass = SoftClass;
		LastWeakActor = WeakActor;
		bWeakWasValid = WeakActor.IsValid() && WeakActor.Get() == this;

		int Score = 0;
		if (SoftObject.ToString().Contains("DefaultTexture"))
		{
			Score += 1;
		}
		if (SoftClass.ToString().Contains("Actor"))
		{
			Score += 2;
		}
		if (bWeakWasValid)
		{
			Score += 4;
		}
		return Score;
	}

	// Return the DefaultTexture soft object.
	UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
	TSoftObjectPtr<UObject> ReturnSoftObject()
	{
		return TSoftObjectPtr<UObject>(FSoftObjectPath("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
	}

	// Return the Engine.Actor soft class.
	UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
	TSoftClassPtr<AActor> ReturnSoftClass()
	{
		return TSoftClassPtr<AActor>(FSoftObjectPath("/Script/Engine.Actor"));
	}

	// Return a weak pointer to this actor.
	UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
	TWeakObjectPtr<AActor> ReturnWeakSelf()
	{
		return this;
	}

	// Observe AcceptHandleMatrix with the returned live handles.
	UFUNCTION()
	int HandleMatrixNominalSelf()
	{
		return AcceptHandleMatrix(ReturnSoftObject(), ReturnSoftClass(), ReturnWeakSelf());
	}

	// Observe AcceptHandleMatrix with empty handles.
	UFUNCTION()
	int HandleMatrixEmptyHandles()
	{
		TSoftObjectPtr<UObject> SoftObject;
		TSoftClassPtr<AActor> SoftClass;
		TWeakObjectPtr<AActor> WeakActor;
		return AcceptHandleMatrix(SoftObject, SoftClass, WeakActor);
	}

	// Observe the default bWeakWasValid.
	UFUNCTION()
	bool HandleMatrixDefaultWeakFalse()
	{
		return !bWeakWasValid;
	}

	// Observe that ReturnWeakSelf aliases this actor.
	UFUNCTION()
	bool HandleMatrixReturnWeakSelf()
	{
		TWeakObjectPtr<AActor> WeakSelf = ReturnWeakSelf();
		if (!WeakSelf.IsValid())
		{
			return false;
		}
		return WeakSelf.Get() == this;
	}
}
/** @end */

/**
 * @begin mixed-parameter-reflection-and-runtime-call
 * @summary Mixed UObject/FName/FText/FVector/USTRUCT/default int parameters. AcceptMixedParameters(this, InputName, InputText, (3,4,5), Count 11 Label PayloadLabel, 7) returns 21 LastScore 21 LastLabel PayloadLabel:InputText.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FUFunctionPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageUFunctionMixedParameterActor : AActor
{
	UPROPERTY()
	int LastScore = 0;

	UPROPERTY()
	FString LastLabel;

	UPROPERTY()
	FName LastName = NAME_None;

	UPROPERTY()
	FText LastText;

	UPROPERTY()
	FVector LastVector = FVector::ZeroVector;

	UPROPERTY()
	UObject LastObject;

	UPROPERTY()
	FUFunctionPayload LastPayload;

	// Accept mixed object, name, text, vector, payload, and defaulted score.
	UFUNCTION(BlueprintCallable, Category="Coverage|MixedParameters")
	int AcceptMixedParameters(UObject ObjectValue, FName NameValue, const FText&in TextValue, FVector VectorValue, const FUFunctionPayload&in Payload, int Score = 5)
	{
		LastObject = ObjectValue;
		LastName = NameValue;
		LastText = TextValue;
		LastVector = VectorValue;
		LastPayload = Payload;
		LastScore = Score + Payload.Count + int(VectorValue.X);
		LastLabel = Payload.Label + ":" + TextValue.ToString();
		return LastScore;
	}

	// Fill mixed out name, text, vector, and payload.
	UFUNCTION(BlueprintCallable, Category="Coverage|MixedParameters")
	void FillMixedOut(FName&out OutName, FText&out OutText, FVector&out OutVector, FUFunctionPayload&out OutPayload)
	{
		OutName = n"GeneratedName";
		OutText = FText::FromString("GeneratedText");
		OutVector = FVector(9.0, 8.0, 7.0);
		OutPayload.Count = 44;
		OutPayload.Label = "GeneratedPayload";
	}

	// Observe AcceptMixedParameters of the nominal mixed payload scoring 21.
	UFUNCTION()
	int AcceptNominalTwentyOne()
	{
		FUFunctionPayload Payload;
		Payload.Count = 11;
		Payload.Label = "PayloadLabel";
		return AcceptMixedParameters(
			this,
			n"InputName",
			FText::FromString("InputText"),
			FVector(3.0, 4.0, 5.0),
			Payload,
			7);
	}

	// Observe Last* members after the nominal AcceptMixedParameters.
	UFUNCTION()
	bool AcceptState()
	{
		FUFunctionPayload Payload;
		Payload.Count = 11;
		Payload.Label = "PayloadLabel";
		AcceptMixedParameters(
			this,
			n"InputName",
			FText::FromString("InputText"),
			FVector(3.0, 4.0, 5.0),
			Payload,
			7);
		if (LastScore != 21)
		{
			return false;
		}
		if (LastLabel != "PayloadLabel:InputText")
		{
			return false;
		}
		if (LastName != n"InputName")
		{
			return false;
		}
		if (LastVector.X != 3.0)
		{
			return false;
		}
		if (LastVector.Y != 4.0)
		{
			return false;
		}
		if (LastVector.Z != 5.0)
		{
			return false;
		}
		if (LastObject != this)
		{
			return false;
		}
		return LastPayload.Count == 11;
	}

	// Observe FillMixedOut destinations.
	UFUNCTION()
	bool FillOutState()
	{
		FName OutName = NAME_None;
		FText OutText;
		FVector OutVector = FVector::ZeroVector;
		FUFunctionPayload OutPayload;
		FillMixedOut(OutName, OutText, OutVector, OutPayload);
		if (OutName != n"GeneratedName")
		{
			return false;
		}
		if (OutText.ToString() != "GeneratedText")
		{
			return false;
		}
		if (OutVector.X != 9.0)
		{
			return false;
		}
		if (OutVector.Y != 8.0)
		{
			return false;
		}
		if (OutVector.Z != 7.0)
		{
			return false;
		}
		if (OutPayload.Count != 44)
		{
			return false;
		}
		return OutPayload.Label == "GeneratedPayload";
	}

	// Observe AcceptMixedParameters with omitted Score and empty payload.
	UFUNCTION()
	int DefaultScoreOmitted()
	{
		FUFunctionPayload Payload;
		return AcceptMixedParameters(nullptr, NAME_None, FText::FromString(""), FVector::ZeroVector, Payload);
	}

	// Observe the default LastScore.
	UFUNCTION()
	int DefaultLastScore()
	{
		return LastScore;
	}

	// Observe the default LastName and LastObject.
	UFUNCTION()
	bool DefaultLastNameNone()
	{
		if (LastName != NAME_None)
		{
			return false;
		}
		return LastObject == nullptr;
	}
}
/** @end */

/**
 * @begin network-specifier-callable-authority-and-metadata-matrix
 * @summary Network specifiers plus callable/authority metadata. Runtime oracle is ClientValidatedNotify_Validate. Empty Label is false. Value 0 with a non-empty Label is true. Negative Value is false.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionNetworkMetaActor : AActor
{
	default SetReplicates(true);

	// Empty authority-only Server action used to prove the specifier compiles.
	UFUNCTION(Server, BlueprintAuthorityOnly, Category="Coverage|NetworkMeta", meta=(DisplayName="Authority Server Action", AdvancedDisplay="Reason"))
	void ServerAuthorityAction(int Value, FString Reason)
	{
	}

	// Empty hidden Client+CallInEditor notify used to prove the specifier compiles.
	UFUNCTION(Client, NotBlueprintCallable, CallInEditor, Category="Coverage|NetworkMeta")
	void ClientHiddenEditorNotify(int Value)
	{
	}

	// Empty unreliable multicast used to prove the specifier compiles.
	UFUNCTION(NetMulticast, BlueprintCallable, Unreliable, Category="Coverage|NetworkMeta", meta=(Keywords="multicast unreliable"))
	void MulticastCallableUnreliable(int Value)
	{
	}

	// Empty Client WithValidation notify whose companion is ClientValidatedNotify_Validate.
	UFUNCTION(Client, BlueprintCallable, WithValidation, Category="Coverage|NetworkMeta")
	void ClientValidatedNotify(int Value, FString Label)
	{
	}

	// Validate Value >= 0 and a non-empty Label.
	UFUNCTION()
	bool ClientValidatedNotify_Validate(int Value, FString Label)
	{
		if (Value < 0)
		{
			return false;
		}
		return !Label.IsEmpty();
	}

	// Observe ClientValidatedNotify_Validate(0, "ok").
	UFUNCTION()
	bool NetworkMetaValidateNominal()
	{
		return ClientValidatedNotify_Validate(0, "ok");
	}

	// Observe ClientValidatedNotify_Validate(0, "").
	UFUNCTION()
	bool NetworkMetaValidateEmptyLabel()
	{
		return !ClientValidatedNotify_Validate(0, "");
	}

	// Observe ClientValidatedNotify_Validate(-1, "ok").
	UFUNCTION()
	bool NetworkMetaValidateNegativeValue()
	{
		return !ClientValidatedNotify_Validate(-1, "ok");
	}
}
/** @end */

/**
 * @begin network-specifier-flag-matrix
 * @summary Server/Client/NetMulticast reliability and WithValidation. Runtime oracle lives on ServerValidatedReliable_Validate. Validate(0) is true. Validate(-1) is false. RPC bodies are empty and leave no state.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionNetworkActor : AActor
{
	default SetReplicates(true);

	// Empty reliable Server RPC used to prove the specifier compiles.
	UFUNCTION(Server)
	void ServerReliableDefault()
	{
	}

	// Empty unreliable Server RPC used to prove the specifier compiles.
	UFUNCTION(Server, Unreliable)
	void ServerUnreliableExplicit()
	{
	}

	// Empty reliable Client RPC used to prove the specifier compiles.
	UFUNCTION(Client)
	void ClientReliableDefault()
	{
	}

	// Empty unreliable Client RPC used to prove the specifier compiles.
	UFUNCTION(Client, Unreliable)
	void ClientUnreliableExplicit()
	{
	}

	// Empty reliable NetMulticast RPC used to prove the specifier compiles.
	UFUNCTION(NetMulticast)
	void MulticastReliableExplicit()
	{
	}

	// Empty unreliable NetMulticast RPC used to prove the specifier compiles.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastUnreliableExplicit()
	{
	}

	// Empty Server WithValidation RPC whose companion is ServerValidatedReliable_Validate.
	UFUNCTION(Server, WithValidation)
	void ServerValidatedReliable(int Value)
	{
	}

	// Validate Value >= 0.
	UFUNCTION()
	bool ServerValidatedReliable_Validate(int Value)
	{
		return Value >= 0;
	}

	// Observe ServerValidatedReliable_Validate(0).
	UFUNCTION()
	bool NetworkFlagsValidateNonNegative()
	{
		return ServerValidatedReliable_Validate(0);
	}

	// Observe ServerValidatedReliable_Validate(-1).
	UFUNCTION()
	bool NetworkFlagsValidateNegativeBoundary()
	{
		return !ServerValidatedReliable_Validate(-1);
	}

	// Observe ServerValidatedReliable_Validate(7).
	UFUNCTION()
	bool NetworkFlagsValidatePositive()
	{
		return ServerValidatedReliable_Validate(7);
	}
}
/** @end */

/**
 * @begin object-and-class-parameter-reflection-matrix
 * @summary UObject/AActor/UClass/TSubclassOf parameter matrix. AcceptObjectClassMatrix(this, this, self class, self class) is 15. ReturnSelfAsObject aliases this. ReturnSelfClass and ReturnActorSubclass are the generated class.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionObjectBaseActor : AActor
{
}

UCLASS()
class ACoverageUFunctionObjectClassActor : ACoverageUFunctionObjectBaseActor
{
	UPROPERTY()
	UObject LastObject;

	UPROPERTY()
	AActor LastActor;

	UPROPERTY()
	UClass LastClass;

	UPROPERTY()
	TSubclassOf<AActor> LastActorClass;

	// Score object, actor, class, and subclass identity against this.
	UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
	int AcceptObjectClassMatrix(UObject ObjectValue, AActor ActorValue, UClass ClassValue, TSubclassOf<AActor> ActorClassValue)
	{
		LastObject = ObjectValue;
		LastActor = ActorValue;
		LastClass = ClassValue;
		LastActorClass = ActorClassValue;

		int Score = 0;
		if (LastObject == this)
		{
			Score += 1;
		}
		if (LastActor == this)
		{
			Score += 2;
		}
		if (LastClass == ACoverageUFunctionObjectClassActor::StaticClass())
		{
			Score += 4;
		}
		if (LastActorClass != nullptr && LastActorClass.IsChildOf(ACoverageUFunctionObjectBaseActor::StaticClass()))
		{
			Score += 8;
		}
		return Score;
	}

	// Return this as UObject.
	UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
	UObject ReturnSelfAsObject()
	{
		return this;
	}

	// Return the generated class.
	UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
	UClass ReturnSelfClass()
	{
		return ACoverageUFunctionObjectClassActor::StaticClass();
	}

	// Return the generated class as TSubclassOf<AActor>.
	UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
	TSubclassOf<AActor> ReturnActorSubclass()
	{
		return ACoverageUFunctionObjectClassActor::StaticClass();
	}

	// Observe AcceptObjectClassMatrix of this and the generated class.
	UFUNCTION()
	int AcceptSelf()
	{
		return AcceptObjectClassMatrix(
			this,
			this,
			ACoverageUFunctionObjectClassActor::StaticClass(),
			ACoverageUFunctionObjectClassActor::StaticClass());
	}

	// Observe AcceptObjectClassMatrix of all nulls.
	UFUNCTION()
	int AcceptNulls()
	{
		return AcceptObjectClassMatrix(nullptr, nullptr, nullptr, nullptr);
	}

	// Observe ReturnSelfAsObject, ReturnSelfClass, and ReturnActorSubclass.
	UFUNCTION()
	bool ReturnSelfAndClass()
	{
		if (ReturnSelfAsObject() != this)
		{
			return false;
		}
		if (ReturnSelfClass() != ACoverageUFunctionObjectClassActor::StaticClass())
		{
			return false;
		}
		return ReturnActorSubclass() == ACoverageUFunctionObjectClassActor::StaticClass();
	}

	// Observe default LastObject, LastActor, and LastClass.
	UFUNCTION()
	bool DefaultLastObjectNull()
	{
		if (LastObject != nullptr)
		{
			return false;
		}
		if (LastActor != nullptr)
		{
			return false;
		}
		return LastClass == nullptr;
	}
}
/** @end */

/**
 * @begin optional-return-reflection-matrix
 * @summary TOptional<int>/USTRUCT set versus empty returns. ReturnSetInt IsSet 42 and bSetIntObserved true. ReturnEmptyInt unset and bEmptyIntObserved true. ReturnSetPayload Count 42 Label OptionalPayload. ReturnEmptyPayload unset.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FUFunctionOptionalPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageUFunctionOptionalReturnActor : AActor
{
	UPROPERTY()
	bool bSetIntObserved = false;

	UPROPERTY()
	bool bEmptyIntObserved = false;

	UPROPERTY()
	bool bSetPayloadObserved = false;

	UPROPERTY()
	bool bEmptyPayloadObserved = false;

	// Return a set TOptional<int> of 42 and mark bSetIntObserved.
	UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
	TOptional<int> ReturnSetInt()
	{
		TOptional<int> Result;
		Result.Set(42);
		bSetIntObserved = Result.IsSet() && Result.GetValue() == 42;
		return Result;
	}

	// Return an empty TOptional<int> and mark bEmptyIntObserved.
	UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
	TOptional<int> ReturnEmptyInt()
	{
		TOptional<int> Result;
		bEmptyIntObserved = !Result.IsSet();
		return Result;
	}

	// Return a set TOptional payload of Count 42 Label OptionalPayload.
	UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
	TOptional<FUFunctionOptionalPayload> ReturnSetPayload()
	{
		FUFunctionOptionalPayload Payload;
		Payload.Count = 42;
		Payload.Label = "OptionalPayload";

		TOptional<FUFunctionOptionalPayload> Result;
		Result.Set(Payload);
		bSetPayloadObserved = Result.IsSet()
			&& Result.GetValue().Count == 42
			&& Result.GetValue().Label == "OptionalPayload";
		return Result;
	}

	// Return an empty TOptional payload and mark bEmptyPayloadObserved.
	UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
	TOptional<FUFunctionOptionalPayload> ReturnEmptyPayload()
	{
		TOptional<FUFunctionOptionalPayload> Result;
		bEmptyPayloadObserved = !Result.IsSet();
		return Result;
	}

	// Observe ReturnSetInt IsSet 42 and bSetIntObserved.
	UFUNCTION()
	bool SetInt()
	{
		TOptional<int> Result = ReturnSetInt();
		if (!bSetIntObserved)
		{
			return false;
		}
		if (!Result.IsSet())
		{
			return false;
		}
		return Result.GetValue() == 42;
	}

	// Observe ReturnEmptyInt unset and bEmptyIntObserved.
	UFUNCTION()
	bool EmptyInt()
	{
		TOptional<int> Result = ReturnEmptyInt();
		if (!bEmptyIntObserved)
		{
			return false;
		}
		return !Result.IsSet();
	}

	// Observe ReturnSetPayload Count 42 Label OptionalPayload.
	UFUNCTION()
	bool SetPayload()
	{
		TOptional<FUFunctionOptionalPayload> Result = ReturnSetPayload();
		if (!bSetPayloadObserved)
		{
			return false;
		}
		if (!Result.IsSet())
		{
			return false;
		}
		if (Result.GetValue().Count != 42)
		{
			return false;
		}
		return Result.GetValue().Label == "OptionalPayload";
	}

	// Observe ReturnEmptyPayload unset and bEmptyPayloadObserved.
	UFUNCTION()
	bool EmptyPayload()
	{
		TOptional<FUFunctionOptionalPayload> Result = ReturnEmptyPayload();
		if (!bEmptyPayloadObserved)
		{
			return false;
		}
		return !Result.IsSet();
	}

	// Observe default observation flags.
	UFUNCTION()
	bool DefaultFlagsFalse()
	{
		if (bSetIntObserved)
		{
			return false;
		}
		if (bEmptyIntObserved)
		{
			return false;
		}
		if (bSetPayloadObserved)
		{
			return false;
		}
		return !bEmptyPayloadObserved;
	}
}
/** @end */

/**
 * @begin param-display-name-and-ref-matrix
 * @summary &out and const &in parameter matrix. ProcessWithOutParam(7,5) returns 37 with Adjusted 35 and LastResult 37. SplitWithRefs(41) writes 20 and 21. TransformString("Input") writes "Input:processed" to LastOutput.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionParamRefActor : AActor
{
	UPROPERTY()
	int LastResult = 0;

	UPROPERTY()
	FString LastOutput;

	// Multiply Input by Scale into Adjusted and return Adjusted + 2.
	UFUNCTION(BlueprintCallable, Category="Coverage|ParamRef")
	int ProcessWithOutParam(int Input, int Scale, int&out Adjusted)
	{
		Adjusted = Input * Scale;
		LastResult = Adjusted + 2;
		return LastResult;
	}

	// Split Source into Left and Right by truncated integer division.
	UFUNCTION(BlueprintCallable, Category="Coverage|ParamRef")
	void SplitWithRefs(int Source, int&out Left, int&out Right)
	{
		Left = Math::IntegerDivisionTrunc(Source, 2);
		Right = Source - Left;
	}

	// Append ":processed" onto Input and write both Output and LastOutput.
	UFUNCTION(BlueprintCallable, Category="Coverage|ParamRef")
	void TransformString(const FString&in Input, FString&out Output)
	{
		Output = Input + ":processed";
		LastOutput = Output;
	}

	// Observe the live out-parameter matrix.
	UFUNCTION()
	bool ParamRefLiveMatrix()
	{
		int Adjusted = 0;
		int Returned = ProcessWithOutParam(7, 5, Adjusted);
		int Left = 0;
		int Right = 0;
		SplitWithRefs(41, Left, Right);
		FString Output = "";
		TransformString("Input", Output);
		if (Returned != 37)
		{
			return false;
		}
		if (Adjusted != 35)
		{
			return false;
		}
		if (LastResult != 37)
		{
			return false;
		}
		if (Left != 20)
		{
			return false;
		}
		if (Right != 21)
		{
			return false;
		}
		if (Output != "Input:processed")
		{
			return false;
		}
		return LastOutput == "Input:processed";
	}

	// Observe the zero and empty boundary of the out-parameter matrix.
	UFUNCTION()
	bool ParamRefZeroEmpty()
	{
		int Adjusted = -1;
		int Returned = ProcessWithOutParam(0, 0, Adjusted);
		int Left = -1;
		int Right = -1;
		SplitWithRefs(0, Left, Right);
		FString Output = "stale";
		TransformString("", Output);
		if (Returned != 2)
		{
			return false;
		}
		if (Adjusted != 0)
		{
			return false;
		}
		if (LastResult != 2)
		{
			return false;
		}
		if (Left != 0)
		{
			return false;
		}
		if (Right != 0)
		{
			return false;
		}
		if (Output != ":processed")
		{
			return false;
		}
		return LastOutput == ":processed";
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageUFunctionParamRefActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin parameters-and-return-bool
 * @summary Bool UFUNCTION echo and toggle with LastInput and LastOutput. EchoBool(true) is true and LastInput true. ToggleBool(true) is false and LastOutput false. EchoBool(false) is the empty/false vector, and a nullptr actor is.
 */
UCLASS()
class ACoverageBoolFunctionActor : AActor
{
	UPROPERTY()
	bool LastInput = false;

	UPROPERTY()
	bool LastOutput = false;

	// Echo b into LastInput and return it.
	UFUNCTION()
	bool EchoBool(bool b)
	{
		LastInput = b;
		return b;
	}

	// Toggle b into LastOutput and return it.
	UFUNCTION()
	bool ToggleBool(bool b)
	{
		LastInput = b;
		LastOutput = !b;
		return LastOutput;
	}

	// Observe EchoBool(true).
	UFUNCTION()
	bool TrueEcho()
	{
		if (!EchoBool(true))
		{
			return false;
		}
		return LastInput;
	}

	// Observe EchoBool(false) as the empty vector.
	UFUNCTION()
	bool FalseEmpty()
	{
		if (EchoBool(false))
		{
			return false;
		}
		return !LastInput;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageBoolFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe ToggleBool(true) then ToggleBool(false).
	UFUNCTION()
	bool ToggleBoundary()
	{
		if (ToggleBool(true) != false)
		{
			return false;
		}
		if (LastOutput != false)
		{
			return false;
		}
		return ToggleBool(false) == true;
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-linear-color
 * @summary FLinearColor mix, luminance, out, clamp, and packed convert. MixColors of Red and Blue has R>0.4 and B>0.4. White luminance is >0.9. WriteOut writes Yellow. Clamp of (-0.25,0.5,1.5,2) is (0,0.5,1,1). MixColors of Black.
 * @topic Deferred
 */
UCLASS()
class ACoverageFLinearColorFunctionActor : AActor
{
	// Mix two colors at 0.5 each.
	UFUNCTION()
	FLinearColor MixColors(FLinearColor a, FLinearColor b)
	{
		return a * 0.5 + b * 0.5;
	}

	// Read luminance of a color.
	UFUNCTION()
	float GetColorLuminance(FLinearColor c)
	{
		return c.GetLuminance();
	}

	// Write Yellow to an out color.
	UFUNCTION()
	void WriteOut(FLinearColor&out result)
	{
		result = FLinearColor::Yellow;
	}

	// Clamp a color to 0..1.
	UFUNCTION()
	FLinearColor ClampInput(FLinearColor color)
	{
		FLinearColor MutableColor = color;
		return MutableColor.GetClamped(0.0, 1.0);
	}

	// Convert a packed FColor to FLinearColor.
	UFUNCTION()
	FLinearColor ConvertPacked(FColor color)
	{
		return FLinearColor(color);
	}

	// Observe MixColors of Red and Blue.
	UFUNCTION()
	bool MixRedBlue()
	{
		FLinearColor Mixed = MixColors(FLinearColor::Red, FLinearColor::Blue);
		if (Mixed.R <= 0.4)
		{
			return false;
		}
		return Mixed.B > 0.4;
	}

	// Observe MixColors of Black as the empty mix.
	UFUNCTION()
	bool MixBlackEmpty()
	{
		FLinearColor Mixed = MixColors(FLinearColor::Black, FLinearColor::Black);
		return Mixed.Equals(FLinearColor::Black, 0.001);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFLinearColorFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe WriteOut, ClampInput, ConvertPacked, and White luminance.
	UFUNCTION()
	bool ClampAndOutBoundary()
	{
		FLinearColor OutValue = FLinearColor::Black;
		WriteOut(OutValue);
		FLinearColor Clamped = ClampInput(FLinearColor(-0.25, 0.5, 1.5, 2.0));
		FLinearColor Packed = ConvertPacked(FColor(255, 0, 0, 255));
		if (!OutValue.Equals(FLinearColor::Yellow, 0.001))
		{
			return false;
		}
		if (!Clamped.Equals(FLinearColor(0.0, 0.5, 1.0, 1.0), 0.001))
		{
			return false;
		}
		if (Packed.R <= 0.99)
		{
			return false;
		}
		if (Packed.G >= 0.01)
		{
			return false;
		}
		if (Packed.B >= 0.01)
		{
			return false;
		}
		if (Packed.A <= 0.99)
		{
			return false;
		}
		return GetColorLuminance(FLinearColor::White) > 0.9;
	}
}
/** @end */

/**
 * @begin parameters-and-return-float-double
 * @summary Float and double value, &out, and &inout UFUNCTION paths. AddFloats(10.5,1.5) is 12, MultiplyDoubles(4.25,2) is 8.5, WriteFloatOut writes 20.75, WriteDoubleOut writes 31.25, MutateFloat 7 becomes inout 14 return 15, and.
 * @topic Deferred
 */
UCLASS()
class ACoverageFloatFunctionActor : AActor
{
	// Add two floats.
	UFUNCTION()
	float AddFloats(float A, float B)
	{
		return A + B;
	}

	// Multiply two doubles.
	UFUNCTION()
	double MultiplyDoubles(double A, double B)
	{
		return A * B;
	}

	// Write Seed + 0.75 to an out float.
	UFUNCTION()
	void WriteFloatOut(float Seed, float&out Result)
	{
		Result = Seed + 0.75f;
	}

	// Write Seed + 1.25 to an out double.
	UFUNCTION()
	void WriteDoubleOut(double Seed, double&out Result)
	{
		Result = Seed + 1.25;
	}

	// Double an inout float and return it plus one.
	UFUNCTION()
	float MutateFloat(float&inout Value)
	{
		Value = Value * 2.0f;
		return Value + 1.0f;
	}

	// Triple an inout double and return it plus one.
	UFUNCTION()
	double MutateDouble(double&inout Value)
	{
		Value = Value * 3.0;
		return Value + 1.0;
	}

	// Observe the live float/double out and inout matrix.
	UFUNCTION()
	bool FloatFunctionLiveMatrix()
	{
		float FloatOut = 0.0f;
		double DoubleOut = 0.0;
		WriteFloatOut(20.0f, FloatOut);
		WriteDoubleOut(30.0, DoubleOut);
		float MutF = 7.0f;
		float MutFRet = MutateFloat(MutF);
		double MutD = 8.0;
		double MutDRet = MutateDouble(MutD);
		if (!Math::IsNearlyEqual(AddFloats(10.5f, 1.5f), 12.0f))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(MultiplyDoubles(4.25, 2.0), 8.5))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(FloatOut, 20.75f))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(DoubleOut, 31.25))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(MutF, 14.0f))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(MutFRet, 15.0f))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(MutD, 24.0))
		{
			return false;
		}
		return Math::IsNearlyEqual(MutDRet, 25.0);
	}

	// Observe the zero empty sums and products.
	UFUNCTION()
	bool FloatFunctionEmptyZero()
	{
		if (!Math::IsNearlyEqual(AddFloats(0.0f, 0.0f), 0.0f))
		{
			return false;
		}
		return Math::IsNearlyEqual(MultiplyDoubles(0.0, 0.0), 0.0);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFloatFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe MutateFloat of 0 writing 0 and returning 1.
	UFUNCTION()
	bool MutateFloatZeroBoundary()
	{
		float Zero = 0.0f;
		float Ret = MutateFloat(Zero);
		if (!Math::IsNearlyEqual(Zero, 0.0f))
		{
			return false;
		}
		return Math::IsNearlyEqual(Ret, 1.0f);
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-quat
 * @summary FQuat multiply, axis, &out, and rotator convert. MultiplyQuats of two yaw-45 quats equals the product. WriteOut writes FQuat(FRotator(0,90,0)). QuatToRotator of yaw-90 equals that rotator. Identity * Identity is empty.
 * @topic Deferred
 */
UCLASS()
class ACoverageFQuatFunctionActor : AActor
{
	// Multiply two quaternions.
	UFUNCTION()
	FQuat MultiplyQuats(FQuat a, FQuat b)
	{
		return a * b;
	}

	// Read axis X of a quaternion.
	UFUNCTION()
	FVector QuatToAxisX(FQuat q)
	{
		return q.GetAxisX();
	}

	// Write a yaw-90 quaternion to an out slot.
	UFUNCTION()
	void WriteOut(FQuat&out result)
	{
		result = FQuat(FRotator(0, 90, 0));
	}

	// Convert a quaternion to a rotator.
	UFUNCTION()
	FRotator QuatToRotator(FQuat q)
	{
		return q.Rotator();
	}

	// Observe multiply, WriteOut, and QuatToRotator of yaw-90.
	UFUNCTION()
	bool QuatFunctionLiveMatrix()
	{
		FQuat A = FQuat(FRotator(0, 45, 0));
		FQuat B = FQuat(FRotator(0, 45, 0));
		FQuat Product = MultiplyQuats(A, B);
		FQuat OutValue = FQuat::Identity;
		WriteOut(OutValue);
		FQuat Yaw90 = FQuat(FRotator(0, 90, 0));
		if (!Product.Equals(A * B, 0.01))
		{
			return false;
		}
		if (!OutValue.Equals(Yaw90, 0.01))
		{
			return false;
		}
		return QuatToRotator(Yaw90).Equals(FRotator(0, 90, 0), 0.1);
	}

	// Observe Identity * Identity and Identity axis X.
	UFUNCTION()
	bool IdentityEmpty()
	{
		FQuat Product = MultiplyQuats(FQuat::Identity, FQuat::Identity);
		if (!Product.Equals(FQuat::Identity, 0.01))
		{
			return false;
		}
		return QuatToAxisX(FQuat::Identity).Equals(FVector(1, 0, 0), 0.01);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFQuatFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-rotator
 * @summary FRotator add, Vector(), and &out. AddRotators((10,20,30),(5,10,15)) is (15,30,45). WriteOut writes (30,60,90). ZeroRotator+ZeroRotator is empty, a nullptr actor is the empty handle, and addends are unchanged after the.
 * @topic Deferred
 */
UCLASS()
class ACoverageFRotatorFunctionActor : AActor
{
	// Add two rotators.
	UFUNCTION()
	FRotator AddRotators(FRotator a, FRotator b)
	{
		return a + b;
	}

	// Convert a rotator to a vector.
	UFUNCTION()
	FVector RotatorToVector(FRotator r)
	{
		return r.Vector();
	}

	// Write (30,60,90) to an out rotator.
	UFUNCTION()
	void WriteOut(FRotator&out result)
	{
		result = FRotator(30, 60, 90);
	}

	// Observe add, WriteOut, and RotatorToVector of yaw-90.
	UFUNCTION()
	bool RotatorFunctionLiveMatrix()
	{
		FRotator Sum = AddRotators(FRotator(10, 20, 30), FRotator(5, 10, 15));
		FRotator OutValue = FRotator::ZeroRotator;
		WriteOut(OutValue);
		if (!Sum.Equals(FRotator(15, 30, 45), 0.01))
		{
			return false;
		}
		if (!OutValue.Equals(FRotator(30, 60, 90), 0.01))
		{
			return false;
		}
		return RotatorToVector(FRotator(0, 90, 0)).Equals(FRotator(0, 90, 0).Vector(), 0.001);
	}

	// Observe ZeroRotator + ZeroRotator.
	UFUNCTION()
	bool ZeroEmpty()
	{
		FRotator Sum = AddRotators(FRotator::ZeroRotator, FRotator::ZeroRotator);
		return Sum.Equals(FRotator::ZeroRotator, 0.01);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFRotatorFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that AddRotators does not write its addends.
	UFUNCTION()
	bool AddRotatorsCopyIndependence()
	{
		FRotator A = FRotator(10, 20, 30);
		FRotator B = FRotator(5, 10, 15);
		FRotator Sum = AddRotators(A, B);
		if (!A.Equals(FRotator(10, 20, 30), 0.01))
		{
			return false;
		}
		if (!B.Equals(FRotator(5, 10, 15), 0.01))
		{
			return false;
		}
		return Sum.Equals(FRotator(15, 30, 45), 0.01);
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-string-name-text
 * @summary FString, FName, and FText UFUNCTION in, out, inout, and defaults. ConcatStrings("Hello"," World") is "Hello World". DefaultString omitted yields "UFunctionDefaultString|Seen". Empty concat is empty, a nullptr actor is.
 * @topic Deferred
 */
UCLASS()
class ACoverageFStringFunctionActor : AActor
{
	// Concatenate two strings.
	UFUNCTION()
	FString ConcatStrings(FString a, FString b)
	{
		return a + b;
	}

	// Return the name ActorName.
	UFUNCTION()
	FName GetName()
	{
		return n"ActorName";
	}

	// Echo an FText.
	UFUNCTION()
	FText EchoText(FText value)
	{
		return value;
	}

	// Describe const &in string, name, and text references.
	UFUNCTION()
	FString DescribeReferences(const FString&in label, FName&in name, FText&in text)
	{
		return label + "|" + name.ToString() + "|" + text.ToString();
	}

	// Format Count:7 through FText::Format.
	UFUNCTION()
	FString FormatTextResult()
	{
		return FText::Format(FText::FromString("{0}:{1}"), FText::FromString("Count"), 7).ToString();
	}

	// Append |Seen to a string, defaulting to UFunctionDefaultString.
	UFUNCTION()
	FString DefaultString(FString value = "UFunctionDefaultString")
	{
		return value + "|Seen";
	}

	// Append |Seen to a name, defaulting to UFunctionDefaultName.
	UFUNCTION()
	FString DefaultName(FName value = n"UFunctionDefaultName")
	{
		return value.ToString() + "|Seen";
	}

	// Write "UFUNCTION Output" to an out string.
	UFUNCTION()
	void WriteOut(FString&out result)
	{
		result = "UFUNCTION Output";
	}

	// Write a name and text to out slots.
	UFUNCTION()
	void WriteNameAndText(FName&out outName, FText&out outText)
	{
		outName = n"UFunctionNameOut";
		outText = FText::FromString("UFunctionTextOut");
	}

	// Mutate string, name, and text through &inout.
	UFUNCTION()
	void MutateAll(FString&inout label, FName&inout name, FText&inout text)
	{
		label += "|Mutated";
		name = FName(name.ToString() + "Mutated");
		text = FText::FromString(text.ToString() + "Mutated");
	}

	// Observe concat, name, text, describe, format, defaults, and out writes.
	UFUNCTION()
	bool StringFunctionLiveMatrix()
	{
		FString OutString = "";
		WriteOut(OutString);
		FName OutName;
		FText OutText;
		WriteNameAndText(OutName, OutText);
		if (ConcatStrings("Hello", " World") != "Hello World")
		{
			return false;
		}
		if (GetName() != n"ActorName")
		{
			return false;
		}
		if (EchoText(FText::FromString("Echo")).ToString() != "Echo")
		{
			return false;
		}
		if (DescribeReferences("L", n"N", FText::FromString("T")) != "L|N|T")
		{
			return false;
		}
		if (FormatTextResult() != "Count:7")
		{
			return false;
		}
		if (DefaultString() != "UFunctionDefaultString|Seen")
		{
			return false;
		}
		if (DefaultName() != "UFunctionDefaultName|Seen")
		{
			return false;
		}
		if (OutString != "UFUNCTION Output")
		{
			return false;
		}
		if (OutName != n"UFunctionNameOut")
		{
			return false;
		}
		return OutText.ToString() == "UFunctionTextOut";
	}

	// Observe empty concat and DefaultString("").
	UFUNCTION()
	bool EmptyConcat()
	{
		if (ConcatStrings("", "") != "")
		{
			return false;
		}
		return DefaultString("") == "|Seen";
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFStringFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe MutateAll leaving a copy of the original string.
	UFUNCTION()
	bool MutateCopyIndependence()
	{
		FString Label = "Base";
		FName Name = n"Name";
		FText Text = FText::FromString("Text");
		FString LabelCopy = Label;
		MutateAll(Label, Name, Text);
		if (LabelCopy != "Base")
		{
			return false;
		}
		if (Label != "Base|Mutated")
		{
			return false;
		}
		if (Name.ToString() != "NameMutated")
		{
			return false;
		}
		return Text.ToString() == "TextMutated";
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-transform
 * @summary FTransform compose, location, &out, and TransformPosition. ComposeTransforms of T1*T2 equals the product. GetTransformLocation of (50,100,150) returns that location. WriteTransformOut writes (10,20,30). TransformPoint of.
 * @topic Deferred
 */
UCLASS()
class ACoverageFTransformFunctionActor : AActor
{
	// Compose two transforms.
	UFUNCTION()
	FTransform ComposeTransforms(FTransform a, FTransform b)
	{
		return a * b;
	}

	// Read a transform location.
	UFUNCTION()
	FVector GetTransformLocation(FTransform t)
	{
		return t.GetLocation();
	}

	// Write FTransform(FVector(10,20,30)) to an out slot.
	UFUNCTION()
	void WriteTransformOut(FTransform&out result)
	{
		result = FTransform(FVector(10, 20, 30));
	}

	// Transform a point through a transform.
	UFUNCTION()
	FVector TransformPoint(FTransform t, FVector point)
	{
		return t.TransformPosition(point);
	}

	// Observe compose, location, WriteTransformOut, and TransformPoint.
	UFUNCTION()
	bool TransformLiveMatrix()
	{
		FTransform T1 = FTransform(FVector(100, 0, 0));
		FTransform T2 = FTransform(FVector(0, 100, 0));
		FTransform Composed = ComposeTransforms(T1, T2);
		FTransform OutValue = FTransform::Identity;
		WriteTransformOut(OutValue);
		FVector Located = GetTransformLocation(FTransform(FVector(50, 100, 150)));
		FVector Moved = TransformPoint(FTransform(FVector(100, 0, 0)), FVector(10, 0, 0));
		if (!Composed.Equals(T1 * T2, 0.01))
		{
			return false;
		}
		if (!Located.Equals(FVector(50, 100, 150), 0.01))
		{
			return false;
		}
		if (!OutValue.GetLocation().Equals(FVector(10, 20, 30), 0.01))
		{
			return false;
		}
		return Moved.Equals(FVector(110, 0, 0), 0.01);
	}

	// Observe Identity location, TransformPoint, and compose.
	UFUNCTION()
	bool IdentityEmpty()
	{
		FTransform Identity = FTransform::Identity;
		FVector Point = FVector(3, 4, 5);
		if (!GetTransformLocation(Identity).Equals(FVector::ZeroVector, 0.01))
		{
			return false;
		}
		if (!TransformPoint(Identity, Point).Equals(Point, 0.01))
		{
			return false;
		}
		return ComposeTransforms(Identity, Identity).Equals(Identity, 0.01);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFTransformFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-vector
 * @summary FVector add, Size, and &out UpVector. AddVectors((1,2,3),(4,5,6)) is (5,7,9). VectorLength(3,4,0) is 5. WriteOut writes UpVector. ZeroVector add is empty, a nullptr actor is the empty handle, and addends are unchanged.
 * @topic Deferred
 */
UCLASS()
class ACoverageFVectorFunctionActor : AActor
{
	// Add two FVector values.
	UFUNCTION()
	FVector AddVectors(FVector a, FVector b)
	{
		return a + b;
	}

	// Read the size of an FVector.
	UFUNCTION()
	float VectorLength(FVector v)
	{
		return v.Size();
	}

	// Write UpVector to an out FVector.
	UFUNCTION()
	void WriteOut(FVector&out result)
	{
		result = FVector::UpVector;
	}

	// Observe add, length, and WriteOut.
	UFUNCTION()
	bool VectorLiveMatrix()
	{
		FVector Sum = AddVectors(FVector(1, 2, 3), FVector(4, 5, 6));
		FVector OutValue = FVector::ZeroVector;
		WriteOut(OutValue);
		if (!Sum.Equals(FVector(5, 7, 9), 0.01))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(VectorLength(FVector(3, 4, 0)), 5.0))
		{
			return false;
		}
		return OutValue.Equals(FVector::UpVector, 0.01);
	}

	// Observe ZeroVector add and length.
	UFUNCTION()
	bool ZeroEmpty()
	{
		if (!AddVectors(FVector::ZeroVector, FVector::ZeroVector).Equals(FVector::ZeroVector, 0.01))
		{
			return false;
		}
		return Math::IsNearlyEqual(VectorLength(FVector::ZeroVector), 0.0);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFVectorFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that AddVectors does not write its addends.
	UFUNCTION()
	bool AddVectorsCopyIndependence()
	{
		FVector A = FVector(1, 2, 3);
		FVector B = FVector(4, 5, 6);
		FVector Sum = AddVectors(A, B);
		if (!A.Equals(FVector(1, 2, 3), 0.01))
		{
			return false;
		}
		if (!B.Equals(FVector(4, 5, 6), 0.01))
		{
			return false;
		}
		return Sum.Equals(FVector(5, 7, 9), 0.01);
	}
}
/** @end */

/**
 * @begin parameters-and-return-f-vector2-d
 * @summary FVector2D add, Size, and &out. AddVectors((10,20),(5,10)) is (15,30). VectorLength(3,4) is 5. WriteOut writes (99,88). ZeroVector add is empty, a nullptr actor is the empty handle, and addends are unchanged after the.
 * @topic Deferred
 */
UCLASS()
class ACoverageFVector2DFunctionActor : AActor
{
	// Add two FVector2D values.
	UFUNCTION()
	FVector2D AddVectors(FVector2D a, FVector2D b)
	{
		return a + b;
	}

	// Read the size of an FVector2D.
	UFUNCTION()
	float VectorLength(FVector2D v)
	{
		return v.Size();
	}

	// Write (99,88) to an out FVector2D.
	UFUNCTION()
	void WriteOut(FVector2D&out result)
	{
		result = FVector2D(99, 88);
	}

	// Observe add, length, and WriteOut.
	UFUNCTION()
	bool Vector2DLiveMatrix()
	{
		FVector2D Sum = AddVectors(FVector2D(10, 20), FVector2D(5, 10));
		FVector2D OutValue = FVector2D::ZeroVector;
		WriteOut(OutValue);
		if (!Sum.Equals(FVector2D(15, 30), 0.01))
		{
			return false;
		}
		if (!Math::IsNearlyEqual(VectorLength(FVector2D(3, 4)), 5.0))
		{
			return false;
		}
		return OutValue.Equals(FVector2D(99, 88), 0.01);
	}

	// Observe ZeroVector add and length.
	UFUNCTION()
	bool ZeroEmpty()
	{
		if (!AddVectors(FVector2D::ZeroVector, FVector2D::ZeroVector).Equals(FVector2D::ZeroVector, 0.01))
		{
			return false;
		}
		return Math::IsNearlyEqual(VectorLength(FVector2D::ZeroVector), 0.0);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFVector2DFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that AddVectors does not write its addends.
	UFUNCTION()
	bool AddVectorsCopyIndependence()
	{
		FVector2D A = FVector2D(10, 20);
		FVector2D B = FVector2D(5, 10);
		FVector2D Sum = AddVectors(A, B);
		if (!A.Equals(FVector2D(10, 20), 0.01))
		{
			return false;
		}
		if (!B.Equals(FVector2D(5, 10), 0.01))
		{
			return false;
		}
		return Sum.Equals(FVector2D(15, 30), 0.01);
	}
}
/** @end */

/**
 * @begin parameters-and-return-int-int64-u-int
 * @summary Int, int64, and uint UFUNCTION plus &out. AddInts(20,22) is 42, MultiplyInt64(5000000000,2) is 10000000000, SubtractUInt(3000000042,42) is 3000000000, and WriteOut writes 999. AddInts(0,0) is empty, a nullptr actor is.
 * @topic Deferred
 */
UCLASS()
class ACoverageIntFunctionActor : AActor
{
	// Add two ints.
	UFUNCTION()
	int AddInts(int a, int b)
	{
		return a + b;
	}

	// Multiply two int64 values.
	UFUNCTION()
	int64 MultiplyInt64(int64 x, int64 y)
	{
		return x * y;
	}

	// Subtract two uint values.
	UFUNCTION()
	uint SubtractUInt(uint a, uint b)
	{
		return a - b;
	}

	// Write 999 to an out integer.
	UFUNCTION()
	void WriteOut(int&out result)
	{
		result = 999;
	}

	// Observe the live int/int64/uint and out-parameter matrix.
	UFUNCTION()
	bool IntFunctionLiveMatrix()
	{
		int OutValue = 0;
		WriteOut(OutValue);
		if (AddInts(20, 22) != 42)
		{
			return false;
		}
		if (MultiplyInt64(5000000000, 2) != 10000000000)
		{
			return false;
		}
		if (SubtractUInt(3000000042, 42) != 3000000000)
		{
			return false;
		}
		return OutValue == 999;
	}

	// Observe the zero empty sums and products.
	UFUNCTION()
	bool IntFunctionZeroEmpty()
	{
		if (AddInts(0, 0) != 0)
		{
			return false;
		}
		return MultiplyInt64(0, 0) == 0;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageIntFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that AddInts does not write its addends.
	UFUNCTION()
	bool AddIntsCopyIndependence()
	{
		int A = 20;
		int B = 22;
		int Sum = AddInts(A, B);
		if (A != 20)
		{
			return false;
		}
		if (B != 22)
		{
			return false;
		}
		return Sum == 42;
	}
}
/** @end */

/**
 * @begin primitive-parameter-order-and-out-layout-matrix
 * @summary Ordered primitive/enum/object parameters plus an out score. C++ verifies ConsumeOrdered(true, 4, Active=2, 25.0, this) writes LastOutScore 42, so those names are part of the contract and are kept verbatim.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum ECoverageUFunctionOrderState
{
	OrderStateIdle = 0,
	OrderStateActive = 2
}

UCLASS()
class ACoverageUFunctionPrimitiveOrderActor : AActor
{
	UPROPERTY()
	int LastOutScore = 0;

	// Consume ordered primitive/enum/object arguments and write OutScore.
	UFUNCTION(BlueprintCallable, Category="Coverage|Layout", meta=(DisplayName="Ordered Parameter Matrix", AdvancedDisplay="Ratio,ObjectValue"))
	int ConsumeOrdered(bool bEnabled, uint8 ByteValue, ECoverageUFunctionOrderState State, double Ratio, UObject ObjectValue, int&out OutScore)
	{
		OutScore = (bEnabled ? 1 : 0) + int(ByteValue) + int(State) + int(Ratio) + (ObjectValue != nullptr ? 10 : 0);
		LastOutScore = OutScore;
		return OutScore;
	}

	// Observe that the nominal self call scores 42.
	UFUNCTION()
	int NominalSelf()
	{
		int OutScore = 0;
		int Result = ConsumeOrdered(true, 4, ECoverageUFunctionOrderState::OrderStateActive, 25.0, this, OutScore);
		if (OutScore != 42)
		{
			return -1;
		}
		if (LastOutScore != 42)
		{
			return -1;
		}
		return Result;
	}

	// Observe that false/0/null arguments score 0.
	UFUNCTION()
	int EmptyNullBoundary()
	{
		int OutScore = -1;
		int Result = ConsumeOrdered(false, 0, ECoverageUFunctionOrderState::OrderStateIdle, 0.0, nullptr, OutScore);
		if (OutScore != 0)
		{
			return -1;
		}
		if (LastOutScore != 0)
		{
			return -1;
		}
		return Result;
	}

	// Observe that an untouched actor has LastOutScore 0.
	UFUNCTION()
	int DefaultScore()
	{
		return LastOutScore;
	}
}
/** @end */

/**
 * @begin reference-direction-flag-and-runtime-matrix
 * @summary Const &in, &out, and &inout reference directions. ReadConstRefs(30, "Input", (7,8,9)) is 42 LastLabel Input. FillOutRefs writes 42 / "OutLabel" / (4,5,6). MutateInoutRefs(10, "InLabel", (1,2,3)) returns 37, writes 15 /.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionReferenceDirectionActor : AActor
{
	UPROPERTY()
	int LastReadScore = 0;

	UPROPERTY()
	bool bInoutSawOriginal = false;

	UPROPERTY()
	FString LastLabel;

	UPROPERTY()
	FVector LastVector = FVector::ZeroVector;

	// Read const &in count, label, and location into Last*.
	UFUNCTION(BlueprintCallable, Category="Coverage|References")
	int ReadConstRefs(const int&in Count, const FString&in Label, const FVector&in Location)
	{
		LastReadScore = Count + Label.Len() + int(Location.X);
		LastLabel = Label;
		LastVector = Location;
		return LastReadScore;
	}

	// Fill &out count, label, and location.
	UFUNCTION(BlueprintCallable, Category="Coverage|References")
	void FillOutRefs(int&out Count, FString&out Label, FVector&out Location)
	{
		Count = 42;
		Label = "OutLabel";
		Location = FVector(4.0, 5.0, 6.0);
	}

	// Mutate &inout count, label, and location.
	UFUNCTION(BlueprintCallable, Category="Coverage|References")
	int MutateInoutRefs(int&inout Count, FString&inout Label, FVector&inout Location)
	{
		bInoutSawOriginal = Count == 10 && Label == "InLabel" && Location.X == 1.0;
		Count += 5;
		Label += "|Mutated";
		Location += FVector(2.0, 3.0, 4.0);
		return Count + Label.Len() + int(Location.Z);
	}

	// Observe ReadConstRefs of 30, Input, (7,8,9).
	UFUNCTION()
	int ReadConstNominal()
	{
		return ReadConstRefs(30, "Input", FVector(7.0, 8.0, 9.0));
	}

	// Observe FillOutRefs destinations.
	UFUNCTION()
	bool FillOutNominal()
	{
		int Count = 0;
		FString Label;
		FVector Location = FVector::ZeroVector;
		FillOutRefs(Count, Label, Location);
		if (Count != 42)
		{
			return false;
		}
		if (Label != "OutLabel")
		{
			return false;
		}
		if (Location.X != 4.0)
		{
			return false;
		}
		if (Location.Y != 5.0)
		{
			return false;
		}
		return Location.Z == 6.0;
	}

	// Observe MutateInoutRefs of 10, InLabel, (1,2,3).
	UFUNCTION()
	int MutateInoutNominal()
	{
		int Count = 10;
		FString Label = "InLabel";
		FVector Location = FVector(1.0, 2.0, 3.0);
		int Result = MutateInoutRefs(Count, Label, Location);
		if (!bInoutSawOriginal)
		{
			return -1;
		}
		if (Count != 15)
		{
			return -1;
		}
		if (Label != "InLabel|Mutated")
		{
			return -1;
		}
		if (Location.X != 3.0)
		{
			return -2;
		}
		if (Location.Y != 5.0)
		{
			return -2;
		}
		if (Location.Z != 7.0)
		{
			return -2;
		}
		return Result;
	}

	// Observe ReadConstRefs of empty inputs.
	UFUNCTION()
	int ReadEmptyZero()
	{
		return ReadConstRefs(0, "", FVector::ZeroVector);
	}

	// Observe the default LastReadScore.
	UFUNCTION()
	int DefaultScore()
	{
		return LastReadScore;
	}

	// Observe the default bInoutSawOriginal.
	UFUNCTION()
	bool DefaultInoutFlag()
	{
		return !bInoutSawOriginal;
	}
}
/** @end */

/**
 * @begin return-and-out-parameter-permutation-matrix
 * @summary Return plus primitive/struct out/inout permutation. ReturnAndWritePrimitiveOuts(21) is 65 OutInt 31 bOutBool true OutLabel PrimitiveOut. ReturnStructAndWriteMixedOuts(11, InOutScore 0) LastScore 42 LastLabel.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FUFunctionReturnOutPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageUFunctionReturnOutActor : AActor
{
	UPROPERTY()
	int LastScore = 0;

	UPROPERTY()
	FString LastLabel;

	// Return LastScore and write primitive out int, bool, and label.
	UFUNCTION(BlueprintCallable, Category="Coverage|ReturnOut")
	int ReturnAndWritePrimitiveOuts(int BaseValue, int&out OutInt, bool&out bOutBool, FString&out OutLabel)
	{
		OutInt = BaseValue + 10;
		bOutBool = BaseValue > 0;
		OutLabel = "PrimitiveOut";
		LastScore = BaseValue + OutInt + (bOutBool ? 1 : 0) + OutLabel.Len();
		LastLabel = OutLabel;
		return LastScore;
	}

	// Return a payload and write mixed out payload, location, and inout score.
	UFUNCTION(BlueprintCallable, Category="Coverage|ReturnOut")
	FUFunctionReturnOutPayload ReturnStructAndWriteMixedOuts(int BaseValue, FUFunctionReturnOutPayload&out OutPayload, FVector&out OutLocation, int&inout InOutScore)
	{
		OutPayload.Count = BaseValue + 20;
		OutPayload.Label = "OutPayload";
		OutLocation = FVector(BaseValue, BaseValue + 1, BaseValue + 2);
		InOutScore += OutPayload.Count + int(OutLocation.X);

		FUFunctionReturnOutPayload ReturnPayload;
		ReturnPayload.Count = InOutScore;
		ReturnPayload.Label = "ReturnPayload";
		LastScore = InOutScore;
		LastLabel = ReturnPayload.Label;
		return ReturnPayload;
	}

	// Observe ReturnAndWritePrimitiveOuts of 21.
	UFUNCTION()
	int PrimitiveTwentyOne()
	{
		int OutInt = 0;
		bool bOutBool = false;
		FString OutLabel;
		int Result = ReturnAndWritePrimitiveOuts(21, OutInt, bOutBool, OutLabel);
		if (OutInt != 31)
		{
			return -1;
		}
		if (!bOutBool)
		{
			return -1;
		}
		if (OutLabel != "PrimitiveOut")
		{
			return -1;
		}
		return Result;
	}

	// Observe ReturnAndWritePrimitiveOuts of 0.
	UFUNCTION()
	int PrimitiveZeroBoundary()
	{
		int OutInt = -1;
		bool bOutBool = true;
		FString OutLabel = "keep";
		int Result = ReturnAndWritePrimitiveOuts(0, OutInt, bOutBool, OutLabel);
		if (OutInt != 10)
		{
			return -1;
		}
		if (bOutBool)
		{
			return -1;
		}
		if (OutLabel != "PrimitiveOut")
		{
			return -1;
		}
		return Result;
	}

	// Observe ReturnStructAndWriteMixedOuts of 11 and InOutScore 0.
	UFUNCTION()
	bool StructLastScoreFortyTwo()
	{
		FUFunctionReturnOutPayload OutPayload;
		FVector OutLocation = FVector::ZeroVector;
		int InOutScore = 0;
		FUFunctionReturnOutPayload Returned = ReturnStructAndWriteMixedOuts(11, OutPayload, OutLocation, InOutScore);
		if (LastScore != 42)
		{
			return false;
		}
		if (LastLabel != "ReturnPayload")
		{
			return false;
		}
		if (Returned.Count != 42)
		{
			return false;
		}
		if (Returned.Label != "ReturnPayload")
		{
			return false;
		}
		if (OutPayload.Count != 31)
		{
			return false;
		}
		if (OutPayload.Label != "OutPayload")
		{
			return false;
		}
		if (InOutScore != 42)
		{
			return false;
		}
		return OutLocation.X == 11.0;
	}

	// Observe the default LastScore.
	UFUNCTION()
	int DefaultScore()
	{
		return LastScore;
	}

	// Observe the default LastLabel.
	UFUNCTION()
	FString DefaultLabel()
	{
		return LastLabel;
	}
}
/** @end */

/**
 * @begin return-type-reflection-matrix
 * @summary UFUNCTION return types bool, double, FString, FVector, and AActor. The oracle is true / 12.5 / "coverage" / FVector(1,2,3) / this. A second instance's ReturnSelfActor is not the first, and a default-constructed FVector.
 */
UCLASS()
class ACoverageUFunctionReturnMatrixActor : AActor
{
	// Return true.
	UFUNCTION()
	bool ReturnBool()
	{
		return true;
	}

	// Return 12.5.
	UFUNCTION()
	double ReturnNumber()
	{
		return 12.5;
	}

	// Return "coverage".
	UFUNCTION()
	FString ReturnString()
	{
		return "coverage";
	}

	// Return FVector(1,2,3).
	UFUNCTION()
	FVector ReturnVector()
	{
		return FVector(1.0, 2.0, 3.0);
	}

	// Return this actor.
	UFUNCTION()
	AActor ReturnSelfActor()
	{
		return this;
	}

	// Observe that ReturnSelfActor aliases this.
	UFUNCTION()
	bool SelfAlias()
	{
		return ReturnSelfActor() == this;
	}

	// Observe that a second instance's ReturnSelfActor is not this.
	UFUNCTION()
	bool SecondInstanceIsNotFirst(ACoverageUFunctionReturnMatrixActor Other)
	{
		return ReturnSelfActor() != Other.ReturnSelfActor();
	}

	// Observe that ReturnVector is not the empty zero vector.
	UFUNCTION()
	bool EmptyVectorIsNotNominal()
	{
		FVector Empty = FVector::ZeroVector;
		FVector Location = ReturnVector();
		if (Empty.X != 0.0)
		{
			return false;
		}
		if (Empty.Y != 0.0)
		{
			return false;
		}
		if (Empty.Z != 0.0)
		{
			return false;
		}
		if (Location.X != Empty.X)
		{
			return true;
		}
		if (Location.Y != Empty.Y)
		{
			return true;
		}
		return Location.Z != Empty.Z;
	}
}
/** @end */

/**
 * @begin script-struct-parameter-direction-and-return-matrix
 * @summary AS USTRUCT value, const-ref, out, inout, and return. AcceptValue(Count 37, "Value") is 42. AcceptConstRef(Count 34, "ConstRef") is 42. FillOut writes 42/"OutPayload". MutateInout(10, "Input") returns 42 and.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FUFunctionDirectionPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageUFunctionStructDirectionActor : AActor
{
	UPROPERTY()
	FUFunctionDirectionPayload LastValue;

	UPROPERTY()
	FUFunctionDirectionPayload LastConstRef;

	UPROPERTY()
	bool bInoutSawOriginal = false;

	// Accept a struct by value and write LastValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
	int AcceptValue(FUFunctionDirectionPayload Payload)
	{
		LastValue = Payload;
		return Payload.Count + Payload.Label.Len();
	}

	// Accept a const struct &in and write LastConstRef.
	UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
	int AcceptConstRef(const FUFunctionDirectionPayload&in Payload)
	{
		LastConstRef = Payload;
		return Payload.Count + Payload.Label.Len();
	}

	// Fill an &out struct with 42 / OutPayload.
	UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
	void FillOut(FUFunctionDirectionPayload&out Payload)
	{
		Payload.Count = 42;
		Payload.Label = "OutPayload";
	}

	// Mutate an &inout struct and mark bInoutSawOriginal.
	UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
	int MutateInout(FUFunctionDirectionPayload&inout Payload)
	{
		bInoutSawOriginal = Payload.Count == 10 && Payload.Label == "Input";
		Payload.Count += 19;
		Payload.Label += "|Mutated";
		return Payload.Count + Payload.Label.Len();
	}

	// Return Count 42 Label ReturnPayload.
	UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
	FUFunctionDirectionPayload ReturnPayload()
	{
		FUFunctionDirectionPayload Payload;
		Payload.Count = 42;
		Payload.Label = "ReturnPayload";
		return Payload;
	}

	// Observe AcceptValue of Count 37 Label Value.
	UFUNCTION()
	int AcceptValueFortyTwo()
	{
		FUFunctionDirectionPayload Payload;
		Payload.Count = 37;
		Payload.Label = "Value";
		return AcceptValue(Payload);
	}

	// Observe AcceptConstRef of Count 34 Label ConstRef.
	UFUNCTION()
	int AcceptConstRefFortyTwo()
	{
		FUFunctionDirectionPayload Payload;
		Payload.Count = 34;
		Payload.Label = "ConstRef";
		return AcceptConstRef(Payload);
	}

	// Observe AcceptValue of an empty payload.
	UFUNCTION()
	int EmptyValue()
	{
		FUFunctionDirectionPayload Payload;
		return AcceptValue(Payload);
	}

	// Observe FillOut destinations.
	UFUNCTION()
	bool FillOutState()
	{
		FUFunctionDirectionPayload Payload;
		FillOut(Payload);
		if (Payload.Count != 42)
		{
			return false;
		}
		return Payload.Label == "OutPayload";
	}

	// Observe MutateInout of Count 10 Label Input.
	UFUNCTION()
	int MutateInoutState()
	{
		FUFunctionDirectionPayload Payload;
		Payload.Count = 10;
		Payload.Label = "Input";
		int Result = MutateInout(Payload);
		if (!bInoutSawOriginal)
		{
			return -1;
		}
		if (Payload.Count != 29)
		{
			return -1;
		}
		if (Payload.Label != "Input|Mutated")
		{
			return -1;
		}
		return Result;
	}

	// Observe ReturnPayload Count 42 Label ReturnPayload.
	UFUNCTION()
	bool ReturnPayloadState()
	{
		FUFunctionDirectionPayload Payload = ReturnPayload();
		if (Payload.Count != 42)
		{
			return false;
		}
		return Payload.Label == "ReturnPayload";
	}

	// Observe the default bInoutSawOriginal.
	UFUNCTION()
	bool DefaultInoutFlag()
	{
		return !bInoutSawOriginal;
	}

	// Observe that mutating the input copy does not change LastValue.
	UFUNCTION()
	bool CopyIndependence()
	{
		FUFunctionDirectionPayload First;
		First.Count = 37;
		First.Label = "Value";
		AcceptValue(First);
		First.Count = 0;
		First.Label = "";
		if (LastValue.Count != 37)
		{
			return false;
		}
		return LastValue.Label == "Value";
	}
}
/** @end */

/**
 * @begin script-u-function-callable
 * @summary A Blueprint child preserves script UFUNCTION dispatch. RecordExternalCall increments ScriptCallCount and stores LastCallValue. Defaults are 0, a call with 77 records that value, 0 is the zero-value boundary, and a second.
 */
UCLASS()
class ATestBPChildScriptUFunctionCallableParent : AActor
{
	UPROPERTY()
	int ScriptCallCount = 0;

	UPROPERTY()
	int LastCallValue = 0;

	// Record an external call by incrementing ScriptCallCount and storing Value.
	UFUNCTION()
	void RecordExternalCall(int Value)
	{
		ScriptCallCount += 1;
		LastCallValue = Value;
	}

	// Observe that ScriptCallCount and LastCallValue start at 0.
	UFUNCTION()
	bool RecordExternalCallDefaults()
	{
		if (ScriptCallCount != 0)
		{
			return false;
		}
		return LastCallValue == 0;
	}

	// Observe RecordExternalCall(77) updating both properties.
	UFUNCTION()
	bool RecordExternalCallSeventySeven()
	{
		RecordExternalCall(77);
		if (ScriptCallCount != 1)
		{
			return false;
		}
		return LastCallValue == 77;
	}

	// Observe the zero-value boundary of RecordExternalCall.
	UFUNCTION()
	bool RecordExternalCallZeroBoundary()
	{
		RecordExternalCall(0);
		if (ScriptCallCount != 1)
		{
			return false;
		}
		return LastCallValue == 0;
	}

	// Observe that recording on this instance leaves another at the defaults.
	UFUNCTION()
	bool RecordExternalCallIsIndependentAcrossInstances(ATestBPChildScriptUFunctionCallableParent Other)
	{
		RecordExternalCall(77);
		if (ScriptCallCount != 1)
		{
			return false;
		}
		if (LastCallValue != 77)
		{
			return false;
		}
		if (Other.ScriptCallCount != 0)
		{
			return false;
		}
		return Other.LastCallValue == 0;
	}
}
/** @end */

/**
 * @begin string-u-function-property-round-trip
 * @summary FString, FName, and FText stored properties plus default parameters. StoreAndReturnString("RuntimeString") yields "RuntimeString_Stored". CallDefaultString yields "DefaultString_Returned". Empty StoredText is the.
 * @topic Deferred
 */
UCLASS()
class ACoverageFStringUFunctionActor : AActor
{
	UPROPERTY()
	FString StoredString = "Initial";

	UPROPERTY()
	FName StoredName = n"InitialName";

	UPROPERTY()
	FText StoredText;

	// Store Input plus "_Stored" and return it.
	UFUNCTION()
	FString StoreAndReturnString(FString Input)
	{
		StoredString = Input + "_Stored";
		return StoredString;
	}

	// Store Input as StoredName and return it.
	UFUNCTION()
	FName StoreAndReturnName(FName Input)
	{
		StoredName = Input;
		return StoredName;
	}

	// Store Input as StoredText and return it.
	UFUNCTION()
	FText StoreAndReturnText(FText Input)
	{
		StoredText = Input;
		return StoredText;
	}

	// Store Input, defaulting to "DefaultString", and return it plus "_Returned".
	UFUNCTION()
	FString UseDefaultString(FString Input = "DefaultString")
	{
		StoredString = Input;
		return StoredString + "_Returned";
	}

	// Store Input, defaulting to DefaultName, and return it.
	UFUNCTION()
	FName UseDefaultName(FName Input = n"DefaultName")
	{
		StoredName = Input;
		return StoredName;
	}

	// Store an explicit FText and return it.
	UFUNCTION()
	FText UseExplicitText(FText Input)
	{
		StoredText = Input;
		return StoredText;
	}

	// Call UseDefaultString with no arguments.
	UFUNCTION()
	FString CallDefaultString()
	{
		return UseDefaultString();
	}

	// Call UseDefaultName with no arguments.
	UFUNCTION()
	FName CallDefaultName()
	{
		return UseDefaultName();
	}

	// Call UseExplicitText with "Default Text".
	UFUNCTION()
	FText CallDefaultText()
	{
		return UseExplicitText(FText::FromString("Default Text"));
	}

	// Observe the runtime string, name, and text round trip.
	UFUNCTION()
	bool RuntimeRoundTrip()
	{
		FString Stored = StoreAndReturnString("RuntimeString");
		FName Named = StoreAndReturnName(n"RuntimeName");
		FText Texted = StoreAndReturnText(FText::FromString("Runtime Text"));
		if (Stored != "RuntimeString_Stored")
		{
			return false;
		}
		if (StoredString != "RuntimeString_Stored")
		{
			return false;
		}
		if (Named != n"RuntimeName")
		{
			return false;
		}
		if (StoredName != n"RuntimeName")
		{
			return false;
		}
		if (Texted.ToString() != "Runtime Text")
		{
			return false;
		}
		return StoredText.ToString() == "Runtime Text";
	}

	// Observe that StoredText starts empty.
	UFUNCTION()
	bool StoredTextStartsEmpty()
	{
		return StoredText.ToString() == "";
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFStringUFunctionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe default-parameter helpers and the empty-string boundary.
	UFUNCTION()
	bool DefaultAndEmptyBoundary()
	{
		FString Defaulted = CallDefaultString();
		FName DefaultName = CallDefaultName();
		FText DefaultText = CallDefaultText();
		FString EmptyStored = StoreAndReturnString("");
		if (Defaulted != "DefaultString_Returned")
		{
			return false;
		}
		if (DefaultName != n"DefaultName")
		{
			return false;
		}
		if (DefaultText.ToString() != "Default Text")
		{
			return false;
		}
		return EmptyStored == "_Stored";
	}
}
/** @end */

/**
 * @begin thread-safe-dispatch-subclass-matrix
 * @summary Function- and class-level BlueprintThreadSafe dispatch. FastReturn is 10, FunctionThreadSafeReturn is 20, ClassThreadSafeReturn is 30, and ClassThreadSafeOptOutReturn is 40. Repeat calls are stable, and.
 */
UCLASS()
class UCoverageUFunctionThreadSafeObject : UObject
{
	// Plain return of 10.
	UFUNCTION()
	int FastReturn()
	{
		return 10;
	}

	// Function-level BlueprintThreadSafe return of 20.
	UFUNCTION(meta=(BlueprintThreadSafe))
	int FunctionThreadSafeReturn()
	{
		return 20;
	}

	// Observe that FastReturn and FunctionThreadSafeReturn stay 10 and 20.
	UFUNCTION()
	bool RepeatCallsAreStable(UCoverageUFunctionThreadSafeClassObject ClassObject)
	{
		if (FastReturn() != 10)
		{
			return false;
		}
		if (FunctionThreadSafeReturn() != 20)
		{
			return false;
		}
		if (ClassObject.ClassThreadSafeReturn() != 30)
		{
			return false;
		}
		if (ClassObject.ClassThreadSafeOptOutReturn() != 40)
		{
			return false;
		}
		return FastReturn() == FastReturn();
	}
}

UCLASS(meta=(BlueprintThreadSafe))
class UCoverageUFunctionThreadSafeClassObject : UObject
{
	// Class-level BlueprintThreadSafe return of 30.
	UFUNCTION()
	int ClassThreadSafeReturn()
	{
		return 30;
	}

	// Class-level opt-out NotBlueprintThreadSafe return of 40.
	UFUNCTION(meta=(NotBlueprintThreadSafe))
	int ClassThreadSafeOptOutReturn()
	{
		return 40;
	}
}
/** @end */

/**
 * @begin u-function
 * @summary A script UFUNCTION reads a script UPROPERTY. GetHealth returns Health, which defaults to 100. Health 0 is the zero boundary, and a second instance stays at 100.
 */
UCLASS()
class ATestActorUFunction : AActor
{
	UPROPERTY()
	int Health = 100;

	// Read the Health property through a UFUNCTION.
	UFUNCTION()
	int GetHealth()
	{
		return Health;
	}

	// Observe the default Health property value.
	UFUNCTION()
	int PropertyDefaultHealth()
	{
		return Health;
	}

	// Observe GetHealth after writing the zero boundary.
	UFUNCTION()
	int ZeroHealthBoundary()
	{
		Health = 0;
		return GetHealth();
	}

	// Observe that writing this instance leaves another at the default.
	UFUNCTION()
	bool HealthIsIndependentAcrossInstances(ATestActorUFunction Other)
	{
		Health = 0;
		if (GetHealth() != 0)
		{
			return false;
		}
		if (Other.GetHealth() != 100)
		{
			return false;
		}
		return Other.Health == 100;
	}
}
/** @end */

/**
 * @begin u-function-all-integer-widths-reflect-and-invoke
 * @summary Every integer width UFUNCTION echo-plus-offset. EchoInt8(41) is 42, EchoInt16(29998) is 30000, EchoInt(39) is 42, EchoInt64(9999999996) is 10000000000, EchoUInt8(250) is 255, EchoUInt16(59994) is 60000.
 */
UCLASS()
class ACoverageIntFunctionWidthsActor : AActor
{
	// Echo an int8 plus 1.
	UFUNCTION()
	int8 EchoInt8(int8 Value)
	{
		return Value + 1;
	}

	// Echo an int16 plus 2.
	UFUNCTION()
	int16 EchoInt16(int16 Value)
	{
		return Value + 2;
	}

	// Echo an int plus 3.
	UFUNCTION()
	int EchoInt(int Value)
	{
		return Value + 3;
	}

	// Echo an int64 plus 4.
	UFUNCTION()
	int64 EchoInt64(int64 Value)
	{
		return Value + 4;
	}

	// Echo a uint8 plus 5.
	UFUNCTION()
	uint8 EchoUInt8(uint8 Value)
	{
		return Value + 5;
	}

	// Echo a uint16 plus 6.
	UFUNCTION()
	uint16 EchoUInt16(uint16 Value)
	{
		return Value + 6;
	}

	// Echo a uint plus 7.
	UFUNCTION()
	uint EchoUInt(uint Value)
	{
		return Value + 7;
	}

	// Echo a uint64 plus 8.
	UFUNCTION()
	uint64 EchoUInt64(uint64 Value)
	{
		return Value + 8;
	}

	// Observe the live integer-width echo matrix.
	UFUNCTION()
	bool IntegerWidthsLiveMatrix()
	{
		if (EchoInt8(41) != 42)
		{
			return false;
		}
		if (EchoInt16(29998) != 30000)
		{
			return false;
		}
		if (EchoInt(39) != 42)
		{
			return false;
		}
		if (EchoInt64(9999999996) != 10000000000)
		{
			return false;
		}
		if (EchoUInt8(250) != 255)
		{
			return false;
		}
		if (EchoUInt16(59994) != 60000)
		{
			return false;
		}
		if (EchoUInt(2999999993) != 3000000000)
		{
			return false;
		}
		return EchoUInt64(11999999999999999992) == 12000000000000000000;
	}

	// Observe zero seeds across representative widths.
	UFUNCTION()
	bool IntegerWidthsZeroEmpty()
	{
		if (EchoInt8(0) != 1)
		{
			return false;
		}
		if (EchoInt(0) != 3)
		{
			return false;
		}
		if (EchoUInt8(0) != 5)
		{
			return false;
		}
		return EchoUInt64(0) == 8;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageIntFunctionWidthsActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe uint8 250 as the near-max boundary.
	UFUNCTION()
	bool Uint8MaxBoundary()
	{
		if (EchoUInt8(250) != 255)
		{
			return false;
		}
		return EchoUInt8(0) == 5;
	}
}
/** @end */

/**
 * @begin u-function-basic-specifiers-and-flags
 * @summary NotBlueprintCallable, BlueprintCallable, BlueprintPure, and CallInEditor+Exec. Value defaults to 7, CallableAdd(3) is 10, PureValue is 7, and EditorExecMethod adds 10. CallableAdd(0) is the empty addend, and a nullptr.
 */
UCLASS()
class ACoverageMetaUFunctionFlagsActor : AActor
{
	UPROPERTY()
	int Value = 7;

	// Hidden increment of Value.
	UFUNCTION(NotBlueprintCallable)
	void BasicMethod()
	{
		Value += 1;
	}

	// Add Input to Value without writing it.
	UFUNCTION(BlueprintCallable, Category = "Coverage|Functions")
	int CallableAdd(int Input)
	{
		return Value + Input;
	}

	// Const getter for Value.
	UFUNCTION(BlueprintPure)
	int PureValue() const
	{
		return Value;
	}

	// CallInEditor Exec method that adds 10 to Value.
	UFUNCTION(CallInEditor, Exec)
	void EditorExecMethod()
	{
		Value += 10;
	}

	// Observe the default Value and CallableAdd(3).
	UFUNCTION()
	bool NominalDefault()
	{
		if (PureValue() != 7)
		{
			return false;
		}
		if (CallableAdd(3) != 10)
		{
			return false;
		}
		return Value == 7;
	}

	// Observe CallableAdd(0) as the empty addend.
	UFUNCTION()
	bool ZeroAddendEmpty()
	{
		if (CallableAdd(0) != Value)
		{
			return false;
		}
		return PureValue() == Value;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageMetaUFunctionFlagsActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe BasicMethod then EditorExecMethod adding 11.
	UFUNCTION()
	bool IncrementBoundary()
	{
		int Before = Value;
		BasicMethod();
		EditorExecMethod();
		if (Value != Before + 11)
		{
			return false;
		}
		return PureValue() == Before + 11;
	}
}
/** @end */

/**
 * @begin u-function-const-array-and-out-paths
 * @summary Const FQuat&in, TArray<FQuat> in/out, and a stored member. ReadConstQuat returns GetAngle, StoreAndReturn writes StoredQuat and returns Inverse, and AcceptQuatArray counts 2. An empty TArray counts 0, a nullptr actor is.
 * @topic Deferred
 */
UCLASS()
class ACoverageFQuatFunctionConstArrayActor : AActor
{
	UPROPERTY()
	FQuat StoredQuat = FQuat::Identity;

	UPROPERTY()
	TArray<FQuat> StoredQuats;

	UPROPERTY()
	FQuat LastArrayProduct = FQuat::Identity;

	UPROPERTY()
	int LastArrayCount = 0;

	// Read the angle of a const FQuat&in.
	UFUNCTION()
	double ReadConstQuat(const FQuat&in Value)
	{
		return Value.GetAngle();
	}

	// Store Value and return its inverse.
	UFUNCTION()
	FQuat StoreAndReturn(FQuat Value)
	{
		StoredQuat = Value;
		return StoredQuat.Inverse();
	}

	// Accept a const TArray<FQuat>&in, product the elements, and return the count.
	UFUNCTION()
	int AcceptQuatArray(const TArray<FQuat>&in Values)
	{
		LastArrayCount = Values.Num();
		LastArrayProduct = FQuat::Identity;
		for (FQuat Value : Values)
		{
			LastArrayProduct *= Value;
		}
		return LastArrayCount;
	}

	// Build a two-element TArray and store it.
	UFUNCTION()
	TArray<FQuat> MakeQuatArray(FQuat First, FQuat Second)
	{
		TArray<FQuat> Result;
		Result.Add(First);
		Result.Add(Second);
		StoredQuats = Result;
		return Result;
	}

	// Fill an &out TArray with Identity and a 90-degree up rotation.
	UFUNCTION()
	void FillOutQuatArray(TArray<FQuat>&out Result)
	{
		Result.Add(FQuat::Identity);
		Result.Add(FQuat(FVector::UpVector, 1.5707963267948966));
		StoredQuats = Result;
	}

	// Observe AcceptQuatArray on an empty array.
	UFUNCTION()
	bool EmptyArrayCount()
	{
		TArray<FQuat> Empty;
		if (AcceptQuatArray(Empty) != 0)
		{
			return false;
		}
		if (LastArrayCount != 0)
		{
			return false;
		}
		return LastArrayProduct.Equals(FQuat::Identity, 0.01);
	}

	// Observe Identity inverse and zero angle.
	UFUNCTION()
	bool IdentityInverseBoundary()
	{
		FQuat Inverse = StoreAndReturn(FQuat::Identity);
		if (!Inverse.Equals(FQuat::Identity, 0.01))
		{
			return false;
		}
		if (!StoredQuat.Equals(FQuat::Identity, 0.01))
		{
			return false;
		}
		return Math::IsNearlyEqual(ReadConstQuat(FQuat::Identity), 0.0);
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageFQuatFunctionConstArrayActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe a two-element make, accept, and fill-out path.
	UFUNCTION()
	bool TwoElementProduct()
	{
		FQuat First = FQuat::Identity;
		FQuat Second = FQuat(FVector::UpVector, 1.5707963267948966);
		TArray<FQuat> Made = MakeQuatArray(First, Second);
		int Count = AcceptQuatArray(Made);
		TArray<FQuat> Filled;
		FillOutQuatArray(Filled);
		if (Count != 2)
		{
			return false;
		}
		if (Made.Num() != 2)
		{
			return false;
		}
		if (Filled.Num() != 2)
		{
			return false;
		}
		return StoredQuats.Num() == 2;
	}
}
/** @end */

/**
 * @begin u-function-display-and-parameter-meta
 * @summary DisplayName, Keywords, ToolTip, AdvancedDisplay, and AutoCreateRefTerm. ApplyMetaValue(Input, Scale, Offset, Label) is Input*Scale + Offset + Label.Len(). An empty label has Len 0, a nullptr actor is the empty handle.
 * @topic Deferred
 */
UCLASS()
class ACoverageMetaUFunctionMetaActor : AActor
{
	// Apply Input*Scale + Offset + Label.Len() with display metadata.
	UFUNCTION(BlueprintCallable, Category = "Coverage|Meta", meta = (
		DisplayName = "Apply Meta Value",
		Keywords = "coverage meta function",
		ToolTip = "Applies metadata",
		ShortToolTip = "Apply meta",
		CompactNodeTitle = "META",
		AdvancedDisplay = "Scale,Offset",
		AutoCreateRefTerm = "Label"))
	int ApplyMetaValue(
		int Input,
		int Scale,
		int Offset,
		const FString&in Label)
	{
		return Input * Scale + Offset + Label.Len();
	}

	// Observe ApplyMetaValue(4, 5, 6, "ab").
	UFUNCTION()
	bool DisplayMetaFourFiveSixAb()
	{
		return ApplyMetaValue(4, 5, 6, "ab") == 28;
	}

	// Observe ApplyMetaValue with an empty label.
	UFUNCTION()
	bool DisplayMetaEmptyLabel()
	{
		return ApplyMetaValue(4, 5, 6, "") == 26;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageMetaUFunctionMetaActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe the zero-scale and zero-input product boundaries.
	UFUNCTION()
	bool DisplayMetaZeroScaleBoundary()
	{
		if (ApplyMetaValue(4, 0, 6, "") != 6)
		{
			return false;
		}
		return ApplyMetaValue(0, 5, 0, "") == 0;
	}
}
/** @end */

/**
 * @begin u-function-parameter-metadata
 * @summary AdvancedDisplay, DefaultToSelf, HidePin, and AutoCreateRefTerm metadata on a UFUNCTION. ConfigureAdvanced generates with those keys; the body is a no-op. An empty call uses a null Target and empty label, and a nullptr.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionParameterActor : AActor
{
	// No-op UFUNCTION carrying AdvancedDisplay, DefaultToSelf, HidePin, and AutoCreateRefTerm.
	UFUNCTION(BlueprintCallable, Category="Coverage|Parameters", meta=(
		AdvancedDisplay="OptionalValue,OptionalLabel",
		DefaultToSelf="Target",
		HidePin="Target",
		AutoCreateRefTerm="OptionalLabel"))
	void ConfigureAdvanced(UObject Target, int RequiredValue, int OptionalValue, const FString&in OptionalLabel)
	{
	}

	// Observe an empty ConfigureAdvanced call.
	UFUNCTION()
	int ConfigureAdvancedEmptyCall()
	{
		ConfigureAdvanced(nullptr, 0, 0, "");
		return 0;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageUFunctionParameterActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe two ConfigureAdvanced calls in sequence.
	UFUNCTION()
	int ConfigureAdvancedRepeatCall()
	{
		ConfigureAdvanced(nullptr, 1, 2, "x");
		ConfigureAdvanced(this, 3, 4, "yz");
		return 1;
	}
}
/** @end */

/**
 * @begin u-function-recursion
 * @summary A const recursive Factorial UFUNCTION. Factorial(5) is 120. Factorial(0) and Factorial(1) are the empty base, a nullptr actor is the empty handle, and Factorial(2) is 2.
 */
UCLASS()
class ACoverageMetaUFunctionRecursionActor : AActor
{
	// Const recursive factorial.
	UFUNCTION(BlueprintCallable)
	int Factorial(int Value) const
	{
		if (Value <= 1)
		{
			return 1;
		}

		return Value * Factorial(Value - 1);
	}

	// Observe Factorial(5).
	UFUNCTION()
	bool FactorialFiveIsOneHundredTwenty()
	{
		return Factorial(5) == 120;
	}

	// Observe the empty base cases Factorial(0) and Factorial(1).
	UFUNCTION()
	bool FactorialEmptyBase()
	{
		if (Factorial(0) != 1)
		{
			return false;
		}
		return Factorial(1) == 1;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageMetaUFunctionRecursionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe the first recursive boundary Factorial(2) and Factorial(3).
	UFUNCTION()
	bool FactorialFirstRecursiveBoundary()
	{
		if (Factorial(2) != 2)
		{
			return false;
		}
		return Factorial(3) == 6;
	}
}
/** @end */

/**
 * @begin u-function-specifier-flag-edges
 * @summary NotBlueprintCallable, AuthorityOnly, Protected, Deprecated, and a const getter. HiddenAction writes StoredValue, AuthorityProtectedAction writes Value+10, and ReadStoredValue returns it. StoredValue defaults to 0, a.
 */
UCLASS()
class ACoverageUFunctionFlagEdgeActor : AActor
{
	UPROPERTY()
	int StoredValue = 0;

	// NotBlueprintCallable action that writes StoredValue.
	UFUNCTION(NotBlueprintCallable)
	void HiddenAction(int Value)
	{
		StoredValue = Value;
	}

	// Authority-only protected deprecated action that writes Value+10.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, BlueprintProtected, meta=(DeprecatedFunction, DeprecationMessage="Use ReplacementAction"))
	void AuthorityProtectedAction(int Value)
	{
		StoredValue = Value + 10;
	}

	// Const getter for StoredValue.
	UFUNCTION(BlueprintCallable)
	int ReadStoredValue() const
	{
		return StoredValue;
	}

	// Observe the default StoredValue of 0.
	UFUNCTION()
	bool EmptyDefaultIsZero()
	{
		if (ReadStoredValue() != 0)
		{
			return false;
		}
		return StoredValue == 0;
	}

	// Observe HiddenAction at the zero write.
	UFUNCTION()
	bool ZeroHiddenWrite()
	{
		HiddenAction(0);
		return ReadStoredValue() == 0;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageUFunctionFlagEdgeActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe HiddenAction(5) then AuthorityProtectedAction(5) writing 15.
	UFUNCTION()
	bool AuthorityBoundary()
	{
		HiddenAction(5);
		if (ReadStoredValue() != 5)
		{
			return false;
		}
		AuthorityProtectedAction(5);
		if (ReadStoredValue() != 15)
		{
			return false;
		}
		return StoredValue == 15;
	}
}
/** @end */

/**
 * @begin u-function-specifiers-and-metadata
 * @summary BlueprintCallable, BlueprintPure, and Exec plus DisplayName metadata. VisibleAction writes StoredValue, ReadStoredValue returns it, and CoverageExecCommand writes 77. StoredValue defaults to 0, a nullptr actor is the.
 */
UCLASS()
class ACoverageUFunctionSpecifiersActor : AActor
{
	UPROPERTY()
	int StoredValue = 0;

	// BlueprintCallable action that writes StoredValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|Functions", CallInEditor, meta=(DisplayName="Visible Action", Keywords="coverage keyword action", ToolTip="Function tooltip text", ShortToolTip="Short function tooltip", CompactNodeTitle="ACT"))
	void VisibleAction(int Value)
	{
		StoredValue = Value;
	}

	// BlueprintPure getter for StoredValue.
	UFUNCTION(BlueprintPure, Category="Coverage|Functions", meta=(DisplayName="Read Stored Value"))
	int ReadStoredValue() const
	{
		return StoredValue;
	}

	// Exec command that writes StoredValue to 77.
	UFUNCTION(Exec, Category="Coverage|Console")
	void CoverageExecCommand()
	{
		StoredValue = 77;
	}

	// Observe the default StoredValue of 0.
	UFUNCTION()
	bool EmptyDefaultIsZero()
	{
		if (ReadStoredValue() != 0)
		{
			return false;
		}
		return StoredValue == 0;
	}

	// Observe VisibleAction at the zero write.
	UFUNCTION()
	bool ZeroWrite()
	{
		VisibleAction(0);
		return ReadStoredValue() == 0;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageUFunctionSpecifiersActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe VisibleAction(11) then CoverageExecCommand writing 77.
	UFUNCTION()
	bool ExecBoundary()
	{
		VisibleAction(11);
		if (ReadStoredValue() != 11)
		{
			return false;
		}
		CoverageExecCommand();
		if (ReadStoredValue() != 77)
		{
			return false;
		}
		return StoredValue == 77;
	}
}
/** @end */

/**
 * @begin u-function-specifiers-metadata-and-const-reflection
 * @summary Specifier metadata plus a const getter and Exec. SetStoredValue writes StoredValue, GetStoredValue and ReadValue return it, and CoverageConsoleCommand writes 77. StoredValue defaults to 5, a nullptr actor is the empty.
 * @topic Deferred
 */
UCLASS()
class ACoverageMacrosFunctionSpecifiersActor : AActor
{
	UPROPERTY()
	int StoredValue = 5;

	// Write StoredValue.
	UFUNCTION()
	void SetStoredValue(int Value)
	{
		StoredValue = Value;
	}

	// Const getter for StoredValue.
	UFUNCTION()
	int GetStoredValue() const
	{
		return StoredValue;
	}

	// Metadata-rich action that writes RequiredValue + OptionalValue + Label.Len(), plus 1 if Target is live.
	UFUNCTION(BlueprintCallable, Category="Coverage|Functions", CallInEditor, meta=(
		DisplayName="Visible Coverage Action",
		Keywords="coverage macro function",
		ToolTip="Full function tooltip",
		ShortToolTip="Short function tooltip",
		CompactNodeTitle="ACT",
		AdvancedDisplay="OptionalValue,OptionalLabel",
		WorldContext="Target",
		DefaultToSelf="Target",
		HidePin="Target",
		AutoCreateRefTerm="OptionalLabel"))
	void VisibleAction(UObject Target, int RequiredValue, int OptionalValue, const FString&in OptionalLabel)
	{
		StoredValue = RequiredValue + OptionalValue + OptionalLabel.Len();
		if (Target != nullptr)
		{
			StoredValue += 1;
		}
	}

	// BlueprintPure getter for StoredValue.
	UFUNCTION(BlueprintPure, Category="Coverage|Functions", meta=(DisplayName="Read Coverage Value"))
	int ReadValue() const
	{
		return StoredValue;
	}

	// Exec command that writes StoredValue to 77.
	UFUNCTION(Exec, Category="Coverage|Console")
	void CoverageConsoleCommand()
	{
		StoredValue = 77;
	}

	// Observe the default StoredValue of 5.
	UFUNCTION()
	bool DefaultFive()
	{
		if (GetStoredValue() != 5)
		{
			return false;
		}
		return ReadValue() == 5;
	}

	// Observe VisibleAction with a null Target and empty label.
	UFUNCTION()
	bool NullTargetEmptyLabel()
	{
		VisibleAction(nullptr, 0, 0, "");
		if (StoredValue != 0)
		{
			return false;
		}
		return ReadValue() == 0;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageMacrosFunctionSpecifiersActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe SetStoredValue(11) then CoverageConsoleCommand writing 77.
	UFUNCTION()
	bool ExecBoundary()
	{
		SetStoredValue(11);
		if (GetStoredValue() != 11)
		{
			return false;
		}
		CoverageConsoleCommand();
		if (StoredValue != 77)
		{
			return false;
		}
		return ReadValue() == 77;
	}
}
/** @end */

/**
 * @begin u-function-world-context-and-pin-meta
 * @summary WorldContext, DefaultToSelf, HidePin, and AdvancedDisplay pin metadata. CoveragePinMetaFunction returns RequiredValue + OptionalValue. A null WorldContext is empty, OptionalValue 0 is the empty optional, and a nullptr.
 */
UCLASS()
class ACoverageMetaPinMetaActor : AActor
{
	// Instance method carrying WorldContext and pin metadata.
	UFUNCTION(BlueprintCallable, meta = (
		WorldContext = "WorldContextObject",
		DefaultToSelf = "WorldContextObject",
		HidePin = "WorldContextObject",
		AdvancedDisplay = "OptionalValue"))
	int CoveragePinMetaFunction(UObject WorldContextObject, int RequiredValue, int OptionalValue)
	{
		return RequiredValue + OptionalValue;
	}

	// Observe CoveragePinMetaFunction(nullptr, 5, 7).
	UFUNCTION()
	bool PinMetaFivePlusSeven()
	{
		return CoveragePinMetaFunction(nullptr, 5, 7) == 12;
	}

	// Observe the zero empty sum.
	UFUNCTION()
	bool PinMetaZeroEmpty()
	{
		return CoveragePinMetaFunction(nullptr, 0, 0) == 0;
	}

	// Observe that a null handle of this class is null.
	UFUNCTION()
	bool NullDefaultIsNull()
	{
		ACoverageMetaPinMetaActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that locals passed into CoveragePinMetaFunction are not written.
	UFUNCTION()
	bool PinMetaCopyIndependence()
	{
		int Required = 5;
		int Optional = 7;
		int Sum = CoveragePinMetaFunction(nullptr, Required, Optional);
		if (Required != 5)
		{
			return false;
		}
		if (Optional != 7)
		{
			return false;
		}
		return Sum == 12;
	}
}
/** @end */

/**
 * @begin u-struct-u-function-parameter-invocation
 * @summary USTRUCT UFUNCTION value, const-ref, out, and inout parameters. Incoming 10 writes LastValue 11/"Incoming_Value". Borrowed 20 writes LastConstRef 22/"Borrowed_Ref". FillStructOut writes 55/"OutValue". MutateStructInout.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FInvokedStructParam
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructUFunctionParamActor : AActor
{
	UPROPERTY()
	FInvokedStructParam LastValue;

	UPROPERTY()
	FInvokedStructParam LastConstRef;

	UPROPERTY()
	FInvokedStructParam LastOut;

	UPROPERTY()
	FInvokedStructParam LastInout;

	// Accept a struct by value and write LastValue as Count+1 / Label+"_Value".
	UFUNCTION(BlueprintCallable)
	void AcceptStructValue(FInvokedStructParam Param)
	{
		LastValue.Count = Param.Count + 1;
		LastValue.Label = Param.Label + "_Value";
	}

	// Accept a const struct &in and write LastConstRef as Count+2 / Label+"_Ref".
	UFUNCTION(BlueprintCallable)
	void AcceptStructConstRef(const FInvokedStructParam&in Param)
	{
		LastConstRef.Count = Param.Count + 2;
		LastConstRef.Label = Param.Label + "_Ref";
	}

	// Fill an &out struct with 55 / "OutValue".
	UFUNCTION(BlueprintCallable)
	void FillStructOut(FInvokedStructParam&out Param)
	{
		Param.Count = 55;
		Param.Label = "OutValue";
		LastOut = Param;
	}

	// Mutate an &inout struct by adding 3 and appending "_Inout".
	UFUNCTION(BlueprintCallable)
	int MutateStructInout(FInvokedStructParam&inout Param)
	{
		Param.Count += 3;
		Param.Label += "_Inout";
		LastInout = Param;
		return Param.Count;
	}

	// Observe the default Count 0 / empty Label of FInvokedStructParam.
	UFUNCTION()
	bool InvokedStructParamEmptyDefault()
	{
		FInvokedStructParam Param;
		if (Param.Count != 0)
		{
			return false;
		}
		return Param.Label == "";
	}

	// Observe AcceptStructValue of Count 10 / "Incoming".
	UFUNCTION()
	bool AcceptStructValueIncoming()
	{
		FInvokedStructParam Param;
		Param.Count = 10;
		Param.Label = "Incoming";
		AcceptStructValue(Param);
		if (LastValue.Count != 11)
		{
			return false;
		}
		return LastValue.Label == "Incoming_Value";
	}

	// Observe that AcceptStructValue does not write the caller's copy.
	UFUNCTION()
	bool AcceptStructValueCopyIndependence()
	{
		FInvokedStructParam First;
		First.Count = 10;
		First.Label = "Incoming";
		FInvokedStructParam Second = First;
		AcceptStructValue(First);
		if (Second.Count != 10)
		{
			return false;
		}
		if (Second.Label != "Incoming")
		{
			return false;
		}
		if (First.Count != 10)
		{
			return false;
		}
		if (LastValue.Count != 11)
		{
			return false;
		}
		return LastValue.Label == "Incoming_Value";
	}

	// Observe AcceptStructConstRef of Count 20 / "Borrowed".
	UFUNCTION()
	bool AcceptStructConstRefBorrowed()
	{
		FInvokedStructParam Param;
		Param.Count = 20;
		Param.Label = "Borrowed";
		AcceptStructConstRef(Param);
		if (LastConstRef.Count != 22)
		{
			return false;
		}
		return LastConstRef.Label == "Borrowed_Ref";
	}

	// Observe FillStructOut writing 55 / "OutValue".
	UFUNCTION()
	bool FillStructOutWritesFiftyFive()
	{
		FInvokedStructParam Param;
		FillStructOut(Param);
		if (Param.Count != 55)
		{
			return false;
		}
		if (Param.Label != "OutValue")
		{
			return false;
		}
		if (LastOut.Count != 55)
		{
			return false;
		}
		return LastOut.Label == "OutValue";
	}

	// Observe MutateStructInout of Count 70 / "Mutable" returning 73.
	UFUNCTION()
	int MutateStructInoutReturnsSeventyThree()
	{
		FInvokedStructParam Param;
		Param.Count = 70;
		Param.Label = "Mutable";
		return MutateStructInout(Param);
	}

	// Observe MutateStructInout fields after Count 70 / "Mutable".
	UFUNCTION()
	bool MutateStructInoutFields()
	{
		FInvokedStructParam Param;
		Param.Count = 70;
		Param.Label = "Mutable";
		int Result = MutateStructInout(Param);
		if (Result != 73)
		{
			return false;
		}
		if (Param.Count != 73)
		{
			return false;
		}
		if (Param.Label != "Mutable_Inout")
		{
			return false;
		}
		if (LastInout.Count != 73)
		{
			return false;
		}
		return LastInout.Label == "Mutable_Inout";
	}

	// Observe MutateStructInout at the zero/empty boundary.
	UFUNCTION()
	bool MutateStructInoutZeroBoundary()
	{
		FInvokedStructParam Param;
		int Result = MutateStructInout(Param);
		if (Result != 3)
		{
			return false;
		}
		if (Param.Count != 3)
		{
			return false;
		}
		return Param.Label == "_Inout";
	}
}
/** @end */

/**
 * @begin u-struct-u-function-return-invocation
 * @summary A USTRUCT UFUNCTION return payload. MakePayload(35, "Payload") writes Count 42, Label "Payload_Returned", and Location (35, 36, 37) into LastReturned. Empty payload defaults are 0 / empty / zero vector. BaseValue 0 /.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FReturnedStructPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;

	UPROPERTY()
	FVector Location;
}

UCLASS()
class ACoverageStructUFunctionReturnActor : AActor
{
	UPROPERTY()
	FReturnedStructPayload LastReturned;

	// Build a payload from BaseValue and Label and store it in LastReturned.
	UFUNCTION(BlueprintCallable)
	FReturnedStructPayload MakePayload(int BaseValue, const FString&in Label)
	{
		FReturnedStructPayload Payload;
		Payload.Count = BaseValue + 7;
		Payload.Label = Label + "_Returned";
		Payload.Location = FVector(BaseValue, BaseValue + 1, BaseValue + 2);
		LastReturned = Payload;
		return Payload;
	}

	// Observe the default FReturnedStructPayload.
	UFUNCTION()
	bool ReturnedStructPayloadEmptyDefault()
	{
		FReturnedStructPayload Payload;
		if (Payload.Count != 0)
		{
			return false;
		}
		if (Payload.Label != "")
		{
			return false;
		}
		if (Payload.Location.X != 0.0)
		{
			return false;
		}
		if (Payload.Location.Y != 0.0)
		{
			return false;
		}
		return Payload.Location.Z == 0.0;
	}

	// Observe MakePayload(35, "Payload").
	UFUNCTION()
	bool MakePayloadThirtyFive()
	{
		FReturnedStructPayload Payload = MakePayload(35, "Payload");
		if (Payload.Count != 42)
		{
			return false;
		}
		if (Payload.Label != "Payload_Returned")
		{
			return false;
		}
		if (Payload.Location.X != 35.0)
		{
			return false;
		}
		if (Payload.Location.Y != 36.0)
		{
			return false;
		}
		if (Payload.Location.Z != 37.0)
		{
			return false;
		}
		if (LastReturned.Count != 42)
		{
			return false;
		}
		return LastReturned.Label == "Payload_Returned";
	}

	// Observe MakePayload(0, "") as the zero boundary.
	UFUNCTION()
	bool MakePayloadZeroBoundary()
	{
		FReturnedStructPayload Payload = MakePayload(0, "");
		if (Payload.Count != 7)
		{
			return false;
		}
		if (Payload.Label != "_Returned")
		{
			return false;
		}
		if (Payload.Location.X != 0.0)
		{
			return false;
		}
		if (Payload.Location.Y != 1.0)
		{
			return false;
		}
		return Payload.Location.Z == 2.0;
	}

	// Observe that mutating a returned payload copy leaves the other copy intact.
	UFUNCTION()
	bool MakePayloadCopyIndependence()
	{
		FReturnedStructPayload First = MakePayload(35, "Payload");
		FReturnedStructPayload Second = First;
		First.Count = 0;
		First.Label = "";
		if (Second.Count != 42)
		{
			return false;
		}
		return Second.Label == "Payload_Returned";
	}
}
/** @end */

/**
 * @begin world-context-metadata-reflects-parameter-name
 * @summary WorldContext metadata names the UObject parameter. ReadWithWorldContext returns Value regardless of the context handle. Value 0 returns 0, and a null context does not change the returned Value.
 */
UCLASS()
class ACoverageUFunctionWorldContextActor : AActor
{
	// Pass Value through while naming WorldContextObject in metadata.
	UFUNCTION(BlueprintCallable, Category="Coverage|WorldContext", meta=(WorldContext="WorldContextObject"))
	int ReadWithWorldContext(UObject WorldContextObject, int Value)
	{
		return Value;
	}

	// Observe that a live context with Value 7 returns 7.
	UFUNCTION()
	int WorldContextPassThrough(UObject WorldContextObject)
	{
		return ReadWithWorldContext(WorldContextObject, 7);
	}

	// Observe the zero boundary with a null context.
	UFUNCTION()
	int WorldContextZeroBoundary()
	{
		return ReadWithWorldContext(nullptr, 0);
	}

	// Observe that a null context does not change the returned Value.
	UFUNCTION()
	bool NullContextDoesNotChangeReturn()
	{
		return ReadWithWorldContext(nullptr, 11) == 11;
	}
}
/** @end */

/**
 * @begin unnamed-parameter
 * @summary An unnamed UFUNCTION parameter is valid. Foo(int) compiles without a parameter name, Foo(0) is the zero boundary, and a default handle is null.
 */
class AUFuncPNoNameActor : AActor
{
	// UFUNCTION whose parameter has a type but no name.
	UFUNCTION()
	void Foo(int)
	{
	}
}

namespace UFunctionTest
{
	// Observe that Foo can be invoked with a named value.
	UFUNCTION()
	int UnnamedParamCallCompletes(AUFuncPNoNameActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.Foo(7);
		return 0;
	}

	// Observe the zero boundary of the unnamed parameter.
	UFUNCTION()
	int UnnamedParamZeroBoundary(AUFuncPNoNameActor Actor)
	{
		if (Actor == nullptr)
		{
			return -1;
		}
		Actor.Foo(0);
		return 0;
	}

	// Observe that a default actor handle is null.
	UFUNCTION()
	int EmptyHandleIsNull()
	{
		AUFuncPNoNameActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */
