import type { PrintfFactory, PrintfModule } from "./runtime";

/** Downloads the WebAssembly module and starts one instance for the page. */
export async function loadPrintf(): Promise<PrintfModule> {
  const wasm = new URL("../wasm/my_printf.wasm", import.meta.url);
  const [glue, response] = await Promise.all([import("../wasm/my_printf.mjs"), fetch(wasm)]);
  if (!response.ok) throw new Error(`cannot download my_printf.wasm: HTTP ${response.status}`);
  const factory = glue.default as PrintfFactory;
  return factory({ wasmBinary: await response.arrayBuffer() });
}
