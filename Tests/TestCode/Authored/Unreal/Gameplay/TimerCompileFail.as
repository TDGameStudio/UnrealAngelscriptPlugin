/**
 * @summary Migrated Gameplay TimerCompileFail scenarios (6 cases).
 * @topic Unreal, Gameplay, GameHost, CompileFail
 */

/**
 * @begin latent-movement-functions-remain-compile-boundaries
 * @summary Latent MoveComponentTo and RotatorTo stay compile boundaries until deterministic latent advance exists. C++ compiles this as the module ASCoverageTimer_LatentMovementUnsupported and expects diagnostics naming both.
 */
UCLASS()
class ACoverageTimerLatentMovementBoundaryActor : AActor
{
	/*
	 * The isolated failing program: MoveComponentTo and RotatorTo have no
	 * script-facing latent signatures.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MoveComponentTo(nullptr, FVector::ZeroVector, FRotator::ZeroRotator, false, false, 0.25f, false, EMoveComponentAction::Move);
		RotatorTo(FRotator::ZeroRotator, FRotator(0.0f, 90.0f, 0.0f), 0.25f, 0.0f);
	}
}
/** @end */

/**
 * @begin system-delay
 * @summary SystemLibrary::Delay is a latent UFUNCTION whose bound signature requires FLatentActionInfo, so a duration-only call is rejected. C++ compiles this as the module ASCoverageTimer_SystemDelay and expects the diagnostic to.
 */
UCLASS()
class ACoverageTimerSystemDelayActor : AActor
{
	// The isolated failing program: Delay has no duration-only signature.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SystemLibrary::Delay(0.5f);
	}
}
/** @end */

/**
 * @begin system-delay-compiles-without-deterministic-latent-advance
 * @summary The latent SystemLibrary::Delay overload still requires FLatentActionInfo and cannot complete synchronously. C++ compiles this as the module ASCoverageTimer_SystemDelayBoundary and expects the diagnostic to name Delay.
 */
UCLASS()
class ACoverageTimerSystemDelayBoundaryActor : AActor
{
	// The isolated failing program: Delay cannot be called with only a duration.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		SystemLibrary::Delay(0.25f);
	}
}
/** @end */

/**
 * @begin timer-first-delay
 * @summary The native SetTimer first-delay overload is unbound, so this program is rejected. C++ compiles this as the module ASCoverageTimer_FirstDelayUnsupported and expects the diagnostic to name SetTimer.
 */
UCLASS()
class ACoverageTimerFirstDelayActor : AActor
{
	FTimerHandle FirstDelayHandle;

	// Named callback the unbound first-delay SetTimer overload would fire into.
	UFUNCTION()
	void FirstDelayCallback()
	{
	}

	// The isolated failing program: SetTimer has no first-delay overload.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FirstDelayHandle = System::SetTimer(this, n"FirstDelayCallback", 1.0f, true, 2.0f);
	}
}
/** @end */

/**
 * @begin timer-lambda-capture
 * @summary Captured lambda FTimerDelegate is an unsupported System::SetTimer boundary, so this program is rejected. C++ compiles this as the module ASCoverageTimer_LambdaCaptureUnsupported and expects the diagnostic to name.
 */
UCLASS()
class ACoverageTimerLambdaCaptureActor : AActor
{
	FTimerHandle LambdaHandle1;
	FTimerHandle LambdaHandle2;

	/*
	 * The isolated failing program: captured lambda FTimerDelegate overloads are
	 * not bound on System::SetTimer.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerLambdaCapture: Testing lambda callbacks with captured variables");

		int LocalValue = 42;
		FString LocalMessage = "Hello from lambda";

		// Isolated failing lambda: first captured-locals timer delegate.
		System::SetTimer(FTimerDelegate(this, function()
		{
			Print("Lambda timer callback executed");
			Print("Captured LocalValue: " + LocalValue);
			Print("Captured LocalMessage: " + LocalMessage);
		}), 0.1f, false);

		int Value1 = 100;
		int Value2 = 200;

		// Isolated failing lambda: second captured-int timer delegate.
		LambdaHandle1 = System::SetTimer(FTimerDelegate(this, function()
		{
			Print("Lambda1 with captured value: " + Value1);
		}), 0.2f, false);

		// Isolated failing lambda: third captured-int timer delegate.
		LambdaHandle2 = System::SetTimer(FTimerDelegate(this, function()
		{
			Print("Lambda2 with captured value: " + Value2);
		}), 0.3f, false);
	}
}
/** @end */

/**
 * @begin timer-with-parameters
 * @summary SetTimer by function name rejects callbacks that require parameters, so this program is rejected. C++ compiles this as the module ASCoverageTimer_WithParametersUnsupported and expects the diagnostic to name SetTimer.
 */
UCLASS()
class ACoverageTimerWithParametersActor : AActor
{
	FTimerHandle ParameterHandle;

	// Named callback that requires parameters, which SetTimer by name rejects.
	UFUNCTION()
	void ParameterCallback(int Value, FString Message)
	{
	}

	// The isolated failing program: SetTimer cannot bind a parameterized callback.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ParameterHandle = System::SetTimer(this, n"ParameterCallback", 0.1f, false, 42, "payload");
	}
}
/** @end */
