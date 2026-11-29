#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "Definitions/NativeDetachedDefinitionTestSupport.h"
#include "FunctionCallers.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/AST/as_ast_projection.h"
#include "Misc/ScopeExit.h"


namespace AngelscriptNativeNarrowReturnsTests
{
    uint64 ReadNativeWide() { return (uint64(1)<<56)|uint64(2779054122); }
    bool ReadNativeBool(bool Value) { return Value; }
    uint8 ReadNativeByte(uint8 Value) { return Value; }
    uint16 ReadNativeWord(uint16 Value) { return Value; }
    double ReadNativeDouble() { return -2.5; }
    struct FNativeNarrowReturnsHost
    {
        FDetachedDefinitionFixture Fixture;
        asCDefinitionGraphLease Graph;
        template<typename F>
        bool Bind(const TCHAR* Name,eTokenType ReturnToken,TConstArrayView<asSDefinitionParameter> Parameters,F Function)
        {
            auto* Defined=Fixture.DefineFunction(Name,TEXT(""),asFUNC_SYSTEM,Fixture.Set->Primitive(ReturnToken),Parameters);
            const auto Caller=ASAutoCaller::MakeFunctionCaller(Function);
            return Defined && Fixture.Set->BindNativeFunction(*Defined,asFUNCTION(Function),asCALL_CDECL,asFunctionCaller(Caller.FuncPtr))==asEDefinitionResult::Succeeded;
        }
        bool Initialize()
        {
            asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
            Fixture.Set=asCDefinitions::Create(Options);Fixture.Scope=TEXT("vm-source-native-narrow-returns");
            asSDefinitionParameter P;P.Name="Value";P.Type=Fixture.Set->Primitive(ttBool);
            if(!Bind(TEXT("ReadBool"),ttBool,MakeArrayView(&P,1),&ReadNativeBool))return false;
            P.Type=Fixture.Set->Primitive(ttUInt8);
            if(!Bind(TEXT("ReadByte"),ttUInt8,MakeArrayView(&P,1),&ReadNativeByte))return false;
            P.Type=Fixture.Set->Primitive(ttUInt16);
            if(!Bind(TEXT("ReadWord"),ttUInt16,MakeArrayView(&P,1),&ReadNativeWord)
                ||!Bind(TEXT("ReadWide"),ttUInt64,{},&ReadNativeWide)
                ||!Bind(TEXT("ReadDouble"),ttFloat64,{},&ReadNativeDouble)
                ||!Fixture.FinalizeAndFreeze())return false;
            Graph=asCDefinitions::AdoptGraph(MoveTemp(Fixture.Set));return bool(Graph);
        }
    };
namespace VMSourceNativeNarrowReturnsTestHelpers
{
void VerifyExecution(const TCHAR* Source, int32 Expected, int32 ReturnKind = 0)
{
	FNativeNarrowReturnsHost Host; CHECK(Host.Initialize());
	FSourceExecutionInput Input(Source, Host.Fixture.Context, Host.Graph.Get()); asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough(); { INFO(TCHAR_TO_UTF8(*DescribeBuilderFailure(Builder))); CHECK(bBuilt); }
	const auto* Session = Builder.GetCompilationSession(); REQUIRE(Session != nullptr);
	asCASTProjection Projection, DecodedAST; FString Error; TArray<uint8> ASTBytes;
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	CHECK(asCASTCodec::Encode(Projection, ASTBytes) == asEASTCodecStatus::Succeeded);
	CHECK(asCASTCodec::Decode(ASTBytes, DecodedAST) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(DecodedAST));
	{ INFO(TCHAR_TO_UTF8(*Error)); CHECK(DecodedAST.ValidateIdentities(Host.Fixture.Context->GetIdentityRegistry(), Error)); }
	auto Emitted = EmitFromSession(Builder); CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	CHECK(bool(Emitted.Image)); TArray<uint8> Bytes; TUniquePtr<asCByteCodeImage> Decoded;
	CHECK(asCByteCodeImageCodec::Encode(*Emitted.Image, Bytes) == asEByteCodeImageStatus::Succeeded);
	CHECK(asCByteCodeImageCodec::Decode(Bytes, Decoded) == asEByteCodeImageStatus::Succeeded); Emitted.Image = MoveTemp(Decoded);
	auto* Run = FindSourceFunction(Builder, "Run"); REQUIRE(Run != nullptr); FNativeEngineOwner Engine;
	CHECK(Engine.Ptr->InjectDefinitions(*Host.Graph) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr; CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	auto* Context = Engine.Ptr->CreateContext(); ON_SCOPE_EXIT { Context->Release(); Snapshot->Release(); };
	CHECK(Context->Prepare(Run) == 0); CHECK(Context->Execute() == asEXECUTION_FINISHED);
	if(ReturnKind==1) { CHECK(static_cast<uint64>(Context->GetReturnQWord()) == ReadNativeWide()); }
	else if(ReturnKind==2) { CHECK(Context->GetReturnDouble()==-2.5); }
	else { CHECK(static_cast<int32>(Context->GetReturnDWord()) == Expected); }
}



TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeNarrowReturns.FalseErasedNativeResultAfterWideCallStaysFalse", "[SourceExecution][VMSourceNativeNarrowReturns]")
{
 VerifyExecution(TEXT("int Run(){uint64 Previous=ReadWide(); if(ReadBool(false))return 1; if(!ReadBool(true))return 2; return 42;}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeNarrowReturns.ByteAndWordErasedResultsIgnorePreviousWideBits", "[SourceExecution][VMSourceNativeNarrowReturns]")
{
 VerifyExecution(TEXT("int Run(){uint64 Previous=ReadWide(); uint8 Byte=ReadByte(7); Previous=ReadWide(); uint16 Word=ReadWord(35); return int(Byte)+int(Word);}"),42);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceNativeNarrowReturns.FullWidthErasedResultsKeepAllTheirBits", "[SourceExecution][VMSourceNativeNarrowReturns]")
{
 VerifyExecution(TEXT("uint64 Run(){return ReadWide();}"),42,1); VerifyExecution(TEXT("double Run(){return ReadDouble();}"),42,2);
}
}

}
