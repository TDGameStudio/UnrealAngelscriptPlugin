/**
 * @summary Migrated Gameplay GameplayMisc scenarios (4 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin event-rep-notify-executes-state-change
 * @summary A RepNotify path that applies replicated health and records the notify. C++ verifies TrackedHealth, RepNotifyCount, LastReplicatedHealth and bRepNotifyExecuted by path after ApplyReplicatedHealth(87), so those UPROPERTY.
 */
UCLASS()
class ACoverageEventRepNotifyActor : AActor
{
	UPROPERTY(ReplicatedUsing=OnRep_TrackedHealth)
	int TrackedHealth = 0;

	UPROPERTY()
	int RepNotifyCount = 0;

	UPROPERTY()
	int LastReplicatedHealth = 0;

	UPROPERTY()
	bool bRepNotifyExecuted = false;

	// Apply a replicated health value and invoke the RepNotify by hand.
	UFUNCTION()
	void ApplyReplicatedHealth(int NewHealth)
	{
		TrackedHealth = NewHealth;
		OnRep_TrackedHealth();
	}

	// Record that replicated health changed.
	UFUNCTION()
	void OnRep_TrackedHealth()
	{
		RepNotifyCount += 1;
		LastReplicatedHealth = TrackedHealth;
		bRepNotifyExecuted = true;
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (TrackedHealth != 0)
		{
			return false;
		}
		if (RepNotifyCount != 0)
		{
			return false;
		}
		if (LastReplicatedHealth != 0)
		{
			return false;
		}
		return bRepNotifyExecuted == false;
	}

	// Observe that applying 87 records the notify once.
	UFUNCTION()
	bool Apply87()
	{
		ApplyReplicatedHealth(87);

		if (TrackedHealth != 87)
		{
			return false;
		}
		if (RepNotifyCount != 1)
		{
			return false;
		}
		if (LastReplicatedHealth != 87)
		{
			return false;
		}
		return bRepNotifyExecuted == true;
	}

	// Observe that applying 0 is the zero-health boundary and still notifies.
	UFUNCTION()
	bool ZeroBoundary()
	{
		ApplyReplicatedHealth(0);

		if (TrackedHealth != 0)
		{
			return false;
		}
		if (RepNotifyCount != 1)
		{
			return false;
		}
		if (LastReplicatedHealth != 0)
		{
			return false;
		}
		return bRepNotifyExecuted == true;
	}
}
/** @end */

/**
 * @begin null-and-invalid-callback-guards
 * @summary Two scan-receiver classes: one exposes OnScanComplete, the other exposes a different function that is not the scan callback. C++ compiles both then exercises valid versus missing callback names, so the UCLASS, UFUNCTION.
 */
UCLASS()
class UAssetManagerValidScanReceiver : UObject
{
	UPROPERTY()
	int CallbackCount;

	// Increment CallbackCount as the valid scan callback.
	UFUNCTION()
	void OnScanComplete()
	{
		CallbackCount += 1;
	}

	// Observe that an untouched valid receiver starts at zero.
	UFUNCTION()
	bool DefaultZero()
	{
		return CallbackCount == 0;
	}

	// Observe that calling OnScanComplete increments the count.
	UFUNCTION()
	bool OnScanCompleteIncrements()
	{
		OnScanComplete();
		return CallbackCount == 1;
	}
}

UCLASS()
class UAssetManagerMissingScanReceiver : UObject
{
	UPROPERTY()
	int CallbackCount;

	// Increment CallbackCount from a function that is not the scan callback.
	UFUNCTION()
	void DifferentFunction()
	{
		CallbackCount += 1;
	}

	// Observe that an untouched missing-callback receiver starts at zero.
	UFUNCTION()
	bool DefaultZero()
	{
		return CallbackCount == 0;
	}

	// Observe that calling DifferentFunction directly still increments the count.
	UFUNCTION()
	bool DifferentFunctionDirectCall()
	{
		DifferentFunction();
		return CallbackCount == 1;
	}
}
/** @end */

/**
 * @begin c-var-safe-access-and-existing-variable
 * @summary Reusing an existing native console variable versus registering a generated fallback. C++ substitutes unique names for the arguments, so the entry names ReadExisting, UpdateExisting and SafeFallback are part of the.
 * @topic Deferred
 */
namespace CVarTest
{
	// Read an existing native console variable through FConsoleVariable.
	UFUNCTION()
	int ReadExisting(const FString&in ExistingName)
	{
		FConsoleVariable Var(ExistingName, 99, "Should reuse existing native variable");
		return Var.GetInt();
	}

	// Write 21 onto an existing native console variable and read it back.
	UFUNCTION()
	int UpdateExisting(const FString&in ExistingName)
	{
		FConsoleVariable Var(ExistingName, 99, "Should reuse existing native variable");
		Var.SetInt(21);
		return Var.GetInt();
	}

	// Register a generated fallback CVar, check its default, then write 456.
	UFUNCTION()
	int SafeFallback(const FString&in Missing)
	{
		FConsoleVariable MissingVar(Missing, 123, "Generated fallback");
		if (MissingVar.GetInt() != 123)
		{
			return 0;
		}
		MissingVar.SetInt(456);
		return MissingVar.GetInt() == 456 ? 1 : 0;
	}

	// Observe that reuse, update and fallback all match the oracle.
	UFUNCTION()
	bool SafeAccessNominal(const FString&in ExistingName, const FString&in GeneratedName)
	{
		if (ExistingName.Len() == 0)
		{
			throw("TS-GAME-0003 setup: required ExistingName is empty");
		}
		if (ReadExisting(ExistingName) != 7)
		{
			return false;
		}
		if (UpdateExisting(ExistingName) != 21)
		{
			return false;
		}
		return SafeFallback(GeneratedName) == 1;
	}

	// Observe that an empty generated name still registers the fallback.
	UFUNCTION()
	bool EmptyGeneratedFallback()
	{
		return SafeFallback("") == 1;
	}
}
/** @end */

/**
 * @begin script-compiles-dynamic-material-api
 * @summary A dynamic material actor that creates a UMaterialInstanceDynamic on its mesh and writes Opacity and Color. C++ compiles the class and verifies Mesh and DynamicMaterial by path, so those UPROPERTY names are part of the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class AFunctionalDynamicMaterialActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UStaticMeshComponent Mesh;

	UPROPERTY()
	UMaterialInstanceDynamic DynamicMaterial;

	// WorldStory: BeginPlay creates a dynamic material instance and writes Opacity and Color.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DynamicMaterial = Mesh.CreateDynamicMaterialInstance(0);
		if (DynamicMaterial != nullptr)
		{
			DynamicMaterial.SetScalarParameterValue(n"Opacity", 0.5);
			DynamicMaterial.SetVectorParameterValue(n"Color", FLinearColor(1.0, 0.5, 0.0, 1.0));
		}
	}

	// Observe that an untouched actor holds a null dynamic material.
	UFUNCTION()
	bool DefaultNull()
	{
		return DynamicMaterial == nullptr;
	}

	// Observe that a missing mesh still leaves the dynamic material null before BeginPlay.
	UFUNCTION()
	bool NullMeshBoundary()
	{
		if (Mesh == nullptr)
		{
			return DynamicMaterial == nullptr;
		}
		return DynamicMaterial == nullptr;
	}
}
/** @end */
