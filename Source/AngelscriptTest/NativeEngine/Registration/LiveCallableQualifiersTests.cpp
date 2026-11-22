#include "CQTest.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace LiveCallableQualifiersPrivate
{
    struct FValue { int32 Value=0; };
    static void ReadValue(asIScriptGeneric* Generic)
    {
        Generic->SetReturnDWord(static_cast<asDWORD>(static_cast<FValue*>(Generic->GetObject())->Value));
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
    TEST_CLASS_WITH_FLAGS(LiveCallableQualifiers,"Angelscript.UnitTest.NativeEngine.Registration",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(ConstMethodMetadataAndActualCallPreserveQualifier)
        {
            FEngineOwner Owner;
            ASSERT_THAT(IsNotNull(Owner.Engine));
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectType("QualifierValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int Id=Owner.Engine->RegisterObjectMethod("QualifierValue","int Read() const",asFUNCTION(ReadValue),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(Id>=0));
            asITypeInfo* Type=Owner.Engine->GetTypeInfoByName("QualifierValue");
            ASSERT_THAT(IsNotNull(Type));
            ASSERT_THAT(AreEqual(asUINT(1),Type->GetMethodCount()));
            asIScriptFunction* Function=Type->GetMethodByIndex(0);
            ASSERT_THAT(IsNotNull(Function));
            ASSERT_THAT(IsTrue(Function==Owner.Engine->GetFunctionById(Id)&&Function->GetObjectType()==Type));
            ASSERT_THAT(IsTrue(Function->IsReadOnly(),TEXT("Live registration must retain the declared trailing const qualifier")));
            ASSERT_THAT(AreEqual(asTYPEID_INT32,Function->GetReturnTypeId()));
            ASSERT_THAT(AreEqual(asUINT(0),Function->GetParamCount()));
            FContextOwner Context{Owner.Engine->CreateContext()};
            ASSERT_THAT(IsNotNull(Context.Context));
            FValue Value{42};
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Function)));
            ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));
            ASSERT_THAT(AreEqual(asDWORD(42),Context.Context->GetReturnDWord()));
            ASSERT_THAT(AreEqual(42,Value.Value));
        }
        TEST_METHOD(NonConstMethodRemainsMutableAndMetadataStaysOwnerLocal)
        {
            FEngineOwner A,B;
            ASSERT_THAT(IsNotNull(A.Engine));ASSERT_THAT(IsNotNull(B.Engine));
            ASSERT_THAT(IsTrue(A.Engine->RegisterObjectType("QualifierValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            ASSERT_THAT(IsTrue(B.Engine->RegisterObjectType("QualifierValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int Id=A.Engine->RegisterObjectMethod("QualifierValue","int Read()",asFUNCTION(ReadValue),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(Id>=0));
            asITypeInfo* TypeA=A.Engine->GetTypeInfoByName("QualifierValue"),*TypeB=B.Engine->GetTypeInfoByName("QualifierValue");
            ASSERT_THAT(IsTrue(TypeA!=nullptr&&TypeB!=nullptr&&TypeA!=TypeB));
            asIScriptFunction* Function=TypeA->GetMethodByIndex(0);
            ASSERT_THAT(IsTrue(Function!=nullptr&&Function==A.Engine->GetFunctionById(Id)&&Function->GetEngine()==A.Engine));
            ASSERT_THAT(IsFalse(Function->IsReadOnly()));
            ASSERT_THAT(AreEqual(asUINT(0),TypeB->GetMethodCount()));
            ASSERT_THAT(IsNull(B.Engine->GetFunctionById(Id)));
            FContextOwner Context{A.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));
            FValue Value{73};
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Function)));
            ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));
            ASSERT_THAT(AreEqual(asDWORD(73),Context.Context->GetReturnDWord()));
        }
    };
}
#endif
