import { fetchJson, getTeaMobiUrl } from '../common'
import {
  getBackgroundId,
  getBackgroundLayout,
  parseBackgroundId,
  type BackgroundLayout,
} from './backgrounds'
import {
  IMAGE_ZOOM,
  getResourceUrl,
  loadResource,
  readEdgeColor,
  type GameImage,
} from '../gameImages'

export const TILE_SIZE = 24

/** Bits that describe how a tile behaves. Only the ones that change its looks are listed. */
const WATERFALL = 0x20
const WATER_SURFACE = 0x40
const WATERFALL_TOP = 0x80
const HIDDEN = 0x100
const LOWERED = 0x200

/** This tile set only marks where the ground is; the game does not paint it. */
const INVISIBLE_TILE_SET = 13

const UNKNOWN_SKY = '#b9d9ea'

interface MapTemplate {
  id: number
  width: number
  height: number
  maps: number[]
}

interface TileTypes {
  tileType: number[][]
  tileIndex: number[][][]
}

interface BackgroundLayer {
  image: GameImage
  topColor: string | null
  bottomColor: string | null
}

interface SceneBackground {
  layout: BackgroundLayout
  layers: (BackgroundLayer | null)[]
  skyObjects: { image: GameImage; at: (width: number, tops: readonly number[]) => number[] }[]
  landmark: GameImage | null
  raise: number
}

export interface MapScene {
  /** Size in tiles, including the border that the game never shows. */
  columns: number
  rows: number
  /** The part that can be seen, in game pixels. */
  left: number
  width: number
  height: number
  /** Whether anything moves while the camera stands still. */
  animated: boolean
  /** See `getBackgroundId`. */
  backgroundId: string | null
  tiles: number[]
  flags: Int32Array
  tileImages: Map<number, GameImage>
  water: GameImage | null
  waterfall: GameImage | null
  waterfallTop: GameImage | null
  background: SceneBackground | null
  solidColor: string
}

/** Camera position and size, in game pixels. */
export interface MapView {
  x: number
  y: number
  width: number
  height: number
}

interface MapFiles {
  templates: Map<number, MapTemplate>
  tileSets: Record<string, number>
  types: TileTypes
}

let tileSetsPromise: Promise<Record<string, number>> | null = null

/** The tile set of each map, by map ID. Maps that cannot be drawn are not listed. */
export function loadTileSets(): Promise<Record<string, number>> {
  tileSetsPromise ??= fetchJson<Record<string, number>>(getTeaMobiUrl('MapTileIDs.json'))
    .then((tileSets) =>
      Object.fromEntries(Object.entries(tileSets).filter(([, tileSet]) => tileSet > 0)),
    )
    .catch((err: unknown) => {
      // Let the next map try again.
      tileSetsPromise = null
      throw err
    })
  return tileSetsPromise
}

function getTileName(tileSet: number, tile: number): string {
  return `${tileSet}$${tile}`
}

export function getTileUrl(tileSet: number, tile: number): string {
  return getResourceUrl(getTileName(tileSet, tile))
}

let filesPromise: Promise<MapFiles> | null = null

function loadMapFiles(): Promise<MapFiles> {
  filesPromise ??= Promise.all([
    fetchJson<MapTemplate[]>(getTeaMobiUrl('MapTemplates.json')),
    loadTileSets(),
    fetchJson<TileTypes>(getTeaMobiUrl('TileTypeAndIndex.json')),
  ])
    .then(([templates, tileSets, types]) => ({
      templates: new Map(templates.map((template) => [template.id, template])),
      tileSets,
      types,
    }))
    .catch((err: unknown) => {
      // Let the next map try again.
      filesPromise = null
      throw err
    })
  return filesPromise
}

function readTileFlags(tiles: readonly number[], tileSet: number, types: TileTypes): Int32Array {
  const flagsByTile = new Map<number, number>()
  const indexes = types.tileIndex[tileSet - 1] ?? []
  types.tileType[tileSet - 1]?.forEach((flag, group) => {
    for (const tile of indexes[group] ?? []) {
      flagsByTile.set(tile, (flagsByTile.get(tile) ?? 0) | flag)
    }
  })
  return Int32Array.from(tiles, (tile) => flagsByTile.get(tile) ?? 0)
}

/** The pictures of type 8-100 do not follow the naming of the others. */
const MIXED_LAYERS = ['b100', 'b100', 'b82-1', 'b93']

async function loadBackground(id: string, mapId: number): Promise<SceneBackground> {
  const { type, suffix, hideNearest, hideSkyObjects, raise } = parseBackgroundId(id, mapId)
  const layout = getBackgroundLayout(type)
  const getName = (index: number) =>
    (suffix === '-100' && MIXED_LAYERS[index]) || `b${type}${index}${suffix}`
  const [images, skyObjects, landmark] = await Promise.all([
    Promise.all(
      layout.slowdownX.map(
        async (_, index) =>
          (await loadResource(getName(index))) ??
          // The game falls back to the nearest layer as well.
          (await loadResource(`b${type}0`)),
      ),
    ),
    Promise.all(
      (hideSkyObjects || suffix ? [] : (layout.skyObjects ?? [])).map(async ({ image, at }) => ({
        image: await loadResource(image),
        at,
      })),
    ),
    layout.landmark ? loadResource(`${layout.landmark.image}${suffix}`) : null,
  ])
  return {
    layout,
    layers: images.map((image, index) =>
      image && !(index === 0 && hideNearest)
        ? {
            image,
            topColor: readEdgeColor(image, 'top'),
            bottomColor: readEdgeColor(image, 'bottom'),
          }
        : null,
    ),
    skyObjects: skyObjects.flatMap(({ image, at }) => (image ? [{ image, at }] : [])),
    landmark,
    raise,
  }
}

function getWaterImageName(tileSet: number): string {
  switch (tileSet) {
    case 5:
      return 'wtsN'
    case 8:
      return 'wtsN2'
    case 32:
      return 'water_flow_32'
    case 33:
      return 'water_flow_20'
    default:
      return 'wts'
  }
}

const sceneCache = new Map<string, Promise<MapScene | null>>()

async function createScene(mapId: number, givenBackgroundId: string): Promise<MapScene | null> {
  const { templates, tileSets, types } = await loadMapFiles()
  const template = templates.get(mapId)
  const tileSet = tileSets[mapId]
  if (!template || !tileSet) {
    return null
  }

  const { width: columns, height: rows, maps: tiles } = template
  const flags = readTileFlags(tiles, tileSet, types)
  const has = (flag: number) => flags.some((value) => (value & flag) !== 0)
  const backgroundId = givenBackgroundId || getBackgroundId(mapId, tileSet)
  const isColor = backgroundId?.startsWith('#') ?? false
  const usedTiles = tileSet === INVISIBLE_TILE_SET ? [] : [...new Set(tiles)].filter(Boolean)

  const [loadedTiles, water, waterfall, waterfallTop, background] = await Promise.all([
    Promise.all(
      usedTiles.map(
        async (tile) => [tile, await loadResource(getTileName(tileSet, tile))] as const,
      ),
    ),
    has(WATER_SURFACE) ? loadResource(getWaterImageName(tileSet)) : null,
    has(WATERFALL) ? loadResource('wtf') : null,
    has(WATERFALL_TOP) ? loadResource('twtf') : null,
    backgroundId && !isColor ? loadBackground(backgroundId, mapId) : null,
  ])

  return {
    columns,
    rows,
    left: TILE_SIZE,
    width: (columns - 2) * TILE_SIZE,
    height: (rows - 1) * TILE_SIZE,
    animated: Boolean(
      water || waterfall || waterfallTop || background?.layout.drift?.some((speed) => speed > 0),
    ),
    backgroundId,
    tiles,
    flags,
    tileImages: new Map(loadedTiles.flatMap(([tile, image]) => (image ? [[tile, image]] : []))),
    water,
    waterfall,
    waterfallTop,
    background,
    solidColor: backgroundId && isColor ? backgroundId : UNKNOWN_SKY,
  }
}

/**
 * Load everything needed to paint a map, with its own background unless another one is
 * given. Resolves to `null` when the data of the map is missing.
 */
export function loadMapScene(mapId: number, backgroundId = ''): Promise<MapScene | null> {
  const key = `${mapId}:${backgroundId}`
  const cached = sceneCache.get(key)
  if (cached) {
    return cached
  }
  const promise = createScene(mapId, backgroundId).catch((err: unknown) => {
    sceneCache.delete(key)
    throw err
  })
  sceneCache.set(key, promise)
  return promise
}

/**
 * Paints in game pixels, rounded to canvas pixels so that no seams show between tiles.
 * The origin is the canvas pixel of the whole picture that the canvas starts at.
 */
class Painter {
  constructor(
    readonly ctx: CanvasRenderingContext2D,
    private readonly scale: number,
    private readonly originX = 0,
    private readonly originY = 0,
  ) {}

  fill(color: string, x: number, y: number, width: number, height: number) {
    const [left, top, right, bottom] = this.round(x, y, width, height)
    if (bottom > top) {
      this.ctx.fillStyle = color
      this.ctx.fillRect(left, top, right - left, bottom - top)
    }
  }

  image(image: GameImage, x: number, y: number, mirrored = false) {
    const [left, top, right, bottom] = this.round(x, y, image.width, image.height)
    if (!mirrored) {
      this.ctx.drawImage(image.source, left, top, right - left, bottom - top)
      return
    }
    this.ctx.save()
    this.ctx.translate(right, top)
    this.ctx.scale(-1, 1)
    this.ctx.drawImage(image.source, 0, 0, right - left, bottom - top)
    this.ctx.restore()
  }

  /** One tile-sized picture out of a column of animation frames. */
  frame(image: GameImage, frame: number, x: number, y: number) {
    const size = image.source.naturalWidth
    const [left, top, right, bottom] = this.round(x, y, TILE_SIZE, TILE_SIZE)
    const width = right - left
    this.ctx.drawImage(image.source, 0, frame * size, size, size, left, top, width, bottom - top)
  }

  private round(x: number, y: number, width: number, height: number) {
    const { scale, originX, originY } = this
    return [
      Math.round(x * scale) - originX,
      Math.round(y * scale) - originY,
      Math.round((x + width) * scale) - originX,
      Math.round((y + height) * scale) - originY,
    ] as const
  }
}

function slowDown(distance: number, power: number | undefined): number {
  return power ? distance / 2 ** power : 0
}

function paintBackground(
  painter: Painter,
  background: SceneBackground,
  scene: MapScene,
  view: MapView,
  tick: number,
) {
  const { layout, layers, raise } = background
  const horizon = (view.height * 2) / 3
  // Like the game, never scroll the background further than one screen.
  const cameraY = Math.min(view.y, view.height)
  const shiftY = layout.anchorY === undefined ? 0 : layout.anchorY - horizon - view.y
  const tops = layout
    .tops(
      horizon,
      layers.map((layer) => layer?.image.height ?? 0),
    )
    .map((top) => top - raise)

  if (layout.sky) {
    painter.fill(layout.sky, 0, 0, view.width, view.height)
  }

  for (let index = layers.length - 1; index >= 0; index--) {
    const layer = layers[index]
    const isFarthest = index === layers.length - 1
    if (layer) {
      const { image, topColor, bottomColor } = layer
      const camera = view.x + (layout.drift?.[index] ?? 0) * tick
      const offset = slowDown(camera, layout.slowdownX[index]) % image.width
      const top = (tops[index] ?? 0) - slowDown(cameraY, layout.slowdownY[index]) + shiftY

      if (isFarthest && !layout.sky && topColor) {
        painter.fill(topColor, 0, 0, view.width, top)
      }
      for (const extra of [0, ...(index === 0 ? (layout.repeatNearest ?? []) : [])]) {
        for (let x = -offset; x < view.width; x += image.width) {
          painter.image(image, x, top + extra)
        }
        // Hide the gap below a layer that fades out with the colour of the next one.
        const color = layout.ground ?? bottomColor ?? layers[index - 1]?.topColor
        if (color) {
          const bottom = top + extra + image.height
          painter.fill(color, 0, bottom, view.width, view.height - bottom)
        }
      }
    }
    if (isFarthest) {
      for (const { image, at } of background.skyObjects) {
        const [x = 0, y = 0] = at(view.width, tops)
        painter.image(image, x, y + shiftY)
      }
    }
  }

  const { landmark } = background
  if (landmark && layout.landmark) {
    const { at, slowdownY, mirrored } = layout.landmark
    const mapWidth = scene.columns * TILE_SIZE
    const [left, top] = at(mapWidth, tops, landmark.width, landmark.height)
    const x = left - slowDown(view.x, layout.slowdownX[0])
    const y = top - slowDown(cameraY, slowdownY)
    painter.image(landmark, x, y)
    if (mirrored) {
      painter.image(landmark, x + landmark.width, y, true)
    }
  }
}

/** Columns and rows, both ends included. */
interface TileRange {
  firstColumn: number
  lastColumn: number
  firstRow: number
  lastRow: number
}

function getTileRange(scene: MapScene, view: MapView): TileRange {
  return {
    firstColumn: Math.max(1, Math.floor(view.x / TILE_SIZE)),
    lastColumn: Math.min(scene.columns - 2, Math.floor((view.x + view.width) / TILE_SIZE)),
    firstRow: Math.max(0, Math.floor(view.y / TILE_SIZE)),
    // One more row, because water reaches half a tile above its own.
    lastRow: Math.min(scene.rows - 1, Math.floor((view.y + view.height) / TILE_SIZE) + 1),
  }
}

/** Paint everything but the water. */
function paintGround(painter: Painter, scene: MapScene, range: TileRange) {
  for (let row = range.firstRow; row <= range.lastRow; row++) {
    for (let column = range.firstColumn; column <= range.lastColumn; column++) {
      const index = row * scene.columns + column
      const flag = scene.flags[index] ?? 0
      const image = scene.tileImages.get(scene.tiles[index] ?? 0)
      if (!image || flag & (HIDDEN | WATERFALL | WATERFALL_TOP)) {
        continue
      }
      const x = column * TILE_SIZE
      const y = row * TILE_SIZE
      painter.image(image, x, y)
      if (flag & LOWERED) {
        painter.image(image, x, y + 1)
      }
    }
  }
}

function getWaterfallFrame(tick: number): number {
  return (tick % 8) >> 1
}

function getWaterFrame(tick: number): number {
  return (tick % 8) >> 2
}

function paintWater(painter: Painter, scene: MapScene, range: TileRange, tick: number) {
  const { water, waterfall, waterfallTop } = scene
  if (!water && !waterfall && !waterfallTop) {
    return
  }
  const surface: [x: number, y: number][] = []
  for (let row = range.firstRow; row <= range.lastRow; row++) {
    for (let column = range.firstColumn; column <= range.lastColumn; column++) {
      const flag = scene.flags[row * scene.columns + column] ?? 0
      const x = column * TILE_SIZE
      const y = row * TILE_SIZE
      if (!(flag & HIDDEN)) {
        const image = flag & WATERFALL ? waterfall : flag & WATERFALL_TOP ? waterfallTop : null
        if (image) {
          painter.frame(image, getWaterfallFrame(tick), x, y)
        }
      }
      if (flag & WATER_SURFACE) {
        surface.push([x, y - TILE_SIZE / 2])
      }
    }
  }
  if (water) {
    // In front of the waterfalls.
    for (const [x, y] of surface) {
      painter.frame(water, getWaterFrame(tick), x, y)
    }
  }
}

/** Something that changes whenever the picture does while the camera stands still. */
export function getMovingFrame(scene: MapScene, tick: number): number {
  if (scene.background?.layout.drift) {
    return tick
  }
  if (scene.waterfall || scene.waterfallTop) {
    return getWaterfallFrame(tick)
  }
  return scene.water ? getWaterFrame(tick) : 0
}

/** Columns and rows of a chunk. */
const CHUNK_TILES = 8
const CHUNK_SIZE = CHUNK_TILES * TILE_SIZE
/** Chunks out of sight are kept up to this size, to have them ready when moving back. */
const MAX_CHUNK_PIXELS = 8_000_000
/** Chunks to paint again per frame after zooming, so that no single frame takes long. */
const SHARPENED_PER_FRAME = 2

/** A square part of the ground, painted once to be used for many frames. */
interface Chunk {
  canvas: HTMLCanvasElement
  scale: number
}

/**
 * Paints the part of a map seen by the camera, again and again. The ground consists of
 * hundreds of tiles, which is too much for a phone to paint for every frame, so it is
 * painted in chunks that are kept.
 */
export class MapPainter {
  /** The least recently used chunks come first. */
  private readonly chunks = new Map<string, Chunk>()
  private lastScale = 0

  constructor(private readonly scene: MapScene) {}

  /**
   * `scale` is canvas pixels per game pixel. Returns whether the picture is still blurred
   * from zooming, and needs to be painted again in the next frame.
   */
  paint(ctx: CanvasRenderingContext2D, view: MapView, scale: number, tick: number): boolean {
    const { scene } = this
    ctx.imageSmoothingQuality = 'high'
    paintBehindGround(new Painter(ctx, scale), scene, view, tick)

    const left = Math.round(view.x * scale)
    const top = Math.round(view.y * scale)
    const range = getTileRange(scene, view)
    const painter = new Painter(ctx, scale, left, top)
    let blurred = false
    if (scale > IMAGE_ZOOM) {
      // Only a few tiles are in sight, which takes less time than stretching chunks.
      paintGround(painter, scene, range)
    } else {
      blurred = this.paintChunks(ctx, left, top, range, scale)
    }
    paintWater(painter, scene, range, tick)
    return blurred
  }

  /** Give the memory back right away; some browsers take long to do so by themselves. */
  clear() {
    for (const key of this.chunks.keys()) {
      this.drop(key)
    }
  }

  private paintChunks(
    ctx: CanvasRenderingContext2D,
    left: number,
    top: number,
    range: TileRange,
    scale: number,
  ): boolean {
    const zooming = scale !== this.lastScale
    this.lastScale = scale
    const visible = new Set<string>()
    // Stretching a whole chunk in high quality takes longer than painting its tiles again.
    ctx.imageSmoothingQuality = 'low'
    let sharpened = 0
    let blurred = false

    const lastColumn = Math.floor(range.lastColumn / CHUNK_TILES)
    const lastRow = Math.floor(range.lastRow / CHUNK_TILES)
    for (let row = Math.floor(range.firstRow / CHUNK_TILES); row <= lastRow; row++) {
      for (
        let column = Math.floor(range.firstColumn / CHUNK_TILES);
        column <= lastColumn;
        column++
      ) {
        const key = `${column}:${row}`
        let chunk = this.chunks.get(key)
        if (chunk && chunk.scale !== scale) {
          // While zooming, stretching the chunk is good enough.
          if (!zooming && sharpened < SHARPENED_PER_FRAME) {
            sharpened++
            chunk = undefined
          } else {
            blurred = true
          }
        }
        chunk ??= this.createChunk(column, row, scale)
        this.chunks.delete(key)
        this.chunks.set(key, chunk)
        visible.add(key)

        const x = Math.round(column * CHUNK_SIZE * scale)
        const y = Math.round(row * CHUNK_SIZE * scale)
        const width = Math.round((column + 1) * CHUNK_SIZE * scale) - x
        const height = Math.round((row + 1) * CHUNK_SIZE * scale) - y
        ctx.imageSmoothingEnabled = width !== chunk.canvas.width
        ctx.drawImage(chunk.canvas, x - left, y - top, width, height)
      }
    }
    ctx.imageSmoothingEnabled = true
    ctx.imageSmoothingQuality = 'high'
    this.dropUnused(visible)
    return blurred
  }

  private createChunk(column: number, row: number, scale: number): Chunk {
    const x = Math.round(column * CHUNK_SIZE * scale)
    const y = Math.round(row * CHUNK_SIZE * scale)
    const canvas = document.createElement('canvas')
    canvas.width = Math.round((column + 1) * CHUNK_SIZE * scale) - x
    canvas.height = Math.round((row + 1) * CHUNK_SIZE * scale) - y
    const ctx = canvas.getContext('2d')
    if (ctx) {
      ctx.imageSmoothingQuality = 'high'
      const { columns, rows } = this.scene
      const firstColumn = column * CHUNK_TILES
      const firstRow = row * CHUNK_TILES
      paintGround(new Painter(ctx, scale, x, y), this.scene, {
        firstColumn: Math.max(1, firstColumn),
        lastColumn: Math.min(columns - 2, firstColumn + CHUNK_TILES - 1),
        // Lowered tiles reach into the next row.
        firstRow: Math.max(0, firstRow - 1),
        lastRow: Math.min(rows - 1, firstRow + CHUNK_TILES - 1),
      })
    }
    return { canvas, scale }
  }

  private dropUnused(visible: ReadonlySet<string>) {
    let pixels = 0
    for (const { canvas } of this.chunks.values()) {
      pixels += canvas.width * canvas.height
    }
    for (const [key, { canvas }] of this.chunks) {
      if (pixels <= MAX_CHUNK_PIXELS) {
        return
      }
      if (!visible.has(key)) {
        pixels -= canvas.width * canvas.height
        this.drop(key)
      }
    }
  }

  private drop(key: string) {
    const chunk = this.chunks.get(key)
    if (chunk) {
      chunk.canvas.width = 0
      chunk.canvas.height = 0
      this.chunks.delete(key)
    }
  }
}

function paintBehindGround(painter: Painter, scene: MapScene, view: MapView, tick: number) {
  painter.fill(scene.solidColor, 0, 0, view.width, view.height)
  if (scene.background) {
    paintBackground(painter, scene.background, scene, view, tick)
  }
}

/** Paint the whole map into a new canvas. */
export function paintWholeMap(scene: MapScene, scale: number): HTMLCanvasElement {
  const canvas = document.createElement('canvas')
  canvas.width = Math.round(scene.width * scale)
  canvas.height = Math.round(scene.height * scale)
  const ctx = canvas.getContext('2d')
  if (ctx) {
    ctx.imageSmoothingQuality = 'high'
    const view = { x: scene.left, y: 0, width: scene.width, height: scene.height }
    paintBehindGround(new Painter(ctx, scale), scene, view, 0)
    const painter = new Painter(ctx, scale, Math.round(view.x * scale))
    const range = getTileRange(scene, view)
    paintGround(painter, scene, range)
    paintWater(painter, scene, range, 0)
  }
  return canvas
}
