<script setup lang="ts">
import { computed, onMounted, onUnmounted, useTemplateRef, watch } from 'vue'
import { TICK_MS } from '../utils/gameImages'
import { getFramesBox, paintFrame, type MonsterSprite } from '../utils/monsters/sprites'

/** How high flying monsters stay above their shadow, in game pixels. */
const FLYING_HEIGHT = 24

const props = defineProps<{
  sprite: MonsterSprite
  /** The frame to show on every tick. Starts over at the end. */
  frames: readonly number[]
  /** Frames that must fit in the picture, so that its scale stays the same between actions. */
  fitFrames: readonly number[]
  flying: boolean
  playing: boolean
  /** Screen pixels per game pixel, at most. */
  maxScale: number
}>()

const canvas = useTemplateRef('canvas')

const groundY = computed(() => (props.flying ? FLYING_HEIGHT : 0))

const box = computed(() => {
  const area = getFramesBox(props.sprite, props.fitFrames)
  const shadowWidth = props.sprite.shadow?.width ?? 0
  const shadowHeight = props.sprite.shadow?.height ?? 0
  return {
    left: Math.min(area.left, -shadowWidth / 2),
    top: area.top,
    right: Math.max(area.right, shadowWidth / 2),
    bottom: Math.max(area.bottom, groundY.value + shadowHeight / 2),
  }
})

let animationFrame = 0
let lastTime = 0
let elapsed = 0
let paintedFrame = -1
let needsPaint = true

function getCurrentFrame(): number {
  return props.frames[Math.floor(elapsed / TICK_MS) % props.frames.length] ?? 0
}

function paint() {
  const element = canvas.value
  const ctx = element?.getContext('2d')
  const frame = getCurrentFrame()
  if (!element || !ctx || (!needsPaint && frame === paintedFrame)) {
    return
  }
  const pixelRatio = Math.min(window.devicePixelRatio, 2)
  const width = Math.round(element.clientWidth * pixelRatio)
  const height = Math.round(element.clientHeight * pixelRatio)
  if (!width || !height) {
    return
  }
  if (element.width !== width || element.height !== height) {
    element.width = width
    element.height = height
  }
  ctx.clearRect(0, 0, width, height)

  const { left, top, right, bottom } = box.value
  const scale = Math.min(
    width / (right - left),
    height / (bottom - top),
    props.maxScale * pixelRatio,
  )
  const x = Math.round(width / 2 - ((left + right) / 2) * scale)
  const y = Math.round(height / 2 - ((top + bottom) / 2) * scale)

  const { shadow } = props.sprite
  if (shadow) {
    ctx.drawImage(
      shadow.source,
      x - (shadow.width / 2) * scale,
      y + (groundY.value - shadow.height / 2) * scale,
      shadow.width * scale,
      shadow.height * scale,
    )
  }
  paintFrame(ctx, props.sprite, frame, x, y, scale)
  paintedFrame = frame
  needsPaint = false
}

function run(time: number) {
  animationFrame = requestAnimationFrame(run)
  // A hidden tab must not make the animation jump.
  elapsed += lastTime ? Math.min(time - lastTime, 100) : 0
  lastTime = time
  paint()
}

function restart() {
  cancelAnimationFrame(animationFrame)
  lastTime = 0
  paint()
  if (props.playing) {
    animationFrame = requestAnimationFrame(run)
  }
}

watch(
  () => props.frames,
  () => {
    elapsed = 0
  },
)
watch(
  () => [props.sprite, props.frames, props.fitFrames, props.playing],
  () => {
    needsPaint = true
    restart()
  },
  { flush: 'post' },
)

let resizeObserver: ResizeObserver | undefined

onMounted(() => {
  resizeObserver = new ResizeObserver(() => {
    needsPaint = true
    paint()
  })
  if (canvas.value) {
    resizeObserver.observe(canvas.value)
  }
  restart()
})

onUnmounted(() => {
  resizeObserver?.disconnect()
  cancelAnimationFrame(animationFrame)
})

defineExpose({ getCurrentFrame })
</script>

<template>
  <canvas ref="canvas" />
</template>

<style scoped>
canvas {
  display: block;
  width: 100%;
  height: 100%;
}
</style>
