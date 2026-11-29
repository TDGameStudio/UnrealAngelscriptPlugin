#include "Bind_FBoxSphereBounds.h"

#include "AngelscriptBinds.h"

#include "Helper_ToString.h"


/**
 * FBoxSphereBounds construction, fields, geometry, and formatting.
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                          | Purpose / parameter notes                                                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds();                                                                           | Constructs force-initialized bounds.                                                                             |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds(const FVector& InOrigin,                                                     | Constructs from origin, box half extents, and sphere radius.                                                     |
 * |     const FVector& InBoxExtent,                                                                      | @param InBoxExtent Positive half-size along each axis.                                                           |
 * |     float64 InSphereRadius);                                                                         | @param InSphereRadius Bounding radius in Unreal units.                                                           |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds(const FBox& Box, const FSphere& Sphere);                                     | Constructs bounds from explicit box and sphere.                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds(const FBoxSphereBounds3f& Bounds);                                           | Converts single-precision bounds.                                                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds(const FBox& Box);                                                            | Constructs bounds enclosing a box.                                                                               |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds(const FSphere& Sphere);                                                      | Constructs bounds enclosing a sphere.                                                                            |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds(const TArray<FVector>& Points);                                              | Constructs bounds enclosing all supplied points.                                                                 |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FVector Bounds.Origin;                                                                               | Exposes the bounds origin.                                                                                       |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FVector Bounds.BoxExtent;                                                                            | Exposes box half extents.                                                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | float64 Bounds.SphereRadius;                                                                         | Exposes sphere radius.                                                                                           |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Combined = Left + Right;                                                            | Returns bounds enclosing both operands.                                                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = Left == Right;                                                                         | Compares all bounds components exactly.                                                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | float64 Bounds.ComputeSquaredDistanceFromBoxToPoint(const FVector& Point) const;                     | Returns squared distance from the box to a point.                                                                |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBox Bounds.GetBox() const;                                                                          | Returns the bounding box.                                                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FVector Bounds.GetBoxExtrema(uint32 Extrema) const;                                                  | Returns the minimum or maximum box corner.                                                                       |
 * |                                                                                                      | @param Extrema Selects minimum or maximum native extrema.                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FSphere Bounds.GetSphere() const;                                                                    | Returns the bounding sphere.                                                                                     |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds.ExpandBy(float64 ExpandAmount) const;                                        | Expands box and sphere by an amount.                                                                             |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FBoxSphereBounds Bounds.TransformBy(const FTransform& M) const;                                      | Transforms the bounds.                                                                                           |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool FBoxSphereBounds::SpheresIntersect(const FBoxSphereBounds& A,                                   | Tests bounding-sphere intersection.                                                                              |
 * |     const FBoxSphereBounds& B,                                                                       |                                                                                                                  |
 * |     float64 Tolerance = KINDA_SMALL_NUMBER);                                                         |                                                                                                                  |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool FBoxSphereBounds::BoxesIntersect(const FBoxSphereBounds& A, const FBoxSphereBounds& B);         | Tests bounding-box intersection.                                                                                 |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString Text = f"{Bounds}";                                                                          | Formats the bounds through the shared string formatter contribution.                                             |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_FBoxSphereBounds_Type(
	TEXT("FBoxSphereBounds.Type"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Flags.bPOD = true;
		Flags.ExtraFlags |= asOBJ_BASICMATHTYPE;
		Binds.ValueClassForTarget<FBoxSphereBounds>("FBoxSphereBounds", Flags);
		Binds.RegisterTypeForTarget(MakeShared<FBoxSphereBoundsType>());
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FBoxSphereBounds_ToStringContribution(
	TEXT("FBoxSphereBounds.ToStringContribution"),
	EAngelscriptBindPhase::TypeInfrastructure,
	[](FAngelscriptBinds& Binds)
	{
		FToStringHelper::Register(Binds, TEXT("FBoxSphereBounds"), &FAngelscriptFBoxSphereBoundsBinds::AppendToString);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FBoxSphereBounds(
	TEXT("FBoxSphereBounds.Functions"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto FBoxSphereBounds_ = Binds.ExistingClassForTarget("FBoxSphereBounds");
		FBoxSphereBounds_.Constructor("void f()", &FAngelscriptFBoxSphereBoundsBinds::ConstructDefault)
			.NoDiscard()
			.NativeConstructor("FBoxSphereBounds", true, "ForceInit");
		FBoxSphereBounds_.Constructor(
			"void f(const FVector& InOrigin, const FVector& InBoxExtent, float64 InSphereRadius)",
			&FAngelscriptFBoxSphereBoundsBinds::ConstructOriginExtentRadius,
			"FBoxSphereBounds",
			true)
			.NoDiscard();
		FBoxSphereBounds_.Constructor(
			"void f(const FBox& Box, const FSphere& Sphere)",
			&FAngelscriptFBoxSphereBoundsBinds::ConstructBoxSphere,
			"FBoxSphereBounds",
			true)
			.NoDiscard();
		FBoxSphereBounds_.Constructor(
			"void f(const FBoxSphereBounds3f& Bounds)",
			&FAngelscriptFBoxSphereBoundsBinds::ConstructFromBounds3f,
			"FBoxSphereBounds",
			true)
			.NoDiscard();
		FBoxSphereBounds_.Constructor(
			"void f(const FBox& Box)",
			&FAngelscriptFBoxSphereBoundsBinds::ConstructFromBox,
			"FBoxSphereBounds",
			true)
			.NoDiscard();
		FBoxSphereBounds_.Constructor(
			"void f(const FSphere& Sphere)",
			&FAngelscriptFBoxSphereBoundsBinds::ConstructFromSphere,
			"FBoxSphereBounds",
			true)
			.NoDiscard();
		FBoxSphereBounds_.Constructor(
			"void f(const TArray<FVector>& Points)",
			&FAngelscriptFBoxSphereBoundsBinds::ConstructFromPoints)
			.NoDiscard();

		FBoxSphereBounds_.Property("FVector Origin", &FBoxSphereBounds::Origin);
		FBoxSphereBounds_.Property("FVector BoxExtent", &FBoxSphereBounds::BoxExtent);
		FBoxSphereBounds_.Property("float64 SphereRadius", &FBoxSphereBounds::SphereRadius);
		FBoxSphereBounds_.Method("FBoxSphereBounds opAdd(const FBoxSphereBounds& Other) const", METHODPR_TRIVIAL(FBoxSphereBounds, FBoxSphereBounds, operator+, (const FBoxSphereBounds&) const));
		FBoxSphereBounds_.Method("bool opEquals(const FBoxSphereBounds& Other) const", METHODPR_TRIVIAL(bool, FBoxSphereBounds, operator==, (const FBoxSphereBounds&) const));
		FBoxSphereBounds_.Method("float64 ComputeSquaredDistanceFromBoxToPoint( const FVector& Point ) const", METHODPR_TRIVIAL(double, FBoxSphereBounds, ComputeSquaredDistanceFromBoxToPoint, (const FVector&) const));
		FBoxSphereBounds_.Method("FBox GetBox() const", METHOD_TRIVIAL(FBoxSphereBounds, GetBox));
		FBoxSphereBounds_.Method("FVector GetBoxExtrema( uint32 Extrema ) const", METHODPR_TRIVIAL(FVector, FBoxSphereBounds, GetBoxExtrema, (uint32) const));
		FBoxSphereBounds_.Method("FSphere GetSphere() const", METHOD_TRIVIAL(FBoxSphereBounds, GetSphere));
		FBoxSphereBounds_.Method("FBoxSphereBounds ExpandBy( float64 ExpandAmount ) const", METHODPR_TRIVIAL(FBoxSphereBounds, FBoxSphereBounds, ExpandBy, (double) const));
		FBoxSphereBounds_.Method("FBoxSphereBounds TransformBy( const FTransform& M ) const", METHODPR_TRIVIAL(FBoxSphereBounds, FBoxSphereBounds, TransformBy, (const FTransform&) const));

		FAngelscriptBinds::FNamespace Namespace(Binds, "FBoxSphereBounds");
		Binds.BindGlobalFunctionForTarget("bool SpheresIntersect(const FBoxSphereBounds& A, const FBoxSphereBounds& B, float64 Tolerance = KINDA_SMALL_NUMBER)", FUNC_TRIVIAL(FBoxSphereBounds::SpheresIntersect)).NoDiscard();
		Binds.BindGlobalFunctionForTarget("bool BoxesIntersect(const FBoxSphereBounds& A, const FBoxSphereBounds& B)", FUNC_TRIVIAL(FBoxSphereBounds::BoxesIntersect)).NoDiscard();
	});

void FAngelscriptFBoxSphereBoundsBinds::ConstructDefault(FBoxSphereBounds* Address)
{
	new (Address) FBoxSphereBounds(ForceInit);
}

void FAngelscriptFBoxSphereBoundsBinds::ConstructOriginExtentRadius(
	FBoxSphereBounds* Address,
	const FVector& Origin,
	const FVector& BoxExtent,
	const double SphereRadius)
{
	new (Address) FBoxSphereBounds(Origin, BoxExtent, SphereRadius);
}

void FAngelscriptFBoxSphereBoundsBinds::ConstructBoxSphere(FBoxSphereBounds* Address, const FBox& Box, const FSphere& Sphere)
{
	new (Address) FBoxSphereBounds(Box, Sphere);
}

void FAngelscriptFBoxSphereBoundsBinds::ConstructFromBounds3f(FBoxSphereBounds* Address, const FBoxSphereBounds3f& Bounds)
{
	new (Address) FBoxSphereBounds(Bounds);
}

void FAngelscriptFBoxSphereBoundsBinds::ConstructFromBox(FBoxSphereBounds* Address, const FBox& Box)
{
	new (Address) FBoxSphereBounds(Box);
}

void FAngelscriptFBoxSphereBoundsBinds::ConstructFromSphere(FBoxSphereBounds* Address, const FSphere& Sphere)
{
	new (Address) FBoxSphereBounds(Sphere);
}

void FAngelscriptFBoxSphereBoundsBinds::ConstructFromPoints(FBoxSphereBounds* Address, TArray<FVector>& Points)
{
	new (Address) FBoxSphereBounds(Points.GetData(), Points.Num());
}

void FAngelscriptFBoxSphereBoundsBinds::AppendToString(void* Ptr, FString& Str)
{
	Str += static_cast<FBoxSphereBounds*>(Ptr)->ToString();
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FBoxSphereBounds() { return 1; } }
