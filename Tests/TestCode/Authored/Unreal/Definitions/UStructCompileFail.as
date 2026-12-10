/**
 * @summary Migrated Definitions UStructCompileFail scenarios (33 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin array-of-arrays-rejected
 * @summary TArray of TArray of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedContainerStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructArrayOfArraysActor : AActor
{
	UPROPERTY()
	TArray<TArray<FNestedContainerStruct>> Matrix;
}
/** @end */

/**
 * @begin array-of-maps-rejected
 * @summary TArray of TMap of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedArrayMapStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructArrayOfMapsActor : AActor
{
	UPROPERTY()
	TArray<TMap<int, FNestedArrayMapStruct>> Maps;
}
/** @end */

/**
 * @begin array-of-optional-struct-rejected
 * @summary TArray of TOptional USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalArrayElementStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructArrayOfOptionalActor : AActor
{
	UPROPERTY()
	TArray<TOptional<FOptionalArrayElementStruct>> Values;
}
/** @end */

/**
 * @begin array-of-sets-rejected
 * @summary TArray of TSet of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedSetStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructArrayOfSetsActor : AActor
{
	UPROPERTY()
	TArray<TSet<FNestedSetStruct>> Sets;
}
/** @end */

/**
 * @begin atomic-specifier-rejected
 * @summary USTRUCT(Atomic) is not a script-side specifier, so this program is rejected.
 */
USTRUCT(Atomic)
struct FAtomicStruct
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin duplicate-short-name-conflicts-on-unreal-struct-name
 * @summary Two namespaced USTRUCTs that share the Unreal short name collide, so this program is rejected. C++ reports a name conflict on SharedSyntaxStruct.
 */
namespace First
{
	USTRUCT()
	struct FSharedSyntaxStruct
	{
		UPROPERTY()
		int A;
	}
}

namespace Second
{
	USTRUCT()
	struct FSharedSyntaxStruct
	{
		UPROPERTY()
		int B;
	}
}
/** @end */

/**
 * @begin has-native-make-break-specifier-rejected
 * @summary HasNativeMake and HasNativeBreak are not script-side USTRUCT specifiers, so this program is rejected.
 */
USTRUCT(HasNativeMake = "MakeBoundary", HasNativeBreak = "BreakBoundary")
struct FNativeMakeBreakBoundary
{
	int Value = 0;
}
/** @end */

/**
 * @begin immutable-specifier-rejected
 * @summary USTRUCT(Immutable) is not a script-side specifier, so this program is rejected.
 */
USTRUCT(Immutable)
struct FImmutableStruct
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin map-key-optional-struct-rejected
 * @summary TMap with a TOptional USTRUCT key is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalMapKeyStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapKeyOptionalActor : AActor
{
	UPROPERTY()
	TMap<TOptional<FOptionalMapKeyStruct>, int> Values;
}
/** @end */

/**
 * @begin map-key-with-equals-only-rejected
 * @summary A USTRUCT TMap key that defines opEquals but not Hash is rejected.
 */
USTRUCT(BlueprintType)
struct FOnlyEqualsStructKey
{
	UPROPERTY()
	int Value = 0;

	// Compare two keys by Value. Hash is intentionally absent so the map is rejected.
	bool opEquals(const FOnlyEqualsStructKey&in Other) const
	{
		return Value == Other.Value;
	}
}

UCLASS()
class ACoverageStructOnlyEqualsMapKeyActor : AActor
{
	UPROPERTY()
	TMap<FOnlyEqualsStructKey, int> Values;
}
/** @end */

/**
 * @begin map-of-arrays-rejected
 * @summary TMap of TArray of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedMapStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapOfArraysActor : AActor
{
	UPROPERTY()
	TMap<int, TArray<FNestedMapStruct>> Groups;
}
/** @end */

/**
 * @begin map-of-maps-rejected
 * @summary TMap of TMap of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedMapMapStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapOfMapsActor : AActor
{
	UPROPERTY()
	TMap<int, TMap<int, FNestedMapMapStruct>> Groups;
}
/** @end */

/**
 * @begin map-of-sets-rejected
 * @summary TMap of TSet of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedMapSetStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapOfSetsActor : AActor
{
	UPROPERTY()
	TMap<int, TSet<FNestedMapSetStruct>> Groups;
}
/** @end */

/**
 * @begin map-value-optional-struct-rejected
 * @summary TMap with a TOptional USTRUCT value is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalMapValueStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructMapValueOptionalActor : AActor
{
	UPROPERTY()
	TMap<int, TOptional<FOptionalMapValueStruct>> Values;
}
/** @end */

/**
 * @begin net-serialize-method-rejected
 * @summary A USTRUCT NetSerialize method is not a script-side surface, so this program is rejected.
 */
USTRUCT()
struct FNetSerializeBoundary
{
	// The isolated failing method: USTRUCT NetSerialize is not a script API.
	bool NetSerialize(FArchive&inout Ar, UPackageMap* Map, bool&out bOutSuccess)
	{
		return false;
	}
}
/** @end */

/**
 * @begin no-export-specifier-rejected
 * @summary USTRUCT(NoExport) is not a script-side specifier, so this program is rejected.
 */
USTRUCT(NoExport)
struct FNoExportStruct
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin optional-array-of-struct-rejected
 * @summary TOptional of a TArray of USTRUCT is a nested container, so this program is rejected.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FOptionalArrayPayloadStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalArrayActor : AActor
{
	UPROPERTY()
	TOptional<TArray<FOptionalArrayPayloadStruct>> Values;
}
/** @end */

/**
 * @begin optional-const-ref-u-function-parameter-rejected
 * @summary A const-ref TOptional of a USTRUCT is not a valid UFUNCTION parameter, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalConstRefParameterStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalConstRefParameterActor : AActor
{
	// The isolated failing UFUNCTION: const-ref TOptional struct parameters are invalid.
	UFUNCTION(BlueprintCallable)
	void AcceptOptionalConstRef(const TOptional<FOptionalConstRefParameterStruct>&in Payload)
	{
	}
}
/** @end */

/**
 * @begin optional-delegate-parameter-rejected
 * @summary TOptional of a USTRUCT is not a valid delegate parameter, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalDelegateParameterStruct
{
	UPROPERTY()
	int Value = 0;
}

// The isolated failing delegate: TOptional struct parameters are invalid.
delegate void FOptionalStructSignal(TOptional<FOptionalDelegateParameterStruct> Payload);

UCLASS()
class ACoverageStructOptionalDelegateParameterActor : AActor
{
	UPROPERTY()
	FOptionalStructSignal Signal;
}
/** @end */

/**
 * @begin optional-event-parameter-rejected
 * @summary TOptional of a USTRUCT is not a valid multicast event parameter, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalEventParameterStruct
{
	UPROPERTY()
	int Value = 0;
}

// The isolated failing event: TOptional struct parameters are invalid.
event void FOptionalStructEvent(TOptional<FOptionalEventParameterStruct> Payload);

UCLASS()
class ACoverageStructOptionalEventParameterActor : AActor
{
	UPROPERTY()
	FOptionalStructEvent Signal;
}
/** @end */

/**
 * @begin optional-inout-u-function-parameter-rejected
 * @summary An inout TOptional of a USTRUCT is not a valid UFUNCTION parameter, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalInoutParameterStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalInoutParameterActor : AActor
{
	// The isolated failing UFUNCTION: inout TOptional struct parameters are invalid.
	UFUNCTION(BlueprintCallable)
	void MutateOptional(TOptional<FOptionalInoutParameterStruct>&inout Payload)
	{
	}
}
/** @end */

/**
 * @begin optional-map-of-struct-rejected
 * @summary TOptional of a TMap of USTRUCT is a nested container, so this program is rejected.
 * @topic Deferred
 */
USTRUCT(BlueprintType)
struct FOptionalMapPayloadStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalMapActor : AActor
{
	UPROPERTY()
	TOptional<TMap<int, FOptionalMapPayloadStruct>> Values;
}
/** @end */

/**
 * @begin optional-out-u-function-parameter-rejected
 * @summary An out TOptional of a USTRUCT is not a valid UFUNCTION parameter, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalOutParameterStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalOutParameterActor : AActor
{
	// The isolated failing UFUNCTION: out TOptional struct parameters are invalid.
	UFUNCTION(BlueprintCallable)
	void FillOptional(TOptional<FOptionalOutParameterStruct>&out Payload)
	{
	}
}
/** @end */

/**
 * @begin optional-set-of-struct-rejected
 * @summary TOptional of a TSet of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalSetPayloadStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalSetActor : AActor
{
	UPROPERTY()
	TOptional<TSet<FOptionalSetPayloadStruct>> Values;
}
/** @end */

/**
 * @begin optional-u-function-parameter-rejected
 * @summary TOptional of a USTRUCT is not a valid UFUNCTION parameter, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalParameterStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructOptionalParameterActor : AActor
{
	// The isolated failing UFUNCTION: TOptional struct parameters are invalid.
	UFUNCTION(BlueprintCallable)
	void AcceptOptional(TOptional<FOptionalParameterStruct> Payload)
	{
	}
}
/** @end */

/**
 * @begin property-bag-types-rejected
 * @summary Property-bag types on a USTRUCT remain unsupported, so this program is rejected. FInstancedPropertyBag and FPropertyBag must not compile as members.
 */
USTRUCT()
struct FPropertyBagBoundary
{
	FInstancedPropertyBag Foo;
	FPropertyBag Bar;
}
/** @end */

/**
 * @begin serialize-method-rejected
 * @summary A USTRUCT Serialize method is not a script-side surface, so this program is rejected.
 */
USTRUCT()
struct FSerializeBoundary
{
	// The isolated failing method: USTRUCT Serialize is not a script API.
	void Serialize(FArchive&inout Ar)
	{
	}
}
/** @end */

/**
 * @begin set-element-with-non-uint32-hash-rejected
 * @summary A USTRUCT TSet element whose Hash returns int rather than uint32 is rejected.
 */
USTRUCT(BlueprintType)
struct FBadHashStructElement
{
	UPROPERTY()
	int Value = 0;

	// Compare two elements by Value.
	bool opEquals(const FBadHashStructElement&in Other) const
	{
		return Value == Other.Value;
	}

	// The isolated failing Hash: int is not a uint32 hash function.
	int Hash() const
	{
		return Value;
	}
}

UCLASS()
class ACoverageStructBadHashSetActor : AActor
{
	UPROPERTY()
	TSet<FBadHashStructElement> Values;
}
/** @end */

/**
 * @begin set-of-arrays-rejected
 * @summary TSet of TArray of USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FNestedSetArrayStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructSetOfArraysActor : AActor
{
	UPROPERTY()
	TSet<TArray<FNestedSetArrayStruct>> Groups;
}
/** @end */

/**
 * @begin set-of-optional-struct-rejected
 * @summary TSet of TOptional USTRUCT is a nested container, so this program is rejected.
 */
USTRUCT(BlueprintType)
struct FOptionalSetElementStruct
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructSetOfOptionalActor : AActor
{
	UPROPERTY()
	TSet<TOptional<FOptionalSetElementStruct>> Values;
}
/** @end */

/**
 * @begin static-member-rejected
 * @summary A static field on a USTRUCT is not a script-side surface, so this program is rejected.
 */
USTRUCT()
struct FStaticMemberBoundary
{
	static int Value;
}
/** @end */

/**
 * @begin unhashable-map-key-rejected
 * @summary A USTRUCT used as a TMap key without Hash or opEquals is rejected.
 */
USTRUCT(BlueprintType)
struct FUnhashableStructKey
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructUnhashableMapKeyActor : AActor
{
	UPROPERTY()
	TMap<FUnhashableStructKey, int> Values;
}
/** @end */

/**
 * @begin unhashable-set-element-rejected
 * @summary A USTRUCT used as a TSet element without Hash or opEquals is rejected.
 */
USTRUCT(BlueprintType)
struct FUnhashableStructElement
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageStructUnhashableSetActor : AActor
{
	UPROPERTY()
	TSet<FUnhashableStructElement> Values;
}
/** @end */
