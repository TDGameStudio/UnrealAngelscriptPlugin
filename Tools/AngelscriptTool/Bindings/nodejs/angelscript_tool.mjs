/**
 * Zero-dependency Node.js wrapper for AngelscriptCLI.exe (JSON protocol).
 *
 * For resident in-process usage without process spawning, AngelscriptTool.dll exports
 * the C ABI (as_tool_create, as_tool_check, as_tool_inspect, as_tool_symbols,
 * as_tool_free_string, as_tool_destroy) which can be loaded directly with koffi/ffi-napi.
 */

import { execFileSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);

export function findAngelscriptCLI(cliPath) {
	if (cliPath) {
		const resolved = path.resolve(cliPath);
		if (!fs.existsSync(resolved)) {
			throw new Error(`AngelscriptCLI executable not found: ${resolved}`);
		}
		return resolved;
	}

	if (process.env.ANGELSCRIPT_CLI_PATH && fs.existsSync(process.env.ANGELSCRIPT_CLI_PATH)) {
		return path.resolve(process.env.ANGELSCRIPT_CLI_PATH);
	}

	let cur = __dirname;
	while (true) {
		const binDir = path.join(cur, "Binaries", "Win64");
		for (const name of [
			"AngelscriptCLI.exe",
			"AngelscriptCLI-Win64-Shipping.exe",
			"AngelscriptCLI-Win64-DebugGame.exe",
		]) {
			const candidate = path.join(binDir, name);
			if (fs.existsSync(candidate)) {
				return candidate;
			}
		}
		const parent = path.dirname(cur);
		if (parent === cur) {
			break;
		}
		cur = parent;
	}

	throw new Error(
		"Could not locate AngelscriptCLI.exe. Pass cliPath, set ANGELSCRIPT_CLI_PATH, or run BuildAngelscriptTool.ps1."
	);
}

export class AngelscriptTool {
	constructor({ hostOrPackPath = "", scriptRoot = "", cliPath = "", defines = [] } = {}) {
		this.cliPath = findAngelscriptCLI(cliPath);
		this.hostOrPackPath = hostOrPackPath;
		this.scriptRoot = scriptRoot;
		this.defines = Array.isArray(defines) ? defines : [];
	}

	_baseArgs(command) {
		const args = [command, "--format", "json"];
		if (this.hostOrPackPath) {
			args.push("--host", this.hostOrPackPath);
		}
		if (this.scriptRoot) {
			args.push("--script-root", this.scriptRoot);
		}
		for (const def of this.defines) {
			args.push("-D", def);
		}
		return args;
	}

	_runJson(args) {
		try {
			const stdout = execFileSync(this.cliPath, args, {
				encoding: "utf8",
				maxBuffer: 64 * 1024 * 1024,
			});
			return { exitCode: 0, data: JSON.parse(stdout) };
		} catch (err) {
			const exitCode = typeof err.status === "number" ? err.status : 2;
			const stdout = typeof err.stdout === "string" ? err.stdout.trim() : "";
			if (stdout) {
				try {
					return { exitCode, data: JSON.parse(stdout) };
				} catch {
					// Fall through to throw below
				}
			}
			throw new Error(`AngelscriptCLI failed (exit ${exitCode}): ${err.stderr || err.message}`);
		}
	}

	check(targetFiles = [], { staticChecks = true } = {}) {
		const args = this._baseArgs("check");
		args.push(staticChecks ? "--static-checks" : "--no-static-checks");
		for (const file of targetFiles) {
			args.push(file);
		}
		return this._runJson(args);
	}

	inspect(symbolName) {
		const args = this._baseArgs("inspect");
		args.push(symbolName);
		return this._runJson(args);
	}

	symbols({ filter = "", maxResults = 500 } = {}) {
		const args = this._baseArgs("symbols");
		if (filter) {
			args.push("--filter", filter);
		}
		if (maxResults > 0) {
			args.push("--max-results", String(maxResults));
		}
		return this._runJson(args);
	}
}
