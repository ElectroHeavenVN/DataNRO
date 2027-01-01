import type { MonsterTemplate } from '../../types/data'
import { getFramesBox, type MonsterSprite } from './sprites'

/** Something a monster does, as the frame to show on every tick of the game. */
export interface MonsterAction {
  labelKey: string
  /** Tells attacks of the same monster apart. */
  number?: number
  frames: number[]
}

/** Which frames belong to which action. Actions without frames are left out. */
interface FrameTable {
  stand: number[]
  move?: number[]
  /** Used instead of `move` by monsters that are not wider than `NARROW_WIDTH`. */
  moveFast?: number[]
  attacks?: number[][]
  hurt?: number[]
  die?: number[]
}

const NARROW_WIDTH = 30

/** Ticks a monster stands still after an attack before the animation starts over. */
const REST_TICKS = 16

/** Show each frame for the given number of ticks. */
function hold(ticks: number, ...frames: number[]): number[] {
  return frames.flatMap((frame) => Array<number>(ticks).fill(frame))
}

const STAND = [...hold(8, 0), ...hold(4, 1)]

const STANDARD: FrameTable = {
  stand: STAND,
  move: [...hold(4, 1, 2, 3), ...hold(3, 2)],
  moveFast: [1, 1, 2, 2, 3, 3, 2],
  attacks: [
    [4, 5, 6],
    [7, 8, 9],
  ],
  hurt: hold(4, 10, 11),
}

/** Cell juniors, Abo and Kado. */
const FIGHTER: FrameTable = {
  stand: STAND,
  move: hold(2, 2, 3, 2, 4, 2, 3, 2, 4),
  moveFast: hold(2, 2, 3, 2, 4),
  attacks: [
    [5, 6, 7, 8, 9, 10, 11, 12],
    [5, 12, 13, 14],
  ],
  hurt: hold(4, 1, 15),
}

/** Monsters added to the game later on. */
const NEWER: FrameTable = {
  stand: STAND,
  move: hold(4, 1, 2, 1, 3),
  moveFast: hold(2, 1, 2, 1, 3),
  attacks: [
    [...hold(3, 4, 5), ...hold(5, 6)],
    [...hold(3, 7, 8), ...hold(5, 9)],
  ],
  hurt: hold(4, 10, 11),
}

const HELL_GUARD: FrameTable = { ...NEWER, hurt: hold(4, 10), die: hold(4, 11) }

const ZODIAC: FrameTable = {
  stand: STAND,
  move: hold(4, 2, 3),
  attacks: [hold(4, 4, 5, 6)],
  hurt: hold(4, 7),
  die: hold(4, 8),
}

const GIANT: FrameTable = {
  stand: STAND,
  move: hold(4, 2, 3, 4, 3),
  attacks: [hold(4, 5, 6, 7, 8, 7, 8, 7, 8)],
  hurt: hold(4, 9),
  die: hold(4, 10),
}

const SHOOTER: FrameTable = {
  stand: STAND,
  move: hold(4, 2, 3, 4, 3),
  attacks: [hold(3, 5, 6, 7), hold(3, 8, 9, 10, 11, 12)],
  hurt: hold(4, 13, 14),
}

/**
 * Monsters that do not follow the tables above.
 *
 * Those from 77 on get their order from the game server and it is not part of the downloaded data,
 * so theirs was worked out by looking at the frames.
 */
const OWN_TABLES: Readonly<Record<number, FrameTable>> = {
  71: {
    stand: hold(6, 0, 1),
    move: hold(3, 0, 2, 3, 4),
    attacks: [hold(3, 0, 4, 5, 6), [...hold(3, 0, 7, 8, 9, 10), ...hold(2, 11)]],
  },
  72: {
    stand: hold(6, 0, 1),
    attacks: [
      hold(3, 0, 7, 8, 9),
      hold(3, 0, 10, 11, 12),
      [...hold(3, 4, 5), ...hold(6, 6), ...hold(3, 3, 2, 1)],
    ],
  },
  76: {
    stand: [...hold(5, 0, 1), ...hold(7, 2)],
    attacks: [hold(4, 3, 4, 5)],
  },
  77: {
    stand: STAND,
    move: hold(4, 2, 3, 4, 3),
    attacks: [
      hold(4, 5, 6, 7),
      hold(3, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17),
      hold(3, 18, 19, 20, 21, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31),
      hold(3, 32, 33, 34, 35, 36, 37),
      hold(3, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53),
    ],
    hurt: hold(4, 38, 39),
    die: hold(4, 40),
  },
  80: SHOOTER,
  81: SHOOTER,
  82: {
    stand: STAND,
    move: hold(4, 2, 3, 4, 5, 6),
    attacks: [hold(4, 7, 8, 9)],
    hurt: hold(4, 10),
    die: hold(4, 11),
  },
  83: ZODIAC,
  84: ZODIAC,
  86: {
    stand: STAND,
    move: hold(4, 2, 3, 4, 5, 6),
    attacks: [hold(3, 7, 8, 9, 10)],
    hurt: hold(4, 11),
  },
  87: {
    stand: STAND,
    move: hold(3, 2, 3, 4, 5),
    attacks: [hold(3, 6, 7, 8, 9)],
    hurt: hold(2, 10, 11, 12, 13, 14, 15),
  },
  88: HELL_GUARD,
  89: HELL_GUARD,
  90: { ...NEWER, hurt: undefined },
  91: { ...NEWER, hurt: hold(4, 11), die: hold(4, 12) },
  92: GIANT,
  93: GIANT,
  94: {
    stand: hold(4, 0, 1, 2, 3, 4, 5, 6, 7, 8),
    hurt: hold(4, 9, 10, 11),
  },
  95: {
    stand: STAND,
    move: hold(3, 2, 3, 4, 5, 6),
    attacks: [hold(3, 7, 8, 9), hold(3, 10, 11, 12)],
    hurt: hold(4, 13),
  },
  96: {
    stand: STAND,
    move: hold(4, 1, 2),
    attacks: [hold(3, 2, 3, 4, 5)],
    hurt: hold(4, 6),
  },
}

const HIRUDEGARN: FrameTable = {
  stand: STAND,
  attacks: [
    hold(2, 0, 34, 35, 36, 2, 1),
    [...hold(3, 0), ...hold(2, 4, 6, 9, 10, 13, 15, 17, 19, 21, 23)],
    hold(2, 0, 1, 4, 6, 8, 25, 26, 28, 30, 32, 2, 1),
  ],
}

const HALF_HIRUDEGARN: FrameTable = {
  stand: [...hold(3, 37, 38), 39, 39, ...hold(3, 40, 39, 38)],
  attacks: [
    hold(2, 37, 5, 7, 11, 14, 16, 18, 20, 22, 24),
    [...hold(3, 37), ...hold(2, 38, 5, 7, 11, 27, 29, 31, 33, 38)],
  ],
}

const HIRUDEGARN_ID = 70

function getFrameTable(monsterId: number, form: number): FrameTable {
  if (monsterId === HIRUDEGARN_ID) {
    return form === 2 ? HALF_HIRUDEGARN : HIRUDEGARN
  }
  const ownTable = OWN_TABLES[monsterId]
  if (ownTable) {
    return ownTable
  }
  if ((monsterId >= 58 && monsterId <= 65) || monsterId === 67 || monsterId === 68) {
    return FIGHTER
  }
  return monsterId >= 73 ? NEWER : STANDARD
}

export type MovementKind = 'still' | 'walk' | 'fly'

export function getMovementKind(type: number): MovementKind {
  if (type === 0) {
    return 'still'
  }
  return type === 4 || type === 5 ? 'fly' : 'walk'
}

/** List what a monster can do, using only the frames that it has. */
export function getMonsterActions(
  monster: MonsterTemplate,
  sprite: MonsterSprite,
  form: number,
): MonsterAction[] {
  const table = getFrameTable(monster.mobTemplateId, form)
  const movement = getMovementKind(monster.type)
  const looks = sprite.frames.map((parts) => JSON.stringify(parts))
  const keep = (frames: number[] = []) => frames.filter((frame) => frame < looks.length)

  const stand = keep(table.stand)
  const standLooks = new Set(stand.map((frame) => looks[frame]))
  /** Some monsters repeat their standing pose where an action should be. */
  const keepAction = (frames?: number[]) => {
    const kept = keep(frames)
    return kept.some((frame) => !standLooks.has(looks[frame])) ? kept : []
  }

  const actions: MonsterAction[] = [{ labelKey: 'actionStand', frames: stand }]

  if (movement !== 'still') {
    const { left, right } = getFramesBox(sprite, [0])
    const move = keepAction((right - left <= NARROW_WIDTH && table.moveFast) || table.move)
    // The slowest walkers only take a step on every other tick.
    const frames = movement === 'walk' && monster.speed === 1 ? hold(2, ...move) : move
    actions.push({ labelKey: movement === 'fly' ? 'actionFly' : 'actionWalk', frames })
  }

  const attacks = (table.attacks ?? []).map(keepAction).filter((frames) => frames.length)
  for (const [index, frames] of attacks.entries()) {
    actions.push({
      labelKey: 'actionAttack',
      number: attacks.length > 1 ? index + 1 : undefined,
      frames: [...frames, ...hold(REST_TICKS, ...stand.slice(0, 1))],
    })
  }

  actions.push({ labelKey: 'actionHurt', frames: keepAction(table.hurt) })
  actions.push({ labelKey: 'actionDie', frames: keepAction(table.die) })
  return actions.filter((action) => action.frames.length)
}
