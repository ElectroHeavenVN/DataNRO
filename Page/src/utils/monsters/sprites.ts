import hirudegarnUrl from '../../assets/monsters/100.png'
import hirudegarnShellUrl from '../../assets/monsters/101.png'
import octopusUrl from '../../assets/monsters/108.png'
import bigShadowUrl from '../../assets/monsters/shadow-big.png'
import shadowUrl from '../../assets/monsters/shadow.png'
import { fetchJson, getTeaMobiUrl } from '../common'
import { IMAGE_ZOOM, loadGameImage, type GameImage } from '../gameImages'

/** Area in game pixels. The feet of the monster are at 0, 0. */
export interface Box {
  left: number
  top: number
  right: number
  bottom: number
}

/** A piece of the monster's picture and where it goes. */
interface SpritePart {
  sourceX: number
  sourceY: number
  width: number
  height: number
  x: number
  y: number
}

export interface MonsterSprite {
  image: GameImage
  frames: SpritePart[][]
  shadow: GameImage | null
}

/** Frames of a monster the way the game stores them. */
interface EffectData {
  imgInfo: Array<{ id: number; x0: number; y0: number; w: number; h: number }>
  frame: Array<{ dx: number[]; dy: number[]; idImg: number[] }>
}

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

function toFrames({ imgInfo, frame }: EffectData): SpritePart[][] {
  const pieces = new Map(imgInfo.map((info) => [info.id, info]))
  return frame.map(({ dx, dy, idImg }) =>
    idImg.flatMap((id, index) => {
      const piece = pieces.get(id)
      if (!piece) {
        return []
      }
      return {
        sourceX: piece.x0,
        sourceY: piece.y0,
        width: piece.w,
        height: piece.h,
        x: dx[index] ?? 0,
        y: dy[index] ?? 0,
      }
    }),
  )
}

/** Load the picture and frames of a monster. Resolves to `null` when there are none. */
export async function loadMonsterSprite(
  monsterId: number,
  form: number,
): Promise<MonsterSprite | null> {
  const boss = BOSS_FILES[monsterId]?.[form]
  const [data, image, shadow] = await Promise.all([
    boss
      ? boss.loadData().then((file) => file.default)
      : loadEffectData().then((all) => all[monsterId]),
    loadGameImage(boss?.imageUrl ?? getTeaMobiUrl(`MobImg/${monsterId}.png`)),
    loadGameImage(BIG_SHADOW_IDS.includes(monsterId) ? bigShadowUrl : shadowUrl),
  ])
  const usable = data?.frame.length ? data : STILL_POSES[monsterId]
  return image && usable ? { image, frames: toFrames(usable), shadow } : null
}

/** The smallest area that holds all the given frames. */
export function getFramesBox(sprite: MonsterSprite, frames: readonly number[]): Box {
  const parts = frames.flatMap((frame) => sprite.frames[frame] ?? [])
  if (!parts.length) {
    return { left: 0, top: 0, right: 1, bottom: 1 }
  }
  return {
    left: Math.min(...parts.map((part) => part.x)),
    top: Math.min(...parts.map((part) => part.y)),
    right: Math.max(...parts.map((part) => part.x + part.width)),
    bottom: Math.max(...parts.map((part) => part.y + part.height)),
  }
}

/** Empty pixels around a frame, so that its edges stay smooth when it is resized. */
const PADDING = 2

let assemblyCanvas: HTMLCanvasElement | undefined

/**
 * Paint one frame with the feet of the monster at the given point of the canvas.
 *
 * The parts are put together at their original size first. Resizing them one by one would pick up
 * colours of the parts next to them in the picture.
 */
export function paintFrame(
  ctx: CanvasRenderingContext2D,
  sprite: MonsterSprite,
  frame: number,
  x: number,
  y: number,
  scale: number,
) {
  assemblyCanvas ??= document.createElement('canvas')
  const assembly = assemblyCanvas.getContext('2d')
  if (!assembly) {
    return
  }
  const { left, top, right, bottom } = getFramesBox(sprite, [frame])
  const width = (right - left) * IMAGE_ZOOM + PADDING * 2
  const height = (bottom - top) * IMAGE_ZOOM + PADDING * 2
  // Setting the size also clears the canvas.
  assemblyCanvas.width = width
  assemblyCanvas.height = height
  for (const part of sprite.frames[frame] ?? []) {
    const partWidth = part.width * IMAGE_ZOOM
    const partHeight = part.height * IMAGE_ZOOM
    assembly.drawImage(
      sprite.image.source,
      part.sourceX * IMAGE_ZOOM,
      part.sourceY * IMAGE_ZOOM,
      partWidth,
      partHeight,
      (part.x - left) * IMAGE_ZOOM + PADDING,
      (part.y - top) * IMAGE_ZOOM + PADDING,
      partWidth,
      partHeight,
    )
  }

  const ratio = scale / IMAGE_ZOOM
  ctx.imageSmoothingQuality = 'high'
  ctx.drawImage(
    assemblyCanvas,
    x + left * scale - PADDING * ratio,
    y + top * scale - PADDING * ratio,
    width * ratio,
    height * ratio,
  )
}
