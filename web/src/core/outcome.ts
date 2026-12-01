import { compareResults } from "./compare";
import type { LibraryCase, Recording, RecordingStatus } from "./library";
import type { RunResult } from "./runtime";

/**
 * The verdict on one case: run live in this tab, taken from the x86-64
 * recording of this very commit, or not verified at all when that
 * recording is missing or comes from another commit.
 */
export type Outcome =
  | { kind: "same" | "diff"; source: "live"; mine: RunResult }
  | { kind: "same" | "diff"; source: "recorded"; mine: RunResult; commit: string }
  | { kind: "unverified"; recording: Exclude<Recording, { kind: "current" }> };

export function caseOutcome(item: LibraryCase, runLive: (item: LibraryCase) => RunResult): Outcome {
  if (item.native === null) {
    const mine = runLive(item);
    return { kind: compareResults(mine, item.reference).identical ? "same" : "diff", source: "live", mine };
  }
  const { recording } = item.native;
  if (recording.kind !== "current") return { kind: "unverified", recording };
  const identical = compareResults(recording.result, item.reference).identical;
  return { kind: identical ? "same" : "diff", source: "recorded", mine: recording.result, commit: recording.commit };
}

export interface Tally {
  live: { same: number; diff: number };
  recorded: { same: number; diff: number };
  unverified: number;
}

export function tally(outcomes: readonly Outcome[]): Tally {
  const count: Tally = { live: { same: 0, diff: 0 }, recorded: { same: 0, diff: 0 }, unverified: 0 };
  for (const outcome of outcomes) {
    if (outcome.kind === "unverified") count.unverified++;
    else count[outcome.source][outcome.kind]++;
  }
  return count;
}

/** The first 7 characters of a commit, with -dirty kept: what people read. */
export function shortCommit(commit: string): string {
  if (commit === "") return "unknown";
  return commit.slice(0, 7) + (commit.endsWith("-dirty") ? "-dirty" : "");
}

function unverifiedReason(status: RecordingStatus): string {
  if (status.kind === "stale") return `the x86-64 recording is from commit ${shortCommit(status.commit)}, not this build (${shortCommit(status.build)})`;
  return "this build has no x86-64 recording";
}

/** What "Run every case" says: how many ran live, how many come from the recording. */
export function summaryText(count: Tally, status: RecordingStatus, milliseconds: number): string {
  const live = count.live.same + count.live.diff;
  const recorded = count.recorded.same + count.recorded.diff;
  const total = live + recorded + count.unverified;
  const differ = count.live.diff + count.recorded.diff;
  const source = status.kind === "current" ? `, ${recorded} from the x86-64 recording of this commit (${shortCommit(status.commit)})` : "";
  const runs = `${live} run live in this tab in ${milliseconds} ms${source}`;
  const unverified = count.unverified > 0 ? ` ${count.unverified} more are not verified: ${unverifiedReason(status)}.` : "";
  if (differ > 0) return `${differ} of ${live + recorded} cases differ from glibc (${runs}).${unverified}`;
  return `${live + recorded} of ${total} cases identical to glibc: ${runs}.${unverified}`;
}

/** One line on the recording itself, shown above the cases. */
export function recordingText(status: RecordingStatus, cases: number): string {
  if (status.kind === "missing") return `This build has no x86-64 recording: the ${cases} cases WebAssembly cannot run are not verified here.`;
  const { os, libc, arch } = status.machine;
  if (status.kind === "stale")
    return `The x86-64 recording comes from commit ${shortCommit(status.commit)}, not this build (${shortCommit(status.build)}): its ${cases} cases are not verified here.`;
  return `The ${cases} cases WebAssembly cannot run come from my_printf run on x86-64 for this commit (${shortCommit(status.commit)}): ${os}, ${libc}, ${arch}.`;
}
