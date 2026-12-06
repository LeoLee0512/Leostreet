import type { SandboxGame, Txt } from "@/lib/sandbox/types";
import { streetBeat } from "@/lib/sandbox/street";
import { tx } from "./format";

const MOOD_COLOR: Record<string, string> = {
  panic: "var(--color-down)",
  tight: "var(--color-brass-deep)",
  ordinary: "var(--color-muted)",
  warm: "var(--color-up)",
  froth: "var(--color-brass-deep)",
};

/** The corner of Lion Street currently watching the governor. */
export function StreetCard({ game, en, reaction }: { game: SandboxGame; en: boolean; reaction: Txt | null }) {
  const beat = streetBeat(game);
  return (
    <article key={game.week} className="vic-panel px-3 py-2.5 text-left shadow-[var(--shadow-border)]" aria-live="polite">
      <div className="flex items-baseline justify-between gap-3">
        <p className="vic-kicker">{en ? "Lion Street" : "狮子街口"}</p>
        <p className="text-[11px] font-bold tracking-[0.14em]" style={{ color: MOOD_COLOR[beat.mood] }}>
          {tx(beat.moodLabel, en)}
        </p>
      </div>
      <p className="mt-1 text-[11px] text-muted">{tx(beat.who, en)}</p>
      <p className="mt-0.5 text-sm leading-snug text-ink">{tx(beat.line, en)}</p>
      {reaction ? <p className="mt-1.5 border-t border-line pt-1.5 text-xs leading-snug text-brass-deep">{tx(reaction, en)}</p> : null}
      {beat.year ? (
        <p className="mt-1.5 text-[11px] leading-snug text-ink-soft">
          {tx(beat.year, en)} {beat.yearMark ? tx(beat.yearMark, en) : null}
        </p>
      ) : null}
    </article>
  );
}
