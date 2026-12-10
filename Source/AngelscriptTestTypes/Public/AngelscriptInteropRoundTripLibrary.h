#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/Interface.h"
#include "UObject/Object.h"

#include "AngelscriptInteropRoundTripLibrary.generated.h"

USTRUCT(BlueprintType)
struct ANGELSCRIPTTESTTYPES_API FAngelscriptInteropSubPayload
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 Code = 0;

	UPROPERTY(BlueprintReadWrite)
	FString Note;
};

USTRUCT(BlueprintType)
struct ANGELSCRIPTTESTTYPES_API FAngelscriptInteropPayload
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 Id = 0;

	UPROPERTY(BlueprintReadWrite)
	FString Label;

	UPROPERTY(BlueprintReadWrite)
	TArray<int32> Scores;

	UPROPERTY(BlueprintReadWrite)
	TMap<FName, float> Weights;

	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UObject> RefObj = nullptr;

	UPROPERTY(BlueprintReadWrite)
	FAngelscriptInteropSubPayload Sub;
};

DECLARE_DYNAMIC_DELEGATE_TwoParams(FAngelscriptInteropCombineDelegate, int32, A, int32, B);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAngelscriptInteropNotifyDelegate, int32, Code, const FString&, Tag);

/**
 * Host object exposing dynamic single-cast and multicast delegates for C++ <-> Angelscript round-trip probes
 */
UCLASS(BlueprintType)
class ANGELSCRIPTTESTTYPES_API UAngelscriptInteropDelegateHost : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FAngelscriptInteropNotifyDelegate OnNotify;

	UPROPERTY(BlueprintReadWrite)
	FAngelscriptInteropCombineDelegate CombineCallback;

	UFUNCTION(BlueprintCallable)
	bool InvokeCombine(FAngelscriptInteropCombineDelegate Callback, int32 A, int32 B);

	UFUNCTION(BlueprintCallable)
	void AddNotifyListener(UObject* Target, FName FunctionName);

	UFUNCTION(BlueprintCallable)
	void ClearNotifyListeners();

	UFUNCTION(BlueprintCallable)
	void BroadcastNotify(int32 Code, const FString& Tag);
};

UINTERFACE(Blueprintable, BlueprintType)
class ANGELSCRIPTTESTTYPES_API UAngelscriptInteropProbeInterface : public UInterface
{
	GENERATED_BODY()
};

class ANGELSCRIPTTESTTYPES_API IAngelscriptInteropProbeInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	int32 ComputeProbeScore(int32 Seed) const;
};

/**
 * Native base class implementing IAngelscriptInteropProbeInterface and exposing Blueprint events for script overrides
 */
UCLASS(Blueprintable, BlueprintType)
class ANGELSCRIPTTESTTYPES_API UAngelscriptInteropProbeBase
	: public UObject
	, public IAngelscriptInteropProbeInterface
{
	GENERATED_BODY()

public:
	virtual int32 ComputeProbeScore_Implementation(int32 Seed) const override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	int32 TransformValue(int32 Input);
	virtual int32 TransformValue_Implementation(int32 Input);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	FString FormatSummary(int32 Value);
};

/**
 * Static C++ <-> Angelscript round-trip probes for nested UStructs, GC survival, interfaces, and Blueprint events
 */
UCLASS()
class ANGELSCRIPTTESTTYPES_API UAngelscriptInteropRoundTripLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static FAngelscriptInteropPayload EchoPayload(const FAngelscriptInteropPayload& InPayload);

	UFUNCTION(BlueprintCallable)
	static void MutatePayload(UPARAM(ref) FAngelscriptInteropPayload& InOutPayload, int32 DeltaId, const FString& Suffix);

	/** Runs garbage collection and returns true if Payload.RefObj remains valid and Payload.Scores is non-empty */
	UFUNCTION(BlueprintCallable)
	static bool VerifyPayloadAfterGC(const FAngelscriptInteropPayload& Payload);

	UFUNCTION(BlueprintCallable)
	static int32 CallProbeInterface(UObject* Target, int32 Seed);

	UFUNCTION(BlueprintCallable)
	static int32 CallProbeBaseTransform(UAngelscriptInteropProbeBase* Target, int32 Input);

	UFUNCTION(BlueprintCallable)
	static FString CallProbeBaseFormat(UAngelscriptInteropProbeBase* Target, int32 Value);
};
