#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RuntimeReloadNativeInterfaceTestTypes.generated.h"

// Original parent declaration retained from Legacy/Shared; the legacy corpus stays dormant.
UINTERFACE(BlueprintType)
class ANGELSCRIPTTEST_API UAngelscriptNativeParentInterface : public UInterface
{
	GENERATED_BODY()
};

class ANGELSCRIPTTEST_API IAngelscriptNativeParentInterface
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
