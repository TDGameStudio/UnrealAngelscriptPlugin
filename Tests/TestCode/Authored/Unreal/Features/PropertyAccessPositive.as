/**
 * @summary Migrated Features PropertyAccessPositive scenarios (13 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin c-var-get-set-all-types
 * @summary FConsoleVariable get/set for int, float, bool, and string. C++ substitutes unique names for the runner parameters. The named entries ReadWriteInt, ReadWriteFloat, ReadWriteBool, and ReadWriteString are part of the.
 * @topic Deferred
 */
namespace PropertyAccessTest
{
	// Register an int CVar, check its default 5, then write 42.
	UFUNCTION()
	int ReadWriteInt(const FString&in IntName)
	{
		FConsoleVariable Var(IntName, 5, "Coverage int cvar");
		if (Var.GetInt() != 5)
		{
			return 0;
		}
		Var.SetInt(42);
		return Var.GetInt();
	}

	// Register a float CVar, check its default 1.5, then write 3.25.
	UFUNCTION()
	float ReadWriteFloat(const FString&in FloatName)
	{
		FConsoleVariable Var(FloatName, 1.5f, "Coverage float cvar");
		if (Math::Abs(Var.GetFloat() - 1.5f) > 0.001f)
		{
			return 0.0f;
		}
		Var.SetFloat(3.25f);
		return Var.GetFloat();
	}

	// Register a bool CVar, check its default true, then write false.
	UFUNCTION()
	int ReadWriteBool(const FString&in BoolName)
	{
		FConsoleVariable Var(BoolName, true, "Coverage bool cvar");
		if (!Var.GetBool())
		{
			return 0;
		}
		Var.SetBool(false);
		return Var.GetBool() ? 0 : 1;
	}

	// Register a string CVar, check its default, then write UpdatedValue.
	UFUNCTION()
	int ReadWriteString(const FString&in StringName)
	{
		FConsoleVariable Var(StringName, "DefaultValue", "Coverage string cvar");
		if (Var.GetString() != "DefaultValue")
		{
			return 0;
		}
		Var.SetString("UpdatedValue");
		return Var.GetString() == "UpdatedValue" ? 1 : 0;
	}

	// Observe the int read/write path after rejecting an empty name.
	UFUNCTION()
	int ReadWriteIntNominal(const FString&in IntName)
	{
		if (IntName.Len() == 0)
		{
			throw("TS-FEAT-0016 setup: required IntName is empty");
		}
		return ReadWriteInt(IntName);
	}

	// Observe the float read/write path after rejecting an empty name.
	UFUNCTION()
	float ReadWriteFloatNominal(const FString&in FloatName)
	{
		if (FloatName.Len() == 0)
		{
			throw("TS-FEAT-0016 setup: required FloatName is empty");
		}
		return ReadWriteFloat(FloatName);
	}

	// Observe the bool read/write path after rejecting an empty name.
	UFUNCTION()
	int ReadWriteBoolNominal(const FString&in BoolName)
	{
		if (BoolName.Len() == 0)
		{
			throw("TS-FEAT-0016 setup: required BoolName is empty");
		}
		return ReadWriteBool(BoolName);
	}

	// Observe the string read/write path after rejecting an empty name.
	UFUNCTION()
	int ReadWriteStringNominal(const FString&in StringName)
	{
		if (StringName.Len() == 0)
		{
			throw("TS-FEAT-0016 setup: required StringName is empty");
		}
		return ReadWriteString(StringName);
	}

	// Observe the int CVar default before any SetInt.
	UFUNCTION()
	int ReadWriteInt_DefaultFive(const FString&in IntName)
	{
		if (IntName.Len() == 0)
		{
			throw("TS-FEAT-0016 setup: required IntName is empty");
		}
		FConsoleVariable Var(IntName, 5, "Coverage int cvar");
		return Var.GetInt();
	}

	// Observe SetInt(0) as a zero boundary.
	UFUNCTION()
	int ReadWriteInt_ZeroBoundary(const FString&in IntName)
	{
		if (IntName.Len() == 0)
		{
			throw("TS-FEAT-0016 setup: required IntName is empty");
		}
		FConsoleVariable Var(IntName, 0, "Coverage int cvar");
		Var.SetInt(0);
		return Var.GetInt();
	}
}
/** @end */

/**
 * @begin blueprint-getter-remains-callable-without-synthetic-alias
 * @summary Call FetchScore, not a synthetic GetScore. C++ CheckGetterAccess oracle Result==7. The observers cover the default Score and the Score!=7 guard.
 */
#if EDITOR
UCLASS()
class AAutoAccessorGetterScriptActor : AAngelscriptPropertyAccessorCarrier
{
	// WorldStory: FetchScore is the callable getter; a Score other than 7 returns 10.
	UFUNCTION()
	int32 CheckGetterAccess()
	{
		if (Score != 7)
		{
			return 10;
		}

		return FetchScore();
	}

	// Observe the getter path when Score is the carrier default.
	UFUNCTION()
	int GetterAccessNominal()
	{
		return CheckGetterAccess();
	}

	// Observe the default Score field without calling FetchScore.
	UFUNCTION()
	int GetterAccess_DefaultScore()
	{
		return Score;
	}

	// Observe the Score!=7 guard by writing Score to 0.
	UFUNCTION()
	int GetterAccess_WrongScoreBoundary()
	{
		Score = 0;
		return CheckGetterAccess();
	}
}
#endif
/** @end */

/**
 * @begin explicit-methods-compile
 * @summary Explicit GetHealth/SetHealth methods on a script actor. C++ AssertCompiles this WorldStory. Default GetHealth() is 100; Test() writes 5. Observers cover SetHealth(0) and copy independence of two instances.
 * @topic Deferred
 */
class AActorPAExplicit : AActor
{
	private int _Health = 100;

	// WorldStory: GetHealth returns the private health field.
	int GetHealth() const
	{
		return _Health;
	}

	// WorldStory: SetHealth writes the private health field.
	void SetHealth(int Value)
	{
		_Health = Value;
	}

	// WorldStory: Test writes health to 5 through SetHealth.
	void Test()
	{
		SetHealth(5);
		int Current = GetHealth();
	}

	// Observe the default health before Test or SetHealth.
	UFUNCTION()
	int PAExplicit_DefaultHealth()
	{
		return GetHealth();
	}

	// Observe that Test writes health to 5.
	UFUNCTION()
	int PAExplicit_TestWritesFive()
	{
		Test();
		return GetHealth();
	}

	// Observe SetHealth(0) as a zero boundary.
	UFUNCTION()
	int PAExplicit_ZeroBoundary()
	{
		SetHealth(0);
		return GetHealth();
	}

	// Observe that writing this actor leaves another actor at default health.
	UFUNCTION()
	bool PAExplicit_CopyIndependence(AActorPAExplicit Second)
	{
		if (Second is null)
		{
			throw("ExplicitMethodsCompile setup: required Second is null");
		}
		SetHealth(5);
		if (GetHealth() != 5)
		{
			return false;
		}
		return Second.GetHealth() == 100;
	}
}
/** @end */

/**
 * @begin property-accessor-callback-u-function-matrix
 * @summary BlueprintGetter/Setter UFUNCTION matrix on AccessorValue and ReadonlyValue. C++ spawns and checks GetAccessorValue==20; SetAccessorValue(35) then Get==35, SetterCallCount==1, GetReadonlyValue==42 (7+35). Keep.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionAccessorActor : AActor
{
	UPROPERTY(BlueprintReadWrite, BlueprintGetter=GetAccessorValue, BlueprintSetter=SetAccessorValue)
	int AccessorValue = 20;

	UPROPERTY(BlueprintReadOnly, BlueprintGetter=GetReadonlyValue)
	int ReadonlyValue = 7;

	UPROPERTY()
	int SetterCallCount = 0;

	// BlueprintGetter for AccessorValue. Returns the stored accessor integer.
	UFUNCTION(BlueprintPure, Category="Coverage|Accessor")
	int GetAccessorValue() const
	{
		return AccessorValue;
	}

	// BlueprintSetter for AccessorValue. Increments SetterCallCount then stores NewValue.
	UFUNCTION(BlueprintCallable, Category="Coverage|Accessor")
	void SetAccessorValue(int NewValue)
	{
		SetterCallCount += 1;
		AccessorValue = NewValue;
	}

	// BlueprintGetter for ReadonlyValue. Returns ReadonlyValue plus AccessorValue.
	UFUNCTION(BlueprintPure, Category="Coverage|Accessor")
	int GetReadonlyValue() const
	{
		return ReadonlyValue + AccessorValue;
	}

	// Observe the default GetAccessorValue before any setter.
	UFUNCTION()
	int Accessor_DefaultGet()
	{
		return GetAccessorValue();
	}

	// Observe SetAccessorValue(35) then GetAccessorValue.
	UFUNCTION()
	int Accessor_SetThenGet()
	{
		SetAccessorValue(35);
		return GetAccessorValue();
	}

	// Observe SetterCallCount after one SetAccessorValue(35).
	UFUNCTION()
	int Accessor_SetterCallCount()
	{
		SetAccessorValue(35);
		return SetterCallCount;
	}

	// Observe GetReadonlyValue after SetAccessorValue(35): 7+35.
	UFUNCTION()
	int Accessor_ReadonlyAfterSet()
	{
		SetAccessorValue(35);
		return GetReadonlyValue();
	}

	// Observe the default SetterCallCount before any setter.
	UFUNCTION()
	int Accessor_DefaultSetterCount()
	{
		return SetterCallCount;
	}

	// Observe SetAccessorValue(0) as a zero boundary.
	UFUNCTION()
	int Accessor_ZeroBoundary()
	{
		SetAccessorValue(0);
		return GetAccessorValue();
	}

	// Observe the default GetReadonlyValue: 7+20.
	UFUNCTION()
	int Accessor_DefaultReadonly()
	{
		return GetReadonlyValue();
	}
}
/** @end */

/**
 * @begin raw-field-access-compiles-and-runs
 * @summary Raw-field access on the carrier actor. C++ invokes CheckRawFieldAccess; oracle Result==1 (Field 17 then 23, bEnabled true). Observers cover default Field and the bEnabled false return of 20.
 */
#if EDITOR
UCLASS()
class AAutoAccessorRawFieldScriptActor : AAngelscriptPropertyAccessorCarrier
{
	// WorldStory: Field starts at 17, bEnabled must be true, then Field is written to 23.
	UFUNCTION()
	int32 CheckRawFieldAccess()
	{
		if (Field != 17)
		{
			return 10;
		}
		if (!bEnabled)
		{
			return 20;
		}

		Field = 23;
		if (Field != 23)
		{
			return 30;
		}

		return 1;
	}

	// Observe the raw-field path when Field and bEnabled are the carrier defaults.
	UFUNCTION()
	int RawFieldAccessNominal()
	{
		return CheckRawFieldAccess();
	}

	// Observe the default Field without writing it.
	UFUNCTION()
	int RawFieldAccess_DefaultField()
	{
		return Field;
	}

	// Observe the bEnabled false guard.
	UFUNCTION()
	int RawFieldAccess_DisabledBoundary()
	{
		bEnabled = false;
		return CheckRawFieldAccess();
	}
}
#endif
/** @end */

/**
 * @begin t-set-advanced-operations
 * @summary TSet Contains/Remove/Empty on a spawned actor. C++ CompileScriptModule + spawn + BeginPlay, then VerifyByPath: bContainsElement==true, bRemoved20==true, bRemoved40==true, SizeBeforeEmpty==3, SizeAfterEmpty==0. Keep those.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetAdvancedActor : AActor
{
	UPROPERTY()
	TSet<int> TestSet;

	UPROPERTY()
	bool bContainsElement = false;

	UPROPERTY()
	bool bRemoved20 = false;

	UPROPERTY()
	bool bRemoved40 = false;

	UPROPERTY()
	int SizeBeforeEmpty = 0;

	UPROPERTY()
	int SizeAfterEmpty = 0;

	// WorldStory: BeginPlay fills TestSet, then Contains/Remove/Empty write the flags.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Setup test data
		TestSet.Add(10);
		TestSet.Add(20);
		TestSet.Add(30);
		TestSet.Add(40);
		TestSet.Add(50);

		// Test Contains()
		bContainsElement = TestSet.Contains(30);

		// Test Remove()
		bRemoved20 = TestSet.Remove(20);
		bRemoved40 = TestSet.Remove(40);

		// Test Empty()
		SizeBeforeEmpty = TestSet.Num();
		TestSet.Empty();
		SizeAfterEmpty = TestSet.Num();
	}

	// Observe a locally constructed actor: empty set and false/zero flags.
	UFUNCTION()
	bool TSetAdvanced_DefaultEmpty()
	{
		if (bContainsElement)
		{
			return false;
		}
		if (bRemoved20)
		{
			return false;
		}
		if (bRemoved40)
		{
			return false;
		}
		if (SizeBeforeEmpty != 0)
		{
			return false;
		}
		if (SizeAfterEmpty != 0)
		{
			return false;
		}
		return TestSet.Num() == 0;
	}

	// Observe that writing this actor leaves another actor's set empty.
	UFUNCTION()
	bool TSetAdvanced_CopyIndependence(ACoverageTSetAdvancedActor Second)
	{
		if (Second is null)
		{
			throw("TSetAdvancedOperations setup: required Second is null");
		}
		TestSet.Add(10);
		if (TestSet.Num() != 1)
		{
			return false;
		}
		return Second.TestSet.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-array-conversion
 * @summary TSet.Append(TArray) on a spawned actor. C++ compiles, spawns, and checks SetSize==4 and bSetContainsAll==true. Keep UniqueSet / SourceArray / SetSize / bSetContainsAll.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetArrayConversionActor : AActor
{
	UPROPERTY()
	TSet<int> UniqueSet;

	UPROPERTY()
	TArray<int> SourceArray;

	UPROPERTY()
	int SetSize = 0;

	UPROPERTY()
	bool bSetContainsAll = false;

	// WorldStory: BeginPlay appends SourceArray onto UniqueSet, including the duplicate 400.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SourceArray.Add(100);
		SourceArray.Add(200);
		SourceArray.Add(300);
		SourceArray.Add(400);
		SourceArray.Add(400);

		UniqueSet.Append(SourceArray);
		SetSize = UniqueSet.Num();

		// Verify all elements present (order may vary)
		bSetContainsAll =
			UniqueSet.Contains(100) &&
			UniqueSet.Contains(200) &&
			UniqueSet.Contains(300) &&
			UniqueSet.Contains(400);
	}

	// Observe a locally constructed actor: empty containers and false/zero flags.
	UFUNCTION()
	bool TSetArrayAppend_DefaultEmpty()
	{
		if (UniqueSet.Num() != 0)
		{
			return false;
		}
		if (SourceArray.Num() != 0)
		{
			return false;
		}
		if (SetSize != 0)
		{
			return false;
		}
		return bSetContainsAll == false;
	}

	// Observe that appending on this actor leaves another actor empty.
	UFUNCTION()
	bool TSetArrayAppend_CopyIndependence(ACoverageTSetArrayConversionActor Second)
	{
		if (Second is null)
		{
			throw("TSetArrayConversion setup: required Second is null");
		}
		SourceArray.Add(100);
		UniqueSet.Append(SourceArray);
		if (UniqueSet.Num() != 1)
		{
			return false;
		}
		if (Second.UniqueSet.Num() != 0)
		{
			return false;
		}
		return Second.SourceArray.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-as-parameter
 * @summary TSet as const-ref, inout, and return on a spawned actor. After BeginPlay: OriginalSet 3, SumFromConstRef==6, ModifiedSet 5, ReturnedSet 6. Keep OriginalSet / ModifiedSet / ReturnedSet / SumFromConstRef.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetParameterActor : AActor
{
	UPROPERTY()
	TSet<int> OriginalSet;

	UPROPERTY()
	TSet<int> ModifiedSet;

	UPROPERTY()
	TSet<int> ReturnedSet;

	UPROPERTY()
	int SumFromConstRef = 0;

	// Read-only: sum every element of a const-ref TSet.
	int SumSetElements(const TSet<int>&in InSet)
	{
		int Sum = 0;
		for (int Value : InSet)
		{
			Sum += Value;
		}
		return Sum;
	}

	// Mutable ref: Add Value1 and Value2 onto InSet.
	void AddElementsToSet(TSet<int>&inout InSet, int Value1, int Value2)
	{
		InSet.Add(Value1);
		InSet.Add(Value2);
	}

	// Return a TSet of even numbers from 0 through MaxValue.
	TSet<int> CreateEvenNumberSet(int MaxValue)
	{
		TSet<int> Result;
		for (int i = 0; i <= MaxValue; i += 2)
		{
			Result.Add(i);
		}
		return Result;
	}

	/*
	 * WorldStory: BeginPlay fills OriginalSet, sums it, copies and extends ModifiedSet,
	 * then stores CreateEvenNumberSet(10).
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Setup original set
		OriginalSet.Add(1);
		OriginalSet.Add(2);
		OriginalSet.Add(3);

		// Test const ref parameter
		SumFromConstRef = SumSetElements(OriginalSet);

		// Test mutable ref parameter
		ModifiedSet = OriginalSet; // Copy
		AddElementsToSet(ModifiedSet, 4, 5);

		// Test return value
		ReturnedSet = CreateEvenNumberSet(10);
	}

	// Observe a locally constructed actor: empty sets and zero sum.
	UFUNCTION()
	bool TSetParam_DefaultEmpty()
	{
		if (OriginalSet.Num() != 0)
		{
			return false;
		}
		if (ModifiedSet.Num() != 0)
		{
			return false;
		}
		if (ReturnedSet.Num() != 0)
		{
			return false;
		}
		return SumFromConstRef == 0;
	}

	// Observe SumSetElements of an empty set.
	UFUNCTION()
	int TSetParam_EmptySum()
	{
		TSet<int> Empty;
		return SumSetElements(Empty);
	}

	// Observe CreateEvenNumberSet(-1): the loop does not run.
	UFUNCTION()
	int TSetParam_NegativeMaxBoundary()
	{
		TSet<int> Evens = CreateEvenNumberSet(-1);
		return Evens.Num();
	}

	// Observe that mutating this actor's OriginalSet leaves another actor empty.
	UFUNCTION()
	bool TSetParam_CopyIndependence(ACoverageTSetParameterActor Second)
	{
		if (Second is null)
		{
			throw("TSetAsParameter setup: required Second is null");
		}
		OriginalSet.Add(1);
		AddElementsToSet(OriginalSet, 4, 5);
		if (OriginalSet.Num() != 3)
		{
			return false;
		}
		return Second.OriginalSet.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-duplicate-dedupe-remove-reset
 * @summary TSet duplicate / Remove / Reset on a spawned actor. After BeginPlay: SizeAfterDuplicates==2, bContainsBeforeRemove==true, bRemoveExistingReturned==true, bRemoveMissingReturned==false, bContainsAfterRemove==false.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetDuplicateDedupeRemoveResetActor : AActor
{
	UPROPERTY()
	TSet<int> Values;

	UPROPERTY()
	int SizeAfterDuplicates = 0;

	UPROPERTY()
	bool bContainsBeforeRemove = false;

	UPROPERTY()
	bool bRemoveExistingReturned = false;

	UPROPERTY()
	bool bRemoveMissingReturned = true;

	UPROPERTY()
	bool bContainsAfterRemove = true;

	UPROPERTY()
	int SizeAfterRemove = 0;

	UPROPERTY()
	bool bResetClearedSet = false;

	UPROPERTY()
	bool bAddAfterResetWorked = false;

	// WorldStory: BeginPlay adds duplicates, Remove, then Reset, then Add after Reset.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Values.Add(7);
		Values.Add(7);
		Values.Add(11);
		Values.Add(11);

		SizeAfterDuplicates = Values.Num();
		bContainsBeforeRemove = Values.Contains(7) && Values.Contains(11);

		bRemoveExistingReturned = Values.Remove(7);
		bRemoveMissingReturned = Values.Remove(99);
		bContainsAfterRemove = Values.Contains(7);
		SizeAfterRemove = Values.Num();

		Values.Reset();
		bResetClearedSet = Values.Num() == 0 && !Values.Contains(11);

		Values.Add(13);
		bAddAfterResetWorked = Values.Num() == 1 && Values.Contains(13);
	}

	// Observe a locally constructed actor: empty set and the property initializers.
	UFUNCTION()
	bool TSetDedupe_DefaultInitializers()
	{
		if (Values.Num() != 0)
		{
			return false;
		}
		if (SizeAfterDuplicates != 0)
		{
			return false;
		}
		if (bContainsBeforeRemove)
		{
			return false;
		}
		if (bRemoveExistingReturned)
		{
			return false;
		}
		if (!bRemoveMissingReturned)
		{
			return false;
		}
		if (!bContainsAfterRemove)
		{
			return false;
		}
		if (SizeAfterRemove != 0)
		{
			return false;
		}
		if (bResetClearedSet)
		{
			return false;
		}
		return !bAddAfterResetWorked;
	}

	// Observe that writing this actor leaves another actor's set empty.
	UFUNCTION()
	bool TSetDedupe_CopyIndependence(ACoverageTSetDuplicateDedupeRemoveResetActor Second)
	{
		if (Second is null)
		{
			throw("TSetDuplicateDedupeRemoveReset setup: required Second is null");
		}
		Values.Add(7);
		Values.Add(7);
		if (Values.Num() != 1)
		{
			return false;
		}
		return Second.Values.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-element-types
 * @summary TSet of FString/FName/enum/FVector on a spawned actor. After BeginPlay: StringSet 4 + bStringContains, NameSet 4 + bNameContains, EnumSet 3 + bEnumContains, VectorSet 3 + bVectorContains. Keep those VerifyByPath.
 * @topic BeginPlay, Deferred
 */
enum class ETestEnum
{
	Alpha,
	Beta,
	Gamma,
	Delta
}

UCLASS()
class ACoverageTSetElementTypesActor : AActor
{
	UPROPERTY()
	TSet<FString> StringSet;

	UPROPERTY()
	TSet<FName> NameSet;

	UPROPERTY()
	TSet<ETestEnum> EnumSet;

	UPROPERTY()
	TSet<FVector> VectorSet;

	UPROPERTY()
	bool bStringContains = false;

	UPROPERTY()
	bool bNameContains = false;

	UPROPERTY()
	bool bEnumContains = false;

	UPROPERTY()
	bool bVectorContains = false;

	// WorldStory: BeginPlay fills each typed set and records one Contains flag per type.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// FString set
		StringSet.Add("Apple");
		StringSet.Add("Banana");
		StringSet.Add("Cherry");
		StringSet.Add("Date");
		bStringContains = StringSet.Contains("Banana");

		// FName set
		NameSet.Add(n"Red");
		NameSet.Add(n"Green");
		NameSet.Add(n"Blue");
		NameSet.Add(n"Yellow");
		bNameContains = NameSet.Contains(n"Green");

		// Enum set
		EnumSet.Add(ETestEnum::Alpha);
		EnumSet.Add(ETestEnum::Beta);
		EnumSet.Add(ETestEnum::Gamma);
		bEnumContains = EnumSet.Contains(ETestEnum::Beta);

		// FVector set
		VectorSet.Add(FVector(1.0, 0.0, 0.0));
		VectorSet.Add(FVector(0.0, 1.0, 0.0));
		VectorSet.Add(FVector(0.0, 0.0, 1.0));
		bVectorContains = VectorSet.Contains(FVector(0.0, 1.0, 0.0));
	}

	// Observe a locally constructed actor: empty sets and false Contains flags.
	UFUNCTION()
	bool TSetElementTypes_DefaultEmpty()
	{
		if (StringSet.Num() != 0)
		{
			return false;
		}
		if (NameSet.Num() != 0)
		{
			return false;
		}
		if (EnumSet.Num() != 0)
		{
			return false;
		}
		if (VectorSet.Num() != 0)
		{
			return false;
		}
		if (bStringContains)
		{
			return false;
		}
		if (bNameContains)
		{
			return false;
		}
		if (bEnumContains)
		{
			return false;
		}
		return !bVectorContains;
	}

	// Observe that writing this actor leaves another actor's sets empty.
	UFUNCTION()
	bool TSetElementTypes_CopyIndependence(ACoverageTSetElementTypesActor Second)
	{
		if (Second is null)
		{
			throw("TSetElementTypes setup: required Second is null");
		}
		StringSet.Add("Apple");
		NameSet.Add(n"Red");
		if (StringSet.Num() != 1)
		{
			return false;
		}
		if (Second.StringSet.Num() != 0)
		{
			return false;
		}
		if (NameSet.Num() != 1)
		{
			return false;
		}
		return Second.NameSet.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-iteration
 * @summary TSet for-each and explicit iterator on a spawned actor. After BeginPlay: Sum==120, IterationCount==4, MaxValue==45, ExplicitIteratorSum==120, ExplicitIteratorCount==4. Keep those VerifyByPath UPROPERTY names.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetIterationActor : AActor
{
	UPROPERTY()
	TSet<int> TestSet;

	UPROPERTY()
	int Sum = 0;

	UPROPERTY()
	int IterationCount = 0;

	UPROPERTY()
	int MaxValue = 0;

	UPROPERTY()
	int ExplicitIteratorSum = 0;

	UPROPERTY()
	int ExplicitIteratorCount = 0;

	// WorldStory: BeginPlay fills TestSet, then walks it with for-each and Iterator().
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TestSet.Add(15);
		TestSet.Add(25);
		TestSet.Add(35);
		TestSet.Add(45);

		// Test for-each iteration
		for (int Value : TestSet)
		{
			Sum += Value;
			IterationCount++;
			if (Value > MaxValue)
			{
				MaxValue = Value;
			}
		}

		// Test explicit iterator API.
		TSetIterator<int> It = TestSet.Iterator();
		while (It.CanProceed)
		{
			ExplicitIteratorSum += It.Proceed();
			ExplicitIteratorCount++;
		}
	}

	// Observe a locally constructed actor: empty set and zero totals.
	UFUNCTION()
	bool TSetIteration_DefaultEmpty()
	{
		if (Sum != 0)
		{
			return false;
		}
		if (IterationCount != 0)
		{
			return false;
		}
		if (MaxValue != 0)
		{
			return false;
		}
		if (ExplicitIteratorSum != 0)
		{
			return false;
		}
		if (ExplicitIteratorCount != 0)
		{
			return false;
		}
		return TestSet.Num() == 0;
	}

	// Observe that writing this actor leaves another actor's set empty.
	UFUNCTION()
	bool TSetIteration_CopyIndependence(ACoverageTSetIterationActor Second)
	{
		if (Second is null)
		{
			throw("TSetIteration setup: required Second is null");
		}
		TestSet.Add(15);
		if (TestSet.Num() != 1)
		{
			return false;
		}
		return Second.TestSet.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-reset-and-capacity
 * @summary TSet Reset then re-add on a spawned actor. After BeginPlay: SizeBeforeReset==5, SizeAfterReset==0, bReAddSuccess==true. Keep SizeBeforeReset / SizeAfterReset / bReAddSuccess.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetResetCapacityActor : AActor
{
	UPROPERTY()
	TSet<int> TestSet;

	UPROPERTY()
	int SizeBeforeReset = 0;

	UPROPERTY()
	int SizeAfterReset = 0;

	UPROPERTY()
	bool bReAddSuccess = false;

	// WorldStory: BeginPlay fills TestSet, Reset, then re-adds 100 and 200.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Add elements
		TestSet.Add(10);
		TestSet.Add(20);
		TestSet.Add(30);
		TestSet.Add(40);
		TestSet.Add(50);

		SizeBeforeReset = TestSet.Num();

		// Test Reset (clears but may preserve capacity)
		TestSet.Reset();
		SizeAfterReset = TestSet.Num();

		// Verify we can re-add elements after reset
		TestSet.Add(100);
		TestSet.Add(200);
		bReAddSuccess = (TestSet.Num() == 2) && TestSet.Contains(100) && TestSet.Contains(200);
	}

	// Observe a locally constructed actor: empty set and zero/false flags.
	UFUNCTION()
	bool TSetReset_DefaultEmpty()
	{
		if (TestSet.Num() != 0)
		{
			return false;
		}
		if (SizeBeforeReset != 0)
		{
			return false;
		}
		if (SizeAfterReset != 0)
		{
			return false;
		}
		return !bReAddSuccess;
	}

	// Observe that Reset and re-add on this actor leave another actor empty.
	UFUNCTION()
	bool TSetReset_CopyIndependence(ACoverageTSetResetCapacityActor Second)
	{
		if (Second is null)
		{
			throw("TSetResetAndCapacity setup: required Second is null");
		}
		TestSet.Add(10);
		TestSet.Reset();
		TestSet.Add(100);
		if (TestSet.Num() != 1)
		{
			return false;
		}
		return Second.TestSet.Num() == 0;
	}
}
/** @end */

/**
 * @begin t-set-set-operations
 * @summary TSet Append union on a spawned actor. C++ compiles, spawns, and checks UnionResult size 7 containing 1 and 7. Keep UnionResult / SetA / SetB.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTSetSetOperationsActor : AActor
{
	UPROPERTY()
	TSet<int> SetA;

	UPROPERTY()
	TSet<int> SetB;

	UPROPERTY()
	TSet<int> UnionResult;

	// WorldStory: BeginPlay fills SetA and SetB, then Append produces UnionResult.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Setup SetA: {1, 2, 3, 4, 5}
		SetA.Add(1);
		SetA.Add(2);
		SetA.Add(3);
		SetA.Add(4);
		SetA.Add(5);

		// Setup SetB: {3, 4, 5, 6, 7}
		SetB.Add(3);
		SetB.Add(4);
		SetB.Add(5);
		SetB.Add(6);
		SetB.Add(7);

		// Test Append(Set): A plus B = {1, 2, 3, 4, 5, 6, 7}
		UnionResult = SetA;
		UnionResult.Append(SetB);
	}

	// Observe a locally constructed actor: all three sets empty.
	UFUNCTION()
	bool TSetUnion_DefaultEmpty()
	{
		if (SetA.Num() != 0)
		{
			return false;
		}
		if (SetB.Num() != 0)
		{
			return false;
		}
		return UnionResult.Num() == 0;
	}

	// Observe that writing this actor's SetA leaves another actor empty.
	UFUNCTION()
	bool TSetUnion_CopyIndependence(ACoverageTSetSetOperationsActor Second)
	{
		if (Second is null)
		{
			throw("TSetSetOperations setup: required Second is null");
		}
		SetA.Add(1);
		UnionResult = SetA;
		if (UnionResult.Num() != 1)
		{
			return false;
		}
		if (Second.SetA.Num() != 0)
		{
			return false;
		}
		return Second.UnionResult.Num() == 0;
	}
}
/** @end */
