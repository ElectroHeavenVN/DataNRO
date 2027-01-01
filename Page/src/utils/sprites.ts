import bigShadowUrl from '../assets/sprites/shadow-big.png'
import shadowUrl from '../assets/sprites/shadow.png'
import { IMAGE_ZOOM, loadGameImage, type GameImage } from './gameImages'

/** Area in game pixels. The feet of the character are at 0, 0. */
export interface Box {
  left: number
  top: number
  right: number
  bottom: number
}

/** A piece of a picture and where it goes. */
export interface SpritePart {
  image: GameImage
  sourceX: number
  sourceY: number
  width: number
  height: number
  x: number
  y: number
}

/** A character put together from pieces of pictures. */
export interface Sprite {
  frames: SpritePart[][]
  shadow: GameImage | null
}

/** Something a character does, as the frame to show on every tick of the game. */
export interface SpriteAction {
  labelKey: string
  /** Tells actions with the same label apart. */
  number?: number
  frames: number[]
}

/** Frames the way the game stores them. */
export interface EffectData {
  imgInfo: Array<{ id: number; x0: number; y0: number; w: number; h: number }>
  frame: Array<{ dx: number[]; dy: number[]; idImg: number[] }>
}

/** Show each frame for the given number of ticks. */
export function hold(ticks: number, ...frames: number[]): number[] {
  return frames.flatMap((frame) => Array<number>(ticks).fill(frame))
}

export function loadShadow(size: 'small' | 'big'): Promise<GameImage | null> {
  return loadGameImage(size === 'big' ? bigShadowUrl : shadowUrl)
}

/** Look up which piece of the picture goes where on every frame. */
export function toFrames({ imgInfo, frame }: EffectData, image: GameImage): SpritePart[][] {
  const pieces = new Map(imgInfo.map((info) => [info.id, info]))
  return frame.map(({ dx, dy, idImg }) =>
    idImg.flatMap((id, index) => {
      const piece = pieces.get(id)
      if (!piece) {
        return []
      }
      return {
        image,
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

/** The smallest area that holds all the given frames. */
export function getFramesBox(sprite: Sprite, frames: readonly number[]): Box {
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
  sprite: Sprite,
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
      part.image.source,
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
