#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_context.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"

namespace VMContextInspectionAndCallbacksTests_Private
{
	struct FExceptionCapture
	{
		int32 CallCount = 0;
		FString Message;
		int32 CallstackSize = 0;
		int32 ExceptionLine = 0;

		static void OnException(asIScriptContext* Context, void* Param)
		{
			if (!Context || !Param)
			{
				return;
			}
			FExceptionCapture* Self = static_cast<FExceptionCapture*>(Param);
			++Self->CallCount;
			const char* ExcStr = Context->GetExceptionString();
			Self->Message = ExcStr ? UTF8_TO_TCHAR(ExcStr) : TEXT("");
			Self->CallstackSize = static_cast<int32>(Context->GetCallstackSize());
			Self->ExceptionLine = Context->GetExceptionLineNumber();
		}
	};

	struct FCallstackSnapshot
	{
		int32 CallstackSize = 0;
		TArray<FString> FunctionNames;
		TArray<int32> LineNumbers;
		TArray<int32> VarCounts;
		bool bFoundDepth0Var = false;
		int32 Depth0VarValue = 0;
		bool bFoundDepth1Var = false;
		int32 Depth1VarValue = 0;
		bool bFoundDepth2Var = false;
		int32 Depth2VarValue = 0;
		FString Depth0VarDecl;
		int32 Depth0VarTypeId = 0;
	};

	static FCallstackSnapshot* GActiveSnapshot = nullptr;

	static void CaptureCallstackNative(asIScriptGeneric* Generic)
	{
		if (!Generic || !GActiveSnapshot)
		{
			return;
		}
		asIScriptContext* Context = asGetActiveContext();
		if (!Context)
		{
			return;
		}

		const asUINT StackSize = Context->GetCallstackSize();
		GActiveSnapshot->CallstackSize = static_cast<int32>(StackSize);
		for (asUINT Level = 0; Level < StackSize; ++Level)
		{
			asIScriptFunction* Fn = Context->GetFunction(Level);
			GActiveSnapshot->FunctionNames.Add(Fn ? UTF8_TO_TCHAR(Fn->GetName()) : TEXT("<null>"));
			GActiveSnapshot->LineNumbers.Add(Context->GetLineNumber(Level));

			const int32 VarCount = Context->GetVarCount(Level);
			GActiveSnapshot->VarCounts.Add(VarCount);
			for (int32 VarIdx = 0; VarIdx < VarCount; ++VarIdx)
			{
				const char* VarName = Context->GetVarName(static_cast<asUINT>(VarIdx), Level);
				void* VarAddr = Context->GetAddressOfVar(static_cast<asUINT>(VarIdx), Level);
				if (!VarName || !VarAddr)
				{
					continue;
				}
				const FString NameStr = UTF8_TO_TCHAR(VarName);
				if (Level == 0 && NameStr == TEXT("InnerVal"))
				{
					GActiveSnapshot->bFoundDepth0Var = true;
					GActiveSnapshot->Depth0VarValue = *static_cast<int32*>(VarAddr);
					const char* Decl = Context->GetVarDeclaration(static_cast<asUINT>(VarIdx), Level);
					GActiveSnapshot->Depth0VarDecl = Decl ? UTF8_TO_TCHAR(Decl) : TEXT("");
					GActiveSnapshot->Depth0VarTypeId = Context->GetVarTypeId(static_cast<asUINT>(VarIdx), Level);
				}
				else if (Level == 1 && NameStr == TEXT("MidVal"))
				{
					GActiveSnapshot->bFoundDepth1Var = true;
					GActiveSnapshot->Depth1VarValue = *static_cast<int32*>(VarAddr);
				}
				else if (Level == 2 && NameStr == TEXT("OuterVal"))
				{
					GActiveSnapshot->bFoundDepth2Var = true;
					GActiveSnapshot->Depth2VarValue = *static_cast<int32*>(VarAddr);
				}
			}
		}
	}

	struct FHookCounters
	{
		int32 InstructionCount = 0;
		int32 StackPopCount = 0;
	};

	static FHookCounters* GHookCounters = nullptr;

	static void OnInstructionHook(asIScriptContext* Context, const asSVMInstructionInfo* Info, void* UserData)
	{
		(void)Context;
		(void)Info;
		if (UserData)
		{
			++static_cast<FHookCounters*>(UserData)->InstructionCount;
		}
	}

	static void OnStackPopHook(asCContext* Context, void* OldStackFrameStart, void* OldStackFrameEnd)
	{
		(void)Context;
		(void)OldStackFrameStart;
		(void)OldStackFrameEnd;
		if (GHookCounters)
		{
			++GHookCounters->StackPopCount;
		}
	}

	struct FNestedStateHost
	{
		asCScriptFunction* MidFunc = nullptr;
		asCScriptFunction* InnerFunc = nullptr;
		asCScriptFunction* ThrowFunc = nullptr;
		int32 InnerResult = 0;
		bool bThrowCaughtByPopState = false;
	};

	static FNestedStateHost* GNestedHost = nullptr;

	static void InvokeNestedMid(asIScriptGeneric* Generic)
	{
		if (!Generic || !GNestedHost || !GNestedHost->MidFunc)
		{
			return;
		}
		asIScriptContext* Context = asGetActiveContext();
		if (!Context)
		{
			return;
		}

		const int32 Seed = static_cast<int32>(Generic->GetArgDWord(0));
		if (Context->PushState() == asSUCCESS)
		{
			if (Context->Prepare(GNestedHost->MidFunc) == asSUCCESS)
			{
				Context->SetArgDWord(0, static_cast<asDWORD>(Seed + 10));
				if (Context->Execute() == asEXECUTION_FINISHED)
				{
					Generic->SetReturnDWord(Context->GetReturnDWord());
				}
			}
			Context->PopState();
		}
	}

	static void InvokeNestedInner(asIScriptGeneric* Generic)
	{
		if (!Generic || !GNestedHost || !GNestedHost->InnerFunc)
		{
			return;
		}
		asIScriptContext* Context = asGetActiveContext();
		if (!Context)
		{
			return;
		}

		const int32 Seed = static_cast<int32>(Generic->GetArgDWord(0));
		if (Context->PushState() == asSUCCESS)
		{
			if (Context->Prepare(GNestedHost->InnerFunc) == asSUCCESS)
			{
				Context->SetArgDWord(0, static_cast<asDWORD>(Seed * 2));
				if (Context->Execute() == asEXECUTION_FINISHED)
				{
					GNestedHost->InnerResult = static_cast<int32>(Context->GetReturnDWord());
					Generic->SetReturnDWord(static_cast<asDWORD>(GNestedHost->InnerResult));
				}
			}
			Context->PopState();
		}
	}

	static void InvokeNestedThrowing(asIScriptGeneric* Generic)
	{
		if (!Generic || !GNestedHost || !GNestedHost->ThrowFunc)
		{
			return;
		}
		asIScriptContext* Context = asGetActiveContext();
		if (!Context)
		{
			return;
		}

		if (Context->PushState() == asSUCCESS)
		{
			if (Context->Prepare(GNestedHost->ThrowFunc) == asSUCCESS)
			{
				const int ExecStatus = Context->Execute();
				GNestedHost->bThrowCaughtByPopState = (ExecStatus == asEXECUTION_EXCEPTION);
			}
			Context->PopState();
		}
		Generic->SetReturnDWord(777);
	}
}

namespace AngelscriptCoreTests_VM_VMContextInspectionAndCallbacksTests
{
	using namespace VMContextInspectionAndCallbacksTests_Private;

	TEST_CASE("AngelscriptCore.VM.Context.ExceptionCallbackValidationAndInvocation", "[VM][Context]")
	{
		const FString Source = TEXT(
			"int DivideZero(int a, int b) {\n"
			"    return a / b;\n"
			"}\n"
			"int Caller() {\n"
			"    return DivideZero(10, 0);\n"
			"}\n");

		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());
		asCScriptFunction* CallerFn = FindSourceFunction(Builder, "Caller");
		REQUIRE(CallerFn != nullptr);

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);

		// Reject unsupported calling conventions and null object for THISCALL
		CHECK(Context->SetExceptionCallback(asFUNCTION(FExceptionCapture::OnException), nullptr, asCALL_GENERIC) == asNOT_SUPPORTED);
		CHECK(Context->SetExceptionCallback(asFUNCTION(FExceptionCapture::OnException), nullptr, asCALL_THISCALL) == asINVALID_ARG);

		FExceptionCapture Capture;
		CHECK(Context->SetExceptionCallback(asFUNCTION(FExceptionCapture::OnException), &Capture, asCALL_CDECL) >= 0);

		REQUIRE(Context->Prepare(CallerFn) == asSUCCESS);
		CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
		CHECK(Capture.CallCount == 1);
		CHECK(!Capture.Message.IsEmpty());
		CHECK(Capture.CallstackSize == 2);
		CHECK(Capture.ExceptionLine >= 2);

		// Clearing callback prevents subsequent notifications
		Context->ClearExceptionCallback();
		REQUIRE(Context->Prepare(CallerFn) == asSUCCESS);
		CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
		CHECK(Capture.CallCount == 1);

		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.Context.MultiFrameCallstackAndVariableInspection", "[VM][Context]")
	{
		FDetachedDefinitionFixture HostFixture;
		HostFixture.Scope = TEXT("vm-context-inspect-host");
		asCScriptFunction* CaptureFn = HostFixture.DefineFunction(
			TEXT("CaptureCallstack"),
			TEXT(""),
			asFUNC_SYSTEM,
			HostFixture.Set->Primitive(ttVoid),
			{});
		REQUIRE(CaptureFn != nullptr);
		REQUIRE(HostFixture.FinalizeAndFreeze());

		const FString Source = TEXT(
			"void Inner(int InnerArg) {\n"
			"    int InnerVal = InnerArg + 3;\n"
			"    CaptureCallstack();\n"
			"}\n"
			"void Middle(int MidArg) {\n"
			"    int MidVal = MidArg * 2;\n"
			"    Inner(MidVal);\n"
			"}\n"
			"int Outer() {\n"
			"    int OuterVal = 21;\n"
			"    Middle(OuterVal);\n"
			"    return OuterVal;\n"
			"}\n");

		FSourceExecutionInput Input(Source, HostFixture.Context, HostFixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{
			INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder)));
			REQUIRE(Builder.RunThrough());
		}
		asCScriptFunction* OuterFn = FindSourceFunction(Builder, "Outer");
		REQUIRE(OuterFn != nullptr);

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(HostFixture.Set)) == asERegistrationResult::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(CaptureFn->GetStableKey(), asFUNCTION(CaptureCallstackNative), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		FCallstackSnapshot Snapshot;
		GActiveSnapshot = &Snapshot;

		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);
		REQUIRE(Context->Prepare(OuterFn) == asSUCCESS);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		GActiveSnapshot = nullptr;

		CHECK(Snapshot.CallstackSize == 3);
		REQUIRE(Snapshot.FunctionNames.Num() == 3);
		CHECK(Snapshot.FunctionNames[0] == TEXT("Inner"));
		CHECK(Snapshot.FunctionNames[1] == TEXT("Middle"));
		CHECK(Snapshot.FunctionNames[2] == TEXT("Outer"));
		CHECK(Snapshot.LineNumbers[0] >= 1);
		CHECK(Snapshot.LineNumbers[1] >= 5);
		CHECK(Snapshot.LineNumbers[2] >= 9);

		CHECK(Snapshot.bFoundDepth0Var);
		CHECK(Snapshot.Depth0VarValue == 45);
		CHECK(Snapshot.Depth0VarTypeId == asTYPEID_INT32);
		CHECK(Snapshot.Depth0VarDecl.Contains(TEXT("InnerVal")));

		CHECK(Snapshot.bFoundDepth1Var);
		CHECK(Snapshot.Depth1VarValue == 42);

		CHECK(Snapshot.bFoundDepth2Var);
		CHECK(Snapshot.Depth2VarValue == 21);

		// Out-of-range queries safely return invalid/null
		CHECK(Context->GetVarCount(99) == asINVALID_ARG);
		CHECK(Context->GetVarName(99, 0) == nullptr);
		CHECK(Context->GetAddressOfVar(99, 0) == nullptr);

		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.Context.InstructionAndStackPopCallbacks", "[VM][Context]")
	{
		const FString Source = TEXT(
			"int Leaf(int x) { return x + 1; }\n"
			"int Root(int n) {\n"
			"    int sum = 0;\n"
			"    for (int i = 0; i < n; ++i) {\n"
			"        sum += Leaf(i);\n"
			"    }\n"
			"    return sum;\n"
			"}\n");

		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		REQUIRE(Builder.RunThrough());
		asCScriptFunction* RootFn = FindSourceFunction(Builder, "Root");
		REQUIRE(RootFn != nullptr);

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
		REQUIRE(Context != nullptr);

		FHookCounters Counters;
		GHookCounters = &Counters;
		const bool bPrevCanRunLineCallback = asCContext::CanEverRunLineCallback;
		asCContext::CanEverRunLineCallback = true;
		CHECK(Context->SetInstructionCallback(&OnInstructionHook, &Counters) == asSUCCESS);
		CHECK(Context->SetStackPopCallback(&OnStackPopHook) == asSUCCESS);

		REQUIRE(Context->Prepare(RootFn) == asSUCCESS);
		Context->SetArgDWord(0, 5);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(Context->GetReturnDWord() == 15);
		Context->Unprepare();
		CHECK(Counters.InstructionCount > 20);
#if WITH_AS_DEBUGSERVER
		CHECK(Counters.StackPopCount >= 5);
#endif

		// Clearing hooks stops further counting
		const int32 PrevInstr = Counters.InstructionCount;
		const int32 PrevPops = Counters.StackPopCount;
		CHECK(Context->SetInstructionCallback(nullptr, nullptr) == asSUCCESS);
		CHECK(Context->SetStackPopCallback(nullptr) == asSUCCESS);

		REQUIRE(Context->Prepare(RootFn) == asSUCCESS);
		Context->SetArgDWord(0, 3);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		Context->Unprepare();
		CHECK(Counters.InstructionCount == PrevInstr);
		CHECK(Counters.StackPopCount == PrevPops);

		asCContext::CanEverRunLineCallback = bPrevCanRunLineCallback;
		GHookCounters = nullptr;
		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.Context.NestedPushPopStateAndInnerExceptionRecovery", "[VM][Context]")
	{
		FDetachedDefinitionFixture HostFixture;
		HostFixture.Scope = TEXT("vm-context-nested-host");
		asSDefinitionParameter IntParam;
		IntParam.Name = "x";
		IntParam.Type = HostFixture.Set->Primitive(ttInt);
		asCScriptFunction* CallMidFn = HostFixture.DefineFunction(
			TEXT("CallMid"),
			TEXT(""),
			asFUNC_SYSTEM,
			HostFixture.Set->Primitive(ttInt),
			MakeArrayView(&IntParam, 1));
		asCScriptFunction* CallInnerFn = HostFixture.DefineFunction(
			TEXT("CallInner"),
			TEXT(""),
			asFUNC_SYSTEM,
			HostFixture.Set->Primitive(ttInt),
			MakeArrayView(&IntParam, 1));
		asCScriptFunction* CallThrowFn = HostFixture.DefineFunction(
			TEXT("CallThrowing"),
			TEXT(""),
			asFUNC_SYSTEM,
			HostFixture.Set->Primitive(ttInt),
			{});
		REQUIRE(CallMidFn != nullptr);
		REQUIRE(CallInnerFn != nullptr);
		REQUIRE(CallThrowFn != nullptr);
		REQUIRE(HostFixture.FinalizeAndFreeze());

		const FString Source = TEXT(
			"int InnerScript(int v) { return v + 5; }\n"
			"int MidScript(int v) { return CallInner(v) + 1; }\n"
			"int ThrowScript() { int z = 0; return 10 / z; }\n"
			"int OuterScript(int seed) {\n"
			"    int a = CallMid(seed);\n"
			"    int b = CallThrowing();\n"
			"    return a + b;\n"
			"}\n");

		FSourceExecutionInput Input(Source, HostFixture.Context, HostFixture.Set.Get());
		asCBuilder Builder(Input.Sources, Input.Options);
		{
			INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder)));
			REQUIRE(Builder.RunThrough());
		}

		FNestedStateHost Host;
		Host.MidFunc = FindSourceFunction(Builder, "MidScript");
		Host.InnerFunc = FindSourceFunction(Builder, "InnerScript");
		Host.ThrowFunc = FindSourceFunction(Builder, "ThrowScript");
		asCScriptFunction* OuterFn = FindSourceFunction(Builder, "OuterScript");
		REQUIRE(Host.MidFunc != nullptr);
		REQUIRE(Host.InnerFunc != nullptr);
		REQUIRE(Host.ThrowFunc != nullptr);
		REQUIRE(OuterFn != nullptr);

		FNativeEngineOwner Engine;
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(HostFixture.Set)) == asERegistrationResult::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(CallMidFn->GetStableKey(), asFUNCTION(InvokeNestedMid), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(CallInnerFn->GetStableKey(), asFUNCTION(InvokeNestedInner), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(Engine.Ptr->BindNativeFunction(CallThrowFn->GetStableKey(), asFUNCTION(InvokeNestedThrowing), asCALL_GENERIC) == asEByteCodeLinkStatus::Succeeded);
		REQUIRE(RegisterCompiledDefinitions(*Engine.Ptr, Builder, true) == asERegistrationResult::Succeeded);

		GNestedHost = &Host;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE(Context != nullptr);
		REQUIRE(Context->Prepare(OuterFn) == asSUCCESS);
		Context->SetArgDWord(0, 4);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		GNestedHost = nullptr;

		// seed=4 -> CallMid(4) calls MidScript(14) -> CallInner(14) calls InnerScript(28) -> 33 -> +1 = 34
		// CallThrowing catches inner exception via PopState and returns 777 -> total = 811
		CHECK(Host.InnerResult == 33);
		CHECK(Host.bThrowCaughtByPopState);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 811);

		Context->Release();
	}
}
