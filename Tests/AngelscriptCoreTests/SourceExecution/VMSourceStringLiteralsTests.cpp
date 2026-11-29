#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_bytecode_verifier.h"
#include "Containers/StringConv.h"
#include "Misc/ScopeExit.h"


namespace VMSourceStringLiteralsFileHelpers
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

namespace VMSourceStringLiteralsTestHelpers
{
using namespace VMSourceStringLiteralsFileHelpers;

void VerifyNativeStringDefault(const char* Spelling, const FString& Expected, bool bRoundTrip)
{
	FSourceStringHost Host; CHECK(Host.Initialize(Spelling));
	FSourceStringFactory Factory;
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
	const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, bRoundTrip, Image, Function, Error,
		TEXT("int Run() { return Measure() + Measure(); }"));
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	if (!bCompiled) return;
	CHECK(Engine.Ptr->RegisterStringFactory("FString", &Factory) == 0);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { if (Context) Context->Release(); if (Snapshot) Snapshot->Release(); };
	FString Captured(TEXT("not invoked")); int32 Calls = 0;
	TGuardValue<FString*> Capture(GMeasuredDefaultString, &Captured);
	TGuardValue<int32*> Count(GMeasuredDefaultCalls, &Calls);
	CHECK(Factory.Acquires == 1);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected.Len() * 2);
	CHECK(Calls == 2);
	CHECK(Captured == Expected);
	Snapshot->Release(); Snapshot = nullptr;
	Engine.Reset();
	CHECK(Factory.Releases == 0);
	Context->Release(); Context = nullptr;
	CHECK(Factory.Releases == 1);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.NativeDefaultsEmptyLiteralUsesTypedFactoryAndRetainsContextLease", "[SourceExecution][VMSourceStringLiterals]")
{
	VerifyNativeStringDefault("\"\"", FString(), false);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.NativeDefaultsEscapedUnicodeSurvivesSerialization", "[SourceExecution][VMSourceStringLiterals]")
{
	FString Expected(TEXT("head\n\"\\\u5C3E\u5DF4"));
	Expected.AppendChar(TCHAR(0xD83D)); Expected.AppendChar(TCHAR(0xDE42));
	VerifyNativeStringDefault("\"head\\n\\\"\\\\\\u5C3E\\u5DF4\\U0001F642\"", Expected, true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.NativeDefaultsRawLiteralLeavesEscapesUntouched", "[SourceExecution][VMSourceStringLiterals]")
{
	VerifyNativeStringDefault("\"\"\"line\\nraw\"\"\"", TEXT("line\\nraw"), true);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.NativeDefaultsRejectExpressionsAndMalformedLiterals", "[SourceExecution][VMSourceStringLiterals]")
{
	for (const char* Spelling : {"\"x\" + SideEffect()", "\"x\" + \"y\"", "\"\\q\"", "\"\\uD800\"",
		"\"\\U00110000\"", "\"unterminated", "FString()"})
	{
		FSourceStringHost Host; CHECK(Host.Initialize(Spelling));
		FSourceExecutionInput Input(TEXT("int Run() { return Measure(); }"), Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK_FALSE(Builder.RunThrough());
		CHECK(DescribeBuilderFailure(Builder).Contains(TEXT("unsupported-default")));
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.UnicodeRoundTripDeduplicatesAndRetainsConstantsUntilContextRelease", "[SourceExecution][VMSourceStringLiterals]")
{
	FSourceStringHost Host; CHECK(Host.Initialize());
	FSourceStringFactory Factory;
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
	const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, true, Image, Function, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	CHECK(Engine.Ptr->RegisterStringFactory("FString", &Factory) == 0);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	ON_SCOPE_EXIT { if (Context) Context->Release(); if (Snapshot) Snapshot->Release(); };
	CHECK(Factory.Acquires == 1);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 12);
	Snapshot->Release(); Snapshot = nullptr;
	Engine.Reset();
	CHECK(Factory.Releases == 0);
	Context->Release(); Context = nullptr;
	CHECK(Factory.Releases == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.MissingFactoryRejectsThenExplicitRegistrationAllowsRetry", "[SourceExecution][VMSourceStringLiterals]")
{
	FSourceStringHost Host; CHECK(Host.Initialize());
	FSourceStringFactory Factory;
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
	const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	asCExecutableSnapshot* Snapshot = nullptr;
	ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::MissingBinding);
	CHECK(Snapshot == nullptr);
	CHECK(Engine.Ptr->FindPublishedExecutable(Function->GetStableKey()) == nullptr);
	CHECK(Engine.Ptr->RegisterStringFactory("FString", &Factory) == 0);
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	CHECK(Factory.Acquires == 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.FactoryForAnotherTypeCannotSupplyLiteralStorage", "[SourceExecution][VMSourceStringLiterals]")
{
	FSourceStringHost Host; CHECK(Host.Initialize());
	FSourceStringFactory Factory;
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
	const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	CHECK(Engine.Ptr->RegisterStringFactory("OtherString", &Factory) == 0);
	asCExecutableSnapshot* Snapshot = nullptr;
	ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::MissingBinding);
	CHECK(Snapshot == nullptr);
	CHECK(Factory.Acquires == 0);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.ChangedLiteralPayloadOrOwnerFailsVerification", "[SourceExecution][VMSourceStringLiterals]")
{
	FSourceStringHost Host; CHECK(Host.Initialize());
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
	const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	const int32 Index = Image->Requirements.IndexOfByPredicate([](const asSByteCodeRequirement& Requirement) { return Requirement.Role == asEByteCodeRequirementRole::String; });
	CHECK(Index != INDEX_NONE);
	asCByteCodeImage Payload(*Image);
	Payload.Requirements[Index].Name += TEXT("changed");
	CHECK(asCByteCodeVerifier::Verify(Payload) == asEByteCodeVerifyStatus::InvalidOperand);
	asCByteCodeImage Owner(*Image);
	Owner.Requirements[Index].OwnerKey = {};
	CHECK(asCByteCodeVerifier::Verify(Owner) == asEByteCodeVerifyStatus::InvalidOperand);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceStringLiterals.FactoryAllocationFailureLeavesNoPublishedExecutable", "[SourceExecution][VMSourceStringLiterals]")
{
	FSourceStringHost Host; CHECK(Host.Initialize());
	FSourceStringFactory Factory; Factory.bReject = true;
	FNativeEngineOwner Engine;
	TUniquePtr<asCByteCodeImage> Image; asCScriptFunction* Function = nullptr; FString Error;
	const bool bCompiled = CompileStringImage(Host, *Engine.Ptr, false, Image, Function, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bCompiled); }
	CHECK(Engine.Ptr->RegisterStringFactory("FString", &Factory) == 0);
	asCExecutableSnapshot* Snapshot = nullptr;
	ON_SCOPE_EXIT { if (Snapshot) Snapshot->Release(); };
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot) == asEByteCodeLinkStatus::ResourceFailure);
	CHECK(Snapshot == nullptr);
	CHECK(Engine.Ptr->FindPublishedExecutable(Function->GetStableKey()) == nullptr);
	CHECK(Factory.Acquires == 1);
	CHECK(Factory.Releases == 0);
}
}

