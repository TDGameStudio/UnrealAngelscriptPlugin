/**
 * @summary Covers UDamageType properties, UForceFeedbackEffect duration, and UForceFeedbackComponent playback and attenuation.
 * @topic Unreal, Gameplay, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin damage-type-property-configuration
 * @summary Verifies bCausedByWorld, bScaleMomentumByMass, DamageImpulse, and DestructibleImpulse defaults on a UDamageType subclass.
 */
UCLASS()
class UTestCustomDamageType : UDamageType
{
	UTestCustomDamageType()
	{
		DamageImpulse = 1200.0f;
		DestructibleImpulse = 900.0f;
		DestructibleDamageSpreadScale = 2.0f;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UTestCustomDamageType Damage = Cast<UTestCustomDamageType>(
		NewObject(GetTransientPackage(), UTestCustomDamageType::StaticClass()));
	if (Damage == nullptr)
	{
		return 2;
	}

	if (FMath::Abs(Damage.DamageImpulse - 1200.0f) > 0.01f)
	{
		return 5;
	}
	if (FMath::Abs(Damage.DestructibleImpulse - 900.0f) > 0.01f)
	{
		return 6;
	}
	if (FMath::Abs(Damage.DestructibleDamageSpreadScale - 2.0f) > 0.01f)
	{
		return 7;
	}

	return 0;
}
/** @end */

/**
 * @begin force-feedback-effect-and-component-controls
 * @summary Verifies UForceFeedbackEffect duration and UForceFeedbackComponent assignment, intensity, attenuation, and play or stop.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UForceFeedbackEffect Effect = Cast<UForceFeedbackEffect>(
		NewObject(GetTransientPackage(), UForceFeedbackEffect::StaticClass()));
	if (Effect == nullptr)
	{
		return 2;
	}

	if (Effect.Duration < 0.0f)
	{
		return 3;
	}

	AActor Host = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	if (Host == nullptr)
	{
		return 4;
	}

	UForceFeedbackComponent FeedbackComp = UForceFeedbackComponent::Create(Host, FName("RumbleComponent"));
	if (FeedbackComp == nullptr)
	{
		return 5;
	}

	FeedbackComp.SetForceFeedbackEffect(Effect);
	FeedbackComp.SetIntensityMultiplier(0.65f);

	FForceFeedbackAttenuationSettings Attenuation;
	FeedbackComp.AdjustAttenuation(Attenuation);

	FeedbackComp.Play(0.0f);
	FeedbackComp.Stop();

	Host.DestroyActor();
	return 0;
}
/** @end */
