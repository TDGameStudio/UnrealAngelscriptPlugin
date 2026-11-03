#pragma once
#include "AngelscriptBinds.h"
#include "Binds/Bind_Delegates.h"
#include "UObject/UnrealType.h"
#include "UObject/SparseDelegate.h"

// Sparse events keep their invocation lists in the native owning object's storage.
namespace AngelscriptNativeSparseDelegateBinds
{
    template<typename Delegate,typename Owner> struct TEvent
    {
        static USparseDelegateFunction*& Signature(){static USparseDelegateFunction* Value=nullptr;return Value;}
        static void Declare(FAngelscriptBinds& Binds,const TCHAR* Name,const TCHAR* PropertyName)
        {
            static_assert(TIsDerivedFrom<Delegate,FSparseDelegate>::Value);
            const auto* Property=FindFProperty<FMulticastSparseDelegateProperty>(Owner::StaticClass(),PropertyName);
            check(Property&&Property->SignatureFunction);
            Signature()=CastChecked<USparseDelegateFunction>(Property->SignatureFunction);
            Binds.RegisterTypeForTarget(MakeShared<FScriptSparseDelegateType>(FString(Name),Signature()));
            Binds.ValueClassForTarget<Delegate>(FString(Name),{});
        }
        static void Construct(Delegate* Self){new(Self)Delegate();}
        static void Destruct(Delegate* Self){Self->~Delegate();}
        static bool IsBound(const Delegate* Self){return Self->IsBound();}
        static void Clear(Delegate* Self){Self->Clear();}
        static void AddUFunction(Delegate* Self,UObject* Target,const FName& Function)
        {
            FScriptDelegate Bound;
            FAngelscriptDelegateOperations::BindUFunction_Signature(&Bound,Target,Function,Signature());
            if(Bound.IsBound())Self->AddUnique(MoveTemp(Bound));
        }
        static void Unbind(Delegate* Self,UObject* Target,const FName& Function){Self->Remove(Target,Function);}
        static void UnbindObject(Delegate* Self,UObject* Target){Self->RemoveAll(Target);}
        static void Bind(FAngelscriptBinds& Binds,const TCHAR* Name)
        {
            auto Event=Binds.ExistingClassForTarget(FString(Name));
            Event.Constructor("void f()",&Construct);
            Event.Destructor("void f()",&Destruct);
            Event.Method("bool IsBound() const",&IsBound);
            Event.Method("void Clear()",&Clear);
            Event.Method("void AddUFunction(const UObject Object,const FName& FunctionName)",&AddUFunction);
            Event.Method("void Unbind(UObject Object,const FName& FunctionName)",&Unbind);
            Event.Method("void UnbindObject(UObject Object)",&UnbindObject);
        }
    };
}
