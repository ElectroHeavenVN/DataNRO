/*
 * Map backgrounds: which pictures they consist of and how the layers are stacked.
 * Everything is measured in game pixels. Layer 0 is the one closest to the player.
 */
import backgroundFile from '../../data/mapBackgrounds.json'

interface Decoration {
  image: string
  /** Position on screen, from the screen width and the tops of the layers. */
  at: (screenWidth: number, tops: readonly number[]) => [x: number, y: number]
}

export interface BackgroundLayout {
  /** Tops of the layers, from the horizon line and the layer heights. */
  tops: (horizon: number, heights: readonly number[]) => number[]
  /** How much slower than the camera a layer moves, as a power of two. 0 does not move. */
  slowdownX: readonly number[]
  slowdownY: readonly number[]
  /** Sideways movement of each layer per tick, for clouds and waves. */
  drift?: readonly number[]
  /** Extra copies of layer 0, this far below the first one. */
  repeatNearest?: readonly number[]
  /** Height in the map that the background is fixed to, instead of to the screen. */
  anchorY?: number
  /** Colour behind the layers, when it is not taken from the farthest one. */
  sky?: string
  /** Colour below the layers, when it is not taken from each of them. */
  ground?: string
  /** Sun, moon and planets, painted right after the farthest layer. */
  skyObjects?: readonly Decoration[]
  /** A building in front of the nearest layer. It moves with that layer. */
  landmark?: {
    image: string
    mirrored?: boolean
    at: (
      mapWidth: number,
      tops: readonly number[],
      width: number,
      height: number,
    ) => [number, number]
    slowdownY: number
  }
}

/** Stack layers upwards from the horizon. Each offset moves a layer down. */
function stack(...offsets: number[]): BackgroundLayout['tops'] {
  return (horizon, heights) => {
    let top = horizon
    return offsets.map((offset, index) => (top += offset - (heights[index] ?? 0)))
  }
}

const DEFAULT_LAYOUT: BackgroundLayout = {
  tops: stack(75, 50, 50, 90),
  slowdownX: [1, 3, 5, 7],
  slowdownY: [2, 3, 4, 6],
}

const SEA_LAYOUT: BackgroundLayout = {
  tops: stack(150, -60, -40, -10, 0),
  slowdownX: [1, 2, 3, 7, 8],
  slowdownY: [1, 2, 5, 8, 10],
  drift: [0, 0, 2, 0, 0],
}

const LAYOUTS: Record<number, BackgroundLayout> = {
  0: { ...DEFAULT_LAYOUT, tops: stack(70, 20, 30, 50) },
  1: {
    tops: (horizon, [near = 0, middle = 0]) => {
      const first = horizon - near + 120
      const second = first - middle + 40
      return [first, second, second - 90, second - 115]
    },
    slowdownX: [1, 2, 3, 7],
    slowdownY: [1, 2, 3, 6],
  },
  2: SEA_LAYOUT,
  3: {
    tops: (horizon, [near = 0, , far = 0]) => {
      const first = horizon - near + 10
      return [first, first + 80, first + 70 - far]
    },
    slowdownX: [1, 2, 3],
    slowdownY: [0, 0, 2],
    anchorY: 325,
  },
  4: {
    tops: (horizon, [near = 0, second = 0, third = 0]) => {
      const first = horizon - near + 130
      const middle = first - second
      return [first, middle, middle - third - 20, middle - third - 80]
    },
    slowdownX: [1, 2, 3, 7],
    slowdownY: [1, 2, 3, 7],
    drift: [0, 1, 0, 0],
  },
  5: {
    tops: stack(40, 10, 15, 50),
    slowdownX: [1, 2, 3, 7],
    slowdownY: [3, 6, 10, 15],
    repeatNearest: [27, 47],
    skyObjects: [
      { image: 'sun8', at: (width, tops) => [width / 2 - 50, (tops[3] ?? 0) + 20] },
      { image: 'sun8', at: (width, tops) => [width / 2 + 50, (tops[3] ?? 0) + 30] },
      { image: 'sun7', at: (width, tops) => [width / 2 + 20, (tops[3] ?? 0) - 30] },
    ],
  },
  6: {
    tops: stack(100, -30, 10, 15, 15),
    slowdownX: [1, 2, 3, 7, 8],
    slowdownY: [2, 3, 4, 7, 10],
    drift: [2, 0, 0, 0, 0],
    skyObjects: [
      { image: 'sun5', at: (width, tops) => [(width * 2) / 3, tops[4] ?? 0] },
      { image: 'sun6', at: (width, tops) => [(width * 2) / 3 - 100, (tops[4] ?? 0) + 20] },
      { image: 'sun6', at: (width, tops) => [(width * 2) / 3 - 40, (tops[4] ?? 0) + 60] },
    ],
  },
  7: {
    tops: (horizon, [near = 0, second = 0, third = 0]) => {
      const first = horizon - near + 20
      const middle = first - second + 15
      return [first, middle, middle - third + 20, middle - third - 10]
    },
    slowdownX: [1, 2, 3, 7],
    slowdownY: [3, 4, 5, 6],
  },
  8: {
    tops: (horizon, [, second = 0, third = 0, far = 0]) => {
      const first = horizon + 47
      const middle = first - second - 10
      const upper = middle - third + 40
      return [first, middle, upper, upper - far + 10]
    },
    slowdownX: [1, 2, 3, 7],
    slowdownY: [1, 2, 4, 8],
    skyObjects: [
      { image: 'sun9', at: (width, tops) => [width / 2 - 30, (tops[3] ?? 0) + 60] },
      { image: 'sun10', at: (width, tops) => [width / 2 + 20, (tops[3] ?? 0) + 10] },
    ],
  },
  9: {
    tops: stack(100, 22, 50, 0),
    slowdownX: [1, 2, 3, 7],
    slowdownY: [2, 3, 5, 8],
    skyObjects: [
      { image: 'sun11', at: (width) => [(width * 2) / 3, 20] },
      { image: 'sun12', at: (width) => [(width * 2) / 3 - 80, 40] },
      { image: 'sun12', at: (width) => [(width * 2) / 3 - 160, 60] },
    ],
  },
  10: {
    tops: stack(-45, -10),
    slowdownX: [1, 2],
    slowdownY: [0, 2],
    anchorY: 380,
    skyObjects: [
      { image: 'sun13', at: (width, tops) => [(width * 2) / 3, (tops[1] ?? 0) - 30] },
      { image: 'sun14', at: (width, tops) => [(width * 2) / 3 - 80, tops[1] ?? 0] },
    ],
  },
  11: {
    tops: stack(60, 5, -15),
    slowdownX: [1, 2, 0],
    slowdownY: [2, 3, 6],
    skyObjects: [{ image: 'sun15', at: (width, tops) => [width / 2 - 30, (tops[2] ?? 0) - 30] }],
    landmark: {
      image: 'b113',
      at: (_mapWidth, tops, width, height) => [400 - width / 2, (tops[0] ?? 0) + 30 - height],
      slowdownY: 2,
    },
  },
  12: {
    tops: (horizon) => [horizon + 40, horizon, horizon - 40],
    slowdownX: [1, 2, 3],
    slowdownY: [2, 3, 4],
    drift: [2, 1, 0],
    sky: '#8bcaff',
    ground: '#dbffff',
  },
  13: {
    tops: (horizon) => [horizon - 80],
    slowdownX: [1],
    slowdownY: [5],
    sky: '#e8f8f8',
    ground: '#e8f8f8',
    landmark: {
      image: 'b131',
      mirrored: true,
      at: (mapWidth, tops) => [mapWidth / 4, (tops[0] ?? 0) + 30],
      slowdownY: 3,
    },
  },
  15: {
    tops: (horizon) => [horizon - 20, horizon - 100],
    slowdownX: [1, 2],
    slowdownY: [2, 3],
    sky: '#282848',
  },
  16: {
    ...DEFAULT_LAYOUT,
    skyObjects: (
      [
        ['sun160', 90, 5],
        ['sun161', 170, -20],
        ['sun160', 250, -50],
        ['sun160', 320, -30],
        ['sun161', 400, -50],
        ['sun161', 450, 0],
        ['sun160', 500, -40],
      ] as const
    ).map(([image, x, y]) => {
      const size = image === 'sun160' ? 40 : 20
      return { image, at: (_width, tops) => [x - size / 2, (tops[2] ?? 0) + y - size] }
    }),
  },
  18: {
    ...DEFAULT_LAYOUT,
    skyObjects: [{ image: 'sun18', at: (width, tops) => [(width * 2) / 3, (tops[2] ?? 0) - 30] }],
  },
  19: { ...SEA_LAYOUT, drift: [0, 2, 1, 0, 0] },
}

export function getBackgroundLayout(type: number): BackgroundLayout {
  return LAYOUTS[type] ?? DEFAULT_LAYOUT
}

export interface MapBackground {
  type: number
  /** Ending of the picture names, for an alternative set with the same layout. */
  suffix: string
  hideNearest: boolean
  hideSkyObjects: boolean
  /** Distance that the layers are moved up. */
  raise: number
}

/**
 * Every background that there are pictures for. The part after the dash picks an
 * alternative set of pictures, just like in the names of the files.
 */
const BACKGROUND_IDS: readonly string[] = (
  '0 0-1 0-2 0-3 0-4 0-5 1 2 3 4 5 6 7 8 8-1 8-2 8-4 8-5 8-100 9 10 11 11-1 11-2 ' +
  '12 13 14 14-1 15 16 17 18 19 20 21'
).split(' ')

/** Whether this can be used as a background: an entry of the list above or a colour. */
export function isBackgroundId(id: string): boolean {
  return BACKGROUND_IDS.includes(id) || /^#[0-9a-f]{6}$/i.test(id)
}

interface BackgroundFile {
  tileSets: Record<string, string>
  maps: Record<string, string | null>
}

/**
 * The game server tells the client which background a map uses, and that number is
 * not part of the downloaded data. `mapBackgrounds.json` is the one place to set it:
 *
 * - `tileSets` holds the background of all maps drawn with a tile set. Tile sets 1 to
 *   12 and backgrounds 0 to 11 cover the same landscapes in the same order; the rest
 *   was matched by the pictures and the names of the maps.
 * - `maps` holds the maps that differ from their tile set. `null` means unknown, and a
 *   colour such as `#000000` is for indoor maps that the game paints in one colour.
 *
 * To see another background on a map, open `#/maps?map=68&bgid=0-4`.
 */
const file: BackgroundFile = backgroundFile

/** Background of a map: see `isBackgroundId`, or `null` when unknown. */
export function getBackgroundId(mapId: number, tileSet: number): string | null {
  const own = file.maps[mapId]
  return own === undefined ? (file.tileSets[tileSet] ?? null) : own
}

export function parseBackgroundId(id: string, mapId: number): MapBackground {
  const [type = 0, variant] = id.split('-').map(Number)
  const isType8 = type === 8
  return {
    type,
    suffix: variant ? `-${variant}` : '',
    // These rules for single maps are part of the game.
    hideNearest: isType8 && ((mapId >= 92 && mapId <= 96) || mapId === 51 || mapId === 52),
    hideSkyObjects: isType8 && mapId >= 90,
    raise: isType8 && mapId === 103 ? 100 : 0,
  }
}
