/**
 * @summary Migrated Features AssetPositive scenarios (11 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin literal-asset-generate-getter-and-post-init-registration
 * @summary Positive preprocessor expansion of `asset PreviewAsset of UObject`: the original declaration is stripped and a getter plus PostInit registration are generated. C++ keeps Entry as a surviving function, so that name is.
 * @topic Deferred
 */
asset PreviewAsset of UObject
{
}

namespace AssetTest
{
	// Return a constant that must survive preprocessor expansion.
	UFUNCTION()
	int Entry()
	{
		return 7;
	}

	// Observe that an explicit null object handle is null.
	UFUNCTION()
	UObject PreviewAssetNullBoundary()
	{
		UObject Empty = nullptr;
		return Empty;
	}

	// Observe that the generated getter returns a materialized asset.
	UFUNCTION()
	bool PreviewAssetGetterPresent()
	{
		UObject Asset = GetPreviewAsset();
		return Asset != nullptr;
	}
}
/** @end */

/**
 * @begin literal-asset-skip-string-and-comment-decoys
 * @summary Positive preprocessor: `asset` inside a string or a comment is not expanded, while the real top-level declaration is. C++ keeps BuildAssetText and Entry, and the no-brace `asset RealAsset of UObject` form, so those names.
 * @topic Deferred
 */
namespace AssetTest
{
	// Return a string that contains an asset declaration decoy.
	UFUNCTION()
	FString BuildAssetText()
	{
		return "asset FakeAsset of UObject";
	}

	// asset CommentAsset of UObject
	// Return the length of the decoy string, which is the preprocessor oracle.
	UFUNCTION()
	int Entry()
	{
		return BuildAssetText().Len();
	}

	// Observe the exact decoy string preserved by the preprocessor.
	UFUNCTION()
	FString BuildAssetTextExact()
	{
		return BuildAssetText();
	}

	// Observe that a default FString has length 0.
	UFUNCTION()
	int EmptyStringLenDefault()
	{
		FString Empty;
		return Empty.Len();
	}
}

asset RealAsset of UObject
/** @end */

/**
 * @begin asset-compile-time-materialization
 * @summary Compile-time materialization of a literal asset: after the module compiles, the named asset exists and its initialization block has already run. C++ finds MyMaterializedAsset and reads bInitialized, so that UPROPERTY.
 * @topic Deferred
 */
UCLASS()
class UMaterializedAssetCarrier : UObject
{
	UPROPERTY()
	bool bInitialized = false;

	/*
	 * Observe that the generated getter returns the materialized asset with its
	 * initialization block already applied.
	 */
	UFUNCTION()
	bool MaterializedAssetInitialized()
	{
		UMaterializedAssetCarrier Asset = GetMyMaterializedAsset();
		if (Asset == nullptr)
		{
			return false;
		}
		return Asset.bInitialized;
	}

	// Observe that a fresh carrier keeps the class default, which is false.
	UFUNCTION()
	bool EmptyDefaultFalse()
	{
		return bInitialized == false;
	}

	// Observe that an explicit null handle compares equal to null.
	UFUNCTION()
	bool NullBoundary()
	{
		UMaterializedAssetCarrier Asset = nullptr;
		return Asset == nullptr;
	}
}

asset MyMaterializedAsset of UMaterializedAssetCarrier
{
	bInitialized = true;
}
/** @end */

/**
 * @begin asset-complex-initialization
 * @summary Complex expressions inside a literal asset block: arithmetic, a comparison that reads a property written earlier in the same block, and an FVector constructor. C++ executes TestComplexInitialization and expects 1, so.
 * @topic Deferred
 */
UCLASS()
class UComplexAssetCarrier : UObject
{
	UPROPERTY()
	int Sum = 0;

	UPROPERTY()
	bool Condition = false;

	UPROPERTY()
	FVector Position;

	// Read the materialized asset and check every initialized property.
	UFUNCTION()
	int TestComplexInitialization()
	{
		UComplexAssetCarrier Asset = GetMyComplexAsset();
		if (Asset == nullptr)
		{
			return 0;
		}

		if (Asset.Sum != 60)
		{
			return 0;
		}

		if (!Asset.Condition)
		{
			return 0;
		}

		if (!Asset.Position.Equals(FVector(1.0, 2.0, 3.0), 0.001))
		{
			return 0;
		}

		return 1;
	}

	// Observe that a fresh carrier keeps the class defaults.
	UFUNCTION()
	bool EmptyDefault()
	{
		if (Sum != 0)
		{
			return false;
		}
		if (Condition)
		{
			return false;
		}
		return Position.Equals(FVector::ZeroVector, 0.001);
	}

	// Observe that writing another carrier leaves this instance at its defaults.
	UFUNCTION()
	bool CopyIndependence(UComplexAssetCarrier Copy)
	{
		if (Copy is null)
		{
			throw("AssetComplexInitialization setup: required Copy is null");
		}
		Copy.Sum = 9;
		Copy.Condition = true;
		Copy.Position = FVector(4.0, 5.0, 6.0);

		if (Sum != 0)
		{
			return false;
		}
		if (Condition)
		{
			return false;
		}
		if (!Position.Equals(FVector::ZeroVector, 0.001))
		{
			return false;
		}
		if (Copy.Sum != 9)
		{
			return false;
		}
		if (!Copy.Condition)
		{
			return false;
		}
		return Copy.Position.Equals(FVector(4.0, 5.0, 6.0), 0.001);
	}
}

asset MyComplexAsset of UComplexAssetCarrier
{
	Sum = 10 + 20 + 30;
	Condition = (Sum > 50);
	Position = FVector(1.0, 2.0, 3.0);
}
/** @end */

/**
 * @begin asset-declaration-basics
 * @summary Literal asset property initialization: an int and an FString written in the asset block are visible through the generated getter. C++ executes GetAssetValue and CheckAssetName, so those names are part of the contract and.
 * @topic Deferred
 */
UCLASS()
class UBasicAssetCarrier : UObject
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	FString Name;

	// Read the materialized asset's Value through the generated getter.
	UFUNCTION()
	int GetAssetValue()
	{
		UBasicAssetCarrier Asset = GetMyBasicAsset();
		if (Asset == nullptr)
		{
			return -1;
		}
		return Asset.Value;
	}

	// Read the materialized asset's Name through the generated getter.
	UFUNCTION()
	int CheckAssetName()
	{
		UBasicAssetCarrier Asset = GetMyBasicAsset();
		if (Asset == nullptr)
		{
			return 0;
		}
		if (Asset.Name != "TestAsset")
		{
			return 0;
		}
		return 1;
	}

	// Observe that a fresh carrier keeps the integer class default.
	UFUNCTION()
	int EmptyCarrierDefault()
	{
		return Value;
	}

	// Observe that a fresh carrier keeps the empty name default.
	UFUNCTION()
	FString EmptyNameDefault()
	{
		return Name;
	}

	// Observe that writing another carrier leaves this instance at its defaults.
	UFUNCTION()
	bool CopyIndependence(UBasicAssetCarrier Copy)
	{
		if (Copy is null)
		{
			throw("AssetDeclarationBasics setup: required Copy is null");
		}
		Copy.Value = 7;
		Copy.Name = "Mutated";

		if (Value != 0)
		{
			return false;
		}
		if (!Name.IsEmpty())
		{
			return false;
		}
		if (Copy.Value != 7)
		{
			return false;
		}
		return Copy.Name == "Mutated";
	}
}

asset MyBasicAsset of UBasicAssetCarrier
{
	Value = 42;
	Name = "TestAsset";
}
/** @end */

/**
 * @begin asset-empty-declaration
 * @summary An empty literal asset block still materializes an instance that uses the class defaults. C++ executes GetEmptyAssetDefaultValue and expects 123, so that name is part of the contract and is kept verbatim. The observers.
 * @topic Deferred
 */
UCLASS()
class UEmptyAssetCarrier : UObject
{
	UPROPERTY()
	int DefaultValue = 123;

	// Read the materialized empty asset's DefaultValue through the generated getter.
	UFUNCTION()
	int GetEmptyAssetDefaultValue()
	{
		UEmptyAssetCarrier Asset = GetMyEmptyAsset();
		if (Asset == nullptr)
		{
			return -1;
		}
		return Asset.DefaultValue;
	}

	// Observe that a fresh carrier keeps the class default of 123.
	UFUNCTION()
	int ClassDefault()
	{
		return DefaultValue;
	}

	// Observe that writing another carrier leaves this instance at 123.
	UFUNCTION()
	bool CopyIndependence(UEmptyAssetCarrier Copy)
	{
		if (Copy is null)
		{
			throw("AssetEmptyDeclaration setup: required Copy is null");
		}
		Copy.DefaultValue = 0;

		if (DefaultValue != 123)
		{
			return false;
		}
		return Copy.DefaultValue == 0;
	}
}

asset MyEmptyAsset of UEmptyAssetCarrier
{
}
/** @end */

/**
 * @begin asset-incremental-initialization
 * @summary Incremental += assignments inside a literal asset block accumulate on the class default. C++ executes GetIncrementalCounter and expects 60, so that name is part of the contract and is kept verbatim. The observers cover.
 * @topic Deferred
 */
UCLASS()
class UIncrementalAssetCarrier : UObject
{
	UPROPERTY()
	int Counter = 0;

	// Read the materialized asset's Counter through the generated getter.
	UFUNCTION()
	int GetIncrementalCounter()
	{
		UIncrementalAssetCarrier Asset = GetMyIncrementalAsset();
		if (Asset == nullptr)
		{
			return -1;
		}
		return Asset.Counter;
	}

	// Observe that a fresh carrier keeps the class default of 0.
	UFUNCTION()
	int EmptyDefault()
	{
		return Counter;
	}

	// Observe that incrementing another carrier leaves this instance at 0.
	UFUNCTION()
	bool CopyIndependence(UIncrementalAssetCarrier Copy)
	{
		if (Copy is null)
		{
			throw("AssetIncrementalInitialization setup: required Copy is null");
		}
		Copy.Counter += 4;

		if (Counter != 0)
		{
			return false;
		}
		return Copy.Counter == 4;
	}
}

asset MyIncrementalAsset of UIncrementalAssetCarrier
{
	Counter += 10;
	Counter += 20;
	Counter += 30;
}
/** @end */

/**
 * @begin asset-null-safety
 * @summary A successfully compiled literal asset getter is never null and still exposes the class default. C++ executes TestAssetNullCheck and expects 1, so that name is part of the contract and is kept verbatim. The observers.
 * @topic Deferred
 */
UCLASS()
class UNullSafeAssetCarrier : UObject
{
	UPROPERTY()
	int Value = 777;

	// Read the materialized asset and confirm the getter is non-null.
	UFUNCTION()
	int TestAssetNullCheck()
	{
		UNullSafeAssetCarrier Asset = GetMyNullSafeAsset();

		if (Asset == nullptr)
		{
			return 0;
		}

		if (Asset.Value != 777)
		{
			return 0;
		}

		return 1;
	}

	// Observe that a fresh carrier keeps the class default of 777.
	UFUNCTION()
	int EmptyDefault()
	{
		return Value;
	}

	// Observe that an explicit null handle compares equal to null.
	UFUNCTION()
	bool NullBoundary()
	{
		UNullSafeAssetCarrier Asset = nullptr;
		return Asset == nullptr;
	}

	// Observe that writing another carrier leaves this instance at 777.
	UFUNCTION()
	bool CopyIndependence(UNullSafeAssetCarrier Copy)
	{
		if (Copy is null)
		{
			throw("AssetNullSafety setup: required Copy is null");
		}
		Copy.Value = 0;

		if (Value != 777)
		{
			return false;
		}
		return Copy.Value == 0;
	}
}

asset MyNullSafeAsset of UNullSafeAssetCarrier
{
}
/** @end */

/**
 * @begin asset-singleton-behavior
 * @summary Literal asset singleton identity: two getter calls return the same object, and a write through one handle is visible through the other. C++ executes TestSingletonIdentity and expects 1, so that name is part of the.
 * @topic Deferred
 */
UCLASS()
class USingletonAssetCarrier : UObject
{
	UPROPERTY()
	int AccessCount = 0;

	// Confirm that two getter calls alias the same materialized asset.
	UFUNCTION()
	int TestSingletonIdentity()
	{
		USingletonAssetCarrier First = GetMySingletonAsset();
		USingletonAssetCarrier Second = GetMySingletonAsset();

		if (First != Second)
		{
			return 0;
		}

		if (First.AccessCount != 1)
		{
			return 0;
		}

		First.AccessCount = 99;
		if (Second.AccessCount != 99)
		{
			return 0;
		}
		return 1;
	}

	// Observe that a fresh carrier keeps the class default of 0.
	UFUNCTION()
	int EmptyDefault()
	{
		return AccessCount;
	}

	// Observe that this freshly constructed carrier is not the singleton asset.
	UFUNCTION()
	bool FreshNotSameInstance()
	{
		USingletonAssetCarrier Asset = GetMySingletonAsset();
		if (Asset == nullptr)
		{
			return false;
		}
		return this != Asset;
	}
}

asset MySingletonAsset of USingletonAssetCarrier
{
	AccessCount = 1;
}
/** @end */

/**
 * @begin literal-asset-and-subsystem-generated-ranges-retain-honest-anchors
 * @summary Preprocessor provenance for a literal asset and a subsystem accessor: the generated ranges keep honest TCHAR/UTF-8 authored anchors. C++ compiles the empty USourceProvenanceSubsystem together with SourceProvenanceAsset.
 * @topic Deferred
 */
// 非 ASCII 前缀验证 TCHAR/UTF-8 offset 不会混用。
UCLASS()
class USourceProvenanceSubsystem : UEngineSubsystem
{
	// Observe that an explicit null object handle compares equal to null.
	UFUNCTION()
	UObject SourceProvenanceAssetNullBoundary()
	{
		UObject Empty = nullptr;
		return Empty;
	}

	// Observe that the generated getter returns a materialized asset.
	UFUNCTION()
	bool SourceProvenanceAssetGetterPresent()
	{
		UObject Asset = GetSourceProvenanceAsset();
		return Asset != nullptr;
	}
}

asset SourceProvenanceAsset of UObject
{
}
/** @end */

/**
 * @begin multiple-assets-in-same-class-coexist
 * @summary Two literal assets of the same class coexist as independent objects. C++ compiles the module and finds FirstAsset and SecondAsset, so those asset names and the UPROPERTY name Marker are part of the contract and are kept.
 * @topic Deferred
 */
UCLASS()
class UMultiAssetOwner : UObject
{
	UPROPERTY()
	int Marker = 0;

	// Read FirstAsset's Marker through the generated getter.
	UFUNCTION()
	int FirstAssetMarker()
	{
		UMultiAssetOwner Asset = GetFirstAsset();
		if (Asset == nullptr)
		{
			return -1;
		}
		return Asset.Marker;
	}

	// Read SecondAsset's Marker through the generated getter.
	UFUNCTION()
	int SecondAssetMarker()
	{
		UMultiAssetOwner Asset = GetSecondAsset();
		if (Asset == nullptr)
		{
			return -1;
		}
		return Asset.Marker;
	}

	// Observe that the two materialized assets are distinct objects.
	UFUNCTION()
	bool AssetsIndependent()
	{
		UMultiAssetOwner First = GetFirstAsset();
		UMultiAssetOwner Second = GetSecondAsset();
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

	// Observe that a fresh owner keeps the class default of 0.
	UFUNCTION()
	int EmptyDefault()
	{
		return Marker;
	}

	// Observe that writing another owner leaves this instance at 0.
	UFUNCTION()
	bool CopyIndependence(UMultiAssetOwner Copy)
	{
		if (Copy is null)
		{
			throw("MultipleAssetsInSameClassCoexist setup: required Copy is null");
		}
		Copy.Marker = 3;

		if (Marker != 0)
		{
			return false;
		}
		return Copy.Marker == 3;
	}
}

asset FirstAsset of UMultiAssetOwner
{
	Marker = 10;
}

asset SecondAsset of UMultiAssetOwner
{
	Marker = 20;
}
/** @end */
