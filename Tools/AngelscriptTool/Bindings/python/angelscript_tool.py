"""Python ctypes binding for AngelscriptTool.dll (UE AngelScript standalone checker & symbol inspector)."""

from __future__ import annotations

import ctypes
import json
import os
from pathlib import Path
from typing import Any, Iterable, Optional


class AngelscriptToolError(RuntimeError):
	"""Raised when AngelscriptTool fails to load or initialize a workspace."""


def _default_dll_candidates() -> list[Path]:
	here = Path(__file__).resolve()
	# Layout: <Project>/Plugins/Angelscript/Tools/AngelscriptTool/Bindings/python/angelscript_tool.py
	candidates: list[Path] = []
	env_path = os.environ.get("ANGELSCRIPT_TOOL_DLL")
	if env_path:
		candidates.append(Path(env_path))

	for parent in here.parents:
		bin_dir = parent / "Binaries" / "Win64"
		if bin_dir.is_dir():
			for name in ("AngelscriptTool.dll", "AngelscriptTool-Win64-Shipping.dll", "AngelscriptTool-Win64-DebugGame.dll"):
				candidate = bin_dir / name
				if candidate.is_file():
					candidates.append(candidate)
	return candidates


def find_angelscript_tool_dll(dll_path: Optional[str | os.PathLike[str]] = None) -> Path:
	if dll_path is not None:
		path = Path(dll_path).resolve()
		if not path.is_file():
			raise AngelscriptToolError(f"AngelscriptTool DLL not found: {path}")
		return path

	for candidate in _default_dll_candidates():
		if candidate.is_file():
			return candidate

	raise AngelscriptToolError(
		"Could not locate AngelscriptTool.dll. Pass dll_path explicitly, set ANGELSCRIPT_TOOL_DLL, "
		"or run BuildAngelscriptTool.ps1."
	)


class AngelscriptTool:
	"""Resident in-process UE AngelScript checker & symbol inspector backed by AngelscriptTool.dll."""

	def __init__(
		self,
		host_or_pack_path: Optional[str | os.PathLike[str]] = None,
		script_root: Optional[str | os.PathLike[str]] = None,
		dll_path: Optional[str | os.PathLike[str]] = None,
	) -> None:
		resolved_dll = find_angelscript_tool_dll(dll_path)
		self._dll_path = resolved_dll
		self._lib = ctypes.CDLL(str(resolved_dll))
		self._configure_signatures()

		self._handle: Optional[int] = None
		host_bytes = str(host_or_pack_path).encode("utf-8") if host_or_pack_path else None
		root_bytes = str(script_root).encode("utf-8") if script_root else None

		err_ptr = ctypes.c_void_p()
		handle = self._lib.as_tool_create(host_bytes, root_bytes, ctypes.byref(err_ptr))
		if not handle:
			err_msg = self._consume_c_string(err_ptr.value) or "Unknown initialization error"
			raise AngelscriptToolError(err_msg)
		self._handle = handle

	def _configure_signatures(self) -> None:
		self._lib.as_tool_create.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)]
		self._lib.as_tool_create.restype = ctypes.c_void_p

		self._lib.as_tool_check.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
		self._lib.as_tool_check.restype = ctypes.c_void_p

		self._lib.as_tool_inspect.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
		self._lib.as_tool_inspect.restype = ctypes.c_void_p

		self._lib.as_tool_symbols.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
		self._lib.as_tool_symbols.restype = ctypes.c_void_p

		self._lib.as_tool_free_string.argtypes = [ctypes.c_void_p]
		self._lib.as_tool_free_string.restype = None

		self._lib.as_tool_destroy.argtypes = [ctypes.c_void_p]
		self._lib.as_tool_destroy.restype = None

	def _consume_c_string(self, ptr: Optional[int]) -> str:
		if not ptr:
			return ""
		try:
			raw = ctypes.cast(ptr, ctypes.c_char_p).value
			return raw.decode("utf-8") if raw else ""
		finally:
			self._lib.as_tool_free_string(ptr)

	def _require_handle(self) -> int:
		if not self._handle:
			raise AngelscriptToolError("AngelscriptTool workspace has been closed")
		return self._handle

	def check(
		self,
		target_files: Optional[Iterable[str | os.PathLike[str]]] = None,
		static_checks: bool = True,
	) -> dict[str, Any]:
		handle = self._require_handle()
		files_json = json.dumps([str(p) for p in target_files]).encode("utf-8") if target_files else None
		ptr = self._lib.as_tool_check(handle, files_json, 1 if static_checks else 0)
		return json.loads(self._consume_c_string(ptr))

	def inspect(self, symbol_name: str) -> dict[str, Any]:
		handle = self._require_handle()
		ptr = self._lib.as_tool_inspect(handle, symbol_name.encode("utf-8"))
		return json.loads(self._consume_c_string(ptr))

	def symbols(self, filter_glob: str = "", max_results: int = 500) -> dict[str, Any]:
		handle = self._require_handle()
		glob_bytes = filter_glob.encode("utf-8") if filter_glob else None
		ptr = self._lib.as_tool_symbols(handle, glob_bytes, int(max_results))
		return json.loads(self._consume_c_string(ptr))

	def close(self) -> None:
		if self._handle:
			self._lib.as_tool_destroy(self._handle)
			self._handle = None

	def __enter__(self) -> "AngelscriptTool":
		return self

	def __exit__(self, exc_type: Any, exc: Any, tb: Any) -> None:
		self.close()

	def __del__(self) -> None:
		try:
			self.close()
		except Exception:
			pass
