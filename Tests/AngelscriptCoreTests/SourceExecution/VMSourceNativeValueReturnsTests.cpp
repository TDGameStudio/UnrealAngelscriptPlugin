#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_bytecode_verifier.h"
#include "Misc/ScopeExit.h"


namespace VMSourceNativeValueReturnsFileHelpers
{
	struct FReturnValueCounters { int32 Constructed = 0; int32 DefaultConstructed = 0; int32 CopyConstructed = 0; int32 Destroyed = 0; int32 Alive = 0; bool bFailDestroy = false; };
	struct FTrackedReturnValue { int32 Value = 0; };
	thread_local FReturnValueCounters* GReturnValueCounters = nullptr;
	void ConstructReturnValue(asIScriptGeneric* Call)
	{
		new (Call->GetObject()) FTrackedReturnValue();
		++GReturnValueCounters->Constructed; ++GReturnValueCounters->DefaultConstructed; ++GReturnValueCounters->Alive;
	}
	void CopyConstructReturnValue(asIScriptGeneric* Call)
	{
		new (Call->GetObject()) FTrackedReturnValue(*static_cast<const FTrackedReturnValue*>(Call->GetArgAddress(0)));
		++GReturnValueCounters->Constructed; ++GReturnValueCounters->CopyConstructed; ++GReturnValueCounters->Alive;
	}
	void DestroyReturnValue(asIScriptGeneric* Call)
	{
		static_cast<FTrackedReturnValue*>(Call->GetObject())->~FTrackedReturnValue();
		++GReturnValueCounters->Destroyed; --GReturnValueCounters->Alive;
		if (GReturnValueCounters->bFailDestroy) if (auto* Context = asGetActiveContext()) Context->SetException("argument-destructor-failed");
	}
	void AssignReturnValue(asIScriptGeneric* Call)
	{
		*static_cast<FTrackedReturnValue*>(Call->GetObject()) = *static_cast<const FTrackedReturnValue*>(Call->GetArgAddress(0));
	}
	void ReadReturnValue(asIScriptGeneric* Call)
	{
		Call->SetReturnDWord(static_cast<FTrackedReturnValue*>(Call->GetObject())->Value);
	}
	void ReadNativeArgument(asIScriptGeneric* Call) { Call->SetReturnDWord(static_cast<FTrackedReturnValue*>(Call->GetArgObject(0))->Value); }
	void FailReturnValue(asIScriptGeneric*) { asGetActiveContext()->SetException("return-before-construction"); }

	struct FNativeValueReturnHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		asCObjectType* Value = nullptr;
		asCObjectType* Other = nullptr;
		bool Initialize()
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options);
			Fixture.Scope = TEXT("vm-native-value-returns");
			Value = Fixture.DefineType(TEXT("NativeValue"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
			Other = Fixture.DefineType(TEXT("OtherValue"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
			if (!Value || !Other
				|| Fixture.Set->SetNativeLayout(*Value, sizeof(FTrackedReturnValue), alignof(FTrackedReturnValue)) != asEDefinitionResult::Succeeded
				|| Fixture.Set->SetNativeLayout(*Other, sizeof(FTrackedReturnValue), alignof(FTrackedReturnValue)) != asEDefinitionResult::Succeeded) return false;
			asSDefinitionParameter Source;
			Source.Name = "Source"; Source.Type = asCDataType::CreateType(Value, true);
			Source.Type.MakeReference(true); Source.Flags = asTM_INREF;
			asCScriptFunction* Default = Fixture.DefineFunction(TEXT("NativeValue"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttVoid), {}, Value, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
			asCScriptFunction* Copy = Fixture.DefineFunction(TEXT("NativeValue"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttVoid), MakeArrayView(&Source, 1), Value, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
			asCScriptFunction* Destroy = Fixture.DefineFunction(TEXT("~NativeValue"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttVoid), {}, Value, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Destructor);
			asCScriptFunction* Assign = Fixture.DefineFunction(TEXT("opAssign"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttVoid), MakeArrayView(&Source, 1), Value);
			asCScriptFunction* Read = Fixture.DefineFunction(TEXT("Read"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {}, Value);
			asCScriptFunction* Fail = Fixture.DefineFunction(TEXT("Fail"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
			asSDefinitionParameter Argument; Argument.Name = "Value"; Argument.Type = asCDataType::CreateType(Value, false);
			auto* ReadNative = Fixture.DefineFunction(TEXT("ReadNative"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Argument, 1));
			if (!Default || !Copy || !Destroy || !Assign || !Read || !Fail || !ReadNative
				|| Fixture.Set->BindNativeFunction(*ReadNative, asFUNCTION(ReadNativeArgument), asCALL_GENERIC) != asEDefinitionResult::Succeeded) return false;
			if (Fixture.Set->AddBehaviour(*Value, asBEHAVE_CONSTRUCT, *Default) != asEDefinitionResult::Succeeded
				|| Fixture.Set->AddBehaviour(*Value, asBEHAVE_CONSTRUCT, *Copy) != asEDefinitionResult::Succeeded
				|| Fixture.Set->AddBehaviour(*Value, asBEHAVE_DESTRUCT, *Destroy) != asEDefinitionResult::Succeeded) return false;
			if (Fixture.Set->BindNativeFunction(*Default, asFUNCTION(ConstructReturnValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Copy, asFUNCTION(CopyConstructReturnValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Destroy, asFUNCTION(DestroyReturnValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Assign, asFUNCTION(AssignReturnValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Read, asFUNCTION(ReadReturnValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| Fixture.Set->BindNativeFunction(*Fail, asFUNCTION(FailReturnValue), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));
			return bool(Graph);
		}
	};
	bool CompileNativeValueReturns(FNativeValueReturnHost& Host, asCScriptEngine& Engine, bool bThrow, bool bRoundTrip,
		TUniquePtr<asCByteCodeImage>& Image, asCScriptFunction*& Run, asCScriptFunction*& Make, FString& Error)
	{
		const FString Source = FString(TEXT("NativeValue Make(const NativeValue& Source) { NativeValue Local = Source; "))
			+ (bThrow ? TEXT("Fail(); ") : TEXT(""))
			+ TEXT("return Local; } int Run(const NativeValue& Source) { NativeValue Local = Make(Source); return Local.Read(); } ")
			+ TEXT("void OtherRequirement(const OtherValue& Value) {}");
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		if (!Builder.RunThrough()) { Error = DescribeBuilderFailure(Builder); return false; }
		Run = FindSourceFunction(Builder, "Run"); Make = FindSourceFunction(Builder, "Make");
		FSessionEmission Emitted = EmitFromSession(Builder);
		Error = FString::Printf(TEXT("emission=%d"), int32(Emitted.Status));
		if (!Run || !Make || Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image) return false;
		Image = MoveTemp(Emitted.Image);
		if (bRoundTrip)
		{
			TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
			Error = TEXT("bytecode codec");
			if (asCByteCodeImageCodec::Encode(*Image, Bytes) != asEByteCodeImageStatus::Succeeded
				|| asCByteCodeImageCodec::Decode(Bytes, Decoded) != asEByteCodeImageStatus::Succeeded || !Decoded) return false;
			Image = MoveTemp(Decoded);
		}
		Error = TEXT("host injection");
		if (Engine.InjectDefinitions(*Host.Graph) != asERegistrationResult::Succeeded) return false;
		const auto Registered = RegisterCompiledDefinitions(Engine, Builder);
		Error = FString::Printf(TEXT("registration=%d"), int32(Registered));
		return Registered == asERegistrationResult::Succeeded;
	}
}

namespace VMSourceNativeValueReturnsTestHelpers
{
using namespace VMSourceNativeValueReturnsFileHelpers;

void VerifyNativeArgument(bool bThrow, bool bCapi, bool bRoundTrip, bool bFailArgument = false, bool bNativeCall = false, bool bFailDestroy = false)
{
	FReturnValueCounters Counts; Counts.bFailDestroy = bFailDestroy; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host; CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	const FString Source = bFailArgument
		? TEXT("int Left() { Fail(); return 0; } int Take(int First, NativeValue Value) { return Value.Read(); } int Run(const NativeValue& Source) { return Take(Left(), Source); }")
		: bNativeCall ? TEXT("int Take(NativeValue Value) { return Value.Read(); } int Run(const NativeValue& Source) { return ReadNative(Source); }")
		: FString(TEXT("int Take(NativeValue Value) { "))
			+ (bThrow ? TEXT("Fail(); ") : TEXT(""))
			+ TEXT("return Value.Read(); } int Run(const NativeValue& Source) { return Take(Source); }");
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(Builder.RunThrough()); }
	auto* Take = FindSourceFunction(Builder, "Take");
	auto* Run = FindSourceFunction(Builder, "Run");
	REQUIRE(Take != nullptr); REQUIRE(Run != nullptr);
	auto Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	CHECK(bool(Emitted.Image));
	if (!bCapi)
	{
		// Guard execution until emission supplies an owned argument. Borrowed stack storage must never reach callee cleanup.
		int32 Copies = 0;
		for (const auto& Function : Emitted.Image->Functions)
			for (const auto& Instruction : Function.Instructions)
				for (const auto& Operand : Instruction.Operands)
					if (Operand.Kind == asEByteCodeOperandKind::FunctionSlot)
					{
						const auto& Requirement = Emitted.Image->Requirements[Operand.Slot];
						if ((Requirement.CallableTraits & 32u) && Requirement.OwnerKey == Host.Value->GetStableKey()
							&& Requirement.Parameters.Num() == 1) ++Copies;
					}
		{ INFO(TCHAR_TO_UTF8(TEXT("A native by-value argument requires an owned copy before the call."))); CHECK(Copies == 1); }
	}
	TUniquePtr<asCByteCodeImage> Image = MoveTemp(Emitted.Image);
	if (bRoundTrip)
	{
		TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
		CHECK(asCByteCodeImageCodec::Encode(*Image, Bytes) == asEByteCodeImageStatus::Succeeded);
		CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
		Image = MoveTemp(Decoded);
	}
	CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	FTrackedReturnValue Value{73};
	void* OwnedCopy = nullptr;
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); if (OwnedCopy) Engine.Ptr->ReleaseScriptObject(OwnedCopy, Host.Value); };
	CHECK(Context->Prepare(bCapi ? Take : Run) == 0);
	if (bCapi)
	{
		OwnedCopy = Engine.Ptr->CreateScriptObjectCopy(&Value, Host.Value);
		REQUIRE(OwnedCopy != nullptr);
		CHECK(OwnedCopy != &Value);
		CHECK(Context->SetArgObject(0, OwnedCopy) == 0);
		OwnedCopy = nullptr;
	}
	else CHECK(Context->SetArgAddress(0, &Value) == 0);
	const int32 Result = Context->Execute();
	CHECK(Result == (bThrow || bFailDestroy ? asEXECUTION_EXCEPTION : asEXECUTION_FINISHED));
	if (!bThrow && !bFailDestroy) CHECK(static_cast<int32>(Context->GetReturnDWord()) == 73);
	if (bFailDestroy) CHECK(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(TEXT("argument-destructor-failed")));
	CHECK(Value.Value == 73);
	CHECK(Counts.Constructed == 1);
	if (!bThrow) CHECK(Counts.Destroyed == 1);
	CHECK(Context->Unprepare() == 0);
	CHECK(Counts.Destroyed == 1); CHECK(Counts.Alive == 0);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.ContextOwnsExplicitlyCopiedFrozenNativeArguments", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, true, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.NestedNativeValueArgumentsCopyAndDestroyOnce", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, false, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.NativeValueArgumentExceptionsReleaseTheOwnedCopy", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(true, false, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.SerializedNativeValueArgumentsKeepTheirOwnership", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, false, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.FailedLaterArgumentReleasesTheUnsentCopy", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(true, false, false, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.GenericNativeValueArgumentsDestroyTheirCopyAfterTheCallback", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, false, false, false, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.AWrongArgumentAllocationTypeCannotPublishExecutableCode", "[SourceExecution][VMSourceNativeValueReturns]")
{
	FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host; CHECK(Host.Initialize()); FNativeEngineOwner Engine;
	FSourceExecutionInput Input(TEXT("int Take(NativeValue Value) { return Value.Read(); } int OtherTake(OtherValue Value) { return 0; } int Run(const NativeValue& Source) { return Take(Source); }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(Builder.RunThrough()); }
	auto* Take = FindSourceFunction(Builder, "Take"); auto* Other = FindSourceFunction(Builder, "OtherTake"); auto* Run = FindSourceFunction(Builder, "Run");
	REQUIRE(Take != nullptr); REQUIRE(Other != nullptr); REQUIRE(Run != nullptr);
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded); CHECK(bool(Emitted.Image));
	asUINT OtherSlot = MAX_uint32;
	for (int32 Index = 0; Index < Emitted.Image->Requirements.Num(); ++Index) if (Emitted.Image->Requirements[Index].Key == Other->GetStableKey()) OtherSlot = Index;
	CHECK(OtherSlot != MAX_uint32); bool bChanged = false;
	for (auto& Function : Emitted.Image->Functions)
		if (Function.FunctionKey == Run->GetStableKey())
			for (auto& Instruction : Function.Instructions)
				for (auto& Operand : Instruction.Operands)
					if (Operand.Kind == asEByteCodeOperandKind::FunctionSlot && Emitted.Image->Requirements[Operand.Slot].Key == Take->GetStableKey()) { Operand.Slot = OtherSlot; bChanged = true; }
	CHECK(bChanged);
	CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::SchemaMismatch);
	CHECK(Snapshot == nullptr); CHECK(Engine.Ptr->FindPublishedExecutable(Run->GetStableKey()) == nullptr);
	CHECK(Counts.Constructed == 0); CHECK(Counts.Destroyed == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.NestedArgumentDestructorExceptionStopsTheCaller", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, false, false, false, false, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.RootArgumentDestructorExceptionIsNotLost", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, true, false, false, false, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.GenericArgumentDestructorExceptionCleansTheCopyOnce", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeArgument(false, false, false, false, true, true);
}

void VerifyOwnedReturn(bool bRoundTrip)
{
	FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host; CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
	const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, false, bRoundTrip, Image, Run, Make, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	FTrackedReturnValue Input{73};
	CHECK(Context->Prepare(Run) == 0);
	CHECK(Context->SetArgAddress(0, &Input) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 73);
	CHECK(Input.Value == 73);
	CHECK(Counts.Constructed == 3);
	CHECK(Counts.DefaultConstructed == 0);
	CHECK(Counts.CopyConstructed == 3);
	CHECK(Counts.Destroyed == 3);
	CHECK(Counts.Alive == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.ReturnBuffersAndLocalsDestroyEveryConstructedValue", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyOwnedReturn(false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.SerializedReturnCallsRetainTheirLifetimeContract", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyOwnedReturn(true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.FailedCalleeDoesNotDestroyUnconstructedReturnStorage", "[SourceExecution][VMSourceNativeValueReturns]")
{
	FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host; CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
	const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, true, false, Image, Run, Make, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	FTrackedReturnValue Input{91};
	CHECK(Context->Prepare(Run) == 0);
	CHECK(Context->SetArgAddress(0, &Input) == 0);
	CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
	CHECK(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(TEXT("return-before-construction")));
	CHECK(Context->Unprepare() == 0);
	// Make constructs its local by copying Source. The failed call never constructs
	// its return value or the caller local; neither may be default-constructed or destroyed.
	CHECK(Counts.Constructed == 1);
	CHECK(Counts.DefaultConstructed == 0);
	CHECK(Counts.CopyConstructed == 1);
	CHECK(Counts.Destroyed == 1);
	CHECK(Counts.Alive == 0);
	CHECK(Input.Value == 91);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.ContextReturnValueIsDestroyedWhenTheContextIsUnprepared", "[SourceExecution][VMSourceNativeValueReturns]")
{
	FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host; CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
	const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, false, false, Image, Run, Make, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	FTrackedReturnValue Input{57};
	CHECK(Context->Prepare(Make) == 0);
	CHECK(Context->SetArgAddress(0, &Input) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<FTrackedReturnValue*>(Context->GetReturnObject())->Value == 57);
	CHECK(Counts.Constructed == 2);
	CHECK(Counts.DefaultConstructed == 0);
	CHECK(Counts.CopyConstructed == 2);
	CHECK(Counts.Destroyed == 1);
	CHECK(Counts.Alive == 1);
	CHECK(Context->Unprepare() == 0);
	CHECK(Counts.Destroyed == 2);
	CHECK(Counts.Alive == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.AWrongReturnBufferTypeCannotPublishExecutableCode", "[SourceExecution][VMSourceNativeValueReturns]")
{
	FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host; CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
	const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, false, false, Image, Run, Make, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	const int32 OtherSlot = Image->Requirements.IndexOfByPredicate([&](const asSByteCodeRequirement& R) { return R.Role == asEByteCodeRequirementRole::Type && R.Key == Host.Other->GetStableKey(); });
	CHECK(OtherSlot != INDEX_NONE);
	asSByteCodeFunctionBody* Body = Image->Functions.FindByPredicate([&](const asSByteCodeFunctionBody& F) { return F.FunctionKey == Run->GetStableKey(); });
	REQUIRE(Body != nullptr);
	const int32 Call = Body->Instructions.IndexOfByPredicate([&](const asSByteCodeInstruction& I) { return I.Opcode == asBC_CALL && I.Operands.Num() == 1 && Image->Requirements[I.Operands[0].Slot].Key == Make->GetStableKey(); });
	CHECK(Call != INDEX_NONE);
	const auto* Init = Body->Cleanup.FindByPredicate([&](const asSByteCodeCleanupAction& A) { return A.Path == asEByteCodeCleanupPath::Exception && A.InstructionIndex == static_cast<asUINT>(Call); });
	REQUIRE(Init != nullptr);
	const int32 Local = Init->FrameOffset;
	bool bAllocationChanged = false;
	for (int32 Index = 1; Index < Body->Instructions.Num(); ++Index)
		if (Body->Instructions[Index].Opcode == asBC_ALLOC && Body->Instructions[Index-1].Opcode == asBC_PSF && Body->Instructions[Index-1].Operands[0].Immediate == Local)
		{ Body->Instructions[Index].Operands[0].Slot = static_cast<asUINT>(OtherSlot); bAllocationChanged = true; }
	CHECK(bAllocationChanged);
	for (auto& Cleanup : Body->Cleanup) if (Cleanup.FrameOffset == Local) Cleanup.TypeSlot = static_cast<asUINT>(OtherSlot);
	for (auto& Instruction : Body->Instructions)
		if (Instruction.Opcode == asBC_FREE && Instruction.Operands[0].Immediate == Local) Instruction.Operands[1].Slot = static_cast<asUINT>(OtherSlot);
	CHECK(asCByteCodeVerifier::Verify(*Image) == asEByteCodeVerifyStatus::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::SchemaMismatch);
	CHECK(Snapshot == nullptr);
	CHECK(Engine.Ptr->FindPublishedExecutable(Run->GetStableKey()) == nullptr);
	CHECK(Counts.Constructed == 0);
}

void VerifyNativeConditionalValues(bool Temporary, bool RoundTrip, bool Throw)
{
	FReturnValueCounters Counts;
	TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
	FNativeValueReturnHost Host;
	CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	const FString MakeBody = Throw ? TEXT("NativeValue Local = Source; Fail(); return Local;") : TEXT("return Source;");
	const FString Select = Temporary ? TEXT("Choose ? Make(Left) : Make(Right)") : TEXT("Choose ? Left : Right");
	const FString Source = TEXT("NativeValue Make(const NativeValue& Source) { ") + MakeBody
		+ TEXT(" } int Run(bool Choose, const NativeValue& Left, const NativeValue& Right) { NativeValue Selected = ")
		+ Select + TEXT("; return Selected.Read(); }");
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
	REQUIRE(Run != nullptr);
	auto Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	REQUIRE(bool(Emitted.Image));
	TUniquePtr<asCByteCodeImage> Image = MoveTemp(Emitted.Image);
	if (RoundTrip)
	{
		TArray<uint8> Bytes;
		TUniquePtr<asCByteCodeImage> Decoded;
		CHECK(asCByteCodeImageCodec::Encode(*Image, Bytes) == asEByteCodeImageStatus::Succeeded);
		CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded);
		Image = MoveTemp(Decoded);
	}
	const auto* RunBody = Image->Functions.FindByPredicate([&](const asSByteCodeFunctionBody& Body) { return Body.FunctionKey == Run->GetStableKey(); });
	REQUIRE(RunBody != nullptr);
	{
		INFO("Native value selection must preserve the full payload address");
		CHECK_FALSE(RunBody->Instructions.ContainsByPredicate([](const asSByteCodeInstruction& Instruction) { return Instruction.Opcode == asBC_CpyVtoV4; }));
	}
	CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	FTrackedReturnValue Left{37}, Right{81};
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	for (bool Choose : {true, false})
	{
		const int32 BeforeConstructed = Counts.Constructed;
		const int32 BeforeDestroyed = Counts.Destroyed;
		CHECK(Context->Prepare(Run) == 0);
		CHECK(Context->SetArgByte(0, Choose ? 1 : 0) == 0);
		CHECK(Context->SetArgAddress(1, &Left) == 0);
		CHECK(Context->SetArgAddress(2, &Right) == 0);
		const int32 State = Context->Execute();
		CHECK(State == (Throw ? asEXECUTION_EXCEPTION : asEXECUTION_FINISHED));
		if (!Throw)
		{
			CHECK(int32(Context->GetReturnDWord()) == (Choose ? 37 : 81));
		}
		CHECK(Context->Unprepare() == 0);
		const int32 ExpectedConstructions = Temporary && !Throw ? 3 : 1;
		{
			INFO("Only the selected branch constructs values; no default construction or unselected branch work");
			CHECK((Counts.Constructed - BeforeConstructed) == ExpectedConstructions);
		}
		CHECK((Counts.Destroyed - BeforeDestroyed) == ExpectedConstructions);
		CHECK(Counts.DefaultConstructed == 0);
		CHECK(Counts.CopyConstructed == Counts.Constructed);
		CHECK(Counts.Alive == 0);
		CHECK(Left.Value == 37);
		CHECK(Right.Value == 81);
	}
	INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("Native conditional value lifetime: temporary=%d serialized=%d throwing=%d bothBranches=1 selectedOnly=1 balanced=1 inputsUnchanged=1"),
		Temporary ? 1 : 0, RoundTrip ? 1 : 0, Throw ? 1 : 0)));
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.ConditionalBorrowedNativeValuesSelectFullAddressAndCopyOnce", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeConditionalValues(false, false, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.ConditionalTemporaryNativeValuesPreserveSelectedLifetimeAfterSerialization", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeConditionalValues(true, true, false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeValueReturns.ConditionalTemporaryBranchExceptionsReleaseOnlyConstructedValues", "[SourceExecution][VMSourceNativeValueReturns]")
{
 VerifyNativeConditionalValues(true, true, true);
}
}

