USTRUCT()
struct FDamageMitigationRow
{
	FString CaseName;
	int BaseDamage = 0;
	int Armor = 0;
	int ExpectedDamage = 0;
}

FDamageMitigationRow MakeDamageRow(
	const FString& CaseName,
	int BaseDamage,
	int Armor,
	int ExpectedDamage)
{
	FDamageMitigationRow Row;
	Row.CaseName = CaseName;
	Row.BaseDamage = BaseDamage;
	Row.Armor = Armor;
	Row.ExpectedDamage = ExpectedDamage;
	return Row;
}

UCLASS()
class AComplexIOTickProbeActor : AActor
{
	UPROPERTY()
	int TickCount = 0;

	UPROPERTY()
	float AccumulatedDelta = 0.0f;

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
		AccumulatedDelta += DeltaSeconds;
	}
}

class UComplexIOAndDataDrivenSuite : UAngelscriptTestSuite
{
	AComplexIOTickProbeActor ProbeActor;
	int TargetTicks = 0;

	int ComputeMitigatedDamage(int BaseDamage, int Armor)
	{
		int Result = BaseDamage - Armor;
		return Result > 0 ? Result : 0;
	}

	void Helper_InvalidDamageInput()
	{
		Throw("NegativeDamageNotAllowed");
	}

	bool IsProbeAtTargetTicks()
	{
		if (ProbeActor != nullptr)
		{
			FAngelscriptTest::TickActor(ProbeActor, 0.016f, 1);
		}
		return ProbeActor != nullptr && ProbeActor.TickCount >= TargetTicks;
	}

	void Test_DataDrivenStructTableWithContextStack()
	{
		TArray<FString> CaseNames;
		TArray<int32> BaseDamages;
		TArray<int32> Armors;
		TArray<int32> ExpectedDamages;

		CaseNames.Add("UnarmoredHit");
		BaseDamages.Add(50);
		Armors.Add(0);
		ExpectedDamages.Add(50);

		CaseNames.Add("PartialMitigation");
		BaseDamages.Add(50);
		Armors.Add(15);
		ExpectedDamages.Add(35);

		CaseNames.Add("ClampedAtZero");
		BaseDamages.Add(20);
		Armors.Add(40);
		ExpectedDamages.Add(0);

		for (int32 Index = 0; Index < CaseNames.Num(); ++Index)
		{
			PushContext("row=" + Index + "(" + CaseNames[Index] + ")");

			PushContext("field=ExpectedDamage");
			int Actual = ComputeMitigatedDamage(BaseDamages[Index], Armors[Index]);
			AssertEquals(ExpectedDamages[Index], Actual, "Mitigated damage matches table");
			PopContext();

			PopContext();
		}
	}

	void Test_AssertThrowsWithinContext()
	{
		PushContext("case=InvalidDamage");
		AssertThrows(FName("Helper_InvalidDamageInput"), "NegativeDamageNotAllowed");
		PopContext();
	}

	void Test_LogCaptureMatchesExpectedOutput()
	{
		BeginLogCapture();
		Log("ComplexIO_PipelineStage:Ready");
		AssertLogContains("ComplexIO_PipelineStage:Ready", "Expected pipeline ready log");
		EndLogCapture();
	}

	void Test_TickFramesAndWaitUntilWithTestWorld()
	{
		FAngelscriptTest::CreateTestWorld();
		AActor Spawned = FAngelscriptTest::SpawnActor(AComplexIOTickProbeActor::StaticClass());
		ProbeActor = Cast<AComplexIOTickProbeActor>(Spawned);
		AssertNotNull(ProbeActor, "Probe actor spawned");
		FAngelscriptTest::BeginPlay(ProbeActor);

		TickFrames(2, 0.016f);
		FAngelscriptTest::TickActor(ProbeActor, 0.016f, 2);
		AssertEquals(2, ProbeActor.TickCount, "TickFrames and TickActor advanced by 2 frames");

		TargetTicks = 5;
		WaitUntil(FName("IsProbeAtTargetTicks"), 10, 0.016f, "Probe actor should reach 5 ticks");
		AssertEquals(5, ProbeActor.TickCount, "WaitUntil stopped immediately upon reaching target");
	}
}
