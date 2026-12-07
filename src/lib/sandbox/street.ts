import { PROFILES } from "./countries.ts";
import type { SandboxGame, Txt } from "./types.ts";

/**
 * What Lion Street is saying this week.
 *
 * Derived only from the economy already on the board. It does not draw a
 * random number and does not move any macro figure, so a saved term still
 * replays. The point is that a week should feel like a street, not a row
 * of percentages.
 */
export type StreetMood = "panic" | "tight" | "ordinary" | "warm" | "froth";

export interface StreetBeat {
  mood: StreetMood;
  moodLabel: Txt;
  who: Txt;
  line: Txt;
  /** Set during the first year, the only score the street is keeping. */
  year: Txt | null;
  yearMark: Txt | null;
}

interface Beat {
  who: Txt;
  line: Txt;
}

const MOOD_LABEL: Record<StreetMood, Txt> = {
  panic: { zh: "慌", en: "Panic" },
  tight: { zh: "紧", en: "Tight" },
  ordinary: { zh: "平常", en: "Ordinary" },
  warm: { zh: "松快", en: "Easier" },
  froth: { zh: "热", en: "Fever" },
};

const OPENING: Beat[] = [
  {
    who: { zh: "报童", en: "The paper boy" },
    line: {
      zh: "新行长的名字刚印上号外。街口的人把报纸传了一圈，没有人先跑去银行取钱。",
      en: "The new governor's name is on the extra. The street passes the paper around, and nobody runs to the bank yet.",
    },
  },
  {
    who: { zh: "面包店的老板娘", en: "The baker" },
    line: {
      zh: "烤箱还是凌晨四点响。她说，只要这周面粉的价钱不动，她就当一切照旧。",
      en: "The ovens still start at four. She says if flour holds this week, she will treat the rest as unchanged.",
    },
  },
  {
    who: { zh: "码头记账员", en: "The dock clerk" },
    line: {
      zh: "船期表没有划掉。他在等你，看利息会不会让下一船货还值得装。",
      en: "The sailing list is uncrossed. He is waiting to see whether the next cargo is still worth loading.",
    },
  },
  {
    who: { zh: "茶馆里的职员", en: "The clerk in the teahouse" },
    line: {
      zh: "茶馆里在打赌：你会先动利息，还是先让时间自己走。赌注是一壶茶。",
      en: "The teahouse is betting whether you move the rate or let the week run. The stake is one pot of tea.",
    },
  },
];

const LINES: Record<StreetMood, Beat[]> = {
  panic: [
    {
      who: { zh: "银行门口的警卫", en: "The bank guard" },
      line: {
        zh: "队已经转到街角。他让人不要跑，自己的手却按在门闩上。",
        en: "The queue has turned the corner. He tells people not to run, and keeps his own hand on the latch.",
      },
    },
    {
      who: { zh: "街口的换汇人", en: "The money-changer" },
      line: {
        zh: "摊上的牌价一上午改了三次。有人捏着存折，问现在换还来不来得及。",
        en: "The board has been rewritten three times this morning. Someone holds a passbook and asks if it is already too late.",
      },
    },
    {
      who: { zh: "报童", en: "The paper boy" },
      line: {
        zh: "号外只印了四个字：银行门口。他喊得比平时轻。",
        en: "The extra carries four words: outside the bank. He shouts them more quietly than usual.",
      },
    },
    {
      who: { zh: "面包店的老板娘", en: "The baker" },
      line: {
        zh: "她把今天的面包改成先付钱。不是小气，是怕下午的钱和上午的不一样。",
        en: "Today's bread is cash first. Not meanness: she is afraid afternoon money will not match the morning's.",
      },
    },
    {
      who: { zh: "码头记账员", en: "The dock clerk" },
      line: {
        zh: "舱单还在，船东问的第一句却是：钱还在不在银行里。",
        en: "The manifest is still there. The owner's first question is whether the money is still in the bank.",
      },
    },
  ],
  tight: [
    {
      who: { zh: "面包店的老板娘", en: "The baker" },
      line: {
        zh: "面粉又贵了一点。她没关门，只是把每个面包少切了一刀。",
        en: "Flour is dearer again. She stays open, and cuts each loaf a little shorter.",
      },
    },
    {
      who: { zh: "茶馆里的职员", en: "The clerk in the teahouse" },
      line: {
        zh: "常客把「下个月再请」说了三遍。工作还在，闲钱没了。",
        en: "A regular says 'next month' three times. The job is still there. The spare money is not.",
      },
    },
    {
      who: { zh: "码头记账员", en: "The dock clerk" },
      line: {
        zh: "货还在装，每一箱都多问了一句：运费这周谁出。",
        en: "The cargo is still going aboard. Every crate comes with one more question: who pays the freight this week.",
      },
    },
    {
      who: { zh: "报童", en: "The paper boy" },
      line: {
        zh: "今天的头条不是灾难，是物价。看完的人把报纸折起来，塞进口袋。",
        en: "The headline is not a disaster. It is prices. People fold the paper and put it in a pocket.",
      },
    },
    {
      who: { zh: "街口的换汇人", en: "The money-changer" },
      line: {
        zh: "汇率没崩。来问价的人比真正换的人多。",
        en: "The exchange rate has not broken. More people ask the price than change money.",
      },
    },
  ],
  ordinary: [
    {
      who: { zh: "面包店的老板娘", en: "The baker" },
      line: {
        zh: "街还是这条街。热面包摆到门口，价钱她懒得改。",
        en: "The street is still this street. The bread is in the window, and she cannot be bothered to change the price.",
      },
    },
    {
      who: { zh: "报童", en: "The paper boy" },
      line: {
        zh: "今天没有号外。他靠在灯柱上，把昨天的报纸折成一条纸船。",
        en: "No extra today. He leans on the lamp post and folds yesterday's paper into a boat.",
      },
    },
    {
      who: { zh: "茶馆里的职员", en: "The clerk in the teahouse" },
      line: {
        zh: "茶馆在聊天气，不聊利息。这是好星期。",
        en: "The teahouse is talking about the weather, not the rate. That is a good week.",
      },
    },
    {
      who: { zh: "码头记账员", en: "The dock clerk" },
      line: {
        zh: "船按点开。他在账本边上画了个小钩，表示这周不用改数字。",
        en: "The ship leaves on time. He ticks the ledger: nothing on this page needs rewriting.",
      },
    },
    {
      who: { zh: "银行门口的警卫", en: "The bank guard" },
      line: {
        zh: "门口只有来办事的人。队不长，他靠着墙晒太阳。",
        en: "Only people with errands are at the door. The queue is short. He leans on the wall in the sun.",
      },
    },
  ],
  warm: [
    {
      who: { zh: "面包店的老板娘", en: "The baker" },
      line: {
        zh: "她多雇了一个凌晨的帮手。不是忙不过来，是这周付得起。",
        en: "She has hired another pair of hands for the dawn shift. Not because she must. Because this week she can pay.",
      },
    },
    {
      who: { zh: "报童", en: "The paper boy" },
      line: {
        zh: "招聘的条子贴满了灯柱，盖住了上周的物价。",
        en: "Help-wanted slips cover the lamp post, and last week's prices underneath.",
      },
    },
    {
      who: { zh: "茶馆里的职员", en: "The clerk in the teahouse" },
      line: {
        zh: "茶馆晚上加了一班。有人说，工钱这周终于比物价走得快。",
        en: "The teahouse added an evening sitting. Someone says wages finally outran prices this week.",
      },
    },
    {
      who: { zh: "码头记账员", en: "The dock clerk" },
      line: {
        zh: "空船少了。下一班的舱位在离港前就被订完。",
        en: "Empty holds are scarce. The next sailing is booked before it leaves.",
      },
    },
    {
      who: { zh: "街口的换汇人", en: "The money-changer" },
      line: {
        zh: "有人把外币换回本币，说家里的铺子要进货。",
        en: "Someone changes foreign notes back into local ones. The shop at home is buying stock.",
      },
    },
  ],
  froth: [
    {
      who: { zh: "街口的换汇人", en: "The money-changer" },
      line: {
        zh: "有人拿着还没盖章的房契来换现钱，说下周这张纸会更贵。",
        en: "Someone brings an unstamped deed and wants cash for it. Next week, they say, the paper will be worth more.",
      },
    },
    {
      who: { zh: "报童", en: "The paper boy" },
      line: {
        zh: "他不喊新闻了。他喊的是哪条街的房子又涨了。",
        en: "He has stopped shouting the news. He shouts which street's houses went up again.",
      },
    },
    {
      who: { zh: "茶馆里的职员", en: "The clerk in the teahouse" },
      line: {
        zh: "茶馆里人人都有一个稳赚的门路。没人问门路从哪来。",
        en: "Everyone in the teahouse has a sure thing. Nobody asks where it came from.",
      },
    },
    {
      who: { zh: "面包店的老板娘", en: "The baker" },
      line: {
        zh: "老顾客不买面包了，把钱拿去跟风。烤箱还开着，店里却安静。",
        en: "The regulars are not buying bread. The money went into the rush. The ovens are on, and the shop is quiet.",
      },
    },
    {
      who: { zh: "银行门口的警卫", en: "The bank guard" },
      line: {
        zh: "银行在放钱，门口的人却在笑。他听过这种笑。",
        en: "The bank is lending, and the people at the door are laughing. He has heard that laugh before.",
      },
    },
  ],
};

function at<T>(list: readonly T[], n: number): T {
  const i = ((n % list.length) + list.length) % list.length;
  return list[i]!;
}

export function streetMood(g: SandboxGame): StreetMood {
  const p = PROFILES[g.player];
  const m = g.countries[g.player];
  if (m.bank < 0.5 || g.approval < 22) return "panic";
  if (m.bubble > 0.55) return "froth";
  if (m.pi > p.piStar + 2 || m.u > p.uStar + 2 || g.pressure > 75) return "tight";
  if (m.growth >= p.gStar && Math.abs(m.pi - p.piStar) < 1.2 && m.u <= p.uStar + 0.8) return "warm";
  return "ordinary";
}

export function streetBeat(g: SandboxGame): StreetBeat {
  const mood = streetMood(g);
  const spoken = g.week < OPENING.length ? OPENING[g.week]! : at(LINES[mood], g.week);
  const p = PROFILES[g.player];
  const m = g.countries[g.player];
  const holding = Math.abs(m.pi - p.piStar) <= 1.5 && m.u <= p.uStar + 1.5;
  const inYear = g.week < 52;
  return {
    mood,
    moodLabel: MOOD_LABEL[mood],
    who: spoken.who,
    line: spoken.line,
    year: inYear
      ? {
          zh: "第一年，街上只认两件事：物价离目标别太远，铺子别一家家关上。",
          en: "This first year the street is keeping two scores: prices near the target, and shops that stay open.",
        }
      : null,
    yearMark: inYear
      ? holding
        ? { zh: "眼下这两件还按得住。", en: "Right now both are still holding." }
        : { zh: "眼下已经有一件在松。", en: "Right now one of them is already slipping." }
      : null,
  };
}

/** What the street says the moment the policy rate moves. */
export function streetOnRate(delta: number): Txt {
  if (delta >= 0.5) {
    return {
      zh: "利息一下子贵了不少。借据被重新看过，原来要开的铺子先停了。",
      en: "Borrowing just got much dearer. The IOUs are read again, and the shop that was about to open waits.",
    };
  }
  if (delta > 0) {
    return {
      zh: "利息贵了一点。茶馆里的人把计划从「这周」改成「再看看」。",
      en: "Borrowing is a little dearer. In the teahouse, 'this week' becomes 'we'll see'.",
    };
  }
  if (delta <= -0.5) {
    return {
      zh: "利息落下一截。橱窗上有人用粉笔写下：也许这个月还撑得住。",
      en: "The rate has dropped a real step. Someone chalks on a window: maybe this month still holds.",
    };
  }
  return {
    zh: "借钱便宜了一点。街上没有欢呼，只是有人把收起来的账本又打开。",
    en: "Borrowing is a little cheaper. Nobody cheers. Someone opens a ledger they had put away.",
  };
}
