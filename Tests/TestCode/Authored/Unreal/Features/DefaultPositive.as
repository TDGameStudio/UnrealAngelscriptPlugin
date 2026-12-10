/**
 * @summary Migrated Features DefaultPositive scenarios (22 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin function-defaults-and-class-like-compile
 * @summary Function defaults plus class-like UFUNCTION signatures. Entry() uses both defaults on SumWithDefault and returns 42. The carrier echoes a plain UClass, a TSubclassOf, and a TSoftClassPtr, including the null and empty.
 * @topic Deferred
 */
UCLASS()
class UCompilerFunctionCarrier : UObject
{
	// Echoes a plain UClass value.
	UFUNCTION()
	UClass EchoPlainClass(UClass Value)
	{
		return Value;
	}

	// Echoes a TSubclassOf value.
	UFUNCTION()
	TSubclassOf<AActor> EchoActorClass(TSubclassOf<AActor> Value)
	{
		return Value;
	}

	// Echoes a TSoftClassPtr value.
	UFUNCTION()
	TSoftClassPtr<AActor> EchoSoftActorClass(TSoftClassPtr<AActor> Value)
	{
		return Value;
	}
}

namespace DefaultTest
{
	// Sums two ints whose defaults are both 21.
	int SumWithDefault(int Value = 21, int Extra = 21)
	{
		return Value + Extra;
	}

	// Calls SumWithDefault with both defaults omitted.
	int Entry()
	{
		return SumWithDefault();
	}

	// Observe that Entry() honours both defaults.
	UFUNCTION()
	int EntryDefaultSum()
	{
		return Entry();
	}

	// Observe the zero boundary of both addends.
	UFUNCTION()
	int SumWithDefaultZeroBoundary()
	{
		return SumWithDefault(0, 0);
	}

	// Observe that supplying only the first argument keeps the second default.
	UFUNCTION()
	int SumWithDefaultOneExplicitKeepsSecondDefault()
	{
		return SumWithDefault(21);
	}

	// Observe that echoing a null UClass stays null.
	UFUNCTION()
	UClass EchoPlainClassNull(UCompilerFunctionCarrier Carrier)
	{
		if (Carrier == nullptr)
		{
			throw("FunctionDefaultsAndClassLikeCompile setup: required UCompilerFunctionCarrier is null");
		}
		return Carrier.EchoPlainClass(nullptr);
	}

	// Observe that echoing an empty TSubclassOf stays empty.
	UFUNCTION()
	TSubclassOf<AActor> EchoActorClassEmpty(UCompilerFunctionCarrier Carrier)
	{
		if (Carrier == nullptr)
		{
			throw("FunctionDefaultsAndClassLikeCompile setup: required UCompilerFunctionCarrier is null");
		}
		TSubclassOf<AActor> Empty;
		return Carrier.EchoActorClass(Empty);
	}

	// Observe that echoing an empty TSoftClassPtr stays empty.
	UFUNCTION()
	TSoftClassPtr<AActor> EchoSoftActorClassEmpty(UCompilerFunctionCarrier Carrier)
	{
		if (Carrier == nullptr)
		{
			throw("FunctionDefaultsAndClassLikeCompile setup: required UCompilerFunctionCarrier is null");
		}
		TSoftClassPtr<AActor> Empty;
		return Carrier.EchoSoftActorClass(Empty);
	}
}
/** @end */

/**
 * @begin param-default-bool
 * @summary A bool parameter default. Foo stays void as in C++. Calling Foo() uses true; calling Foo(false) overrides the default. Neither call writes the caller local.
 */
namespace DefaultTest
{
	// A void function whose bool parameter defaults to true.
	void Foo(bool bEnable = true)
	{
	}

	// Observe that calling Foo() with the default leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultLeavesZero()
	{
		int Marker = 0;
		Foo();
		return Marker;
	}

	// Observe that an explicit false override leaves a non-zero local unchanged.
	UFUNCTION()
	int FalseBoundaryLeavesLocal()
	{
		int Marker = 7;
		Foo(false);
		return Marker;
	}
}
/** @end */

/**
 * @begin param-default-call-with-and-without
 * @summary Calling a defaulted parameter both omitted and supplied. Test() calls Foo() then Foo(10). Foo(0) is the zero-override boundary. Keep Foo and Test.
 */
namespace DefaultTest
{
	// A void function whose int parameter defaults to 5.
	void Foo(int X = 5)
	{
	}

	// Calls Foo once with the default and once with an explicit 10.
	void Test()
	{
		Foo();
		Foo(10);
	}

	// Observe that Test() leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultAndExplicitLeavesZero()
	{
		int Marker = 0;
		Test();
		return Marker;
	}

	// Observe that an explicit zero override leaves a non-zero local unchanged.
	UFUNCTION()
	int ZeroBoundaryLeavesLocal()
	{
		int Marker = 7;
		Foo(0);
		return Marker;
	}
}
/** @end */

/**
 * @begin param-default-float
 * @summary A float parameter default. Foo stays void as in C++. Calling Foo() uses 1.0f; calling Foo(0.0f) overrides the default. Neither call writes the caller local.
 */
namespace DefaultTest
{
	// A void function whose float parameter defaults to 1.0f.
	void Foo(float X = 1.0f)
	{
	}

	// Observe that calling Foo() with the default leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultLeavesZero()
	{
		int Marker = 0;
		Foo();
		return Marker;
	}

	// Observe that an explicit zero override leaves a non-zero local unchanged.
	UFUNCTION()
	int ZeroBoundaryLeavesLocal()
	{
		int Marker = 7;
		Foo(0.0f);
		return Marker;
	}
}
/** @end */

/**
 * @begin param-default-int
 * @summary An int parameter default. Foo stays void as in C++. Calling Foo() uses 5; calling Foo(0) overrides the default. Neither call writes the caller local.
 */
namespace DefaultTest
{
	// A void function whose int parameter defaults to 5.
	void Foo(int X = 5)
	{
	}

	// Observe that calling Foo() with the default leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultLeavesZero()
	{
		int Marker = 0;
		Foo();
		return Marker;
	}

	// Observe that an explicit zero override leaves a non-zero local unchanged.
	UFUNCTION()
	int ZeroBoundaryLeavesLocal()
	{
		int Marker = 7;
		Foo(0);
		return Marker;
	}
}
/** @end */

/**
 * @begin param-default-multiple
 * @summary Multiple parameter defaults on one function. Foo stays void as in C++. Calling Foo() uses every default; calling Foo(0, 0.0f, true) overrides all three. Neither call writes the caller local.
 */
namespace DefaultTest
{
	// A void function with int, float, and bool defaults.
	void Foo(int X = 1, float Y = 2.0f, bool bZ = false)
	{
	}

	// Observe that calling Foo() with every default leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultLeavesZero()
	{
		int Marker = 0;
		Foo();
		return Marker;
	}

	// Observe that an explicit mix of boundary values leaves a non-zero local unchanged.
	UFUNCTION()
	int BoundaryMixLeavesLocal()
	{
		int Marker = 7;
		Foo(0, 0.0f, true);
		return Marker;
	}
}
/** @end */

/**
 * @begin param-default-string
 * @summary An FString parameter default. Foo stays void as in C++. Calling Foo() uses "Default"; calling Foo("") overrides with the empty string. Neither call writes the caller local.
 */
namespace DefaultTest
{
	// A void function whose FString parameter defaults to "Default".
	void Foo(FString Name = "Default")
	{
	}

	// Observe that calling Foo() with the default leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultLeavesZero()
	{
		int Marker = 0;
		Foo();
		return Marker;
	}

	// Observe that an explicit empty override leaves a non-zero local unchanged.
	UFUNCTION()
	int EmptyBoundaryLeavesLocal()
	{
		int Marker = 7;
		Foo("");
		return Marker;
	}
}
/** @end */

/**
 * @begin param-default-type-mismatch
 * @summary A string default on an int parameter currently compiles: C++ wraps the AssertFailsToCompile in #if 0 (#as-engine-behavior: structural-validation-absent). Foo stays void. Calling Foo() and Foo(0) complete without writing.
 * @topic Deferred
 */
namespace DefaultTest
{
	// A void function whose int parameter currently accepts a string default.
	void Foo(int X = "hello")
	{
	}

	// Observe that calling Foo() with the string default leaves a zero local unchanged.
	UFUNCTION()
	int CallDefaultLeavesZero()
	{
		int Marker = 0;
		Foo();
		return Marker;
	}

	// Observe that an explicit zero override leaves a non-zero local unchanged.
	UFUNCTION()
	int ZeroBoundaryLeavesLocal()
	{
		int Marker = 7;
		Foo(0);
		return Marker;
	}
}
/** @end */

/**
 * @begin default-bool-property
 * @summary A default statement overrides a bool UPROPERTY initializer. The CDO value is false after `default bEnabled = false`, even though the inline initializer is true. Instances stay independent.
 * @topic Deferred
 */
class AAttrBoolActor : AActor
{
	UPROPERTY()
	bool bEnabled = true;

	default bEnabled = false;

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AAttrBoolActor Actor;
		return Actor == nullptr;
	}

	// Observe that the default statement wins over the inline initializer.
	UFUNCTION()
	bool DefaultFalse()
	{
		return !bEnabled;
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(AAttrBoolActor Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultBoolProperty setup: required Second is null");
		}
		bEnabled = true;
		return !Second.bEnabled;
	}
}
/** @end */

/**
 * @begin default-inherited-set-replicates
 * @summary A default statement calling inherited SetReplicates(true) on a pawn. The pawn reports GetIsReplicated() true. Two spawned handles remain distinct.
 * @topic Deferred
 */
class AMyPawn : APawn
{
	// Marks the pawn replicated on the CDO.
	default SetReplicates(true);

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AMyPawn Pawn;
		return Pawn == nullptr;
	}

	// Observe that the inherited default call marked the pawn replicated.
	UFUNCTION()
	bool SetReplicatesTrue()
	{
		return GetIsReplicated();
	}

	// Observe that two spawned handles remain distinct.
	UFUNCTION()
	bool TwoHandlesIndependent(AMyPawn Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultInheritedSetReplicates setup: required Second is null");
		}
		return this != Second;
	}
}
/** @end */

/**
 * @begin default-int-property
 * @summary A default statement overrides an int UPROPERTY initializer. The CDO value is 100 after `default Health = 100`, even though the inline initializer is 0. Instances stay independent.
 * @topic Deferred
 */
class AAttrIntActor : AActor
{
	UPROPERTY()
	int Health = 0;

	default Health = 100;

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AAttrIntActor Actor;
		return Actor == nullptr;
	}

	// Observe that the default statement wins over the inline initializer.
	UFUNCTION()
	int DefaultHundred()
	{
		return Health;
	}

	// Observe the zero boundary of Health.
	UFUNCTION()
	int ZeroBoundary()
	{
		Health = 0;
		return Health;
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(AAttrIntActor Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultIntProperty setup: required Second is null");
		}
		Health = 0;
		return Second.Health == 100;
	}
}
/** @end */

/**
 * @begin default-multiple-properties
 * @summary Multiple default statements on one class. X becomes 10 and Y becomes 20, overriding both inline zeros. Instances stay independent.
 * @topic Deferred
 */
class AAttrMultiActor : AActor
{
	UPROPERTY()
	int X = 0;

	UPROPERTY()
	int Y = 0;

	default X = 10;
	default Y = 20;

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AAttrMultiActor Actor;
		return Actor == nullptr;
	}

	// Observe the default assigned to X.
	UFUNCTION()
	int DefaultX()
	{
		return X;
	}

	// Observe the default assigned to Y.
	UFUNCTION()
	int DefaultY()
	{
		return Y;
	}

	// Observe the zero boundary of both properties.
	UFUNCTION()
	bool ZeroBoundary()
	{
		X = 0;
		Y = 0;
		if (X != 0)
		{
			return false;
		}
		return Y == 0;
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(AAttrMultiActor Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultMultipleProperties setup: required Second is null");
		}
		X = 0;
		Y = 0;
		if (Second.X != 10)
		{
			return false;
		}
		return Second.Y == 20;
	}
}
/** @end */

/**
 * @begin default-replicated-property
 * @summary A default statement on a Replicated bool. The CDO value is true after `default bReplicates = true`, even though the inline initializer is false. Instances stay independent.
 * @topic Deferred
 */
class AAttrRepActor : AActor
{
	UPROPERTY(Replicated)
	bool bReplicates = false;

	default bReplicates = true;

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AAttrRepActor Actor;
		return Actor == nullptr;
	}

	// Observe that the default statement sets the replicated flag.
	UFUNCTION()
	bool DefaultTrue()
	{
		return bReplicates;
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(AAttrRepActor Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultReplicatedProperty setup: required Second is null");
		}
		bReplicates = false;
		return Second.bReplicates;
	}
}
/** @end */

/**
 * @begin defaults-and-helper-function
 * @summary Actor default statements plus a helper UFUNCTION. The CDO sets replicates, adds a FunctionalActor tag, and a 0.25 tick interval. Health is 125, DisplayName is "FunctionalActor", and GetHealthValue() returns Health. Keep.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ATestActorDefaultsAndHelperFunction : AActor
{
	UPROPERTY()
	int Health = 125;

	UPROPERTY()
	FString DisplayName = "FunctionalActor";

	UPROPERTY()
	bool bBeginPlayTriggered = false;

	// Marks the actor replicated on the CDO.
	default SetReplicates(true);
	default Tags.Add(n"FunctionalActor");
	default PrimaryActorTick.TickInterval = 0.25;

	// WorldStory: BeginPlay records that the actor entered play.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bBeginPlayTriggered = true;
	}

	// Returns the Health UPROPERTY.
	UFUNCTION()
	int GetHealthValue()
	{
		return Health;
	}

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ATestActorDefaultsAndHelperFunction Actor;
		return Actor == nullptr;
	}

	// Observe that the helper returns the default Health.
	UFUNCTION()
	int GetHealthValueNominal()
	{
		return GetHealthValue();
	}

	// Observe the zero boundary of Health through the helper.
	UFUNCTION()
	int HealthZeroBoundary()
	{
		Health = 0;
		return GetHealthValue();
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(ATestActorDefaultsAndHelperFunction Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultsAndHelperFunction setup: required Second is null");
		}
		Health = 0;
		DisplayName = "";
		if (Second.Health != 125)
		{
			return false;
		}
		return Second.DisplayName == "FunctionalActor";
	}
}
/** @end */

/**
 * @begin defaults-only-from-default-statement
 * @summary A method marked `defaults` may be called from a default statement. The CDO Value becomes 7 after `default Value = BuildDefaultValue()`. Instances stay independent.
 * @topic Deferred
 */
UCLASS()
class UDefaultsOnlyOkTarget : UObject
{
	UPROPERTY()
	int Value = 0;

	// A defaults-only helper that writes Value to 7 and returns it.
	int BuildDefaultValue() defaults
	{
		Value = 7;
		return Value;
	}

	default Value = BuildDefaultValue();

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UDefaultsOnlyOkTarget Target;
		return Target == nullptr;
	}

	// Observe that the default statement applied the helper result.
	UFUNCTION()
	int ValueAfterDefault()
	{
		return Value;
	}

	// Observe that writing this object leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(UDefaultsOnlyOkTarget Second)
	{
		if (Second == nullptr)
		{
			throw("DefaultsOnlyFromDefaultStatement setup: required Second is null");
		}
		Value = 0;
		return Second.Value == 7;
	}
}
/** @end */

/**
 * @begin default-without-value
 * @summary A valueless default statement currently compiles: C++ wraps the AssertFailsToCompile in #if 0 (#as-engine-behavior: structural-validation-absent). X stays at its inline 0. Keep X.
 * @topic Deferred
 */
class AAttrNoValActor : AActor
{
	UPROPERTY()
	int X = 0;

	default X;

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AAttrNoValActor Actor;
		return Actor == nullptr;
	}

	// Observe that X stays at the inline zero.
	UFUNCTION()
	int XStaysZero()
	{
		return X;
	}

	// Observe that a write of 1 lands and can be restored.
	UFUNCTION()
	int WriteBoundary()
	{
		int Saved = X;
		X = 1;
		int After = X;
		X = Saved;
		return After;
	}
}
/** @end */

/**
 * @begin duplicate-default
 * @summary Duplicate default assignments currently compile: C++ wraps the AssertFailsToCompile in #if 0 (#as-engine-behavior: structural-validation-absent). The last default wins, so X is 10. Keep X. Instances stay independent.
 * @topic Deferred
 */
class AAttrDupActor : AActor
{
	UPROPERTY()
	int X = 0;

	default X = 5;
	default X = 10;

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		AAttrDupActor Actor;
		return Actor == nullptr;
	}

	// Observe that the last default assignment wins.
	UFUNCTION()
	int LastDefaultWins()
	{
		return X;
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(AAttrDupActor Second)
	{
		if (Second == nullptr)
		{
			throw("DuplicateDefault setup: required Second is null");
		}
		X = 0;
		return Second.X == 10;
	}
}
/** @end */

/**
 * @begin reflected-defaults-and-function
 * @summary A UObject whose reflected defaults plus a helper UFUNCTION are observed. Counter starts at 9, ObjectLabel at "FunctionalObject", and ComputeMarker() returns Counter + 5. Keep Counter and ObjectLabel.
 * @topic Deferred
 */
UCLASS()
class UObjectReflectedDefaultsAndFunction : UObject
{
	UPROPERTY()
	int Counter = 9;

	UPROPERTY()
	FString ObjectLabel = "FunctionalObject";

	// Returns Counter plus 5.
	UFUNCTION()
	int ComputeMarker()
	{
		return Counter + 5;
	}

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UObjectReflectedDefaultsAndFunction Obj;
		return Obj == nullptr;
	}

	// Observe that the helper uses the default Counter.
	UFUNCTION()
	int ComputeMarkerNominal()
	{
		return ComputeMarker();
	}

	// Observe the zero boundary of Counter through the helper.
	UFUNCTION()
	int ComputeMarkerZeroBoundary()
	{
		Counter = 0;
		return ComputeMarker();
	}

	// Observe the empty-string boundary of ObjectLabel.
	UFUNCTION()
	FString EmptyLabelBoundary()
	{
		ObjectLabel = "";
		return ObjectLabel;
	}

	// Observe that writing this object leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(UObjectReflectedDefaultsAndFunction Second)
	{
		if (Second == nullptr)
		{
			throw("ReflectedDefaultsAndFunction setup: required Second is null");
		}
		Counter = 0;
		ObjectLabel = "";
		if (Second.Counter != 9)
		{
			return false;
		}
		return Second.ObjectLabel == "FunctionalObject";
	}
}
/** @end */

/**
 * @begin u-class-default-object-and-instance-state-independence
 * @summary A UObject CDO whose Counter is 12 and Label is "Seed". Fresh instances carry those defaults and stay independent of each other. Keep Counter/Label.
 * @topic Deferred
 */
UCLASS(BlueprintType)
class UCoverageUClassDefaultObjectProbe : UObject
{
	UPROPERTY()
	int Counter = 12;

	UPROPERTY()
	FString Label = "Seed";

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UCoverageUClassDefaultObjectProbe Obj;
		return Obj == nullptr;
	}

	// Observe the CDO Counter default.
	UFUNCTION()
	int CounterNominal()
	{
		return Counter;
	}

	// Observe the CDO Label default.
	UFUNCTION()
	FString LabelNominal()
	{
		return Label;
	}

	// Observe that writing this object leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(UCoverageUClassDefaultObjectProbe Second)
	{
		if (Second == nullptr)
		{
			throw("UClassDefaultObjectAndInstanceStateIndependence setup: required Second is null");
		}
		Counter = 0;
		Label = "";
		if (Second.Counter != 12)
		{
			return false;
		}
		return Second.Label == "Seed";
	}
}
/** @end */

/**
 * @begin u-class-default-value-and-cdo-matrix
 * @summary Inherited default statements, CDO zeros, and BeginPlay copies. The leaf actor overrides Health, Label, SpawnOffset, tags, and container defaults, then copies them into Runtime* UPROPERTYs from BeginPlay. Keep every.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageUClassPropertyDefaultBaseActor : AActor
{
	default Tags.Add(n"BaseDefaultTag");

	UPROPERTY()
	int Health = 100;

	UPROPERTY()
	FString Label = "BaseLabel";

	UPROPERTY()
	FName StateName = n"BaseState";

	UPROPERTY()
	FVector SpawnOffset = FVector(1, 2, 3);

	UPROPERTY()
	TArray<FName> DefaultNames;

	UPROPERTY()
	TSet<FName> DefaultFlags;

	UPROPERTY()
	TMap<FName, int> DefaultScores;

	default DefaultNames.Add(n"BaseName");
	default DefaultFlags.Add(n"BaseFlag");
	default DefaultScores.Add(n"BaseScore", 101);
}

UCLASS()
class ACoverageUClassPropertyDefaultLeafActor : ACoverageUClassPropertyDefaultBaseActor
{
	default Health = 250;
	default Label = "LeafLabel";
	default SpawnOffset = FVector(4, 5, 6);
	default Tags.Add(n"LeafDefaultTag");
	default DefaultNames.Add(n"LeafName");
	default DefaultFlags.Add(n"LeafFlag");
	default DefaultScores.Add(n"LeafScore", 202);

	// Marks the leaf actor replicated on the CDO.
	default SetReplicates(true);

	UPROPERTY()
	int DefaultIntZero;

	UPROPERTY()
	bool bDefaultBoolFalse;

	UPROPERTY()
	FString DefaultStringEmpty;

	UPROPERTY()
	FName DefaultNameNone;

	UPROPERTY()
	FVector DefaultVectorZero;

	UPROPERTY()
	UObject DefaultObjectNull;

	UPROPERTY()
	TArray<int> EmptyDefaultNumbers;

	UPROPERTY()
	TSet<FName> EmptyDefaultNames;

	UPROPERTY()
	TMap<FName, int> EmptyDefaultScores;

	UPROPERTY()
	TSubclassOf<AActor> NativeActorClass = AActor::StaticClass();

	UPROPERTY()
	TSubclassOf<ACoverageUClassPropertyDefaultBaseActor> ScriptActorClass = ACoverageUClassPropertyDefaultBaseActor::StaticClass();

	UPROPERTY()
	int RuntimeHealth = 0;

	UPROPERTY()
	FString RuntimeLabel;

	UPROPERTY()
	FName RuntimeStateName;

	UPROPERTY()
	FVector RuntimeSpawnOffset;

	UPROPERTY()
	int RuntimeNameCount = 0;

	UPROPERTY()
	int RuntimeFlagCount = 0;

	UPROPERTY()
	int RuntimeBaseScore = 0;

	UPROPERTY()
	int RuntimeLeafScore = 0;

	UPROPERTY()
	bool bRuntimeHasBaseName = false;

	UPROPERTY()
	bool bRuntimeHasLeafName = false;

	UPROPERTY()
	bool bRuntimeHasBaseFlag = false;

	UPROPERTY()
	bool bRuntimeHasLeafFlag = false;

	UPROPERTY()
	int RuntimeTagCount = 0;

	UPROPERTY()
	bool bRuntimeHasBaseDefaultTag = false;

	UPROPERTY()
	bool bRuntimeHasLeafDefaultTag = false;

	// WorldStory: copies CDO defaults into Runtime* UPROPERTYs.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RuntimeHealth = Health;
		RuntimeLabel = Label;
		RuntimeStateName = StateName;
		RuntimeSpawnOffset = SpawnOffset;
		RuntimeNameCount = DefaultNames.Num();
		RuntimeFlagCount = DefaultFlags.Num();
		DefaultScores.Find(n"BaseScore", RuntimeBaseScore);
		DefaultScores.Find(n"LeafScore", RuntimeLeafScore);
		bRuntimeHasBaseName = DefaultNames.Contains(n"BaseName");
		bRuntimeHasLeafName = DefaultNames.Contains(n"LeafName");
		bRuntimeHasBaseFlag = DefaultFlags.Contains(n"BaseFlag");
		bRuntimeHasLeafFlag = DefaultFlags.Contains(n"LeafFlag");
		RuntimeTagCount = Tags.Num();
		bRuntimeHasBaseDefaultTag = Tags.Contains(n"BaseDefaultTag");
		bRuntimeHasLeafDefaultTag = Tags.Contains(n"LeafDefaultTag");
	}

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		ACoverageUClassPropertyDefaultLeafActor Actor;
		return Actor == nullptr;
	}

	// Observe that an uninitialized int UPROPERTY stays 0.
	UFUNCTION()
	int DefaultIntZeroReadsZero()
	{
		return DefaultIntZero;
	}

	// Observe empty/false/null CDO defaults on the leaf actor.
	UFUNCTION()
	bool EmptyContainersAndNulls()
	{
		if (bDefaultBoolFalse)
		{
			return false;
		}
		if (!DefaultStringEmpty.IsEmpty())
		{
			return false;
		}
		if (DefaultNameNone != NAME_None)
		{
			return false;
		}
		if (!DefaultVectorZero.Equals(FVector::ZeroVector))
		{
			return false;
		}
		if (DefaultObjectNull != nullptr)
		{
			return false;
		}
		if (EmptyDefaultNumbers.Num() != 0)
		{
			return false;
		}
		if (EmptyDefaultNames.Num() != 0)
		{
			return false;
		}
		return EmptyDefaultScores.Num() == 0;
	}

	// Observe that writing this actor leaves another untouched.
	UFUNCTION()
	bool CopyIndependent(ACoverageUClassPropertyDefaultLeafActor Second)
	{
		if (Second == nullptr)
		{
			throw("UClassDefaultValueAndCDOMatrix setup: required Second is null");
		}
		int Saved = Second.RuntimeHealth;
		RuntimeHealth = 0;
		RuntimeLabel = "";
		return Second.RuntimeHealth == Saved;
	}
}
/** @end */

/**
 * @begin u-function-specifier-defaults-and-out-parameters
 * @summary Int UFUNCTION specifiers, a defaulted parameter, and &out edges. CallableAdd, PureDouble, DefaultInt, and SplitOut keep their names. DefaultInt() uses 10; SplitOut writes A = Input + 1 and B = Input + 2.
 * @topic Deferred
 */
UCLASS()
class ACoverageIntFunctionEdgesActor : AActor
{
	// Adds two ints as a BlueprintCallable.
	UFUNCTION(BlueprintCallable, Category = "Coverage|Int")
	int CallableAdd(int A, int B)
	{
		return A + B;
	}

	// Doubles an int as a const BlueprintPure.
	UFUNCTION(BlueprintPure, Category = "Coverage|Int")
	int PureDouble(int Value) const
	{
		return Value * 2;
	}

	// Scales a defaulted int: Value * 4 + 2, defaulting to 10.
	UFUNCTION()
	int DefaultInt(int Value = 10)
	{
		return Value * 4 + 2;
	}

	// Writes Input + 1 and Input + 2 through two &out ints.
	UFUNCTION()
	void SplitOut(int Input, int&out A, int&out B)
	{
		A = Input + 1;
		B = Input + 2;
	}

	// Observe CallableAdd at the C++ oracle inputs.
	UFUNCTION()
	int CallableAddNominal()
	{
		return CallableAdd(20, 22);
	}

	// Observe CallableAdd at zeros.
	UFUNCTION()
	int CallableAddZeros()
	{
		return CallableAdd(0, 0);
	}

	// Observe PureDouble at the C++ oracle input.
	UFUNCTION()
	int PureDoubleNominal()
	{
		return PureDouble(21);
	}

	// Observe DefaultInt with an explicit 10 matching the default.
	UFUNCTION()
	int DefaultIntExplicitTen()
	{
		return DefaultInt(10);
	}

	// Observe DefaultInt with the default omitted.
	UFUNCTION()
	int DefaultIntOmittedDefault()
	{
		return DefaultInt();
	}

	// Observe DefaultInt at the zero boundary.
	UFUNCTION()
	int DefaultIntZeroBoundary()
	{
		return DefaultInt(0);
	}

	// Observe SplitOut A at the C++ oracle input.
	UFUNCTION()
	int SplitOutNominalA()
	{
		int A = 0;
		int B = 0;
		SplitOut(40, A, B);
		return A;
	}

	// Observe SplitOut B at the C++ oracle input.
	UFUNCTION()
	int SplitOutNominalB()
	{
		int A = 0;
		int B = 0;
		SplitOut(40, A, B);
		return B;
	}

	// Observe SplitOut A at the zero boundary.
	UFUNCTION()
	int SplitOutZeroBoundaryA()
	{
		int A = 0;
		int B = 0;
		SplitOut(0, A, B);
		return A;
	}
}
/** @end */

/**
 * @begin unsafe-during-construction-ordinary-call
 * @summary An ordinary UFUNCTION may call a method marked `unsafe_during_construction`. C++ CompileSafetyScript expects this module to compile. Entry() returns 7. Keep Value and Entry.
 */
UCLASS()
class UUnsafeOrdinaryTarget : UObject
{
	UPROPERTY()
	int Value = 0;

	// A method that is unsafe during construction but legal from an ordinary UFUNCTION.
	int UnsafeValue() unsafe_during_construction
	{
		return 7;
	}

	// Calls the unsafe method from an ordinary UFUNCTION.
	UFUNCTION()
	int Entry()
	{
		return UnsafeValue();
	}

	// Observe that an unset handle of this class is null.
	UFUNCTION()
	bool EmptyDefaultIsNull()
	{
		UUnsafeOrdinaryTarget Target;
		return Target == nullptr;
	}

	// Observe that Value stays at its inline zero.
	UFUNCTION()
	int ValueDefaultZero()
	{
		return Value;
	}

	// Observe that Entry() returns the unsafe method's result.
	UFUNCTION()
	int EntryNominal()
	{
		return Entry();
	}

	// Observe that calling UnsafeValue directly also returns 7.
	UFUNCTION()
	int UnsafeValueDirect()
	{
		return UnsafeValue();
	}
}
/** @end */
