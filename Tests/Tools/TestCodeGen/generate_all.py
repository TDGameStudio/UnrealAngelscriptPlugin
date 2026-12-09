#!/usr/bin/env python3
"""Regenerate all procedural `.as` corpora under `Tests/TestCode/Generated/`.

Usage:
    python generate_all.py                  # Regenerate all domains under Tests/TestCode/Generated/
    python generate_all.py --domain G1,G2   # Regenerate selected domains only
    python generate_all.py --sync           # Regenerate Generated/ AND run codegen.py generate
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

TOOL_ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOL_ROOT))

from generators.common import (
    ThemeOutput,
    render_negative_as,
    render_positive_as,
    render_scenario_file_as,
    render_version_tree_as,
)

# Ordered domain registry: 13 baseline themes + 68 expanded themes (G1-G9) = 81 generators.
GENERATOR_DOMAINS: dict[str, tuple[str, ...]] = {
    "core_legacy": (
        "control_flow",
        "foreach",
        "operators",
        "expressions",
        "conversions",
        "functions",
        "variables",
        "references",
        "properties",
        "inheritance",
        "declarations",
        "constructors",
        "destructors",
    ),
    "G1": (
        "literals",
        "numeric_widths_and_bounds",
        "access_policies",
        "delegates",
        "preprocessor_matrix",
        "operator_overloads",
        "enum_const_eval",
        "overload_resolution",
        "switch_and_foreach_ext",
        "exceptions_and_unwind",
        "vm_eval_order_and_interactions",
        "lexer_parser_recovery_matrix",
        "function_arity_abi_and_defaults",
        "gc_and_sdk_typesystem_matrix",
        "diagnostics_syntax_1xxx_3xxx",
        "diagnostics_semantic_4xxx_8xxx",
    ),
    "G2": (
        "unreal_uclass_specifiers",
        "unreal_uproperty_specifiers",
        "unreal_ufunction_specifiers",
        "unreal_macro_rejections",
        "unreal_numeric_properties",
        "ustruct_delegate_container_matrix",
        "uclass_ufunction_signatures",
        "unreal_replication_rpc",
        "unreal_components_attach",
        "unreal_directives_sugar",
    ),
    "G3": (
        "container_tarray",
        "container_tmap_tset",
        "container_toptional",
        "container_nested",
        "math_abi_matrix",
        "smart_pointers",
        "umg_widget_matrix",
    ),
    "G4": (
        "hotreload_property_matrix",
        "hotreload_function_matrix",
        "hotreload_type_matrix",
        "blueprint_impact_and_reload_prop",
        "cache_v2_invalidation_matrix",
        "multimodule_graph_matrix",
        "kahn_parallel_wave_stress",
    ),
    "G5": (
        "debugger_variable_types",
        "debugger_stepping_cfg",
        "debugger_cond_bp_matrix",
        "tooling_query_matrix",
        "script_test_framework_matrix",
        "code_coverage_and_jit_routes",
    ),
    "G6": (
        "gc_object_graph_retention",
        "settings_flag_permutations",
        "dump_reflection_surface",
        "editor_integration_matrix",
    ),
    "G7": (
        "jit_opcode_direct",
        "jit_opcode_peephole",
        "jit_typedast_matrix",
        "jit_o2_stress",
        "jit_runtime_policies",
        "jit_parity_matrix",
    ),
    "G8": (
        "abi_sret_core",
        "abi_sret_ue",
        "container_aliasing_ue",
        "optimizer_cfg_torture",
        "template_hydration_depth",
        "lowering_syntax_stress",
        "lifetime_sema_adversarial",
    ),
    "G9": (
        "kismet_math_and_as_math_matrix",
        "kismet_string_and_text_matrix",
        "blueprint_paths_and_time_matrix",
        "kismet_input_slate_and_tags_matrix",
        "ue_pure_reflection_smoke_matrix",
    ),
}


def resolve_domain_modules(domains: list[str] | None = None) -> list[str]:
    """Return ordered list of generator module names for the requested domains."""
    if not domains or "all" in domains:
        selected = list(GENERATOR_DOMAINS.keys())
    else:
        selected = []
        for item in domains:
            for token in item.split(","):
                name = token.strip()
                if not name:
                    continue
                if name == "all":
                    return resolve_domain_modules(None)
                if name not in GENERATOR_DOMAINS:
                    valid = ", ".join(GENERATOR_DOMAINS.keys())
                    raise ValueError(f"Unknown domain {name!r}. Valid domains: all, {valid}")
                if name not in selected:
                    selected.append(name)

    modules: list[str] = []
    for domain in selected:
        modules.extend(GENERATOR_DOMAINS[domain])
    return modules


def collect_active_themes(domains: list[str] | None = None) -> list[ThemeOutput]:
    """Import and run all implemented theme generator modules for the requested domains."""
    themes: list[ThemeOutput] = []
    for mod_name in resolve_domain_modules(domains):
        try:
            mod = __import__(f"generators.{mod_name}", fromlist=["build_theme"])
        except ModuleNotFoundError as exc:
            if exc.name == f"generators.{mod_name}":
                continue
            raise
        themes.append(mod.build_theme())
    return themes


def write_generated_corpus(
    generated_dir: Path,
    themes: list[ThemeOutput],
    *,
    clean_root: bool = True,
) -> dict[str, int]:
    if clean_root:
        if generated_dir.exists():
            shutil.rmtree(generated_dir)
        generated_dir.mkdir(parents=True, exist_ok=True)
    else:
        generated_dir.mkdir(parents=True, exist_ok=True)

    stats = {
        "themes": 0,
        "files": 0,
        "positive_groups": 0,
        "positive_cases": 0,
        "compile_fail": 0,
        "runtime_fail": 0,
        "version_tree_files": 0,
        "version_nodes": 0,
        "scenario_files": 0,
    }
    for theme in themes:
        theme_dir = generated_dir / theme.theme
        if not clean_root and theme_dir.exists():
            shutil.rmtree(theme_dir)
        theme_dir.mkdir(parents=True, exist_ok=True)
        stats["themes"] += 1

        if theme.positive_groups:
            (theme_dir / "Positive.as").write_text(
                render_positive_as(theme), encoding="utf-8", newline="\n"
            )
            stats["files"] += 1
            stats["positive_groups"] += len(theme.positive_groups)
            stats["positive_cases"] += sum(len(g.cases) for g in theme.positive_groups)

        if theme.compile_fail_cases:
            (theme_dir / "CompileFail.as").write_text(
                render_negative_as(
                    theme.theme,
                    "GeneratedCompileFail",
                    f"[Generated/{theme.theme}] {theme.summary} (Compile-fail cases).",
                    theme.compile_fail_cases,
                    domain_topic=theme.domain_topic,
                ),
                encoding="utf-8",
                newline="\n",
            )
            stats["files"] += 1
            stats["compile_fail"] += len(theme.compile_fail_cases)

        if theme.runtime_fail_cases:
            (theme_dir / "RuntimeFail.as").write_text(
                render_negative_as(
                    theme.theme,
                    "GeneratedRuntimeFail",
                    f"[Generated/{theme.theme}] {theme.summary} (Runtime-fault cases).",
                    theme.runtime_fail_cases,
                    domain_topic=theme.domain_topic,
                ),
                encoding="utf-8",
                newline="\n",
            )
            stats["files"] += 1
            stats["runtime_fail"] += len(theme.runtime_fail_cases)

        for tree_file in theme.version_trees:
            out_path = theme_dir / tree_file.filename
            out_path.parent.mkdir(parents=True, exist_ok=True)
            out_path.write_text(
                render_version_tree_as(
                    theme.theme,
                    tree_file,
                    domain_topic=theme.domain_topic,
                ),
                encoding="utf-8",
                newline="\n",
            )
            stats["files"] += 1
            stats["version_tree_files"] += 1
            stats["version_nodes"] += len(tree_file.nodes)

        for scenario in theme.scenario_files:
            out_path = theme_dir / scenario.filename
            out_path.parent.mkdir(parents=True, exist_ok=True)
            out_path.write_text(
                render_scenario_file_as(theme, scenario),
                encoding="utf-8",
                newline="\n",
            )
            stats["files"] += 1
            stats["scenario_files"] += 1
            if scenario.positive_groups:
                stats["positive_groups"] += len(scenario.positive_groups)
                stats["positive_cases"] += sum(len(g.cases) for g in scenario.positive_groups)
            if scenario.negative_cases:
                if scenario.kind_topic == "GeneratedCompileFail":
                    stats["compile_fail"] += len(scenario.negative_cases)
                elif scenario.kind_topic == "GeneratedRuntimeFail":
                    stats["runtime_fail"] += len(scenario.negative_cases)

    return stats


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Generate procedural AngelScript test corpora.")
    parser.add_argument(
        "--domain",
        action="append",
        help="Domain(s) to generate (e.g. G1, G2,G3, core_legacy, or all). Defaults to all.",
    )
    parser.add_argument("--sync", action="store_true", help="Also run codegen.py generate after generating.")
    args = parser.parse_args(argv)

    generated_dir = TOOL_ROOT.parents[1] / "TestCode" / "Generated"
    clean_root = not args.domain or "all" in args.domain
    themes = collect_active_themes(args.domain)
    stats = write_generated_corpus(generated_dir, themes, clean_root=clean_root)
    print(
        f"Generated {stats['themes']} themes -> {stats['files']} .as files "
        f"({stats['positive_groups']} positive groups / {stats['positive_cases']} positive cases, "
        f"{stats['compile_fail']} compile-fail, {stats['runtime_fail']} runtime-fail, "
        f"{stats['version_tree_files']} version-tree files / {stats['version_nodes']} nodes)."
    )

    if args.sync:
        result = subprocess.run([sys.executable, str(TOOL_ROOT / "codegen.py"), "generate"])
        return result.returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
