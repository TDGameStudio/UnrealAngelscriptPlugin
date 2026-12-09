#include "AngelscriptBinds.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UPhysicsConstraintComponent_NativeMethods(
    TEXT("UPhysicsConstraintComponent.NativeMethods"), EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Constraint=Binds.ExistingClassForTarget("UPhysicsConstraintComponent");
#if !WITH_UHT_ENGINE_BINDING
        Constraint.Method("void SetConstrainedComponents(UPrimitiveComponent Component1, FName BoneName1, UPrimitiveComponent Component2, FName BoneName2)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetConstrainedComponents));
#endif
        Constraint.Method("void GetConstrainedComponents(UPrimitiveComponent& OutComponent1, FName& OutBoneName1, UPrimitiveComponent& OutComponent2, FName& OutBoneName2)",METHOD_TRIVIAL(UPhysicsConstraintComponent,GetConstrainedComponents));
        Constraint.Method("void SetLinearXLimit(ELinearConstraintMotion ConstraintType, float32 LimitSize)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetLinearXLimit));
        Constraint.Method("void SetLinearYLimit(ELinearConstraintMotion ConstraintType, float32 LimitSize)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetLinearYLimit));
        Constraint.Method("void SetLinearZLimit(ELinearConstraintMotion ConstraintType, float32 LimitSize)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetLinearZLimit));
        Constraint.Method("void SetAngularSwing1Limit(EAngularConstraintMotion MotionType, float32 Swing1LimitAngle)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetAngularSwing1Limit));
        Constraint.Method("void SetAngularSwing2Limit(EAngularConstraintMotion MotionType, float32 Swing2LimitAngle)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetAngularSwing2Limit));
        Constraint.Method("void SetAngularTwistLimit(EAngularConstraintMotion ConstraintType, float32 TwistLimitAngle)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetAngularTwistLimit));
#if !WITH_UHT_ENGINE_BINDING
        Constraint.Method("void SetLinearPositionDrive(bool bEnableDriveX, bool bEnableDriveY, bool bEnableDriveZ)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetLinearPositionDrive));
        Constraint.Method("void SetLinearPositionTarget(const FVector& InPosTarget)",METHOD_TRIVIAL(UPhysicsConstraintComponent,SetLinearPositionTarget));
        Constraint.Method("void BreakConstraint()",METHOD_TRIVIAL(UPhysicsConstraintComponent,BreakConstraint));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UPhysicsConstraintComponent() { return 1; } }
