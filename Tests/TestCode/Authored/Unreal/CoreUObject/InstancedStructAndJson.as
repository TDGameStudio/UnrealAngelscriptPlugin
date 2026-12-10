/**
 * @summary Verify FInstancedStruct and UBlueprintInstancedStructLibrary value lifecycle, equality, reset, and script struct reflection.
 * @topic Unreal, CoreUObject, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin instanced-struct-lifecycle-and-equality
 * @summary Verify FInstancedStruct default invalid state, reset, and UBlueprintInstancedStructLibrary validity and equality checks.
 */
USTRUCT()
struct FAuthoredTelemetryPacket
{
	UPROPERTY()
	int32 SequenceId = 0;

	UPROPERTY()
	float32 LatencyMs = 0.0f;

	UPROPERTY()
	FString Tag = "";
}

int VerifyGroup()
{
	FInstancedStruct EmptyA;
	FInstancedStruct EmptyB;

	if (UBlueprintInstancedStructLibrary::IsInstancedStructValid(EmptyA) != EStructUtilsResult::NotValid)
	{
		return 1;
	}

	if (!UBlueprintInstancedStructLibrary::EqualEqual_InstancedStruct(EmptyA, EmptyB))
	{
		return 2;
	}

	UBlueprintInstancedStructLibrary::Reset(EmptyA, nullptr);
	if (UBlueprintInstancedStructLibrary::IsInstancedStructValid(EmptyA) != EStructUtilsResult::NotValid)
	{
		return 3;
	}

	FAuthoredTelemetryPacket Packet;
	Packet.SequenceId = 42;
	Packet.LatencyMs = 14.5f;
	Packet.Tag = "Ping";

	FInstancedStruct Inst = FInstancedStruct::Make(Packet);
	if (!Inst.IsValid() || UBlueprintInstancedStructLibrary::IsInstancedStructValid(Inst) != EStructUtilsResult::Valid)
	{
		return 4;
	}

	UScriptStruct PacketStruct = Inst.GetScriptStruct();
	if (PacketStruct == nullptr || !Inst.Contains(PacketStruct))
	{
		return 5;
	}

	FAuthoredTelemetryPacket ReadBack;
	Inst.Get(ReadBack);
	if (ReadBack.SequenceId != 42 || FMath::Abs(ReadBack.LatencyMs - 14.5f) > 0.001f || ReadBack.Tag != "Ping")
	{
		return 6;
	}

	ReadBack.SequenceId = 99;
	ReadBack.Tag = "Pong";
	Inst.InitializeAs(ReadBack);

	FAuthoredTelemetryPacket AfterMutate;
	Inst.Get(AfterMutate);
	if (AfterMutate.SequenceId != 99 || AfterMutate.Tag != "Pong")
	{
		return 7;
	}

	FString JsonText;
	if (!FJsonObjectConverter::UStructToJsonObjectString(AfterMutate, JsonText) || JsonText.IsEmpty())
	{
		return 8;
	}

	FAuthoredTelemetryPacket Decoded;
	if (!FJsonObjectConverter::JsonObjectStringToUStruct(JsonText, Decoded))
	{
		return 9;
	}
	if (Decoded.SequenceId != 99 || FMath::Abs(Decoded.LatencyMs - 14.5f) > 0.001f || Decoded.Tag != "Pong")
	{
		return 10;
	}

	return 0;
}
/** @end */
