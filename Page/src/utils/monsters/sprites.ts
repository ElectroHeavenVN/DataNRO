import hirudegarnUrl from '../../assets/monsters/100.png'
import hirudegarnShellUrl from '../../assets/monsters/101.png'
import octopusUrl from '../../assets/monsters/108.png'
import { fetchJson, getTeaMobiUrl } from '../common'
import { loadGameImage } from '../gameImages'
import { loadShadow, toFrames, type EffectData, type Sprite } from '../sprites'

interface BossFile {
  imageUrl: string
  loadData: () => Promise<{ default: EffectData }>
}

const hirudegarn: BossFile = {
  imageUrl: hirudegarnUrl,
  loadData: () => import('../../assets/monsters/100.json'),
}

/**
 * Bosses whose frames come with the game. What the server sends for them is unusable.
 * Each entry is one form of the boss.
 */
const BOSS_FILES: Readonly<Record<number, readonly BossFile[]>> = {
  70: [
    {
      imageUrl: hirudegarnShellUrl,
      loadData: () => import('../../assets/monsters/101.json'),
    },
    hirudegarn,
    hirudegarn,
  ],
  71: [{ imageUrl: octopusUrl, loadData: () => import('../../assets/monsters/108.json') }],
}

const BIG_SHADOW_IDS: readonly number[] = [70, 71, 72, 76, 77]

/** Piano has a picture but no frames, so show the one complete pose in that picture. */
const STILL_POSES: Readonly<Record<number, EffectData>> = {
  85: {
    imgInfo: [{ id: 0, x0: 80, y0: 243, w: 59, h: 88 }],
    frame: [{ dx: [-29], dy: [-87], idImg: [0] }],
  },
}

export function getFormCount(monsterId: number): number {
  return BOSS_FILES[monsterId]?.length ?? 1
}

let effectDataPromise: Promise<EffectData[]> | null = null

function loadEffectData(): Promise<EffectData[]> {
  effectDataPromise ??= fetchJson<EffectData[]>(getTeaMobiUrl('MobTemplateEffectData.json')).catch(
    (err: unknown) => {
      // Let the next attempt download it again.
      effectDataPromise = null
      throw err
    },
  )
  return effectDataPromise
}

/** Load the picture and frames of a monster. Resolves to `null` when there are none. */
export async function loadMonsterSprite(monsterId: number, form: number): Promise<Sprite | null> {
  const boss = BOSS_FILES[monsterId]?.[form]
  const [data, image, shadow] = await Promise.all([
    boss
      ? boss.loadData().then((file) => file.default)
      : loadEffectData().then((all) => all[monsterId]),
    loadGameImage(boss?.imageUrl ?? getTeaMobiUrl(`MobImg/${monsterId}.png`)),
    loadShadow(BIG_SHADOW_IDS.includes(monsterId) ? 'big' : 'small'),
  ])
  const usable = data?.frame.length ? data : STILL_POSES[monsterId]
  return image && usable ? { frames: toFrames(usable, image), shadow } : null
}
