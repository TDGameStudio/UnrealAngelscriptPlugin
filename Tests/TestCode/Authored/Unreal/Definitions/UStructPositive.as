/**
 * @summary Migrated Definitions UStructPositive scenarios (64 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin additional-checks-struct-only-target
 * @summary A struct-only module skips post-reload extra compile checks. C++ compiles FAdditionalChecksStructOnlyTarget and expects PostReloadCount==0.
 */
USTRUCT()
struct FAdditionalChecksStructOnlyTarget
{
	UPROPERTY()
	int Value = 19;
}

namespace UStructTest
{
	// Observe the default Value.
	UFUNCTION()
	int DefaultValue()
	{
		FAdditionalChecksStructOnlyTarget Target;
		return Target.Value;
	}

	// Observe the zero write boundary.
	UFUNCTION()
	int ZeroBoundary()
	{
		FAdditionalChecksStructOnlyTarget Target;
		Target.Value = 0;
		return Target.Value;
	}

	// Observe that copying the struct does not alias it.
	UFUNCTION()
	bool CopyIndependence()
	{
		FAdditionalChecksStructOnlyTarget Original;
		FAdditionalChecksStructOnlyTarget Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 19)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin different-guid-struct
 * @summary A differently named struct whose custom GUID must not collide with FStableGuidStruct. C++ compares the two published GUIDs.
 */
USTRUCT()
struct FDifferentGuidStruct
{
	UPROPERTY()
	int Value = 7;
};

namespace UStructTest
{
	// Observe the default Value.
	UFUNCTION()
	int DefaultValue()
	{
		FDifferentGuidStruct Other;
		return Other.Value;
	}

	// Observe the zero write boundary.
	UFUNCTION()
	int ZeroBoundary()
	{
		FDifferentGuidStruct Other;
		Other.Value = 0;
		return Other.Value;
	}

	// Observe that copying the struct does not alias it.
	UFUNCTION()
	bool CopyIndependence()
	{
		FDifferentGuidStruct Original;
		FDifferentGuidStruct Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 7)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin map-primitive-key-value-structs
 * @summary Primitive map key and value structs used by later TMap parameter/return fragments. C++ compiles FMapPrimitiveKey and FMapPrimitiveValue as a complete program.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapPrimitiveKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapPrimitiveKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FMapPrimitiveValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

namespace UStructTest
{
	// Observe primitive key/value defaults and the zero-key hash.
	UFUNCTION()
	bool MapPrimitiveTypesDefaultEmpty()
	{
		FMapPrimitiveKey Key;
		FMapPrimitiveValue Value;
		if (Key.ID != 0)
		{
			return false;
		}
		if (Key.Tag != n"")
		{
			return false;
		}
		if (Value.Score != 0)
		{
			return false;
		}
		if (Value.Label.Len() != 0)
		{
			return false;
		}
		return Key.Hash() == uint32(0);
	}

	// Observe equality across matching and differing IDs.
	UFUNCTION()
	bool MapPrimitiveTypesEqualityBoundary()
	{
		FMapPrimitiveKey A;
		A.ID = 1;
		A.Tag = n"Alpha";
		FMapPrimitiveKey B;
		B.ID = 1;
		B.Tag = n"Alpha";
		FMapPrimitiveKey C;
		C.ID = 2;
		C.Tag = n"Beta";
		bool Same = (A == B);
		if (!Same)
		{
			return false;
		}
		bool Different = (A == C);
		if (Different)
		{
			return false;
		}
		return A.Hash() == B.Hash();
	}

	// Observe a zeroed value Score.
	UFUNCTION()
	int MapPrimitiveTypesValueScoreBoundary()
	{
		FMapPrimitiveValue Value;
		Value.Score = 0;
		Value.Label = "";
		return Value.Score;
	}
}
/** @end */

/**
 * @begin reloadable-capability-struct-with-hash
 * @summary Hot-reload Before: FReloadableCapabilityStruct publishes opEquals, Hash, and ToString. C++ freezes this identical+hash capability set on the original version.
 * @topic Deferred
 */
USTRUCT()
struct FReloadableCapabilityStruct
{
	UPROPERTY()
	int Value = 1;

	// Compare two instances by Value.
	bool opEquals(const FReloadableCapabilityStruct&in Other) const
	{
		return Value == Other.Value;
	}

	// Hash the instance as Value + 7.
	uint32 Hash() const
	{
		return uint32(Value + 7);
	}

	// Format the capability set as a fixed string.
	FString ToString() const
	{
		return "HasAllCapabilities";
	}
};

namespace UStructTest
{
	// Observe the V1 defaults, hash, ToString, and equality.
	UFUNCTION()
	bool NominalCapabilities()
	{
		FReloadableCapabilityStruct First;
		FReloadableCapabilityStruct Second;
		if (First.Value != 1)
		{
			return false;
		}
		if (First.Hash() != uint32(8))
		{
			return false;
		}
		if (First.ToString() != "HasAllCapabilities")
		{
			return false;
		}
		return First.opEquals(Second);
	}

	// Observe the zero-value hash boundary.
	UFUNCTION()
	bool ZeroHashBoundary()
	{
		FReloadableCapabilityStruct Empty;
		Empty.Value = 0;
		if (Empty.Hash() != uint32(7))
		{
			return false;
		}
		return Empty.ToString() == "HasAllCapabilities";
	}

	// Observe copy independence and inequality after mutation.
	UFUNCTION()
	bool CopyIndependenceAndInequality()
	{
		FReloadableCapabilityStruct Original;
		FReloadableCapabilityStruct Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 1)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return !Original.opEquals(Copy);
	}
}
/** @end */

/**
 * @begin reloadable-capability-struct-without-hash
 * @summary Hot-reload After: FReloadableCapabilityStruct drops opEquals and Hash and keeps ToString only. C++ clears identical+hash capabilities on this version.
 */
USTRUCT()
struct FReloadableCapabilityStruct
{
	UPROPERTY()
	int Value = 2;

	UPROPERTY()
	int AddedValue = 9;

	// Format the reduced capability set as a fixed string.
	FString ToString() const
	{
		return "ToStringOnly";
	}
};

namespace UStructTest
{
	// Observe the V2 defaults and ToString.
	UFUNCTION()
	bool NominalToStringOnly()
	{
		FReloadableCapabilityStruct Reloaded;
		if (Reloaded.Value != 2)
		{
			return false;
		}
		if (Reloaded.AddedValue != 9)
		{
			return false;
		}
		return Reloaded.ToString() == "ToStringOnly";
	}

	// Observe the zero write boundary while ToString stays.
	UFUNCTION()
	bool ZeroBoundary()
	{
		FReloadableCapabilityStruct Reloaded;
		Reloaded.Value = 0;
		Reloaded.AddedValue = 0;
		if (Reloaded.Value != 0)
		{
			return false;
		}
		if (Reloaded.AddedValue != 0)
		{
			return false;
		}
		return Reloaded.ToString() == "ToStringOnly";
	}

	// Observe that copying the struct does not alias either member.
	UFUNCTION()
	bool CopyIndependence()
	{
		FReloadableCapabilityStruct Original;
		FReloadableCapabilityStruct Copy = Original;
		Copy.Value = 0;
		Copy.AddedValue = 0;
		if (Original.Value != 2)
		{
			return false;
		}
		if (Original.AddedValue != 9)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.AddedValue == 0;
	}
}
/** @end */

/**
 * @begin scope-construct-struct
 * @summary A plain script struct is not BlueprintType by default. C++ compiles FScopeConstructStruct and checks that UScriptStruct BlueprintType metadata is false.
 */
struct FScopeConstructStruct
{
	int Value = 7;
}

namespace UStructTest
{
	// Observe the default Value.
	UFUNCTION()
	int DefaultValue()
	{
		FScopeConstructStruct Scope;
		return Scope.Value;
	}

	// Observe the zero write boundary.
	UFUNCTION()
	int ZeroBoundary()
	{
		FScopeConstructStruct Scope;
		Scope.Value = 0;
		return Scope.Value;
	}

	// Observe that copying the struct does not alias it.
	UFUNCTION()
	bool CopyIndependence()
	{
		FScopeConstructStruct Original;
		FScopeConstructStruct Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 7)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin script-struct-hot-reload-version-chain-v1
 * @summary Hot-reload version chain V1: Value only. C++ freezes this layout and later GetNewestVersion reports the newest compiled version.
 */
USTRUCT()
struct FScriptStructHotReloadVersionChain
{
	UPROPERTY()
	int Value = 1;
};

namespace UStructTest
{
	// Observe the V1 default Value.
	UFUNCTION()
	int DefaultValue()
	{
		FScriptStructHotReloadVersionChain Chain;
		return Chain.Value;
	}

	// Observe the zero write boundary.
	UFUNCTION()
	int ZeroBoundary()
	{
		FScriptStructHotReloadVersionChain Chain;
		Chain.Value = 0;
		return Chain.Value;
	}

	// Observe that copying the struct does not alias it.
	UFUNCTION()
	bool CopyIndependence()
	{
		FScriptStructHotReloadVersionChain Original;
		FScriptStructHotReloadVersionChain Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 1)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin script-struct-hot-reload-version-chain-v2
 * @summary Hot-reload version chain V2: Value plus AddedValue. TailValue is still absent. C++ treats this as the first full-reload result.
 * @topic Deferred
 */
USTRUCT()
struct FScriptStructHotReloadVersionChain
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;
};

namespace UStructTest
{
	// Observe the V2 member defaults.
	UFUNCTION()
	bool Defaults()
	{
		FScriptStructHotReloadVersionChain Chain;
		if (Chain.Value != 1)
		{
			return false;
		}
		return Chain.AddedValue == 2;
	}

	// Observe the zero write boundary on both members.
	UFUNCTION()
	bool ZeroBoundary()
	{
		FScriptStructHotReloadVersionChain Chain;
		Chain.Value = 0;
		Chain.AddedValue = 0;
		if (Chain.Value != 0)
		{
			return false;
		}
		return Chain.AddedValue == 0;
	}

	// Observe that copying the struct does not alias either member.
	UFUNCTION()
	bool CopyIndependence()
	{
		FScriptStructHotReloadVersionChain Original;
		FScriptStructHotReloadVersionChain Copy = Original;
		Copy.Value = 0;
		Copy.AddedValue = 0;
		if (Original.Value != 1)
		{
			return false;
		}
		if (Original.AddedValue != 2)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.AddedValue == 0;
	}
}
/** @end */

/**
 * @begin script-struct-hot-reload-version-chain-v3
 * @summary Hot-reload version chain V3: Value, AddedValue, and TailValue. C++ treats this as the newest GetNewestVersion target after the second full reload.
 * @topic Deferred
 */
USTRUCT()
struct FScriptStructHotReloadVersionChain
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;

	UPROPERTY()
	int TailValue = 3;
};

namespace UStructTest
{
	// Observe the V3 member defaults.
	UFUNCTION()
	bool Defaults()
	{
		FScriptStructHotReloadVersionChain Chain;
		if (Chain.Value != 1)
		{
			return false;
		}
		if (Chain.AddedValue != 2)
		{
			return false;
		}
		return Chain.TailValue == 3;
	}

	// Observe the zero write boundary on every member.
	UFUNCTION()
	bool ZeroBoundary()
	{
		FScriptStructHotReloadVersionChain Chain;
		Chain.Value = 0;
		Chain.AddedValue = 0;
		Chain.TailValue = 0;
		if (Chain.Value != 0)
		{
			return false;
		}
		if (Chain.AddedValue != 0)
		{
			return false;
		}
		return Chain.TailValue == 0;
	}

	// Observe that copying the struct does not alias its members.
	UFUNCTION()
	bool CopyIndependence()
	{
		FScriptStructHotReloadVersionChain Original;
		FScriptStructHotReloadVersionChain Copy = Original;
		Copy.Value = 0;
		Copy.AddedValue = 0;
		Copy.TailValue = 0;
		if (Original.Value != 1)
		{
			return false;
		}
		if (Original.AddedValue != 2)
		{
			return false;
		}
		if (Original.TailValue != 3)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.TailValue == 0;
	}
}
/** @end */

/**
 * @begin stable-guid-struct-added-member
 * @summary Hot-reload After: the same FStableGuidStruct name with AddedValue. C++ keeps the custom GUID from the V1 layout while the new member appears.
 */
USTRUCT()
struct FStableGuidStruct
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int AddedValue = 2;
};

namespace UStructTest
{
	// Observe the V2 member defaults.
	UFUNCTION()
	bool Defaults()
	{
		FStableGuidStruct Stable;
		if (Stable.Value != 1)
		{
			return false;
		}
		return Stable.AddedValue == 2;
	}

	// Observe the zero write boundary on both members.
	UFUNCTION()
	bool ZeroBoundary()
	{
		FStableGuidStruct Stable;
		Stable.Value = 0;
		Stable.AddedValue = 0;
		if (Stable.Value != 0)
		{
			return false;
		}
		return Stable.AddedValue == 0;
	}

	// Observe that copying the struct does not alias either member.
	UFUNCTION()
	bool CopyIndependence()
	{
		FStableGuidStruct Original;
		FStableGuidStruct Copy = Original;
		Copy.Value = 0;
		Copy.AddedValue = 0;
		if (Original.Value != 1)
		{
			return false;
		}
		if (Original.AddedValue != 2)
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.AddedValue == 0;
	}
}
/** @end */

/**
 * @begin stable-guid-struct-baseline
 * @summary Hot-reload Before: FStableGuidStruct publishes a stable custom GUID. C++ keeps that GUID across a same-name reload. This file is the V1 layout.
 */
USTRUCT()
struct FStableGuidStruct
{
	UPROPERTY()
	int Value = 1;
};

namespace UStructTest
{
	// Observe the V1 default Value.
	UFUNCTION()
	int DefaultValue()
	{
		FStableGuidStruct Stable;
		return Stable.Value;
	}

	// Observe the zero write boundary.
	UFUNCTION()
	int ZeroBoundary()
	{
		FStableGuidStruct Stable;
		Stable.Value = 0;
		return Stable.Value;
	}

	// Observe that copying the struct does not alias it.
	UFUNCTION()
	bool CopyIndependence()
	{
		FStableGuidStruct Original;
		FStableGuidStruct Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 1)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin bool-struct-map-parameter-and-return
 * @summary TMap of bool to FStruct as value/in/out/inout/return. Find(false) Score 102 Label BoolValueFalse. Inout mutates true to 231. Empty count 0.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapPrimitiveKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapPrimitiveKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FMapPrimitiveValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class UCoverageStructMapPrimitiveKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapPrimitiveMatrixActor : AActor
{
	UPROPERTY()
	int BoolStructValueCount = 0;

	UPROPERTY()
	int BoolStructInCount = 0;

	UPROPERTY()
	TMap<bool, FMapPrimitiveValue> BoolStructInout;

	UPROPERTY()
	bool BoolStructValuePreserved = false;

	UPROPERTY()
	bool BoolStructInPreserved = false;

	UPROPERTY()
	bool BoolStructInoutSawOriginal = false;

	UPROPERTY()
	bool BoolStructInoutMutated = false;

	UPROPERTY()
	bool BoolStructReturnPreserved = false;

	UPROPERTY()
	int FloatStructValueCount = 0;

	UPROPERTY()
	int FloatStructInCount = 0;

	UPROPERTY()
	TMap<float, FMapPrimitiveValue> FloatStructInout;

	UPROPERTY()
	bool FloatStructValuePreserved = false;

	UPROPERTY()
	bool FloatStructInPreserved = false;

	UPROPERTY()
	bool FloatStructInoutSawOriginal = false;

	UPROPERTY()
	bool FloatStructInoutMutated = false;

	UPROPERTY()
	bool FloatStructReturnPreserved = false;

	UPROPERTY()
	int ObjectStructValueCount = 0;

	UPROPERTY()
	int ObjectStructInCount = 0;

	UPROPERTY()
	TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectStructInout;

	UPROPERTY()
	bool ObjectStructValuePreserved = false;

	UPROPERTY()
	bool ObjectStructInPreserved = false;

	UPROPERTY()
	bool ObjectStructInoutSawOriginal = false;

	UPROPERTY()
	bool ObjectStructInoutMutated = false;

	UPROPERTY()
	bool ObjectStructReturnPreserved = false;

	UPROPERTY()
	int StructBoolValueCount = 0;

	UPROPERTY()
	int StructBoolInCount = 0;

	UPROPERTY()
	TMap<FMapPrimitiveKey, bool> StructBoolInout;

	UPROPERTY()
	bool StructBoolValuePreserved = false;

	UPROPERTY()
	bool StructBoolInPreserved = false;

	UPROPERTY()
	bool StructBoolInoutSawOriginal = false;

	UPROPERTY()
	bool StructBoolInoutMutated = false;

	UPROPERTY()
	bool StructBoolReturnPreserved = false;

	UPROPERTY()
	int StructFloatValueCount = 0;

	UPROPERTY()
	int StructFloatInCount = 0;

	UPROPERTY()
	TMap<FMapPrimitiveKey, float> StructFloatInout;

	UPROPERTY()
	bool StructFloatValuePreserved = false;

	UPROPERTY()
	bool StructFloatInPreserved = false;

	UPROPERTY()
	bool StructFloatInoutSawOriginal = false;

	UPROPERTY()
	bool StructFloatInoutMutated = false;

	UPROPERTY()
	bool StructFloatReturnPreserved = false;

	// Build a primitive key from an id and tag.
	FMapPrimitiveKey MakeKey(int ID, FName Tag)
	{
		FMapPrimitiveKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a primitive value from a score and label.
	FMapPrimitiveValue MakeValue(int Score, FString Label)
	{
		FMapPrimitiveValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a UObject map key with Value.
	UCoverageStructMapPrimitiveKeyObject MakeObjectKey(int Value)
	{
		UCoverageStructMapPrimitiveKeyObject Object = Cast<UCoverageStructMapPrimitiveKeyObject>(NewObject(this, UCoverageStructMapPrimitiveKeyObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a bool-to-struct map by value and record Find(false) Score 102.
	UFUNCTION(BlueprintCallable)
	int CountBoolStructValue(TMap<bool, FMapPrimitiveValue> Items)
	{
		BoolStructValueCount = Items.Num();
		FMapPrimitiveValue Found;
		BoolStructValuePreserved =
			Items.Find(false, Found)
			&& Found.Score == 102
			&& Found.Label == "BoolValueFalse";
		return BoolStructValueCount;
	}

	// Count a const bool-to-struct map as &in and record Find(true) Score 111.
	UFUNCTION(BlueprintCallable)
	int CountBoolStructIn(const TMap<bool, FMapPrimitiveValue>&in Items)
	{
		BoolStructInCount = Items.Num();
		FMapPrimitiveValue Found;
		BoolStructInPreserved =
			Items.Find(true, Found)
			&& Found.Score == 111
			&& Found.Label == "BoolInTrue";
		return BoolStructInCount;
	}

	// Fill an &out bool-to-struct map with true/false values.
	UFUNCTION(BlueprintCallable)
	void FillBoolStructOut(TMap<bool, FMapPrimitiveValue>&out Items)
	{
		Items.Add(true, MakeValue(121, "BoolOutTrue"));
		Items.Add(false, MakeValue(122, "BoolOutFalse"));
	}

	// Mutate an &inout bool-to-struct map, rewriting true to 231.
	UFUNCTION(BlueprintCallable)
	void MutateBoolStructInout(TMap<bool, FMapPrimitiveValue>&inout Items)
	{
		FMapPrimitiveValue Found;
		BoolStructInoutSawOriginal =
			Items.Find(true, Found)
			&& Found.Score == 131
			&& Found.Label == "BoolInoutTrue";
		Items.Add(true, MakeValue(231, "BoolInoutMutated"));
		Items.Add(false, MakeValue(232, "BoolInoutAdded"));
		BoolStructInout = Items;

		FMapPrimitiveValue Mutated;
		BoolStructInoutMutated =
			Items.Find(true, Mutated)
			&& Mutated.Score == 231
			&& Mutated.Label == "BoolInoutMutated";
	}

	// Return a bool-to-struct map and record Find(false) Score 142.
	UFUNCTION(BlueprintCallable)
	TMap<bool, FMapPrimitiveValue> ReturnBoolStruct()
	{
		TMap<bool, FMapPrimitiveValue> Items;
		Items.Add(true, MakeValue(141, "BoolReturnTrue"));
		Items.Add(false, MakeValue(142, "BoolReturnFalse"));

		FMapPrimitiveValue Found;
		BoolStructReturnPreserved =
			Items.Find(false, Found)
			&& Found.Score == 142
			&& Found.Label == "BoolReturnFalse";
		return Items;
	}

	// Observe empty bool-to-struct counts and default flags.
	UFUNCTION()
	bool BoolStructDefaultEmpty()
	{
		TMap<bool, FMapPrimitiveValue> Empty;
		if (CountBoolStructValue(Empty) != 0)
		{
			return false;
		}
		if (BoolStructValuePreserved)
		{
			return false;
		}
		if (BoolStructInout.Num() != 0)
		{
			return false;
		}
		return FloatStructValueCount == 0;
	}

	// Observe nominal bool-to-struct value/in/out/inout/return.
	UFUNCTION()
	bool BoolStructNominalMatrix()
	{
		TMap<bool, FMapPrimitiveValue> ValueItems;
		ValueItems.Add(true, MakeValue(101, "BoolValueTrue"));
		ValueItems.Add(false, MakeValue(102, "BoolValueFalse"));
		TMap<bool, FMapPrimitiveValue> InItems;
		InItems.Add(true, MakeValue(111, "BoolInTrue"));
		TMap<bool, FMapPrimitiveValue> OutItems;
		FillBoolStructOut(OutItems);
		TMap<bool, FMapPrimitiveValue> InoutItems;
		InoutItems.Add(true, MakeValue(131, "BoolInoutTrue"));
		MutateBoolStructInout(InoutItems);
		TMap<bool, FMapPrimitiveValue> Returned = ReturnBoolStruct();
		FMapPrimitiveValue Found;
		if (CountBoolStructValue(ValueItems) != 2)
		{
			return false;
		}
		if (!BoolStructValuePreserved)
		{
			return false;
		}
		if (CountBoolStructIn(InItems) != 1)
		{
			return false;
		}
		if (!BoolStructInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!BoolStructInoutSawOriginal)
		{
			return false;
		}
		if (!BoolStructInoutMutated)
		{
			return false;
		}
		if (!BoolStructReturnPreserved)
		{
			return false;
		}
		if (!Returned.Find(false, Found))
		{
			return false;
		}
		return Found.Score == 142;
	}

	// Observe Find(false) on a single-entry map.
	UFUNCTION()
	bool BoolStructFalseKeyBoundary()
	{
		TMap<bool, FMapPrimitiveValue> Items;
		Items.Add(false, MakeValue(102, "BoolValueFalse"));
		if (CountBoolStructValue(Items) != 1)
		{
			return false;
		}
		return BoolStructValuePreserved;
	}
}
/** @end */

/**
 * @begin deep-nested-struct-integer-members
 * @summary Three-level Root.Middle.Inner integer defaults. C++ reads those nested paths on the actor. Keep the UPROPERTY names on FInnermost, FMiddleLayer, and FOutermost.
 */
USTRUCT()
struct FInnermost
{
	UPROPERTY()
	int8 Int8Value = 7;

	UPROPERTY()
	uint64 UInt64Value = 999999999;
}

USTRUCT()
struct FMiddleLayer
{
	UPROPERTY()
	FInnermost Inner;

	UPROPERTY()
	int16 Int16Value = 777;
}

USTRUCT()
struct FOutermost
{
	UPROPERTY()
	FMiddleLayer Middle;

	UPROPERTY()
	int Int32Value = 12345;
}

UCLASS()
class ACoverageDeepNestedActor : AActor
{
	UPROPERTY()
	FOutermost Root;

	// Observe three-level nested defaults.
	UFUNCTION()
	bool DeepNestedDefaults()
	{
		FOutermost LocalRoot;
		if (LocalRoot.Middle.Inner.Int8Value != 7)
		{
			return false;
		}
		if (LocalRoot.Middle.Inner.UInt64Value != 999999999)
		{
			return false;
		}
		if (LocalRoot.Middle.Int16Value != 777)
		{
			return false;
		}
		return LocalRoot.Int32Value == 12345;
	}

	// Observe that copying the outermost struct does not alias nested members.
	UFUNCTION()
	bool DeepNestedCopyIndependence()
	{
		FOutermost Original;
		FOutermost Copy = Original;
		Copy.Middle.Inner.Int8Value = -100;
		Copy.Int32Value = 0;
		if (Original.Middle.Inner.Int8Value != 7)
		{
			return false;
		}
		if (Original.Int32Value != 12345)
		{
			return false;
		}
		if (Copy.Middle.Inner.Int8Value != -100)
		{
			return false;
		}
		return Copy.Int32Value == 0;
	}
}
/** @end */

/**
 * @begin empty-container-array-and-int-map-call-shapes
 * @summary Empty USTRUCT TArray and TMap<int,FStruct> UFUNCTION call shapes. C++ counts, fills, mutates, and returns those containers.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FEmptyContainerStruct
{
	// Empty structs compare equal.
	bool opEquals(const FEmptyContainerStruct&in Other) const
	{
		return true;
	}

	// Hash empty structs as the constant 17.
	uint32 Hash() const
	{
		return 17;
	}
}

UCLASS()
class ACoverageEmptyStructContainerActor : AActor
{
	UPROPERTY()
	int ArrayValueCount = 0;

	UPROPERTY()
	int ArrayInCount = 0;

	UPROPERTY()
	TArray<FEmptyContainerStruct> ArrayInout;

	UPROPERTY()
	int MapValueCount = 0;

	UPROPERTY()
	int MapInCount = 0;

	UPROPERTY()
	TMap<int, FEmptyContainerStruct> MapInout;

	// Build a default empty container struct.
	FEmptyContainerStruct MakeEmpty()
	{
		FEmptyContainerStruct Item;
		return Item;
	}

	// Count a by-value empty-struct array.
	UFUNCTION(BlueprintCallable)
	int CountArrayValue(TArray<FEmptyContainerStruct> Items)
	{
		ArrayValueCount = Items.Num();
		return ArrayValueCount;
	}

	// Count a const-in empty-struct array.
	UFUNCTION(BlueprintCallable)
	int CountArrayIn(const TArray<FEmptyContainerStruct>&in Items)
	{
		ArrayInCount = Items.Num();
		return ArrayInCount;
	}

	// Fill an out empty-struct array with two items.
	UFUNCTION(BlueprintCallable)
	void FillArrayOut(TArray<FEmptyContainerStruct>&out Items)
	{
		Items.Add(MakeEmpty());
		Items.Add(MakeEmpty());
	}

	// Append one empty struct to an inout array.
	UFUNCTION(BlueprintCallable)
	void MutateArrayInout(TArray<FEmptyContainerStruct>&inout Items)
	{
		Items.Add(MakeEmpty());
		ArrayInout = Items;
	}

	// Return an array of two empty structs.
	UFUNCTION(BlueprintCallable)
	TArray<FEmptyContainerStruct> ReturnArray()
	{
		TArray<FEmptyContainerStruct> Items;
		Items.Add(MakeEmpty());
		Items.Add(MakeEmpty());
		return Items;
	}

	// Count a by-value int-to-empty map.
	UFUNCTION(BlueprintCallable)
	int CountMapValue(TMap<int, FEmptyContainerStruct> Items)
	{
		MapValueCount = Items.Num();
		return MapValueCount;
	}

	// Count a const-in int-to-empty map.
	UFUNCTION(BlueprintCallable)
	int CountMapIn(const TMap<int, FEmptyContainerStruct>&in Items)
	{
		MapInCount = Items.Num();
		return MapInCount;
	}

	// Fill an out int-to-empty map with two entries.
	UFUNCTION(BlueprintCallable)
	void FillMapOut(TMap<int, FEmptyContainerStruct>&out Items)
	{
		Items.Add(10, MakeEmpty());
		Items.Add(11, MakeEmpty());
	}

	// Append one int-to-empty entry to an inout map.
	UFUNCTION(BlueprintCallable)
	void MutateMapInout(TMap<int, FEmptyContainerStruct>&inout Items)
	{
		Items.Add(12, MakeEmpty());
		MapInout = Items;
	}

	// Return an int-to-empty map with two entries.
	UFUNCTION(BlueprintCallable)
	TMap<int, FEmptyContainerStruct> ReturnMap()
	{
		TMap<int, FEmptyContainerStruct> Items;
		Items.Add(20, MakeEmpty());
		Items.Add(21, MakeEmpty());
		return Items;
	}

	// Observe that a local empty-struct array has Num 0.
	UFUNCTION()
	int ArrayValueEmptyDefault()
	{
		TArray<FEmptyContainerStruct> Items;
		return Items.Num();
	}

	// Observe two MakeEmpty adds on an array.
	UFUNCTION()
	int ArrayValueTwoItems()
	{
		TArray<FEmptyContainerStruct> Items;
		FEmptyContainerStruct Item;
		Items.Add(Item);
		Items.Add(Item);
		return Items.Num();
	}

	// Observe that a local int-to-empty map has Num 0.
	UFUNCTION()
	int MapValueEmptyDefault()
	{
		TMap<int, FEmptyContainerStruct> Items;
		return Items.Num();
	}

	// Observe two int-to-empty map inserts.
	UFUNCTION()
	int MapValueTwoItems()
	{
		TMap<int, FEmptyContainerStruct> Items;
		FEmptyContainerStruct Item;
		Items.Add(20, Item);
		Items.Add(21, Item);
		return Items.Num();
	}

	// Observe that copying an empty-struct array does not alias it.
	UFUNCTION()
	bool ArrayCopyIndependence()
	{
		TArray<FEmptyContainerStruct> Original;
		FEmptyContainerStruct Item;
		Original.Add(Item);
		TArray<FEmptyContainerStruct> Copy = Original;
		Copy.Add(Item);
		if (Original.Num() != 1)
		{
			return false;
		}
		return Copy.Num() == 2;
	}
}
/** @end */

/**
 * @begin empty-container-member-shapes
 * @summary An empty USTRUCT stored as TArray/TMap/TSet members. C++ reflects those properties; spawn defaults Num 0 before BeginPlay. Keep EmptyArray, IntToEmpty, EmptyToInt, EmptyToEmpty, and EmptySet.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FEmptyContainerStruct
{
	// Empty structs compare equal.
	bool opEquals(const FEmptyContainerStruct&in Other) const
	{
		return true;
	}

	// Hash empty structs as the constant 17.
	uint32 Hash() const
	{
		return 17;
	}
}

UCLASS()
class ACoverageEmptyStructContainerActor : AActor
{
	UPROPERTY()
	TArray<FEmptyContainerStruct> EmptyArray;

	UPROPERTY()
	TMap<int, FEmptyContainerStruct> IntToEmpty;

	UPROPERTY()
	TMap<FEmptyContainerStruct, int> EmptyToInt;

	UPROPERTY()
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> EmptyToEmpty;

	UPROPERTY()
	TSet<FEmptyContainerStruct> EmptySet;

	UPROPERTY()
	int ArrayValueCount = 0;

	UPROPERTY()
	int ArrayInCount = 0;

	UPROPERTY()
	TArray<FEmptyContainerStruct> ArrayInout;

	UPROPERTY()
	int MapValueCount = 0;

	UPROPERTY()
	int MapInCount = 0;

	UPROPERTY()
	TMap<int, FEmptyContainerStruct> MapInout;

	UPROPERTY()
	int StructKeyMapValueCount = 0;

	UPROPERTY()
	int StructKeyMapInCount = 0;

	UPROPERTY()
	TMap<FEmptyContainerStruct, int> StructKeyMapInout;

	UPROPERTY()
	TMap<FEmptyContainerStruct, int> StructKeyMapOut;

	UPROPERTY()
	int StructStructMapValueCount = 0;

	UPROPERTY()
	int StructStructMapInCount = 0;

	UPROPERTY()
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> StructStructMapInout;

	UPROPERTY()
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> StructStructMapOut;

	UPROPERTY()
	int SetValueCount = 0;

	UPROPERTY()
	int SetInCount = 0;

	UPROPERTY()
	TSet<FEmptyContainerStruct> SetInout;

	UPROPERTY()
	bool EmptySetDeduplicated = false;

	UPROPERTY()
	bool EmptyKeyMapOverwrote = false;

	UPROPERTY()
	bool EmptyKeyMapInFound = false;

	UPROPERTY()
	bool EmptyStructStructMapFound = false;

	UPROPERTY()
	bool EmptyStructStructMapInFound = false;

	// Observe that a local empty-struct array has Num 0.
	UFUNCTION()
	int EmptyArrayDefaultNum()
	{
		TArray<FEmptyContainerStruct> LocalEmptyArray;
		return LocalEmptyArray.Num();
	}

	// Observe that a local int-to-empty map has Num 0.
	UFUNCTION()
	int EmptyMapDefaultNum()
	{
		TMap<int, FEmptyContainerStruct> LocalIntToEmpty;
		return LocalIntToEmpty.Num();
	}

	// Observe that a local empty-struct set has Num 0.
	UFUNCTION()
	int EmptySetDefaultNum()
	{
		TSet<FEmptyContainerStruct> LocalEmptySet;
		return LocalEmptySet.Num();
	}

	// Observe that two empty structs compare equal.
	UFUNCTION()
	bool EmptyStructEqualsAlwaysTrue()
	{
		FEmptyContainerStruct Left;
		FEmptyContainerStruct Right;
		return Left.opEquals(Right);
	}

	// Observe the constant empty-struct hash.
	UFUNCTION()
	uint32 EmptyStructHash()
	{
		FEmptyContainerStruct Item;
		return Item.Hash();
	}

	// Observe that adding two equivalent empty structs to a set collapses to 1.
	UFUNCTION()
	bool EmptySetDedupBoundary()
	{
		TSet<FEmptyContainerStruct> LocalEmptySet;
		FEmptyContainerStruct Item;
		LocalEmptySet.Add(Item);
		LocalEmptySet.Add(Item);
		if (LocalEmptySet.Num() != 1)
		{
			return false;
		}
		return LocalEmptySet.Contains(Item);
	}
}
/** @end */

/**
 * @begin empty-container-set-call-shapes
 * @summary Empty USTRUCT TSet call shapes plus BeginPlay fills of array/map/set members. C++ reads EmptySetDeduplicated after BeginPlay. Keep EmptyArray, IntToEmpty, EmptyToInt, EmptyToEmpty, EmptySet, and the.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FEmptyContainerStruct
{
	// Empty structs compare equal.
	bool opEquals(const FEmptyContainerStruct&in Other) const
	{
		return true;
	}

	// Hash empty structs as the constant 17.
	uint32 Hash() const
	{
		return 17;
	}
}

UCLASS()
class ACoverageEmptyStructContainerActor : AActor
{
	UPROPERTY()
	TArray<FEmptyContainerStruct> EmptyArray;

	UPROPERTY()
	TMap<int, FEmptyContainerStruct> IntToEmpty;

	UPROPERTY()
	TMap<FEmptyContainerStruct, int> EmptyToInt;

	UPROPERTY()
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> EmptyToEmpty;

	UPROPERTY()
	TSet<FEmptyContainerStruct> EmptySet;

	UPROPERTY()
	int SetValueCount = 0;

	UPROPERTY()
	int SetInCount = 0;

	UPROPERTY()
	TSet<FEmptyContainerStruct> SetInout;

	UPROPERTY()
	bool EmptySetDeduplicated = false;

	// Build a default empty container struct.
	FEmptyContainerStruct MakeEmpty()
	{
		FEmptyContainerStruct Item;
		return Item;
	}

	// Count a by-value empty-struct set and record Num==1 as EmptySetDeduplicated.
	UFUNCTION(BlueprintCallable)
	int CountSetValue(TSet<FEmptyContainerStruct> Items)
	{
		SetValueCount = Items.Num();
		EmptySetDeduplicated = Items.Num() == 1 && Items.Contains(MakeEmpty());
		return SetValueCount;
	}

	// Count a const-in empty-struct set.
	UFUNCTION(BlueprintCallable)
	int CountSetIn(const TSet<FEmptyContainerStruct>&in Items)
	{
		SetInCount = Items.Num();
		return SetInCount;
	}

	// Fill an out empty-struct set with one item.
	UFUNCTION(BlueprintCallable)
	void FillSetOut(TSet<FEmptyContainerStruct>&out Items)
	{
		Items.Add(MakeEmpty());
	}

	// Append one empty struct to an inout set.
	UFUNCTION(BlueprintCallable)
	void MutateSetInout(TSet<FEmptyContainerStruct>&inout Items)
	{
		Items.Add(MakeEmpty());
		SetInout = Items;
	}

	// Return a set containing one empty struct.
	UFUNCTION(BlueprintCallable)
	TSet<FEmptyContainerStruct> ReturnSet()
	{
		TSet<FEmptyContainerStruct> Items;
		Items.Add(MakeEmpty());
		return Items;
	}

	// WorldStory: BeginPlay fills array/map/set members, including empty-key overwrite.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EmptyArray.Add(MakeEmpty());
		EmptyArray.Add(MakeEmpty());

		IntToEmpty.Add(1, MakeEmpty());
		IntToEmpty.Add(2, MakeEmpty());

		EmptyToInt.Add(MakeEmpty(), 100);
		EmptyToInt.Add(MakeEmpty(), 200);

		EmptyToEmpty.Add(MakeEmpty(), MakeEmpty());
		EmptyToEmpty.Add(MakeEmpty(), MakeEmpty());

		EmptySet.Add(MakeEmpty());
		EmptySet.Add(MakeEmpty());
	}

	// Observe that a local empty-struct set has Num 0.
	UFUNCTION()
	int SetEmptyDefault()
	{
		TSet<FEmptyContainerStruct> Items;
		return Items.Num();
	}

	// Observe that two equivalent empty structs collapse to one set element.
	UFUNCTION()
	bool SetDedupBoundary()
	{
		TSet<FEmptyContainerStruct> Items;
		FEmptyContainerStruct Item;
		Items.Add(Item);
		Items.Add(Item);
		if (Items.Num() != 1)
		{
			return false;
		}
		return Items.Contains(Item);
	}

	// Observe two empty-struct array adds.
	UFUNCTION()
	int ArrayTwoValueAdds()
	{
		TArray<FEmptyContainerStruct> Items;
		FEmptyContainerStruct Item;
		Items.Add(Item);
		Items.Add(Item);
		return Items.Num();
	}

	// Observe that two equivalent empty keys overwrite so Find yields 200.
	UFUNCTION()
	bool MapKeyOverwriteBoundary()
	{
		TMap<FEmptyContainerStruct, int> Items;
		FEmptyContainerStruct Key;
		Items.Add(Key, 100);
		Items.Add(Key, 200);
		int Found = 0;
		if (Items.Num() != 1)
		{
			return false;
		}
		if (!Items.Find(Key, Found))
		{
			return false;
		}
		return Found == 200;
	}
}
/** @end */

/**
 * @begin empty-container-struct-key-map-call-shapes
 * @summary Empty USTRUCT as a TMap key and as a struct-to-struct map. Equivalent empty keys overwrite so Num is 1. Keep the Count/Fill/Mutate/Return UFUNCTION names.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FEmptyContainerStruct
{
	// Empty structs compare equal.
	bool opEquals(const FEmptyContainerStruct&in Other) const
	{
		return true;
	}

	// Hash empty structs as the constant 17.
	uint32 Hash() const
	{
		return 17;
	}
}

UCLASS()
class ACoverageEmptyStructContainerActor : AActor
{
	UPROPERTY()
	int StructKeyMapValueCount = 0;

	UPROPERTY()
	int StructKeyMapInCount = 0;

	UPROPERTY()
	TMap<FEmptyContainerStruct, int> StructKeyMapInout;

	UPROPERTY()
	TMap<FEmptyContainerStruct, int> StructKeyMapOut;

	UPROPERTY()
	int StructStructMapValueCount = 0;

	UPROPERTY()
	int StructStructMapInCount = 0;

	UPROPERTY()
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> StructStructMapInout;

	UPROPERTY()
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> StructStructMapOut;

	UPROPERTY()
	bool EmptyKeyMapOverwrote = false;

	UPROPERTY()
	bool EmptyKeyMapInFound = false;

	UPROPERTY()
	bool EmptyStructStructMapFound = false;

	UPROPERTY()
	bool EmptyStructStructMapInFound = false;

	// Build a default empty container struct.
	FEmptyContainerStruct MakeEmpty()
	{
		FEmptyContainerStruct Item;
		return Item;
	}

	// Count a by-value empty-struct-key map and record overwrite of value 200.
	UFUNCTION(BlueprintCallable)
	int CountStructKeyMapValue(TMap<FEmptyContainerStruct, int> Items)
	{
		StructKeyMapValueCount = Items.Num();
		int Found = 0;
		EmptyKeyMapOverwrote = Items.Find(MakeEmpty(), Found) && Found == 200;
		return StructKeyMapValueCount;
	}

	// Count a const-in empty-struct-key map and record find of value 220.
	UFUNCTION(BlueprintCallable)
	int CountStructKeyMapIn(const TMap<FEmptyContainerStruct, int>&in Items)
	{
		StructKeyMapInCount = Items.Num();
		int Found = 0;
		EmptyKeyMapInFound = Items.Find(MakeEmpty(), Found) && Found == 220;
		return StructKeyMapInCount;
	}

	// Fill an out empty-struct-key map with one entry.
	UFUNCTION(BlueprintCallable)
	void FillStructKeyMapOut(TMap<FEmptyContainerStruct, int>&out Items)
	{
		Items.Add(MakeEmpty(), 500);
		StructKeyMapOut = Items;
	}

	// Append one empty-struct-key entry to an inout map.
	UFUNCTION(BlueprintCallable)
	void MutateStructKeyMapInout(TMap<FEmptyContainerStruct, int>&inout Items)
	{
		Items.Add(MakeEmpty(), 300);
		StructKeyMapInout = Items;
	}

	// Return an empty-struct-key map with value 400.
	UFUNCTION(BlueprintCallable)
	TMap<FEmptyContainerStruct, int> ReturnStructKeyMap()
	{
		TMap<FEmptyContainerStruct, int> Items;
		Items.Add(MakeEmpty(), 400);
		return Items;
	}

	// Count a by-value struct-to-struct map and record Find of the empty key.
	UFUNCTION(BlueprintCallable)
	int CountStructStructMapValue(TMap<FEmptyContainerStruct, FEmptyContainerStruct> Items)
	{
		StructStructMapValueCount = Items.Num();
		FEmptyContainerStruct Found;
		EmptyStructStructMapFound = Items.Find(MakeEmpty(), Found);
		return StructStructMapValueCount;
	}

	// Count a const-in struct-to-struct map and record Find of the empty key.
	UFUNCTION(BlueprintCallable)
	int CountStructStructMapIn(const TMap<FEmptyContainerStruct, FEmptyContainerStruct>&in Items)
	{
		StructStructMapInCount = Items.Num();
		FEmptyContainerStruct Found;
		EmptyStructStructMapInFound = Items.Find(MakeEmpty(), Found);
		return StructStructMapInCount;
	}

	// Fill an out struct-to-struct map with one empty-to-empty entry.
	UFUNCTION(BlueprintCallable)
	void FillStructStructMapOut(TMap<FEmptyContainerStruct, FEmptyContainerStruct>&out Items)
	{
		Items.Add(MakeEmpty(), MakeEmpty());
		StructStructMapOut = Items;
	}

	// Append one empty-to-empty entry to an inout map.
	UFUNCTION(BlueprintCallable)
	void MutateStructStructMapInout(TMap<FEmptyContainerStruct, FEmptyContainerStruct>&inout Items)
	{
		Items.Add(MakeEmpty(), MakeEmpty());
		StructStructMapInout = Items;
	}

	// Return a struct-to-struct map with one empty-to-empty entry.
	UFUNCTION(BlueprintCallable)
	TMap<FEmptyContainerStruct, FEmptyContainerStruct> ReturnStructStructMap()
	{
		TMap<FEmptyContainerStruct, FEmptyContainerStruct> Items;
		Items.Add(MakeEmpty(), MakeEmpty());
		return Items;
	}

	// Observe that a local empty-struct-key map has Num 0.
	UFUNCTION()
	int StructKeyMapEmptyDefault()
	{
		TMap<FEmptyContainerStruct, int> Items;
		return Items.Num();
	}

	// Observe that two equivalent empty keys overwrite so Num is 1 and Find is 200.
	UFUNCTION()
	int StructKeyMapOverwriteBoundary()
	{
		TMap<FEmptyContainerStruct, int> Items;
		FEmptyContainerStruct Key;
		Items.Add(Key, 100);
		Items.Add(Key, 200);
		int Found = 0;
		if (Items.Num() != 1)
		{
			return 0;
		}
		if (!Items.Find(Key, Found))
		{
			return 0;
		}
		if (Found != 200)
		{
			return 0;
		}
		return 1;
	}

	// Observe that a local struct-to-struct map has Num 0.
	UFUNCTION()
	int StructStructMapEmptyDefault()
	{
		TMap<FEmptyContainerStruct, FEmptyContainerStruct> Items;
		return Items.Num();
	}

	// Observe Find of an empty-to-empty map entry.
	UFUNCTION()
	bool StructStructMapFindBoundary()
	{
		TMap<FEmptyContainerStruct, FEmptyContainerStruct> Items;
		FEmptyContainerStruct Key;
		Items.Add(Key, Key);
		FEmptyContainerStruct Found;
		if (!Items.Find(Key, Found))
		{
			return false;
		}
		return Items.Num() == 1;
	}
}
/** @end */

/**
 * @begin f-instanced-struct-coverage-semantics
 * @summary FInstancedStruct Reset, array storage, and EchoPayload on an actor. C++ compiles the module, spawns, and VerifyByPath bResetInvalid. Keep the UPROPERTY names Payload, Payloads, and bResetInvalid.
 * @topic BeginPlay
 */
USTRUCT()
struct FInstancedStructPayload
{
	UPROPERTY()
	int Value = 42;
}

UCLASS()
class AInstancedStructCoverageActor : AActor
{
	UPROPERTY()
	FInstancedStruct Payload;

	UPROPERTY()
	TArray<FInstancedStruct> Payloads;

	UPROPERTY()
	bool bResetInvalid = false;

	// Echo an instanced struct through a UFUNCTION return slot.
	UFUNCTION()
	FInstancedStruct EchoPayload(FInstancedStruct Input)
	{
		return Input;
	}

	// WorldStory: BeginPlay resets Payload, stores it, and records invalidity.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Payload.Reset();
		Payloads.Add(Payload);
		bResetInvalid = !Payload.IsValid() && Payloads.Num() == 1;
	}

	// Observe the local-construct empty vector before BeginPlay.
	UFUNCTION()
	bool InstancedStructDefaultEmpty()
	{
		if (bResetInvalid != false)
		{
			return false;
		}
		if (Payloads.Num() != 0)
		{
			return false;
		}
		return !Payload.IsValid();
	}

	// Observe that echoing an empty instanced struct stays invalid.
	UFUNCTION()
	bool InstancedStructEchoEmptyBoundary()
	{
		FInstancedStruct Empty;
		FInstancedStruct Echoed = EchoPayload(Empty);
		if (Empty.IsValid())
		{
			return false;
		}
		return !Echoed.IsValid();
	}

	// Observe Reset plus array storage producing the invalid-shape flag.
	UFUNCTION()
	bool InstancedStructResetInvalidShape()
	{
		Payload.Reset();
		Payloads.Add(Payload);
		bResetInvalid = !Payload.IsValid() && Payloads.Num() == 1;
		return bResetInvalid == true;
	}
}
/** @end */

/**
 * @begin flat-struct-integer-members
 * @summary A flat USTRUCT holding all eight integer widths as UPROPERTY members. C++ reads StructData.* by path. Keep the UPROPERTY names on FFlatIntData.
 */
USTRUCT()
struct FFlatIntData
{
	UPROPERTY()
	int8 Int8Value = 10;

	UPROPERTY()
	int16 Int16Value = 1000;

	UPROPERTY()
	int Int32Value = 100000;

	UPROPERTY()
	int64 Int64Value = 10000000000;

	UPROPERTY()
	uint8 UInt8Value = 255;

	UPROPERTY()
	uint16 UInt16Value = 65000;

	UPROPERTY()
	uint UInt32Value = 4000000000;

	UPROPERTY()
	uint64 UInt64Value = 18000000000000000000;
}

UCLASS()
class ACoverageFlatStructActor : AActor
{
	UPROPERTY()
	FFlatIntData StructData;

	// Observe the eight integer-width defaults.
	UFUNCTION()
	bool FlatIntDefaults()
	{
		FFlatIntData LocalData;
		if (LocalData.Int8Value != 10)
		{
			return false;
		}
		if (LocalData.Int16Value != 1000)
		{
			return false;
		}
		if (LocalData.Int32Value != 100000)
		{
			return false;
		}
		if (LocalData.Int64Value != 10000000000)
		{
			return false;
		}
		if (LocalData.UInt8Value != 255)
		{
			return false;
		}
		if (LocalData.UInt16Value != 65000)
		{
			return false;
		}
		if (LocalData.UInt32Value != 4000000000)
		{
			return false;
		}
		return LocalData.UInt64Value == 18000000000000000000;
	}

	// Observe that copying the flat struct does not alias selected widths.
	UFUNCTION()
	bool FlatIntCopyIndependence()
	{
		FFlatIntData Original;
		FFlatIntData Copy = Original;
		Copy.Int32Value = 0;
		Copy.UInt8Value = 0;
		if (Original.Int32Value != 100000)
		{
			return false;
		}
		if (Original.UInt8Value != 255)
		{
			return false;
		}
		if (Copy.Int32Value != 0)
		{
			return false;
		}
		return Copy.UInt8Value == 0;
	}
}
/** @end */

/**
 * @begin float-and-object-struct-map-parameter-and-return
 * @summary TMap of float to FStruct and UObject to FStruct as value/in/out/inout/return. Float 102.5 Score 102. Object key Value 202 Score 202. Empty 0.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapPrimitiveValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class UCoverageStructMapPrimitiveKeyObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapPrimitiveMatrixActor : AActor
{
	UPROPERTY()
	int FloatStructValueCount = 0;

	UPROPERTY()
	int FloatStructInCount = 0;

	UPROPERTY()
	TMap<float, FMapPrimitiveValue> FloatStructInout;

	UPROPERTY()
	bool FloatStructValuePreserved = false;

	UPROPERTY()
	bool FloatStructInPreserved = false;

	UPROPERTY()
	bool FloatStructInoutSawOriginal = false;

	UPROPERTY()
	bool FloatStructInoutMutated = false;

	UPROPERTY()
	bool FloatStructReturnPreserved = false;

	UPROPERTY()
	int ObjectStructValueCount = 0;

	UPROPERTY()
	int ObjectStructInCount = 0;

	UPROPERTY()
	TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectStructInout;

	UPROPERTY()
	bool ObjectStructValuePreserved = false;

	UPROPERTY()
	bool ObjectStructInPreserved = false;

	UPROPERTY()
	bool ObjectStructInoutSawOriginal = false;

	UPROPERTY()
	bool ObjectStructInoutMutated = false;

	UPROPERTY()
	bool ObjectStructReturnPreserved = false;

	// Build a primitive value from a score and label.
	FMapPrimitiveValue MakeValue(int Score, FString Label)
	{
		FMapPrimitiveValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a UObject map key with Value.
	UCoverageStructMapPrimitiveKeyObject MakeObjectKey(int Value)
	{
		UCoverageStructMapPrimitiveKeyObject Object = Cast<UCoverageStructMapPrimitiveKeyObject>(NewObject(this, UCoverageStructMapPrimitiveKeyObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a float-to-struct map by value and record Find(102.5) Score 102.
	UFUNCTION(BlueprintCallable)
	int CountFloatStructValue(TMap<float, FMapPrimitiveValue> Items)
	{
		FloatStructValueCount = Items.Num();
		FMapPrimitiveValue Found;
		FloatStructValuePreserved =
			Items.Find(102.5f, Found)
			&& Found.Score == 102
			&& Found.Label == "FloatValueB";
		return FloatStructValueCount;
	}

	// Count a const float-to-struct map as &in and record Find(112.5) Score 112.
	UFUNCTION(BlueprintCallable)
	int CountFloatStructIn(const TMap<float, FMapPrimitiveValue>&in Items)
	{
		FloatStructInCount = Items.Num();
		FMapPrimitiveValue Found;
		FloatStructInPreserved =
			Items.Find(112.5f, Found)
			&& Found.Score == 112
			&& Found.Label == "FloatInB";
		return FloatStructInCount;
	}

	// Fill an &out float-to-struct map with two keys.
	UFUNCTION(BlueprintCallable)
	void FillFloatStructOut(TMap<float, FMapPrimitiveValue>&out Items)
	{
		Items.Add(121.5f, MakeValue(121, "FloatOutA"));
		Items.Add(122.5f, MakeValue(122, "FloatOutB"));
	}

	// Mutate an &inout float-to-struct map, rewriting 131.5 to 231.
	UFUNCTION(BlueprintCallable)
	void MutateFloatStructInout(TMap<float, FMapPrimitiveValue>&inout Items)
	{
		FMapPrimitiveValue Found;
		FloatStructInoutSawOriginal =
			Items.Find(131.5f, Found)
			&& Found.Score == 131
			&& Found.Label == "FloatInoutA";
		Items.Add(131.5f, MakeValue(231, "FloatInoutMutated"));
		Items.Add(132.5f, MakeValue(232, "FloatInoutAdded"));
		FloatStructInout = Items;

		FMapPrimitiveValue Mutated;
		FloatStructInoutMutated =
			Items.Find(131.5f, Mutated)
			&& Mutated.Score == 231
			&& Mutated.Label == "FloatInoutMutated";
	}

	// Return a float-to-struct map and record Find(142.5) Score 142.
	UFUNCTION(BlueprintCallable)
	TMap<float, FMapPrimitiveValue> ReturnFloatStruct()
	{
		TMap<float, FMapPrimitiveValue> Items;
		Items.Add(141.5f, MakeValue(141, "FloatReturnA"));
		Items.Add(142.5f, MakeValue(142, "FloatReturnB"));

		FMapPrimitiveValue Found;
		FloatStructReturnPreserved =
			Items.Find(142.5f, Found)
			&& Found.Score == 142
			&& Found.Label == "FloatReturnB";
		return Items;
	}

	// Count an object-to-struct map by value and record key Value 202 Score 202.
	UFUNCTION(BlueprintCallable)
	int CountObjectStructValue(TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> Items)
	{
		ObjectStructValueCount = Items.Num();
		for (auto Element : Items)
		{
			UCoverageStructMapPrimitiveKeyObject Key = Element.GetKey();
			FMapPrimitiveValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 202 && Value.Score == 202 && Value.Label == "ObjectValueB")
			{
				ObjectStructValuePreserved = true;
			}
		}
		return ObjectStructValueCount;
	}

	// Count a const object-to-struct map as &in and record key Value 212 Score 212.
	UFUNCTION(BlueprintCallable)
	int CountObjectStructIn(const TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue>&in Items)
	{
		ObjectStructInCount = Items.Num();
		for (auto Element : Items)
		{
			UCoverageStructMapPrimitiveKeyObject Key = Element.GetKey();
			FMapPrimitiveValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 212 && Value.Score == 212 && Value.Label == "ObjectInB")
			{
				ObjectStructInPreserved = true;
			}
		}
		return ObjectStructInCount;
	}

	// Fill an &out object-to-struct map with two keys.
	UFUNCTION(BlueprintCallable)
	void FillObjectStructOut(TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue>&out Items)
	{
		Items.Add(MakeObjectKey(221), MakeValue(221, "ObjectOutA"));
		Items.Add(MakeObjectKey(222), MakeValue(222, "ObjectOutB"));
	}

	// Mutate an &inout object-to-struct map, rewriting key 231 to Score 331.
	UFUNCTION(BlueprintCallable)
	void MutateObjectStructInout(TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue>&inout Items)
	{
		for (auto Element : Items)
		{
			UCoverageStructMapPrimitiveKeyObject Key = Element.GetKey();
			FMapPrimitiveValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 231 && Value.Score == 231 && Value.Label == "ObjectInoutA")
			{
				ObjectStructInoutSawOriginal = true;
				Element.SetValue(MakeValue(331, "ObjectInoutMutated"));
			}
		}
		Items.Add(MakeObjectKey(232), MakeValue(332, "ObjectInoutAdded"));
		ObjectStructInout = Items;

		for (auto Element : ObjectStructInout)
		{
			UCoverageStructMapPrimitiveKeyObject Key = Element.GetKey();
			FMapPrimitiveValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 231 && Value.Score == 331 && Value.Label == "ObjectInoutMutated")
			{
				ObjectStructInoutMutated = true;
			}
		}
	}

	// Return an object-to-struct map and record key Value 242 Score 242.
	UFUNCTION(BlueprintCallable)
	TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ReturnObjectStruct()
	{
		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> Items;
		Items.Add(MakeObjectKey(241), MakeValue(241, "ObjectReturnA"));
		Items.Add(MakeObjectKey(242), MakeValue(242, "ObjectReturnB"));

		for (auto Element : Items)
		{
			UCoverageStructMapPrimitiveKeyObject Key = Element.GetKey();
			FMapPrimitiveValue Value = Element.GetValue();
			if (Key != nullptr && Key.Value == 242 && Value.Score == 242 && Value.Label == "ObjectReturnB")
			{
				ObjectStructReturnPreserved = true;
			}
		}
		return Items;
	}

	// Observe empty float and object map counts.
	UFUNCTION()
	bool FloatObjectStructDefaultEmpty()
	{
		TMap<float, FMapPrimitiveValue> EmptyFloat;
		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> EmptyObject;
		if (CountFloatStructValue(EmptyFloat) != 0)
		{
			return false;
		}
		if (CountObjectStructValue(EmptyObject) != 0)
		{
			return false;
		}
		if (FloatStructValuePreserved)
		{
			return false;
		}
		return !ObjectStructValuePreserved;
	}

	// Observe nominal float and object struct maps.
	UFUNCTION()
	bool FloatObjectStructNominalMatrix()
	{
		TMap<float, FMapPrimitiveValue> FloatValue;
		FloatValue.Add(101.5f, MakeValue(101, "FloatValueA"));
		FloatValue.Add(102.5f, MakeValue(102, "FloatValueB"));
		TMap<float, FMapPrimitiveValue> FloatIn;
		FloatIn.Add(112.5f, MakeValue(112, "FloatInB"));
		TMap<float, FMapPrimitiveValue> FloatOut;
		FillFloatStructOut(FloatOut);
		TMap<float, FMapPrimitiveValue> FloatInout;
		FloatInout.Add(131.5f, MakeValue(131, "FloatInoutA"));
		MutateFloatStructInout(FloatInout);
		TMap<float, FMapPrimitiveValue> FloatReturned = ReturnFloatStruct();

		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectValue;
		ObjectValue.Add(MakeObjectKey(201), MakeValue(201, "ObjectValueA"));
		ObjectValue.Add(MakeObjectKey(202), MakeValue(202, "ObjectValueB"));
		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectIn;
		ObjectIn.Add(MakeObjectKey(212), MakeValue(212, "ObjectInB"));
		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectOut;
		FillObjectStructOut(ObjectOut);
		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectInout;
		ObjectInout.Add(MakeObjectKey(231), MakeValue(231, "ObjectInoutA"));
		MutateObjectStructInout(ObjectInout);
		TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectReturned = ReturnObjectStruct();
		if (CountFloatStructValue(FloatValue) != 2)
		{
			return false;
		}
		if (!FloatStructValuePreserved)
		{
			return false;
		}
		if (CountFloatStructIn(FloatIn) != 1)
		{
			return false;
		}
		if (!FloatStructInPreserved)
		{
			return false;
		}
		if (FloatOut.Num() != 2)
		{
			return false;
		}
		if (!FloatStructInoutMutated)
		{
			return false;
		}
		if (!FloatStructReturnPreserved)
		{
			return false;
		}
		if (FloatReturned.Num() != 2)
		{
			return false;
		}
		if (CountObjectStructValue(ObjectValue) != 2)
		{
			return false;
		}
		if (!ObjectStructValuePreserved)
		{
			return false;
		}
		if (CountObjectStructIn(ObjectIn) != 1)
		{
			return false;
		}
		if (!ObjectStructInPreserved)
		{
			return false;
		}
		if (ObjectOut.Num() != 2)
		{
			return false;
		}
		if (!ObjectStructInoutSawOriginal)
		{
			return false;
		}
		if (!ObjectStructReturnPreserved)
		{
			return false;
		}
		return ObjectReturned.Num() == 2;
	}

	// Observe CountFloatStructValue of a zero-float key.
	UFUNCTION()
	int FloatObjectStructZeroFloatBoundary()
	{
		TMap<float, FMapPrimitiveValue> Items;
		Items.Add(0.0f, MakeValue(0, ""));
		return CountFloatStructValue(Items);
	}
}
/** @end */

/**
 * @begin map-key-value-parameter-member-shapes
 * @summary Actor storage for TMap key/value parameter shapes: Name/String to struct and struct to String/Name/Object. C++ reads the default counts and empty inout maps. Keep the UPROPERTY names on.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructMapParamValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FMapParamKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapParamKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FMapParamValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapParamMatrixActor : AActor
{
	UPROPERTY()
	int NameStructValueCount = 0;

	UPROPERTY()
	int NameStructInCount = 0;

	UPROPERTY()
	TMap<FName, FMapParamValue> NameStructInout;

	UPROPERTY()
	bool NameStructValuePreserved = false;

	UPROPERTY()
	bool NameStructInPreserved = false;

	UPROPERTY()
	bool NameStructInoutSawOriginal = false;

	UPROPERTY()
	bool NameStructInoutMutated = false;

	UPROPERTY()
	bool NameStructReturnPreserved = false;

	UPROPERTY()
	int StringStructValueCount = 0;

	UPROPERTY()
	int StringStructInCount = 0;

	UPROPERTY()
	TMap<FString, FMapParamValue> StringStructInout;

	UPROPERTY()
	bool StringStructValuePreserved = false;

	UPROPERTY()
	bool StringStructInPreserved = false;

	UPROPERTY()
	bool StringStructInoutSawOriginal = false;

	UPROPERTY()
	bool StringStructInoutMutated = false;

	UPROPERTY()
	bool StringStructReturnPreserved = false;

	UPROPERTY()
	int StructStringValueCount = 0;

	UPROPERTY()
	int StructStringInCount = 0;

	UPROPERTY()
	TMap<FMapParamKey, FString> StructStringInout;

	UPROPERTY()
	bool StructStringValuePreserved = false;

	UPROPERTY()
	bool StructStringInPreserved = false;

	UPROPERTY()
	bool StructStringInoutSawOriginal = false;

	UPROPERTY()
	bool StructStringInoutMutated = false;

	UPROPERTY()
	bool StructStringReturnPreserved = false;

	UPROPERTY()
	int StructNameValueCount = 0;

	UPROPERTY()
	int StructNameInCount = 0;

	UPROPERTY()
	TMap<FMapParamKey, FName> StructNameInout;

	UPROPERTY()
	bool StructNameValuePreserved = false;

	UPROPERTY()
	bool StructNameInPreserved = false;

	UPROPERTY()
	bool StructNameInoutSawOriginal = false;

	UPROPERTY()
	bool StructNameInoutMutated = false;

	UPROPERTY()
	bool StructNameReturnPreserved = false;

	UPROPERTY()
	int StructObjectValueCount = 0;

	UPROPERTY()
	int StructObjectInCount = 0;

	UPROPERTY()
	TMap<FMapParamKey, UCoverageStructMapParamValueObject> StructObjectInout;

	UPROPERTY()
	bool StructObjectValuePreserved = false;

	UPROPERTY()
	bool StructObjectInPreserved = false;

	UPROPERTY()
	bool StructObjectInoutSawOriginal = false;

	UPROPERTY()
	bool StructObjectInoutMutated = false;

	UPROPERTY()
	bool StructObjectReturnPreserved = false;

	// Observe default map-parameter storage before any call.
	UFUNCTION()
	bool MapParamStorageDefaultEmpty()
	{
		if (NameStructValueCount != 0)
		{
			return false;
		}
		if (StringStructValueCount != 0)
		{
			return false;
		}
		if (StructStringValueCount != 0)
		{
			return false;
		}
		if (StructNameValueCount != 0)
		{
			return false;
		}
		if (StructObjectValueCount != 0)
		{
			return false;
		}
		if (NameStructInout.Num() != 0)
		{
			return false;
		}
		if (StringStructInout.Num() != 0)
		{
			return false;
		}
		if (StructStringInout.Num() != 0)
		{
			return false;
		}
		if (StructNameInout.Num() != 0)
		{
			return false;
		}
		if (StructObjectInout.Num() != 0)
		{
			return false;
		}
		if (NameStructValuePreserved)
		{
			return false;
		}
		return !StructObjectReturnPreserved;
	}

	// Observe zero-key hash versus a named key.
	UFUNCTION()
	bool MapParamStorageKeyHashBoundary()
	{
		FMapParamKey Zero;
		FMapParamKey Named;
		Named.ID = 1;
		Named.Tag = n"Tag";
		if (Zero.ID != 0)
		{
			return false;
		}
		if (Zero.Hash() != uint32(0))
		{
			return false;
		}
		if (Zero == Named)
		{
			return false;
		}
		return Named.Hash() != uint32(0);
	}

	// Observe the default Value of a newly created map-value object.
	UFUNCTION()
	int MapParamStorageValueObjectDefault()
	{
		UCoverageStructMapParamValueObject Object = Cast<UCoverageStructMapParamValueObject>(NewObject(this, UCoverageStructMapParamValueObject::StaticClass()));
		return Object.Value;
	}
}
/** @end */

/**
 * @begin name-to-struct-map-parameter-and-return
 * @summary TMap of FName to FStruct as value/in/out/inout/return. C++ counts two entries and checks Score 102 preserved, inout mutated to 231, and return 142.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructMapParamValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FMapParamKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapParamKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FMapParamValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapParamMatrixActor : AActor
{
	UPROPERTY()
	int NameStructValueCount = 0;

	UPROPERTY()
	int NameStructInCount = 0;

	UPROPERTY()
	TMap<FName, FMapParamValue> NameStructInout;

	UPROPERTY()
	bool NameStructValuePreserved = false;

	UPROPERTY()
	bool NameStructInPreserved = false;

	UPROPERTY()
	bool NameStructInoutSawOriginal = false;

	UPROPERTY()
	bool NameStructInoutMutated = false;

	UPROPERTY()
	bool NameStructReturnPreserved = false;

	// Build a map key from an id and tag.
	FMapParamKey MakeKey(int ID, FName Tag)
	{
		FMapParamKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a map value from a score and label.
	FMapParamValue MakeValue(int Score, FString Label)
	{
		FMapParamValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a map-value object with the given Value.
	UCoverageStructMapParamValueObject MakeObject(int Value)
	{
		UCoverageStructMapParamValueObject Object = Cast<UCoverageStructMapParamValueObject>(NewObject(this, UCoverageStructMapParamValueObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a by-value FName-to-struct map and record Score 102 on ValueB.
	UFUNCTION(BlueprintCallable)
	int CountNameStructValue(TMap<FName, FMapParamValue> Items)
	{
		NameStructValueCount = Items.Num();
		FMapParamValue Found;
		NameStructValuePreserved =
			Items.Find(n"ValueB", Found)
			&& Found.Score == 102
			&& Found.Label == "NameValueB";
		return NameStructValueCount;
	}

	// Count a const-in FName-to-struct map and record Score 112 on InB.
	UFUNCTION(BlueprintCallable)
	int CountNameStructIn(const TMap<FName, FMapParamValue>&in Items)
	{
		NameStructInCount = Items.Num();
		FMapParamValue Found;
		NameStructInPreserved =
			Items.Find(n"InB", Found)
			&& Found.Score == 112
			&& Found.Label == "NameInB";
		return NameStructInCount;
	}

	// Fill an out FName-to-struct map with OutA/OutB.
	UFUNCTION(BlueprintCallable)
	void FillNameStructOut(TMap<FName, FMapParamValue>&out Items)
	{
		Items.Add(n"OutA", MakeValue(121, "NameOutA"));
		Items.Add(n"OutB", MakeValue(122, "NameOutB"));
	}

	// Mutate an inout FName-to-struct map, overwriting InoutA to 231.
	UFUNCTION(BlueprintCallable)
	void MutateNameStructInout(TMap<FName, FMapParamValue>&inout Items)
	{
		FMapParamValue Found;
		NameStructInoutSawOriginal =
			Items.Find(n"InoutA", Found)
			&& Found.Score == 131
			&& Found.Label == "NameInoutA";
		Items.Add(n"InoutA", MakeValue(231, "NameInoutMutated"));
		Items.Add(n"InoutB", MakeValue(232, "NameInoutAdded"));
		NameStructInout = Items;

		FMapParamValue Mutated;
		NameStructInoutMutated =
			Items.Find(n"InoutA", Mutated)
			&& Mutated.Score == 231
			&& Mutated.Label == "NameInoutMutated";
	}

	// Return an FName-to-struct map preserving ReturnB Score 142.
	UFUNCTION(BlueprintCallable)
	TMap<FName, FMapParamValue> ReturnNameStruct()
	{
		TMap<FName, FMapParamValue> Items;
		Items.Add(n"ReturnA", MakeValue(141, "NameReturnA"));
		Items.Add(n"ReturnB", MakeValue(142, "NameReturnB"));

		FMapParamValue Found;
		NameStructReturnPreserved =
			Items.Find(n"ReturnB", Found)
			&& Found.Score == 142
			&& Found.Label == "NameReturnB";
		return Items;
	}

	// Observe an empty FName-to-struct map count.
	UFUNCTION()
	bool NameStructDefaultEmpty()
	{
		TMap<FName, FMapParamValue> Empty;
		if (CountNameStructValue(Empty) != 0)
		{
			return false;
		}
		if (NameStructValuePreserved)
		{
			return false;
		}
		return NameStructInout.Num() == 0;
	}

	// Observe value/in/out/inout/return of TMap<FName,FStruct>.
	UFUNCTION()
	bool NameStructNominalMatrix()
	{
		TMap<FName, FMapParamValue> ValueItems;
		ValueItems.Add(n"ValueA", MakeValue(101, "NameValueA"));
		ValueItems.Add(n"ValueB", MakeValue(102, "NameValueB"));
		TMap<FName, FMapParamValue> InItems;
		InItems.Add(n"InA", MakeValue(111, "NameInA"));
		InItems.Add(n"InB", MakeValue(112, "NameInB"));
		TMap<FName, FMapParamValue> OutItems;
		FillNameStructOut(OutItems);
		TMap<FName, FMapParamValue> InoutItems;
		InoutItems.Add(n"InoutA", MakeValue(131, "NameInoutA"));
		MutateNameStructInout(InoutItems);
		TMap<FName, FMapParamValue> Returned = ReturnNameStruct();
		FMapParamValue Found;
		if (CountNameStructValue(ValueItems) != 2)
		{
			return false;
		}
		if (!NameStructValuePreserved)
		{
			return false;
		}
		if (CountNameStructIn(InItems) != 2)
		{
			return false;
		}
		if (!NameStructInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!OutItems.Find(n"OutB", Found))
		{
			return false;
		}
		if (Found.Score != 122)
		{
			return false;
		}
		if (!NameStructInoutSawOriginal)
		{
			return false;
		}
		if (!NameStructInoutMutated)
		{
			return false;
		}
		if (!NameStructReturnPreserved)
		{
			return false;
		}
		if (!Returned.Find(n"ReturnB", Found))
		{
			return false;
		}
		return Found.Score == 142;
	}

	// Observe MakeObject of value 0.
	UFUNCTION()
	int NameStructMakeObjectBoundary()
	{
		UCoverageStructMapParamValueObject Object = MakeObject(0);
		if (Object == nullptr)
		{
			return -1;
		}
		return Object.Value;
	}
}
/** @end */

/**
 * @begin nested-struct-integer-members
 * @summary Nested FInnerIntData defaults reached through FOuterIntData. C++ reads Data.Inner.* and Data.OuterValue by path. Keep those UPROPERTY names.
 */
USTRUCT()
struct FInnerIntData
{
	UPROPERTY()
	int8 Int8Value = -42;

	UPROPERTY()
	int16 Int16Value = -12345;

	UPROPERTY()
	int Int32Value = -987654;

	UPROPERTY()
	int64 Int64Value = -9000000000;

	UPROPERTY()
	uint8 UInt8Value = 200;

	UPROPERTY()
	uint16 UInt16Value = 54321;

	UPROPERTY()
	uint UInt32Value = 3000000000;

	UPROPERTY()
	uint64 UInt64Value = 12000000000;
}

USTRUCT()
struct FOuterIntData
{
	UPROPERTY()
	FInnerIntData Inner;

	UPROPERTY()
	int OuterValue = 999;
}

UCLASS()
class ACoverageNestedStructActor : AActor
{
	UPROPERTY()
	FOuterIntData Data;

	// Observe nested integer-width defaults through Inner.
	UFUNCTION()
	bool NestedIntDefaults()
	{
		FOuterIntData LocalData;
		if (LocalData.Inner.Int8Value != -42)
		{
			return false;
		}
		if (LocalData.Inner.Int16Value != -12345)
		{
			return false;
		}
		if (LocalData.Inner.Int32Value != -987654)
		{
			return false;
		}
		if (LocalData.Inner.Int64Value != -9000000000)
		{
			return false;
		}
		if (LocalData.Inner.UInt8Value != 200)
		{
			return false;
		}
		if (LocalData.Inner.UInt16Value != 54321)
		{
			return false;
		}
		if (LocalData.Inner.UInt32Value != 3000000000)
		{
			return false;
		}
		if (LocalData.Inner.UInt64Value != 12000000000)
		{
			return false;
		}
		return LocalData.OuterValue == 999;
	}

	// Observe that copying the outer struct does not alias nested members.
	UFUNCTION()
	bool NestedIntCopyIndependence()
	{
		FOuterIntData Original;
		FOuterIntData Copy = Original;
		Copy.Inner.Int32Value = 0;
		Copy.OuterValue = 0;
		if (Original.Inner.Int32Value != -987654)
		{
			return false;
		}
		if (Original.OuterValue != 999)
		{
			return false;
		}
		if (Copy.Inner.Int32Value != 0)
		{
			return false;
		}
		return Copy.OuterValue == 0;
	}
}
/** @end */

/**
 * @begin string-struct-map-parameter-and-return
 * @summary TMap of FString to FStruct and TMap of FStruct to FString as value/in/out/inout/return. C++ checks StringStruct value 202 and StructString value StructStringValueB.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapParamKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapParamKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FMapParamValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapParamMatrixActor : AActor
{
	UPROPERTY()
	int StringStructValueCount = 0;

	UPROPERTY()
	int StringStructInCount = 0;

	UPROPERTY()
	TMap<FString, FMapParamValue> StringStructInout;

	UPROPERTY()
	bool StringStructValuePreserved = false;

	UPROPERTY()
	bool StringStructInPreserved = false;

	UPROPERTY()
	bool StringStructInoutSawOriginal = false;

	UPROPERTY()
	bool StringStructInoutMutated = false;

	UPROPERTY()
	bool StringStructReturnPreserved = false;

	UPROPERTY()
	int StructStringValueCount = 0;

	UPROPERTY()
	int StructStringInCount = 0;

	UPROPERTY()
	TMap<FMapParamKey, FString> StructStringInout;

	UPROPERTY()
	bool StructStringValuePreserved = false;

	UPROPERTY()
	bool StructStringInPreserved = false;

	UPROPERTY()
	bool StructStringInoutSawOriginal = false;

	UPROPERTY()
	bool StructStringInoutMutated = false;

	UPROPERTY()
	bool StructStringReturnPreserved = false;

	// Build a map key from an id and tag.
	FMapParamKey MakeKey(int ID, FName Tag)
	{
		FMapParamKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a map value from a score and label.
	FMapParamValue MakeValue(int Score, FString Label)
	{
		FMapParamValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Count a by-value FString-to-struct map and record Score 202 on ValueB.
	UFUNCTION(BlueprintCallable)
	int CountStringStructValue(TMap<FString, FMapParamValue> Items)
	{
		StringStructValueCount = Items.Num();
		FMapParamValue Found;
		StringStructValuePreserved =
			Items.Find("ValueB", Found)
			&& Found.Score == 202
			&& Found.Label == "StringValueB";
		return StringStructValueCount;
	}

	// Count a const-in FString-to-struct map and record Score 212 on InB.
	UFUNCTION(BlueprintCallable)
	int CountStringStructIn(const TMap<FString, FMapParamValue>&in Items)
	{
		StringStructInCount = Items.Num();
		FMapParamValue Found;
		StringStructInPreserved =
			Items.Find("InB", Found)
			&& Found.Score == 212
			&& Found.Label == "StringInB";
		return StringStructInCount;
	}

	// Fill an out FString-to-struct map with OutA/OutB.
	UFUNCTION(BlueprintCallable)
	void FillStringStructOut(TMap<FString, FMapParamValue>&out Items)
	{
		Items.Add("OutA", MakeValue(221, "StringOutA"));
		Items.Add("OutB", MakeValue(222, "StringOutB"));
	}

	// Mutate an inout FString-to-struct map, overwriting InoutA to 331.
	UFUNCTION(BlueprintCallable)
	void MutateStringStructInout(TMap<FString, FMapParamValue>&inout Items)
	{
		FMapParamValue Found;
		StringStructInoutSawOriginal =
			Items.Find("InoutA", Found)
			&& Found.Score == 231
			&& Found.Label == "StringInoutA";
		Items.Add("InoutA", MakeValue(331, "StringInoutMutated"));
		Items.Add("InoutB", MakeValue(332, "StringInoutAdded"));
		StringStructInout = Items;

		FMapParamValue Mutated;
		StringStructInoutMutated =
			Items.Find("InoutA", Mutated)
			&& Mutated.Score == 331
			&& Mutated.Label == "StringInoutMutated";
	}

	// Return an FString-to-struct map preserving ReturnB Score 242.
	UFUNCTION(BlueprintCallable)
	TMap<FString, FMapParamValue> ReturnStringStruct()
	{
		TMap<FString, FMapParamValue> Items;
		Items.Add("ReturnA", MakeValue(241, "StringReturnA"));
		Items.Add("ReturnB", MakeValue(242, "StringReturnB"));

		FMapParamValue Found;
		StringStructReturnPreserved =
			Items.Find("ReturnB", Found)
			&& Found.Score == 242
			&& Found.Label == "StringReturnB";
		return Items;
	}

	// Count a by-value struct-to-string map and record ValueB.
	UFUNCTION(BlueprintCallable)
	int CountStructStringValue(TMap<FMapParamKey, FString> Items)
	{
		StructStringValueCount = Items.Num();
		FString Found;
		StructStringValuePreserved =
			Items.Find(MakeKey(301, n"ValueB"), Found)
			&& Found == "StructStringValueB";
		return StructStringValueCount;
	}

	// Count a const-in struct-to-string map and record InB.
	UFUNCTION(BlueprintCallable)
	int CountStructStringIn(const TMap<FMapParamKey, FString>&in Items)
	{
		StructStringInCount = Items.Num();
		FString Found;
		StructStringInPreserved =
			Items.Find(MakeKey(311, n"InB"), Found)
			&& Found == "StructStringInB";
		return StructStringInCount;
	}

	// Fill an out struct-to-string map with OutA/OutB.
	UFUNCTION(BlueprintCallable)
	void FillStructStringOut(TMap<FMapParamKey, FString>&out Items)
	{
		Items.Add(MakeKey(320, n"OutA"), "StructStringOutA");
		Items.Add(MakeKey(321, n"OutB"), "StructStringOutB");
	}

	// Mutate an inout struct-to-string map, overwriting InoutA.
	UFUNCTION(BlueprintCallable)
	void MutateStructStringInout(TMap<FMapParamKey, FString>&inout Items)
	{
		FMapParamKey Existing = MakeKey(330, n"InoutA");
		FString Found;
		StructStringInoutSawOriginal =
			Items.Find(Existing, Found)
			&& Found == "StructStringInoutA";
		Items.Add(Existing, "StructStringInoutMutated");
		Items.Add(MakeKey(331, n"InoutB"), "StructStringInoutAdded");
		StructStringInout = Items;

		FString Mutated;
		StructStringInoutMutated =
			Items.Find(Existing, Mutated)
			&& Mutated == "StructStringInoutMutated";
	}

	// Return a struct-to-string map preserving ReturnB.
	UFUNCTION(BlueprintCallable)
	TMap<FMapParamKey, FString> ReturnStructString()
	{
		TMap<FMapParamKey, FString> Items;
		Items.Add(MakeKey(340, n"ReturnA"), "StructStringReturnA");
		Items.Add(MakeKey(341, n"ReturnB"), "StructStringReturnB");

		FString Found;
		StructStringReturnPreserved =
			Items.Find(MakeKey(341, n"ReturnB"), Found)
			&& Found == "StructStringReturnB";
		return Items;
	}

	// Observe empty string/struct map counts.
	UFUNCTION()
	bool StringStructDefaultEmpty()
	{
		TMap<FString, FMapParamValue> EmptyString;
		TMap<FMapParamKey, FString> EmptyStruct;
		if (CountStringStructValue(EmptyString) != 0)
		{
			return false;
		}
		if (CountStructStringValue(EmptyStruct) != 0)
		{
			return false;
		}
		if (StringStructValuePreserved)
		{
			return false;
		}
		return !StructStringValuePreserved;
	}

	// Observe value/in/out/inout/return of both string/struct map directions.
	UFUNCTION()
	bool StringStructNominalMatrix()
	{
		TMap<FString, FMapParamValue> StringValue;
		StringValue.Add("ValueA", MakeValue(201, "StringValueA"));
		StringValue.Add("ValueB", MakeValue(202, "StringValueB"));
		TMap<FString, FMapParamValue> StringIn;
		StringIn.Add("InA", MakeValue(211, "StringInA"));
		StringIn.Add("InB", MakeValue(212, "StringInB"));
		TMap<FString, FMapParamValue> StringOut;
		FillStringStructOut(StringOut);
		TMap<FString, FMapParamValue> StringInout;
		StringInout.Add("InoutA", MakeValue(231, "StringInoutA"));
		MutateStringStructInout(StringInout);
		TMap<FString, FMapParamValue> StringReturned = ReturnStringStruct();

		TMap<FMapParamKey, FString> StructValue;
		StructValue.Add(MakeKey(300, n"ValueA"), "StructStringValueA");
		StructValue.Add(MakeKey(301, n"ValueB"), "StructStringValueB");
		TMap<FMapParamKey, FString> StructIn;
		StructIn.Add(MakeKey(310, n"InA"), "StructStringInA");
		StructIn.Add(MakeKey(311, n"InB"), "StructStringInB");
		TMap<FMapParamKey, FString> StructOut;
		FillStructStringOut(StructOut);
		TMap<FMapParamKey, FString> StructInout;
		StructInout.Add(MakeKey(330, n"InoutA"), "StructStringInoutA");
		MutateStructStringInout(StructInout);
		TMap<FMapParamKey, FString> StructReturned = ReturnStructString();
		if (CountStringStructValue(StringValue) != 2)
		{
			return false;
		}
		if (!StringStructValuePreserved)
		{
			return false;
		}
		if (CountStringStructIn(StringIn) != 2)
		{
			return false;
		}
		if (!StringStructInPreserved)
		{
			return false;
		}
		if (StringOut.Num() != 2)
		{
			return false;
		}
		if (!StringStructInoutMutated)
		{
			return false;
		}
		if (!StringStructReturnPreserved)
		{
			return false;
		}
		if (StringReturned.Num() != 2)
		{
			return false;
		}
		if (CountStructStringValue(StructValue) != 2)
		{
			return false;
		}
		if (!StructStringValuePreserved)
		{
			return false;
		}
		if (CountStructStringIn(StructIn) != 2)
		{
			return false;
		}
		if (!StructStringInPreserved)
		{
			return false;
		}
		if (StructOut.Num() != 2)
		{
			return false;
		}
		if (!StructStringInoutMutated)
		{
			return false;
		}
		if (!StructStringReturnPreserved)
		{
			return false;
		}
		return StructReturned.Num() == 2;
	}

	// Observe FillStringStructOut of an empty map.
	UFUNCTION()
	int StringStructEmptyOutBoundary()
	{
		TMap<FString, FMapParamValue> OutItems;
		FillStringStructOut(OutItems);
		return OutItems.Num();
	}
}
/** @end */

/**
 * @begin struct-integer-boundary-values
 * @summary FBoundaryIntData fields default to 0 so C++ can SetByPath then VerifyByPath min/max for every integer width. Keep the UPROPERTY names on FBoundaryIntData.
 */
USTRUCT()
struct FBoundaryIntData
{
	UPROPERTY()
	int8 Int8Min = 0;

	UPROPERTY()
	int8 Int8Max = 0;

	UPROPERTY()
	int16 Int16Min = 0;

	UPROPERTY()
	int16 Int16Max = 0;

	UPROPERTY()
	int Int32Min = 0;

	UPROPERTY()
	int Int32Max = 0;

	UPROPERTY()
	int64 Int64Min = 0;

	UPROPERTY()
	int64 Int64Max = 0;

	UPROPERTY()
	uint8 UInt8Max = 0;

	UPROPERTY()
	uint16 UInt16Max = 0;

	UPROPERTY()
	uint UInt32Max = 0;

	UPROPERTY()
	uint64 UInt64Max = 0;
}

UCLASS()
class ACoverageBoundaryStructActor : AActor
{
	UPROPERTY()
	FBoundaryIntData Data;

	// Observe that every boundary field defaults to 0 before C++ writes min/max.
	UFUNCTION()
	bool BoundaryIntEmptyDefaults()
	{
		FBoundaryIntData LocalData;
		if (LocalData.Int8Min != 0)
		{
			return false;
		}
		if (LocalData.Int8Max != 0)
		{
			return false;
		}
		if (LocalData.Int16Min != 0)
		{
			return false;
		}
		if (LocalData.Int16Max != 0)
		{
			return false;
		}
		if (LocalData.Int32Min != 0)
		{
			return false;
		}
		if (LocalData.Int32Max != 0)
		{
			return false;
		}
		if (LocalData.Int64Min != 0)
		{
			return false;
		}
		if (LocalData.Int64Max != 0)
		{
			return false;
		}
		if (LocalData.UInt8Max != 0)
		{
			return false;
		}
		if (LocalData.UInt16Max != 0)
		{
			return false;
		}
		if (LocalData.UInt32Max != 0)
		{
			return false;
		}
		return LocalData.UInt64Max == 0;
	}

	// Observe that copying the boundary struct does not alias int8 min/max.
	UFUNCTION()
	bool BoundaryIntCopyIndependence()
	{
		FBoundaryIntData Original;
		FBoundaryIntData Copy = Original;
		Copy.Int8Min = -128;
		Copy.Int8Max = 127;
		if (Original.Int8Min != 0)
		{
			return false;
		}
		if (Original.Int8Max != 0)
		{
			return false;
		}
		if (Copy.Int8Min != -128)
		{
			return false;
		}
		return Copy.Int8Max == 127;
	}
}
/** @end */

/**
 * @begin struct-to-bool-map-call-shapes
 * @summary TMap<FStruct,bool> value/in/out/inout/return call shapes. C++ counts, fills, mutates, and returns those maps. Keep StructBool* UPROPERTY names.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapPrimitiveKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapPrimitiveKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructMapPrimitiveMatrixActor : AActor
{
	UPROPERTY()
	int StructBoolValueCount = 0;

	UPROPERTY()
	int StructBoolInCount = 0;

	UPROPERTY()
	TMap<FMapPrimitiveKey, bool> StructBoolInout;

	UPROPERTY()
	bool StructBoolValuePreserved = false;

	UPROPERTY()
	bool StructBoolInPreserved = false;

	UPROPERTY()
	bool StructBoolInoutSawOriginal = false;

	UPROPERTY()
	bool StructBoolInoutMutated = false;

	UPROPERTY()
	bool StructBoolReturnPreserved = false;

	// Build a primitive map key from an id and tag.
	FMapPrimitiveKey MakeKey(int ID, FName Tag)
	{
		FMapPrimitiveKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Count a by-value struct-to-bool map and preserve ValueFalse as false.
	UFUNCTION(BlueprintCallable)
	int CountStructBoolValue(TMap<FMapPrimitiveKey, bool> Items)
	{
		StructBoolValueCount = Items.Num();
		bool Found = true;
		StructBoolValuePreserved =
			Items.Find(MakeKey(301, n"ValueFalse"), Found)
			&& !Found;
		return StructBoolValueCount;
	}

	// Count a const-in struct-to-bool map and preserve InTrue as true.
	UFUNCTION(BlueprintCallable)
	int CountStructBoolIn(const TMap<FMapPrimitiveKey, bool>&in Items)
	{
		StructBoolInCount = Items.Num();
		bool Found = false;
		StructBoolInPreserved =
			Items.Find(MakeKey(310, n"InTrue"), Found)
			&& Found;
		return StructBoolInCount;
	}

	// Fill an out struct-to-bool map with true and false entries.
	UFUNCTION(BlueprintCallable)
	void FillStructBoolOut(TMap<FMapPrimitiveKey, bool>&out Items)
	{
		Items.Add(MakeKey(320, n"OutTrue"), true);
		Items.Add(MakeKey(321, n"OutFalse"), false);
	}

	// Mutate an inout struct-to-bool map from true to false.
	UFUNCTION(BlueprintCallable)
	void MutateStructBoolInout(TMap<FMapPrimitiveKey, bool>&inout Items)
	{
		FMapPrimitiveKey Existing = MakeKey(330, n"InoutTrue");
		bool Found = false;
		StructBoolInoutSawOriginal =
			Items.Find(Existing, Found)
			&& Found;
		Items.Add(Existing, false);
		Items.Add(MakeKey(331, n"InoutAdded"), true);
		StructBoolInout = Items;

		bool Mutated = true;
		StructBoolInoutMutated =
			Items.Find(Existing, Mutated)
			&& !Mutated;
	}

	// Return a struct-to-bool map with true and false entries.
	UFUNCTION(BlueprintCallable)
	TMap<FMapPrimitiveKey, bool> ReturnStructBool()
	{
		TMap<FMapPrimitiveKey, bool> Items;
		Items.Add(MakeKey(340, n"ReturnTrue"), true);
		Items.Add(MakeKey(341, n"ReturnFalse"), false);

		bool Found = true;
		StructBoolReturnPreserved =
			Items.Find(MakeKey(341, n"ReturnFalse"), Found)
			&& !Found;
		return Items;
	}

	// Observe that an empty struct-to-bool map counts 0.
	UFUNCTION()
	bool StructBoolDefaultEmpty()
	{
		TMap<FMapPrimitiveKey, bool> Empty;
		if (CountStructBoolValue(Empty) != 0)
		{
			return false;
		}
		if (StructBoolValuePreserved)
		{
			return false;
		}
		return StructBoolInout.Num() == 0;
	}

	// Observe struct-to-bool value/in/out/inout/return oracles.
	UFUNCTION()
	bool StructBoolNominalMatrix()
	{
		TMap<FMapPrimitiveKey, bool> ValueItems;
		ValueItems.Add(MakeKey(300, n"ValueTrue"), true);
		ValueItems.Add(MakeKey(301, n"ValueFalse"), false);
		TMap<FMapPrimitiveKey, bool> InItems;
		InItems.Add(MakeKey(310, n"InTrue"), true);
		TMap<FMapPrimitiveKey, bool> OutItems;
		FillStructBoolOut(OutItems);
		TMap<FMapPrimitiveKey, bool> InoutItems;
		InoutItems.Add(MakeKey(330, n"InoutTrue"), true);
		MutateStructBoolInout(InoutItems);
		TMap<FMapPrimitiveKey, bool> Returned = ReturnStructBool();
		bool Found = true;
		if (CountStructBoolValue(ValueItems) != 2)
		{
			return false;
		}
		if (!StructBoolValuePreserved)
		{
			return false;
		}
		if (CountStructBoolIn(InItems) != 1)
		{
			return false;
		}
		if (!StructBoolInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!StructBoolInoutSawOriginal)
		{
			return false;
		}
		if (!StructBoolInoutMutated)
		{
			return false;
		}
		if (!StructBoolReturnPreserved)
		{
			return false;
		}
		if (!Returned.Find(MakeKey(341, n"ReturnFalse"), Found))
		{
			return false;
		}
		return !Found;
	}

	// Observe Count of a single false value.
	UFUNCTION()
	bool StructBoolFalseValueBoundary()
	{
		TMap<FMapPrimitiveKey, bool> Items;
		Items.Add(MakeKey(301, n"ValueFalse"), false);
		if (CountStructBoolValue(Items) != 1)
		{
			return false;
		}
		return StructBoolValuePreserved;
	}
}
/** @end */

/**
 * @begin struct-to-float-map-call-shapes
 * @summary TMap<FStruct,float> value/in/out/inout/return call shapes. C++ counts, fills, mutates, and returns those maps. Keep StructFloat* UPROPERTY names.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapPrimitiveKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapPrimitiveKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructMapPrimitiveMatrixActor : AActor
{
	UPROPERTY()
	int StructFloatValueCount = 0;

	UPROPERTY()
	int StructFloatInCount = 0;

	UPROPERTY()
	TMap<FMapPrimitiveKey, float> StructFloatInout;

	UPROPERTY()
	bool StructFloatValuePreserved = false;

	UPROPERTY()
	bool StructFloatInPreserved = false;

	UPROPERTY()
	bool StructFloatInoutSawOriginal = false;

	UPROPERTY()
	bool StructFloatInoutMutated = false;

	UPROPERTY()
	bool StructFloatReturnPreserved = false;

	// Build a primitive map key from an id and tag.
	FMapPrimitiveKey MakeKey(int ID, FName Tag)
	{
		FMapPrimitiveKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Count a by-value struct-to-float map and preserve ValueFloatB 502.5.
	UFUNCTION(BlueprintCallable)
	int CountStructFloatValue(TMap<FMapPrimitiveKey, float> Items)
	{
		StructFloatValueCount = Items.Num();
		float Found = 0.0f;
		StructFloatValuePreserved =
			Items.Find(MakeKey(501, n"ValueFloatB"), Found)
			&& Found == 502.5f;
		return StructFloatValueCount;
	}

	// Count a const-in struct-to-float map and preserve InFloatB 512.5.
	UFUNCTION(BlueprintCallable)
	int CountStructFloatIn(const TMap<FMapPrimitiveKey, float>&in Items)
	{
		StructFloatInCount = Items.Num();
		float Found = 0.0f;
		StructFloatInPreserved =
			Items.Find(MakeKey(511, n"InFloatB"), Found)
			&& Found == 512.5f;
		return StructFloatInCount;
	}

	// Fill an out struct-to-float map with two entries.
	UFUNCTION(BlueprintCallable)
	void FillStructFloatOut(TMap<FMapPrimitiveKey, float>&out Items)
	{
		Items.Add(MakeKey(520, n"OutFloatA"), 521.5f);
		Items.Add(MakeKey(521, n"OutFloatB"), 522.5f);
	}

	// Mutate an inout struct-to-float map to 631.5.
	UFUNCTION(BlueprintCallable)
	void MutateStructFloatInout(TMap<FMapPrimitiveKey, float>&inout Items)
	{
		FMapPrimitiveKey Existing = MakeKey(530, n"InoutFloatA");
		float Found = 0.0f;
		StructFloatInoutSawOriginal =
			Items.Find(Existing, Found)
			&& Found == 531.5f;
		Items.Add(Existing, 631.5f);
		Items.Add(MakeKey(531, n"InoutFloatB"), 632.5f);
		StructFloatInout = Items;

		float Mutated = 0.0f;
		StructFloatInoutMutated =
			Items.Find(Existing, Mutated)
			&& Mutated == 631.5f;
	}

	// Return a struct-to-float map with two entries.
	UFUNCTION(BlueprintCallable)
	TMap<FMapPrimitiveKey, float> ReturnStructFloat()
	{
		TMap<FMapPrimitiveKey, float> Items;
		Items.Add(MakeKey(540, n"ReturnFloatA"), 541.5f);
		Items.Add(MakeKey(541, n"ReturnFloatB"), 542.5f);

		float Found = 0.0f;
		StructFloatReturnPreserved =
			Items.Find(MakeKey(541, n"ReturnFloatB"), Found)
			&& Found == 542.5f;
		return Items;
	}

	// Observe that an empty struct-to-float map counts 0.
	UFUNCTION()
	bool StructFloatDefaultEmpty()
	{
		TMap<FMapPrimitiveKey, float> Empty;
		if (CountStructFloatValue(Empty) != 0)
		{
			return false;
		}
		if (StructFloatValuePreserved)
		{
			return false;
		}
		return StructFloatInout.Num() == 0;
	}

	// Observe struct-to-float value/in/out/inout/return oracles.
	UFUNCTION()
	bool StructFloatNominalMatrix()
	{
		TMap<FMapPrimitiveKey, float> ValueItems;
		ValueItems.Add(MakeKey(500, n"ValueFloatA"), 501.5f);
		ValueItems.Add(MakeKey(501, n"ValueFloatB"), 502.5f);
		TMap<FMapPrimitiveKey, float> InItems;
		InItems.Add(MakeKey(510, n"InFloatA"), 511.5f);
		InItems.Add(MakeKey(511, n"InFloatB"), 512.5f);
		TMap<FMapPrimitiveKey, float> OutItems;
		FillStructFloatOut(OutItems);
		TMap<FMapPrimitiveKey, float> InoutItems;
		InoutItems.Add(MakeKey(530, n"InoutFloatA"), 531.5f);
		MutateStructFloatInout(InoutItems);
		TMap<FMapPrimitiveKey, float> Returned = ReturnStructFloat();
		float Found = 0.0f;
		if (CountStructFloatValue(ValueItems) != 2)
		{
			return false;
		}
		if (!StructFloatValuePreserved)
		{
			return false;
		}
		if (CountStructFloatIn(InItems) != 2)
		{
			return false;
		}
		if (!StructFloatInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!StructFloatInoutSawOriginal)
		{
			return false;
		}
		if (!StructFloatInoutMutated)
		{
			return false;
		}
		if (!StructFloatReturnPreserved)
		{
			return false;
		}
		if (!Returned.Find(MakeKey(541, n"ReturnFloatB"), Found))
		{
			return false;
		}
		return Found == 542.5f;
	}

	// Observe Find of a zero float under a zero key.
	UFUNCTION()
	bool StructFloatZeroValueBoundary()
	{
		TMap<FMapPrimitiveKey, float> Items;
		Items.Add(MakeKey(0, n""), 0.0f);
		float Found = 1.0f;
		if (!Items.Find(MakeKey(0, n""), Found))
		{
			return false;
		}
		if (Found != 0.0f)
		{
			return false;
		}
		if (CountStructFloatValue(Items) != 1)
		{
			return false;
		}
		return !StructFloatValuePreserved;
	}
}
/** @end */

/**
 * @begin struct-to-name-map-parameter-and-return
 * @summary TMap of FStruct to FName as value/in/out/inout/return. C++ checks ValueB n"StructNameValueB" and inout mutation to n"StructNameInoutMutated".
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FMapParamKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapParamKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructMapParamMatrixActor : AActor
{
	UPROPERTY()
	int StructNameValueCount = 0;

	UPROPERTY()
	int StructNameInCount = 0;

	UPROPERTY()
	TMap<FMapParamKey, FName> StructNameInout;

	UPROPERTY()
	bool StructNameValuePreserved = false;

	UPROPERTY()
	bool StructNameInPreserved = false;

	UPROPERTY()
	bool StructNameInoutSawOriginal = false;

	UPROPERTY()
	bool StructNameInoutMutated = false;

	UPROPERTY()
	bool StructNameReturnPreserved = false;

	// Build a map key from an id and tag.
	FMapParamKey MakeKey(int ID, FName Tag)
	{
		FMapParamKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Count a by-value struct-to-name map and record ValueB.
	UFUNCTION(BlueprintCallable)
	int CountStructNameValue(TMap<FMapParamKey, FName> Items)
	{
		StructNameValueCount = Items.Num();
		FName Found;
		StructNameValuePreserved =
			Items.Find(MakeKey(401, n"ValueB"), Found)
			&& Found == n"StructNameValueB";
		return StructNameValueCount;
	}

	// Count a const-in struct-to-name map and record InB.
	UFUNCTION(BlueprintCallable)
	int CountStructNameIn(const TMap<FMapParamKey, FName>&in Items)
	{
		StructNameInCount = Items.Num();
		FName Found;
		StructNameInPreserved =
			Items.Find(MakeKey(411, n"InB"), Found)
			&& Found == n"StructNameInB";
		return StructNameInCount;
	}

	// Fill an out struct-to-name map with OutA/OutB.
	UFUNCTION(BlueprintCallable)
	void FillStructNameOut(TMap<FMapParamKey, FName>&out Items)
	{
		Items.Add(MakeKey(420, n"OutA"), n"StructNameOutA");
		Items.Add(MakeKey(421, n"OutB"), n"StructNameOutB");
	}

	// Mutate an inout struct-to-name map, overwriting InoutA.
	UFUNCTION(BlueprintCallable)
	void MutateStructNameInout(TMap<FMapParamKey, FName>&inout Items)
	{
		FMapParamKey Existing = MakeKey(430, n"InoutA");
		FName Found;
		StructNameInoutSawOriginal =
			Items.Find(Existing, Found)
			&& Found == n"StructNameInoutA";
		Items.Add(Existing, n"StructNameInoutMutated");
		Items.Add(MakeKey(431, n"InoutB"), n"StructNameInoutAdded");
		StructNameInout = Items;

		FName Mutated;
		StructNameInoutMutated =
			Items.Find(Existing, Mutated)
			&& Mutated == n"StructNameInoutMutated";
	}

	// Return a struct-to-name map preserving ReturnB.
	UFUNCTION(BlueprintCallable)
	TMap<FMapParamKey, FName> ReturnStructName()
	{
		TMap<FMapParamKey, FName> Items;
		Items.Add(MakeKey(440, n"ReturnA"), n"StructNameReturnA");
		Items.Add(MakeKey(441, n"ReturnB"), n"StructNameReturnB");

		FName Found;
		StructNameReturnPreserved =
			Items.Find(MakeKey(441, n"ReturnB"), Found)
			&& Found == n"StructNameReturnB";
		return Items;
	}

	// Observe an empty struct-to-name map count.
	UFUNCTION()
	bool StructNameDefaultEmpty()
	{
		TMap<FMapParamKey, FName> Empty;
		if (CountStructNameValue(Empty) != 0)
		{
			return false;
		}
		if (StructNameValuePreserved)
		{
			return false;
		}
		return StructNameInout.Num() == 0;
	}

	// Observe value/in/out/inout/return of TMap<FStruct,FName>.
	UFUNCTION()
	bool StructNameNominalMatrix()
	{
		TMap<FMapParamKey, FName> ValueItems;
		ValueItems.Add(MakeKey(400, n"ValueA"), n"StructNameValueA");
		ValueItems.Add(MakeKey(401, n"ValueB"), n"StructNameValueB");
		TMap<FMapParamKey, FName> InItems;
		InItems.Add(MakeKey(410, n"InA"), n"StructNameInA");
		InItems.Add(MakeKey(411, n"InB"), n"StructNameInB");
		TMap<FMapParamKey, FName> OutItems;
		FillStructNameOut(OutItems);
		TMap<FMapParamKey, FName> InoutItems;
		InoutItems.Add(MakeKey(430, n"InoutA"), n"StructNameInoutA");
		MutateStructNameInout(InoutItems);
		TMap<FMapParamKey, FName> Returned = ReturnStructName();
		FName Found;
		if (CountStructNameValue(ValueItems) != 2)
		{
			return false;
		}
		if (!StructNameValuePreserved)
		{
			return false;
		}
		if (CountStructNameIn(InItems) != 2)
		{
			return false;
		}
		if (!StructNameInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!StructNameInoutSawOriginal)
		{
			return false;
		}
		if (!StructNameInoutMutated)
		{
			return false;
		}
		if (!StructNameReturnPreserved)
		{
			return false;
		}
		if (!Returned.Find(MakeKey(441, n"ReturnB"), Found))
		{
			return false;
		}
		return Found == n"StructNameReturnB";
	}

	// Observe Find of a none-name empty key.
	UFUNCTION()
	bool StructNameNoneNameBoundary()
	{
		TMap<FMapParamKey, FName> Items;
		Items.Add(MakeKey(0, n""), n"");
		FName Found = n"Sentinel";
		if (!Items.Find(MakeKey(0, n""), Found))
		{
			return false;
		}
		return Found == n"";
	}
}
/** @end */

/**
 * @begin struct-to-object-map-parameter-and-return
 * @summary TMap of FStruct to UObject as value/in/out/inout/return. C++ checks ValueB object Value 502 and inout mutation to 631. A null object is not preserved.
 * @topic Deferred
 */
UCLASS()
class UCoverageStructMapParamValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FMapParamKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FMapParamKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 977 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 977) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructMapParamMatrixActor : AActor
{
	UPROPERTY()
	int StructObjectValueCount = 0;

	UPROPERTY()
	int StructObjectInCount = 0;

	UPROPERTY()
	TMap<FMapParamKey, UCoverageStructMapParamValueObject> StructObjectInout;

	UPROPERTY()
	bool StructObjectValuePreserved = false;

	UPROPERTY()
	bool StructObjectInPreserved = false;

	UPROPERTY()
	bool StructObjectInoutSawOriginal = false;

	UPROPERTY()
	bool StructObjectInoutMutated = false;

	UPROPERTY()
	bool StructObjectReturnPreserved = false;

	// Build a map key from an id and tag.
	FMapParamKey MakeKey(int ID, FName Tag)
	{
		FMapParamKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a map-value object with the given Value.
	UCoverageStructMapParamValueObject MakeObject(int Value)
	{
		UCoverageStructMapParamValueObject Object = Cast<UCoverageStructMapParamValueObject>(NewObject(this, UCoverageStructMapParamValueObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// Count a by-value struct-to-object map and record ValueB 502.
	UFUNCTION(BlueprintCallable)
	int CountStructObjectValue(TMap<FMapParamKey, UCoverageStructMapParamValueObject> Items)
	{
		StructObjectValueCount = Items.Num();
		UCoverageStructMapParamValueObject Found = nullptr;
		StructObjectValuePreserved =
			Items.Find(MakeKey(501, n"ValueB"), Found)
			&& Found != nullptr
			&& Found.Value == 502;
		return StructObjectValueCount;
	}

	// Count a const-in struct-to-object map and record InB 512.
	UFUNCTION(BlueprintCallable)
	int CountStructObjectIn(const TMap<FMapParamKey, UCoverageStructMapParamValueObject>&in Items)
	{
		StructObjectInCount = Items.Num();
		UCoverageStructMapParamValueObject Found = nullptr;
		StructObjectInPreserved =
			Items.Find(MakeKey(511, n"InB"), Found)
			&& Found != nullptr
			&& Found.Value == 512;
		return StructObjectInCount;
	}

	// Fill an out struct-to-object map with OutA 521 and OutB 522.
	UFUNCTION(BlueprintCallable)
	void FillStructObjectOut(TMap<FMapParamKey, UCoverageStructMapParamValueObject>&out Items)
	{
		Items.Add(MakeKey(520, n"OutA"), MakeObject(521));
		Items.Add(MakeKey(521, n"OutB"), MakeObject(522));
	}

	// Mutate an inout struct-to-object map, overwriting InoutA to 631.
	UFUNCTION(BlueprintCallable)
	void MutateStructObjectInout(TMap<FMapParamKey, UCoverageStructMapParamValueObject>&inout Items)
	{
		FMapParamKey Existing = MakeKey(530, n"InoutA");
		UCoverageStructMapParamValueObject Found = nullptr;
		StructObjectInoutSawOriginal =
			Items.Find(Existing, Found)
			&& Found != nullptr
			&& Found.Value == 531;
		Items.Add(Existing, MakeObject(631));
		Items.Add(MakeKey(531, n"InoutB"), MakeObject(632));
		StructObjectInout = Items;

		UCoverageStructMapParamValueObject Mutated = nullptr;
		StructObjectInoutMutated =
			Items.Find(Existing, Mutated)
			&& Mutated != nullptr
			&& Mutated.Value == 631;
	}

	// Return a struct-to-object map preserving ReturnB 542.
	UFUNCTION(BlueprintCallable)
	TMap<FMapParamKey, UCoverageStructMapParamValueObject> ReturnStructObject()
	{
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> Items;
		Items.Add(MakeKey(540, n"ReturnA"), MakeObject(541));
		Items.Add(MakeKey(541, n"ReturnB"), MakeObject(542));

		UCoverageStructMapParamValueObject Found = nullptr;
		StructObjectReturnPreserved =
			Items.Find(MakeKey(541, n"ReturnB"), Found)
			&& Found != nullptr
			&& Found.Value == 542;
		return Items;
	}

	// Observe an empty struct-to-object map count.
	UFUNCTION()
	bool StructObjectDefaultEmpty()
	{
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> Empty;
		if (CountStructObjectValue(Empty) != 0)
		{
			return false;
		}
		if (StructObjectValuePreserved)
		{
			return false;
		}
		return StructObjectInout.Num() == 0;
	}

	// Observe value/in/out/inout/return of TMap<FStruct,UObject>.
	UFUNCTION()
	bool StructObjectNominalMatrix()
	{
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> ValueItems;
		ValueItems.Add(MakeKey(500, n"ValueA"), MakeObject(501));
		ValueItems.Add(MakeKey(501, n"ValueB"), MakeObject(502));
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> InItems;
		InItems.Add(MakeKey(510, n"InA"), MakeObject(511));
		InItems.Add(MakeKey(511, n"InB"), MakeObject(512));
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> OutItems;
		FillStructObjectOut(OutItems);
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> InoutItems;
		InoutItems.Add(MakeKey(530, n"InoutA"), MakeObject(531));
		MutateStructObjectInout(InoutItems);
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> Returned = ReturnStructObject();
		if (CountStructObjectValue(ValueItems) != 2)
		{
			return false;
		}
		if (!StructObjectValuePreserved)
		{
			return false;
		}
		if (CountStructObjectIn(InItems) != 2)
		{
			return false;
		}
		if (!StructObjectInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!StructObjectInoutSawOriginal)
		{
			return false;
		}
		if (!StructObjectInoutMutated)
		{
			return false;
		}
		if (!StructObjectReturnPreserved)
		{
			return false;
		}
		return Returned.Num() == 2;
	}

	// Observe that a null object value is not preserved.
	UFUNCTION()
	bool StructObjectNullValueBoundary()
	{
		TMap<FMapParamKey, UCoverageStructMapParamValueObject> Items;
		Items.Add(MakeKey(501, n"ValueB"), nullptr);
		if (CountStructObjectValue(Items) != 1)
		{
			return false;
		}
		return !StructObjectValuePreserved;
	}
}
/** @end */

/**
 * @begin summary-consumer-fixture
 * @summary Preprocessor summary consumer fixture. C++ counts the import of the shared module and ConsumerValue as the second UPROPERTY.
 * @topic Deferred
 */
// Import the shared summary provider counted by the preprocessor summary.
import Tests.Preprocessor.Summary.Shared;

UCLASS()
class USummaryConsumer : UObject
{
	UPROPERTY()
	int ConsumerValue;

	// Observe the default ConsumerValue.
	UFUNCTION()
	int SummaryConsumerDefaultZero()
	{
		return ConsumerValue;
	}

	// Observe the assigned ConsumerValue boundary.
	UFUNCTION()
	int SummaryConsumerAssignedBoundary()
	{
		ConsumerValue = 11;
		return ConsumerValue;
	}
}
/** @end */

/**
 * @begin summary-shared-fixture
 * @summary Preprocessor summary shared fixture: one enum, one delegate, one class, one function, and two properties. C++ counts those summary rows. Keep GetAmount, SharedValue, and ESummaryState.
 * @topic Deferred
 */
UENUM()
enum ESummaryState
{
	Idle,
	Active
}

// A summary-counted delegate with a float return.
delegate float FSummaryDelegate();

UCLASS()
class USummaryShared : UObject
{
	// The amount counted as the module's one function.
	UFUNCTION()
	float GetAmount()
	{
		return 3.0;
	}

	UPROPERTY()
	int SharedValue;

	// Observe GetAmount on this shared object.
	UFUNCTION()
	float SummarySharedGetAmountNominal()
	{
		return GetAmount();
	}

	// Observe the default SharedValue.
	UFUNCTION()
	int SummarySharedDefaultZero()
	{
		return SharedValue;
	}

	// Observe that Idle and Active are distinct.
	UFUNCTION()
	bool SummaryStateIdleActiveBoundary()
	{
		return ESummaryState::Idle != ESummaryState::Active;
	}
}
/** @end */

/**
 * @begin u-struct-advanced-metadata
 * @summary DisplayName, ToolTip, Clamp, UI, and Units metadata on a USTRUCT. C++ compiles the module and reads Count/Ratio/Angle/Label on the generated struct. Keep the UPROPERTY name Data.
 */
USTRUCT(meta=(DisplayName="Coverage Metadata Struct", ToolTip="Struct tooltip text", ShortToolTip="Struct short tooltip", CoverageStructKey="StructValue"))
struct FStructMetadataCarrier
{
	UPROPERTY(EditAnywhere, Category="Coverage|StructMeta", meta=(DisplayName="Count Value", ToolTip="Count tooltip text", ShortToolTip="Count short tooltip", CoveragePropertyKey="CountValue", ClampMin="1", ClampMax="9"))
	int Count = 3;

	UPROPERTY(EditAnywhere, Category="Coverage|StructMeta", meta=(DisplayName="Ratio Value", UIMin="0.0", UIMax="1.0", Units="Percent"))
	float Ratio = 0.5;

	UPROPERTY(EditAnywhere, Category="Coverage|StructMeta", meta=(ClampMin="-180.0", ClampMax="180.0", UIMin="-90.0", UIMax="90.0", Units="Degrees"))
	float Angle = 15.0;

	UPROPERTY(BlueprintReadOnly, meta=(DisplayName="Label Value", ToolTip="Label tooltip text"))
	FString Label = "Initial";
}

UCLASS()
class ACoverageStructMetadataActor : AActor
{
	UPROPERTY()
	FStructMetadataCarrier Data;

	// Observe the metadata carrier defaults on this actor.
	UFUNCTION()
	bool AdvancedMetadataMemberDefaults()
	{
		if (Data.Count != 3)
		{
			return false;
		}
		if (Data.Ratio != 0.5)
		{
			return false;
		}
		if (Data.Angle != 15.0)
		{
			return false;
		}
		return Data.Label == "Initial";
	}

	// Observe the zero/empty write boundary.
	UFUNCTION()
	bool AdvancedMetadataEmptyZeroBoundary()
	{
		FStructMetadataCarrier Carrier;
		Carrier.Count = 0;
		Carrier.Ratio = 0.0;
		Carrier.Angle = 0.0;
		Carrier.Label = "";
		if (Carrier.Count != 0)
		{
			return false;
		}
		if (Carrier.Ratio != 0.0)
		{
			return false;
		}
		if (Carrier.Angle != 0.0)
		{
			return false;
		}
		return Carrier.Label == "";
	}

	// Observe that copying the metadata carrier does not alias it.
	UFUNCTION()
	bool AdvancedMetadataCopyIndependence()
	{
		FStructMetadataCarrier Original;
		FStructMetadataCarrier Copy = Original;
		Copy.Count = 0;
		Copy.Ratio = 0.0;
		Copy.Angle = 0.0;
		Copy.Label = "";
		if (Original.Count != 3)
		{
			return false;
		}
		if (Original.Ratio != 0.5)
		{
			return false;
		}
		if (Original.Angle != 15.0)
		{
			return false;
		}
		if (Original.Label != "Initial")
		{
			return false;
		}
		if (Copy.Count != 0)
		{
			return false;
		}
		return Copy.Label == "";
	}
}
/** @end */

/**
 * @begin u-struct-advanced-usage
 * @summary Constructors, opEquals, opCmp, opAdd, and nested containers on an advanced USTRUCT. C++ reads ComparisonResult, AdditionValue, and ComplexData.Inner after BeginPlay.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FAdvancedStruct
{
	UPROPERTY(BlueprintReadWrite, Category="Data")
	int Value = 0;

	UPROPERTY(BlueprintReadWrite, Category="Data")
	FString Name = "Default";

	UPROPERTY(BlueprintReadWrite, Category="Data")
	FVector Position;

	// Default-construct Value 0, Name Default, and a zero Position.
	FAdvancedStruct()
	{
		Value = 0;
		Name = "Default";
		Position = FVector(0, 0, 0);
	}

	// Construct from a value and name with a zero Position.
	FAdvancedStruct(int InValue, FString InName)
	{
		Value = InValue;
		Name = InName;
		Position = FVector(0, 0, 0);
	}

	// Compare two instances by Value and Name.
	bool opEquals(const FAdvancedStruct&in Other) const
	{
		if (Value != Other.Value)
		{
			return false;
		}
		return Name == Other.Name;
	}

	// Compare two instances by Value.
	int opCmp(const FAdvancedStruct&in Other) const
	{
		if (Value < Other.Value)
		{
			return -1;
		}

		if (Value > Other.Value)
		{
			return 1;
		}

		return 0;
	}

	// Add two instances component-wise, concatenating Name.
	FAdvancedStruct opAdd(const FAdvancedStruct&in Other) const
	{
		FAdvancedStruct Result;
		Result.Value = Value + Other.Value;
		Result.Name = Name + Other.Name;
		Result.Position = Position + Other.Position;
		return Result;
	}
}

USTRUCT(BlueprintType)
struct FComplexStruct
{
	UPROPERTY(BlueprintReadWrite)
	FAdvancedStruct Inner;

	UPROPERTY(BlueprintReadWrite)
	TArray<FAdvancedStruct> StructArray;

	UPROPERTY(BlueprintReadWrite)
	TMap<int, FAdvancedStruct> StructMap;
}

UCLASS()
class ACoverageMacrosUStructActor : AActor
{
	UPROPERTY(BlueprintReadWrite)
	FAdvancedStruct Data1;

	UPROPERTY(BlueprintReadWrite)
	FAdvancedStruct Data2;

	UPROPERTY(BlueprintReadWrite)
	FComplexStruct ComplexData;

	UPROPERTY()
	int ComparisonResult = -1;

	UPROPERTY()
	int AdditionValue = 0;

	// WorldStory: BeginPlay constructs, compares, adds, and nests advanced structs.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data1 = FAdvancedStruct(100, "First");
		Data2 = FAdvancedStruct(200, "Second");

		ComparisonResult = (Data1 == Data2) ? 0 : 1;
		check(ComparisonResult == 1);

		FAdvancedStruct Sum = Data1 + Data2;
		AdditionValue = Sum.Value;
		check(AdditionValue == 300);
		check(Sum.Name == "FirstSecond");

		ComplexData.Inner = FAdvancedStruct(500, "Inner");
		ComplexData.StructArray.Add(Data1);
		ComplexData.StructArray.Add(Data2);
		ComplexData.StructMap.Add(1, Data1);
		ComplexData.StructMap.Add(2, Data2);

		check(ComplexData.StructArray.Num() == 2);
		check(ComplexData.StructArray[0].Value == 100);
		check(ComplexData.StructArray[1].Value == 200);

		check(ComplexData.StructMap.Num() == 2);
		check(ComplexData.StructMap[1].Value == 100);
		check(ComplexData.StructMap[2].Value == 200);
	}

	// Observe the default constructor result.
	UFUNCTION()
	bool AdvancedDefaultEmpty()
	{
		FAdvancedStruct Empty;
		if (Empty.Value != 0)
		{
			return false;
		}
		if (Empty.Name != "Default")
		{
			return false;
		}
		return Empty.Position.IsNearlyZero();
	}

	// Observe that unequal constructed instances compare false.
	UFUNCTION()
	bool AdvancedEqualsFalse()
	{
		FAdvancedStruct First(100, "First");
		FAdvancedStruct Second(200, "Second");
		bool AreEqual = (First == Second);
		return AreEqual == false;
	}

	// Observe opCmp when the left Value is smaller.
	UFUNCTION()
	int AdvancedCmpLess()
	{
		FAdvancedStruct First(100, "First");
		FAdvancedStruct Second(200, "Second");
		return First.opCmp(Second);
	}

	// Observe opAdd concatenating Value and Name.
	UFUNCTION()
	bool AdvancedAddNominal()
	{
		FAdvancedStruct First(100, "First");
		FAdvancedStruct Second(200, "Second");
		FAdvancedStruct Sum = First + Second;
		if (Sum.Value != 300)
		{
			return false;
		}
		return Sum.Name == "FirstSecond";
	}

	// Observe that copying an advanced struct does not alias it.
	UFUNCTION()
	bool AdvancedCopyIndependence()
	{
		FAdvancedStruct Original(100, "First");
		FAdvancedStruct Copy = Original;
		Copy.Value = 0;
		Copy.Name = "";
		if (Original.Value != 100)
		{
			return false;
		}
		if (Original.Name != "First")
		{
			return false;
		}
		if (Copy.Value != 0)
		{
			return false;
		}
		return Copy.Name.IsEmpty();
	}
}
/** @end */

/**
 * @begin u-struct-as-parameter
 * @summary Value, const &in, &out, and &inout USTRUCT parameters. C++ reads the four result fields after BeginPlay. Keep the UPROPERTY names ValueParam, InParam, OutParam, and InoutParam.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FParamStruct
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	FString Name;
}

UCLASS()
class ACoverageStructParamActor : AActor
{
	UPROPERTY()
	FParamStruct ValueParam;

	UPROPERTY()
	FParamStruct InParam;

	UPROPERTY()
	FParamStruct OutParam;

	UPROPERTY()
	FParamStruct InoutParam;

	/*
	 * By-value UStruct params are immutable in this fork; mutating a local copy
	 * still demonstrates that the caller's struct is unaffected.
	 */
	void ModifyByValue(FParamStruct Param)
	{
		FParamStruct Local = Param;
		Local.Value = 999;
	}

	// Read a const-ref struct into InParam.
	void ReadByConstRef(const FParamStruct&in Param)
	{
		InParam.Value = Param.Value;
		InParam.Name = Param.Name;
	}

	// Write a struct through an &out parameter.
	void WriteByRef(FParamStruct&out Param)
	{
		Param.Value = 777;
		Param.Name = "Modified";
	}

	// Mutate a struct through an &inout parameter.
	void MutateInout(FParamStruct&inout Param)
	{
		Param.Value += 333;
		Param.Name += "_Inout";
	}

	// WorldStory: BeginPlay exercises value, in, out, and inout struct parameters.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ValueParam.Value = 100;
		ValueParam.Name = "Original";
		ModifyByValue(ValueParam);

		FParamStruct Source;
		Source.Value = 200;
		Source.Name = "Source";
		ReadByConstRef(Source);

		WriteByRef(OutParam);

		InoutParam.Value = 300;
		InoutParam.Name = "Mutable";
		MutateInout(InoutParam);
	}

	// Observe empty parameter structs before BeginPlay.
	UFUNCTION()
	bool ParamDefaultEmpty()
	{
		if (ValueParam.Value != 0)
		{
			return false;
		}
		if (ValueParam.Name.Len() != 0)
		{
			return false;
		}
		if (OutParam.Value != 0)
		{
			return false;
		}
		return InoutParam.Value == 0;
	}

	// Observe value/in/out/inout results after BeginPlay.
	UFUNCTION()
	bool ParamNominalBeginPlay()
	{
		BeginPlay();
		if (ValueParam.Value != 100)
		{
			return false;
		}
		if (ValueParam.Name != "Original")
		{
			return false;
		}
		if (InParam.Value != 200)
		{
			return false;
		}
		if (InParam.Name != "Source")
		{
			return false;
		}
		if (OutParam.Value != 777)
		{
			return false;
		}
		if (OutParam.Name != "Modified")
		{
			return false;
		}
		if (InoutParam.Value != 633)
		{
			return false;
		}
		return InoutParam.Name == "Mutable_Inout";
	}

	// Observe that ModifyByValue does not rewrite the caller.
	UFUNCTION()
	bool ParamValueCopyIndependence()
	{
		FParamStruct Source;
		Source.Value = 0;
		Source.Name = "";
		ModifyByValue(Source);
		if (Source.Value != 0)
		{
			return false;
		}
		return Source.Name.Len() == 0;
	}
}
/** @end */

/**
 * @begin u-struct-as-return
 * @summary Returning a USTRUCT from CreateStruct into Result. C++ reads Result after BeginPlay. Keep the UPROPERTY names ID, Description, Position, and Result.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FReturnStruct
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FString Description;

	UPROPERTY()
	FVector Position;
}

UCLASS()
class ACoverageStructReturnActor : AActor
{
	UPROPERTY()
	FReturnStruct Result;

	// Build a return struct from an id and description.
	FReturnStruct CreateStruct(int InID, FString InDesc)
	{
		FReturnStruct New;
		New.ID = InID;
		New.Description = InDesc;
		New.Position = FVector(InID * 10.0f, InID * 20.0f, InID * 30.0f);
		return New;
	}

	// WorldStory: BeginPlay stores CreateStruct(42, "Test Result") in Result.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Result = CreateStruct(42, "Test Result");
	}

	// Observe the empty Result before BeginPlay.
	UFUNCTION()
	bool ReturnDefaultEmpty()
	{
		if (Result.ID != 0)
		{
			return false;
		}
		if (Result.Description.Len() != 0)
		{
			return false;
		}
		return Result.Position.IsNearlyZero();
	}

	// Observe CreateStruct stored in Result after BeginPlay.
	UFUNCTION()
	bool ReturnNominalBeginPlay()
	{
		BeginPlay();
		if (Result.ID != 42)
		{
			return false;
		}
		if (Result.Description != "Test Result")
		{
			return false;
		}
		return Result.Position.Equals(FVector(420.0f, 840.0f, 1260.0f), 0.001);
	}

	// Observe CreateStruct of zeros and an empty description.
	UFUNCTION()
	bool ReturnZeroBoundary()
	{
		FReturnStruct Empty = CreateStruct(0, "");
		if (Empty.ID != 0)
		{
			return false;
		}
		if (Empty.Description.Len() != 0)
		{
			return false;
		}
		return Empty.Position.Equals(FVector(0.0f, 0.0f, 0.0f), 0.001);
	}
}
/** @end */

/**
 * @begin u-struct-basic-declaration
 * @summary A USTRUCT, a plain script struct, and a nested USTRUCT on an actor. C++ reads SimpleData and NestedData by path after BeginPlay.
 * @topic BeginPlay
 */
USTRUCT()
struct FSimpleStruct
{
	UPROPERTY()
	int Value = 42;
}

struct FPlainStruct
{
	int X = 10;
	int Y = 20;
}

USTRUCT()
struct FNestedOuter
{
	UPROPERTY()
	int OuterValue = 100;

	UPROPERTY()
	FSimpleStruct InnerStruct;
}

UCLASS()
class ACoverageStructBasicActor : AActor
{
	UPROPERTY()
	FSimpleStruct SimpleData;

	UPROPERTY()
	FNestedOuter NestedData;

	FPlainStruct PlainData;

	// WorldStory: BeginPlay writes the reflected nested values C++ reads by path.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SimpleData.Value = 99;
		NestedData.OuterValue = 200;
		NestedData.InnerStruct.Value = 300;
		PlainData.X = 50;
		PlainData.Y = 75;
	}

	// Observe the FSimpleStruct default.
	UFUNCTION()
	bool SimpleDefaultEmpty()
	{
		FSimpleStruct LocalSimple;
		return LocalSimple.Value == 42;
	}

	// Observe the plain script struct defaults.
	UFUNCTION()
	bool PlainDefaultEmpty()
	{
		FPlainStruct LocalPlain;
		if (LocalPlain.X != 10)
		{
			return false;
		}
		return LocalPlain.Y == 20;
	}

	// Observe nested defaults including the inner USTRUCT default.
	UFUNCTION()
	bool NestedDefaultInner()
	{
		FNestedOuter LocalNested;
		if (LocalNested.OuterValue != 100)
		{
			return false;
		}
		return LocalNested.InnerStruct.Value == 42;
	}

	// Observe that copying FSimpleStruct does not alias it.
	UFUNCTION()
	bool SimpleCopyIndependence()
	{
		FSimpleStruct Original;
		FSimpleStruct Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 42)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin u-struct-blueprint-generated-class-boundary
 * @summary A BlueprintType struct inherited by a Blueprint child. C++ reads Payload and RuntimeCopy after BeginPlay. Keep those UPROPERTY names and RuntimeCount.
 * @topic BeginPlay
 */
USTRUCT(BlueprintType)
struct FBlueprintBoundaryStruct
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int Count = 23;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Label = "StructDefault";
}

UCLASS()
class ACoverageStructBlueprintBoundaryActor : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FBlueprintBoundaryStruct Payload;

	UPROPERTY()
	FBlueprintBoundaryStruct RuntimeCopy;

	UPROPERTY()
	int RuntimeCount = 0;

	// WorldStory: BeginPlay copies Payload, mutates the copy, and records RuntimeCount.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RuntimeCopy = Payload;
		RuntimeCopy.Count += 5;
		RuntimeCopy.Label = Payload.Label + "_Runtime";
		RuntimeCount = RuntimeCopy.Count;
	}

	// Observe the BlueprintType struct default.
	UFUNCTION()
	bool BoundaryStructDefaultEmpty()
	{
		FBlueprintBoundaryStruct LocalPayload;
		if (LocalPayload.Count != 23)
		{
			return false;
		}
		return LocalPayload.Label == "StructDefault";
	}

	// Observe the runtime mutation of a copy without rewriting the original.
	UFUNCTION()
	bool BoundaryStructRuntimeMutation()
	{
		FBlueprintBoundaryStruct LocalPayload;
		FBlueprintBoundaryStruct LocalCopy = LocalPayload;
		LocalCopy.Count += 5;
		LocalCopy.Label = LocalPayload.Label + "_Runtime";
		int LocalRuntimeCount = LocalCopy.Count;
		if (LocalPayload.Count != 23)
		{
			return false;
		}
		if (LocalPayload.Label != "StructDefault")
		{
			return false;
		}
		if (LocalCopy.Count != 28)
		{
			return false;
		}
		if (LocalCopy.Label != "StructDefault_Runtime")
		{
			return false;
		}
		return LocalRuntimeCount == 28;
	}

	// Observe that copying the boundary struct does not alias it.
	UFUNCTION()
	bool BoundaryStructCopyIndependence()
	{
		FBlueprintBoundaryStruct Original;
		FBlueprintBoundaryStruct Copy = Original;
		Copy.Count = 0;
		Copy.Label = "";
		if (Original.Count != 23)
		{
			return false;
		}
		if (Original.Label != "StructDefault")
		{
			return false;
		}
		if (Copy.Count != 0)
		{
			return false;
		}
		return Copy.Label.IsEmpty();
	}
}
/** @end */

/**
 * @begin u-struct-container-member-shape-matrix
 * @summary USTRUCT members that are TArray/TMap/TSet of structs. C++ reads KeyToScoreFindWorked, KeyToValueFoundScore, and KeySet flags after BeginPlay. Keep Data and the find/remove UPROPERTY names.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FStructMemberContainerKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FStructMemberContainerKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 719 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 719) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FStructMemberContainerValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

USTRUCT(BlueprintType)
struct FStructContainerOwner
{
	UPROPERTY()
	TArray<FStructMemberContainerValue> Values;

	UPROPERTY()
	TMap<int, FStructMemberContainerValue> IntToValue;

	UPROPERTY()
	TMap<FStructMemberContainerKey, int> KeyToScore;

	UPROPERTY()
	TMap<FStructMemberContainerKey, FStructMemberContainerValue> KeyToValue;

	UPROPERTY()
	TSet<FStructMemberContainerKey> KeySet;
}

UCLASS()
class ACoverageStructContainerMemberActor : AActor
{
	UPROPERTY()
	FStructContainerOwner Data;

	UPROPERTY()
	bool KeyToScoreFindWorked = false;

	UPROPERTY()
	int KeyToScoreFound = 0;

	UPROPERTY()
	bool KeyToValueFindWorked = false;

	UPROPERTY()
	int KeyToValueFoundScore = 0;

	UPROPERTY()
	bool KeySetContainsWorked = false;

	UPROPERTY()
	bool KeySetRemoveWorked = false;

	// Build a container key from an id and tag.
	FStructMemberContainerKey MakeKey(int ID, FName Tag)
	{
		FStructMemberContainerKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a container value from a score and label.
	FStructMemberContainerValue MakeValue(int Score, FString Label)
	{
		FStructMemberContainerValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// WorldStory: BeginPlay fills array/map/set members, finds duplicates, and removes a set key.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data.Values.Add(MakeValue(10, "ArrayA"));
		Data.Values.Add(MakeValue(11, "ArrayB"));

		Data.IntToValue.Add(20, MakeValue(20, "MapValueA"));
		Data.IntToValue.Add(21, MakeValue(21, "MapValueB"));

		FStructMemberContainerKey Alpha = MakeKey(30, n"Alpha");
		FStructMemberContainerKey AlphaDuplicate = MakeKey(30, n"Alpha");
		FStructMemberContainerKey Beta = MakeKey(31, n"Beta");

		Data.KeyToScore.Add(Alpha, 300);
		Data.KeyToScore.Add(Beta, 310);
		KeyToScoreFindWorked = Data.KeyToScore.Find(AlphaDuplicate, KeyToScoreFound);

		Data.KeyToValue.Add(Alpha, MakeValue(400, "StructMapA"));
		Data.KeyToValue.Add(Beta, MakeValue(410, "StructMapB"));
		FStructMemberContainerValue FoundValue;
		KeyToValueFindWorked = Data.KeyToValue.Find(AlphaDuplicate, FoundValue);
		KeyToValueFoundScore = FoundValue.Score;

		Data.KeySet.Add(Alpha);
		Data.KeySet.Add(AlphaDuplicate);
		Data.KeySet.Add(Beta);
		KeySetContainsWorked = Data.KeySet.Contains(AlphaDuplicate) && Data.KeySet.Num() == 2;
		KeySetRemoveWorked = Data.KeySet.Remove(AlphaDuplicate) && !Data.KeySet.Contains(Alpha) && Data.KeySet.Contains(Beta);
	}

	// Observe empty Data containers before BeginPlay.
	UFUNCTION()
	bool ContainerMemberDefaultEmpty()
	{
		if (Data.Values.Num() != 0)
		{
			return false;
		}
		if (Data.IntToValue.Num() != 0)
		{
			return false;
		}
		if (Data.KeyToScore.Num() != 0)
		{
			return false;
		}
		if (Data.KeyToValue.Num() != 0)
		{
			return false;
		}
		if (Data.KeySet.Num() != 0)
		{
			return false;
		}
		if (KeyToScoreFindWorked)
		{
			return false;
		}
		return KeyToScoreFound == 0;
	}

	// Observe container members after BeginPlay.
	UFUNCTION()
	bool ContainerMemberNominalBeginPlay()
	{
		BeginPlay();
		if (Data.Values.Num() != 2)
		{
			return false;
		}
		if (Data.Values[0].Score != 10)
		{
			return false;
		}
		if (Data.IntToValue.Num() != 2)
		{
			return false;
		}
		if (!KeyToScoreFindWorked)
		{
			return false;
		}
		if (KeyToScoreFound != 300)
		{
			return false;
		}
		if (!KeyToValueFindWorked)
		{
			return false;
		}
		if (KeyToValueFoundScore != 400)
		{
			return false;
		}
		if (!KeySetContainsWorked)
		{
			return false;
		}
		if (!KeySetRemoveWorked)
		{
			return false;
		}
		return Data.KeySet.Num() == 1;
	}

	// Observe a zero key and empty value.
	UFUNCTION()
	bool ContainerMemberZeroKeyBoundary()
	{
		FStructMemberContainerKey Zero = MakeKey(0, n"");
		FStructMemberContainerValue Empty = MakeValue(0, "");
		if (Zero.ID != 0)
		{
			return false;
		}
		if (Empty.Score != 0)
		{
			return false;
		}
		if (Empty.Label.Len() != 0)
		{
			return false;
		}
		return Zero.Hash() == uint32(0);
	}
}
/** @end */

/**
 * @begin u-struct-container-parameter-shape-matrix
 * @summary TArray/TMap/TSet of USTRUCT as value/in/out/inout/return. ArrayValueCount 2, ArrayInCount 2, MapValueCount 2, MapInCount 2, SetReturnContains true. Empty out/inout/return containers before BeginPlay.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FStructContainerParamItem
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FStructContainerParamItem&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 131 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 131) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructContainerParamActor : AActor
{
	UPROPERTY()
	TArray<FStructContainerParamItem> ArrayOut;

	UPROPERTY()
	TArray<FStructContainerParamItem> ArrayInout;

	UPROPERTY()
	TArray<FStructContainerParamItem> ArrayReturn;

	UPROPERTY()
	TMap<int, FStructContainerParamItem> MapOut;

	UPROPERTY()
	TMap<int, FStructContainerParamItem> MapInout;

	UPROPERTY()
	TMap<int, FStructContainerParamItem> MapReturn;

	UPROPERTY()
	TSet<FStructContainerParamItem> SetOut;

	UPROPERTY()
	TSet<FStructContainerParamItem> SetInout;

	UPROPERTY()
	TSet<FStructContainerParamItem> SetReturn;

	UPROPERTY()
	int ArrayValueCount = 0;

	UPROPERTY()
	int ArrayInCount = 0;

	UPROPERTY()
	int MapValueCount = 0;

	UPROPERTY()
	int MapInCount = 0;

	UPROPERTY()
	int SetValueCount = 0;

	UPROPERTY()
	int SetInCount = 0;

	UPROPERTY()
	bool SetReturnContains = false;

	// Build a container item from an id and tag.
	FStructContainerParamItem MakeItem(int ID, FName Tag)
	{
		FStructContainerParamItem Item;
		Item.ID = ID;
		Item.Tag = Tag;
		return Item;
	}

	// Count a TArray of items received by value.
	int CountArrayValue(TArray<FStructContainerParamItem> Items)
	{
		return Items.Num();
	}

	// Count a const TArray of items received as &in.
	int CountArrayIn(const TArray<FStructContainerParamItem>&in Items)
	{
		return Items.Num();
	}

	// Fill an &out array with two items.
	void FillArrayOut(TArray<FStructContainerParamItem>&out Items)
	{
		Items.Add(MakeItem(10, n"ArrayOutA"));
		Items.Add(MakeItem(11, n"ArrayOutB"));
	}

	// Mutate an &inout array by appending and rewriting the first ID.
	void MutateArrayInout(TArray<FStructContainerParamItem>&inout Items)
	{
		Items.Add(MakeItem(12, n"ArrayInoutAdded"));
		FStructContainerParamItem First = Items[0];
		First.ID = 13;
		Items[0] = First;
	}

	// Return an array of two items.
	TArray<FStructContainerParamItem> ReturnArray()
	{
		TArray<FStructContainerParamItem> Items;
		Items.Add(MakeItem(14, n"ArrayReturnA"));
		Items.Add(MakeItem(15, n"ArrayReturnB"));
		return Items;
	}

	// Count a TMap of items received by value.
	int CountMapValue(TMap<int, FStructContainerParamItem> Items)
	{
		return Items.Num();
	}

	// Count a const TMap of items received as &in.
	int CountMapIn(const TMap<int, FStructContainerParamItem>&in Items)
	{
		return Items.Num();
	}

	// Fill an &out map with two items.
	void FillMapOut(TMap<int, FStructContainerParamItem>&out Items)
	{
		Items.Add(20, MakeItem(20, n"MapOutA"));
		Items.Add(21, MakeItem(21, n"MapOutB"));
	}

	// Mutate an &inout map by adding 22 and replacing key 1.
	void MutateMapInout(TMap<int, FStructContainerParamItem>&inout Items)
	{
		Items.Add(22, MakeItem(22, n"MapInoutAdded"));
		Items[1] = MakeItem(23, n"MapInoutReplaced");
	}

	// Return a map of two items.
	TMap<int, FStructContainerParamItem> ReturnMap()
	{
		TMap<int, FStructContainerParamItem> Items;
		Items.Add(24, MakeItem(24, n"MapReturnA"));
		Items.Add(25, MakeItem(25, n"MapReturnB"));
		return Items;
	}

	// Count a TSet of items received by value.
	int CountSetValue(TSet<FStructContainerParamItem> Items)
	{
		return Items.Num();
	}

	// Count a const TSet of items received as &in.
	int CountSetIn(const TSet<FStructContainerParamItem>&in Items)
	{
		return Items.Num();
	}

	// Fill an &out set with two items.
	void FillSetOut(TSet<FStructContainerParamItem>&out Items)
	{
		Items.Add(MakeItem(30, n"SetOutA"));
		Items.Add(MakeItem(31, n"SetOutB"));
	}

	// Mutate an &inout set by adding 32 and removing SetInitialB.
	void MutateSetInout(TSet<FStructContainerParamItem>&inout Items)
	{
		Items.Add(MakeItem(32, n"SetInoutAdded"));
		Items.Remove(MakeItem(2, n"SetInitialB"));
	}

	// Return a set of two items.
	TSet<FStructContainerParamItem> ReturnSet()
	{
		TSet<FStructContainerParamItem> Items;
		Items.Add(MakeItem(33, n"SetReturnA"));
		Items.Add(MakeItem(34, n"SetReturnB"));
		return Items;
	}

	// WorldStory: BeginPlay fills array/map/set value, in, out, inout, and return shapes.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TArray<FStructContainerParamItem> LocalArray;
		LocalArray.Add(MakeItem(1, n"ArrayInitialA"));
		LocalArray.Add(MakeItem(2, n"ArrayInitialB"));
		ArrayValueCount = CountArrayValue(LocalArray);
		ArrayInCount = CountArrayIn(LocalArray);
		FillArrayOut(ArrayOut);
		ArrayInout = LocalArray;
		MutateArrayInout(ArrayInout);
		ArrayReturn = ReturnArray();

		TMap<int, FStructContainerParamItem> LocalMap;
		LocalMap.Add(1, MakeItem(1, n"MapInitialA"));
		LocalMap.Add(2, MakeItem(2, n"MapInitialB"));
		MapValueCount = CountMapValue(LocalMap);
		MapInCount = CountMapIn(LocalMap);
		FillMapOut(MapOut);
		MapInout = LocalMap;
		MutateMapInout(MapInout);
		MapReturn = ReturnMap();

		TSet<FStructContainerParamItem> LocalSet;
		LocalSet.Add(MakeItem(1, n"SetInitialA"));
		LocalSet.Add(MakeItem(2, n"SetInitialB"));
		SetValueCount = CountSetValue(LocalSet);
		SetInCount = CountSetIn(LocalSet);
		FillSetOut(SetOut);
		SetInout = LocalSet;
		MutateSetInout(SetInout);
		SetReturn = ReturnSet();
		SetReturnContains = SetReturn.Contains(MakeItem(34, n"SetReturnB"));
	}

	// Observe empty out containers and default counts before BeginPlay.
	UFUNCTION()
	bool ContainerParamDefaultEmpty()
	{
		if (ArrayOut.Num() != 0)
		{
			return false;
		}
		if (MapOut.Num() != 0)
		{
			return false;
		}
		if (SetOut.Num() != 0)
		{
			return false;
		}
		if (ArrayValueCount != 0)
		{
			return false;
		}
		return !SetReturnContains;
	}

	// Observe BeginPlay container counts and mutated first array ID.
	UFUNCTION()
	bool ContainerParamNominalBeginPlay()
	{
		BeginPlay();
		if (ArrayValueCount != 2)
		{
			return false;
		}
		if (ArrayInCount != 2)
		{
			return false;
		}
		if (MapValueCount != 2)
		{
			return false;
		}
		if (MapInCount != 2)
		{
			return false;
		}
		if (SetValueCount != 2)
		{
			return false;
		}
		if (SetInCount != 2)
		{
			return false;
		}
		if (ArrayOut.Num() != 2)
		{
			return false;
		}
		if (ArrayInout.Num() != 3)
		{
			return false;
		}
		if (ArrayInout[0].ID != 13)
		{
			return false;
		}
		if (ArrayReturn.Num() != 2)
		{
			return false;
		}
		if (MapOut.Num() != 2)
		{
			return false;
		}
		if (MapReturn.Num() != 2)
		{
			return false;
		}
		if (SetOut.Num() != 2)
		{
			return false;
		}
		return SetReturnContains;
	}

	// Observe empty container value counts.
	UFUNCTION()
	int ContainerParamEmptyCountBoundary()
	{
		TArray<FStructContainerParamItem> EmptyArray;
		TMap<int, FStructContainerParamItem> EmptyMap;
		TSet<FStructContainerParamItem> EmptySet;
		return CountArrayValue(EmptyArray) + CountMapValue(EmptyMap) + CountSetValue(EmptySet);
	}
}
/** @end */

/**
 * @begin u-struct-declaration-and-construction-edge-matrix
 * @summary Empty USTRUCT, constructors, copy-init versus assign, and an empty-struct delegate. C++ reads DefaultConstructed, ExplicitConstructed, CopyInitialized, Assigned, and the empty-delegate counts after BeginPlay.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FEmptyCoverageStruct
{
}

USTRUCT(BlueprintType)
struct FConstructedStruct
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	FString Label = "Default";

	// Default-construct Value 7 and Label DefaultCtor.
	FConstructedStruct()
	{
		Value = 7;
		Label = "DefaultCtor";
	}

	// Construct from a value and label.
	FConstructedStruct(int InValue, FString InLabel)
	{
		Value = InValue;
		Label = InLabel;
	}

	// Copy-construct with Value+100 and Label suffixed _CopyCtor.
	FConstructedStruct(const FConstructedStruct&in Other)
	{
		Value = Other.Value + 100;
		Label = Other.Label + "_CopyCtor";
	}
}

struct FPlainConstructionStruct
{
	int X = 2;
	int Y = 3;

	// Default-construct X 5 and Y 6.
	FPlainConstructionStruct()
	{
		X = 5;
		Y = 6;
	}

	// Construct from X and Y.
	FPlainConstructionStruct(int InX, int InY)
	{
		X = InX;
		Y = InY;
	}
}

// A delegate that takes an empty coverage struct and returns an int.
delegate int FEmptyStructSignal(FEmptyCoverageStruct Payload);

UCLASS()
class ACoverageStructConstructionEdgeActor : AActor
{
	UPROPERTY()
	FEmptyCoverageStruct EmptyProperty;

	UPROPERTY()
	FConstructedStruct DefaultConstructed;

	UPROPERTY()
	FConstructedStruct ExplicitConstructed;

	UPROPERTY()
	FConstructedStruct CopyInitialized;

	UPROPERTY()
	FConstructedStruct Assigned;

	UPROPERTY()
	int PlainDefaultSum = 0;

	UPROPERTY()
	int PlainExplicitSum = 0;

	UPROPERTY()
	int EmptyValueCallCount = 0;

	UPROPERTY()
	int EmptyDelegateCallCount = 0;

	UPROPERTY()
	int EmptyDelegateResult = 0;

	UPROPERTY()
	FEmptyStructSignal EmptySignal;

	// Accept an empty struct by value and count the call.
	UFUNCTION(BlueprintCallable)
	int AcceptEmptyValue(FEmptyCoverageStruct Payload)
	{
		EmptyValueCallCount += 1;
		return EmptyValueCallCount;
	}

	// Fill an out empty struct and count the call by 10.
	UFUNCTION(BlueprintCallable)
	void FillEmptyOut(FEmptyCoverageStruct&out Payload)
	{
		EmptyValueCallCount += 10;
	}

	// Return an empty struct and count the call by 100.
	UFUNCTION(BlueprintCallable)
	FEmptyCoverageStruct ReturnEmpty()
	{
		EmptyValueCallCount += 100;
		FEmptyCoverageStruct Payload;
		return Payload;
	}

	// Handle the empty-struct delegate.
	UFUNCTION()
	int HandleEmpty(FEmptyCoverageStruct Payload)
	{
		EmptyDelegateCallCount += 1;
		return 77;
	}

	// WorldStory: BeginPlay constructs, copy-inits, assigns, and executes the empty delegate.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FConstructedStruct LocalDefault;
		DefaultConstructed = LocalDefault;

		ExplicitConstructed = FConstructedStruct(21, "Explicit");

		FConstructedStruct Source(31, "Source");
		FConstructedStruct Copy(Source);
		CopyInitialized = Copy;

		Assigned = Source;

		FPlainConstructionStruct PlainDefault;
		PlainDefaultSum = PlainDefault.X + PlainDefault.Y;

		FPlainConstructionStruct PlainExplicit(9, 10);
		PlainExplicitSum = PlainExplicit.X + PlainExplicit.Y;

		EmptySignal.BindUFunction(this, n"HandleEmpty");
		EmptyDelegateResult = EmptySignal.Execute(EmptyProperty);
	}

	// Observe the default constructor result.
	UFUNCTION()
	bool ConstructedDefaultCtor()
	{
		FConstructedStruct LocalDefault;
		if (LocalDefault.Value != 7)
		{
			return false;
		}
		return LocalDefault.Label == "DefaultCtor";
	}

	// Observe the explicit constructor result.
	UFUNCTION()
	bool ConstructedExplicitCtor()
	{
		FConstructedStruct ExplicitLocal(21, "Explicit");
		if (ExplicitLocal.Value != 21)
		{
			return false;
		}
		return ExplicitLocal.Label == "Explicit";
	}

	// Observe the copy constructor offset.
	UFUNCTION()
	bool ConstructedCopyCtor()
	{
		FConstructedStruct Source(31, "Source");
		FConstructedStruct Copy(Source);
		if (Copy.Value != 131)
		{
			return false;
		}
		if (Copy.Label != "Source_CopyCtor")
		{
			return false;
		}
		return Source.Value == 31;
	}

	// Observe that assignment does not run the copy constructor.
	UFUNCTION()
	bool ConstructedAssignNoCopyCtor()
	{
		FConstructedStruct Source(31, "Source");
		FConstructedStruct AssignedLocal;
		AssignedLocal = Source;
		if (AssignedLocal.Value != 31)
		{
			return false;
		}
		return AssignedLocal.Label == "Source";
	}

	// Observe the plain default-constructor sum.
	UFUNCTION()
	int PlainDefaultSumValue()
	{
		FPlainConstructionStruct PlainDefault;
		return PlainDefault.X + PlainDefault.Y;
	}

	// Observe the plain explicit-constructor sum.
	UFUNCTION()
	int PlainExplicitSumValue()
	{
		FPlainConstructionStruct PlainExplicit(9, 10);
		return PlainExplicit.X + PlainExplicit.Y;
	}
}
/** @end */

/**
 * @begin u-struct-default-value-type-matrix
 * @summary CDO defaults plus an empty-container runtime mask. C++ reads Count, Weight, Label, Tag, State, and RuntimeEmptyContainerMask after BeginPlay.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum EStructDefaultState
{
	None,
	Ready,
	Complete
}

USTRUCT(BlueprintType)
struct FStructDefaultValueMatrix
{
	UPROPERTY()
	bool bEnabled = true;

	UPROPERTY()
	int Count = 17;

	UPROPERTY()
	double Weight = 2.5;

	UPROPERTY()
	FString Label = "DefaultLabel";

	UPROPERTY()
	FName Tag = n"DefaultTag";

	UPROPERTY()
	EStructDefaultState State = EStructDefaultState::Ready;

	UPROPERTY()
	FVector Location = FVector(1, 2, 3);

	UPROPERTY()
	FRotator Rotation = FRotator(10, 20, 30);

	UPROPERTY()
	FVector2D Screen = FVector2D(4, 5);

	UPROPERTY()
	FColor Color = FColor(10, 20, 30, 40);

	UPROPERTY()
	FLinearColor LinearColor = FLinearColor(0.1, 0.2, 0.3, 0.4);

	UPROPERTY()
	AActor ActorRef;

	UPROPERTY()
	TArray<int> Numbers;

	UPROPERTY()
	TMap<FName, int> Scores;

	UPROPERTY()
	TSet<FName> Tags;
}

UCLASS()
class ACoverageStructDefaultValueActor : AActor
{
	UPROPERTY()
	FStructDefaultValueMatrix Data;

	UPROPERTY()
	int RuntimeEmptyContainerMask = 0;

	// WorldStory: BeginPlay records which default containers and ActorRef are empty.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (Data.Numbers.Num() == 0)
		{
			RuntimeEmptyContainerMask |= 1;
		}

		if (Data.Scores.Num() == 0)
		{
			RuntimeEmptyContainerMask |= 2;
		}

		if (Data.Tags.Num() == 0)
		{
			RuntimeEmptyContainerMask |= 4;
		}

		if (Data.ActorRef == nullptr)
		{
			RuntimeEmptyContainerMask |= 8;
		}
	}

	// Observe CDO defaults before BeginPlay.
	UFUNCTION()
	bool DefaultValueMatrixCdoDefaults()
	{
		if (!Data.bEnabled)
		{
			return false;
		}
		if (Data.Count != 17)
		{
			return false;
		}
		if (Data.Weight != 2.5)
		{
			return false;
		}
		if (Data.Label != "DefaultLabel")
		{
			return false;
		}
		if (Data.Tag != n"DefaultTag")
		{
			return false;
		}
		if (Data.State != EStructDefaultState::Ready)
		{
			return false;
		}
		if (!Data.Location.Equals(FVector(1, 2, 3), 0.001))
		{
			return false;
		}
		if (Data.ActorRef != nullptr)
		{
			return false;
		}
		if (Data.Numbers.Num() != 0)
		{
			return false;
		}
		if (Data.Scores.Num() != 0)
		{
			return false;
		}
		if (Data.Tags.Num() != 0)
		{
			return false;
		}
		return RuntimeEmptyContainerMask == 0;
	}

	// Observe the empty-container mask after BeginPlay.
	UFUNCTION()
	bool DefaultValueMatrixEmptyMaskAfterBeginPlay()
	{
		BeginPlay();
		return RuntimeEmptyContainerMask == 15;
	}

	// Observe that filled containers leave only the null ActorRef bit.
	UFUNCTION()
	bool DefaultValueMatrixFilledBoundary()
	{
		Data.Numbers.Add(1);
		Data.Scores.Add(n"Score", 2);
		Data.Tags.Add(n"Tag");
		BeginPlay();
		return RuntimeEmptyContainerMask == 8;
	}
}
/** @end */

/**
 * @begin u-struct-enum-text-and-property-flags
 * @summary Enum and FText members plus SaveGame and Transient flags. C++ reads State, Description, SavedScore, and RuntimeScratch after BeginPlay.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum EStructMemberState
{
	Idle,
	Running,
	Finished
}

USTRUCT(BlueprintType)
struct FStructMemberReflectionData
{
	UPROPERTY(EditAnywhere)
	EStructMemberState State = EStructMemberState::Idle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Description;

	UPROPERTY(SaveGame)
	int SavedScore = 7;

	UPROPERTY(Transient)
	int RuntimeScratch = 9;
}

UCLASS()
class ACoverageStructMemberReflectionActor : AActor
{
	UPROPERTY()
	FStructMemberReflectionData Data;

	// WorldStory: BeginPlay writes enum, text, SaveGame, and Transient members.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data.State = EStructMemberState::Finished;
		Data.Description = FText::FromString("Struct text value");
		Data.SavedScore = 42;
		Data.RuntimeScratch = 88;
	}

	// Observe CDO defaults before BeginPlay.
	UFUNCTION()
	bool EnumTextFlagsDefaultEmpty()
	{
		if (Data.State != EStructMemberState::Idle)
		{
			return false;
		}
		if (Data.SavedScore != 7)
		{
			return false;
		}
		return Data.RuntimeScratch == 9;
	}

	// Observe enum/text/flag values after BeginPlay.
	UFUNCTION()
	bool EnumTextFlagsNominalBeginPlay()
	{
		BeginPlay();
		if (Data.State != EStructMemberState::Finished)
		{
			return false;
		}
		if (Data.Description.ToString() != "Struct text value")
		{
			return false;
		}
		if (Data.SavedScore != 42)
		{
			return false;
		}
		return Data.RuntimeScratch == 88;
	}

	// Observe that a second actor is independent of this actor's BeginPlay fill.
	UFUNCTION()
	bool EnumTextFlagsCopyIndependence(ACoverageStructMemberReflectionActor Second)
	{
		if (Second == nullptr)
		{
			throw("UStructEnumTextAndPropertyFlags setup: required Second is null");
		}
		BeginPlay();
		if (Data.SavedScore != 42)
		{
			return false;
		}
		if (Second.Data.SavedScore != 7)
		{
			return false;
		}
		return Second.Data.State == EStructMemberState::Idle;
	}
}
/** @end */

/**
 * @begin u-struct-extended-map-member-permutation-matrix
 * @summary USTRUCT TMap permutations of name/string/bool/float/object keys. NameToValueFoundScore 102, String 202, Bool 302, Float 402, Object 422, KeyToString StringValue, KeyToBool true, KeyToFloat 72.5, KeyToObject 802. Empty.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageStructExtendedMemberMapObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FStructMemberExtendedKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FStructMemberExtendedKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 811 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 811) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FStructMemberExtendedValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

USTRUCT(BlueprintType)
struct FStructExtendedMapOwner
{
	UPROPERTY()
	TMap<FName, FStructMemberExtendedValue> NameToValue;

	UPROPERTY()
	TMap<FString, FStructMemberExtendedValue> StringToValue;

	UPROPERTY()
	TMap<bool, FStructMemberExtendedValue> BoolToValue;

	UPROPERTY()
	TMap<float, FStructMemberExtendedValue> FloatToValue;

	UPROPERTY()
	TMap<UCoverageStructExtendedMemberMapObject, FStructMemberExtendedValue> ObjectToValue;

	UPROPERTY()
	TMap<FStructMemberExtendedKey, FString> KeyToString;

	UPROPERTY()
	TMap<FStructMemberExtendedKey, FName> KeyToName;

	UPROPERTY()
	TMap<FStructMemberExtendedKey, bool> KeyToBool;

	UPROPERTY()
	TMap<FStructMemberExtendedKey, float> KeyToFloat;

	UPROPERTY()
	TMap<FStructMemberExtendedKey, UCoverageStructExtendedMemberMapObject> KeyToObject;
}

UCLASS()
class ACoverageStructExtendedMapMemberActor : AActor
{
	UPROPERTY()
	FStructExtendedMapOwner Data;

	UPROPERTY()
	bool NameToValueFindWorked = false;

	UPROPERTY()
	int NameToValueFoundScore = 0;

	UPROPERTY()
	bool StringToValueFindWorked = false;

	UPROPERTY()
	int StringToValueFoundScore = 0;

	UPROPERTY()
	bool BoolToValueFindWorked = false;

	UPROPERTY()
	int BoolToValueFoundScore = 0;

	UPROPERTY()
	bool FloatToValueFindWorked = false;

	UPROPERTY()
	int FloatToValueFoundScore = 0;

	UPROPERTY()
	bool ObjectToValueFindWorked = false;

	UPROPERTY()
	int ObjectToValueFoundScore = 0;

	UPROPERTY()
	bool KeyToStringFindWorked = false;

	UPROPERTY()
	FString KeyToStringFound;

	UPROPERTY()
	bool KeyToNameFindWorked = false;

	UPROPERTY()
	FName KeyToNameFound;

	UPROPERTY()
	bool KeyToBoolFindWorked = false;

	UPROPERTY()
	bool KeyToBoolFound = false;

	UPROPERTY()
	bool KeyToFloatFindWorked = false;

	UPROPERTY()
	float KeyToFloatFound = 0.0f;

	UPROPERTY()
	bool KeyToObjectFindWorked = false;

	UPROPERTY()
	int KeyToObjectFoundValue = 0;

	// Build an extended key from an id and tag.
	FStructMemberExtendedKey MakeKey(int ID, FName Tag)
	{
		FStructMemberExtendedKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build an extended value from a score and label.
	FStructMemberExtendedValue MakeValue(int Score, FString Label)
	{
		FStructMemberExtendedValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Build a UObject map key with Value.
	UCoverageStructExtendedMemberMapObject MakeObject(int Value)
	{
		UCoverageStructExtendedMemberMapObject Object = Cast<UCoverageStructExtendedMemberMapObject>(NewObject(this, UCoverageStructExtendedMemberMapObject::StaticClass()));
		Object.Value = Value;
		return Object;
	}

	// WorldStory: BeginPlay fills name/string/bool/float/object and struct-key maps.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data.NameToValue.Add(n"NameA", MakeValue(101, "NameA"));
		Data.NameToValue.Add(n"NameB", MakeValue(102, "NameB"));
		FStructMemberExtendedValue FoundValue;
		NameToValueFindWorked = Data.NameToValue.Find(n"NameB", FoundValue);
		NameToValueFoundScore = FoundValue.Score;

		Data.StringToValue.Add("StringA", MakeValue(201, "StringA"));
		Data.StringToValue.Add("StringB", MakeValue(202, "StringB"));
		StringToValueFindWorked = Data.StringToValue.Find("StringB", FoundValue);
		StringToValueFoundScore = FoundValue.Score;

		Data.BoolToValue.Add(true, MakeValue(301, "BoolTrue"));
		Data.BoolToValue.Add(false, MakeValue(302, "BoolFalse"));
		BoolToValueFindWorked = Data.BoolToValue.Find(false, FoundValue);
		BoolToValueFoundScore = FoundValue.Score;

		Data.FloatToValue.Add(401.5f, MakeValue(401, "FloatA"));
		Data.FloatToValue.Add(402.5f, MakeValue(402, "FloatB"));
		FloatToValueFindWorked = Data.FloatToValue.Find(402.5f, FoundValue);
		FloatToValueFoundScore = FoundValue.Score;

		UCoverageStructExtendedMemberMapObject ObjectA = MakeObject(410);
		UCoverageStructExtendedMemberMapObject ObjectB = MakeObject(420);
		Data.ObjectToValue.Add(ObjectA, MakeValue(411, "ObjectA"));
		Data.ObjectToValue.Add(ObjectB, MakeValue(422, "ObjectB"));
		ObjectToValueFindWorked = Data.ObjectToValue.Find(ObjectB, FoundValue);
		ObjectToValueFoundScore = FoundValue.Score;

		FStructMemberExtendedKey Alpha = MakeKey(401, n"Alpha");
		FStructMemberExtendedKey AlphaDuplicate = MakeKey(401, n"Alpha");
		FStructMemberExtendedKey Beta = MakeKey(402, n"Beta");

		Data.KeyToString.Add(Alpha, "StringValue");
		Data.KeyToString.Add(Beta, "StringOther");
		KeyToStringFindWorked = Data.KeyToString.Find(AlphaDuplicate, KeyToStringFound);

		Data.KeyToName.Add(Alpha, n"NameValue");
		Data.KeyToName.Add(Beta, n"NameOther");
		KeyToNameFindWorked = Data.KeyToName.Find(AlphaDuplicate, KeyToNameFound);

		Data.KeyToBool.Add(Alpha, true);
		Data.KeyToBool.Add(Beta, false);
		KeyToBoolFindWorked = Data.KeyToBool.Find(AlphaDuplicate, KeyToBoolFound);

		Data.KeyToFloat.Add(Alpha, 72.5f);
		Data.KeyToFloat.Add(Beta, 73.5f);
		KeyToFloatFindWorked = Data.KeyToFloat.Find(AlphaDuplicate, KeyToFloatFound);

		Data.KeyToObject.Add(Alpha, MakeObject(801));
		Data.KeyToObject.Add(Beta, MakeObject(802));
		UCoverageStructExtendedMemberMapObject FoundObject = nullptr;
		KeyToObjectFindWorked = Data.KeyToObject.Find(Beta, FoundObject);
		KeyToObjectFoundValue = FoundObject != nullptr ? FoundObject.Value : -1;
	}

	// Observe empty maps and default flags before BeginPlay.
	UFUNCTION()
	bool ExtendedMapDefaultEmpty()
	{
		if (Data.NameToValue.Num() != 0)
		{
			return false;
		}
		if (Data.BoolToValue.Num() != 0)
		{
			return false;
		}
		if (Data.KeyToObject.Num() != 0)
		{
			return false;
		}
		if (NameToValueFindWorked)
		{
			return false;
		}
		if (NameToValueFoundScore != 0)
		{
			return false;
		}
		return KeyToFloatFound == 0.0f;
	}

	// Observe BeginPlay find scores across the extended map permutations.
	UFUNCTION()
	bool ExtendedMapNominalBeginPlay()
	{
		BeginPlay();
		if (!NameToValueFindWorked)
		{
			return false;
		}
		if (NameToValueFoundScore != 102)
		{
			return false;
		}
		if (!StringToValueFindWorked)
		{
			return false;
		}
		if (StringToValueFoundScore != 202)
		{
			return false;
		}
		if (!BoolToValueFindWorked)
		{
			return false;
		}
		if (BoolToValueFoundScore != 302)
		{
			return false;
		}
		if (!FloatToValueFindWorked)
		{
			return false;
		}
		if (FloatToValueFoundScore != 402)
		{
			return false;
		}
		if (!ObjectToValueFindWorked)
		{
			return false;
		}
		if (ObjectToValueFoundScore != 422)
		{
			return false;
		}
		if (!KeyToStringFindWorked)
		{
			return false;
		}
		if (KeyToStringFound != "StringValue")
		{
			return false;
		}
		if (!KeyToNameFindWorked)
		{
			return false;
		}
		if (KeyToNameFound != n"NameValue")
		{
			return false;
		}
		if (!KeyToBoolFindWorked)
		{
			return false;
		}
		if (!KeyToBoolFound)
		{
			return false;
		}
		if (!KeyToFloatFindWorked)
		{
			return false;
		}
		if (KeyToFloatFound != 72.5f)
		{
			return false;
		}
		if (!KeyToObjectFindWorked)
		{
			return false;
		}
		return KeyToObjectFoundValue == 802;
	}

	// Observe the false bool key after BeginPlay.
	UFUNCTION()
	bool ExtendedMapFalseKeyBoundary()
	{
		BeginPlay();
		FStructMemberExtendedValue Found;
		if (!Data.BoolToValue.Find(false, Found))
		{
			return false;
		}
		if (Found.Score != 302)
		{
			return false;
		}
		return Found.Label == "BoolFalse";
	}
}
/** @end */

/**
 * @begin u-struct-extended-member-type-matrix
 * @summary Extended USTRUCT member types: double, FText, math structs, object/soft/weak. C++ reads Data after BeginPlay. Keep the UPROPERTY names on FStructExtendedMemberData.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageStructMemberObject : UObject
{
	UPROPERTY()
	int Value = 17;
}

USTRUCT(BlueprintType)
struct FStructExtendedMemberData
{
	UPROPERTY()
	double DoubleValue = 0.0;

	UPROPERTY()
	FText TextValue;

	UPROPERTY()
	FRotator RotatorValue;

	UPROPERTY()
	FQuat QuatValue;

	UPROPERTY()
	FTransform TransformValue;

	UPROPERTY()
	UCoverageStructMemberObject ObjectRef;

	UPROPERTY()
	TSubclassOf<AActor> ActorClass;

	UPROPERTY()
	TWeakObjectPtr<AActor> WeakActor;

	UPROPERTY()
	TSoftObjectPtr<AActor> SoftActor;

	UPROPERTY()
	TSoftClassPtr<AActor> SoftActorClass;
}

UCLASS()
class ACoverageStructExtendedMemberActor : AActor
{
	UPROPERTY()
	FStructExtendedMemberData Data;

	// WorldStory: BeginPlay fills extended member types including object and soft/weak refs.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data.DoubleValue = 6.25;
		Data.TextValue = FText::FromString("Struct extended text");
		Data.RotatorValue = FRotator(10, 20, 30);
		Data.QuatValue = FQuat(FRotator(0, 90, 0));
		Data.TransformValue = FTransform(FRotator(0, 45, 0), FVector(3, 4, 5), FVector(2, 2, 2));
		Data.ObjectRef = Cast<UCoverageStructMemberObject>(NewObject(this, UCoverageStructMemberObject::StaticClass()));
		Data.ActorClass = ACoverageStructExtendedMemberActor::StaticClass();
		Data.WeakActor = this;
		Data.SoftActor = this;
		Data.SoftActorClass = ACoverageStructExtendedMemberActor::StaticClass();
	}

	// Observe empty extended members before BeginPlay.
	UFUNCTION()
	bool ExtendedMemberDefaultEmpty()
	{
		if (Data.DoubleValue != 0.0)
		{
			return false;
		}
		if (Data.ObjectRef != nullptr)
		{
			return false;
		}
		return Data.ActorClass.Get() == nullptr;
	}

	// Observe extended members after BeginPlay.
	UFUNCTION()
	bool ExtendedMemberNominalBeginPlay()
	{
		BeginPlay();
		if (Data.DoubleValue != 6.25)
		{
			return false;
		}
		if (Data.TextValue.ToString() != "Struct extended text")
		{
			return false;
		}
		if (!Data.RotatorValue.Equals(FRotator(10, 20, 30), 0.001))
		{
			return false;
		}
		if (Data.ObjectRef == nullptr)
		{
			return false;
		}
		if (Data.ObjectRef.Value != 17)
		{
			return false;
		}
		if (Data.ActorClass.Get() != ACoverageStructExtendedMemberActor::StaticClass())
		{
			return false;
		}
		return Data.WeakActor.Get() == this;
	}

	// Observe that BeginPlay on this actor does not fill a second actor.
	UFUNCTION()
	bool ExtendedMemberCopyIndependence(ACoverageStructExtendedMemberActor Second)
	{
		BeginPlay();
		if (Data.DoubleValue != 6.25)
		{
			return false;
		}
		if (Second.Data.DoubleValue != 0.0)
		{
			return false;
		}
		return Second.Data.ObjectRef == nullptr;
	}
}
/** @end */

/**
 * @begin u-struct-function-shape-matrix
 * @summary Function-shape matrix for local/value/in/out/inout/return/array/map USTRUCT usage. C++ reads LocalResult through MapResult after BeginPlay. Keep those UPROPERTY names.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FShapeStruct
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructFunctionShapeActor : AActor
{
	UPROPERTY()
	FShapeStruct LocalResult;

	UPROPERTY()
	FShapeStruct ValueResult;

	UPROPERTY()
	FShapeStruct InResult;

	UPROPERTY()
	FShapeStruct OutResult;

	UPROPERTY()
	FShapeStruct InoutResult;

	UPROPERTY()
	FShapeStruct ReturnResult;

	UPROPERTY()
	TArray<FShapeStruct> ArrayResult;

	UPROPERTY()
	TMap<int, FShapeStruct> MapResult;

	// Build a shape struct from a value and label.
	FShapeStruct MakeStruct(int Value, FString Label)
	{
		FShapeStruct Result;
		Result.Value = Value;
		Result.Label = Label;
		return Result;
	}

	// By-value UStruct params are immutable in this fork; mutate a local copy.
	FShapeStruct AcceptValue(FShapeStruct Param)
	{
		FShapeStruct Result = Param;
		Result.Value += 10;
		Result.Label += "_Value";
		return Result;
	}

	// Build a result from a const-in struct.
	FShapeStruct AcceptConstRef(const FShapeStruct&in Param)
	{
		FShapeStruct Result;
		Result.Value = Param.Value + 20;
		Result.Label = Param.Label + "_In";
		return Result;
	}

	// Fill an out struct with Value 30 and Label Out.
	void FillOut(FShapeStruct&out Param)
	{
		Param.Value = 30;
		Param.Label = "Out";
	}

	// Mutate an inout struct by adding 40 and suffixing _Inout.
	int MutateInout(FShapeStruct&inout Param)
	{
		Param.Value += 40;
		Param.Label += "_Inout";
		return Param.Value;
	}

	// Return an array of two shape structs.
	TArray<FShapeStruct> MakeArray(FShapeStruct First, const FShapeStruct&in Second)
	{
		TArray<FShapeStruct> Result;
		Result.Add(First);
		Result.Add(Second);
		return Result;
	}

	// Return a map of two shape structs at keys 1 and 2.
	TMap<int, FShapeStruct> MakeMap(const FShapeStruct&in First, const FShapeStruct&in Second)
	{
		TMap<int, FShapeStruct> Result;
		Result.Add(1, First);
		Result.Add(2, Second);
		return Result;
	}

	// WorldStory: BeginPlay exercises local/value/in/out/inout/return/array/map shapes.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FShapeStruct Local;
		Local.Value = 1;
		Local.Label = "Local";
		LocalResult = Local;

		ValueResult = AcceptValue(Local);
		InResult = AcceptConstRef(Local);
		FillOut(OutResult);

		InoutResult = Local;
		MutateInout(InoutResult);

		ReturnResult = MakeStruct(50, "Return");
		ArrayResult = MakeArray(ValueResult, InResult);
		MapResult = MakeMap(OutResult, InoutResult);
	}

	// Observe empty function-shape results before BeginPlay.
	UFUNCTION()
	bool FunctionShapeDefaultEmpty()
	{
		if (LocalResult.Value != 0)
		{
			return false;
		}
		if (ArrayResult.Num() != 0)
		{
			return false;
		}
		return MapResult.Num() == 0;
	}

	// Observe function-shape results after BeginPlay.
	UFUNCTION()
	bool FunctionShapeNominalBeginPlay()
	{
		BeginPlay();
		FShapeStruct MapOut;
		FShapeStruct MapInout;
		if (LocalResult.Value != 1)
		{
			return false;
		}
		if (LocalResult.Label != "Local")
		{
			return false;
		}
		if (ValueResult.Value != 11)
		{
			return false;
		}
		if (ValueResult.Label != "Local_Value")
		{
			return false;
		}
		if (InResult.Value != 21)
		{
			return false;
		}
		if (InResult.Label != "Local_In")
		{
			return false;
		}
		if (OutResult.Value != 30)
		{
			return false;
		}
		if (OutResult.Label != "Out")
		{
			return false;
		}
		if (InoutResult.Value != 41)
		{
			return false;
		}
		if (InoutResult.Label != "Local_Inout")
		{
			return false;
		}
		if (ReturnResult.Value != 50)
		{
			return false;
		}
		if (ReturnResult.Label != "Return")
		{
			return false;
		}
		if (ArrayResult.Num() != 2)
		{
			return false;
		}
		if (ArrayResult[0].Value != 11)
		{
			return false;
		}
		if (ArrayResult[1].Value != 21)
		{
			return false;
		}
		if (MapResult.Num() != 2)
		{
			return false;
		}
		if (!MapResult.Find(1, MapOut))
		{
			return false;
		}
		if (MapOut.Value != 30)
		{
			return false;
		}
		if (!MapResult.Find(2, MapInout))
		{
			return false;
		}
		return MapInout.Value == 41;
	}

	// Observe MakeArray of two default structs.
	UFUNCTION()
	int FunctionShapeEmptyMakeArray()
	{
		FShapeStruct First;
		FShapeStruct Second;
		TArray<FShapeStruct> Items = MakeArray(First, Second);
		return Items.Num();
	}
}
/** @end */

/**
 * @begin u-struct-hashable-map-key-and-set-element
 * @summary A hashable USTRUCT used as a TMap key and TSet element. C++ reads the contains/find/overwrite/dedup/remove flags after BeginPlay.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FHashableStructKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FHashableStructKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 31 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 31) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructHashableContainerActor : AActor
{
	UPROPERTY()
	TMap<FHashableStructKey, int> StructToIntMap;

	UPROPERTY()
	TSet<FHashableStructKey> StructSet;

	UPROPERTY()
	bool MapContainsOriginal = false;

	UPROPERTY()
	bool MapFindOriginal = false;

	UPROPERTY()
	int MapFoundValue = 0;

	UPROPERTY()
	bool MapOverwriteWorked = false;

	UPROPERTY()
	bool SetContainsOriginal = false;

	UPROPERTY()
	bool SetDedupWorked = false;

	UPROPERTY()
	bool SetRemoveWorked = false;

	// Build a hashable key from an id and tag.
	FHashableStructKey MakeKey(int ID, FName Tag)
	{
		FHashableStructKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// WorldStory: BeginPlay fills the map and set, overwrites, dedups, and removes.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FHashableStructKey Alpha = MakeKey(1, n"Alpha");
		FHashableStructKey AlphaDuplicate = MakeKey(1, n"Alpha");
		FHashableStructKey Beta = MakeKey(2, n"Beta");

		StructToIntMap.Add(Alpha, 10);
		StructToIntMap.Add(Beta, 20);
		MapContainsOriginal = StructToIntMap.Contains(AlphaDuplicate);
		MapFindOriginal = StructToIntMap.Find(AlphaDuplicate, MapFoundValue);
		StructToIntMap.Add(AlphaDuplicate, 15);
		MapOverwriteWorked = StructToIntMap[Alpha] == 15;

		StructSet.Add(Alpha);
		StructSet.Add(AlphaDuplicate);
		StructSet.Add(Beta);
		SetContainsOriginal = StructSet.Contains(AlphaDuplicate);
		SetDedupWorked = StructSet.Num() == 2;
		SetRemoveWorked = StructSet.Remove(AlphaDuplicate) && !StructSet.Contains(Alpha);
	}

	// Observe empty hashable containers before BeginPlay.
	UFUNCTION()
	bool HashableDefaultEmpty()
	{
		if (StructToIntMap.Num() != 0)
		{
			return false;
		}
		if (StructSet.Num() != 0)
		{
			return false;
		}
		if (MapContainsOriginal)
		{
			return false;
		}
		return MapFoundValue == 0;
	}

	// Observe hashable map/set oracles after BeginPlay.
	UFUNCTION()
	bool HashableNominalBeginPlay()
	{
		BeginPlay();
		if (StructToIntMap.Num() != 2)
		{
			return false;
		}
		if (!MapContainsOriginal)
		{
			return false;
		}
		if (!MapFindOriginal)
		{
			return false;
		}
		if (MapFoundValue != 10)
		{
			return false;
		}
		if (!MapOverwriteWorked)
		{
			return false;
		}
		if (StructSet.Num() != 1)
		{
			return false;
		}
		if (!SetContainsOriginal)
		{
			return false;
		}
		if (!SetDedupWorked)
		{
			return false;
		}
		return SetRemoveWorked;
	}

	// Observe a zero-id empty-tag key and its hash.
	UFUNCTION()
	bool HashableZeroKeyBoundary()
	{
		FHashableStructKey Zero = MakeKey(0, n"");
		if (Zero.ID != 0)
		{
			return false;
		}
		if (Zero.Tag != n"")
		{
			return false;
		}
		return Zero.Hash() == uint32(0);
	}
}
/** @end */

/**
 * @begin u-struct-in-containers
 * @summary TArray and TMap of FItemStruct with opEquals and opCmp. C++ reads three items Sword/Shield/Potion after BeginPlay. Keep ItemArray, IDToItemMap, and NameToItemMap.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FItemStruct
{
	UPROPERTY()
	int ItemID = 0;

	UPROPERTY()
	FString ItemName;

	UPROPERTY()
	float Weight = 0.0f;

	// Compare two items by ItemID.
	bool opEquals(const FItemStruct&in Other) const
	{
		return ItemID == Other.ItemID;
	}

	// Compare two items by ItemID.
	int opCmp(const FItemStruct&in Other) const
	{
		if (ItemID < Other.ItemID)
		{
			return -1;
		}
		if (ItemID > Other.ItemID)
		{
			return 1;
		}
		return 0;
	}
}

UCLASS()
class ACoverageStructContainerActor : AActor
{
	UPROPERTY()
	TArray<FItemStruct> ItemArray;

	UPROPERTY()
	TMap<int, FItemStruct> IDToItemMap;

	UPROPERTY()
	TMap<FString, FItemStruct> NameToItemMap;

	// WorldStory: BeginPlay fills the array and both maps with three items.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FItemStruct Item1;
		Item1.ItemID = 1;
		Item1.ItemName = "Sword";
		Item1.Weight = 5.0f;
		ItemArray.Add(Item1);

		FItemStruct Item2;
		Item2.ItemID = 2;
		Item2.ItemName = "Shield";
		Item2.Weight = 10.0f;
		ItemArray.Add(Item2);

		FItemStruct Item3;
		Item3.ItemID = 3;
		Item3.ItemName = "Potion";
		Item3.Weight = 0.5f;
		ItemArray.Add(Item3);

		IDToItemMap.Add(1, Item1);
		IDToItemMap.Add(2, Item2);
		IDToItemMap.Add(3, Item3);

		NameToItemMap.Add("Sword", Item1);
		NameToItemMap.Add("Shield", Item2);
		NameToItemMap.Add("Potion", Item3);
	}

	// Observe empty containers before BeginPlay.
	UFUNCTION()
	bool InContainersDefaultEmpty()
	{
		if (ItemArray.Num() != 0)
		{
			return false;
		}
		if (IDToItemMap.Num() != 0)
		{
			return false;
		}
		return NameToItemMap.Num() == 0;
	}

	// Observe the three items after BeginPlay.
	UFUNCTION()
	bool InContainersNominalBeginPlay()
	{
		BeginPlay();
		FItemStruct Found;
		if (ItemArray.Num() != 3)
		{
			return false;
		}
		if (ItemArray[0].ItemName != "Sword")
		{
			return false;
		}
		if (ItemArray[1].ItemName != "Shield")
		{
			return false;
		}
		if (ItemArray[2].ItemName != "Potion")
		{
			return false;
		}
		if (IDToItemMap.Num() != 3)
		{
			return false;
		}
		if (!IDToItemMap.Find(2, Found))
		{
			return false;
		}
		if (Found.ItemName != "Shield")
		{
			return false;
		}
		if (!NameToItemMap.Find("Potion", Found))
		{
			return false;
		}
		return Found.ItemID == 3;
	}

	// Observe opCmp and inequality on ItemID 0 versus 1.
	UFUNCTION()
	bool InContainersOpCmpBoundary()
	{
		FItemStruct Low;
		Low.ItemID = 0;
		FItemStruct High;
		High.ItemID = 1;
		if (!(Low < High))
		{
			return false;
		}
		if (High < Low)
		{
			return false;
		}
		return Low != High;
	}
}
/** @end */

/**
 * @begin u-struct-key-container-parameter-and-return-matrix
 * @summary TMap/TSet of hashable struct keys as parameters and returns. CountStructKeyMapValue Contains key 11. ReturnStructValueMap score 441. Set out two keys. Empty map/set counts 0.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FStructContainerKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FStructContainerKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 313 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 313) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FStructContainerValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructKeyContainerMatrixActor : AActor
{
	UPROPERTY()
	int StructKeyMapValueCount = 0;

	UPROPERTY()
	int StructKeyMapInCount = 0;

	UPROPERTY()
	TMap<FStructContainerKey, int> StructKeyMapInout;

	UPROPERTY()
	TMap<FStructContainerKey, int> StructKeyMapOut;

	UPROPERTY()
	TMap<FStructContainerKey, int> StructKeyMapReturn;

	UPROPERTY()
	bool StructKeyMapValueContains = false;

	UPROPERTY()
	bool StructKeyMapInContains = false;

	UPROPERTY()
	bool StructKeyMapInoutMutated = false;

	UPROPERTY()
	bool StructValueMapReturnContains = false;

	UPROPERTY()
	int StructValueMapReturnScore = 0;

	UPROPERTY()
	int StructSetValueCount = 0;

	UPROPERTY()
	int StructSetInCount = 0;

	UPROPERTY()
	TSet<FStructContainerKey> StructSetInout;

	UPROPERTY()
	TSet<FStructContainerKey> StructSetOut;

	UPROPERTY()
	TSet<FStructContainerKey> StructSetReturn;

	UPROPERTY()
	bool StructSetValueContains = false;

	UPROPERTY()
	bool StructSetInContains = false;

	UPROPERTY()
	bool StructSetInoutMutated = false;

	// Build a container key from an id and tag.
	FStructContainerKey MakeKey(int ID, FName Tag)
	{
		FStructContainerKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a container value from a score and label.
	FStructContainerValue MakeValue(int Score, FString Label)
	{
		FStructContainerValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Count a struct-key map by value and record Contains key 11.
	UFUNCTION(BlueprintCallable)
	int CountStructKeyMapValue(TMap<FStructContainerKey, int> Items)
	{
		StructKeyMapValueCount = Items.Num();
		StructKeyMapValueContains = Items.Contains(MakeKey(11, n"MapValueB"));
		return StructKeyMapValueCount;
	}

	// Count a const struct-key map as &in and record Contains key 13.
	UFUNCTION(BlueprintCallable)
	int CountStructKeyMapIn(const TMap<FStructContainerKey, int>&in Items)
	{
		StructKeyMapInCount = Items.Num();
		StructKeyMapInContains = Items.Contains(MakeKey(13, n"MapInB"));
		return StructKeyMapInCount;
	}

	// Fill an &out struct-key map with two keys.
	UFUNCTION(BlueprintCallable)
	void FillStructKeyMapOut(TMap<FStructContainerKey, int>&out Items)
	{
		Items.Add(MakeKey(14, n"MapOutA"), 114);
		Items.Add(MakeKey(15, n"MapOutB"), 115);
		StructKeyMapOut = Items;
	}

	// Mutate an &inout struct-key map, rewriting key 20 to 220.
	UFUNCTION(BlueprintCallable)
	void MutateStructKeyMapInout(TMap<FStructContainerKey, int>&inout Items)
	{
		FStructContainerKey Existing = MakeKey(20, n"MapInoutA");
		Items.Remove(Existing);
		Items.Add(Existing, 220);
		Items.Add(MakeKey(21, n"MapInoutB"), 221);
		StructKeyMapInout = Items;
		int MutatedValue = 0;
		StructKeyMapInoutMutated = Items.Find(Existing, MutatedValue) && MutatedValue == 220;
	}

	// Return a struct-key map of two keys.
	UFUNCTION(BlueprintCallable)
	TMap<FStructContainerKey, int> ReturnStructKeyMap()
	{
		TMap<FStructContainerKey, int> Items;
		Items.Add(MakeKey(30, n"MapReturnA"), 330);
		Items.Add(MakeKey(31, n"MapReturnB"), 331);
		return Items;
	}

	// Return a map of int to struct value and record score 441.
	UFUNCTION(BlueprintCallable)
	TMap<int, FStructContainerValue> ReturnStructValueMap()
	{
		TMap<int, FStructContainerValue> Items;
		Items.Add(40, MakeValue(440, "MapValueReturnA"));
		Items.Add(41, MakeValue(441, "MapValueReturnB"));

		FStructContainerValue Found;
		StructValueMapReturnContains = Items.Find(41, Found);
		StructValueMapReturnScore = Found.Score;
		return Items;
	}

	// Count a struct-key set by value and record Contains key 51.
	UFUNCTION(BlueprintCallable)
	int CountStructSetValue(TSet<FStructContainerKey> Items)
	{
		StructSetValueCount = Items.Num();
		StructSetValueContains = Items.Contains(MakeKey(51, n"SetValueB"));
		return StructSetValueCount;
	}

	// Count a const struct-key set as &in and record Contains key 53.
	UFUNCTION(BlueprintCallable)
	int CountStructSetIn(const TSet<FStructContainerKey>&in Items)
	{
		StructSetInCount = Items.Num();
		StructSetInContains = Items.Contains(MakeKey(53, n"SetInB"));
		return StructSetInCount;
	}

	// Fill an &out struct-key set with two keys.
	UFUNCTION(BlueprintCallable)
	void FillStructSetOut(TSet<FStructContainerKey>&out Items)
	{
		Items.Add(MakeKey(54, n"SetOutA"));
		Items.Add(MakeKey(55, n"SetOutB"));
		StructSetOut = Items;
	}

	// Mutate an &inout struct-key set, removing 60 and adding 61.
	UFUNCTION(BlueprintCallable)
	void MutateStructSetInout(TSet<FStructContainerKey>&inout Items)
	{
		Items.Remove(MakeKey(60, n"SetInoutA"));
		Items.Add(MakeKey(61, n"SetInoutB"));
		StructSetInout = Items;
		StructSetInoutMutated = !Items.Contains(MakeKey(60, n"SetInoutA")) && Items.Contains(MakeKey(61, n"SetInoutB"));
	}

	// Return a struct-key set of two keys.
	UFUNCTION(BlueprintCallable)
	TSet<FStructContainerKey> ReturnStructSet()
	{
		TSet<FStructContainerKey> Items;
		Items.Add(MakeKey(70, n"SetReturnA"));
		Items.Add(MakeKey(71, n"SetReturnB"));
		return Items;
	}

	// Observe empty map/set counts and empty out containers.
	UFUNCTION()
	bool KeyContainerDefaultEmpty()
	{
		TMap<FStructContainerKey, int> EmptyMap;
		TSet<FStructContainerKey> EmptySet;
		if (CountStructKeyMapValue(EmptyMap) != 0)
		{
			return false;
		}
		if (StructKeyMapValueContains)
		{
			return false;
		}
		if (CountStructSetValue(EmptySet) != 0)
		{
			return false;
		}
		if (StructKeyMapOut.Num() != 0)
		{
			return false;
		}
		return StructSetOut.Num() == 0;
	}

	// Observe nominal struct-key map and set value/in/out/inout/return.
	UFUNCTION()
	bool KeyContainerNominalMapAndSet()
	{
		TMap<FStructContainerKey, int> MapValue;
		MapValue.Add(MakeKey(10, n"MapValueA"), 110);
		MapValue.Add(MakeKey(11, n"MapValueB"), 111);
		TMap<FStructContainerKey, int> MapIn;
		MapIn.Add(MakeKey(12, n"MapInA"), 112);
		MapIn.Add(MakeKey(13, n"MapInB"), 113);
		TMap<FStructContainerKey, int> MapOut;
		FillStructKeyMapOut(MapOut);
		TMap<FStructContainerKey, int> MapInout;
		MapInout.Add(MakeKey(20, n"MapInoutA"), 120);
		MutateStructKeyMapInout(MapInout);
		TMap<int, FStructContainerValue> ValueReturn = ReturnStructValueMap();
		TSet<FStructContainerKey> SetValue;
		SetValue.Add(MakeKey(50, n"SetValueA"));
		SetValue.Add(MakeKey(51, n"SetValueB"));
		TSet<FStructContainerKey> SetInout;
		SetInout.Add(MakeKey(60, n"SetInoutA"));
		MutateStructSetInout(SetInout);
		if (CountStructKeyMapValue(MapValue) != 2)
		{
			return false;
		}
		if (!StructKeyMapValueContains)
		{
			return false;
		}
		if (CountStructKeyMapIn(MapIn) != 2)
		{
			return false;
		}
		if (!StructKeyMapInContains)
		{
			return false;
		}
		if (MapOut.Num() != 2)
		{
			return false;
		}
		if (!StructKeyMapInoutMutated)
		{
			return false;
		}
		if (!StructValueMapReturnContains)
		{
			return false;
		}
		if (StructValueMapReturnScore != 441)
		{
			return false;
		}
		if (CountStructSetValue(SetValue) != 2)
		{
			return false;
		}
		if (!StructSetValueContains)
		{
			return false;
		}
		if (!StructSetInoutMutated)
		{
			return false;
		}
		return ValueReturn.Num() == 2;
	}

	// Observe Find of a zero-id empty-tag key.
	UFUNCTION()
	bool KeyContainerZeroKeyBoundary()
	{
		FStructContainerKey Zero = MakeKey(0, n"");
		TMap<FStructContainerKey, int> Items;
		Items.Add(Zero, 0);
		int Found = -1;
		if (!Items.Find(MakeKey(0, n""), Found))
		{
			return false;
		}
		return Found == 0;
	}
}
/** @end */

/**
 * @begin u-struct-map-key-value-shape-matrix
 * @summary TMap shapes from Name/Struct keys to struct/string/name/object values. C++ reads NameFoundScore 11, overwrite 31, StructString StringValue, StructObject 77, and StructRemoveWorked after BeginPlay.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageStructMapValueObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FStructMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FStructMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 101 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 101) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FStructMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructMapShapeActor : AActor
{
	UPROPERTY()
	TMap<FName, FStructMapValue> NameToStruct;

	UPROPERTY()
	TMap<FStructMapKey, FStructMapValue> StructToStruct;

	UPROPERTY()
	TMap<FStructMapKey, FString> StructToString;

	UPROPERTY()
	TMap<FStructMapKey, FName> StructToName;

	UPROPERTY()
	TMap<FStructMapKey, UCoverageStructMapValueObject> StructToObject;

	UPROPERTY()
	bool NameFindWorked = false;

	UPROPERTY()
	int NameFoundScore = 0;

	UPROPERTY()
	bool StructStructContains = false;

	UPROPERTY()
	bool StructStructFindWorked = false;

	UPROPERTY()
	int StructStructFoundScore = 0;

	UPROPERTY()
	bool StructStructOverwriteWorked = false;

	UPROPERTY()
	bool StructStringFindWorked = false;

	UPROPERTY()
	FString StructStringFound;

	UPROPERTY()
	bool StructNameFindWorked = false;

	UPROPERTY()
	FName StructNameFound;

	UPROPERTY()
	bool StructObjectFindWorked = false;

	UPROPERTY()
	int StructObjectFoundValue = 0;

	UPROPERTY()
	bool StructRemoveWorked = false;

	// Build a map key from an id and tag.
	FStructMapKey MakeKey(int ID, FName Tag)
	{
		FStructMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a map value from a score and label.
	FStructMapValue MakeValue(int Score, FString Label)
	{
		FStructMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// WorldStory: BeginPlay fills every map shape and records find/overwrite/remove.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FStructMapKey Alpha = MakeKey(1, n"Alpha");
		FStructMapKey AlphaDuplicate = MakeKey(1, n"Alpha");
		FStructMapKey Beta = MakeKey(2, n"Beta");

		NameToStruct.Add(n"Primary", MakeValue(11, "NamePrimary"));
		FStructMapValue NameValue;
		NameFindWorked = NameToStruct.Find(n"Primary", NameValue);
		NameFoundScore = NameValue.Score;

		StructToStruct.Add(Alpha, MakeValue(21, "AlphaValue"));
		StructToStruct.Add(Beta, MakeValue(22, "BetaValue"));
		StructStructContains = StructToStruct.Contains(AlphaDuplicate);

		FStructMapValue StructValue;
		StructStructFindWorked = StructToStruct.Find(AlphaDuplicate, StructValue);
		StructStructFoundScore = StructValue.Score;
		StructToStruct.Add(AlphaDuplicate, MakeValue(31, "AlphaOverwrite"));
		StructStructOverwriteWorked = StructToStruct[Alpha].Score == 31;

		StructToString.Add(Alpha, "StringValue");
		StructStringFindWorked = StructToString.Find(AlphaDuplicate, StructStringFound);

		StructToName.Add(Alpha, n"NameValue");
		StructNameFindWorked = StructToName.Find(AlphaDuplicate, StructNameFound);

		UCoverageStructMapValueObject Obj = Cast<UCoverageStructMapValueObject>(NewObject(this, UCoverageStructMapValueObject::StaticClass()));
		Obj.Value = 77;
		StructToObject.Add(Alpha, Obj);
		UCoverageStructMapValueObject FoundObj = nullptr;
		StructObjectFindWorked = StructToObject.Find(AlphaDuplicate, FoundObj);
		StructObjectFoundValue = FoundObj != nullptr ? FoundObj.Value : -1;

		StructRemoveWorked = StructToStruct.Remove(Beta) && !StructToStruct.Contains(Beta);
	}

	// Observe empty map shapes before BeginPlay.
	UFUNCTION()
	bool MapShapeDefaultEmpty()
	{
		if (NameToStruct.Num() != 0)
		{
			return false;
		}
		if (StructToStruct.Num() != 0)
		{
			return false;
		}
		if (StructToObject.Num() != 0)
		{
			return false;
		}
		if (NameFindWorked)
		{
			return false;
		}
		if (NameFoundScore != 0)
		{
			return false;
		}
		return StructObjectFoundValue == 0;
	}

	// Observe map-shape oracles after BeginPlay.
	UFUNCTION()
	bool MapShapeNominalBeginPlay()
	{
		BeginPlay();
		if (!NameFindWorked)
		{
			return false;
		}
		if (NameFoundScore != 11)
		{
			return false;
		}
		if (!StructStructContains)
		{
			return false;
		}
		if (!StructStructFindWorked)
		{
			return false;
		}
		if (StructStructFoundScore != 21)
		{
			return false;
		}
		if (!StructStructOverwriteWorked)
		{
			return false;
		}
		if (!StructStringFindWorked)
		{
			return false;
		}
		if (StructStringFound != "StringValue")
		{
			return false;
		}
		if (!StructNameFindWorked)
		{
			return false;
		}
		if (StructNameFound != n"NameValue")
		{
			return false;
		}
		if (!StructObjectFindWorked)
		{
			return false;
		}
		if (StructObjectFoundValue != 77)
		{
			return false;
		}
		if (!StructRemoveWorked)
		{
			return false;
		}
		return StructToStruct.Num() == 1;
	}

	// Observe Find of a missing name key.
	UFUNCTION()
	bool MapShapeMissingKeyBoundary()
	{
		FStructMapValue Found;
		if (NameToStruct.Find(n"Missing", Found))
		{
			return false;
		}
		return Found.Score == 0;
	}
}
/** @end */

/**
 * @begin u-struct-member-method-invocation-matrix
 * @summary Member methods Score, Describe, Add, Rename, WithBonus, and CopyFrom on a USTRUCT. C++ reads InitialScore, InitialDescription, Data, MutatedScore, and BonusData after BeginPlay.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FStructMethodPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;

	// Score as Count * 10 plus Label length.
	int Score() const
	{
		return Count * 10 + Label.Len();
	}

	// Describe as Label:Count.
	FString Describe() const
	{
		return Label + ":" + Count;
	}

	// Add a delta to Count.
	void Add(int Delta)
	{
		Count += Delta;
	}

	// Replace Label.
	void Rename(const FString&in NewLabel)
	{
		Label = NewLabel;
	}

	// Return a copy with Count increased and Label suffixed with _Bonus.
	FStructMethodPayload WithBonus(int Bonus) const
	{
		FStructMethodPayload Result;
		Result.Count = Count + Bonus;
		Result.Label = Label + "_Bonus";
		return Result;
	}

	// Copy Count and Label from another payload.
	void CopyFrom(const FStructMethodPayload&in Other)
	{
		Count = Other.Count;
		Label = Other.Label;
	}
}

UCLASS()
class ACoverageStructMethodActor : AActor
{
	UPROPERTY()
	FStructMethodPayload Data;

	UPROPERTY()
	FStructMethodPayload BonusData;

	UPROPERTY()
	FStructMethodPayload CopiedData;

	UPROPERTY()
	int InitialScore = 0;

	UPROPERTY()
	int MutatedScore = 0;

	UPROPERTY()
	FString InitialDescription;

	UPROPERTY()
	FString MutatedDescription;

	// WorldStory: BeginPlay scores, mutates, bonuses, and copies the payload.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data.Count = 4;
		Data.Label = "Base";

		InitialScore = Data.Score();
		InitialDescription = Data.Describe();

		Data.Add(3);
		Data.Rename("Renamed");

		MutatedScore = Data.Score();
		MutatedDescription = Data.Describe();

		BonusData = Data.WithBonus(5);
		CopiedData.CopyFrom(BonusData);
	}

	// Observe empty method results before BeginPlay.
	UFUNCTION()
	bool MemberMethodDefaultEmpty()
	{
		FStructMethodPayload Empty;
		if (Empty.Score() != 0)
		{
			return false;
		}
		if (Empty.Describe() != ":0")
		{
			return false;
		}
		if (InitialScore != 0)
		{
			return false;
		}
		return Data.Count == 0;
	}

	// Observe method oracles after BeginPlay.
	UFUNCTION()
	bool MemberMethodNominalBeginPlay()
	{
		BeginPlay();
		if (InitialScore != 44)
		{
			return false;
		}
		if (InitialDescription != "Base:4")
		{
			return false;
		}
		if (Data.Count != 7)
		{
			return false;
		}
		if (Data.Label != "Renamed")
		{
			return false;
		}
		if (MutatedScore != 77)
		{
			return false;
		}
		if (MutatedDescription != "Renamed:7")
		{
			return false;
		}
		if (BonusData.Count != 12)
		{
			return false;
		}
		if (BonusData.Label != "Renamed_Bonus")
		{
			return false;
		}
		if (CopiedData.Count != 12)
		{
			return false;
		}
		return CopiedData.Label == "Renamed_Bonus";
	}

	// Observe that WithBonus copies independently of later Add.
	UFUNCTION()
	bool MemberMethodCopyIndependence()
	{
		FStructMethodPayload Source;
		Source.Count = 4;
		Source.Label = "Base";
		FStructMethodPayload Bonus = Source.WithBonus(5);
		Source.Add(1);
		if (Bonus.Count != 9)
		{
			return false;
		}
		if (Bonus.Label != "Base_Bonus")
		{
			return false;
		}
		return Source.Count == 5;
	}
}
/** @end */

/**
 * @begin u-struct-members
 * @summary Mixed USTRUCT member types filled in BeginPlay. C++ reads each field by path after the actor has begun play. Keep the UPROPERTY names on FComplexStruct.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FComplexStruct
{
	UPROPERTY(EditAnywhere)
	int IntValue = 0;

	UPROPERTY(EditAnywhere)
	float FloatValue = 0.0f;

	UPROPERTY(EditAnywhere)
	bool BoolValue = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString StringValue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName NameValue;

	UPROPERTY(EditAnywhere)
	FVector VectorValue;

	UPROPERTY()
	AActor ActorRef;

	UPROPERTY()
	TArray<int> IntArray;

	UPROPERTY()
	TArray<FString> StringArray;
}

UCLASS()
class ACoverageStructMemberActor : AActor
{
	UPROPERTY()
	FComplexStruct Data;

	// WorldStory: BeginPlay fills every mixed member C++ reads by path.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data.IntValue = 42;
		Data.FloatValue = 3.14f;
		Data.BoolValue = true;
		Data.StringValue = "Hello";
		Data.NameValue = n"TestName";
		Data.VectorValue = FVector(1.0f, 2.0f, 3.0f);
		Data.ActorRef = this;
		Data.IntArray.Add(10);
		Data.IntArray.Add(20);
		Data.StringArray.Add("First");
		Data.StringArray.Add("Second");
	}

	// Observe the mixed-member defaults.
	UFUNCTION()
	bool ComplexDefaultEmpty()
	{
		FComplexStruct LocalData;
		if (LocalData.IntValue != 0)
		{
			return false;
		}
		if (LocalData.FloatValue != 0.0f)
		{
			return false;
		}
		if (LocalData.BoolValue != false)
		{
			return false;
		}
		if (!LocalData.StringValue.IsEmpty())
		{
			return false;
		}
		if (LocalData.NameValue != NAME_None)
		{
			return false;
		}
		if (!LocalData.VectorValue.IsNearlyZero())
		{
			return false;
		}
		if (LocalData.ActorRef != nullptr)
		{
			return false;
		}
		if (LocalData.IntArray.Num() != 0)
		{
			return false;
		}
		return LocalData.StringArray.Num() == 0;
	}

	// Observe a local fill matching the BeginPlay oracle.
	UFUNCTION()
	bool ComplexNominalFill()
	{
		FComplexStruct LocalData;
		LocalData.IntValue = 42;
		LocalData.FloatValue = 3.14f;
		LocalData.BoolValue = true;
		LocalData.StringValue = "Hello";
		LocalData.NameValue = n"TestName";
		LocalData.VectorValue = FVector(1.0f, 2.0f, 3.0f);
		LocalData.IntArray.Add(10);
		LocalData.IntArray.Add(20);
		LocalData.StringArray.Add("First");
		LocalData.StringArray.Add("Second");
		if (LocalData.IntValue != 42)
		{
			return false;
		}
		if (LocalData.FloatValue != 3.14f)
		{
			return false;
		}
		if (LocalData.BoolValue != true)
		{
			return false;
		}
		if (LocalData.StringValue != "Hello")
		{
			return false;
		}
		if (LocalData.NameValue != n"TestName")
		{
			return false;
		}
		if (!LocalData.VectorValue.Equals(FVector(1.0f, 2.0f, 3.0f)))
		{
			return false;
		}
		if (LocalData.IntArray[0] != 10)
		{
			return false;
		}
		if (LocalData.IntArray[1] != 20)
		{
			return false;
		}
		if (LocalData.StringArray[0] != "First")
		{
			return false;
		}
		return LocalData.StringArray[1] == "Second";
	}

	// Observe that copying the mixed struct does not alias scalar or array members.
	UFUNCTION()
	bool ComplexCopyIndependence()
	{
		FComplexStruct Original;
		Original.IntValue = 42;
		Original.IntArray.Add(10);
		FComplexStruct Copy = Original;
		Copy.IntValue = 0;
		Copy.IntArray[0] = 99;
		if (Original.IntValue != 42)
		{
			return false;
		}
		if (Original.IntArray[0] != 10)
		{
			return false;
		}
		if (Copy.IntValue != 0)
		{
			return false;
		}
		return Copy.IntArray[0] == 99;
	}
}
/** @end */

/**
 * @begin u-struct-metadata-alias-and-deprecation-matrix
 * @summary ScriptName and DeprecatedProperty metadata on USTRUCT members. C++ reads native names NativeCount/DeprecatedCount/NativeLabel. Keep the UPROPERTY name Data.
 */
USTRUCT(BlueprintType)
struct FStructMetadataAliasCarrier
{
	UPROPERTY(EditAnywhere, meta=(ScriptName="AliasCount"))
	int NativeCount = 4;

	UPROPERTY(EditAnywhere, meta=(DeprecatedProperty, DeprecationMessage="Use NativeCount instead"))
	int DeprecatedCount = 9;

	UPROPERTY(EditAnywhere, meta=(ScriptName="AliasLabel", DeprecatedProperty, DeprecationMessage="Use AliasLabel instead"))
	FString NativeLabel = "AliasDefault";
}

UCLASS()
class ACoverageStructMetadataAliasActor : AActor
{
	UPROPERTY()
	FStructMetadataAliasCarrier Data;

	// Observe CDO alias and deprecation defaults.
	UFUNCTION()
	bool MetadataAliasCDODefaults()
	{
		if (Data.NativeCount != 4)
		{
			return false;
		}
		if (Data.DeprecatedCount != 9)
		{
			return false;
		}
		return Data.NativeLabel == "AliasDefault";
	}

	// Observe the zero/empty write boundary.
	UFUNCTION()
	bool MetadataAliasEmptyAndZeroBoundary()
	{
		FStructMetadataAliasCarrier Carrier;
		Carrier.NativeCount = 0;
		Carrier.DeprecatedCount = 0;
		Carrier.NativeLabel = "";
		if (Carrier.NativeCount != 0)
		{
			return false;
		}
		if (Carrier.DeprecatedCount != 0)
		{
			return false;
		}
		return Carrier.NativeLabel == "";
	}

	// Observe that copying the alias carrier does not alias it.
	UFUNCTION()
	bool MetadataAliasCopyIndependence()
	{
		FStructMetadataAliasCarrier Original;
		FStructMetadataAliasCarrier Copy = Original;
		Copy.NativeCount = 0;
		Copy.DeprecatedCount = 0;
		Copy.NativeLabel = "";
		if (Original.NativeCount != 4)
		{
			return false;
		}
		if (Original.DeprecatedCount != 9)
		{
			return false;
		}
		if (Original.NativeLabel != "AliasDefault")
		{
			return false;
		}
		if (Copy.NativeCount != 0)
		{
			return false;
		}
		return Copy.NativeLabel == "";
	}
}
/** @end */

/**
 * @begin u-struct-namespaced-declaration-and-reflection
 * @summary A namespaced USTRUCT used as a property, parameter, and return. C++ reads Data and LastAccepted after BeginPlay. Keep CoverageStructNS::FNamespacedStruct.
 * @topic BeginPlay, Deferred
 */
namespace CoverageStructNS
{
	USTRUCT(BlueprintType)
	struct FNamespacedStruct
	{
		UPROPERTY()
		int Count = 0;

		UPROPERTY()
		FString Label;
	}
}

UCLASS()
class ACoverageStructNamespacedActor : AActor
{
	UPROPERTY()
	CoverageStructNS::FNamespacedStruct Data;

	UPROPERTY()
	CoverageStructNS::FNamespacedStruct LastAccepted;

	// Accept a namespaced struct into LastAccepted.
	UFUNCTION(BlueprintCallable)
	void Accept(CoverageStructNS::FNamespacedStruct Payload)
	{
		LastAccepted = Payload;
	}

	// Build a namespaced payload from a count and label.
	UFUNCTION(BlueprintCallable)
	CoverageStructNS::FNamespacedStruct MakePayload(int InCount, const FString&in InLabel)
	{
		CoverageStructNS::FNamespacedStruct Result;
		Result.Count = InCount;
		Result.Label = InLabel;
		return Result;
	}

	// WorldStory: BeginPlay stores MakePayload(31, Namespaced) and Accepts it.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Data = MakePayload(31, "Namespaced");
		Accept(Data);
	}

	// Observe namespaced struct defaults.
	UFUNCTION()
	bool NamespacedDefaultEmpty()
	{
		CoverageStructNS::FNamespacedStruct LocalData;
		if (LocalData.Count != 0)
		{
			return false;
		}
		return LocalData.Label.IsEmpty();
	}

	// Observe a locally filled namespaced payload.
	UFUNCTION()
	bool NamespacedMakePayload()
	{
		CoverageStructNS::FNamespacedStruct LocalData;
		LocalData.Count = 31;
		LocalData.Label = "Namespaced";
		if (LocalData.Count != 31)
		{
			return false;
		}
		return LocalData.Label == "Namespaced";
	}

	// Observe that copying the namespaced struct does not alias it.
	UFUNCTION()
	bool NamespacedCopyIndependence()
	{
		CoverageStructNS::FNamespacedStruct Original;
		Original.Count = 31;
		Original.Label = "Namespaced";
		CoverageStructNS::FNamespacedStruct Copy = Original;
		Copy.Count = 0;
		Copy.Label = "";
		if (Original.Count != 31)
		{
			return false;
		}
		if (Original.Label != "Namespaced")
		{
			return false;
		}
		if (Copy.Count != 0)
		{
			return false;
		}
		return Copy.Label.IsEmpty();
	}
}
/** @end */

/**
 * @begin u-struct-nested
 * @summary Nested FInner/FMiddle/FOuter structs and arrays on an actor. C++ reads the nested paths after BeginPlay. Keep the UPROPERTY names on each layer.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FInnerStruct
{
	UPROPERTY()
	int InnerValue = 0;

	UPROPERTY()
	FString InnerName;
}

USTRUCT()
struct FMiddleStruct
{
	UPROPERTY()
	int MiddleValue = 0;

	UPROPERTY()
	FInnerStruct InnerData;

	UPROPERTY()
	TArray<FInnerStruct> InnerArray;
}

USTRUCT()
struct FOuterStruct
{
	UPROPERTY()
	int OuterValue = 0;

	UPROPERTY()
	FMiddleStruct MiddleData;

	UPROPERTY()
	FInnerStruct DirectInner;

	UPROPERTY()
	TArray<FMiddleStruct> MiddleArray;
}

UCLASS()
class ACoverageStructNestedActor : AActor
{
	UPROPERTY()
	FOuterStruct NestedData;

	// WorldStory: BeginPlay fills every nested path C++ reads by path.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		NestedData.OuterValue = 100;

		NestedData.MiddleData.MiddleValue = 200;

		NestedData.MiddleData.InnerData.InnerValue = 300;
		NestedData.MiddleData.InnerData.InnerName = "DeepInner";

		NestedData.DirectInner.InnerValue = 400;
		NestedData.DirectInner.InnerName = "DirectInner";

		FInnerStruct Inner1;
		Inner1.InnerValue = 301;
		Inner1.InnerName = "Inner1";
		NestedData.MiddleData.InnerArray.Add(Inner1);

		FInnerStruct Inner2;
		Inner2.InnerValue = 302;
		Inner2.InnerName = "Inner2";
		NestedData.MiddleData.InnerArray.Add(Inner2);

		FMiddleStruct Middle1;
		Middle1.MiddleValue = 201;
		Middle1.InnerData.InnerValue = 311;
		Middle1.InnerData.InnerName = "MiddleArray1Inner";
		NestedData.MiddleArray.Add(Middle1);

		FMiddleStruct Middle2;
		Middle2.MiddleValue = 202;
		Middle2.InnerData.InnerValue = 312;
		Middle2.InnerData.InnerName = "MiddleArray2Inner";
		NestedData.MiddleArray.Add(Middle2);
	}

	// Observe nested defaults before BeginPlay.
	UFUNCTION()
	bool NestedDefaultEmpty()
	{
		if (NestedData.OuterValue != 0)
		{
			return false;
		}
		if (NestedData.MiddleData.MiddleValue != 0)
		{
			return false;
		}
		if (NestedData.MiddleData.InnerData.InnerValue != 0)
		{
			return false;
		}
		if (NestedData.DirectInner.InnerName.Len() != 0)
		{
			return false;
		}
		if (NestedData.MiddleData.InnerArray.Num() != 0)
		{
			return false;
		}
		return NestedData.MiddleArray.Num() == 0;
	}

	// Observe nested values after BeginPlay.
	UFUNCTION()
	bool NestedNominalBeginPlay()
	{
		BeginPlay();
		if (NestedData.OuterValue != 100)
		{
			return false;
		}
		if (NestedData.MiddleData.MiddleValue != 200)
		{
			return false;
		}
		if (NestedData.MiddleData.InnerData.InnerValue != 300)
		{
			return false;
		}
		if (NestedData.MiddleData.InnerData.InnerName != "DeepInner")
		{
			return false;
		}
		if (NestedData.DirectInner.InnerValue != 400)
		{
			return false;
		}
		if (NestedData.DirectInner.InnerName != "DirectInner")
		{
			return false;
		}
		if (NestedData.MiddleData.InnerArray.Num() != 2)
		{
			return false;
		}
		if (NestedData.MiddleData.InnerArray[0].InnerValue != 301)
		{
			return false;
		}
		if (NestedData.MiddleData.InnerArray[1].InnerName != "Inner2")
		{
			return false;
		}
		if (NestedData.MiddleArray.Num() != 2)
		{
			return false;
		}
		if (NestedData.MiddleArray[0].MiddleValue != 201)
		{
			return false;
		}
		return NestedData.MiddleArray[1].InnerData.InnerValue == 312;
	}

	// Observe that a second actor is independent of this actor's BeginPlay fill.
	UFUNCTION()
	bool NestedCopyIndependence(ACoverageStructNestedActor Second)
	{
		if (Second == nullptr)
		{
			throw("UStructNested setup: required Second is null");
		}
		BeginPlay();
		if (NestedData.OuterValue != 100)
		{
			return false;
		}
		if (Second.NestedData.OuterValue != 0)
		{
			return false;
		}
		return Second.NestedData.MiddleArray.Num() == 0;
	}
}
/** @end */

/**
 * @begin u-struct-nested-container-copy-semantics
 * @summary Nested TArray/TMap/TSet copy independence on a USTRUCT. C++ VerifyByPath bArrayIndependent/bMapIndependent/bSetIndependent. Keep those UPROPERTY names.
 * @topic BeginPlay
 */
USTRUCT()
struct FNestedContainerCopyStruct
{
	UPROPERTY()
	TArray<int> Values;

	UPROPERTY()
	TMap<int, int> Scores;

	UPROPERTY()
	TSet<int> Tags;
}

UCLASS()
class ANestedContainerCopyActor : AActor
{
	UPROPERTY()
	bool bArrayIndependent = false;

	UPROPERTY()
	bool bMapIndependent = false;

	UPROPERTY()
	bool bSetIndependent = false;

	// WorldStory: BeginPlay copies nested containers and records independence flags.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FNestedContainerCopyStruct Original;
		Original.Values.Add(1);
		Original.Scores.Add(1, 10);
		Original.Tags.Add(1);

		FNestedContainerCopyStruct Copy = Original;
		Copy.Values.Add(2);
		Copy.Scores.Add(2, 20);
		Copy.Tags.Add(2);

		bArrayIndependent = Original.Values.Num() == 1 && Copy.Values.Num() == 2;
		bMapIndependent = Original.Scores.Num() == 1 && Copy.Scores.Num() == 2;
		bSetIndependent = Original.Tags.Num() == 1 && Copy.Tags.Num() == 2;
	}

	// Observe independence flags before BeginPlay.
	UFUNCTION()
	bool NestedContainerDefaultFlagsFalse()
	{
		if (bArrayIndependent != false)
		{
			return false;
		}
		if (bMapIndependent != false)
		{
			return false;
		}
		return bSetIndependent == false;
	}

	// Observe empty nested containers on a default struct.
	UFUNCTION()
	bool NestedContainerEmptyDefault()
	{
		FNestedContainerCopyStruct Empty;
		if (Empty.Values.Num() != 0)
		{
			return false;
		}
		if (Empty.Scores.Num() != 0)
		{
			return false;
		}
		return Empty.Tags.Num() == 0;
	}

	// Observe nested container copy independence without spawn.
	UFUNCTION()
	bool NestedContainerCopyIndependence()
	{
		FNestedContainerCopyStruct Original;
		Original.Values.Add(1);
		Original.Scores.Add(1, 10);
		Original.Tags.Add(1);

		FNestedContainerCopyStruct Copy = Original;
		Copy.Values.Add(2);
		Copy.Scores.Add(2, 20);
		Copy.Tags.Add(2);

		if (Original.Values.Num() != 1)
		{
			return false;
		}
		if (Copy.Values.Num() != 2)
		{
			return false;
		}
		if (Original.Scores.Num() != 1)
		{
			return false;
		}
		if (Copy.Scores.Num() != 2)
		{
			return false;
		}
		if (Original.Tags.Num() != 1)
		{
			return false;
		}
		return Copy.Tags.Num() == 2;
	}
}
/** @end */

/**
 * @begin u-struct-nested-defaults-reflection
 * @summary Nested USTRUCT defaults on an actor CDO. C++ reads Defaults.Weight and Leaf.Count/Label. Keep the UPROPERTY name Defaults.
 */
USTRUCT(BlueprintType)
struct FNestedDefaultLeaf
{
	UPROPERTY(EditAnywhere)
	int Count = 17;

	UPROPERTY(BlueprintReadOnly)
	FString Label = "LeafDefault";
}

USTRUCT(BlueprintType)
struct FNestedDefaultBranch
{
	UPROPERTY(EditAnywhere)
	int Weight = 29;

	UPROPERTY(EditAnywhere)
	FNestedDefaultLeaf Leaf;
}

UCLASS()
class ACoverageStructNestedDefaultsActor : AActor
{
	UPROPERTY(EditAnywhere)
	FNestedDefaultBranch Defaults;

	// Observe nested CDO defaults on this actor.
	UFUNCTION()
	bool NestedDefaultsCDOShape()
	{
		if (Defaults.Weight != 29)
		{
			return false;
		}
		if (Defaults.Leaf.Count != 17)
		{
			return false;
		}
		return Defaults.Leaf.Label == "LeafDefault";
	}

	// Observe that mutating a leaf copy leaves the original intact.
	UFUNCTION()
	bool NestedDefaultsEmptyIndependentLeaf()
	{
		FNestedDefaultLeaf Leaf;
		FNestedDefaultLeaf Mutated = Leaf;
		Mutated.Count = 0;
		Mutated.Label = "";
		if (Leaf.Count != 17)
		{
			return false;
		}
		if (Leaf.Label != "LeafDefault")
		{
			return false;
		}
		if (Mutated.Count != 0)
		{
			return false;
		}
		return Mutated.Label == "";
	}

	// Observe that copying the branch does not alias nested leaf members.
	UFUNCTION()
	bool NestedDefaultsCopyIndependence()
	{
		FNestedDefaultBranch Original;
		FNestedDefaultBranch Copy = Original;
		Copy.Weight = 0;
		Copy.Leaf.Count = 0;
		Copy.Leaf.Label = "";
		if (Original.Weight != 29)
		{
			return false;
		}
		if (Original.Leaf.Count != 17)
		{
			return false;
		}
		if (Original.Leaf.Label != "LeafDefault")
		{
			return false;
		}
		if (Copy.Weight != 0)
		{
			return false;
		}
		if (Copy.Leaf.Count != 0)
		{
			return false;
		}
		return Copy.Leaf.Label == "";
	}
}
/** @end */

/**
 * @begin u-struct-operator-expansion
 * @summary Expanded USTRUCT operators and compound assign. C++ VerifyByPath Results==25 (C=9, D=24, E=4, F=-12). Keep the UPROPERTY name Results.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FExpandedOperatorStruct
{
	UPROPERTY()
	int Value = 0;

	// Subtract another instance.
	FExpandedOperatorStruct opSub(const FExpandedOperatorStruct&in Other) const
	{
		FExpandedOperatorStruct Result;
		Result.Value = Value - Other.Value;
		return Result;
	}

	// Multiply by a scalar.
	FExpandedOperatorStruct opMul(int Scale) const
	{
		FExpandedOperatorStruct Result;
		Result.Value = Value * Scale;
		return Result;
	}

	// Divide by a scalar.
	FExpandedOperatorStruct opDiv(int Divisor) const
	{
		FExpandedOperatorStruct Result;
		Result.Value = Value / Divisor;
		return Result;
	}

	// Negate Value.
	FExpandedOperatorStruct opNeg() const
	{
		FExpandedOperatorStruct Result;
		Result.Value = -Value;
		return Result;
	}

	// Compound-add another instance into this.
	FExpandedOperatorStruct& opAddAssign(const FExpandedOperatorStruct&in Other)
	{
		Value += Other.Value;
		return this;
	}

	// Compound-subtract another instance from this.
	FExpandedOperatorStruct& opSubAssign(const FExpandedOperatorStruct&in Other)
	{
		Value -= Other.Value;
		return this;
	}

	// Compound-multiply this by another instance.
	FExpandedOperatorStruct& opMulAssign(const FExpandedOperatorStruct&in Other)
	{
		Value *= Other.Value;
		return this;
	}

	// Compound-divide this by another instance.
	FExpandedOperatorStruct& opDivAssign(const FExpandedOperatorStruct&in Other)
	{
		Value /= Other.Value;
		return this;
	}
}

UCLASS()
class AExpandedOperatorActor : AActor
{
	UPROPERTY()
	int Results = 0;

	// WorldStory: BeginPlay walks sub/mul/div/neg and compound assign into Results.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FExpandedOperatorStruct A;
		A.Value = 12;
		FExpandedOperatorStruct B;
		B.Value = 3;
		FExpandedOperatorStruct C = A - B;
		FExpandedOperatorStruct D = A * 2;
		FExpandedOperatorStruct E = A / 3;
		FExpandedOperatorStruct F = -A;
		C += B;
		C -= B;
		C *= B;
		C /= B;
		Results = C.Value + D.Value + E.Value + F.Value;
	}

	// Observe the expanded-operator oracle on locals.
	UFUNCTION()
	int ExpandedOperatorsNominalResults()
	{
		FExpandedOperatorStruct A;
		A.Value = 12;
		FExpandedOperatorStruct B;
		B.Value = 3;
		FExpandedOperatorStruct C = A - B;
		FExpandedOperatorStruct D = A * 2;
		FExpandedOperatorStruct E = A / 3;
		FExpandedOperatorStruct F = -A;
		C += B;
		C -= B;
		C *= B;
		C /= B;
		return C.Value + D.Value + E.Value + F.Value;
	}

	// Observe Results plus a default Value before BeginPlay.
	UFUNCTION()
	int ExpandedOperatorsDefaultZero()
	{
		FExpandedOperatorStruct Empty;
		return Results + Empty.Value;
	}

	// Observe subtract and negate of zero operands.
	UFUNCTION()
	int ExpandedOperatorsZeroOperandBoundary()
	{
		FExpandedOperatorStruct A;
		FExpandedOperatorStruct B;
		FExpandedOperatorStruct C = A - B;
		FExpandedOperatorStruct Negated = -A;
		return C.Value + Negated.Value;
	}

	// Observe that += on a copy leaves the original intact.
	UFUNCTION()
	bool ExpandedOperatorsCopyIndependence()
	{
		FExpandedOperatorStruct Original;
		Original.Value = 12;
		FExpandedOperatorStruct Copy = Original;
		Copy += Original;
		if (Original.Value != 12)
		{
			return false;
		}
		return Copy.Value == 24;
	}
}
/** @end */

/**
 * @begin u-struct-operators
 * @summary opEquals, opAdd, opCmp, opIndex, and opAssign on USTRUCTs. C++ reads Sum, AreEqual, AssignedViaOperator, ALessThanB, and IndexedSum after BeginPlay.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FOperatorStruct
{
	UPROPERTY()
	int X = 0;

	UPROPERTY()
	int Y = 0;

	// Compare two instances by X and Y.
	bool opEquals(const FOperatorStruct&in Other) const
	{
		if (X != Other.X)
		{
			return false;
		}
		return Y == Other.Y;
	}

	// Add two instances component-wise.
	FOperatorStruct opAdd(const FOperatorStruct&in Other) const
	{
		FOperatorStruct Result;
		Result.X = X + Other.X;
		Result.Y = Y + Other.Y;
		return Result;
	}

	// Compare two instances by X then Y.
	int opCmp(const FOperatorStruct&in Other) const
	{
		if (X < Other.X)
		{
			return -1;
		}
		if (X > Other.X)
		{
			return 1;
		}
		if (Y < Other.Y)
		{
			return -1;
		}
		if (Y > Other.Y)
		{
			return 1;
		}
		return 0;
	}

	// Index 0 as X, 1 as Y, and any other index as -1.
	int opIndex(int Index) const
	{
		if (Index == 0)
		{
			return X;
		}
		if (Index == 1)
		{
			return Y;
		}
		return -1;
	}
}

USTRUCT()
struct FAssignOperatorStruct
{
	UPROPERTY()
	int X = 0;

	UPROPERTY()
	int Y = 0;

	// Assign with a +1 offset on each component.
	FAssignOperatorStruct& opAssign(const FAssignOperatorStruct&in Other)
	{
		X = Other.X + 1;
		Y = Other.Y + 1;
		return this;
	}
}

UCLASS()
class ACoverageStructOperatorActor : AActor
{
	UPROPERTY()
	FOperatorStruct A;

	UPROPERTY()
	FOperatorStruct B;

	UPROPERTY()
	FOperatorStruct Sum;

	UPROPERTY()
	FAssignOperatorStruct AssignedViaOperator;

	UPROPERTY()
	bool AreEqual = false;

	UPROPERTY()
	bool ALessThanB = false;

	UPROPERTY()
	bool AGreaterThanB = false;

	UPROPERTY()
	int IndexedSum = 0;

	// WorldStory: BeginPlay exercises equals, add, assign, cmp, and index.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		A.X = 10;
		A.Y = 20;

		B.X = 5;
		B.Y = 15;

		FOperatorStruct ACopy;
		ACopy.X = 10;
		ACopy.Y = 20;
		AreEqual = (A == ACopy);

		Sum = A + B;

		FAssignOperatorStruct AssignSource;
		AssignSource.X = 5;
		AssignSource.Y = 15;
		AssignedViaOperator = AssignSource;

		ALessThanB = (B < A);
		AGreaterThanB = (A > B);

		IndexedSum = A[0] + A[1];
	}

	// Observe operator results before BeginPlay.
	UFUNCTION()
	bool OperatorsDefaultEmpty()
	{
		if (Sum.X != 0)
		{
			return false;
		}
		if (Sum.Y != 0)
		{
			return false;
		}
		if (IndexedSum != 0)
		{
			return false;
		}
		return !AreEqual;
	}

	// Observe operator oracles after BeginPlay.
	UFUNCTION()
	bool OperatorsNominalBeginPlay()
	{
		BeginPlay();
		if (Sum.X != 15)
		{
			return false;
		}
		if (Sum.Y != 35)
		{
			return false;
		}
		if (!AreEqual)
		{
			return false;
		}
		if (AssignedViaOperator.X != 6)
		{
			return false;
		}
		if (AssignedViaOperator.Y != 16)
		{
			return false;
		}
		if (!ALessThanB)
		{
			return false;
		}
		if (!AGreaterThanB)
		{
			return false;
		}
		return IndexedSum == 30;
	}

	// Observe opIndex out of range.
	UFUNCTION()
	int OperatorsIndexOutOfRangeBoundary()
	{
		FOperatorStruct Value;
		Value.X = 10;
		Value.Y = 20;
		return Value[-1];
	}
}
/** @end */

/**
 * @begin u-struct-optional-return-matrix
 * @summary TOptional of a USTRUCT returned set versus empty. C++ reads bSetReturnObserved and the last set Count/Label. Keep those UPROPERTY names.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FOptionalReturnPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructOptionalReturnActor : AActor
{
	UPROPERTY()
	bool bSetReturnObserved = false;

	UPROPERTY()
	bool bEmptyReturnObserved = false;

	UPROPERTY()
	int LastSetCount = 0;

	UPROPERTY()
	FString LastSetLabel;

	// Return a set optional payload and record the observed Count/Label.
	UFUNCTION(BlueprintCallable)
	TOptional<FOptionalReturnPayload> ReturnSetPayload()
	{
		FOptionalReturnPayload Payload;
		Payload.Count = 64;
		Payload.Label = "OptionalReturn";

		TOptional<FOptionalReturnPayload> Result;
		Result.Set(Payload);

		TOptional<FOptionalReturnPayload> Observed = Result;
		bSetReturnObserved = Observed.IsSet();
		LastSetCount = Observed.GetValue().Count;
		LastSetLabel = Observed.GetValue().Label;
		return Result;
	}

	// Return an unset optional payload.
	UFUNCTION(BlueprintCallable)
	TOptional<FOptionalReturnPayload> ReturnEmptyPayload()
	{
		TOptional<FOptionalReturnPayload> Result;
		bEmptyReturnObserved = !Result.IsSet();
		return Result;
	}

	// Observe optional-return flags before any call.
	UFUNCTION()
	bool OptionalReturnDefaultEmpty()
	{
		if (bSetReturnObserved)
		{
			return false;
		}
		if (bEmptyReturnObserved)
		{
			return false;
		}
		if (LastSetCount != 0)
		{
			return false;
		}
		return LastSetLabel.Len() == 0;
	}

	// Observe a set optional return.
	UFUNCTION()
	bool OptionalReturnSetPayload()
	{
		TOptional<FOptionalReturnPayload> Result = ReturnSetPayload();
		if (!Result.IsSet())
		{
			return false;
		}
		if (!bSetReturnObserved)
		{
			return false;
		}
		if (LastSetCount != 64)
		{
			return false;
		}
		if (LastSetLabel != "OptionalReturn")
		{
			return false;
		}
		return Result.GetValue().Count == 64;
	}

	// Observe an unset optional return.
	UFUNCTION()
	bool OptionalReturnEmptyBoundary()
	{
		TOptional<FOptionalReturnPayload> Result = ReturnEmptyPayload();
		if (Result.IsSet())
		{
			return false;
		}
		return bEmptyReturnObserved;
	}
}
/** @end */

/**
 * @begin u-struct-reflected-container-parameter-invocation
 * @summary Reflected TArray/TMap/TSet UFUNCTION parameter invocation. CountArrayValue 2 with Items[1] ID 11. CountMapValue Find 12. CountSetValue Contains 11. Empty containers count 0. Fill*Out writes two entries.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FReflectedContainerItem
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two items by ID and Tag.
	bool opEquals(const FReflectedContainerItem&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 257 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 257) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructReflectedContainerActor : AActor
{
	UPROPERTY()
	int LastArrayValueCount = 0;

	UPROPERTY()
	int LastArrayInCount = 0;

	UPROPERTY()
	int LastMapValueCount = 0;

	UPROPERTY()
	int LastMapInCount = 0;

	UPROPERTY()
	int LastSetValueCount = 0;

	UPROPERTY()
	int LastSetInCount = 0;

	UPROPERTY()
	bool bArrayValuePreserved = false;

	UPROPERTY()
	bool bMapValuePreserved = false;

	UPROPERTY()
	bool bSetValuePreserved = false;

	// Build a reflected container item from an id and tag.
	FReflectedContainerItem MakeItem(int ID, FName Tag)
	{
		FReflectedContainerItem Item;
		Item.ID = ID;
		Item.Tag = Tag;
		return Item;
	}

	// Count an array by value and record Items[1] ID 11 Tag ArrayValueB.
	UFUNCTION(BlueprintCallable)
	int CountArrayValue(TArray<FReflectedContainerItem> Items)
	{
		LastArrayValueCount = Items.Num();
		bArrayValuePreserved = Items.Num() == 2 && Items[1].ID == 11 && Items[1].Tag == n"ArrayValueB";
		return LastArrayValueCount;
	}

	// Count a const array as &in.
	UFUNCTION(BlueprintCallable)
	int CountArrayIn(const TArray<FReflectedContainerItem>&in Items)
	{
		LastArrayInCount = Items.Num();
		return LastArrayInCount;
	}

	// Fill an &out array with two items.
	UFUNCTION(BlueprintCallable)
	void FillArrayOut(TArray<FReflectedContainerItem>&out Items)
	{
		Items.Add(MakeItem(20, n"ArrayOutA"));
		Items.Add(MakeItem(21, n"ArrayOutB"));
	}

	// Mutate an &inout array by rewriting the first item and appending.
	UFUNCTION(BlueprintCallable)
	void MutateArrayInout(TArray<FReflectedContainerItem>&inout Items)
	{
		FReflectedContainerItem First = Items[0];
		First.ID += 100;
		First.Tag = n"ArrayInoutMutated";
		Items[0] = First;
		Items.Add(MakeItem(22, n"ArrayInoutAdded"));
	}

	// Return an array of two items.
	UFUNCTION(BlueprintCallable)
	TArray<FReflectedContainerItem> ReturnArray()
	{
		TArray<FReflectedContainerItem> Items;
		Items.Add(MakeItem(23, n"ArrayReturnA"));
		Items.Add(MakeItem(24, n"ArrayReturnB"));
		return Items;
	}

	// Count a map by value and record Find(12) ID 12 Tag MapValueB.
	UFUNCTION(BlueprintCallable)
	int CountMapValue(TMap<int, FReflectedContainerItem> Items)
	{
		LastMapValueCount = Items.Num();
		FReflectedContainerItem Found;
		bMapValuePreserved = Items.Find(12, Found) && Found.ID == 12 && Found.Tag == n"MapValueB";
		return LastMapValueCount;
	}

	// Count a const map as &in.
	UFUNCTION(BlueprintCallable)
	int CountMapIn(const TMap<int, FReflectedContainerItem>&in Items)
	{
		LastMapInCount = Items.Num();
		return LastMapInCount;
	}

	// Fill an &out map with two items.
	UFUNCTION(BlueprintCallable)
	void FillMapOut(TMap<int, FReflectedContainerItem>&out Items)
	{
		Items.Add(30, MakeItem(30, n"MapOutA"));
		Items.Add(31, MakeItem(31, n"MapOutB"));
	}

	// Mutate an &inout map by rewriting key 10 and adding 32.
	UFUNCTION(BlueprintCallable)
	void MutateMapInout(TMap<int, FReflectedContainerItem>&inout Items)
	{
		Items[10] = MakeItem(110, n"MapInoutMutated");
		Items.Add(32, MakeItem(32, n"MapInoutAdded"));
	}

	// Return a map of two items.
	UFUNCTION(BlueprintCallable)
	TMap<int, FReflectedContainerItem> ReturnMap()
	{
		TMap<int, FReflectedContainerItem> Items;
		Items.Add(33, MakeItem(33, n"MapReturnA"));
		Items.Add(34, MakeItem(34, n"MapReturnB"));
		return Items;
	}

	// Count a set by value and record Contains ID 11 Tag SetValueB.
	UFUNCTION(BlueprintCallable)
	int CountSetValue(TSet<FReflectedContainerItem> Items)
	{
		LastSetValueCount = Items.Num();
		bSetValuePreserved = Items.Contains(MakeItem(11, n"SetValueB"));
		return LastSetValueCount;
	}

	// Count a const set as &in.
	UFUNCTION(BlueprintCallable)
	int CountSetIn(const TSet<FReflectedContainerItem>&in Items)
	{
		LastSetInCount = Items.Num();
		return LastSetInCount;
	}

	// Fill an &out set with two items.
	UFUNCTION(BlueprintCallable)
	void FillSetOut(TSet<FReflectedContainerItem>&out Items)
	{
		Items.Add(MakeItem(40, n"SetOutA"));
		Items.Add(MakeItem(41, n"SetOutB"));
	}

	// Mutate an &inout set by removing SetValueA and adding SetInoutAdded.
	UFUNCTION(BlueprintCallable)
	void MutateSetInout(TSet<FReflectedContainerItem>&inout Items)
	{
		Items.Remove(MakeItem(10, n"SetValueA"));
		Items.Add(MakeItem(42, n"SetInoutAdded"));
	}

	// Return a set of two items.
	UFUNCTION(BlueprintCallable)
	TSet<FReflectedContainerItem> ReturnSet()
	{
		TSet<FReflectedContainerItem> Items;
		Items.Add(MakeItem(43, n"SetReturnA"));
		Items.Add(MakeItem(44, n"SetReturnB"));
		return Items;
	}

	// Observe empty container counts and default preserved flags.
	UFUNCTION()
	bool ReflectedContainerDefaultEmpty()
	{
		TArray<FReflectedContainerItem> EmptyArray;
		TMap<int, FReflectedContainerItem> EmptyMap;
		TSet<FReflectedContainerItem> EmptySet;
		if (CountArrayValue(EmptyArray) != 0)
		{
			return false;
		}
		if (CountMapValue(EmptyMap) != 0)
		{
			return false;
		}
		if (CountSetValue(EmptySet) != 0)
		{
			return false;
		}
		if (bArrayValuePreserved)
		{
			return false;
		}
		if (bMapValuePreserved)
		{
			return false;
		}
		return !bSetValuePreserved;
	}

	// Observe nominal array/map/set value and in counts.
	UFUNCTION()
	bool ReflectedContainerNominalCounts()
	{
		TArray<FReflectedContainerItem> ArrayItems;
		ArrayItems.Add(MakeItem(10, n"ArrayValueA"));
		ArrayItems.Add(MakeItem(11, n"ArrayValueB"));
		TMap<int, FReflectedContainerItem> MapItems;
		MapItems.Add(11, MakeItem(11, n"MapValueA"));
		MapItems.Add(12, MakeItem(12, n"MapValueB"));
		TSet<FReflectedContainerItem> SetItems;
		SetItems.Add(MakeItem(10, n"SetValueA"));
		SetItems.Add(MakeItem(11, n"SetValueB"));
		if (CountArrayValue(ArrayItems) != 2)
		{
			return false;
		}
		if (!bArrayValuePreserved)
		{
			return false;
		}
		if (CountArrayIn(ArrayItems) != 2)
		{
			return false;
		}
		if (CountMapValue(MapItems) != 2)
		{
			return false;
		}
		if (!bMapValuePreserved)
		{
			return false;
		}
		if (CountSetValue(SetItems) != 2)
		{
			return false;
		}
		return bSetValuePreserved;
	}

	// Observe Fill*Out and Return* writing two entries.
	UFUNCTION()
	bool ReflectedContainerOutAndReturn()
	{
		TArray<FReflectedContainerItem> ArrayOut;
		FillArrayOut(ArrayOut);
		TMap<int, FReflectedContainerItem> MapOut;
		FillMapOut(MapOut);
		TSet<FReflectedContainerItem> SetOut;
		FillSetOut(SetOut);
		TArray<FReflectedContainerItem> ArrayReturn = ReturnArray();
		TMap<int, FReflectedContainerItem> MapReturn = ReturnMap();
		TSet<FReflectedContainerItem> SetReturn = ReturnSet();
		if (ArrayOut.Num() != 2)
		{
			return false;
		}
		if (MapOut.Num() != 2)
		{
			return false;
		}
		if (SetOut.Num() != 2)
		{
			return false;
		}
		if (ArrayReturn.Num() != 2)
		{
			return false;
		}
		if (ArrayReturn[0].ID != 23)
		{
			return false;
		}
		if (MapReturn.Num() != 2)
		{
			return false;
		}
		return SetReturn.Contains(MakeItem(44, n"SetReturnB"));
	}
}
/** @end */

/**
 * @begin u-struct-specifiers
 * @summary A USTRUCT(BlueprintType) member on an actor. C++ reads BPData.Value after BeginPlay and checks BlueprintType metadata.
 * @topic BeginPlay
 */
USTRUCT(BlueprintType)
struct FBlueprintTypeStruct
{
	UPROPERTY()
	int Value = 10;
}

UCLASS()
class ACoverageStructSpecifierActor : AActor
{
	UPROPERTY()
	FBlueprintTypeStruct BPData;

	// WorldStory: BeginPlay writes the BlueprintType member C++ reads by path.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BPData.Value = 100;
	}

	// Observe the BlueprintType struct default.
	UFUNCTION()
	bool BlueprintTypeDefaultEmpty()
	{
		FBlueprintTypeStruct LocalData;
		return LocalData.Value == 10;
	}

	// Observe the BeginPlay oracle value on a local struct.
	UFUNCTION()
	int BlueprintTypeBeginPlayOracle()
	{
		FBlueprintTypeStruct LocalData;
		LocalData.Value = 100;
		return LocalData.Value;
	}

	// Observe that copying the BlueprintType struct does not alias it.
	UFUNCTION()
	bool BlueprintTypeCopyIndependence()
	{
		FBlueprintTypeStruct Original;
		FBlueprintTypeStruct Copy = Original;
		Copy.Value = 0;
		if (Original.Value != 10)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}
/** @end */

/**
 * @begin u-struct-struct-to-struct-map-parameter-and-return-matrix
 * @summary TMap of FStruct to FStruct as value/in/out/inout/return. C++ preserves Score 111 Label ValueB, inout mutates 430/InoutMutated, and return 441/ReturnB.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FStructToStructMapKey
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	// Compare two keys by ID and Tag.
	bool opEquals(const FStructToStructMapKey&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as ID * 941 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(ID * 941) + Tag.GetHash();
	}
}

USTRUCT(BlueprintType)
struct FStructToStructMapValue
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageStructToStructMapMatrixActor : AActor
{
	UPROPERTY()
	int StructStructMapValueCount = 0;

	UPROPERTY()
	int StructStructMapInCount = 0;

	UPROPERTY()
	TMap<FStructToStructMapKey, FStructToStructMapValue> StructStructMapInout;

	UPROPERTY()
	bool StructStructMapValuePreserved = false;

	UPROPERTY()
	bool StructStructMapInPreserved = false;

	UPROPERTY()
	bool StructStructMapInoutSawOriginal = false;

	UPROPERTY()
	bool StructStructMapInoutMutated = false;

	UPROPERTY()
	bool StructStructMapReturnPreserved = false;

	// Build a struct-to-struct map key.
	FStructToStructMapKey MakeKey(int ID, FName Tag)
	{
		FStructToStructMapKey Key;
		Key.ID = ID;
		Key.Tag = Tag;
		return Key;
	}

	// Build a struct-to-struct map value.
	FStructToStructMapValue MakeValue(int Score, FString Label)
	{
		FStructToStructMapValue Value;
		Value.Score = Score;
		Value.Label = Label;
		return Value;
	}

	// Count a by-value struct-to-struct map and record Score 111 on MapValueB.
	UFUNCTION(BlueprintCallable)
	int CountStructStructMapValue(TMap<FStructToStructMapKey, FStructToStructMapValue> Items)
	{
		StructStructMapValueCount = Items.Num();
		FStructToStructMapValue Found;
		StructStructMapValuePreserved =
			Items.Find(MakeKey(11, n"MapValueB"), Found)
			&& Found.Score == 111
			&& Found.Label == "ValueB";
		return StructStructMapValueCount;
	}

	// Count a const-in struct-to-struct map and record Score 113 on MapInB.
	UFUNCTION(BlueprintCallable)
	int CountStructStructMapIn(const TMap<FStructToStructMapKey, FStructToStructMapValue>&in Items)
	{
		StructStructMapInCount = Items.Num();
		FStructToStructMapValue Found;
		StructStructMapInPreserved =
			Items.Find(MakeKey(13, n"MapInB"), Found)
			&& Found.Score == 113
			&& Found.Label == "InB";
		return StructStructMapInCount;
	}

	// Fill an out struct-to-struct map with MapOutA/MapOutB.
	UFUNCTION(BlueprintCallable)
	void FillStructStructMapOut(TMap<FStructToStructMapKey, FStructToStructMapValue>&out Items)
	{
		Items.Add(MakeKey(20, n"MapOutA"), MakeValue(220, "OutA"));
		Items.Add(MakeKey(21, n"MapOutB"), MakeValue(221, "OutB"));
	}

	// Mutate an inout struct-to-struct map, replacing InoutA with 430/InoutMutated.
	UFUNCTION(BlueprintCallable)
	void MutateStructStructMapInout(TMap<FStructToStructMapKey, FStructToStructMapValue>&inout Items)
	{
		FStructToStructMapKey Existing = MakeKey(30, n"MapInoutA");
		FStructToStructMapValue Found;
		StructStructMapInoutSawOriginal =
			Items.Find(Existing, Found)
			&& Found.Score == 330
			&& Found.Label == "InoutA";

		Items.Remove(Existing);
		Items.Add(Existing, MakeValue(430, "InoutMutated"));
		Items.Add(MakeKey(31, n"MapInoutB"), MakeValue(431, "InoutAdded"));
		StructStructMapInout = Items;

		FStructToStructMapValue Mutated;
		StructStructMapInoutMutated =
			Items.Find(Existing, Mutated)
			&& Mutated.Score == 430
			&& Mutated.Label == "InoutMutated";
	}

	// Return a struct-to-struct map preserving ReturnB Score 441.
	UFUNCTION(BlueprintCallable)
	TMap<FStructToStructMapKey, FStructToStructMapValue> ReturnStructStructMap()
	{
		TMap<FStructToStructMapKey, FStructToStructMapValue> Items;
		Items.Add(MakeKey(40, n"MapReturnA"), MakeValue(440, "ReturnA"));
		Items.Add(MakeKey(41, n"MapReturnB"), MakeValue(441, "ReturnB"));

		FStructToStructMapValue Found;
		StructStructMapReturnPreserved =
			Items.Find(MakeKey(41, n"MapReturnB"), Found)
			&& Found.Score == 441
			&& Found.Label == "ReturnB";
		return Items;
	}

	// Observe an empty struct-to-struct map count.
	UFUNCTION()
	bool StructStructMapDefaultEmpty()
	{
		TMap<FStructToStructMapKey, FStructToStructMapValue> Empty;
		if (CountStructStructMapValue(Empty) != 0)
		{
			return false;
		}
		if (StructStructMapValuePreserved)
		{
			return false;
		}
		return StructStructMapInout.Num() == 0;
	}

	// Observe value/in/out/inout/return of TMap<FStruct,FStruct>.
	UFUNCTION()
	bool StructStructMapNominalMatrix()
	{
		TMap<FStructToStructMapKey, FStructToStructMapValue> ValueItems;
		ValueItems.Add(MakeKey(10, n"MapValueA"), MakeValue(110, "ValueA"));
		ValueItems.Add(MakeKey(11, n"MapValueB"), MakeValue(111, "ValueB"));
		TMap<FStructToStructMapKey, FStructToStructMapValue> InItems;
		InItems.Add(MakeKey(12, n"MapInA"), MakeValue(112, "InA"));
		InItems.Add(MakeKey(13, n"MapInB"), MakeValue(113, "InB"));
		TMap<FStructToStructMapKey, FStructToStructMapValue> OutItems;
		FillStructStructMapOut(OutItems);
		TMap<FStructToStructMapKey, FStructToStructMapValue> InoutItems;
		InoutItems.Add(MakeKey(30, n"MapInoutA"), MakeValue(330, "InoutA"));
		MutateStructStructMapInout(InoutItems);
		TMap<FStructToStructMapKey, FStructToStructMapValue> Returned = ReturnStructStructMap();
		if (CountStructStructMapValue(ValueItems) != 2)
		{
			return false;
		}
		if (!StructStructMapValuePreserved)
		{
			return false;
		}
		if (CountStructStructMapIn(InItems) != 2)
		{
			return false;
		}
		if (!StructStructMapInPreserved)
		{
			return false;
		}
		if (OutItems.Num() != 2)
		{
			return false;
		}
		if (!StructStructMapInoutSawOriginal)
		{
			return false;
		}
		if (!StructStructMapInoutMutated)
		{
			return false;
		}
		if (!StructStructMapReturnPreserved)
		{
			return false;
		}
		return Returned.Num() == 2;
	}

	// Observe Find of a zero key mapped to an empty value.
	UFUNCTION()
	bool StructStructMapZeroKeyBoundary()
	{
		FStructToStructMapKey Zero = MakeKey(0, n"");
		FStructToStructMapValue Empty = MakeValue(0, "");
		TMap<FStructToStructMapKey, FStructToStructMapValue> Items;
		Items.Add(Zero, Empty);
		FStructToStructMapValue Found;
		if (!Items.Find(MakeKey(0, n""), Found))
		{
			return false;
		}
		if (Found.Score != 0)
		{
			return false;
		}
		return Found.Label.Len() == 0;
	}
}
/** @end */

/**
 * @begin u-struct-type-identity-across-reflection-sites
 * @summary Shared FIdentityStruct across property, array, map, set, and UFUNCTION sites. C++ reads AcceptValue/AcceptConstRef scores and ReturnValueMatchesDirect.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FIdentityStruct
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	FName Tag;

	// Compare two identity structs by Value and Tag.
	bool opEquals(const FIdentityStruct&in Other) const
	{
		if (Value != Other.Value)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash as Value * 17 plus Tag.GetHash().
	uint32 Hash() const
	{
		return uint32(Value * 17) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageStructIdentityActor : AActor
{
	UPROPERTY()
	FIdentityStruct Direct;

	UPROPERTY()
	TArray<FIdentityStruct> ArrayValues;

	UPROPERTY()
	TMap<int, FIdentityStruct> IntToStruct;

	UPROPERTY()
	TMap<FIdentityStruct, int> StructToInt;

	UPROPERTY()
	TSet<FIdentityStruct> StructSet;

	UPROPERTY()
	int LastAcceptValueScore = 0;

	UPROPERTY()
	int LastAcceptConstRefScore = 0;

	UPROPERTY()
	bool ReturnValueMatchesDirect = false;

	// Accept an identity struct by value into Direct.
	UFUNCTION(BlueprintCallable)
	void AcceptValue(FIdentityStruct Item)
	{
		Direct = Item;
		LastAcceptValueScore = Item.Value + (Item.Tag == n"ValueCall" ? 1000 : 0);
	}

	// Accept an identity struct by const-ref into Direct.
	UFUNCTION(BlueprintCallable)
	void AcceptConstRef(const FIdentityStruct&in Item)
	{
		Direct = Item;
		LastAcceptConstRefScore = Item.Value + (Item.Tag == n"ConstRefCall" ? 2000 : 0);
	}

	// Return Direct and record whether the copy matches.
	UFUNCTION(BlueprintCallable)
	FIdentityStruct ReturnValue()
	{
		FIdentityStruct Returned = Direct;
		ReturnValueMatchesDirect = Returned.Value == Direct.Value && Returned.Tag == Direct.Tag;
		return Returned;
	}

	// Observe empty identity containers and scores.
	UFUNCTION()
	bool IdentityDefaultEmpty()
	{
		if (Direct.Value != 0)
		{
			return false;
		}
		if (ArrayValues.Num() != 0)
		{
			return false;
		}
		if (IntToStruct.Num() != 0)
		{
			return false;
		}
		if (StructToInt.Num() != 0)
		{
			return false;
		}
		if (StructSet.Num() != 0)
		{
			return false;
		}
		if (LastAcceptValueScore != 0)
		{
			return false;
		}
		return !ReturnValueMatchesDirect;
	}

	// Observe value and const-ref accept plus ReturnValue.
	UFUNCTION()
	bool IdentityValueAndConstRef()
	{
		FIdentityStruct ValueCall;
		ValueCall.Value = 92;
		ValueCall.Tag = n"ValueCall";
		AcceptValue(ValueCall);
		FIdentityStruct ConstRefCall;
		ConstRefCall.Value = 92;
		ConstRefCall.Tag = n"ConstRefCall";
		AcceptConstRef(ConstRefCall);
		FIdentityStruct Returned = ReturnValue();
		if (LastAcceptValueScore != 1092)
		{
			return false;
		}
		if (LastAcceptConstRefScore != 2092)
		{
			return false;
		}
		if (Direct.Tag != n"ConstRefCall")
		{
			return false;
		}
		if (!ReturnValueMatchesDirect)
		{
			return false;
		}
		return Returned.Value == 92;
	}

	// Observe a zero identity key in the set and map.
	UFUNCTION()
	bool IdentityZeroKeyBoundary()
	{
		FIdentityStruct Zero;
		StructSet.Add(Zero);
		StructToInt.Add(Zero, 0);
		if (!StructSet.Contains(Zero))
		{
			return false;
		}
		if (!StructToInt.Contains(Zero))
		{
			return false;
		}
		return Zero.Hash() == uint32(0);
	}
}
/** @end */

/**
 * @begin u-struct-value-semantics
 * @summary Copy, assign, and explicit opEquals on a USTRUCT. Script USTRUCTs do not auto-generate ==, so value equality is defined on FValueStruct. Keep the UPROPERTY names Original, CopyConstructed, Assigned, AreEqual.
 * @topic BeginPlay, Deferred
 */
USTRUCT()
struct FValueStruct
{
	UPROPERTY()
	int X = 10;

	UPROPERTY()
	int Y = 20;

	UPROPERTY()
	FString Name = "Default";

	// Compare two instances by value. Script USTRUCTs do not auto-generate ==.
	bool opEquals(const FValueStruct&in Other) const
	{
		if (X != Other.X)
		{
			return false;
		}
		if (Y != Other.Y)
		{
			return false;
		}
		return Name == Other.Name;
	}
}

UCLASS()
class ACoverageStructValueActor : AActor
{
	UPROPERTY()
	FValueStruct Original;

	UPROPERTY()
	FValueStruct CopyConstructed;

	UPROPERTY()
	FValueStruct Assigned;

	UPROPERTY()
	bool AreEqual = false;

	UPROPERTY()
	bool AreNotEqual = false;

	// WorldStory: BeginPlay copies, assigns, and compares the value struct.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Original.X = 100;
		Original.Y = 200;
		Original.Name = "Original";

		CopyConstructed = Original;

		Assigned.X = 0;
		Assigned.Y = 0;
		Assigned.Name = "Temp";
		Assigned = Original;

		AreEqual = (CopyConstructed == Original);

		FValueStruct Different;
		Different.X = 999;
		AreNotEqual = (Different != Original);
	}

	// Observe the default values before BeginPlay.
	UFUNCTION()
	bool ValueSemanticsDefaultEmpty()
	{
		if (Original.X != 10)
		{
			return false;
		}
		if (Original.Y != 20)
		{
			return false;
		}
		if (Original.Name != "Default")
		{
			return false;
		}
		if (AreEqual)
		{
			return false;
		}
		return !AreNotEqual;
	}

	// Observe copy, assign, and comparison after BeginPlay.
	UFUNCTION()
	bool ValueSemanticsNominalBeginPlay()
	{
		BeginPlay();
		if (Original.X != 100)
		{
			return false;
		}
		if (Original.Y != 200)
		{
			return false;
		}
		if (Original.Name != "Original")
		{
			return false;
		}
		if (CopyConstructed.X != 100)
		{
			return false;
		}
		if (CopyConstructed.Name != "Original")
		{
			return false;
		}
		if (Assigned.X != 100)
		{
			return false;
		}
		if (Assigned.Y != 200)
		{
			return false;
		}
		if (!AreEqual)
		{
			return false;
		}
		return AreNotEqual;
	}

	// Observe that mutating a copy leaves the original intact.
	UFUNCTION()
	bool ValueSemanticsCopyIndependence()
	{
		FValueStruct LocalOriginal;
		LocalOriginal.X = 100;
		LocalOriginal.Y = 200;
		LocalOriginal.Name = "Original";
		FValueStruct Copy = LocalOriginal;
		Copy.X = 1;
		Copy.Name = "Copy";
		if (LocalOriginal.X != 100)
		{
			return false;
		}
		if (LocalOriginal.Name != "Original")
		{
			return false;
		}
		if (Copy.X != 1)
		{
			return false;
		}
		return !(Copy == LocalOriginal);
	}
}
/** @end */
