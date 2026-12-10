/**
 * @summary Nested UStruct marshaling and garbage collection survival probes across C++ and AngelScript.
 * @topic Unreal, RoundTrip, GameTest
 */

/**
 * @begin NestedPayloadEcho
 * @summary EchoPayload round-trips nested UStruct fields, containers, and UObject references with copy independence.
 */
UCLASS()
class UInteropEchoTarget : UObject
{
	UPROPERTY()
	int32 Marker = 0;
}

bool NestedPayloadEcho()
{
	UInteropEchoTarget Target = Cast<UInteropEchoTarget>(NewObject(GetTransientPackage(), UInteropEchoTarget::StaticClass()));
	if (Target == nullptr)
	{
		return false;
	}
	Target.Marker = 77;

	FAngelscriptInteropPayload Payload;
	Payload.Id = 42;
	Payload.Label = "origin";
	Payload.Scores.Add(10);
	Payload.Scores.Add(20);
	Payload.Scores.Add(30);
	Payload.Weights.Add(FName("Alpha"), 1.5f);
	Payload.Weights.Add(FName("Beta"), 2.25f);
	Payload.RefObj = Target;
	Payload.Sub.Code = 9;
	Payload.Sub.Note = "nested";

	FAngelscriptInteropPayload Echoed = UAngelscriptInteropRoundTripLibrary::EchoPayload(Payload);
	if (Echoed.Id != 42 || Echoed.Label != "origin")
	{
		return false;
	}
	if (Echoed.Scores.Num() != 3 || Echoed.Scores[0] != 10 || Echoed.Scores[2] != 30)
	{
		return false;
	}
	if (Echoed.Weights.Num() != 2 || !Echoed.Weights.Contains(FName("Alpha")) || !Echoed.Weights.Contains(FName("Beta")))
	{
		return false;
	}
	if (Echoed.Weights[FName("Alpha")] != 1.5f || Echoed.Weights[FName("Beta")] != 2.25f)
	{
		return false;
	}
	if (Echoed.RefObj != Target || Echoed.Sub.Code != 9 || Echoed.Sub.Note != "nested")
	{
		return false;
	}

	Echoed.Id = 999;
	Echoed.Sub.Code = 111;
	Echoed.Scores.Add(40);
	return Payload.Id == 42 && Payload.Sub.Code == 9 && Payload.Scores.Num() == 3;
}
/** @end */

/**
 * @begin NestedPayloadMutateInOut
 * @summary MutatePayload updates scalar, string, array, and nested struct fields in place across the C++ boundary.
 */
bool NestedPayloadMutateInOut()
{
	FAngelscriptInteropPayload Payload;
	Payload.Id = 10;
	Payload.Label = "base";
	Payload.Scores.Add(1);
	Payload.Scores.Add(2);
	Payload.Sub.Code = 5;
	Payload.Sub.Note = "sub";

	UAngelscriptInteropRoundTripLibrary::MutatePayload(Payload, 7, "_mut");

	return Payload.Id == 17
		&& Payload.Label == "base_mut"
		&& Payload.Scores.Num() == 3
		&& Payload.Scores[2] == 7
		&& Payload.Sub.Code == 12
		&& Payload.Sub.Note == "sub_mut";
}
/** @end */

/**
 * @begin PayloadSurvivesGCWhenRooted
 * @summary A UStruct payload stored on a world-rooted Actor keeps its UObject reference valid across CollectGarbage.
 */
UCLASS()
class UInteropGCTarget : UObject
{
	UPROPERTY()
	int32 Token = 0;
}

UCLASS()
class UInteropGCPayloadHolder : UObject
{
	UPROPERTY()
	FAngelscriptInteropPayload HeldPayload;
}

bool PayloadSurvivesGCWhenRooted()
{
	UInteropGCPayloadHolder Holder = Cast<UInteropGCPayloadHolder>(NewObject(GetTransientPackage(), UInteropGCPayloadHolder::StaticClass()));
	if (Holder == nullptr)
	{
		return false;
	}
	Holder.AddToRoot();

	UInteropGCTarget Target = Cast<UInteropGCTarget>(NewObject(GetTransientPackage(), UInteropGCTarget::StaticClass()));
	if (Target == nullptr)
	{
		Holder.RemoveFromRoot();
		return false;
	}
	Target.Token = 123;

	Holder.HeldPayload.Id = 99;
	Holder.HeldPayload.Label = "gc";
	Holder.HeldPayload.Scores.Add(42);
	Holder.HeldPayload.Weights.Add(FName("Weight"), 2.5f);
	Holder.HeldPayload.RefObj = Target;
	Holder.HeldPayload.Sub.Code = 3;
	Holder.HeldPayload.Sub.Note = "alive";

	bool bSurvived = UAngelscriptInteropRoundTripLibrary::VerifyPayloadAfterGC(Holder.HeldPayload);
	UObject RawObj = Holder.HeldPayload.RefObj;
	UInteropGCTarget Restored = Cast<UInteropGCTarget>(RawObj);
	bool bResult = bSurvived
		&& Restored != nullptr
		&& Restored.Token == 123
		&& Holder.HeldPayload.Scores.Num() == 1
		&& Holder.HeldPayload.Scores[0] == 42;
	Holder.RemoveFromRoot();
	return bResult;
}
/** @end */

/**
 * @begin PayloadEmptyScoresFailsGCProbe
 * @summary VerifyPayloadAfterGC returns false when Scores is empty even if RefObj is valid.
 */
bool PayloadEmptyScoresFailsGCProbe()
{
	FAngelscriptInteropPayload Payload;
	Payload.RefObj = GetTransientPackage();
	return !UAngelscriptInteropRoundTripLibrary::VerifyPayloadAfterGC(Payload);
}
/** @end */
