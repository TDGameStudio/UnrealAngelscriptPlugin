UCLASS()
class ASuiteTickProbeActor : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	UPROPERTY()
	int TickCount = 0;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
	}

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}
}

class UWorldAndCommandsSmokeSuite : UAngelscriptTestSuite
{
	int CommandStep = 0;

	void StepOne()
	{
		CommandStep = 1;
	}

	void StepTwo()
	{
		AssertEquals(1, CommandStep, "StepOne ran before StepTwo");
		CommandStep = 2;
	}

	bool IsCommandDone()
	{
		return CommandStep == 2;
	}

	void Test_CreateTestWorldSpawnAndTick()
	{
		FAngelscriptTest::CreateTestWorld();
		UWorld World = FAngelscriptTest::GetTestWorld();
		AssertNotNull(World, "Isolated test world created");

		AActor Spawned = FAngelscriptTest::SpawnActor(ASuiteTickProbeActor::StaticClass());
		AssertNotNull(Spawned, "Probe actor spawned");

		ASuiteTickProbeActor Probe = Cast<ASuiteTickProbeActor>(Spawned);
		AssertNotNull(Probe, "Cast to probe actor");
		FAngelscriptTest::BeginPlay(Probe);
		AssertEquals(1, Probe.BeginPlayCount, "BeginPlay fired once");

		FAngelscriptTest::TickActor(Probe, 0.016f, 3);
		AssertEquals(3, Probe.TickCount, "Actor ticked 3 times");
	}

	void Test_FluentCommandChain()
	{
		CommandStep = 0;
		FAngelscriptTest::Commands()
			.Do(FName("StepOne"))
			.Then(FName("StepTwo"))
			.Until(FName("IsCommandDone"), 1.0f);
	}
}
