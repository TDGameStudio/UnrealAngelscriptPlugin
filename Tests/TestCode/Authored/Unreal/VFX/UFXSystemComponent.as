/**
 * @summary UFXSystemComponent activation, immediate deactivation, parameter setters, and lifecycle flags.
 * @topic Unreal, VFX, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin fx-system-activation-and-deactivate-immediate
 * @summary Activating, deactivating, and calling DeactivateImmediate on a UFXSystemComponent subclass transition active state safely.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	if (Host == nullptr)
	{
		return 1;
	}

	UParticleSystemComponent ParticleComp = UParticleSystemComponent::Create(Host, FName("TestParticleFX"));
	if (ParticleComp == nullptr)
	{
		return 2;
	}

	UFXSystemComponent FxBase = ParticleComp;
	if (FxBase == nullptr)
	{
		return 3;
	}

	FxBase.Activate(true);
	FxBase.Deactivate();
	FxBase.DeactivateImmediate();

	if (FxBase.IsActive())
	{
		return 4;
	}

	if (FxBase.GetFXSystemAsset() != nullptr)
	{
		return 5;
	}

	return 0;
}
/** @end */

/**
 * @begin fx-system-parameters-and-auto-destroy-flags
 * @summary Setting typed FX parameters, recycling and reset flags, and auto-manage attachment succeeds on a UFXSystemComponent subclass.
 */
int VerifyGroup(UWorld World)
{
	AActor Host = SpawnActor(AActor::StaticClass());
	AActor ParamActor = SpawnActor(AActor::StaticClass());
	if (Host == nullptr || ParamActor == nullptr)
	{
		return 1;
	}

	UParticleSystemComponent ParticleComp = UParticleSystemComponent::Create(Host, FName("TestParticleParams"));
	if (ParticleComp == nullptr)
	{
		return 2;
	}

	ParticleComp.SetbAllowRecycling(true);
	if (!ParticleComp.GetbAllowRecycling())
	{
		return 3;
	}

	ParticleComp.SetbResetOnDetach(true);
	if (!ParticleComp.GetbResetOnDetach())
	{
		return 4;
	}

	ParticleComp.SetbAutoActivate(false);
	if (ParticleComp.GetbAutoActivate())
	{
		return 5;
	}

	UFXSystemComponent FxBase = ParticleComp;
	FxBase.SetBoolParameter(FName("EmitSparks"), true);
	FxBase.SetIntParameter(FName("BurstCount"), 12);
	FxBase.SetFloatParameter(FName("SpawnRate"), 24.5f);
	FxBase.SetVectorParameter(FName("WindVelocity"), FVector(10.0, 20.0, 30.0));
	FxBase.SetColorParameter(FName("FlameColor"), FLinearColor(1.0f, 0.4f, 0.1f, 1.0f));
	FxBase.SetActorParameter(FName("TargetActor"), ParamActor);

	FxBase.SetUseAutoManageAttachment(true);
	if (!ParticleComp.GetbAutoManageAttachment())
	{
		return 6;
	}

	FxBase.SetUseAutoManageAttachment(false);
	if (ParticleComp.GetbAutoManageAttachment())
	{
		return 7;
	}

	if (ParticleComp.GetOwner() != Host)
	{
		return 8;
	}

	return 0;
}
/** @end */
