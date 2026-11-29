#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeNativeMemoryReaderContractTests_NativeMemoryReaderContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    struct FProgram
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;asIScriptModule* Module=nullptr;
        explicit FProgram(FAutomationTestBase& Test):Fixture(Test)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            const bool Ready=Fixture.Compile(TEXT("ASNativeMemoryReaderContracts"),TEXT("ASNativeMemoryReaderContracts.as"),TEXT(R"AS(
                int8 I8(FMemoryReader&inout R){return R.ReadInt8();}
                uint8 U8(FMemoryReader&inout R){return R.ReadUInt8();}
                int16 I16(FMemoryReader&inout R){return R.ReadInt16();}
                uint16 U16(FMemoryReader&inout R){return R.ReadUInt16();}
                int I32(FMemoryReader&inout R){return R.ReadInt32();}
                uint U32(FMemoryReader&inout R){return R.ReadUInt32();}
                int64 I64(FMemoryReader&inout R){return R.ReadInt64();}
                uint64 U64(FMemoryReader&inout R){return R.ReadUInt64();}
                float32 F32(FMemoryReader&inout R){return R.ReadFloat();}
                double F64(FMemoryReader&inout R){return R.ReadDouble();}
                uint64 Construct(const TArray<uint8>& Data,bool Swap){FMemoryReader R(Data,Swap);return R.ReadUInt64();}
                uint64 ConstructDefault(const TArray<uint8>& Data){FMemoryReader R(Data);return R.ReadUInt64();}
                int Empty(){TArray<uint8> Data;FMemoryReader R(Data);R.Seek(0);R.Skip(0);return R.TotalSize()+R.Tell()+R.ReadBytes(0).Num()+R.ReadAnsiString(0).Len();}
                int Position(FMemoryReader&inout R){R.Seek(R.TotalSize());R.Skip(0);R.Skip(-2);R.ReadUInt8();R.Seek(1);R.Skip(2);return R.Tell();}
                void BadSeek(FMemoryReader&inout R){R.Seek(999);}
                void BadSkip(FMemoryReader&inout R){R.Skip(99);}
                int Resume(FMemoryReader&inout R){return int(R.ReadUInt8());}
                TArray<uint8> Bytes(FMemoryReader&inout R,int Count){return R.ReadBytes(Count);}
                FString Ansi(FMemoryReader&inout R,int Count){return R.ReadAnsiString(Count);}
            )AS"),Observation);
            if(!Test.TestTrue(TEXT("Native reader contracts compile through actual disk Runtime"),Ready))return;
            Module=Fixture.CompiledOwner->GetScriptEngine()->GetModule("ASNativeMemoryReaderContracts");Test.TestNotNull(TEXT("Native reader contract module published"),Module);
        }
        FAngelscriptEngine* Owner(){return Module?FAngelscriptEngine::TryGetByScriptEngine(Module->GetEngine()):nullptr;}
        asIScriptFunction* Find(FAutomationTestBase& Test,const ANSICHAR* Name)
        {
            if(!Module)return nullptr;asIScriptFunction* Found=nullptr;
            for(asUINT Index=0;Index<Module->GetFunctionCount();++Index)
            {
                auto* Function=Module->GetFunctionByIndex(Index);
                if(!Function || Function->GetObjectType() || *Function->GetNamespace() || FCStringAnsi::Strcmp(Function->GetName(),Name)!=0)continue;
                if(!Test.TestNull(TEXT("Native reader function has unique global identity"),Found))return nullptr;Found=Function;
            }
            Test.TestNotNull(UTF8_TO_TCHAR(Name),Found);return Found;
        }
    };
    struct FCall
    {
        FAutomationTestBase& Test;FProgram& Program;asIScriptContext* Context=nullptr;
        FCall(FAutomationTestBase& InTest,FProgram& InProgram):Test(InTest),Program(InProgram)
        {if(Program.Module){FAngelscriptEngineScope Scope(*Program.Owner());Context=Program.Module->GetEngine()->CreateContext();Test.TestNotNull(TEXT("Actual native reader VM context"),Context);}}
        ~FCall(){if(Context){FAngelscriptEngineScope Scope(*Program.Owner());Context->Release();}}
        bool Prepare(const ANSICHAR* Name)
        {if(!Context)return false;FAngelscriptEngineScope Scope(*Program.Owner());auto* Function=Program.Find(Test,Name);return Function && Test.TestEqual(TEXT("Prepare actual native reader function"),Context->Prepare(Function),int32(asSUCCESS));}
        bool Address(void* Value){return Test.TestEqual(TEXT("Bind actual native reader/byte storage"),Context->SetArgAddress(0,Value),int32(asSUCCESS));}
        bool Run(int32 Expected=asEXECUTION_FINISHED)
        {FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Execute actual native reader call"),Context->Execute(),Expected);}
        bool Unprepare(){FAngelscriptEngineScope Scope(*Program.Owner());return Test.TestEqual(TEXT("Release native reader call state"),Context->Unprepare(),int32(asSUCCESS));}
    };
public:
    void AllSignedUnsignedAndFloatingReadsMatchNativeArchiveWithBothByteOrders()
    {
        TArray<uint8> Data;
        {FMemoryWriter Writer(Data);int8 I8=-7;uint8 U8=0xfe;int16 I16=-12345;uint16 U16=54321;int32 I32=MIN_int32+1;uint32 U32=0xf1234567u;int64 I64=-0x1234567890abcdeLL;uint64 U64=0xfedcba9876543210ULL;float F32=-12.5f;double F64=3.141592653589793;Writer<<I8<<U8<<I16<<U16<<I32<<U32<<I64<<U64<<F32<<F64;}
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(bool Swap:{false,true})
        {
            FMemoryReader Native(Data),Script(Data);Native.SetByteSwapping(Swap);Script.SetByteSwapping(Swap);
            const ANSICHAR* Names[]={"I8","U8","I16","U16","I32","U32","I64","U64","F32","F64"};
            for(int32 Index=0;Index<10;++Index)
            {
                if(!Call.Prepare(Names[Index]) || !Call.Address(&Script) || !Call.Run())return;
                switch(Index)
                {
                    case 0:{int8 Value=0;Native<<Value;ASSERT_THAT(AreEqual(int32(Value),int32(int8(Call.Context->GetReturnByte()))));break;}
                    case 1:{uint8 Value=0;Native<<Value;ASSERT_THAT(AreEqual(uint32(Value),uint32(Call.Context->GetReturnByte())));break;}
                    case 2:{int16 Value=0;Native<<Value;ASSERT_THAT(AreEqual(int32(Value),int32(int16(Call.Context->GetReturnWord()))));break;}
                    case 3:{uint16 Value=0;Native<<Value;ASSERT_THAT(AreEqual(uint32(Value),uint32(Call.Context->GetReturnWord())));break;}
                    case 4:{int32 Value=0;Native<<Value;ASSERT_THAT(AreEqual(Value,int32(Call.Context->GetReturnDWord())));break;}
                    case 5:{uint32 Value=0;Native<<Value;ASSERT_THAT(AreEqual(Value,uint32(Call.Context->GetReturnDWord())));break;}
                    case 6:{int64 Value=0;Native<<Value;ASSERT_THAT(IsTrue(Value==int64(Call.Context->GetReturnQWord())));break;}
                    case 7:{uint64 Value=0;Native<<Value;ASSERT_THAT(IsTrue(Value==uint64(Call.Context->GetReturnQWord())));break;}
                    case 8:{float Value=0;Native<<Value;float Actual=Call.Context->GetReturnFloat();uint32 ExpectedBits=0,ActualBits=0;FMemory::Memcpy(&ExpectedBits,&Value,sizeof(Value));FMemory::Memcpy(&ActualBits,&Actual,sizeof(Actual));ASSERT_THAT(IsTrue(ExpectedBits==ActualBits));break;}
                    case 9:{double Value=0;Native<<Value;double Actual=Call.Context->GetReturnDouble();uint64 ExpectedBits=0,ActualBits=0;FMemory::Memcpy(&ExpectedBits,&Value,sizeof(Value));FMemory::Memcpy(&ActualBits,&Actual,sizeof(Actual));ASSERT_THAT(IsTrue(ExpectedBits==ActualBits));break;}
                }
                ASSERT_THAT(IsTrue(Native.Tell()==Script.Tell()));ASSERT_THAT(IsTrue(Call.Unprepare()));
            }
            ASSERT_THAT(IsTrue(Script.Tell()==Data.Num()));
        }
    }
    void ConstructorDefaultSwapFlagAndEmptyZeroLengthReadsMatchNative()
    {
        TArray<uint8> Data{0x10,0x32,0x54,0x76,0x98,0xba,0xdc,0xfe};FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        for(bool Swap:{false,true})
        {
            FMemoryReader Native(Data);Native.SetByteSwapping(Swap);uint64 Expected=0;Native<<Expected;
            if(!Call.Prepare("Construct") || !Call.Address(&Data) || !TestRunner->TestEqual(TEXT("Explicit constructor byte-swap flag"),Call.Context->SetArgByte(1,Swap?1:0),int32(asSUCCESS)) || !Call.Run())return;
            ASSERT_THAT(IsTrue(uint64(Call.Context->GetReturnQWord())==Expected));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
        FMemoryReader Native(Data);uint64 Expected=0;Native<<Expected;
        if(!Call.Prepare("ConstructDefault") || !Call.Address(&Data) || !Call.Run())return;ASSERT_THAT(IsTrue(uint64(Call.Context->GetReturnQWord())==Expected));ASSERT_THAT(IsTrue(Call.Unprepare()));
        if(!Call.Prepare("Empty") || !Call.Run())return;ASSERT_THAT(AreEqual(0,int32(Call.Context->GetReturnDWord())));
    }
    void ValidPositionBoundariesAndRejectedUpperBoundsPreserveCursorAndContextCanRetry()
    {
        TArray<uint8> Data{0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88};FMemoryReader Native(Data),Script(Data);
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        Native.Seek(Native.TotalSize());Native.Seek(Native.Tell()-2);uint8 Discard=0;Native<<Discard;Native.Seek(1);Native.Seek(Native.Tell()+2);
        if(!Call.Prepare("Position") || !Call.Address(&Script) || !Call.Run())return;ASSERT_THAT(IsTrue(Script.Tell()==Native.Tell()));ASSERT_THAT(AreEqual(int32(Native.Tell()),int32(Call.Context->GetReturnDWord())));ASSERT_THAT(IsTrue(Call.Unprepare()));
        for(const ANSICHAR* Name:{"BadSeek","BadSkip"})
        {
            Script.Seek(2);if(!Call.Prepare(Name) || !Call.Address(&Script) || !Call.Run(asEXECUTION_EXCEPTION))return;
            ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Call.Context->GetExceptionString())).Contains(TEXT("Skipping past array bounds"))));ASSERT_THAT(IsTrue(Script.Tell()==2));ASSERT_THAT(IsTrue(Call.Unprepare()));
            if(!Call.Prepare("Resume") || !Call.Address(&Script) || !Call.Run())return;ASSERT_THAT(AreEqual(int32(Data[2]),int32(Call.Context->GetReturnDWord())));ASSERT_THAT(IsTrue(Script.Tell()==3));ASSERT_THAT(IsTrue(Call.Unprepare()));
        }
    }
    void ByteArrayAndCountedAnsiResultsRetainExactContentsAfterCallCleanup()
    {
        TArray<uint8> Data{uint8('A'),0,uint8('C'),uint8('\n'),uint8('Z')};FMemoryReader Script(Data);
        FProgram Program(*TestRunner);ASSERT_THAT(IsNotNull(Program.Module));if(!Program.Module)return;FCall Call(*TestRunner,Program);
        const auto* Function=static_cast<const asCScriptFunction*>(Program.Find(*TestRunner,"Bytes"));ASSERT_THAT(IsNotNull(Function));if(!Function)return;ASSERT_THAT(IsFalse(Function->returnType.IsReference()));
        if(!Call.Prepare("Bytes") || !Call.Address(&Script) || !TestRunner->TestEqual(TEXT("Exact byte count"),Call.Context->SetArgDWord(1,Data.Num()),int32(asSUCCESS)) || !Call.Run())return;
        const auto* ReturnedBytes=static_cast<const TArray<uint8>*>(Call.Context->GetReturnObject());ASSERT_THAT(IsNotNull(ReturnedBytes));if(!ReturnedBytes)return;TArray<uint8> Bytes=*ReturnedBytes;
        ASSERT_THAT(IsTrue(Call.Unprepare()));ASSERT_THAT(IsTrue(Bytes==Data));ASSERT_THAT(IsTrue(Script.Tell()==Data.Num()));Script.Seek(0);
        if(!Call.Prepare("Ansi") || !Call.Address(&Script) || !TestRunner->TestEqual(TEXT("Exact ANSI byte count"),Call.Context->SetArgDWord(1,Data.Num()),int32(asSUCCESS)) || !Call.Run())return;
        const auto* ReturnedString=static_cast<const FString*>(Call.Context->GetReturnObject());ASSERT_THAT(IsNotNull(ReturnedString));if(!ReturnedString)return;FString Actual=*ReturnedString;
        FMemoryReader Native(Data);TArray<ANSICHAR> Buffer;Buffer.SetNumUninitialized(Data.Num());Native.Serialize(Buffer.GetData(),Buffer.Num());const FString Expected(Buffer.Num(),StringCast<TCHAR>(Buffer.GetData(),Buffer.Num()).Get());
        ASSERT_THAT(IsTrue(Call.Unprepare()));ASSERT_THAT(AreEqual(Expected.Len(),Actual.Len()));ASSERT_THAT(AreEqual(5,Actual.Len()));
        for(int32 Index=0;Index<FMath::Min(Expected.Len(),Actual.Len());++Index)ASSERT_THAT(IsTrue(Expected[Index]==Actual[Index]));ASSERT_THAT(IsTrue(Script.Tell()==Native.Tell()));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeMemoryReaderContracts.AllSignedUnsignedAndFloatingReadsMatchNativeArchiveWithBothByteOrders", "[Bindings][NativeMemoryReaderContracts]")
{
	FBindFixture_RuntimeNativeMemoryReaderContractTests_NativeMemoryReaderContracts_0 FixtureInstance;
	FixtureInstance.AllSignedUnsignedAndFloatingReadsMatchNativeArchiveWithBothByteOrders();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMemoryReaderContracts.ConstructorDefaultSwapFlagAndEmptyZeroLengthReadsMatchNative", "[Bindings][NativeMemoryReaderContracts]")
{
	FBindFixture_RuntimeNativeMemoryReaderContractTests_NativeMemoryReaderContracts_0 FixtureInstance;
	FixtureInstance.ConstructorDefaultSwapFlagAndEmptyZeroLengthReadsMatchNative();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMemoryReaderContracts.ValidPositionBoundariesAndRejectedUpperBoundsPreserveCursorAndContextCanRetry", "[Bindings][NativeMemoryReaderContracts]")
{
	FBindFixture_RuntimeNativeMemoryReaderContractTests_NativeMemoryReaderContracts_0 FixtureInstance;
	FixtureInstance.ValidPositionBoundariesAndRejectedUpperBoundsPreserveCursorAndContextCanRetry();
}
TEST_CASE("AngelscriptBind.Bindings.NativeMemoryReaderContracts.ByteArrayAndCountedAnsiResultsRetainExactContentsAfterCallCleanup", "[Bindings][NativeMemoryReaderContracts]")
{
	FBindFixture_RuntimeNativeMemoryReaderContractTests_NativeMemoryReaderContracts_0 FixtureInstance;
	FixtureInstance.ByteArrayAndCountedAnsiResultsRetainExactContentsAfterCallCleanup();
}

#endif
