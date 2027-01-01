import { getTeaMobiUrl } from '../common'

/** The downloaded pictures are four times larger than the size the game works with. */
const IMAGE_ZOOM = 4

/** A picture measured in game pixels. */
export interface GameImage {
  source: HTMLImageElement
  width: number
  height: number
}

const cache = new Map<string, Promise<GameImage | null>>()

/** Load a file of the `Resources` folder. Resolves to `null` when there is no such file. */
export function loadResource(name: string): Promise<GameImage | null> {
  const cached = cache.get(name)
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
    source.src = getTeaMobiUrl(`Resources/${name}`)
  })
  cache.set(name, promise)
  return promise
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
