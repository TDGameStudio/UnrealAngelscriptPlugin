#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"


namespace VMSourceControlFlowTestHelpers
{
asCScriptFunction* FindRun(asCBuilder& Builder)
{
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") return Candidate;
	}
	return nullptr;
}



TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceIfElseSelectsBranch", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT("int Run(int x) { if (x == 1) return 1; else if (x == 2) return 2; else return 3; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindRun(Builder);
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 2) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 2);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 9) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 3);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceWhileSumOneToTenIsFiftyFive", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT("int Run() { int i = 1; int sum = 0; while (i <= 10) { sum = sum + i; i = i + 1; } return sum; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindRun(Builder);
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 55);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceForSkipTwoBreakFiveGivesEight", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int Run() { int s = 0; for (int i = 0; i <= 5; i = i + 1) { if (i == 2) continue; if (i == 5) break; s = s + i; } return s; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindRun(Builder);
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 8);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceWhileZeroVersusDoOnce", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int WhileZero() { int n = 0; while (false) { n = n + 1; } return n; } "
		"int DoOnce() { int n = 0; do { n = n + 1; } while (false); return n; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* WhileZero = FindSourceFunction(Builder, "WhileZero");
	asCScriptFunction* DoOnce = FindSourceFunction(Builder, "DoOnce");
	REQUIRE(WhileZero != nullptr);
	REQUIRE(DoOnce != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(WhileZero) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 0);
	CHECK(Context->Prepare(DoOnce) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceSwitchFallthroughAndDefault", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int Run(int x) { int s = 0; switch (x) { case 1: s = s + 1; fallthrough; case 2: s = s + 2; break; default: s = s + 4; } return s; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindRun(Builder);
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 3);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 2) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 2);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 9) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 4);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceLazyAndOrTernarySkipSideEffects", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int AndCount(int flag) { int c = 0; bool t = (flag != 0) && ((c = c + 1) == 1); return c; } "
		"int OrCount(int flag) { int c = 0; bool t = (flag != 0) || ((c = c + 1) == 1); return c; } "
		"int TernaryCount(int flag) { int c = 0; int r = flag != 0 ? (c = 1) : (c = 2); return c; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* AndCount = FindSourceFunction(Builder, "AndCount");
	asCScriptFunction* OrCount = FindSourceFunction(Builder, "OrCount");
	asCScriptFunction* TernaryCount = FindSourceFunction(Builder, "TernaryCount");
	REQUIRE(AndCount != nullptr);
	REQUIRE(OrCount != nullptr);
	REQUIRE(TernaryCount != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(AndCount) == 0);
	CHECK(Context->SetArgDWord(0, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 0);
	CHECK(Context->Prepare(AndCount) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	CHECK(Context->Prepare(OrCount) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 0);
	CHECK(Context->Prepare(OrCount) == 0);
	CHECK(Context->SetArgDWord(0, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	CHECK(Context->Prepare(TernaryCount) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 1);
	CHECK(Context->Prepare(TernaryCount) == 0);
	CHECK(Context->SetArgDWord(0, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 2);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.SourceLazyAndSkipsZeroDivisor", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int Run(int flag) { int z = 0; bool t = (flag != 0) && ((1 / z) == 1); return t ? 1 : 0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = FindRun(Builder);
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 0);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.RuntimeN4LoopsSumZeroToThree", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int WhileSum(int N){ int I = 0; int S = 0; while (I < N) { S = S + I; I = I + 1; } return S; } "
		"int DoSum(int N){ int I = 0; int S = 0; do { S = S + I; I = I + 1; } while (I < N); return S; } "
		"int ForSum(int N){ int S = 0; for (int I = 0; I < N; I = I + 1) { S = S + I; } return S; } "
		"int OmittedFor(int N){ int I = 0; int S = 0; for (; I < N;) { S = S + I; I = I + 1; } return S; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* WhileSum = FindSourceFunction(Builder, "WhileSum");
	asCScriptFunction* DoSum = FindSourceFunction(Builder, "DoSum");
	asCScriptFunction* ForSum = FindSourceFunction(Builder, "ForSum");
	asCScriptFunction* OmittedFor = FindSourceFunction(Builder, "OmittedFor");
	REQUIRE(WhileSum != nullptr);
	REQUIRE(DoSum != nullptr);
	REQUIRE(ForSum != nullptr);
	REQUIRE(OmittedFor != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	auto Exec = [&](asCScriptFunction* Function)
	{
		CHECK(Context->Prepare(Function) == 0);
		CHECK(Context->SetArgDWord(0, 4) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == 6);
	};
	Exec(WhileSum);
	Exec(DoSum);
	Exec(ForSum);
	Exec(OmittedFor);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.RuntimeCommaKeepsLeftToRightLastValue", "[SourceExecution][VMSourceControlFlow]")
{
	// ParseExpression has no comma operator. The product's comma form is
	// for-increment lists (as_parser_statements.cpp) plus multi-declarators.
	FSourceExecutionInput Input(TEXT(
		"int IncrementList(){ int A = 0; int B = 0; for (int I = 0; I < 1; A = 1, A = A + 2, B = A + 4, I = I + 1) {} return B * 10 + A; } "
		"int MultiDecl(){ int First = 1, Second = First + 2; return Second * 10 + First; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* IncrementList = FindSourceFunction(Builder, "IncrementList");
	asCScriptFunction* MultiDecl = FindSourceFunction(Builder, "MultiDecl");
	REQUIRE(IncrementList != nullptr);
	REQUIRE(MultiDecl != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(IncrementList) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 73);
	CHECK(Context->Prepare(MultiDecl) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 31);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceControlFlow.RuntimeEarlyReturnSkipsLaterMark", "[SourceExecution][VMSourceControlFlow]")
{
	FSourceExecutionInput Input(TEXT(
		"int Run(){ int C = 0; if (true) return C; C = 9; return C; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 0);
	Context->Release();
	Snapshot->Release();
}
}

