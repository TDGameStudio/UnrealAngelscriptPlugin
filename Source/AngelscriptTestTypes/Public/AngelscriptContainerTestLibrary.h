#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Templates/SubclassOf.h"
#include "UObject/Object.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/WeakObjectPtr.h"

#include "AngelscriptContainerTestLibrary.generated.h"

/**
 * Static round-trip helpers for testing Angelscript <-> C++ container and pointer marshaling
 */
UCLASS()
class ANGELSCRIPTTESTTYPES_API UAngelscriptContainerTestLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static TArray<int32> EchoIntArray(const TArray<int32>& Values);

	UFUNCTION(BlueprintCallable)
	static void FillIntArray(TArray<int32>& OutValues, int32 Count);

	UFUNCTION(BlueprintCallable)
	static void AppendIntArray(UPARAM(ref) TArray<int32>& InOutValues, int32 Value);

	UFUNCTION(BlueprintCallable)
	static int32 SumIntArray(const TArray<int32>& Values);

	UFUNCTION(BlueprintCallable)
	static TArray<FString> EchoStringArray(const TArray<FString>& Values);

	UFUNCTION(BlueprintCallable)
	static void AppendStringArray(UPARAM(ref) TArray<FString>& InOutValues, const FString& Value);

	UFUNCTION(BlueprintCallable)
	static TArray<FLinearColor> EchoColorArray(const TArray<FLinearColor>& Values);

	UFUNCTION(BlueprintCallable)
	static void FillColorArray(TArray<FLinearColor>& OutValues, int32 Count);

	UFUNCTION(BlueprintCallable)
	static FLinearColor SumColorArray(const TArray<FLinearColor>& Values);

	UFUNCTION(BlueprintCallable)
	static TArray<FRotator> EchoRotatorArray(const TArray<FRotator>& Values);

	UFUNCTION(BlueprintCallable)
	static void FillRotatorArray(TArray<FRotator>& OutValues, int32 Count);

	UFUNCTION(BlueprintCallable)
	static TArray<FTransform> EchoTransformArray(const TArray<FTransform>& Values);

	UFUNCTION(BlueprintCallable)
	static void FillTransformArray(TArray<FTransform>& OutValues, int32 Count);

	UFUNCTION(BlueprintCallable)
	static TArray<UObject*> EchoObjectArray(const TArray<UObject*>& Values);

	UFUNCTION(BlueprintCallable)
	static void AppendObjectArray(UPARAM(ref) TArray<UObject*>& InOutValues, UObject* Value);

	UFUNCTION(BlueprintCallable)
	static TMap<int32, FString> EchoIntStringMap(const TMap<int32, FString>& Values);

	UFUNCTION(BlueprintCallable)
	static void InsertIntStringMap(UPARAM(ref) TMap<int32, FString>& InOutValues, int32 Key, const FString& Value);

	UFUNCTION(BlueprintCallable)
	static void FillIntStringMap(TMap<int32, FString>& OutValues, int32 Count);

	UFUNCTION(BlueprintCallable)
	static TMap<FName, int32> EchoNameIntMap(const TMap<FName, int32>& Values);

	UFUNCTION(BlueprintCallable)
	static int32 SumNameIntMap(const TMap<FName, int32>& Values);

	UFUNCTION(BlueprintCallable)
	static TSet<int32> EchoIntSet(const TSet<int32>& Values);

	UFUNCTION(BlueprintCallable)
	static void InsertIntSet(UPARAM(ref) TSet<int32>& InOutValues, int32 Value);

	UFUNCTION(BlueprintCallable)
	static void FillIntSet(TSet<int32>& OutValues, int32 Count);

	UFUNCTION(BlueprintCallable)
	static TSet<FString> EchoStringSet(const TSet<FString>& Values);

	UFUNCTION(BlueprintCallable)
	static void InsertStringSet(UPARAM(ref) TSet<FString>& InOutValues, const FString& Value);

	UFUNCTION(BlueprintCallable)
	static UObject* EchoObjectPtr(UObject* Value);

	UFUNCTION(BlueprintCallable)
	static TSoftObjectPtr<UObject> EchoSoftObjectPtr(const TSoftObjectPtr<UObject>& Value);

	// TWeakObjectPtr is not supported as a Blueprint parameter by UHT; expose via ScriptCallable instead
	UFUNCTION(meta = (ScriptCallable))
	static TWeakObjectPtr<UObject> EchoWeakObjectPtr(const TWeakObjectPtr<UObject>& Value);

	UFUNCTION(BlueprintCallable)
	static TSubclassOf<UObject> EchoSubclassOf(TSubclassOf<UObject> Value);

	UFUNCTION(BlueprintCallable)
	static FSoftObjectPath EchoSoftObjectPath(const FSoftObjectPath& Value);
};
