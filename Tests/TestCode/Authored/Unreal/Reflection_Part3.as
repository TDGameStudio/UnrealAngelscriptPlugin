/**
 * @version v1
 * @summary Reflection fixture suite part 3 split from Reflection.as.
 * @topic Unreal
 * @topic Reflection
 */
/**
 * @begin int-container-edge-cases
 * @summary Empty, single-element, modified, overwritten and deduplicated int containers: an array trimmed by RemoveAt, a map whose key is overwritten, and a set that ignores a duplicate add.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntContainerEdgeActor : AActor
{
	UPROPERTY()
	TArray<int> EmptyArray;

	UPROPERTY()
	TArray<int> SingleElementArray;

	UPROPERTY()
	TArray<int> ModifiedArray;

	UPROPERTY()
	TMap<int, int> EmptyMap;

	UPROPERTY()
	TMap<int, int> SingleEntryMap;

	UPROPERTY()
	TMap<int, int> OverwriteMap;

	UPROPERTY()
	TSet<int> EmptySet;

	UPROPERTY()
	TSet<int> SingleElementSet;

	UPROPERTY()
	TSet<int> DuplicateSet;

	/**
	 * Populates the single, modified, overwritten and deduplicated containers.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the containers hold their edge-case shapes
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Empty containers - no action

		// Single element
		SingleElementArray.Add(42);
		SingleEntryMap.Add(1, 100);
		SingleElementSet.Add(99);

		// Modified array - add then remove
		ModifiedArray.Add(1);
		ModifiedArray.Add(2);
		ModifiedArray.Add(3);
		ModifiedArray.RemoveAt(1);  // Remove middle element

		// Map overwrite
		OverwriteMap.Add(10, 100);
		OverwriteMap.Add(10, 200);  // Overwrite existing key

		// Set with duplicates
		DuplicateSet.Add(5);
		DuplicateSet.Add(10);
		DuplicateSet.Add(5);  // Duplicate - should be ignored
	}

	/**
	 * Observe that a locally constructed actor leaves every container empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all nine containers report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntContainerEdgeDefaultEmpty()
	{
		if (EmptyArray.Num() != 0)
		{
			return false;
		}

		if (SingleElementArray.Num() != 0)
		{
			return false;
		}

		if (ModifiedArray.Num() != 0)
		{
			return false;
		}

		if (EmptyMap.Num() != 0)
		{
			return false;
		}

		if (SingleEntryMap.Num() != 0)
		{
			return false;
		}

		if (OverwriteMap.Num() != 0)
		{
			return false;
		}

		if (EmptySet.Num() != 0)
		{
			return false;
		}

		if (SingleElementSet.Num() != 0)
		{
			return false;
		}

		return DuplicateSet.Num() == 0;
	}

	/**
	 * Observe the edge-case shapes after BeginPlay runs.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then every container
	 * @Return true when every edge-case shape matches
	 */
	UFUNCTION()
	bool IntContainerEdgeShapesAfterBeginPlay()
	{
		BeginPlay();

		if (EmptyArray.Num() != 0)
		{
			return false;
		}

		if (SingleElementArray.Num() != 1)
		{
			return false;
		}

		if (SingleElementArray[0] != 42)
		{
			return false;
		}

		if (ModifiedArray.Num() != 2)
		{
			return false;
		}

		if (ModifiedArray[0] != 1)
		{
			return false;
		}

		if (EmptyMap.Num() != 0)
		{
			return false;
		}

		if (SingleEntryMap[1] != 100)
		{
			return false;
		}

		if (OverwriteMap[10] != 200)
		{
			return false;
		}

		if (EmptySet.Num() != 0)
		{
			return false;
		}

		if (!SingleElementSet.Contains(99))
		{
			return false;
		}

		if (DuplicateSet.Num() != 2)
		{
			return false;
		}

		if (!DuplicateSet.Contains(5))
		{
			return false;
		}

		return DuplicateSet.Contains(10);
	}
}
/** @end */
/**
 * @begin int-container-properties
 * @summary Int-family members inside TArray and TMap containers, filled during BeginPlay: three int lanes, an int64 lane, a byte lane, and two maps keyed by int.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntContainerActor : AActor
{
	UPROPERTY()
	TArray<int> IntArray;

	UPROPERTY()
	TArray<int64> Int64Array;

	UPROPERTY()
	TArray<uint8> ByteArray;

	UPROPERTY()
	TMap<int, int> IntToIntMap;

	UPROPERTY()
	TMap<int, FString> IntToStringMap;

	/**
	 * Fills every container with its oracle values.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all five containers are populated
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		IntArray.Add(10);
		IntArray.Add(20);
		IntArray.Add(30);

		Int64Array.Add(1000000000000);
		Int64Array.Add(2000000000000);

		ByteArray.Add(1);
		ByteArray.Add(255);

		IntToIntMap.Add(1, 100);
		IntToIntMap.Add(2, 200);

		IntToStringMap.Add(7, "Seven");
		IntToStringMap.Add(9, "Nine");
	}

	/**
	 * Observe that a locally constructed actor leaves every container empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all five containers report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntContainersDefaultToEmpty()
	{
		if (IntArray.Num() != 0)
		{
			return false;
		}

		if (Int64Array.Num() != 0)
		{
			return false;
		}

		if (ByteArray.Num() != 0)
		{
			return false;
		}

		if (IntToIntMap.Num() != 0)
		{
			return false;
		}

		return IntToStringMap.Num() == 0;
	}

	/**
	 * Observe the populated state after BeginPlay runs.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then every container
	 * @Return true when every count and element matches
	 */
	UFUNCTION()
	bool IntContainersPopulatedAfterBeginPlay()
	{
		BeginPlay();

		if (IntArray.Num() != 3)
		{
			return false;
		}

		if (IntArray[0] != 10)
		{
			return false;
		}

		if (IntArray[2] != 30)
		{
			return false;
		}

		if (Int64Array[1] != 2000000000000)
		{
			return false;
		}

		if (ByteArray[1] != 255)
		{
			return false;
		}

		if (IntToIntMap.Num() != 2)
		{
			return false;
		}

		if (IntToIntMap[2] != 200)
		{
			return false;
		}

		return IntToStringMap[9] == "Nine";
	}
}
/** @end */
/**
 * @begin int-container-properties-extended
 * @summary The remaining int widths inside arrays, maps and sets: int8 through uint64, signed and unsigned, including extreme values like 127 and 65535.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntContainerExtActor : AActor
{
	UPROPERTY()
	TArray<int8> Int8Array;

	UPROPERTY()
	TArray<int16> Int16Array;

	UPROPERTY()
	TArray<uint16> UInt16Array;

	UPROPERTY()
	TArray<uint> UIntArray;

	UPROPERTY()
	TArray<uint64> UInt64Array;

	UPROPERTY()
	TMap<FString, int> StringToIntMap;

	UPROPERTY()
	TMap<int8, FString> Int8ToStringMap;

	UPROPERTY()
	TMap<int64, FString> Int64ToStringMap;

	UPROPERTY()
	TMap<uint, FString> UIntToStringMap;

	UPROPERTY()
	TSet<int> IntSet;

	UPROPERTY()
	TSet<int8> Int8Set;

	UPROPERTY()
	TSet<int64> Int64Set;

	UPROPERTY()
	TSet<uint> UIntSet;

	/**
	 * Fills every remaining-width container with its oracle values.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all thirteen containers are populated
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Int8Array.Add(-42);
		Int8Array.Add(127);

		Int16Array.Add(-12345);
		Int16Array.Add(30000);

		UInt16Array.Add(60000);
		UInt16Array.Add(65535);

		UIntArray.Add(3000000000);
		UIntArray.Add(4000000000);

		UInt64Array.Add(10000000000000000000);

		StringToIntMap.Add("Alpha", 100);
		StringToIntMap.Add("Beta", 200);

		Int8ToStringMap.Add(-10, "NegTen");
		Int8ToStringMap.Add(127, "MaxInt8");

		Int64ToStringMap.Add(9000000000, "Billion");
		Int64ToStringMap.Add(-9000000000, "NegBillion");

		UIntToStringMap.Add(3000000000, "Three");
		UIntToStringMap.Add(4000000000, "Four");

		IntSet.Add(5);
		IntSet.Add(10);
		IntSet.Add(15);

		Int8Set.Add(-42);
		Int8Set.Add(0);
		Int8Set.Add(127);

		Int64Set.Add(1000000000000);
		Int64Set.Add(2000000000000);

		UIntSet.Add(3000000000);
		UIntSet.Add(4000000000);
	}

	/**
	 * Observe that a locally constructed actor leaves the containers empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the sampled containers report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntContainerExtDefaultEmpty()
	{
		if (Int8Array.Num() != 0)
		{
			return false;
		}

		if (StringToIntMap.Num() != 0)
		{
			return false;
		}

		return IntSet.Num() == 0;
	}

	/**
	 * Observe the populated state after BeginPlay runs.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then the sampled containers
	 * @Return true when every sampled element matches
	 */
	UFUNCTION()
	bool IntContainerExtPopulatedAfterBeginPlay()
	{
		BeginPlay();

		if (Int8Array[0] != -42)
		{
			return false;
		}

		if (Int8Array[1] != 127)
		{
			return false;
		}

		if (Int16Array[0] != -12345)
		{
			return false;
		}

		if (Int16Array[1] != 30000)
		{
			return false;
		}

		if (UInt16Array[0] != 60000)
		{
			return false;
		}

		if (UInt16Array[1] != 65535)
		{
			return false;
		}

		if (UIntArray[0] != 3000000000)
		{
			return false;
		}

		if (UIntArray[1] != 4000000000)
		{
			return false;
		}

		if (StringToIntMap["Alpha"] != 100)
		{
			return false;
		}

		if (Int8ToStringMap[127] != "MaxInt8")
		{
			return false;
		}

		if (!IntSet.Contains(10))
		{
			return false;
		}

		return Int8Set.Contains(0);
	}
}
/** @end */
/**
 * @begin int-container-width-completion
 * @summary Width completion for TMap and TSet: every int width not covered by the other container themes, both as map value, map key and set element.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntContainerWidthsActor : AActor
{
	UPROPERTY()
	TMap<FString, int8> StringToInt8Map;

	UPROPERTY()
	TMap<FString, int16> StringToInt16Map;

	UPROPERTY()
	TMap<FString, int64> StringToInt64Map;

	UPROPERTY()
	TMap<FString, uint8> StringToUInt8Map;

	UPROPERTY()
	TMap<FString, uint16> StringToUInt16Map;

	UPROPERTY()
	TMap<FString, uint> StringToUIntMap;

	UPROPERTY()
	TMap<FString, uint64> StringToUInt64Map;

	UPROPERTY()
	TMap<int16, FString> Int16ToStringMap;

	UPROPERTY()
	TMap<uint8, FString> UInt8ToStringMap;

	UPROPERTY()
	TMap<uint16, FString> UInt16ToStringMap;

	UPROPERTY()
	TMap<uint64, FString> UInt64ToStringMap;

	UPROPERTY()
	TSet<int16> Int16Set;

	UPROPERTY()
	TSet<uint8> UInt8Set;

	UPROPERTY()
	TSet<uint16> UInt16Set;

	UPROPERTY()
	TSet<uint64> UInt64Set;

	/**
	 * Fills every width-completion map and set with its oracle values.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all sixteen containers are populated
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StringToInt8Map.Add("Int8", -12);
		StringToInt16Map.Add("Int16", -1234);
		StringToInt64Map.Add("Int64", -9000000000);
		StringToUInt8Map.Add("UInt8", 250);
		StringToUInt16Map.Add("UInt16", 60000);
		StringToUIntMap.Add("UInt", 3000000000);
		StringToUInt64Map.Add("UInt64", 12000000000000000000);

		Int16ToStringMap.Add(-1234, "Int16Key");
		UInt8ToStringMap.Add(250, "UInt8Key");
		UInt16ToStringMap.Add(60000, "UInt16Key");
		UInt64ToStringMap.Add(12000000000000000000, "UInt64Key");

		Int16Set.Add(-1234);
		Int16Set.Add(30000);
		UInt8Set.Add(1);
		UInt8Set.Add(250);
		UInt16Set.Add(60000);
		UInt16Set.Add(65535);
		UInt64Set.Add(10000000000000000000);
		UInt64Set.Add(12000000000000000000);
	}

	/**
	 * Observe that a locally constructed actor leaves the maps and sets empty.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the sampled containers report 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntContainerWidthsDefaultEmpty()
	{
		if (StringToInt8Map.Num() != 0)
		{
			return false;
		}

		if (Int16Set.Num() != 0)
		{
			return false;
		}

		return UInt64Set.Num() == 0;
	}

	/**
	 * Observe the populated state after BeginPlay runs.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs BeginPlay() then the sampled containers
	 * @Return true when every sampled entry matches
	 */
	UFUNCTION()
	bool IntContainerWidthsPopulatedAfterBeginPlay()
	{
		BeginPlay();

		if (StringToInt8Map["Int8"] != -12)
		{
			return false;
		}

		if (StringToInt16Map["Int16"] != -1234)
		{
			return false;
		}

		if (StringToInt64Map["Int64"] != -9000000000)
		{
			return false;
		}

		if (StringToUInt8Map["UInt8"] != 250)
		{
			return false;
		}

		if (Int16ToStringMap[-1234] != "Int16Key")
		{
			return false;
		}

		return UInt8Set.Contains(250);
	}
}
/** @end */
/**
 * @begin int-family-boundary-values
 * @summary The int family's numeric min and max values surviving reflection: every signed width's minimum, then every width's maximum, on eight UPROPERTYs.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntBoundaryActor : AActor
{
	UPROPERTY()
	int8 Int8Value = 0;

	UPROPERTY()
	int16 Int16Value = 0;

	UPROPERTY()
	int IntValue = 0;

	UPROPERTY()
	int64 Int64Value = 0;

	UPROPERTY()
	uint8 UInt8Value = 0;

	UPROPERTY()
	uint16 UInt16Value = 0;

	UPROPERTY()
	uint UInt32Value = 0;

	UPROPERTY()
	uint64 UInt64Value = 0;

	/**
	 * Writes each signed width's minimum.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the four signed UPROPERTYs hold their minima
	 */
	UFUNCTION()
	void WriteSignedMins()
	{
		Int8Value = -128;
		Int16Value = -32768;
		IntValue = -2147483647 - 1;
		Int64Value = int64(-9223372036854775807) - 1;
	}

	/**
	 * Writes each signed width's maximum.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the four signed UPROPERTYs hold their maxima
	 */
	UFUNCTION()
	void WriteSignedMaxes()
	{
		Int8Value = 127;
		Int16Value = 32767;
		IntValue = 2147483647;
		Int64Value = 9223372036854775807;
	}

	/**
	 * Writes each unsigned width's maximum.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the four unsigned UPROPERTYs hold their maxima
	 */
	UFUNCTION()
	void WriteUnsignedMaxes()
	{
		UInt8Value = 255;
		UInt16Value = 65535;
		UInt32Value = 4294967295;
		UInt64Value = 18446744073709551615;
	}

	/**
	 * Observe that a locally constructed actor holds the zero vector.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the first and last properties are 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntFamilyBoundaryDefaultEmpty()
	{
		if (Int8Value != 0)
		{
			return false;
		}

		return UInt64Value == 0;
	}

	/**
	 * Observe that the signed minima survive a write and read.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs WriteSignedMins() then the signed properties
	 * @Return true when all three lower widths hold their minima
	 * @Boundary signed minima
	 */
	UFUNCTION()
	bool IntFamilyBoundarySignedMins()
	{
		WriteSignedMins();

		if (Int8Value != -128)
		{
			return false;
		}

		if (Int16Value != -32768)
		{
			return false;
		}

		return IntValue == -2147483647 - 1;
	}

	/**
	 * Observe that the unsigned maxima survive a write and read.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs WriteUnsignedMaxes() then the unsigned properties
	 * @Return true when all three lower widths hold their maxima
	 * @Boundary unsigned maxima
	 */
	UFUNCTION()
	bool IntFamilyBoundaryUnsignedMaxes()
	{
		WriteUnsignedMaxes();

		if (UInt8Value != 255)
		{
			return false;
		}

		if (UInt16Value != 65535)
		{
			return false;
		}

		return UInt32Value == 4294967295;
	}
}
/** @end */
/**
 * @begin int-family-declaration-defaults
 * @summary The int family's UPROPERTY declaration defaults across all eight widths, read from the CDO without running BeginPlay.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntDefaultsActor : AActor
{
	UPROPERTY()
	int8 Int8Value = 100;

	UPROPERTY()
	int16 Int16Value = 30000;

	UPROPERTY()
	int IntValue = 123456;

	UPROPERTY()
	int64 Int64Value = 10000000000;

	UPROPERTY()
	uint8 UInt8Value = 250;

	UPROPERTY()
	uint16 UInt16Value = 60000;

	UPROPERTY()
	uint UInt32Value = 123456;

	UPROPERTY()
	uint64 UInt64Value = 123456;

	/**
	 * Observe that all eight declaration defaults are readable without BeginPlay.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all eight widths hold their declared defaults
	 */
	UFUNCTION()
	bool IntFamilyDeclarationDefaultsNominal()
	{
		if (Int8Value != 100)
		{
			return false;
		}

		if (Int16Value != 30000)
		{
			return false;
		}

		if (IntValue != 123456)
		{
			return false;
		}

		if (Int64Value != 10000000000)
		{
			return false;
		}

		if (UInt8Value != 250)
		{
			return false;
		}

		if (UInt16Value != 60000)
		{
			return false;
		}

		if (UInt32Value != 123456)
		{
			return false;
		}

		return UInt64Value == 123456;
	}
}
/** @end */
/**
 * @begin int-family-implicit-and-explicit-zero-defaults
 * @summary Implicit zero defaults beside explicit ones: eight UPROPERTYs with no initializer, plus an explicit zero, a negative, and two large defaults.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntZeroDefaultsActor : AActor
{
	UPROPERTY()
	int8 NoDefaultInt8;

	UPROPERTY()
	int16 NoDefaultInt16;

	UPROPERTY()
	int NoDefaultInt;

	UPROPERTY()
	int64 NoDefaultInt64;

	UPROPERTY()
	uint8 NoDefaultUInt8;

	UPROPERTY()
	uint16 NoDefaultUInt16;

	UPROPERTY()
	uint NoDefaultUInt;

	UPROPERTY()
	uint64 NoDefaultUInt64;

	UPROPERTY()
	int ExplicitZero = 0;

	UPROPERTY()
	int8 NegativeDefault = -100;

	UPROPERTY()
	int LargeDefault = 2147483647;

	UPROPERTY()
	uint64 LargeUnsignedDefault = 18000000000000000000;

	/**
	 * Observe that every uninitialized property reads as zero.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all eight NoDefault fields and the explicit zero read 0
	 * @Boundary implicit zero
	 */
	UFUNCTION()
	bool IntFamilyZeroDefaultsImplicitEmpty()
	{
		if (NoDefaultInt8 != 0)
		{
			return false;
		}

		if (NoDefaultInt16 != 0)
		{
			return false;
		}

		if (NoDefaultInt != 0)
		{
			return false;
		}

		if (NoDefaultInt64 != 0)
		{
			return false;
		}

		if (NoDefaultUInt8 != 0)
		{
			return false;
		}

		if (NoDefaultUInt16 != 0)
		{
			return false;
		}

		if (NoDefaultUInt != 0)
		{
			return false;
		}

		if (NoDefaultUInt64 != 0)
		{
			return false;
		}

		return ExplicitZero == 0;
	}

	/**
	 * Observe that the explicit defaults read back.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the negative and both large defaults match
	 * @Boundary explicit defaults
	 */
	UFUNCTION()
	bool IntFamilyZeroDefaultsExplicitBoundary()
	{
		if (NegativeDefault != -100)
		{
			return false;
		}

		if (LargeDefault != 2147483647)
		{
			return false;
		}

		return LargeUnsignedDefault == 18000000000000000000;
	}
}
/** @end */
/**
 * @begin int-family-near-boundary-values
 * @summary Near-boundary values one step above each signed minimum: min+1 for each width, written through a script helper rather than reflection.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntNearBoundaryActor : AActor
{
	UPROPERTY()
	int8 Int8Value = 0;

	UPROPERTY()
	int16 Int16Value = 0;

	UPROPERTY()
	int IntValue = 0;

	UPROPERTY()
	int64 Int64Value = 0;

	UPROPERTY()
	uint8 UInt8Value = 0;

	UPROPERTY()
	uint16 UInt16Value = 0;

	UPROPERTY()
	uint UInt32Value = 0;

	UPROPERTY()
	uint64 UInt64Value = 0;

	/**
	 * Writes each signed width's minimum plus one.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; the four signed UPROPERTYs hold their near-minima
	 */
	UFUNCTION()
	void WriteNearMins()
	{
		Int8Value = -127;
		Int16Value = -32767;
		IntValue = -2147483647;
		Int64Value = -9223372036854775807;
	}

	/**
	 * Observe that a locally constructed actor holds zeros.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when the sampled properties are 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntFamilyNearBoundaryDefaultEmpty()
	{
		if (Int8Value != 0)
		{
			return false;
		}

		if (IntValue != 0)
		{
			return false;
		}

		return UInt8Value == 0;
	}

	/**
	 * Observe that the near-minima survive a write and read.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs WriteNearMins() then the signed properties
	 * @Return true when all three lower widths hold min+1
	 * @Boundary near-minima
	 */
	UFUNCTION()
	bool IntFamilyNearBoundaryNominal()
	{
		WriteNearMins();

		if (Int8Value != -127)
		{
			return false;
		}

		if (Int16Value != -32767)
		{
			return false;
		}

		return IntValue == -2147483647;
	}
}
/** @end */
/**
 * @begin int-family-write-round-trip
 * @summary A write-and-read round trip across all eight int widths, with mixed signs and magnitudes, driven by a script helper.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntRoundTripActor : AActor
{
	UPROPERTY()
	int8 Int8Value = 0;

	UPROPERTY()
	int16 Int16Value = 0;

	UPROPERTY()
	int IntValue = 0;

	UPROPERTY()
	int64 Int64Value = 0;

	UPROPERTY()
	uint8 UInt8Value = 0;

	UPROPERTY()
	uint16 UInt16Value = 0;

	UPROPERTY()
	uint UInt32Value = 0;

	UPROPERTY()
	uint64 UInt64Value = 0;

	/**
	 * Writes every width's round-trip value.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return nothing; all eight UPROPERTYs hold their round-trip values
	 */
	UFUNCTION()
	void WriteRoundTripValues()
	{
		Int8Value = -42;
		Int16Value = -12345;
		IntValue = -987654;
		Int64Value = -9000000000;
		UInt8Value = 200;
		UInt16Value = 54321;
		UInt32Value = 3000000000;
		UInt64Value = 12000000000000000000;
	}

	/**
	 * Observe that a locally constructed actor holds the zero vector.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs a freshly constructed actor
	 * @Return true when all eight fields read 0
	 * @Boundary default construction
	 */
	UFUNCTION()
	bool IntFamilyWriteRoundTripDefaultEmpty()
	{
		if (Int8Value != 0)
		{
			return false;
		}

		if (Int16Value != 0)
		{
			return false;
		}

		if (IntValue != 0)
		{
			return false;
		}

		if (Int64Value != 0)
		{
			return false;
		}

		if (UInt8Value != 0)
		{
			return false;
		}

		if (UInt16Value != 0)
		{
			return false;
		}

		if (UInt32Value != 0)
		{
			return false;
		}

		return UInt64Value == 0;
	}

	/**
	 * Observe the values after the write round trip.
	 *
	 * @Kind Observe
	 * @Covers Syntax.EdgeCases
	 * @Inputs WriteRoundTripValues() then all eight fields
	 * @Return true when all eight values match
	 */
	UFUNCTION()
	bool IntFamilyWriteRoundTripNominal()
	{
		WriteRoundTripValues();

		if (Int8Value != -42)
		{
			return false;
		}

		if (Int16Value != -12345)
		{
			return false;
		}

		if (IntValue != -987654)
		{
			return false;
		}

		if (Int64Value != -9000000000)
		{
			return false;
		}

		if (UInt8Value != 200)
		{
			return false;
		}

		if (UInt16Value != 54321)
		{
			return false;
		}

		if (UInt32Value != 3000000000)
		{
			return false;
		}

		return UInt64Value == 12000000000000000000;
	}
}
/** @end */
/**
 * @begin int-property-script-read-write-api-surface
 * @summary The script-facing read/write API surface for int-family UPROPERTYs: a reader that sums all eight widths and a rewriter that replaces every value in place then sums again.
 * @topic Reflection
 */
UCLASS()
class ACoverageIntScriptApiSurfaceActor : AActor
{
	UPROPERTY()
	int8 Int8Value = -1;

	UPROPERTY()
	int16 Int16Value = -2;

	UPROPERTY()
	int IntValue = -3;

	UPROPERTY()
	int64 Int64Value = -4;

	UPROPERTY()
	uint8 UInt8Value = 5;

	UPROPERTY()
	uint16 UInt16Value = 6;

	UPROPERTY()
	uint UIntValue = 7;

	UPROPERTY()
	uint64 UInt64Value = 8;

	/**
	 * Sums all eight widths as int.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs all eight UPROPERTYs
	 * @Return the widened sum of every value
	 */
	UFUNCTION()
	int ReadCurrentSum()
	{
		return int(Int8Value) + int(Int16Value) + IntValue + int(Int64Value)
			+ int(UInt8Value) + int(UInt16Value) + int(UIntValue) + int(UInt64Value);
	}

	/**
	 * Rewrites every width in place and returns the new sum.
	 *
	 * @Covers Syntax.EdgeCases
	 * @Inputs none
	 * @Return 0 once the eight new values cancel out
	 */
	UFUNCTION()
	int RewriteAndReadCurrentSum()
	{
		Int8Value = -8;
		Int16Value = -16;
		IntValue = -32;
		Int64Value = -64;
		UInt8Value = 8;
		UInt16Value = 16;
		UIntValue = 32;
		UInt64Value = 64;
		return ReadCurrentSum();
	}

	/**
	 * Observe the default sum without any rewrite.
	 *
	 * @Kind Observe
	 * @Inputs a freshly constructed actor
	 * @Return 16
	 * @Boundary default values
	 */
	UFUNCTION()
	int IntPropertyScriptApiDefaultSum()
	{
		return ReadCurrentSum();
	}

	/**
	 * Observe the rewritten state.
	 *
	 * @Kind Observe
	 * @Inputs RewriteAndReadCurrentSum() then the sampled properties
	 * @Return true when the sum is 0 and both sampled ends hold their new values
	 */
	UFUNCTION()
	bool IntPropertyScriptApiRewrite()
	{
		int After = RewriteAndReadCurrentSum();

		if (After != 0)
		{
			return false;
		}

		if (Int8Value != -8)
		{
			return false;
		}

		return UInt64Value == 64;
	}
}
/** @end */
