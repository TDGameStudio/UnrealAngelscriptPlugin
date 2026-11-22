#include "CQTest.h"
#include "as_definitions.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace LiveMethodRegistrationPrivate
{
    struct FValue { int32 Value=0; };
    static void ReadValue(asIScriptGeneric* Generic)
    {
        const auto* Self=static_cast<const FValue*>(Generic->GetObject());
        const asDWORD Extra=Generic->GetArgCount()>0?Generic->GetArgDWord(0):0;
        Generic->SetReturnDWord(static_cast<asDWORD>(Self->Value)+Extra);
    }
    static void ReadDouble(asIScriptGeneric* Generic){Generic->SetReturnDouble(2.5);}
    static void NoOp(asIScriptGeneric*){}
    static void Construct(asIScriptGeneric* Generic){new(Generic->GetObject())FValue{5};}
    static void Increment(asIScriptGeneric* Generic){++static_cast<FValue*>(Generic->GetObject())->Value;}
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
    TEST_CLASS_WITH_FLAGS(LiveMethodRegistration,"Angelscript.UnitTest.NativeEngine.Registration",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    {
        TEST_METHOD(DuplicateMethodRejectsBeforeMetadataPublicationAndKeepsOriginalCallable)
        {
            FEngineOwner Owner;ASSERT_THAT(IsNotNull(Owner.Engine));
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int FirstId=Owner.Engine->RegisterObjectMethod("MethodValue","int Read(int Value)",asFUNCTION(ReadValue),asCALL_GENERIC);ASSERT_THAT(IsTrue(FirstId>=0));
            auto* Type=static_cast<asCObjectType*>(Owner.Engine->GetTypeInfoByName("MethodValue"));ASSERT_THAT(IsNotNull(Type));
            asIScriptFunction* First=Owner.Engine->GetFunctionById(FirstId);ASSERT_THAT(IsNotNull(First));
            const int32 Functions=Type->GetDefinitions()->GetFunctions().Num();const asUINT MethodCount=Type->GetMethodCount();
            ASSERT_THAT(AreEqual(int(asALREADY_REGISTERED),Owner.Engine->RegisterObjectMethod("MethodValue","int Read(int Renamed = 3)",asFUNCTION(ReadValue),asCALL_GENERIC)));
            ASSERT_THAT(AreEqual(int(asALREADY_REGISTERED),Owner.Engine->RegisterObjectMethod("MethodValue","double Read(int Renamed)",asFUNCTION(ReadDouble),asCALL_GENERIC)));
            ASSERT_THAT(AreEqual(Functions,Type->GetDefinitions()->GetFunctions().Num()));ASSERT_THAT(AreEqual(MethodCount,Type->GetMethodCount()));
            ASSERT_THAT(IsTrue(Owner.Engine->GetFunctionById(FirstId)==First&&Type->GetMethodByIndex(0)==First));
            FContextOwner Context{Owner.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));FValue Value{37};
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(First)));ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));ASSERT_THAT(AreEqual(0,Context.Context->SetArgDWord(0,5)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(AreEqual(asDWORD(42),Context.Context->GetReturnDWord()));
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectMethod("MethodValue","int Other()",asFUNCTION(ReadValue),asCALL_GENERIC)>=0));
        }
        TEST_METHOD(ArityParameterTypesDirectionsAndConstRemainLegalOverloads)
        {
            FEngineOwner Owner;ASSERT_THAT(IsNotNull(Owner.Engine));ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const char* Overloads[]={"int Read()","int Read() const","int Read(int Value)","int Read(float Value)"};
            int Ids[4]={};for(int32 Index=0;Index<4;++Index){Ids[Index]=Owner.Engine->RegisterObjectMethod("MethodValue",Overloads[Index],asFUNCTION(ReadValue),asCALL_GENERIC);ASSERT_THAT(IsTrue(Ids[Index]>=0));}
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectMethod("MethodValue","void Touch(int&in Value)",asFUNCTION(NoOp),asCALL_GENERIC)>=0));
            ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectMethod("MethodValue","void Touch(int&out Value)",asFUNCTION(NoOp),asCALL_GENERIC)>=0));
            auto* Type=Owner.Engine->GetTypeInfoByName("MethodValue");ASSERT_THAT(IsNotNull(Type));ASSERT_THAT(AreEqual(asUINT(6),Type->GetMethodCount()));
            ASSERT_THAT(IsTrue(Owner.Engine->GetFunctionById(Ids[1])->IsReadOnly()));ASSERT_THAT(IsFalse(Owner.Engine->GetFunctionById(Ids[0])->IsReadOnly()));
            ASSERT_THAT(AreEqual(int(asALREADY_REGISTERED),Owner.Engine->RegisterObjectMethod("MethodValue","int Read() const",asFUNCTION(ReadValue),asCALL_GENERIC)));
            ASSERT_THAT(AreEqual(asUINT(6),Type->GetMethodCount()));
            FContextOwner Context{Owner.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));FValue Value{19};
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Owner.Engine->GetFunctionById(Ids[1]))));ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(AreEqual(asDWORD(19),Context.Context->GetReturnDWord()));
        }
        TEST_METHOD(ConversionMethodsKeepReturnTypeOverloadsAndOwnerBoundaries)
        {
            FEngineOwner A,B;ASSERT_THAT(IsTrue(A.Engine!=nullptr&&B.Engine!=nullptr));
            ASSERT_THAT(IsTrue(A.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            ASSERT_THAT(IsTrue(B.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int IntId=A.Engine->RegisterObjectMethod("MethodValue","int opConv() const",asFUNCTION(ReadValue),asCALL_GENERIC);
            const int DoubleId=A.Engine->RegisterObjectMethod("MethodValue","double opConv() const",asFUNCTION(ReadDouble),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(IntId>=0&&DoubleId>=0&&IntId!=DoubleId));
            ASSERT_THAT(AreEqual(int(asALREADY_REGISTERED),A.Engine->RegisterObjectMethod("MethodValue","int opConv() const",asFUNCTION(ReadValue),asCALL_GENERIC)));
            const int OtherId=B.Engine->RegisterObjectMethod("MethodValue","int opConv() const",asFUNCTION(ReadValue),asCALL_GENERIC);ASSERT_THAT(IsTrue(OtherId>=0&&OtherId!=IntId));
            ASSERT_THAT(IsNull(B.Engine->GetFunctionById(IntId)));ASSERT_THAT(IsNull(A.Engine->GetFunctionById(OtherId)));
            FContextOwner Context{A.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));FValue Value{9};
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(A.Engine->GetFunctionById(DoubleId))));ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(IsTrue(Context.Context->GetReturnDouble()==2.5));
        }
        TEST_METHOD(OrdinaryMethodDoesNotCollideWithConstructorBehaviourName)
        {
            FEngineOwner Owner;ASSERT_THAT(IsNotNull(Owner.Engine));ASSERT_THAT(IsTrue(Owner.Engine->RegisterObjectType("MethodValue",sizeof(FValue),asOBJ_VALUE|asOBJ_POD|asOBJ_APP_CLASS)>=0));
            const int Ctor=Owner.Engine->RegisterObjectBehaviour("MethodValue",asBEHAVE_CONSTRUCT,"void f()",asFUNCTION(Construct),asCALL_GENERIC);ASSERT_THAT(IsTrue(Ctor>=0));
            const int Method=Owner.Engine->RegisterObjectMethod("MethodValue","void f()",asFUNCTION(Increment),asCALL_GENERIC);
            ASSERT_THAT(IsTrue(Method>=0,TEXT("A constructor behaviour does not occupy the ordinary method overload set")));
            FContextOwner Context{Owner.Engine->CreateContext()};ASSERT_THAT(IsNotNull(Context.Context));FValue Value{};
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Owner.Engine->GetFunctionById(Ctor))));ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(AreEqual(5,Value.Value));
            ASSERT_THAT(AreEqual(0,Context.Context->Prepare(Owner.Engine->GetFunctionById(Method))));ASSERT_THAT(AreEqual(0,Context.Context->SetObject(&Value)));
            ASSERT_THAT(AreEqual(int(asEXECUTION_FINISHED),Context.Context->Execute()));ASSERT_THAT(AreEqual(6,Value.Value));
        }
    };
}
#endif
