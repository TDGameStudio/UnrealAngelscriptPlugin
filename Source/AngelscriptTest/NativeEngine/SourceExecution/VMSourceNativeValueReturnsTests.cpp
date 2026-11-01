#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_bytecode_verifier.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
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

TEST_CLASS_WITH_FLAGS(VMSourceNativeValueReturns, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyNativeArgument(bool bThrow, bool bCapi, bool bRoundTrip, bool bFailArgument = false, bool bNativeCall = false, bool bFailDestroy = false)
	{
		FReturnValueCounters Counts; Counts.bFailDestroy = bFailDestroy; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
		FNativeValueReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FNativeEngineOwner Engine;
		const FString Source = bFailArgument
			? TEXT("int Left() { Fail(); return 0; } int Take(int First, NativeValue Value) { return Value.Read(); } int Run(const NativeValue& Source) { return Take(Left(), Source); }")
			: bNativeCall ? TEXT("int Take(NativeValue Value) { return Value.Read(); } int Run(const NativeValue& Source) { return ReadNative(Source); }")
			: FString(TEXT("int Take(NativeValue Value) { "))
				+ (bThrow ? TEXT("Fail(); ") : TEXT(""))
				+ TEXT("return Value.Read(); } int Run(const NativeValue& Source) { return Take(Source); }");
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
		auto* Take = FindSourceFunction(Builder, "Take");
		auto* Run = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Take)); ASSERT_THAT(IsNotNull(Run));
		auto Emitted = EmitFromSession(Builder);
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
		ASSERT_THAT(IsTrue(bool(Emitted.Image)));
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
			ASSERT_THAT(AreEqual(1, Copies, TEXT("A native by-value argument requires an owned copy before the call.")));
		}
		TUniquePtr<asCByteCodeImage> Image = MoveTemp(Emitted.Image);
		if (bRoundTrip)
		{
			TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
			ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Image, Bytes)));
			ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded)));
			Image = MoveTemp(Decoded);
		}
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		FTrackedReturnValue Value{73};
		void* OwnedCopy = nullptr;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); if (OwnedCopy) Engine.Ptr->ReleaseScriptObject(OwnedCopy, Host.Value); };
		ASSERT_THAT(AreEqual(0, Context->Prepare(bCapi ? Take : Run)));
		if (bCapi)
		{
			OwnedCopy = Engine.Ptr->CreateScriptObjectCopy(&Value, Host.Value);
			ASSERT_THAT(IsNotNull(OwnedCopy));
			ASSERT_THAT(IsTrue(OwnedCopy != &Value));
			ASSERT_THAT(AreEqual(0, Context->SetArgObject(0, OwnedCopy)));
			OwnedCopy = nullptr;
		}
		else ASSERT_THAT(AreEqual(0, Context->SetArgAddress(0, &Value)));
		const int32 Result = Context->Execute();
		ASSERT_THAT(AreEqual(bThrow || bFailDestroy ? asEXECUTION_EXCEPTION : asEXECUTION_FINISHED, Result));
		if (!bThrow && !bFailDestroy) ASSERT_THAT(AreEqual(73, static_cast<int32>(Context->GetReturnDWord())));
		if (bFailDestroy) ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(TEXT("argument-destructor-failed"))));
		ASSERT_THAT(AreEqual(73, Value.Value));
		ASSERT_THAT(AreEqual(1, Counts.Constructed));
		if (!bThrow) ASSERT_THAT(AreEqual(1, Counts.Destroyed));
		ASSERT_THAT(AreEqual(0, Context->Unprepare()));
		ASSERT_THAT(AreEqual(1, Counts.Destroyed)); ASSERT_THAT(AreEqual(0, Counts.Alive));
	}
	TEST_METHOD(ContextOwnsExplicitlyCopiedFrozenNativeArguments) { VerifyNativeArgument(false, true, false); }
	TEST_METHOD(NestedNativeValueArgumentsCopyAndDestroyOnce) { VerifyNativeArgument(false, false, false); }
	TEST_METHOD(NativeValueArgumentExceptionsReleaseTheOwnedCopy) { VerifyNativeArgument(true, false, false); }
	TEST_METHOD(SerializedNativeValueArgumentsKeepTheirOwnership) { VerifyNativeArgument(false, false, true); }

	TEST_METHOD(FailedLaterArgumentReleasesTheUnsentCopy) { VerifyNativeArgument(true, false, false, true); }
	TEST_METHOD(GenericNativeValueArgumentsDestroyTheirCopyAfterTheCallback) { VerifyNativeArgument(false, false, false, false, true); }
	TEST_METHOD(AWrongArgumentAllocationTypeCannotPublishExecutableCode)
	{
		FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
		FNativeValueReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize())); FNativeEngineOwner Engine;
		FSourceExecutionInput Input(TEXT("int Take(NativeValue Value) { return Value.Read(); } int OtherTake(OtherValue Value) { return 0; } int Run(const NativeValue& Source) { return Take(Source); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options); ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
		auto* Take = FindSourceFunction(Builder, "Take"); auto* Other = FindSourceFunction(Builder, "OtherTake"); auto* Run = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Take)); ASSERT_THAT(IsNotNull(Other)); ASSERT_THAT(IsNotNull(Run));
		auto Emitted = EmitFromSession(Builder); ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status)); ASSERT_THAT(IsTrue(bool(Emitted.Image)));
		asUINT OtherSlot = MAX_uint32;
		for (int32 Index = 0; Index < Emitted.Image->Requirements.Num(); ++Index) if (Emitted.Image->Requirements[Index].Key == Other->GetStableKey()) OtherSlot = Index;
		ASSERT_THAT(AreNotEqual(MAX_uint32, OtherSlot)); bool bChanged = false;
		for (auto& Function : Emitted.Image->Functions)
			if (Function.FunctionKey == Run->GetStableKey())
				for (auto& Instruction : Function.Instructions)
					for (auto& Operand : Instruction.Operands)
						if (Operand.Kind == asEByteCodeOperandKind::FunctionSlot && Emitted.Image->Requirements[Operand.Slot].Key == Take->GetStableKey()) { Operand.Slot = OtherSlot; bChanged = true; }
		ASSERT_THAT(IsTrue(bChanged));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::SchemaMismatch, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		ASSERT_THAT(IsNull(Snapshot)); ASSERT_THAT(IsNull(Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())));
		ASSERT_THAT(AreEqual(0, Counts.Constructed)); ASSERT_THAT(AreEqual(0, Counts.Destroyed));
	}

	TEST_METHOD(NestedArgumentDestructorExceptionStopsTheCaller) { VerifyNativeArgument(false, false, false, false, false, true); }
	TEST_METHOD(RootArgumentDestructorExceptionIsNotLost) { VerifyNativeArgument(false, true, false, false, false, true); }
	TEST_METHOD(GenericArgumentDestructorExceptionCleansTheCopyOnce) { VerifyNativeArgument(false, false, false, false, true, true); }

	void VerifyOwnedReturn(bool bRoundTrip)
	{
		FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
		FNativeValueReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
		const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, false, bRoundTrip, Image, Run, Make, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		FTrackedReturnValue Input{73};
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
		ASSERT_THAT(AreEqual(0, Context->SetArgAddress(0, &Input)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(73, static_cast<int32>(Context->GetReturnDWord())));
		ASSERT_THAT(AreEqual(73, Input.Value));
		ASSERT_THAT(AreEqual(3, Counts.Constructed));
		ASSERT_THAT(AreEqual(0, Counts.DefaultConstructed));
		ASSERT_THAT(AreEqual(3, Counts.CopyConstructed));
		ASSERT_THAT(AreEqual(3, Counts.Destroyed));
		ASSERT_THAT(AreEqual(0, Counts.Alive));
	}
	TEST_METHOD(ReturnBuffersAndLocalsDestroyEveryConstructedValue) { VerifyOwnedReturn(false); }
	TEST_METHOD(SerializedReturnCallsRetainTheirLifetimeContract) { VerifyOwnedReturn(true); }
	TEST_METHOD(FailedCalleeDoesNotDestroyUnconstructedReturnStorage)
	{
		FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
		FNativeValueReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
		const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, true, false, Image, Run, Make, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		FTrackedReturnValue Input{91};
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
		ASSERT_THAT(AreEqual(0, Context->SetArgAddress(0, &Input)));
		ASSERT_THAT(AreEqual(asEXECUTION_EXCEPTION, Context->Execute()));
		ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Context->GetExceptionString())).Contains(TEXT("return-before-construction"))));
		ASSERT_THAT(AreEqual(0, Context->Unprepare()));
		// Make constructs its local by copying Source. The failed call never constructs
		// its return value or the caller local; neither may be default-constructed or destroyed.
		ASSERT_THAT(AreEqual(1, Counts.Constructed));
		ASSERT_THAT(AreEqual(0, Counts.DefaultConstructed));
		ASSERT_THAT(AreEqual(1, Counts.CopyConstructed));
		ASSERT_THAT(AreEqual(1, Counts.Destroyed));
		ASSERT_THAT(AreEqual(0, Counts.Alive));
		ASSERT_THAT(AreEqual(91, Input.Value));
	}
	TEST_METHOD(ContextReturnValueIsDestroyedWhenTheContextIsUnprepared)
	{
		FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
		FNativeValueReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
		const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, false, false, Image, Run, Make, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		FTrackedReturnValue Input{57};
		ASSERT_THAT(AreEqual(0, Context->Prepare(Make)));
		ASSERT_THAT(AreEqual(0, Context->SetArgAddress(0, &Input)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(57, static_cast<FTrackedReturnValue*>(Context->GetReturnObject())->Value));
		ASSERT_THAT(AreEqual(2, Counts.Constructed));
		ASSERT_THAT(AreEqual(0, Counts.DefaultConstructed));
		ASSERT_THAT(AreEqual(2, Counts.CopyConstructed));
		ASSERT_THAT(AreEqual(1, Counts.Destroyed));
		ASSERT_THAT(AreEqual(1, Counts.Alive));
		ASSERT_THAT(AreEqual(0, Context->Unprepare()));
		ASSERT_THAT(AreEqual(2, Counts.Destroyed));
		ASSERT_THAT(AreEqual(0, Counts.Alive));
	}
	TEST_METHOD(AWrongReturnBufferTypeCannotPublishExecutableCode)
	{
		FReturnValueCounters Counts; TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
		FNativeValueReturnHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Run = nullptr; asCScriptFunction* Make = nullptr; FString Error;
		const bool bCompiled = CompileNativeValueReturns(Host, *Engine.Ptr, false, false, Image, Run, Make, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		const int32 OtherSlot = Image->Requirements.IndexOfByPredicate([&](const asSByteCodeRequirement& R) { return R.Role == asEByteCodeRequirementRole::Type && R.Key == Host.Other->GetStableKey(); });
		ASSERT_THAT(IsTrue(OtherSlot != INDEX_NONE));
		asSByteCodeFunctionBody* Body = Image->Functions.FindByPredicate([&](const asSByteCodeFunctionBody& F) { return F.FunctionKey == Run->GetStableKey(); });
		ASSERT_THAT(IsNotNull(Body));
		const int32 Call = Body->Instructions.IndexOfByPredicate([&](const asSByteCodeInstruction& I) { return I.Opcode == asBC_CALL && I.Operands.Num() == 1 && Image->Requirements[I.Operands[0].Slot].Key == Make->GetStableKey(); });
		ASSERT_THAT(IsTrue(Call != INDEX_NONE));
		const auto* Init = Body->Cleanup.FindByPredicate([&](const asSByteCodeCleanupAction& A) { return A.Path == asEByteCodeCleanupPath::Exception && A.InstructionIndex == static_cast<asUINT>(Call); });
		ASSERT_THAT(IsNotNull(Init));
		const int32 Local = Init->FrameOffset;
		bool bAllocationChanged = false;
		for (int32 Index = 1; Index < Body->Instructions.Num(); ++Index)
			if (Body->Instructions[Index].Opcode == asBC_ALLOC && Body->Instructions[Index-1].Opcode == asBC_PSF && Body->Instructions[Index-1].Operands[0].Immediate == Local)
			{ Body->Instructions[Index].Operands[0].Slot = static_cast<asUINT>(OtherSlot); bAllocationChanged = true; }
		ASSERT_THAT(IsTrue(bAllocationChanged));
		for (auto& Cleanup : Body->Cleanup) if (Cleanup.FrameOffset == Local) Cleanup.TypeSlot = static_cast<asUINT>(OtherSlot);
		for (auto& Instruction : Body->Instructions)
			if (Instruction.Opcode == asBC_FREE && Instruction.Operands[0].Immediate == Local) Instruction.Operands[1].Slot = static_cast<asUINT>(OtherSlot);
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::Succeeded, asCByteCodeVerifier::Verify(*Image)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::SchemaMismatch, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		ASSERT_THAT(IsNull(Snapshot));
		ASSERT_THAT(IsNull(Engine.Ptr->FindPublishedExecutable(Run->GetStableKey())));
		ASSERT_THAT(AreEqual(0, Counts.Constructed));
	}
    void VerifyNativeConditionalValues(bool Temporary, bool RoundTrip, bool Throw)
    {
        FReturnValueCounters Counts;
        TGuardValue<FReturnValueCounters*> Guard(GReturnValueCounters, &Counts);
        FNativeValueReturnHost Host;
        ASSERT_THAT(IsTrue(Host.Initialize()));
        FNativeEngineOwner Engine;
        const FString MakeBody = Throw ? TEXT("NativeValue Local = Source; Fail(); return Local;") : TEXT("return Source;");
        const FString Select = Temporary ? TEXT("Choose ? Make(Left) : Make(Right)") : TEXT("Choose ? Left : Right");
        const FString Source = TEXT("NativeValue Make(const NativeValue& Source) { ") + MakeBody
            + TEXT(" } int Run(bool Choose, const NativeValue& Left, const NativeValue& Right) { NativeValue Selected = ")
            + Select + TEXT("; return Selected.Read(); }");
        FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
        asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
        ASSERT_THAT(IsNotNull(Run));
        auto Emitted = EmitFromSession(Builder);
        ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
        ASSERT_THAT(IsTrue(bool(Emitted.Image)));
        TUniquePtr<asCByteCodeImage> Image = MoveTemp(Emitted.Image);
        if (RoundTrip)
        {
            TArray<uint8> Bytes;
            TUniquePtr<asCByteCodeImage> Decoded;
            ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Encode(*Image, Bytes)));
            ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, asCByteCodeImageCodec::Decode(Bytes, Decoded)));
            Image = MoveTemp(Decoded);
        }
        const auto* RunBody = Image->Functions.FindByPredicate([&](const asSByteCodeFunctionBody& Body) { return Body.FunctionKey == Run->GetStableKey(); });
        ASSERT_THAT(IsNotNull(RunBody));
        // This source transfers only native values between locals. Reject a narrowed
        // payload address before executing malformed pre-fix bytecode in the process.
        ASSERT_THAT(IsFalse(RunBody->Instructions.ContainsByPredicate([](const asSByteCodeInstruction& Instruction) { return Instruction.Opcode == asBC_CpyVtoV4; }),
            TEXT("Native value selection must preserve the full payload address")));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, Engine.Ptr->InjectDefinitions(*Host.Graph)));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCExecutableSnapshot* Snapshot = nullptr;
        ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
        FTrackedReturnValue Left{37}, Right{81};
        asIScriptContext* Context = Engine.Ptr->CreateContext();
        ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
        for (bool Choose : {true, false})
        {
            const int32 BeforeConstructed = Counts.Constructed;
            const int32 BeforeDestroyed = Counts.Destroyed;
            ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
            ASSERT_THAT(AreEqual(0, Context->SetArgByte(0, Choose ? 1 : 0)));
            ASSERT_THAT(AreEqual(0, Context->SetArgAddress(1, &Left)));
            ASSERT_THAT(AreEqual(0, Context->SetArgAddress(2, &Right)));
            const int32 State = Context->Execute();
            ASSERT_THAT(AreEqual(Throw ? asEXECUTION_EXCEPTION : asEXECUTION_FINISHED, State));
            if (!Throw)
            {
                ASSERT_THAT(AreEqual(Choose ? 37 : 81, int32(Context->GetReturnDWord())));
            }
            ASSERT_THAT(AreEqual(0, Context->Unprepare()));
            // A temporary selection materializes Make's return value, the conditional
            // result, then Selected. Borrowed selection needs only Selected's copy.
            const int32 ExpectedConstructions = Temporary && !Throw ? 3 : 1;
            ASSERT_THAT(AreEqual(ExpectedConstructions, Counts.Constructed - BeforeConstructed,
                TEXT("Only the selected branch constructs values; no default construction or unselected branch work")));
            ASSERT_THAT(AreEqual(ExpectedConstructions, Counts.Destroyed - BeforeDestroyed));
            ASSERT_THAT(AreEqual(0, Counts.DefaultConstructed));
            ASSERT_THAT(AreEqual(Counts.Constructed, Counts.CopyConstructed));
            ASSERT_THAT(AreEqual(0, Counts.Alive));
            ASSERT_THAT(AreEqual(37, Left.Value));
            ASSERT_THAT(AreEqual(81, Right.Value));
        }
        TestRunner->AddInfo(FString::Printf(TEXT("Native conditional value lifetime: temporary=%d serialized=%d throwing=%d bothBranches=1 selectedOnly=1 balanced=1 inputsUnchanged=1"),
            Temporary ? 1 : 0, RoundTrip ? 1 : 0, Throw ? 1 : 0));
    }
    TEST_METHOD(ConditionalBorrowedNativeValuesSelectFullAddressAndCopyOnce)
    { VerifyNativeConditionalValues(false, false, false); }
    TEST_METHOD(ConditionalTemporaryNativeValuesPreserveSelectedLifetimeAfterSerialization)
    { VerifyNativeConditionalValues(true, true, false); }
    TEST_METHOD(ConditionalTemporaryBranchExceptionsReleaseOnlyConstructedValues)
    { VerifyNativeConditionalValues(true, true, true); }

};
#endif
