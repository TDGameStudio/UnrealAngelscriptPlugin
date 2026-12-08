/**
 * @version v1
 * @summary Reflection fixture suite part 4 split from Reflection.as.
 * @topic Unreal
 * @topic Reflection
 */
/**
 * @begin int-struct-deep-nested-property-paths
 * @summary A three-level chain of nested USTRUCTs carrying integers, so reflection must walk Root.Middle.Inner to reach the deepest properties.
 * @topic Reflection
 */
/**
 * The innermost struct of the nested chain.
 *
 * @Covers Syntax.EdgeCases
 * @Inputs none
 * @Return a declared inner struct with two widths
 */
USTRUCT()
struct FCoverageIntPropertyDeepInner
{
	UPROPERTY()
	int8 Int8Value = 7;

	UPROPERTY()
	uint64 UInt64Value = 999999999;
}

/**
 * The middle struct embedding the inner one.
 *
 * @Covers Syntax.EdgeCases
 * @Inputs none
 * @Return a declared middle struct embedding Inner
 */
USTRUCT()
struct FCoverageIntPropertyDeepMiddle
{
	UPROPERTY()
	FCoverageIntPropertyDeepInner Inner;

	UPROPERTY()
	int16 Int16Value = 777;
}

/**
 * The root struct embedding the middle one.
 *
 * @Covers Syntax.EdgeCases
 * @Inputs none
 * @Return a declared root struct embedding Middle
 */
USTRUCT()
struct FCoverageIntPropertyDeepRoot
{
	UPROPERTY()
	FCoverageIntPropertyDeepMiddle Middle;

	UPROPERTY()
	int IntValue = 12345;
}

UCLASS()
class ACoverageIntStructDeepPathsActor : AActor
{
	UPROPERTY()
	FCoverageIntPropertyDeepRoot Root;

	/**
	 * Observe that the deepest defaults are readable through the chain.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all four nested defaults match
	 */
	UFUNCTION()
	bool IntStructDeepPathsNominal()
	{
		if (Root.Middle.Inner.Int8Value != 7)
		{
			return false;
		}

		if (Root.Middle.Inner.UInt64Value != 999999999)
		{
			return false;
		}

		if (Root.Middle.Int16Value != 777)
		{
			return false;
		}

		return Root.IntValue == 12345;
	}

	/**
	 * Observe that mutating a copied inner struct leaves the chain intact.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a copy of the innermost struct
	 * @Return true when the original keeps 7 and the copy holds 0
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool IntStructDeepPathsCopyIndependence()
	{
		FCoverageIntPropertyDeepInner Copy = Root.Middle.Inner;
		Copy.Int8Value = 0;

		if (Root.Middle.Inner.Int8Value != 7)
		{
			return false;
		}

		return Copy.Int8Value == 0;
	}
}
/** @end */
/**
 * @begin int-struct-nested-property-widths
 * @summary A USTRUCT nested inside an actor, holding all eight int widths with non-trivial defaults that reflection must preserve.
 * @topic Reflection
 */
/**
 * The nested struct holding every int width.
 *
 * @Covers Syntax.EdgeCases
 * @Inputs none
 * @Return a declared struct with eight defaulted widths
 */
USTRUCT()
struct FCoverageIntNestedWidths
{
	UPROPERTY()
	int8 Int8Value = -12;

	UPROPERTY()
	int16 Int16Value = -1234;

	UPROPERTY()
	int IntValue = 123456;

	UPROPERTY()
	int64 Int64Value = -9000000000;

	UPROPERTY()
	uint8 UInt8Value = 250;

	UPROPERTY()
	uint16 UInt16Value = 60000;

	UPROPERTY()
	uint UIntValue = 3000000000;

	UPROPERTY()
	uint64 UInt64Value = 12000000000000000000;
}

UCLASS()
class ACoverageIntStructNestedWidthsActor : AActor
{
	UPROPERTY()
	FCoverageIntNestedWidths Stats;

	/**
	 * Observe that all eight nested defaults are readable without BeginPlay.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all eight nested defaults match
	 */
	UFUNCTION()
	bool IntStructNestedWidthsNominal()
	{
		if (Stats.Int8Value != -12)
		{
			return false;
		}

		if (Stats.Int16Value != -1234)
		{
			return false;
		}

		if (Stats.IntValue != 123456)
		{
			return false;
		}

		if (Stats.Int64Value != -9000000000)
		{
			return false;
		}

		if (Stats.UInt8Value != 250)
		{
			return false;
		}

		if (Stats.UInt16Value != 60000)
		{
			return false;
		}

		if (Stats.UIntValue != 3000000000)
		{
			return false;
		}

		return Stats.UInt64Value == 12000000000000000000;
	}

	/**
	 * Observe that mutating a copy leaves the nested original intact.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a copy of the Stats struct
	 * @Return true when the original keeps 123456 and the copy holds 0
	 * @Boundary copy independence
	 */
	UFUNCTION()
	bool IntStructNestedWidthsCopyIndependence()
	{
		FCoverageIntNestedWidths Copy = Stats;
		Copy.IntValue = 0;

		if (Stats.IntValue != 123456)
		{
			return false;
		}

		return Copy.IntValue == 0;
	}
}
/** @end */
/**
 * @begin mixed-container-parameters
 * @summary One function receiving all three container kinds by const reference, plus a converter from TSet to TArray. The recorded result is the sum of all three element counts.
 * @topic Reflection
 */
UCLASS()
class ACoverageContainerParamMixedActor : AActor
{
	UPROPERTY()
	int ResultSize;

	/**
	 * Sums the element counts of all three container kinds.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs one array, one map and one set
	 * @Return the sum of all three counts
	 * @Param Arr the array parameter
	 * @Param Map the map parameter
	 * @Param Set the set parameter
	 */
	int ProcessMultipleContainers(
		const TArray<int>& Arr,
		const TMap<int, FString>& Map,
		const TSet<int>& Set)
	{
		UKismetSystemLibrary::PrintString("=== ProcessMultipleContainers ===", true, true, FLinearColor::LucBlue, 2.0f);
		UKismetSystemLibrary::PrintString("Array size: " + Arr.Num(), true, true, FLinearColor::LucBlue, 2.0f);
		UKismetSystemLibrary::PrintString("Map size: " + Map.Num(), true, true, FLinearColor::LucBlue, 2.0f);
		UKismetSystemLibrary::PrintString("Set size: " + Set.Num(), true, true, FLinearColor::LucBlue, 2.0f);
		return Arr.Num() + Map.Num() + Set.Num();
	}

	/**
	 * Converts a set's elements into an array.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the set to convert
	 * @Return an array holding every set element
	 * @Param InputSet the set to convert
	 */
	TArray<int> SetToArray(const TSet<int>& InputSet)
	{
		UKismetSystemLibrary::PrintString("=== SetToArray ===", true, true, FLinearColor::LucBlue, 2.0f);
		TArray<int> Result;
		for (int Val : InputSet)
		{
			Result.Add(Val);
		}
		UKismetSystemLibrary::PrintString("Converted " + InputSet.Num() + " elements to array", true, true, FLinearColor::LucBlue, 2.0f);
		return Result;
	}

	/**
	 * Exercises both helpers with populated containers.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; ResultSize records the summed counts
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UKismetSystemLibrary::PrintString("=== Mixed Container Parameters Test ===", true, true, FLinearColor::LucBlue, 2.0f);

		TArray<int> MyArray;
		MyArray.Add(1);
		MyArray.Add(2);

		TMap<int, FString> MyMap;
		MyMap.Add(1, "One");
		MyMap.Add(2, "Two");
		MyMap.Add(3, "Three");

		TSet<int> MySet;
		MySet.Add(10);
		MySet.Add(20);

		ResultSize = ProcessMultipleContainers(MyArray, MyMap, MySet);

		// Test conversion
		TSet<int> ConvertSet;
		ConvertSet.Add(100);
		ConvertSet.Add(200);
		TArray<int> ConvertedArray = SetToArray(ConvertSet);
		UKismetSystemLibrary::PrintString("Converted array size: " + ConvertedArray.Num(), true, true, FLinearColor::LucBlue, 2.0f);
	}

	/**
	 * Observe that a locally constructed actor leaves the result unset.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when ResultSize is 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool MixedContainersDefaultEmpty()
	{
		return ResultSize == 0;
	}

	/**
	 * Observe the summed counts after BeginPlay.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then ResultSize
	 * @Return true when the result is 7
	 */
	UFUNCTION()
	bool MixedContainersNominal()
	{
		BeginPlay();
		return ResultSize == 7;
	}

	/**
	 * Observe the empty-container boundary.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs three empty containers and the converter
	 * @Return true when the sum is 0 and the converted array is empty
	 * @Boundary empty containers
	 */
	UFUNCTION()
	bool MixedContainersEmptyBoundary()
	{
		TArray<int> EmptyArr;
		TMap<int, FString> EmptyMap;
		TSet<int> EmptySet;
		TArray<int> Converted = SetToArray(EmptySet);

		if (ProcessMultipleContainers(EmptyArr, EmptyMap, EmptySet) != 0)
		{
			return false;
		}

		return Converted.Num() == 0;
	}
}
/** @end */
/**
 * @begin property-defaults-compile
 * @summary CDO default overrides: a `default` statement replacing an inline initializer, and another filling a Tags array. The CDO values must survive into fresh instances and stay independent across them.
 * @topic Reflection
 */
UCLASS()
class UCompilerDefaultsCarrier : UObject
{
	UPROPERTY()
	int Score = 7;

	UPROPERTY()
	TArray<FName> Tags;

	/**
	 * Overrides the inline initializer with 21 and fills the CDO Tags array with one entry.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the CDO Score becomes 21 and CDO Tags gain n"Alpha"
	 */
	UCompilerDefaultsCarrier()
	{
		Score = 21;
		Tags.Add(FName("Alpha"));
	}

	/**
	 * Observe the CDO default overrides.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed carrier
	 * @Return true when Score is 21 and Tags holds Alpha
	 */
	UFUNCTION()
	bool PropertyDefaultsNominal()
	{
		if (Score != 21)
		{
			return false;
		}

		if (!Tags.Contains(FName("Alpha")))
		{
			return false;
		}

		return Tags.Num() >= 1;
	}

	/**
	 * Observe that instances do not share the defaults.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this carrier mutated, compared against a second carrier
	 * @Return true when the mutation is local and the other keeps defaults
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool PropertyDefaultsSecondInstanceIndependent()
	{
		UCompilerDefaultsCarrier Second =
			Cast<UCompilerDefaultsCarrier>(
				NewObject(GetTransientPackage(), UCompilerDefaultsCarrier::StaticClass(), FName("CompilerDefaultsCarrierSecond")));
		if (Second == nullptr)
		{
			throw("Test_PropertyDefaultsCompile setup: NewObject returned null");
		}

		Score = 0;
		Tags.Empty();

		if (Score != 0)
		{
			return false;
		}

		if (Tags.Num() != 0)
		{
			return false;
		}

		if (Second.Score != 21)
		{
			return false;
		}

		return Second.Tags.Contains(FName("Alpha"));
	}
}
/** @end */
/**
 * @begin u-class-property-defaults
 * @summary A UCLASS carrying a UPROPERTY with an explicit zero initializer. The property must start at zero, accept writes, and stay independent across instances.
 * @topic Reflection
 */
UCLASS()
class AClassUCLASSActor : AActor
{
	UPROPERTY()
	int X = 0;

	/**
	 * Observe the initialized property default.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return the X value
	 */
	UFUNCTION()
	int UClassPropertyDefaultValue()
	{
		return X;
	}

	/**
	 * Observe that a write lands on the property.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs X set to 1
	 * @Return the X value
	 */
	UFUNCTION()
	int UClassPropertyWriteBoundary()
	{
		X = 1;
		return X;
	}

	/**
	 * Observe that writing this actor leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this actor written to, compared against a second actor
	 * @Return true when this actor holds 7 and the other holds 0
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool UClassPropertyIsIndependentAcrossInstances()
	{
		AClassUCLASSActor Other;
		X = 7;
		Other.X = 0;

		if (X != 7)
		{
			return false;
		}

		return Other.X == 0;
	}

	/**
	 * Observe that an unset handle is null.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs an unset AClassUCLASSActor handle
	 * @Return 1 when the handle is null, otherwise 0
	 * @Boundary default null
	 */
	UFUNCTION()
	int UClassActorDefaultsToNull()
	{
		AClassUCLASSActor Unset;
		if (Unset == nullptr)
		{
			return 1;
		}
		return 0;
	}
}
/** @end */
/**
 * @begin vector4-int-point-int-vector-reflection
 * @summary FVector4, FIntPoint and FIntVector under reflection: scalar UPROPERTY defaults beside TArrays of each type, filled during BeginPlay.
 * @topic Reflection
 */
UCLASS()
class ACoverageMathVector4IntStructActor : AActor
{
	UPROPERTY()
	FVector4 Vector4Value = FVector4(1, 2, 3, 4);

	UPROPERTY()
	FIntPoint IntPointValue = FIntPoint(5, 6);

	UPROPERTY()
	FIntVector IntVectorValue = FIntVector(7, 8, 9);

	UPROPERTY()
	TArray<FVector4> Vector4Array;

	UPROPERTY()
	TArray<FIntPoint> IntPointArray;

	UPROPERTY()
	TArray<FIntVector> IntVectorArray;

	/**
	 * Adds one element to each array.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all three arrays gain one element
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Vector4Array.Add(FVector4(10, 11, 12, 13));
		IntPointArray.Add(FIntPoint(14, 15));
		IntVectorArray.Add(FIntVector(16, 17, 18));
	}

	/**
	 * Observe that a locally constructed actor leaves the arrays empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all three arrays report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool Vector4IntStructDefaultEmptyArrays()
	{
		if (Vector4Array.Num() != 0)
		{
			return false;
		}

		if (IntPointArray.Num() != 0)
		{
			return false;
		}

		return IntVectorArray.Num() == 0;
	}

	/**
	 * Observe the scalar struct defaults.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all sampled components match
	 */
	UFUNCTION()
	bool Vector4IntStructNominalDefaults()
	{
		if (!FMath::IsNearlyEqual(Vector4Value.X, 1.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(Vector4Value.W, 4.0))
		{
			return false;
		}

		if (IntPointValue.X != 5)
		{
			return false;
		}

		if (IntPointValue.Y != 6)
		{
			return false;
		}

		return IntVectorValue.X == 7;
	}

	/**
	 * Observe the array contents after BeginPlay.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then the three arrays
	 * @Return true when each array holds its element
	 */
	UFUNCTION()
	bool Vector4IntStructAfterBeginPlay()
	{
		BeginPlay();

		if (Vector4Array.Num() != 1)
		{
			return false;
		}

		if (IntPointArray[0].X != 14)
		{
			return false;
		}

		return IntVectorArray[0].X == 16;
	}
}
/** @end */
/**
 * @begin container-reference-return
 * @summary A member TArray returned by reference. Writing through the returned reference must reach the member itself, which BeginPlay verifies by adding through the reference and then reading the member's size and first element.
 * @topic Reflection
 */
UCLASS()
class ACoverageContainerReferenceReturnActor : AActor
{
	UPROPERTY()
	TArray<int> Values;

	UPROPERTY()
	int RefSize = 0;

	UPROPERTY()
	int FirstValue = 0;

	/**
	 * Returns the member array by reference so callers can mutate it.
	 *
	 * @Covers Syntax.Reference
	 * @Inputs the member TArray Values
	 * @Return a mutable reference to Values
	 */
	TArray<int>& GetValuesRef()
	{
		return Values;
	}

	/**
	 * Populates the array, then adds once more through the returned reference.
	 *
	 * @Covers Syntax.Reference
	 * @Inputs none
	 * @Return nothing; RefSize and FirstValue record the result
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Values.Add(10);
		Values.Add(20);

		TArray<int>& Ref = GetValuesRef();
		Ref.Add(30);

		RefSize = Values.Num();
		FirstValue = Ref[0];
	}

	/**
	 * Observe the state of a locally constructed actor before BeginPlay.
	 *
	 * @Kind Observe
	 * @Covers Syntax.Reference
	 * @Inputs a locally constructed actor
	 * @Return true when the array is empty and both counters are zero
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool ContainerReferenceDefaultsToEmpty()
	{
		if (RefSize != 0)
		{
			return false;
		}

		if (FirstValue != 0)
		{
			return false;
		}

		return Values.Num() == 0;
	}
}
/** @end */
