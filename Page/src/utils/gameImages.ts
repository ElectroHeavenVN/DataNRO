import { getTeaMobiUrl } from './common'

/** The downloaded pictures are four times larger than the size the game works with. */
export const IMAGE_ZOOM = 4

/** The game advances its animations about 30 times per second. */
export const TICK_MS = 33

/** A picture measured in game pixels. */
export interface GameImage {
  source: HTMLImageElement
  width: number
  height: number
}

const cache = new Map<string, Promise<GameImage | null>>()

/** Load a picture of the game. Resolves to `null` when there is no such file. */
export function loadGameImage(url: string): Promise<GameImage | null> {
  const cached = cache.get(url)
  if (cached) {
    return cached
  }
  const promise = new Promise<GameImage | null>((resolve) => {
    const source = new Image()
    source.onload = () =>
      resolve({
        source,
        width: source.naturalWidth / IMAGE_ZOOM,
        height: source.naturalHeight / IMAGE_ZOOM,
      })
    source.onerror = () => resolve(null)
    source.src = url
  })
  cache.set(url, promise)
  return promise
}

export function getResourceUrl(name: string): string {
  return getTeaMobiUrl(`Resources/${name}`)
}

/** Load a file of the `Resources` folder. Resolves to `null` when there is no such file. */
export function loadResource(name: string): Promise<GameImage | null> {
  return loadGameImage(getResourceUrl(name))
}

/** Colour in the middle of the top or bottom edge, or `null` where the picture is see-through. */
export function readEdgeColor(image: GameImage, edge: 'top' | 'bottom'): string | null {
  const { source } = image
  const canvas = document.createElement('canvas')
  canvas.width = 1
  canvas.height = 1
  const ctx = canvas.getContext('2d')
  if (!ctx) {
    return null
  }
  const x = Math.floor(source.naturalWidth / 2)
  const y = edge === 'top' ? 0 : source.naturalHeight - 1
  ctx.drawImage(source, x, y, 1, 1, 0, 0, 1, 1)
  const [red, green, blue, alpha] = ctx.getImageData(0, 0, 1, 1).data
  return alpha === 255 ? `rgb(${red} ${green} ${blue})` : null
}

export async function downloadCanvas(canvas: HTMLCanvasElement, fileName: string): Promise<void> {
  const blob = await new Promise<Blob | null>((resolve) => canvas.toBlob(resolve))
  if (!blob) {
    throw new Error('The browser could not create the picture')
  }
  const url = URL.createObjectURL(blob)
  const link = document.createElement('a')
  link.href = url
  link.download = fileName
  link.click()
  setTimeout(() => URL.revokeObjectURL(url), 10_000)
}
