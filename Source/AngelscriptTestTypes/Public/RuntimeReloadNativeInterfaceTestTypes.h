#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RuntimeReloadNativeInterfaceTestTypes.generated.h"

// Shared native parent interface fixture used by both Editor (AngelscriptTest) and Game (AngelscriptGameTests) tiers.
UINTERFACE(BlueprintType)
class ANGELSCRIPTTESTTYPES_API UAngelscriptNativeParentInterface : public UInterface
{
	GENERATED_BODY()
};

class ANGELSCRIPTTESTTYPES_API IAngelscriptNativeParentInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	int32 GetNativeValue() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetNativeMarker(FName Marker);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void AdjustNativeValue(int32 Delta, UPARAM(ref) int32& Value);
};
