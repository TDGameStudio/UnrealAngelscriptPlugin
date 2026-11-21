#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_bytecode_verifier.h"
#include "Containers/StringConv.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	FString* GMeasuredDefaultString = nullptr;
	int32* GMeasuredDefaultCalls = nullptr;
	struct FSourceStringFactory final : asIStringFactory
	{
		int32 Acquires = 0;
		int32 Releases = 0;
		bool bReject = false;
		const void* GetStringConstant(const char* Data, asUINT Length) override
		{
			++Acquires;
			if (bReject) return nullptr;
			const FUTF8ToTCHAR Text(Data, Length);
			auto* Value = new FString();
			Value->AppendChars(Text.Get(), Text.Length());
			return Value;
		}
		int ReleaseStringConstant(const void* Value) override
		{
			++Releases;
			delete static_cast<const FString*>(Value);
			return 0;
		}
		int GetRawStringData(const void* Value, char* Data, asUINT* Length) const override
		{
			const FString& Text = *static_cast<const FString*>(Value);
			const FTCHARToUTF8 Utf8(*Text, Text.Len());
			if (Length) *Length = static_cast<asUINT>(Utf8.Length());
			if (Data) FMemory::Memcpy(Data, Utf8.Get(), Utf8.Length());
			return 0;
		}
	};
	void MeasureSourceString(asIScriptGeneric* Call)
	{
		const FString& Value = *static_cast<const FString*>(Call->GetArgAddress(0));
		if (GMeasuredDefaultString) *GMeasuredDefaultString = Value;
		if (GMeasuredDefaultCalls) ++*GMeasuredDefaultCalls;
		Call->SetReturnDWord(Value.Len());
	}
	struct FSourceStringHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		bool Initialize(const char* DefaultSpelling = nullptr)
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options);
			Fixture.Scope = TEXT("vm-source-strings");
			asCObjectType* String = Fixture.DefineType(TEXT("FString"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
			asCObjectType* Other = Fixture.DefineType(TEXT("OtherString"), TEXT(""), asOBJ_VALUE | asOBJ_APP_CLASS);
			if (!String || !Other
				|| Fixture.Set->SetNativeLayout(*String, sizeof(FString), alignof(FString)) != asEDefinitionResult::Succeeded
				|| Fixture.Set->SetNativeLayout(*Other, sizeof(FString), alignof(FString)) != asEDefinitionResult::Succeeded) return false;
			asSDefinitionParameter Value;
			Value.Name = "Value"; Value.Type = asCDataType::CreateType(String, true);
			Value.Type.MakeReference(true); Value.Flags = asTM_INREF;
			if (DefaultSpelling) Value.DefaultArgument = DefaultSpelling;
			asCScriptFunction* Measure = Fixture.DefineFunction(TEXT("Measure"), TEXT(""), asFUNC_SYSTEM,
				Fixture.Set->Primitive(ttInt), MakeArrayView(&Value, 1));
			if (!Measure || Fixture.Set->BindNativeFunction(*Measure, asFUNCTION(MeasureSourceString), asCALL_GENERIC) != asEDefinitionResult::Succeeded
				|| !Fixture.FinalizeAndFreeze()) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));
			return bool(Graph);
		}
	};
	bool CompileStringImage(FSourceStringHost& Host, asCScriptEngine& Engine, bool bRoundTrip,
		TUniquePtr<asCByteCodeImage>& Image, asCScriptFunction*& Function, FString& Error,
		const FString& Source = TEXT("int Run() { return Measure(\"head\\u5C3E\\u5DF4\") + Measure(\"head\\u5C3E\\u5DF4\"); }"))
	{
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		if (!Builder.RunThrough()) { Error = DescribeBuilderFailure(Builder); return false; }
		Function = FindSourceFunction(Builder, "Run");
		FSessionEmission Emitted = EmitFromSession(Builder);
		Error = FString::Printf(TEXT("emission=%d"), int32(Emitted.Status));
		if (!Function || Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image) return false;
		Image = MoveTemp(Emitted.Image);
		if (bRoundTrip)
		{
			TArray<uint8> Bytes;
			TUniquePtr<asCByteCodeImage> Decoded;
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

TEST_CLASS_WITH_FLAGS(VMSourceStringLiterals, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void VerifyNativeStringDefault(const char* Spelling, const FString& Expected, bool bRoundTrip)
	{
		FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize(Spelling)));
		FSourceStringFactory Factory;
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
		const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, bRoundTrip, Image, Function, Error,
			TEXT("int Run() { return Measure() + Measure(); }"));
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		if (!bCompiled) return;
		ASSERT_THAT(AreEqual(0, Engine.Ptr->RegisterStringFactory("FString", &Factory)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { if (Context) Context->Release(); if (Snapshot) Snapshot->Release(); };
		FString Captured(TEXT("not invoked")); int32 Calls = 0;
		TGuardValue<FString*> Capture(GMeasuredDefaultString, &Captured);
		TGuardValue<int32*> Count(GMeasuredDefaultCalls, &Calls);
		ASSERT_THAT(AreEqual(1, Factory.Acquires));
		ASSERT_THAT(AreEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(Expected.Len() * 2, static_cast<int32>(Context->GetReturnDWord())));
		ASSERT_THAT(AreEqual(2, Calls));
		ASSERT_THAT(AreEqual(Expected, Captured));
		Snapshot->Release(); Snapshot = nullptr;
		Engine.Reset();
		ASSERT_THAT(AreEqual(0, Factory.Releases));
		Context->Release(); Context = nullptr;
		ASSERT_THAT(AreEqual(1, Factory.Releases));
	}
	TEST_METHOD(NativeDefaultsEmptyLiteralUsesTypedFactoryAndRetainsContextLease)
	{
		VerifyNativeStringDefault("\"\"", FString(), false);
	}
	TEST_METHOD(NativeDefaultsEscapedUnicodeSurvivesSerialization)
	{
		FString Expected(TEXT("head\n\"\\\u5C3E\u5DF4"));
		Expected.AppendChar(TCHAR(0xD83D)); Expected.AppendChar(TCHAR(0xDE42));
		VerifyNativeStringDefault("\"head\\n\\\"\\\\\\u5C3E\\u5DF4\\U0001F642\"", Expected, true);
	}
	TEST_METHOD(NativeDefaultsRawLiteralLeavesEscapesUntouched)
	{
		VerifyNativeStringDefault("\"\"\"line\\nraw\"\"\"", TEXT("line\\nraw"), true);
	}
	TEST_METHOD(NativeDefaultsRejectExpressionsAndMalformedLiterals)
	{
		for (const char* Spelling : {"\"x\" + SideEffect()", "\"x\" + \"y\"", "\"\\q\"", "\"\\uD800\"",
			"\"\\U00110000\"", "\"unterminated", "FString()"})
		{
			FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize(Spelling)));
			FSourceExecutionInput Input(TEXT("int Run() { return Measure(); }"), Host.Fixture.Context, Host.Graph.Get());
			asCBuilder Builder(Input.Sources, Input.Options);
			ASSERT_THAT(IsFalse(Builder.RunThrough()));
			ASSERT_THAT(IsTrue(DescribeBuilderFailure(Builder).Contains(TEXT("unsupported-default"))));
		}
	}
	TEST_METHOD(UnicodeRoundTripDeduplicatesAndRetainsConstantsUntilContextRelease)
	{
		FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceStringFactory Factory;
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
		const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, true, Image, Function, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		ASSERT_THAT(AreEqual(0, Engine.Ptr->RegisterStringFactory("FString", &Factory)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { if (Context) Context->Release(); if (Snapshot) Snapshot->Release(); };
		ASSERT_THAT(AreEqual(1, Factory.Acquires));
		ASSERT_THAT(AreEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(12, static_cast<int32>(Context->GetReturnDWord())));
		Snapshot->Release(); Snapshot = nullptr;
		Engine.Reset();
		ASSERT_THAT(AreEqual(0, Factory.Releases));
		Context->Release(); Context = nullptr;
		ASSERT_THAT(AreEqual(1, Factory.Releases));
	}
	TEST_METHOD(MissingFactoryRejectsThenExplicitRegistrationAllowsRetry)
	{
		FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceStringFactory Factory;
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
		const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		asCExecutableSnapshot* Snapshot = nullptr;
		ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::MissingBinding, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		ASSERT_THAT(IsNull(Snapshot));
		ASSERT_THAT(IsNull(Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())));
		ASSERT_THAT(AreEqual(0, Engine.Ptr->RegisterStringFactory("FString", &Factory)));
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		ASSERT_THAT(AreEqual(1, Factory.Acquires));
	}
	TEST_METHOD(FactoryForAnotherTypeCannotSupplyLiteralStorage)
	{
		FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceStringFactory Factory;
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
		const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		ASSERT_THAT(AreEqual(0, Engine.Ptr->RegisterStringFactory("OtherString", &Factory)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::MissingBinding, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		ASSERT_THAT(IsNull(Snapshot));
		ASSERT_THAT(AreEqual(0, Factory.Acquires));
	}
	TEST_METHOD(ChangedLiteralPayloadOrOwnerFailsVerification)
	{
		FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
		const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		const int32 Index = Image->Requirements.IndexOfByPredicate([](const asSByteCodeRequirement& Requirement) { return Requirement.Role == asEByteCodeRequirementRole::String; });
		ASSERT_THAT(IsTrue(Index != INDEX_NONE));
		asCByteCodeImage Payload(*Image);
		Payload.Requirements[Index].Name += TEXT("changed");
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::InvalidOperand, asCByteCodeVerifier::Verify(Payload)));
		asCByteCodeImage Owner(*Image);
		Owner.Requirements[Index].OwnerKey = {};
		ASSERT_THAT(AreEqual(asEByteCodeVerifyStatus::InvalidOperand, asCByteCodeVerifier::Verify(Owner)));
	}
	TEST_METHOD(FactoryAllocationFailureLeavesNoPublishedExecutable)
	{
		FSourceStringHost Host; ASSERT_THAT(IsTrue(Host.Initialize()));
		FSourceStringFactory Factory; Factory.bReject = true;
		FNativeEngineOwner Engine;
		TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
		const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
		ASSERT_THAT(IsTrue(bCompiled, *Error));
		ASSERT_THAT(AreEqual(0, Engine.Ptr->RegisterStringFactory("FString", &Factory)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::ResourceFailure, asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)));
		ASSERT_THAT(IsNull(Snapshot));
		ASSERT_THAT(IsNull(Engine.Ptr->FindPublishedExecutable(Function->GetStableKey())));
		ASSERT_THAT(AreEqual(1, Factory.Acquires));
		ASSERT_THAT(AreEqual(0, Factory.Releases));
	}
};
#endif
