#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Misc/ScopeExit.h"


namespace VMSourceNativeMembersFileHelpers
{
	struct FNativeMemberCounter { int32 Value = 0; };
	void NativeMemberRead(asIScriptGeneric* Call)
	{
		Call->SetReturnDWord(static_cast<FNativeMemberCounter*>(Call->GetObject())->Value);
	}
	void NativeMemberAdd(asIScriptGeneric* Call)
	{
		static_cast<FNativeMemberCounter*>(Call->GetObject())->Value += static_cast<int32>(Call->GetArgDWord(0));
	}
	void NativeMemberSum(asIScriptGeneric* Call)
	{
		const auto* Self = static_cast<FNativeMemberCounter*>(Call->GetObject());
		const auto* Other = static_cast<FNativeMemberCounter*>(Call->GetArgAddress(0));
		Call->SetReturnDWord(Self->Value + Other->Value);
	}
	struct FNativeMemberHost
	{
		FDetachedDefinitionFixture Fixture;
		asCDefinitionGraphLease Graph;
		bool Initialize()
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess;
			Fixture.Set = asCDefinitions::Create(Options);
			Fixture.Scope = TEXT("vm-native-members");
			asCObjectType* Type = Fixture.DefineType(TEXT("NativeCounter"), TEXT(""), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
			if (!Type || Fixture.Set->SetNativeLayout(*Type, sizeof(FNativeMemberCounter), alignof(FNativeMemberCounter)) != asEDefinitionResult::Succeeded) return false;
			asCScriptFunction* Read = Fixture.DefineFunction(TEXT("Read"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {}, Type);
			asSDefinitionParameter Amount; Amount.Name = "Amount"; Amount.Type = Fixture.Set->Primitive(ttInt);
			asCScriptFunction* Add = Fixture.DefineFunction(TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), MakeArrayView(&Amount, 1), Type);
			asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = asCDataType::CreateType(Type, true); Other.Type.MakeReference(true); Other.Flags = asTM_INREF;
			asCScriptFunction* Sum = Fixture.DefineFunction(TEXT("Sum"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(&Other, 1), Type);
			const bool bBuilt = Read && Add && Sum
				&& Fixture.Set->BindNativeFunction(*Read, asFUNCTION(NativeMemberRead), asCALL_GENERIC) == asEDefinitionResult::Succeeded
				&& Fixture.Set->BindNativeFunction(*Add, asFUNCTION(NativeMemberAdd), asCALL_GENERIC) == asEDefinitionResult::Succeeded
				&& Fixture.Set->BindNativeFunction(*Sum, asFUNCTION(NativeMemberSum), asCALL_GENERIC) == asEDefinitionResult::Succeeded
				&& Fixture.FinalizeAndFreeze();
			if (!bBuilt) return false;
			Graph = asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));
			return bool(Graph);
		}
	};
	bool ExecuteNativeMemberSource(FNativeMemberHost& Host, const FString& Source, FNativeMemberCounter& First,
		FNativeMemberCounter* Second, bool bRoundTrip, int32& OutValue, FString& Error)
	{
		FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		Error = TEXT("source build");
		if (!Builder.RunThrough()) return false;
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		Error = TEXT("source function lookup");
		if (!Function) return false;
		FSessionEmission Emitted = EmitFromSession(Builder);
		Error = FString::Printf(TEXT("emission status %d"), int32(Emitted.Status));
		if (Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image) return false;
		if (bRoundTrip)
		{
			TArray<uint8> Bytes;
			TUniquePtr<asCByteCodeImage> Decoded;
			Error = TEXT("bytecode codec");
			if (asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) != asEByteCodeImageStatus::Succeeded
				|| asCByteCodeImageCodec::Decode(Bytes, Decoded) != asEByteCodeImageStatus::Succeeded || !Decoded) return false;
			Emitted.Image = MoveTemp(Decoded);
		}
		FNativeEngineOwner Engine;
		const auto Injected = Engine.Ptr->InjectDefinitions(*Host.Graph);
		Error = FString::Printf(TEXT("injection status %d"), int32(Injected));
		if (Injected != asERegistrationResult::Succeeded) return false;
		const auto Registered = RegisterCompiledDefinitions(*Engine.Ptr, Builder);
		Error = FString::Printf(TEXT("registration status %d"), int32(Registered));
		if (Registered != asERegistrationResult::Succeeded) return false;
		asCExecutableSnapshot* Snapshot = nullptr;
		const auto Linked = asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot);
		Error = FString::Printf(TEXT("link status %d"), int32(Linked));
		if (Linked != asEByteCodeLinkStatus::Succeeded) return false;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
		Error = TEXT("context preparation or argument binding");
		if (Context->Prepare(Function) != 0 || Context->SetArgAddress(0, &First) != 0
			|| (Second && Context->SetArgAddress(1, Second) != 0)) return false;
		const int32 Executed = Context->Execute();
		Error = FString::Printf(TEXT("execution status %d: %s"), Executed, Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT(""));
		if (Executed != asEXECUTION_FINISHED) return false;
		OutValue = static_cast<int32>(Context->GetReturnDWord());
		return true;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeMembers.MutableReceiverUpdatesTheNativeObject", "[SourceExecution][VMSourceNativeMembers]")
{
	using namespace VMSourceNativeMembersFileHelpers;

	FNativeMemberHost Host;
	CHECK(Host.Initialize());
	FNativeMemberCounter Value{40}; int32 Result = MIN_int32; FString Error;
	const bool bExecuted = ExecuteNativeMemberSource(Host, TEXT("int Run(NativeCounter& Value) { Value.Add(7); return Value.Read(); }"), Value, nullptr, false, Result, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bExecuted); }
	CHECK(Result == 47);
	CHECK(Value.Value == 47);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeMembers.NominalConstReferenceArgumentsKeepTheirSignature", "[SourceExecution][VMSourceNativeMembers]")
{
	using namespace VMSourceNativeMembersFileHelpers;

	FNativeMemberHost Host;
	CHECK(Host.Initialize());
	FNativeMemberCounter First{21}, Second{42}; int32 Result = MIN_int32; FString Error;
	const bool bExecuted = ExecuteNativeMemberSource(Host, TEXT("int Run(NativeCounter& First, const NativeCounter& Second) { return First.Sum(Second); }"), First, &Second, false, Result, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bExecuted); }
	CHECK(Result == 63);
	CHECK(First.Value == 21);
	CHECK(Second.Value == 42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeMembers.SerializedImageRetainsTheNativeMemberBinding", "[SourceExecution][VMSourceNativeMembers]")
{
	using namespace VMSourceNativeMembersFileHelpers;

	FNativeMemberHost Host;
	CHECK(Host.Initialize());
	FNativeMemberCounter Value{89}; int32 Result = MIN_int32; FString Error;
	const bool bExecuted = ExecuteNativeMemberSource(Host, TEXT("int Run(NativeCounter& Value) { return Value.Read(); }"), Value, nullptr, true, Result, Error);
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(bExecuted); }
	CHECK(Result == 89);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeMembers.ConstReceiversCannotCallMutableNativeMethods", "[SourceExecution][VMSourceNativeMembers]")
{
	using namespace VMSourceNativeMembersFileHelpers;

	FNativeMemberHost Host;
	CHECK(Host.Initialize());
	FSourceExecutionInput Input(TEXT("int Run(const NativeCounter& Value) { Value.Add(7); return 0; }"), Host.Fixture.Context, Host.Graph.Get());
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK_FALSE(Builder.RunThrough());
}

