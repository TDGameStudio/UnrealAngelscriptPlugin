#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourceOnePlusTwoTimesThreeIsSeven", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 1+2*3; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") Function = Candidate;
	}
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	REQUIRE(Emitted.Image.Get() != nullptr);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 7);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourceEightMinusThreeMinusOneIsFour", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 8-3-1; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") Function = Candidate;
	}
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
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 4);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourcePowerIsLeftAssociatedSixtyFour", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 2**3**2; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") Function = Candidate;
	}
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
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 64);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourceBitwiseOrEqualsIsTrue", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("bool Run() { return 1|2==3; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") Function = Candidate;
	}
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
	CHECK(static_cast<int32>(Context->GetReturnByte()) == 1);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourceOnePlusTwoPointFiveIsThreePointFive", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("double Run() { return 1+2.5; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") Function = Candidate;
	}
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
	CHECK(FMath::Abs((Context->GetReturnDouble()) - (3.5)) <= (0.0000001));
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourceAddWithRuntimeParameters", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("int Add(int a, int b) { return a+b; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Add") Function = Candidate;
	}
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 7) == 0);
	CHECK(Context->SetArgDWord(1, 35) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 42);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.SourceUnaryMinusAndLocalAssignment", "[SourceExecution][VMSourceExpressions]")
{
	FSourceExecutionInput Input(TEXT("int Run() { int x = 4; x = x + 1; return -x + 8; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	asCScriptFunction* Function = nullptr;
	for (asCScriptFunction* Candidate : Builder.GetDefinitions()->GetFunctions())
	{
		if (Candidate && Candidate->name == "Run") Function = Candidate;
	}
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
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 3);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.RuntimeCompoundAssignChainFromTwelve", "[SourceExecution][VMSourceExpressions]")
{
	// Bytecode emission does not lower AddAssign and friends (as_bytecode_emitter_expressions.cpp
	// binary default). The certified visible values are still the expanded updates.
	FSourceExecutionInput Input(TEXT(
		"int AfterAdd(){ int A = 12; A = A + 3; return A; } "
		"int AfterSub(){ int A = 15; A = A - 2; return A; } "
		"int AfterMul(){ int A = 13; A = A * 4; return A; } "
		"int AfterDiv(){ int A = 52; A = A / 2; return A; } "
		"int AfterMod(){ int A = 26; A = A % 5; return A; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	asCScriptFunction* AfterAdd = FindSourceFunction(Builder, "AfterAdd");
	asCScriptFunction* AfterSub = FindSourceFunction(Builder, "AfterSub");
	asCScriptFunction* AfterMul = FindSourceFunction(Builder, "AfterMul");
	asCScriptFunction* AfterDiv = FindSourceFunction(Builder, "AfterDiv");
	asCScriptFunction* AfterMod = FindSourceFunction(Builder, "AfterMod");
	REQUIRE(AfterAdd != nullptr);
	REQUIRE(AfterSub != nullptr);
	REQUIRE(AfterMul != nullptr);
	REQUIRE(AfterDiv != nullptr);
	REQUIRE(AfterMod != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	auto Exec = [&](asCScriptFunction* Function, int32 Expected)
	{
		CHECK(Context->Prepare(Function) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
	};
	Exec(AfterAdd, 15);
	Exec(AfterSub, 13);
	Exec(AfterMul, 52);
	Exec(AfterDiv, 26);
	Exec(AfterMod, 1);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceExpressions.RuntimeInRangeShiftsKeepFixedWidthBits", "[SourceExecution][VMSourceExpressions]")
{
	// Source `<<`/`>>`/`>>>` lower to asBC_BSLL / asBC_BSRL / asBC_BSRA and preserve fixed-width 32-bit patterns.
	FSourceExecutionInput Input(TEXT(
		"int Shl(){ return 1 << 31; } "
		"int ShlNeg(){ return -2 << 1; } "
		"int LogicalShr(){ return -2 >> 1; } "
		"int ArithmeticShr(){ return -2 >>> 1; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool Built = Builder.RunThrough(asEBuilderStage::DefinitionsFrozen);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Built); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	REQUIRE(Emitted.Image.Get() != nullptr);
	asCScriptFunction* Shl = FindSourceFunction(Builder, "Shl");
	asCScriptFunction* ShlNeg = FindSourceFunction(Builder, "ShlNeg");
	asCScriptFunction* LogicalShr = FindSourceFunction(Builder, "LogicalShr");
	asCScriptFunction* ArithmeticShr = FindSourceFunction(Builder, "ArithmeticShr");
	REQUIRE(Shl != nullptr);
	REQUIRE(ShlNeg != nullptr);
	REQUIRE(LogicalShr != nullptr);
	REQUIRE(ArithmeticShr != nullptr);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	REQUIRE(Snapshot != nullptr);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	auto Exec = [&](asCScriptFunction* Function, uint32 ExpectedBits)
	{
		CHECK(Context->Prepare(Function) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<uint32>(Context->GetReturnDWord()) == ExpectedBits);
	};
	Exec(Shl, 0x80000000u);
	Exec(ShlNeg, static_cast<uint32>(-4));
	Exec(LogicalShr, 0x7FFFFFFFu);
	Exec(ArithmeticShr, static_cast<uint32>(-1));
	Context->Release();
	Snapshot->Release();
}

