#pragma once
#include "GameFramework/Actor.h"
#include "AngelscriptActorLibrary.generated.h"

// Hybrid library: only function shapes that UE-native AActor BlueprintCallable API does NOT cover
// survive here. FQuat rotation overloads live in Binds/Bind_AActor.cpp so they bind without ScriptName.

UCLASS(meta = (ScriptMixin = "AActor"))
class ANGELSCRIPTRUNTIME_API UAngelscriptActorLibrary : public UObject
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Meta = (ScriptTrivial))
	static void SetActorQuat(AActor* Actor, const FQuat& NewRotation);

	UFUNCTION(BlueprintCallable)
	static void SetbRunConstructionScriptOnDrag(AActor* Actor, bool Value);

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable)
	static void RerunConstructionScripts(AActor* Actor);
#endif

	/** Find all Actors which are attached directly to a component in this actor */
	UFUNCTION(BlueprintCallable, Meta = (ScriptTrivial, NotAngelscriptProperty))
	static TArray<AActor*> GetAttachedActors(const AActor* Actor, bool bRecursivelyIncludeAttachedActors = false);

	/** Find all Actors of a particular class which are attached directly to a component in this actor */
	UFUNCTION(BlueprintCallable, Meta = (ScriptTrivial, DeterminesOutputType = "ActorClass", NotAngelscriptProperty))
	static TArray<AActor*> GetAttachedActorsOfClass(const AActor* Actor, const TSubclassOf<AActor> ActorClass, bool bRecursivelyIncludeAttachedActors = false);
};
