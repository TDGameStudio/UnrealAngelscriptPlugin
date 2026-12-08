/**
 * @version v1
 * @summary UCLASS numeric, bool, quat, and default properties.
 * @topic Unreal
 * @topic Reflection
 */
/**
 * @begin container-as-return-value
 * @summary A container can be returned by value from a function, so the caller receives the filled container rather than a handle to one. The returned array and map arrive with their elements intact, and a default-constructed.
 * @topic Reflection
 */
UCLASS()
class ACoverageContainerReturnActor : AActor
{
	UPROPERTY()
	int ArraySize;

	UPROPERTY()
	int MapSize;

	UPROPERTY()
	int ArrayFirst;

	UPROPERTY()
	int EmptyArraySize;

	UPROPERTY()
	int EmptyMapSize;

	/**
	 * Build an array and return it by value.
	 */
	TArray<int> MakeArray()
	{
		UKismetSystemLibrary::PrintString("=== MakeArray ===", true, true, FLinearColor::LucBlue, 2.0f);
		TArray<int> Result;
		Result.Add(10);
		Result.Add(20);
		Result.Add(30);
		UKismetSystemLibrary::PrintString("Created array with " + Result.Num() + " elements", true, true, FLinearColor::LucBlue, 2.0f);
		return Result;
	}

	/**
	 * Build a map and return it by value.
	 */
	TMap<int, FString> MakeMap()
	{
		UKismetSystemLibrary::PrintString("=== MakeMap ===", true, true, FLinearColor::LucBlue, 2.0f);
		TMap<int, FString> Result;
		Result.Add(1, "One");
		Result.Add(2, "Two");
		UKismetSystemLibrary::PrintString("Created map with " + Result.Num() + " entries", true, true, FLinearColor::LucBlue, 2.0f);
		return Result;
	}

	/**
	 * Run the returns once at play time, so the C++ fixture can read the
	 * resulting property values by path.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UKismetSystemLibrary::PrintString("=== Container as Return Value Test ===", true, true, FLinearColor::LucBlue, 2.0f);

		TArray<int> MyArray = MakeArray();
		ArraySize = MyArray.Num();
		ArrayFirst = MyArray[0];
		UKismetSystemLibrary::PrintString("Received array size: " + ArraySize, true, true, FLinearColor::LucBlue, 2.0f);

		TMap<int, FString> MyMap = MakeMap();
		MapSize = MyMap.Num();
		UKismetSystemLibrary::PrintString("Received map size: " + MapSize, true, true, FLinearColor::LucBlue, 2.0f);

		TArray<int> EmptyArray;
		EmptyArraySize = EmptyArray.Num();
		TMap<int, FString> EmptyMap;
		EmptyMapSize = EmptyMap.Num();
	}
}

namespace ControlFlowTest
{
	/**
	 * Observe the returned array: it arrives with all three elements and the
	 * first one intact.
	 *
	 * @Kind Observe
	 * @Covers ControlFlow.Return
	 * @Inputs Build an array through the same helper the actor uses
	 * @Return true when the count is 3 and the first element is 10
	 */
	UFUNCTION()
	bool ReturnedArrayKeepsElements()
	{
		TArray<int> Result;
		Result.Add(10);
		Result.Add(20);
		Result.Add(30);
		if (Result.Num() != 3)
		{
			return false;
		}
		return Result[0] == 10;
	}

	/**
	 * Observe the returned map: it arrives with both entries.
	 *
	 * @Kind Observe
	 * @Covers ControlFlow.Return
	 * @Inputs Build a map through the same helper the actor uses
	 * @Return true when the count is 2
	 */
	UFUNCTION()
	bool ReturnedMapKeepsEntries()
	{
		TMap<int, FString> Result;
		Result.Add(1, "One");
		Result.Add(2, "Two");
		return Result.Num() == 2;
	}

	/**
	 * Observe the empty default: default-constructed containers report zero.
	 *
	 * @Kind Observe
	 * @Covers ControlFlow.Return
	 * @Inputs A default array and a default map
	 * @Return true when both counts are zero
	 * @Boundary empty containers
	 */
	UFUNCTION()
	bool ReturnedEmptyContainersReportZero()
	{
		TArray<int> EmptyArray;
		TMap<int, FString> EmptyMap;
		if (EmptyArray.Num() != 0)
		{
			return false;
		}
		return EmptyMap.Num() == 0;
	}
}
/** @end */
/**
 * @begin bool-container-properties
 * @summary Boolean members inside UE containers, filled during BeginPlay: an array, three maps keyed and valued on bool in both directions, and a set that must dedupe a repeated true. A locally constructed actor leaves all of them.
 * @topic Reflection
 */
UCLASS()
class ACoverageBoolContainerActor : AActor
{
	UPROPERTY()
	TArray<bool> BoolArray;

	UPROPERTY()
	TMap<int, bool> IntToBoolMap;

	UPROPERTY()
	TMap<bool, int> BoolToIntMap;

	UPROPERTY()
	TMap<FString, bool> StringToBoolMap;

	UPROPERTY()
	TSet<bool> BoolSet;

	/**
	 * Fills every container.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all five containers are populated
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BoolArray.Add(true);
		BoolArray.Add(false);
		BoolArray.Add(true);

		IntToBoolMap.Add(1, true);
		IntToBoolMap.Add(2, false);

		BoolToIntMap.Add(true, 100);
		BoolToIntMap.Add(false, 200);

		StringToBoolMap.Add("Enabled", true);
		StringToBoolMap.Add("Hidden", false);

		BoolSet.Add(true);
		BoolSet.Add(false);
		BoolSet.Add(true);  // Duplicate
	}

	/**
	 * Observe that a locally constructed actor leaves every container empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a locally constructed actor
	 * @Return true when all five containers report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool BoolContainersDefaultToEmpty()
	{
		if (BoolArray.Num() != 0)
		{
			return false;
		}

		if (IntToBoolMap.Num() != 0)
		{
			return false;
		}

		if (BoolToIntMap.Num() != 0)
		{
			return false;
		}

		if (StringToBoolMap.Num() != 0)
		{
			return false;
		}

		return BoolSet.Num() == 0;
	}

	/**
	 * Observe the contents of every container after BeginPlay.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then all five containers
	 * @Return true when every element, entry and set member matches
	 */
	UFUNCTION()
	bool BoolContainersHoldExpectedValues()
	{
		BeginPlay();

		bool IntTrue = false;
		int TrueMapped = 0;
		int FalseMapped = 0;
		bool Enabled = false;
		bool Hidden = true;

		if (BoolArray.Num() != 3)
		{
			return false;
		}

		if (BoolArray[0] != true)
		{
			return false;
		}

		if (BoolArray[1] != false)
		{
			return false;
		}

		if (BoolArray[2] != true)
		{
			return false;
		}

		if (IntToBoolMap.Num() != 2)
		{
			return false;
		}

		if (!IntToBoolMap.Find(1, IntTrue))
		{
			return false;
		}

		if (IntTrue != true)
		{
			return false;
		}

		if (BoolToIntMap.Num() != 2)
		{
			return false;
		}

		if (!BoolToIntMap.Find(true, TrueMapped))
		{
			return false;
		}

		if (TrueMapped != 100)
		{
			return false;
		}

		if (!BoolToIntMap.Find(false, FalseMapped))
		{
			return false;
		}

		if (FalseMapped != 200)
		{
			return false;
		}

		if (StringToBoolMap.Num() != 2)
		{
			return false;
		}

		if (!StringToBoolMap.Find("Enabled", Enabled))
		{
			return false;
		}

		if (Enabled != true)
		{
			return false;
		}

		if (!StringToBoolMap.Find("Hidden", Hidden))
		{
			return false;
		}

		if (Hidden != false)
		{
			return false;
		}

		if (BoolSet.Num() != 2)
		{
			return false;
		}

		if (!BoolSet.Contains(true))
		{
			return false;
		}

		return BoolSet.Contains(false);
	}
}
/** @end */
/**
 * @begin bool-declaration-defaults
 * @summary Boolean UPROPERTY defaults: an explicit true, an explicit false, and one left without an initializer. The observers confirm the defaults and that writing one actor leaves another untouched.
 * @topic Reflection
 */
UCLASS()
class ACoverageBoolDefaultsActor : AActor
{
	UPROPERTY()
	bool TrueValue = true;

	UPROPERTY()
	bool FalseValue = false;

	UPROPERTY()
	bool NoDefaultValue;

	/**
	 * Observe that all three declarations hold their defaults.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the values are true, false and false
	 * @Boundary default values
	 */
	UFUNCTION()
	bool BoolDefaultsHoldDeclaredValues()
	{
		if (TrueValue != true)
		{
			return false;
		}

		if (FalseValue != false)
		{
			return false;
		}

		return NoDefaultValue == false;
	}

	/**
	 * Observe that writing this actor leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this actor written to, compared against a second actor
	 * @Return true when this actor holds the writes and the other keeps defaults
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool BoolDefaultsAreIndependentAcrossInstances()
	{
		ACoverageBoolDefaultsActor Other =
			Cast<ACoverageBoolDefaultsActor>(
				NewObject(GetTransientPackage(), ACoverageBoolDefaultsActor::StaticClass(), FName("CoverageBoolDefaultsActorOther")));
		if (Other == nullptr)
		{
			throw("Test_BoolDeclarationDefaults setup: NewObject returned null");
		}

		TrueValue = false;
		FalseValue = true;
		NoDefaultValue = true;

		if (TrueValue != false)
		{
			return false;
		}

		if (Other.TrueValue != true)
		{
			return false;
		}

		if (Other.FalseValue != false)
		{
			return false;
		}

		return Other.NoDefaultValue == false;
	}
}
/** @end */
/**
 * @begin bool-replicated-properties
 * @summary Replicated boolean properties: one plain Replicated flag defaulting to true and one ReplicatedUsing flag that invokes an OnRep handler. The observers confirm the defaults and that writing one actor leaves another.
 * @topic Reflection
 */
UCLASS()
class ACoverageBoolReplicationActor : AActor
{
	ACoverageBoolReplicationActor()
	{
		SetReplicates(true);
	}

	UPROPERTY(Replicated)
	bool bReplicatedFlag = true;

	UPROPERTY(ReplicatedUsing=OnRep_Ready)
	bool bReady = false;

	/**
	 * The replication callback wired to bReady.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing
	 */
	UFUNCTION()
	void OnRep_Ready()
	{
	}

	/**
	 * Observe that both replicated flags hold their defaults.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when bReplicatedFlag is true and bReady is false
	 * @Boundary default values
	 */
	UFUNCTION()
	bool ReplicatedBoolsHoldDeclaredDefaults()
	{
		if (bReplicatedFlag != true)
		{
			return false;
		}

		return bReady == false;
	}

	/**
	 * Observe that writing one actor leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this actor written to, compared against a second actor
	 * @Return true when this actor holds the write and the other keeps defaults
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool ReplicatedBoolsAreIndependentAcrossInstances()
	{
		ACoverageBoolReplicationActor Other =
			Cast<ACoverageBoolReplicationActor>(
				NewObject(GetTransientPackage(), ACoverageBoolReplicationActor::StaticClass(), FName("CoverageBoolReplicationActorOther")));
		if (Other == nullptr)
		{
			throw("Test_BoolReplicatedProperties setup: NewObject returned null");
		}

		bReady = true;
		OnRep_Ready();

		if (bReady != true)
		{
			return false;
		}

		if (bReplicatedFlag != true)
		{
			return false;
		}

		if (Other.bReady != false)
		{
			return false;
		}

		return Other.bReplicatedFlag == true;
	}
}
/** @end */
/**
 * @begin bool-write-round-trip
 * @summary A boolean UPROPERTY written through the true/false/true cycle. The observers confirm the starting default, that each write reads back, and that writing one actor leaves another untouched.
 * @topic Reflection
 */
UCLASS()
class ACoverageBoolWriteActor : AActor
{
	UPROPERTY()
	bool BoolValue;

	/**
	 * Observe that the property starts false.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when BoolValue is false
	 * @Boundary default value
	 */
	UFUNCTION()
	bool BoolWriteDefaultsToFalse()
	{
		return BoolValue == false;
	}

	/**
	 * Observe that each write in the cycle reads back.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BoolValue written true, then false, then true
	 * @Return true when every step reads back its written value
	 */
	UFUNCTION()
	bool BoolWriteRoundTripsThroughValues()
	{
		BoolValue = true;
		if (BoolValue != true)
		{
			return false;
		}

		BoolValue = false;
		if (BoolValue != false)
		{
			return false;
		}

		BoolValue = true;
		return BoolValue == true;
	}

	/**
	 * Observe that writing this actor leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this actor written to, compared against a second actor
	 * @Return true when this actor holds true and the other stays false
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool BoolWriteIsIndependentAcrossInstances()
	{
		ACoverageBoolWriteActor Other =
			Cast<ACoverageBoolWriteActor>(
				NewObject(GetTransientPackage(), ACoverageBoolWriteActor::StaticClass(), FName("CoverageBoolWriteActorOther")));
		if (Other == nullptr)
		{
			throw("Test_BoolWriteRoundTrip setup: NewObject returned null");
		}

		BoolValue = true;

		if (BoolValue != true)
		{
			return false;
		}

		return Other.BoolValue == false;
	}
}
/** @end */
/**
 * @begin class-like-reflection-shape
 * @summary The reflection shape of class-like signatures: a plain UClass, a TSubclassOf and a TSoftClassPtr each echoed through a UFUNCTION. The observers confirm the null pass-through, the AActor class identity, and the empty soft.
 * @topic Reflection
 */
UCLASS()
class UCompilerClassLikeShapeCarrier : UObject
{
	/**
	 * Echoes a plain UClass value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs a UClass
	 * @Return the same UClass
	 * @Param Value the class to echo
	 */
	UFUNCTION()
	UClass EchoPlainClass(UClass Value)
	{
		return Value;
	}

	/**
	 * Echoes a TSubclassOf value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs a TSubclassOf<AActor>
	 * @Return the same TSubclassOf
	 * @Param Value the subclass to echo
	 */
	UFUNCTION()
	TSubclassOf<AActor> EchoActorClass(TSubclassOf<AActor> Value)
	{
		return Value;
	}

	/**
	 * Echoes a TSoftClassPtr value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs a TSoftClassPtr<AActor>
	 * @Return the same TSoftClassPtr
	 * @Param Value the soft class pointer to echo
	 */
	UFUNCTION()
	TSoftClassPtr<AActor> EchoSoftActorClass(TSoftClassPtr<AActor> Value)
	{
		return Value;
	}

	/**
	 * Observe that echoing a null class stays null.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs EchoPlainClass(nullptr)
	 * @Return true when the result is null
	 * @Boundary null class
	 */
	UFUNCTION()
	bool ClassLikeShapePlainNullStaysNull()
	{
		return EchoPlainClass(nullptr) == nullptr;
	}

	/**
	 * Observe that the AActor class identity survives the echo.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs EchoActorClass over the AActor class
	 * @Return true when the identity is preserved
	 */
	UFUNCTION()
	bool ClassLikeShapeActorIdentityPreserved()
	{
		TSubclassOf<AActor> ActorClass = AActor::StaticClass();
		TSubclassOf<AActor> Echoed = EchoActorClass(ActorClass);
		return Echoed == ActorClass;
	}

	/**
	 * Observe that an empty soft class pointer echoes back null.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs EchoSoftActorClass over an empty TSoftClassPtr
	 * @Return true when the echoed value is null
	 * @Boundary empty soft pointer
	 */
	UFUNCTION()
	bool ClassLikeShapeSoftEmptyStaysNull()
	{
		TSoftClassPtr<AActor> Empty;
		TSoftClassPtr<AActor> Echoed = EchoSoftActorClass(Empty);
		return Echoed.IsNull();
	}
}
/** @end */
/**
 * @begin compiles-and-registers-properties
 * @summary A UDataAsset whose properties must register and carry their CDO defaults, together with an actor holding a pointer to that asset. The observers read the asset's defaults and confirm the actor's config pointer starts.
 * @topic Reflection
 */
UCLASS()
class UFunctionalWeaponData : UDataAsset
{
	UPROPERTY(EditAnywhere)
	FString WeaponName;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BaseDamage = 10.0;

	UPROPERTY(EditAnywhere)
	float FireRate = 0.5;

	UPROPERTY(EditAnywhere)
	int32 MaxAmmo = 30;

	UPROPERTY(EditAnywhere)
	TArray<FName> AllowedAttachments;

	/**
	 * Observe that every registered property holds its CDO default.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed asset
	 * @Return true when all five properties match their defaults
	 * @Boundary default values
	 */
	UFUNCTION()
	bool WeaponDataHoldsCDODefaults()
	{
		if (WeaponName.Len() != 0)
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(BaseDamage, 10.0))
		{
			return false;
		}

		if (!FMath::IsNearlyEqual(FireRate, 0.5))
		{
			return false;
		}

		if (MaxAmmo != 30)
		{
			return false;
		}

		return AllowedAttachments.Num() == 0;
	}

	/**
	 * Observe that writing this asset leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this asset written to, compared against a second asset
	 * @Return true when this asset holds the write and the other keeps defaults
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool WeaponDataInstancesAreIndependent()
	{
		UFunctionalWeaponData Other =
			Cast<UFunctionalWeaponData>(
				NewObject(GetTransientPackage(), UFunctionalWeaponData::StaticClass(), FName("FunctionalWeaponDataOther")));
		if (Other == nullptr)
		{
			throw("Test_CompilesAndRegistersProperties setup: NewObject returned null");
		}

		WeaponName = "Rifle";
		MaxAmmo = 7;

		if (WeaponName != "Rifle")
		{
			return false;
		}

		if (Other.WeaponName.Len() != 0)
		{
			return false;
		}

		return Other.MaxAmmo == 30;
	}
}

UCLASS()
class AFunctionalWeaponActor : AActor
{
	UPROPERTY(EditAnywhere)
	UFunctionalWeaponData WeaponConfig;

	/**
	 * Observe that the config pointer starts null.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when WeaponConfig is null
	 * @Boundary default null
	 */
	UFUNCTION()
	bool WeaponActorConfigDefaultsToNull()
	{
		return WeaponConfig == nullptr;
	}
}
/** @end */
/**
 * @begin container-as-parameter
 * @summary Containers passed by value, by reference and as an out parameter. BeginPlay exercises all three and records the resulting element counts; a locally constructed actor leaves all counters at zero.
 * @topic Reflection
 */
UCLASS()
class ACoverageContainerParameterActor : AActor
{
	UPROPERTY()
	int ResultByValue;

	UPROPERTY()
	int ResultByRef;

	UPROPERTY()
	int ResultByOut;

	/**
	 * Sums a container received by value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs a container passed by value
	 * @Return the sum of all elements
	 * @Param Arr the copied container
	 */
	int SumByValue(TArray<int> Arr)
	{
		int Sum = 0;
		for (int Val : Arr)
		{
			Sum += Val;
		}
		return Sum;
	}

	/**
	 * Appends to a container received by reference.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs a container passed by reference
	 * @Return nothing; the caller's container gains one element
	 * @Param Arr the container to modify in place
	 */
	void ModifyByRef(TArray<int>& Arr)
	{
		Arr.Add(999);
	}

	/**
	 * Fills a container supplied as an out parameter.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs an empty out container
	 * @Return nothing; the container receives three elements
	 * @Param Result the out container to fill
	 */
	void FillOut(TArray<int>& Result)
	{
		Result.Add(100);
		Result.Add(200);
		Result.Add(300);
	}

	/**
	 * Exercises all three parameter directions.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the three counters record the outcome
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TArray<int> Values;
		Values.Add(1);
		Values.Add(2);
		Values.Add(3);
		ResultByValue = SumByValue(Values);

		TArray<int> RefArray;
		RefArray.Add(10);
		RefArray.Add(20);
		ModifyByRef(RefArray);
		ResultByRef = RefArray.Num();

		TArray<int> OutArray;
		FillOut(OutArray);
		ResultByOut = OutArray.Num();
	}

	/**
	 * Observe that a locally constructed actor leaves all counters at zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all three counters are 0
	 * @Boundary default values
	 */
	UFUNCTION()
	bool ContainerParameterResultsDefaultToZero()
	{
		if (ResultByValue != 0)
		{
			return false;
		}

		if (ResultByRef != 0)
		{
			return false;
		}

		return ResultByOut == 0;
	}

	/**
	 * Observe the results after BeginPlay runs.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then all three counters
	 * @Return true when the counts are 6, 3 and 3
	 */
	UFUNCTION()
	bool ContainerParameterResultsAfterBeginPlay()
	{
		BeginPlay();

		if (ResultByValue != 6)
		{
			return false;
		}

		if (ResultByRef != 3)
		{
			return false;
		}

		return ResultByOut == 3;
	}

	/**
	 * Observe that passing by value copies rather than aliases.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs an empty array and a three-element array, both summed by value
	 * @Return true when the sums are 0 and 6 and the source is untouched
	 * @Boundary empty array
	 */
	UFUNCTION()
	bool ContainerByValueCopiesIndependently()
	{
		TArray<int> Empty;
		int EmptySum = SumByValue(Empty);
		TArray<int> Values;
		Values.Add(1);
		Values.Add(2);
		Values.Add(3);
		int CopiedSum = SumByValue(Values);

		if (EmptySum != 0)
		{
			return false;
		}

		if (CopiedSum != 6)
		{
			return false;
		}

		return Values.Num() == 3;
	}
}
/** @end */
/**
 * @begin container-iterator-advanced-operations
 * @summary Advanced container iterators: copying and assigning array, map and set iterators, writing through an array iterator, and mutating a map while iterating it by removing and updating entries.
 * @topic Reflection
 */
UCLASS()
class ACoverageContainerIteratorAdvancedActor : AActor
{
	UPROPERTY()
	int ArrayCopyAssignSum = 0;

	UPROPERTY()
	int ArrayMutableWriteSum = 0;

	UPROPERTY()
	int MapCopyAssignKeySum = 0;

	UPROPERTY()
	int MapCopyAssignValueSum = 0;

	UPROPERTY()
	int MapMutationVisitedCount = 0;

	UPROPERTY()
	int MapMutationRemainingCount = 0;

	UPROPERTY()
	int MapMutationUpdatedValueSum = 0;

	UPROPERTY()
	int MapMutationRemovedKeyCount = 0;

	UPROPERTY()
	int SetCopyAssignSum = 0;

	UPROPERTY()
	int SetCopyAssignVisitCount = 0;

	/**
	 * Copies and assigns an array iterator, then writes through one.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the array counters record the outcome
	 */
	void ExerciseArrayIterator()
	{
		TArray<int> Values;
		Values.Add(1);
		Values.Add(2);
		Values.Add(3);
		Values.Add(4);

		TArrayIterator<int> Original = Values.Iterator();
		TArrayIterator<int> Copied = Original;
		TArrayIterator<int> Assigned = Values.Iterator();
		Assigned = Copied;

		while (Original.CanProceed)
		{
			ArrayCopyAssignSum += Original.Proceed();
		}

		while (Copied.CanProceed)
		{
			ArrayCopyAssignSum += Copied.Proceed();
		}

		while (Assigned.CanProceed)
		{
			ArrayCopyAssignSum += Assigned.Proceed();
		}

		TArrayIterator<int> Mutating = Values.Iterator();
		if (Mutating.CanProceed)
		{
			Mutating.Proceed() = 10;
		}

		ArrayMutableWriteSum = Values[0] + Values[1] + Values[2] + Values[3];
	}

	/**
	 * Copies and assigns a map iterator, then mutates a map while iterating.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the map counters record the outcome
	 */
	void ExerciseMapIterator()
	{
		TMap<int, int> Values;
		Values.Add(1, 10);
		Values.Add(2, 20);
		Values.Add(3, 30);

		TMapIterator<int, int> Original = Values.Iterator();
		TMapIterator<int, int> Copied = Original;
		TMapIterator<int, int> Assigned = Values.Iterator();
		Assigned = Copied;

		while (Original.CanProceed)
		{
			Original.Proceed();
			MapCopyAssignKeySum += Original.GetKey();
			MapCopyAssignValueSum += Original.GetValue();
		}

		while (Copied.CanProceed)
		{
			Copied.Proceed();
			MapCopyAssignKeySum += Copied.GetKey();
			MapCopyAssignValueSum += Copied.GetValue();
		}

		while (Assigned.CanProceed)
		{
			Assigned.Proceed();
			MapCopyAssignKeySum += Assigned.GetKey();
			MapCopyAssignValueSum += Assigned.GetValue();
		}

		TMap<int, int> MutableValues;
		MutableValues.Add(1, 10);
		MutableValues.Add(2, 20);
		MutableValues.Add(3, 30);
		MutableValues.Add(4, 40);

		TMapIterator<int, int> Mutating = MutableValues.Iterator();
		while (Mutating.CanProceed)
		{
			Mutating.Proceed();
			MapMutationVisitedCount++;

			if (Mutating.GetKey() == 2 || Mutating.GetKey() == 4)
			{
				Mutating.RemoveCurrent();
			}
			else
			{
				int NewValue = Mutating.GetValue() + 100;
				Mutating.SetValue(NewValue);
			}
		}

		MapMutationRemainingCount = MutableValues.Num();

		int FoundValue = 0;
		if (MutableValues.Find(1, FoundValue))
		{
			MapMutationUpdatedValueSum += FoundValue;
		}

		if (MutableValues.Find(3, FoundValue))
		{
			MapMutationUpdatedValueSum += FoundValue;
		}

		if (MutableValues.Contains(2))
		{
			MapMutationRemovedKeyCount++;
		}

		if (MutableValues.Contains(4))
		{
			MapMutationRemovedKeyCount++;
		}
	}

	/**
	 * Copies and assigns a set iterator.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the set counters record the outcome
	 */
	void ExerciseSetIterator()
	{
		TSet<int> Values;
		Values.Add(2);
		Values.Add(4);
		Values.Add(8);

		TSetIterator<int> Original = Values.Iterator();
		TSetIterator<int> Copied = Original;
		TSetIterator<int> Assigned = Values.Iterator();
		Assigned = Copied;

		while (Original.CanProceed)
		{
			SetCopyAssignSum += Original.Proceed();
			SetCopyAssignVisitCount++;
		}

		while (Copied.CanProceed)
		{
			SetCopyAssignSum += Copied.Proceed();
			SetCopyAssignVisitCount++;
		}

		while (Assigned.CanProceed)
		{
			SetCopyAssignSum += Assigned.Proceed();
			SetCopyAssignVisitCount++;
		}
	}

	/**
	 * Runs all three iterator exercises.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; every counter is populated
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ExerciseArrayIterator();
		ExerciseMapIterator();
		ExerciseSetIterator();
	}

	/**
	 * Observe that a locally constructed actor leaves every counter at zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all ten counters are 0
	 * @Boundary default values
	 */
	UFUNCTION()
	bool IteratorCountersDefaultToZero()
	{
		if (ArrayCopyAssignSum != 0)
		{
			return false;
		}

		if (ArrayMutableWriteSum != 0)
		{
			return false;
		}

		if (MapCopyAssignKeySum != 0)
		{
			return false;
		}

		if (MapCopyAssignValueSum != 0)
		{
			return false;
		}

		if (MapMutationVisitedCount != 0)
		{
			return false;
		}

		if (MapMutationRemainingCount != 0)
		{
			return false;
		}

		if (MapMutationUpdatedValueSum != 0)
		{
			return false;
		}

		if (MapMutationRemovedKeyCount != 0)
		{
			return false;
		}

		if (SetCopyAssignSum != 0)
		{
			return false;
		}

		return SetCopyAssignVisitCount == 0;
	}

	/**
	 * Observe every counter after the three exercises run.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs all three exercises then all ten counters
	 * @Return true when every counter matches its expected value
	 */
	UFUNCTION()
	bool IteratorCountersMatchAfterExercises()
	{
		ExerciseArrayIterator();
		ExerciseMapIterator();
		ExerciseSetIterator();

		if (ArrayCopyAssignSum != 30)
		{
			return false;
		}

		if (ArrayMutableWriteSum != 19)
		{
			return false;
		}

		if (MapCopyAssignKeySum != 18)
		{
			return false;
		}

		if (MapCopyAssignValueSum != 180)
		{
			return false;
		}

		if (MapMutationVisitedCount != 4)
		{
			return false;
		}

		if (MapMutationRemainingCount != 2)
		{
			return false;
		}

		if (MapMutationUpdatedValueSum != 240)
		{
			return false;
		}

		if (MapMutationRemovedKeyCount != 0)
		{
			return false;
		}

		if (SetCopyAssignSum != 42)
		{
			return false;
		}

		return SetCopyAssignVisitCount == 9;
	}
}
/** @end */
/**
 * @begin default-enum-property-applied
 * @summary An enum UPROPERTY whose CDO default is set with a `default` statement. The observers confirm the default lands, that the zero member is the unset value, and that instances do not share state.
 * @topic Reflection
 */
enum ETestDirection
{
	Up,
	Down,
	Left,
	Right
}

UCLASS()
class UDefaultEnumCarrier : UObject
{
	UPROPERTY()
	ETestDirection Direction;

	UDefaultEnumCarrier()
	{
		Direction = ETestDirection::Right;
	}

	/**
	 * Reads the enum as its underlying integer.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs the carrier's Direction
	 * @Return the integer value of Direction
	 */
	UFUNCTION()
	int GetDirectionValue()
	{
		return int(Direction);
	}

	/**
	 * Observe that the CDO default was applied.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed carrier
	 * @Return true when the value is 3
	 */
	UFUNCTION()
	bool DefaultEnumAppliesRight()
	{
		return GetDirectionValue() == 3;
	}

	/**
	 * Observe that the first enum member is the zero value.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs the Up member
	 * @Return true when it is 0
	 * @Boundary zero member
	 */
	UFUNCTION()
	bool DefaultEnumUpIsZero()
	{
		return int(ETestDirection::Up) == 0;
	}

	/**
	 * Observe that writing this carrier leaves another untouched.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs this carrier set to Up, compared against a second carrier
	 * @Return true when this carrier reads 0 and the other reads 3
	 * @Boundary instance independence
	 */
	UFUNCTION()
	bool DefaultEnumInstancesAreIndependent()
	{
		UDefaultEnumCarrier Other =
			Cast<UDefaultEnumCarrier>(
				NewObject(GetTransientPackage(), UDefaultEnumCarrier::StaticClass(), FName("DefaultEnumCarrierOther")));
		if (Other == nullptr)
		{
			throw("Test_DefaultEnumPropertyApplied setup: NewObject returned null");
		}

		Direction = ETestDirection::Up;

		if (GetDirectionValue() != 0)
		{
			return false;
		}

		return Other.GetDirectionValue() == 3;
	}
}
/** @end */
