import { countSize, integerSize, type ArgValue } from "./values";

export interface PrintfModule {
  HEAPU8: Uint8Array;
  _malloc(size: number): number;
  _free(pointer: number): void;
  _playground_mine(buffer: number, size: number, format: number, args: number): number;
  _playground_reference(buffer: number, size: number, format: number, args: number): number;
  _playground_error(): number;
}

export type PrintfFactory = (options: { wasmBinary: ArrayBuffer | Uint8Array }) => Promise<PrintfModule>;

export type Implementation = "mine" | "reference";
export type ErrorName = "EINVAL" | "EOVERFLOW" | "EILSEQ" | "EOTHER";

export interface RunResult {
  returned: number;
  errno: ErrorName | null;
  /** What the buffer holds before its terminator. */
  output: Uint8Array;
  /** Values stored by each %n, in argument order. */
  counts: bigint[];
}

const ERRORS: (ErrorName | null)[] = [null, "EINVAL", "EOVERFLOW", "EILSEQ", "EOTHER"];

interface Slot {
  size: number;
  align: number;
  write: (view: DataView, offset: number) => void;
}

/** Allocations of one call, freed together. */
class Arena {
  private readonly pointers: number[] = [];

  constructor(private readonly module: PrintfModule) {}

  bytes(data: Uint8Array): number {
    const pointer = this.allocate(Math.max(data.length, 1));
    this.module.HEAPU8.set(data, pointer);
    return pointer;
  }

  allocate(size: number): number {
    const pointer = this.module._malloc(size);
    if (pointer === 0) throw new Error("out of WebAssembly memory");
    this.module.HEAPU8.fill(0, pointer, pointer + size);
    this.pointers.push(pointer);
    return pointer;
  }

  release(): void {
    for (const pointer of this.pointers) this.module._free(pointer);
  }
}

function stringPointer(arena: Arena, value: Extract<ArgValue, { kind: "string" }>): number {
  if (value.bytes === null) return 0;
  if (!value.terminated) return arena.bytes(value.bytes);
  const terminated = new Uint8Array(value.bytes.length + 1);
  terminated.set(value.bytes);
  return arena.bytes(terminated);
}

function wideStringPointer(arena: Arena, codes: number[] | null): number {
  if (codes === null) return 0;
  const words = new Uint32Array([...codes, 0]);
  return arena.bytes(new Uint8Array(words.buffer));
}

/** How clang lays one variadic argument out in wasm32: size and alignment. */
function slot(arena: Arena, value: ArgValue, counts: { pointer: number; size: number }[]): Slot {
  switch (value.kind) {
    case "integer": {
      const size = integerSize(value.type);
      return size === 8
        ? { size, align: 8, write: (view, at) => view.setBigUint64(at, BigInt.asUintN(64, value.value), true) }
        : { size, align: 4, write: (view, at) => view.setUint32(at, Number(BigInt.asUintN(32, value.value)), true) };
    }
    case "double":
      return { size: 8, align: 8, write: (view, at) => view.setBigUint64(at, value.bits, true) };
    case "long double":
      return {
        size: 16,
        align: 8,
        write: (view, at) => {
          view.setBigUint64(at, BigInt.asUintN(64, value.quad), true);
          view.setBigUint64(at + 8, value.quad >> 64n, true);
        },
      };
    case "pointer": {
      const address = Number(BigInt.asUintN(32, value.value));
      return { size: 4, align: 4, write: (view, at) => view.setUint32(at, address, true) };
    }
    case "string": {
      const pointer = stringPointer(arena, value);
      return { size: 4, align: 4, write: (view, at) => view.setUint32(at, pointer, true) };
    }
    case "wstring": {
      const pointer = wideStringPointer(arena, value.codes);
      return { size: 4, align: 4, write: (view, at) => view.setUint32(at, pointer, true) };
    }
    case "count": {
      const size = countSize(value.type);
      const pointer = arena.allocate(8);
      counts.push({ pointer, size });
      return { size: 4, align: 4, write: (view, at) => view.setUint32(at, pointer, true) };
    }
  }
}

function readCount(view: DataView, pointer: number, size: number): bigint {
  switch (size) {
    case 1:
      return BigInt(view.getInt8(pointer));
    case 2:
      return BigInt(view.getInt16(pointer, true));
    case 8:
      return view.getBigInt64(pointer, true);
    default:
      return BigInt(view.getInt32(pointer, true));
  }
}

function storedLength(heap: Uint8Array, buffer: number, size: number, returned: number): number {
  if (size === 0) return 0;
  if (returned >= 0) return Math.min(returned, size - 1);
  let length = 0;
  while (length < size && heap[buffer + length] !== 0) length++;
  return length;
}

/**
 * One call of my_printf's engine (into memory) or of the C library's vsnprintf, with the
 * arguments written in linear memory the way a variadic call would.
 */
export function runFormat(
  module: PrintfModule,
  implementation: Implementation,
  format: Uint8Array,
  args: readonly ArgValue[],
  bufferSize: number,
): RunResult {
  const arena = new Arena(module);
  try {
    const counts: { pointer: number; size: number }[] = [];
    const slots = args.map((value) => slot(arena, value, counts));
    const total = slots.reduce((end, item) => Math.ceil(end / item.align) * item.align + item.size, 0);
    const argsPointer = arena.allocate(Math.max(total, 8));
    const formatPointer = arena.bytes(Uint8Array.of(...format, 0));
    const buffer = bufferSize > 0 ? arena.allocate(bufferSize) : 0;
    let view = new DataView(module.HEAPU8.buffer);
    let offset = 0;
    for (const item of slots) {
      offset = Math.ceil(offset / item.align) * item.align;
      item.write(view, argsPointer + offset);
      offset += item.size;
    }
    const call = implementation === "mine" ? module._playground_mine : module._playground_reference;
    const returned = call(buffer, bufferSize, formatPointer, argsPointer);
    const code = module._playground_error();
    const errno = code >= 0 && code < ERRORS.length ? (ERRORS[code] ?? null) : "EOTHER";
    view = new DataView(module.HEAPU8.buffer);
    const length = storedLength(module.HEAPU8, buffer, bufferSize, returned);
    return {
      returned,
      errno,
      output: module.HEAPU8.slice(buffer, buffer + length),
      counts: counts.map((count) => readCount(view, count.pointer, count.size)),
    };
  } finally {
    arena.release();
  }
}
