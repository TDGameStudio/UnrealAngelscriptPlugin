#pragma once

#include "CoreMinimal.h"
#include "RuntimeFunctionLibraryContractTestTypes.generated.h"

UCLASS(meta = (NotInAngelscript, ScriptMixin = "FVector"))
class URuntimeFuncLibMissingReceiverFixture : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static double MissingReceiver()
	{
		return 0.0;
	}
};

UCLASS(meta = (NotInAngelscript, ScriptMixin = "FDoesNotExist"))
class URuntimeFuncLibUnresolvedReceiverFixture : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static double UnresolvedReceiver(const FVector& Value)
	{
		return Value.X;
	}
};

UCLASS(meta = (NotInAngelscript, ScriptMixin = "FRotator"))
class URuntimeFuncLibIncompatibleReceiverFixture : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static double IncompatibleReceiver(const FVector& Value)
	{
		return Value.X;
	}
};

UCLASS(meta = (NotInAngelscript, ScriptMixin = "FRotator FVector"))
class URuntimeFuncLibMultiTargetFixture : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	static double MatchingReceiver(const FVector& Value)
	{
		return Value.X;
	}
};
