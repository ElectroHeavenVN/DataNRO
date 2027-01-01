import shenronUrl from '../../assets/npcs/shenron.png'
import type { CharacterPart, NpcTemplate } from '../../types/data'
import { fetchJson, getTeaMobiUrl, resolveIconUrl } from '../common'
import { loadGameImage, type GameImage } from '../gameImages'
import { hold, loadShadow, toFrames, type Sprite, type SpritePart } from '../sprites'

type PartName = 'headId' | 'legId' | 'bodyId'

interface PartPlace {
  part: PartName
  /** Which picture of the part to use. */
  pose: number
  x: number
  y: number
}

/** The two frames of a standing character, in the order the parts are painted. */
const STANDING_FRAMES: readonly (readonly PartPlace[])[] = [
  [
    { part: 'headId', pose: 0, x: -13, y: -34 },
    { part: 'legId', pose: 1, x: -8, y: -10 },
    { part: 'bodyId', pose: 1, x: -9, y: -16 },
  ],
  [
    { part: 'headId', pose: 0, x: -13, y: -35 },
    { part: 'legId', pose: 1, x: -8, y: -10 },
    { part: 'bodyId', pose: 1, x: -9, y: -17 },
  ],
]

const STANDING = [...hold(5, 0), ...hold(10, 1)]

const SHENRON_ID = 24

/** The cat only talks in message boxes, and the dragon of Namek has the head of Goku as its parts. */
const WITHOUT_PICTURE_IDS: readonly number[] = [5, 27]

interface IconNpc {
  /** One frame for each icon. */
  icons: readonly number[]
  /** Place of the middle of the bottom edge on each frame. */
  offsets?: readonly { x: number; y: number }[]
  hasShadow?: boolean
  frames: number[]
}

/** NPCs the game paints from a single icon instead of a head, a body and legs. */
const ICON_NPCS: Readonly<Record<number, IconNpc>> = {
  // Chest
  3: { icons: [265], hasShadow: true, frames: [0] },
  // Senzu bean tree, at its first level
  4: { icons: [84], frames: [0] },
  // Zone sign
  6: { icons: [545], offsets: [{ x: 0, y: 5 }], hasShadow: true, frames: [0] },
  // The egg keeps shaking.
  50: {
    icons: [4664, 4664],
    offsets: [
      { x: 0, y: 0 },
      { x: -1, y: 0 },
    ],
    frames: [0, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 1, 0, 0],
  },
  // Watermelon, from sprout to ripe. Starts with the ripe one for when it does not move.
  51: { icons: [4669, 4670, 4671, 4672], frames: hold(30, 3, 0, 1, 2) },
}

/** Empty icons are at most this large, in game pixels. */
const BLANK_ICON_SIZE = 1

async function loadIcon(iconId: number): Promise<GameImage | null> {
  const image = await loadGameImage(await resolveIconUrl(iconId))
  return image && image.width > BLANK_ICON_SIZE && image.height > BLANK_ICON_SIZE ? image : null
}

const partsCache = new Map<string, Promise<CharacterPart[]>>()

function loadParts(serverId: string): Promise<CharacterPart[]> {
  const cached = partsCache.get(serverId)
  if (cached) {
    return cached
  }
  const promise = fetchJson<CharacterPart[]>(getTeaMobiUrl(`${serverId}/Parts.json`)).catch(
    (err: unknown) => {
      // Let the next attempt download it again.
      partsCache.delete(serverId)
      throw err
    },
  )
  partsCache.set(serverId, promise)
  return promise
}

function toSpritePart(image: GameImage, x: number, y: number): SpritePart {
  return { image, sourceX: 0, sourceY: 0, width: image.width, height: image.height, x, y }
}

async function loadIconFrames({ icons, offsets }: IconNpc): Promise<SpritePart[][]> {
  const images = await Promise.all(icons.map(loadIcon))
  return images.map((image, index) => {
    const { x, y } = offsets?.[index] ?? { x: 0, y: 0 }
    return image ? [toSpritePart(image, x - image.width / 2, y - image.height)] : []
  })
}

async function loadStandingFrames(npc: NpcTemplate, serverId: string): Promise<SpritePart[][]> {
  const parts = await loadParts(serverId)
  return Promise.all(
    STANDING_FRAMES.map(async (places) => {
      const pieces = await Promise.all(
        places.map(async ({ part, pose, x, y }) => {
          const picture = parts[npc[part]]?.pi[pose]
          const image = picture && (await loadIcon(picture.id))
          return image ? [toSpritePart(image, x + picture.dx, y + picture.dy)] : []
        }),
      )
      return pieces.flat()
    }),
  )
}

/** Put an NPC together. Resolves to `null` when there is no picture of it. */
export async function loadNpcSprite(npc: NpcTemplate, serverId: string): Promise<Sprite | null> {
  const id = npc.npcTemplateId
  if (WITHOUT_PICTURE_IDS.includes(id)) {
    return null
  }
  if (id === SHENRON_ID) {
    const [data, image] = await Promise.all([
      import('../../assets/npcs/shenron.json'),
      loadGameImage(shenronUrl),
    ])
    return image && { frames: toFrames(data.default, image), shadow: null }
  }
  const iconNpc = ICON_NPCS[id]
  const [frames, shadow] = await Promise.all([
    iconNpc ? loadIconFrames(iconNpc) : loadStandingFrames(npc, serverId),
    !iconNpc || iconNpc.hasShadow ? loadShadow('small') : null,
  ])
  return frames.some((parts) => parts.length) ? { frames, shadow } : null
}

/** The frame to show on every tick. */
export function getNpcFrames(npcId: number): number[] {
  return npcId === SHENRON_ID ? hold(3, 0, 1, 2, 3) : (ICON_NPCS[npcId]?.frames ?? STANDING)
}
