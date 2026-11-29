#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "as_scriptfunction.h"


namespace VMSourceNumericPrivate
{
	bool FunctionHasOpcode(const asCByteCodeImage& Image, asEBCInstr Opcode)
	{
		for (const asSByteCodeFunctionBody& Body : Image.GetFunctions())
		{
			for (const asSByteCodeInstruction& Instruction : Body.Instructions)
			{
				if (Instruction.Opcode == Opcode)
				{
					return true;
				}
			}
		}
		return false;
	}

	asUINT MaxFrameSize(const asCByteCodeImage& Image)
	{
		asUINT Max = 0;
		for (const asSByteCodeFunctionBody& Body : Image.GetFunctions())
		{
			Max = FMath::Max(Max, Body.FrameSize);
		}
		return Max;
	}
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.DoubleSubtractLiteralEmitsSubdNotAddd", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("double Run() { return 8.5-2.0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	REQUIRE(Emitted.Image.Get() != nullptr);
	CHECK(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_SUBd));
	CHECK_FALSE(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_ADDd));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	REQUIRE(Function != nullptr);
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(6.5 == Context->GetReturnDouble());
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.DoubleMultiplyLiteralEmitsMuldNotAddd", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("double Run() { return 2.5*4.0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_MULd));
	CHECK_FALSE(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_ADDd));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(10.0 == Context->GetReturnDouble());
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.DoubleDivideLiteralEmitsDivd", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("double Run() { return 9.0/2.0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_DIVd));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(4.5 == Context->GetReturnDouble());
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.DoubleOpsThroughParameterLocalCastAndConditional", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT(
		"double FromParams(double A, double B) { return A-B; } "
		"double FromLocals() { double A = 8.5; double B = 2.0; return A-B; } "
		"double FromCast() { return double(17)/2.0 - 2.0; } "
		"double FromConditional(bool UseSub) { return UseSub ? 8.5-2.0 : 2.5*4.0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_SUBd));
	CHECK_FALSE(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_ADDd));
	asCScriptFunction* FromParams = FindSourceFunction(Builder, "FromParams");
	asCScriptFunction* FromLocals = FindSourceFunction(Builder, "FromLocals");
	asCScriptFunction* FromCast = FindSourceFunction(Builder, "FromCast");
	asCScriptFunction* FromConditional = FindSourceFunction(Builder, "FromConditional");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(FromParams) == 0);
	CHECK(Context->SetArgDouble(0, 8.5) == 0);
	CHECK(Context->SetArgDouble(1, 2.0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(6.5 == Context->GetReturnDouble());
	CHECK(Context->Prepare(FromLocals) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(6.5 == Context->GetReturnDouble());
	CHECK(Context->Prepare(FromCast) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(6.5 == Context->GetReturnDouble());
	CHECK(Context->Prepare(FromConditional) == 0);
	CHECK(Context->SetArgByte(0, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(6.5 == Context->GetReturnDouble());
	CHECK(Context->Prepare(FromConditional) == 0);
	CHECK(Context->SetArgByte(0, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(10.0 == Context->GetReturnDouble());
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.FloatCompareAssignAndNonIntCast", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT(
		"bool Greater() { float A = 4.0; float B = 1.5; return A > B; } "
		"double Widen() { float A = 8.5; return A; } "
		"int Truncate() { return int(9.0 / 2.0); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	asCScriptFunction* Greater = FindSourceFunction(Builder, "Greater");
	asCScriptFunction* Widen = FindSourceFunction(Builder, "Widen");
	asCScriptFunction* Truncate = FindSourceFunction(Builder, "Truncate");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Greater) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnByte()) == 1);
	CHECK(Context->Prepare(Widen) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(8.5 == Context->GetReturnDouble());
	CHECK(Context->Prepare(Truncate) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 4);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.Int64Above32BitsPreserved", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("int64 Run() { int64 A = 4294967296; return A + 1; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_ADDi64));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(4294967297LL == static_cast<int64>(Context->GetReturnQWord()));
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.UnsignedHighBitCompareAndDivide", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT(
		"bool HighGreater() { uint64 A = 9223372036854775808; return A > uint64(1); } "
		"uint64 HighDiv() { uint64 A = 9223372036854775808; return A / uint64(2); }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK((VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_CMPu64)
		|| VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_DIVu64)));
	asCScriptFunction* Greater = FindSourceFunction(Builder, "HighGreater");
	asCScriptFunction* Div = FindSourceFunction(Builder, "HighDiv");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Greater) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnByte()) == 1);
	CHECK(Context->Prepare(Div) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(4611686018427387904ULL == Context->GetReturnQWord());
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.NarrowSignExtension", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("int FromInt8() { int8 X = -1; return X; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	asCScriptFunction* Function = FindSourceFunction(Builder, "FromInt8");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == -1);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.BoolOrPreserved", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("bool Flag() { return true || false; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	asCScriptFunction* Function = FindSourceFunction(Builder, "Flag");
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

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.EnumValuePreserved", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("enum Shade { Dark = 3 } int EnumValue() { return Shade::Dark; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	asCScriptFunction* Function = FindSourceFunction(Builder, "EnumValue");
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

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.IntegerControlStillSeven", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("int Run() { return 1+2*3; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	CHECK(Builder.RunThrough());
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(VMSourceNumericPrivate::FunctionHasOpcode(*Emitted.Image, asBC_ADDi));
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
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

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.FrameAbove64DwordsExecutesWhenBudgetAllows", "[SourceExecution][VMSourceNumeric]")
{
	FString Source = TEXT("int Run() { ");
	for (int32 Index = 0; Index < 40; ++Index)
	{
		Source += FString::Printf(TEXT("int V%d = %d; "), Index, Index);
	}
	Source += TEXT("return V0 + V39; }");
	FSourceExecutionInput Input(Source);
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough(asEBuilderStage::DefinitionsFrozen)); }
	asSByteCodeEmissionOptions Options;
	Options.MaxFrameDWords = 256;
	FSessionEmission Emitted = EmitFromSession(Builder, Options);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	CHECK(VMSourceNumericPrivate::MaxFrameSize(*Emitted.Image) > 64);
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 39);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.OverBudgetFrameRejectsWithoutImage", "[SourceExecution][VMSourceNumeric]")
{
	FString Source = TEXT("int Run() { ");
	for (int32 Index = 0; Index < 40; ++Index)
	{
		Source += FString::Printf(TEXT("int V%d = %d; "), Index, Index);
	}
	Source += TEXT("return V0 + V39; }");
	FSourceExecutionInput Input(Source);
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough(asEBuilderStage::DefinitionsFrozen)); }
	asSByteCodeEmissionOptions Options;
	Options.MaxFrameDWords = 16;
	FSessionEmission Emitted = EmitFromSession(Builder, Options);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::ResourceLimit);
	CHECK(Emitted.Image.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeIntSevenAndThreeArithmetic", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT(
		"int Add(int A, int B){ return A+B; } "
		"int Sub(int A, int B){ return A-B; } "
		"int Mul(int A, int B){ return A*B; } "
		"int Div(int A, int B){ return A/B; } "
		"int Mod(int A, int B){ return A%B; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Add = FindSourceFunction(Builder, "Add");
	asCScriptFunction* Sub = FindSourceFunction(Builder, "Sub");
	asCScriptFunction* Mul = FindSourceFunction(Builder, "Mul");
	asCScriptFunction* Div = FindSourceFunction(Builder, "Div");
	asCScriptFunction* Mod = FindSourceFunction(Builder, "Mod");
	REQUIRE(Add != nullptr);
	REQUIRE(Sub != nullptr);
	REQUIRE(Mul != nullptr);
	REQUIRE(Div != nullptr);
	REQUIRE(Mod != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	auto Exec = [&](asCScriptFunction* Function, int32 Expected)
	{
		CHECK(Context->Prepare(Function) == 0);
		CHECK(Context->SetArgDWord(0, 7) == 0);
		CHECK(Context->SetArgDWord(1, 3) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected);
	};
	Exec(Add, 10);
	Exec(Sub, 4);
	Exec(Mul, 21);
	Exec(Div, 2);
	Exec(Mod, 1);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeFloatSevenPointFiveAndTwo", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT(
		"double Add(double A, double B){ return A+B; } "
		"double Sub(double A, double B){ return A-B; } "
		"double Mul(double A, double B){ return A*B; } "
		"double Div(double A, double B){ return A/B; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Add = FindSourceFunction(Builder, "Add");
	asCScriptFunction* Sub = FindSourceFunction(Builder, "Sub");
	asCScriptFunction* Mul = FindSourceFunction(Builder, "Mul");
	asCScriptFunction* Div = FindSourceFunction(Builder, "Div");
	REQUIRE(Add != nullptr);
	REQUIRE(Sub != nullptr);
	REQUIRE(Mul != nullptr);
	REQUIRE(Div != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	auto Exec = [&](asCScriptFunction* Function, double Expected)
	{
		CHECK(Context->Prepare(Function) == 0);
		CHECK(Context->SetArgDouble(0, 7.5) == 0);
		CHECK(Context->SetArgDouble(1, 2.0) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(Expected == Context->GetReturnDouble());
	};
	Exec(Add, 9.5);
	Exec(Sub, 5.5);
	Exec(Mul, 15.0);
	Exec(Div, 3.75);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeIntDivideByZeroIsException", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("int Run(int A, int B){ return A/B; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 7) == 0);
	CHECK(Context->SetArgDWord(1, 0) == 0);
	CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
	CHECK(FCStringAnsi::Strstr(Context->GetExceptionString(), "Divide by zero") != nullptr);
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 7) == 0);
	CHECK(Context->SetArgDWord(1, 1) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == 7);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeMinInt32DivNegOneOverflows", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("int Run(int A, int B){ return A/B; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, static_cast<asDWORD>(0x80000000u)) == 0);
	CHECK(Context->SetArgDWord(1, static_cast<asDWORD>(-1)) == 0);
	CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
	CHECK(FCStringAnsi::Strstr(Context->GetExceptionString(), "Overflow in integer division") != nullptr);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeSignedAddWrapsAtInt32", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("int Run(){ int A = 2147483647; return A + 1; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(static_cast<int32>(Context->GetReturnDWord()) == static_cast<int32>(0x80000000));
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeDoubleDivideByZeroIsException", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("double Run(double A, double B){ return A/B; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDouble(0, 7.5) == 0);
	CHECK(Context->SetArgDouble(1, 0.0) == 0);
	CHECK(Context->Execute() == asEXECUTION_EXCEPTION);
	CHECK(FCStringAnsi::Strstr(Context->GetExceptionString(), "Divide by zero") != nullptr);
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.RuntimeIntWidensToDoubleSeven", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("double Run(int A){ return A; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
	REQUIRE(Function != nullptr);
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Function) == 0);
	CHECK(Context->SetArgDWord(0, 7) == 0);
	CHECK(Context->Execute() == asEXECUTION_FINISHED);
	CHECK(7.0 == Context->GetReturnDouble());
	Context->Release();
	Snapshot->Release();
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNumeric.LogicalNotAndDoubleNegationExecuteForBothBooleanValues", "[SourceExecution][VMSourceNumeric]")
{
	FSourceExecutionInput Input(TEXT("bool Flip(bool Value) { return !Value; } bool Twice(bool Value) { return !!Value; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(Builder.RunThrough()); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.EmissionStatus == asEByteCodeEmissionStatus::Succeeded);
	asCScriptFunction* Flip = FindSourceFunction(Builder, "Flip");
	asCScriptFunction* DoubleNot = FindSourceFunction(Builder, "Twice");
	REQUIRE(Flip != nullptr); REQUIRE(DoubleNot != nullptr);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	for (bool Twice : {false, true}) for (asBYTE Value : {asBYTE(0), asBYTE(1)})
	{
		CHECK(Context->Prepare(Twice ? DoubleNot : Flip) == 0);
		CHECK(Context->SetArgByte(0, Value) == 0);
		CHECK(Context->Execute() == asEXECUTION_FINISHED);
		CHECK(Context->GetReturnByte() == (Twice ? Value : asBYTE(!Value)));
	}
	Context->Release(); Snapshot->Release();
}

