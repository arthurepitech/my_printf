import type { RunResult } from "./runtime";

export interface Verdict {
  identical: boolean;
  sameBytes: boolean;
  sameReturn: boolean;
  sameCounts: boolean;
}

function sameArrays<T>(a: ArrayLike<T>, b: ArrayLike<T>): boolean {
  if (a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}

/**
 * Bytes, return value and %n values must all match. errno is not compared:
 * the subject forbids the C library, errno included, so my_printf never sets it.
 */
export function compareResults(mine: RunResult, reference: RunResult): Verdict {
  const sameBytes = sameArrays(mine.output, reference.output);
  const sameReturn = mine.returned === reference.returned;
  const sameCounts = sameArrays(mine.counts, reference.counts);
  return { identical: sameBytes && sameReturn && sameCounts, sameBytes, sameReturn, sameCounts };
}

/** The differing middle of two byte strings, after their common start and end. */
export interface Difference {
  start: number;
  endA: number;
  endB: number;
}

export function differingRange(a: Uint8Array, b: Uint8Array): Difference | null {
  if (sameArrays(a, b)) return null;
  let start = 0;
  while (start < a.length && start < b.length && a[start] === b[start]) start++;
  let endA = a.length;
  let endB = b.length;
  while (endA > start && endB > start && a[endA - 1] === b[endB - 1]) {
    endA--;
    endB--;
  }
  return { start, endA, endB };
}
