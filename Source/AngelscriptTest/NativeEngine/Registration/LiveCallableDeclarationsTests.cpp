#include "CQTest.h"
#include "as_generic.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace LiveCallableDeclarationsPrivate
{
    struct FValue { int32 Value=0; };
    static void ReadValue(asIScriptGeneric* Generic)
    {
        Generic->SetReturnDWord(static_cast<asDWORD>(static_cast<const FValue*>(Generic->GetArgAddress(0))->Value));
    }
    static void AddValues(asIScriptGeneric* Generic)
    {
        Generic->SetReturnDWord(Generic->GetArgDWord(0)+Generic->GetArgDWord(1));
    }
    struct FEngineOwner
    {
        asIScriptEngine* Engine=asCreateScriptEngine();
        ~FEngineOwner(){if(Engine)Engine->ShutDownAndRelease();}
    };
    struct FContextOwner
    {
        asIScriptContext* Context=nullptr;
        ~FContextOwner(){if(Context)Context->Release();}
    };
    TEST_CLASS_WITH_FLAGS(LiveCallableDeclarations,"Angelscript.UnitTest.NativeEngine.Registration",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(NominalReferenceQualifierAndActualVmCall)
        {
            FEngineOwner Owner;ASSERT_THAT(IsNotNull(Owner.Engine));
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectType("DeclValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int Id=Owner.Engine->RegisterGlobalFunction("int Read(const DeclValue&in Input)",asFUNCTION(ReadValue),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(Id>=0));
            auto* Function=static_cast<asCScriptFunction*>(Owner.Engine->GetFunctionById(Id));ASSERT_THAT(IsNotNull(Function));
            ASSERT_THAT(AreEqual(asUINT(1),Function->GetParamCount()));
            ASSERT_THAT(IsTrue(Function->parameterTypes[0].GetTypeInfo()==Owner.Engine->GetTypeInfoByName("DeclValue")));
            ASSERT_THAT(IsTrue(Function->parameterTypes[0].IsReference()&&Function->parameterTypes[0].IsReadOnly()));
            ASSERT_THAT(AreEqual(asDWORD(asTM_INREF),Function->inOutFlags[0]));
            FContextOwner Context{Owner.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));
            FValue Input{31};ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Function)));
            ASSERT_THAT(AreEqual(0,Context.Context->SetArgAddress(0,&Input)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));
            ASSERT_THAT(AreEqual(asDWORD(31),Context.Context->GetReturnDWord()));ASSERT_THAT(AreEqual(31,Input.Value));
        }
        TEST_METHOD(DefaultMetadataBalancesExpressionsAndRejectsMalformedInput)
        {
            FEngineOwner Owner;ASSERT_THAT(IsNotNull(Owner.Engine));
            const int Id=Owner.Engine->RegisterGlobalFunction("int Add(int A = int(1), int B = (2 + 3))",asFUNCTION(AddValues),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(Id>=0));auto* Function=static_cast<asCScriptFunction*>(Owner.Engine->GetFunctionById(Id));ASSERT_THAT(IsNotNull(Function));
            ASSERT_THAT(AreEqual(asUINT(2),Function->GetParamCount()));
            ASSERT_THAT(IsTrue(Function->defaultArgs.GetLength()==2&&Function->defaultArgs[0]!=nullptr&&Function->defaultArgs[1]!=nullptr));
            ASSERT_THAT(AreEqual(FString(TEXT("int(1)")),FString(UTF8_TO_TCHAR(Function->defaultArgs[0]->AddressOf()))));
            ASSERT_THAT(AreEqual(FString(TEXT("(2 + 3)")),FString(UTF8_TO_TCHAR(Function->defaultArgs[1]->AddressOf()))));
            const char* Invalid[]={"int Missing(int A = )","int Mismatch(int A = (1 + 2])","int Unterminated(int A = \"broken)","int UnknownType(MissingType A)"};
            const asUINT Before=Owner.Engine->GetGlobalFunctionCount();
            for(const char* Declaration:Invalid)
            {
                ASSERT_THAT(IsTrue(Owner.Engine->RegisterGlobalFunction(Declaration,asFUNCTION(AddValues),asCALL_GENERIC)<0));
                ASSERT_THAT(AreEqual(Before,Owner.Engine->GetGlobalFunctionCount()));
            }
            FContextOwner Context{Owner.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Function)));ASSERT_THAT(AreEqual(0,Context.Context->SetArgDWord(0,17)));ASSERT_THAT(AreEqual(0,Context.Context->SetArgDWord(1,25)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(AreEqual(asDWORD(42),Context.Context->GetReturnDWord()));
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterGlobalFunction("int Retry(int A, int B)",asFUNCTION(AddValues),asCALL_GENERIC)>=0));
        }
        TEST_METHOD(SameNameNominalTypesResolveOnlyInReceivingEngine)
        {
            FEngineOwner A,B;ASSERT_THAT(IsTrue(A.Engine!=nullptr&&B.Engine!=nullptr));
            ASSERT_THAT(IsTrue(A.Engine->RegisterObjectType("DeclValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            ASSERT_THAT(IsTrue(B.Engine->RegisterObjectType("DeclValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int IdA=A.Engine->RegisterGlobalFunction("int Read(const DeclValue&in Input)",asFUNCTION(ReadValue),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(IdA>=0));ASSERT_THAT(IsNull(B.Engine->GetFunctionById(IdA)));
            const int IdB=B.Engine->RegisterGlobalFunction("int Read(const DeclValue&in Input)",asFUNCTION(ReadValue),asCALL_GENERIC);ASSERT_THAT(IsTrue(IdB>=0&&IdA!=IdB));
            auto* FunctionA=static_cast<asCScriptFunction*>(A.Engine->GetFunctionById(IdA));auto* FunctionB=static_cast<asCScriptFunction*>(B.Engine->GetFunctionById(IdB));
            ASSERT_THAT(IsTrue(FunctionA!=nullptr&&FunctionB!=nullptr&&FunctionA!=FunctionB));
            ASSERT_THAT(IsTrue(FunctionA->parameterTypes[0].GetTypeInfo()==A.Engine->GetTypeInfoByName("DeclValue")));
            ASSERT_THAT(IsTrue(FunctionB->parameterTypes[0].GetTypeInfo()==B.Engine->GetTypeInfoByName("DeclValue")));
            ASSERT_THAT(IsTrue(FunctionA->parameterTypes[0].GetTypeInfo()!=FunctionB->parameterTypes[0].GetTypeInfo()));
            FContextOwner Context{B.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));
            FValue Input{57};ASSERT_THAT(AreEqual(0,Context.Context->Prepare(FunctionB)));ASSERT_THAT(AreEqual(0,Context.Context->SetArgAddress(0,&Input)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(AreEqual(asDWORD(57),Context.Context->GetReturnDWord()));
        }
    };
}
#endif
