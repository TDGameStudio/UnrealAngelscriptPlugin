#include "AngelscriptInteropRoundTripLibrary.h"

#include "UObject/GarbageCollection.h"

bool UAngelscriptInteropDelegateHost::InvokeCombine(FAngelscriptInteropCombineDelegate Callback, int32 A, int32 B)
{
	if (!Callback.IsBound())
	{
		return false;
	}

	Callback.Execute(A, B);
	return true;
}

void UAngelscriptInteropDelegateHost::AddNotifyListener(UObject* Target, FName FunctionName)
{
	if (Target != nullptr && !FunctionName.IsNone())
	{
		FScriptDelegate Delegate;
		Delegate.BindUFunction(Target, FunctionName);
		OnNotify.Add(Delegate);
	}
}

void UAngelscriptInteropDelegateHost::ClearNotifyListeners()
{
	OnNotify.Clear();
}

void UAngelscriptInteropDelegateHost::BroadcastNotify(int32 Code, const FString& Tag)
{
	OnNotify.Broadcast(Code, Tag);
}

int32 UAngelscriptInteropProbeBase::ComputeProbeScore_Implementation(int32 Seed) const
{
	return Seed * 2;
}

int32 UAngelscriptInteropProbeBase::TransformValue_Implementation(int32 Input)
{
	return Input + 10;
}

FAngelscriptInteropPayload UAngelscriptInteropRoundTripLibrary::EchoPayload(const FAngelscriptInteropPayload& InPayload)
{
	return InPayload;
}

void UAngelscriptInteropRoundTripLibrary::MutatePayload(FAngelscriptInteropPayload& InOutPayload, int32 DeltaId, const FString& Suffix)
{
	InOutPayload.Id += DeltaId;
	InOutPayload.Label += Suffix;
	InOutPayload.Scores.Add(DeltaId);
	InOutPayload.Sub.Code += DeltaId;
	InOutPayload.Sub.Note += Suffix;
}

bool UAngelscriptInteropRoundTripLibrary::VerifyPayloadAfterGC(const FAngelscriptInteropPayload& Payload)
{
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	return IsValid(Payload.RefObj) && Payload.Scores.Num() > 0;
}

int32 UAngelscriptInteropRoundTripLibrary::CallProbeInterface(UObject* Target, int32 Seed)
{
	if (!IsValid(Target) || !Target->Implements<UAngelscriptInteropProbeInterface>())
	{
		return -1;
	}

	return IAngelscriptInteropProbeInterface::Execute_ComputeProbeScore(Target, Seed);
}

int32 UAngelscriptInteropRoundTripLibrary::CallProbeBaseTransform(UAngelscriptInteropProbeBase* Target, int32 Input)
{
	if (!IsValid(Target))
	{
		return -1;
	}

	return Target->TransformValue(Input);
}

FString UAngelscriptInteropRoundTripLibrary::CallProbeBaseFormat(UAngelscriptInteropProbeBase* Target, int32 Value)
{
	if (!IsValid(Target))
	{
		return FString();
	}

	return Target->FormatSummary(Value);
}
