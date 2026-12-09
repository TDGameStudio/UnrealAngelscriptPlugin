#include "CoreMinimal.h"
#include "Layout/Margin.h"

struct FAngelscriptFMarginBinds
{
	static void ConstructUniform(FMargin* Address, float UniformMargin);
	static void ConstructHorizontalVertical(FMargin* Address, float Horizontal, float Vertical);
	static void ConstructFromVector2D(FMargin* Address, const FVector2D& Vector);
	static void ConstructLTRB(FMargin* Address, float Left, float Top, float Right, float Bottom);
	static void ConstructFromVector4(FMargin* Address, const FVector4& Vector);
	static FVector2D GetTopLeft(const FMargin& Margin);
	static FVector2D GetDesiredSize(const FMargin& Margin);
	static float GetTotalSpaceAlongHorizontal(const FMargin& Margin);
	static float GetTotalSpaceAlongVertical(const FMargin& Margin);
};

#include "AngelscriptBinds.h"
#include "Binds/AngelscriptModuleBindingABI.h"

/**
 * FMargin manual binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FMargin Margin(float32 UniformMargin);                                                     | Constructs a margin with the same value on every side.                                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FMargin Margin(float32 Horizontal, float32 Vertical);                                      | Constructs a margin from horizontal and vertical values.                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FMargin Margin(const FVector2D& InVector);                                                 | Constructs a margin from horizontal and vertical vector components.                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FMargin Margin(float32 InLeft, float32 InTop, float32 InRight, float32 InBottom);          | Constructs a margin from individual side values.                                                                     |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FMargin Margin(const FVector4& InVector);                                                  | Constructs a margin from left, top, right, and bottom vector components.                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | Margin * Scale;                                                                            | Returns the margin scaled uniformly.                                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | Margin * InScale;                                                                          | Returns the margin scaled component-wise.                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | Margin + Other;                                                                            | Returns the component-wise sum of two margins.                                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | Margin - Other;                                                                            | Returns the component-wise difference of two margins.                                                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | Margin == Other;                                                                           | Compares two margins for exact equality.                                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector2D FMargin.GetTopLeft() const;                                                      | Returns the left and top components.                                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector2D FMargin.GetDesiredSize() const;                                                  | Returns the total horizontal and vertical space.                                                                     |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | float32 FMargin.GetTotalSpaceAlongHorizontal() const;                                      | Returns the combined left and right space.                                                                           |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | float32 FMargin.GetTotalSpaceAlongVertical() const;                                        | Returns the combined top and bottom space.                                                                           |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_FMargin(
	TEXT("FMargin"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		const bool bHasSlateCoreUht = GAngelscriptHasLoadedModuleBinding("SlateCore");
		if (Binds.IsSharedDefinitions())
		{
			auto Margin = Binds.ExistingClassForTarget("FMargin");
			if (!bHasSlateCoreUht)
			{
				Margin.Constructor(
					"void f(float32 InLeft, float32 InTop, float32 InRight, float32 InBottom)",
					&FAngelscriptFMarginBinds::ConstructLTRB).NoDiscard();
			}
			Margin.Constructor(
				"void f(const FVector2D& InVector)",
				&FAngelscriptFMarginBinds::ConstructFromVector2D).NoDiscard();
			Margin.Constructor(
				"void f(const FVector4& InVector)",
				&FAngelscriptFMarginBinds::ConstructFromVector4).NoDiscard();
			Margin.Method("FVector2D GetTopLeft() const", &FAngelscriptFMarginBinds::GetTopLeft);
			Margin.Method("FVector2D GetDesiredSize() const", &FAngelscriptFMarginBinds::GetDesiredSize);
			Margin.Method("float32 GetTotalSpaceAlongHorizontal() const", &FAngelscriptFMarginBinds::GetTotalSpaceAlongHorizontal);
			Margin.Method("float32 GetTotalSpaceAlongVertical() const", &FAngelscriptFMarginBinds::GetTotalSpaceAlongVertical);
			return;
		}
		auto FMargin_ = Binds.ExistingClassForTarget("FMargin");

		if (!bHasSlateCoreUht)
		{
			FMargin_.Constructor(
				"void f(float32 UniformMargin)",
				&FAngelscriptFMarginBinds::ConstructUniform,
				"FMargin",
				true)
				.NoDiscard();
			FMargin_.Constructor(
				"void f(float32 Horizontal, float32 Vertical)",
				&FAngelscriptFMarginBinds::ConstructHorizontalVertical,
				"FMargin",
				true)
				.NoDiscard();
			FMargin_.Constructor(
				"void f(float32 InLeft, float32 InTop, float32 InRight, float32 InBottom)",
				&FAngelscriptFMarginBinds::ConstructLTRB,
				"FMargin",
				true)
				.NoDiscard();

			FMargin_.Method("FMargin opMul(float32 Scale) const", METHODPR_TRIVIAL(FMargin, FMargin, operator*, (float) const));
			FMargin_.Method("FMargin opMul(const FMargin& InScale) const", METHODPR_TRIVIAL(FMargin, FMargin, operator*, (const FMargin&) const));
			FMargin_.Method("FMargin opAdd(const FMargin& Other) const", METHODPR_TRIVIAL(FMargin, FMargin, operator+, (const FMargin&) const));
			FMargin_.Method("FMargin opSub(const FMargin& Other) const", METHODPR_TRIVIAL(FMargin, FMargin, operator-, (const FMargin&) const));
		}
		// UE 5.8 Margin.h declares FVector2d/FVector4d constructors and UE::Slate::FDeprecateVector2DResult returns,
		// which UHT/TypeMapper intentionally skips; keep these manual adapters active even when SlateCore UHT is loaded.
		FMargin_.Constructor(
			"void f(const FVector2D& InVector)",
			&FAngelscriptFMarginBinds::ConstructFromVector2D,
			"FMargin",
			true)
			.NoDiscard();
		FMargin_.Constructor(
			"void f(const FVector4& InVector)",
			&FAngelscriptFMarginBinds::ConstructFromVector4,
			"FMargin",
			true)
			.NoDiscard();
		FMargin_.Method("FVector2D GetTopLeft() const", &FAngelscriptFMarginBinds::GetTopLeft);
		FMargin_.Method("FVector2D GetDesiredSize() const", &FAngelscriptFMarginBinds::GetDesiredSize);
		FMargin_.Method("bool opEquals(const FMargin& Other) const", METHODPR_TRIVIAL(bool, FMargin, operator==, (const FMargin&) const));
		FMargin_.Method("float32 GetTotalSpaceAlongHorizontal() const", &FAngelscriptFMarginBinds::GetTotalSpaceAlongHorizontal);
		FMargin_.Method("float32 GetTotalSpaceAlongVertical() const", &FAngelscriptFMarginBinds::GetTotalSpaceAlongVertical);
	});

void FAngelscriptFMarginBinds::ConstructUniform(FMargin* Address, float UniformMargin)
{
	new (Address) FMargin(UniformMargin);
}

void FAngelscriptFMarginBinds::ConstructHorizontalVertical(FMargin* Address, float Horizontal, float Vertical)
{
	new (Address) FMargin(Horizontal, Vertical);
}

void FAngelscriptFMarginBinds::ConstructFromVector2D(FMargin* Address, const FVector2D& Vector)
{
	new (Address) FMargin(Vector);
}

void FAngelscriptFMarginBinds::ConstructLTRB(FMargin* Address, float Left, float Top, float Right, float Bottom)
{
	new (Address) FMargin(Left, Top, Right, Bottom);
}

void FAngelscriptFMarginBinds::ConstructFromVector4(FMargin* Address, const FVector4& Vector)
{
	new (Address) FMargin(Vector);
}

FVector2D FAngelscriptFMarginBinds::GetTopLeft(const FMargin& Margin)
{
	return FVector2D(Margin.GetTopLeft2f());
}

FVector2D FAngelscriptFMarginBinds::GetDesiredSize(const FMargin& Margin)
{
	return FVector2D(Margin.GetDesiredSize2f());
}

float FAngelscriptFMarginBinds::GetTotalSpaceAlongHorizontal(const FMargin& Margin)
{
	return Margin.GetTotalSpaceAlong<Orient_Horizontal>();
}

float FAngelscriptFMarginBinds::GetTotalSpaceAlongVertical(const FMargin& Margin)
{
	return Margin.GetTotalSpaceAlong<Orient_Vertical>();
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_FMargin() { return 1; } }
