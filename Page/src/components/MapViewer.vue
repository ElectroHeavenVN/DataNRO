<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, shallowRef, useTemplateRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MapEntry } from '../types/data'
import { loadMapScene, paintMapScene, paintWholeMap, type MapScene } from '../utils/maps/scene'
import LoadingPage from './LoadingPage.vue'

/** The game advances its animations about 30 times per second. */
const TICK_MS = 33
const MAX_SCALE = 4
const ZOOM_STEP = 1.4
const PAN_STEP = 72
/** Larger canvases come out empty on iOS. */
const MAX_CANVAS_PIXELS = 16_000_000

const props = defineProps<{
  map: MapEntry
  /** Show this background instead of the map's own one. */
  backgroundId?: string
}>()

const emit = defineEmits<{
  close: []
}>()

const { t } = useI18n()

const dialog = useTemplateRef('dialog')
const stage = useTemplateRef('stage')
const canvas = useTemplateRef('canvas')

const scene = shallowRef<MapScene | null>(null)
const state = ref<'loading' | 'ready' | 'missing' | 'error'>('loading')
const playing = ref(!window.matchMedia('(prefers-reduced-motion: reduce)').matches)

const stageSize = ref({ width: 1, height: 1 })
/** Screen pixels per game pixel. */
const scale = ref(1)
const camera = ref({ x: 0, y: 0 })

const minScale = computed(() => {
  const { width, height } = stageSize.value
  return scene.value ? Math.min(width / scene.value.width, height / scene.value.height) : 1
})

const view = computed(() => ({
  width: Math.min(stageSize.value.width / scale.value, scene.value?.width ?? 1),
  height: Math.min(stageSize.value.height / scale.value, scene.value?.height ?? 1),
}))

function clamp(value: number, min: number, max: number): number {
  return Math.min(Math.max(value, min), Math.max(min, max))
}

function moveTo(x: number, y: number) {
  if (!scene.value) {
    return
  }
  const { left, width, height } = scene.value
  camera.value = {
    x: clamp(x, left, left + width - view.value.width),
    y: clamp(y, 0, height - view.value.height),
  }
  needsPaint = true
}

/** Zoom while keeping the given point of the picture in place. Defaults to the centre. */
function zoomTo(nextScale: number, pointX?: number, pointY?: number) {
  const x = pointX ?? (view.value.width * scale.value) / 2
  const y = pointY ?? (view.value.height * scale.value) / 2
  const mapX = camera.value.x + x / scale.value
  const mapY = camera.value.y + y / scale.value
  scale.value = clamp(nextScale, minScale.value, Math.max(MAX_SCALE, minScale.value))
  moveTo(mapX - x / scale.value, mapY - y / scale.value)
}

function measureStage() {
  const element = stage.value
  if (!element) {
    return
  }
  stageSize.value = { width: element.clientWidth, height: element.clientHeight }
  zoomTo(scale.value)
}

/** Start with the map filling the screen, at the bottom where the ground is. */
function resetView() {
  if (!scene.value) {
    return
  }
  const { width, height } = stageSize.value
  scale.value = clamp(
    Math.max(width / scene.value.width, height / scene.value.height),
    minScale.value,
    MAX_SCALE,
  )
  moveTo(0, scene.value.height)
}

// ---------- Painting ----------

let needsPaint = true
let animationFrame = 0
let lastTime = 0
let elapsed = 0
let paintedTick = -1

function paint(time: number) {
  animationFrame = requestAnimationFrame(paint)
  if (playing.value && lastTime) {
    // A hidden tab must not make the animation jump.
    elapsed += Math.min(time - lastTime, 100)
  }
  lastTime = time

  const tick = Math.floor(elapsed / TICK_MS)
  const ctx = canvas.value?.getContext('2d')
  if (!scene.value || !ctx || !canvas.value) {
    return
  }
  if (!needsPaint && !(scene.value.animated && tick !== paintedTick)) {
    return
  }

  const pixelRatio = Math.min(window.devicePixelRatio, 2)
  const width = Math.round(view.value.width * scale.value * pixelRatio)
  const height = Math.round(view.value.height * scale.value * pixelRatio)
  if (canvas.value.width !== width || canvas.value.height !== height) {
    canvas.value.width = width
    canvas.value.height = height
  }
  paintMapScene(
    ctx,
    scene.value,
    { ...camera.value, ...view.value },
    scale.value * pixelRatio,
    tick,
  )
  needsPaint = false
  paintedTick = tick
}

// ---------- Dragging, pinching, wheel and keyboard ----------

const pointers = new Map<number, { x: number; y: number }>()

function getPinch() {
  const [first, second] = [...pointers.values()]
  if (!first || !second) {
    return null
  }
  return {
    distance: Math.hypot(first.x - second.x, first.y - second.y),
    x: (first.x + second.x) / 2,
    y: (first.y + second.y) / 2,
  }
}

function onPointerDown(event: PointerEvent) {
  canvas.value?.setPointerCapture(event.pointerId)
  pointers.set(event.pointerId, { x: event.clientX, y: event.clientY })
}

function onPointerMove(event: PointerEvent) {
  const previous = pointers.get(event.pointerId)
  if (!previous || !canvas.value) {
    return
  }
  const pinchBefore = getPinch()
  pointers.set(event.pointerId, { x: event.clientX, y: event.clientY })
  const pinchAfter = getPinch()

  if (!pinchBefore || !pinchAfter) {
    pan(previous.x - event.clientX, previous.y - event.clientY)
    return
  }
  pan(pinchBefore.x - pinchAfter.x, pinchBefore.y - pinchAfter.y)
  if (pinchBefore.distance > 0) {
    const bounds = canvas.value.getBoundingClientRect()
    zoomTo(
      (scale.value * pinchAfter.distance) / pinchBefore.distance,
      pinchAfter.x - bounds.left,
      pinchAfter.y - bounds.top,
    )
  }
}

function onPointerEnd(event: PointerEvent) {
  pointers.delete(event.pointerId)
}

/** Move the camera by a distance in screen pixels. */
function pan(x: number, y: number) {
  moveTo(camera.value.x + x / scale.value, camera.value.y + y / scale.value)
}

function onWheel(event: WheelEvent) {
  if (event.shiftKey || Math.abs(event.deltaX) > Math.abs(event.deltaY)) {
    pan(event.deltaX || event.deltaY, 0)
    return
  }
  zoomTo(scale.value * Math.exp(-event.deltaY * 0.0015), event.offsetX, event.offsetY)
}

function onKeyDown(event: KeyboardEvent) {
  const actions: Record<string, () => void> = {
    ArrowLeft: () => pan(-PAN_STEP, 0),
    ArrowRight: () => pan(PAN_STEP, 0),
    ArrowUp: () => pan(0, -PAN_STEP),
    ArrowDown: () => pan(0, PAN_STEP),
    '+': () => zoomTo(scale.value * ZOOM_STEP),
    '=': () => zoomTo(scale.value * ZOOM_STEP),
    '-': () => zoomTo(scale.value / ZOOM_STEP),
  }
  const action = actions[event.key]
  if (action) {
    event.preventDefault()
    action()
  }
}

// ---------- Saving ----------

const saving = ref(false)

async function save() {
  if (!scene.value) {
    return
  }
  saving.value = true
  try {
    const { width, height } = scene.value
    const picture = paintWholeMap(
      scene.value,
      Math.min(MAX_SCALE, Math.sqrt(MAX_CANVAS_PIXELS / (width * height))),
    )
    const blob = await new Promise<Blob | null>((resolve) => picture.toBlob(resolve))
    if (!blob) {
      throw new Error('The browser could not create the picture')
    }
    const url = URL.createObjectURL(blob)
    const link = document.createElement('a')
    link.href = url
    link.download = `map-${props.map.id}.png`
    link.click()
    setTimeout(() => URL.revokeObjectURL(url), 10_000)
  } catch (err) {
    console.error(`Failed to save map ${props.map.id}`, err)
  } finally {
    saving.value = false
  }
}

async function load() {
  state.value = 'loading'
  try {
    scene.value = await loadMapScene(props.map.id, props.backgroundId)
    state.value = scene.value ? 'ready' : 'missing'
    measureStage()
    resetView()
  } catch (err) {
    console.error(`Failed to load map ${props.map.id}`, err)
    state.value = 'error'
  }
}

let resizeObserver: ResizeObserver | undefined

onMounted(() => {
  dialog.value?.showModal()
  // The page behind the viewer must not scroll along.
  document.documentElement.style.overflow = 'hidden'
  resizeObserver = new ResizeObserver(measureStage)
  if (stage.value) {
    resizeObserver.observe(stage.value)
  }
  animationFrame = requestAnimationFrame(paint)
  void load()
})

onUnmounted(() => {
  document.documentElement.style.overflow = ''
  resizeObserver?.disconnect()
  cancelAnimationFrame(animationFrame)
})
</script>

<template>
  <dialog ref="dialog" class="viewer" :aria-label="map.name" @close="emit('close')">
    <header>
      <h2>
        {{ map.name || t('noName') }}
        <small>ID {{ map.id }}</small>
      </h2>
      <button
        type="button"
        class="tool"
        :title="t('close')"
        :aria-label="t('close')"
        @click="dialog?.close()"
      >
        <span class="material-icons-round" aria-hidden="true">close</span>
      </button>
    </header>

    <div ref="stage" class="stage">
      <canvas
        v-show="state === 'ready'"
        ref="canvas"
        tabindex="0"
        role="img"
        :aria-label="t('mapViewerHint')"
        :style="{ width: `${view.width * scale}px`, height: `${view.height * scale}px` }"
        @pointerdown="onPointerDown"
        @pointermove="onPointerMove"
        @pointerup="onPointerEnd"
        @pointercancel="onPointerEnd"
        @wheel.prevent="onWheel"
        @keydown="onKeyDown"
      />
      <LoadingPage v-if="state === 'loading'" />
      <div v-else-if="state !== 'ready'" class="ba-panel message" role="alert">
        <p>{{ state === 'missing' ? t('mapNoData') : t('loadError') }}</p>
        <button v-if="state === 'error'" type="button" class="ba-button" @click="load">
          {{ t('retry') }}
        </button>
      </div>
    </div>

    <footer v-if="state === 'ready'">
      <p>
        {{ t('mapViewerHint') }}
        <template v-if="scene && scene.backgroundId === null">{{ t('mapNoBackground') }}</template>
      </p>
      <div class="tools">
        <button
          type="button"
          class="tool"
          :title="t('zoomOut')"
          :aria-label="t('zoomOut')"
          :disabled="scale <= minScale"
          @click="zoomTo(scale / ZOOM_STEP)"
        >
          <span class="material-icons-round" aria-hidden="true">zoom_out</span>
        </button>
        <button
          type="button"
          class="tool"
          :title="t('zoomIn')"
          :aria-label="t('zoomIn')"
          :disabled="scale >= MAX_SCALE"
          @click="zoomTo(scale * ZOOM_STEP)"
        >
          <span class="material-icons-round" aria-hidden="true">zoom_in</span>
        </button>
        <button
          v-if="scene?.animated"
          type="button"
          class="tool"
          :title="playing ? t('pauseAnimation') : t('playAnimation')"
          :aria-label="playing ? t('pauseAnimation') : t('playAnimation')"
          @click="playing = !playing"
        >
          <span class="material-icons-round" aria-hidden="true">
            {{ playing ? 'pause' : 'play_arrow' }}
          </span>
        </button>
        <button
          type="button"
          class="tool"
          :title="t('saveImage')"
          :aria-label="t('saveImage')"
          :disabled="saving"
          @click="save"
        >
          <span class="material-icons-round" aria-hidden="true">download</span>
        </button>
      </div>
    </footer>
  </dialog>
</template>

<style scoped>
.viewer {
  width: 100vw;
  max-width: none;
  height: 100dvh;
  max-height: none;
  padding: 0;
  border: 0;
  background: var(--ba-page);
  color: var(--ba-ink);
}

.viewer[open] {
  display: grid;
  grid-template: auto minmax(0, 1fr) auto / minmax(0, 1fr);
}

header,
footer {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 10px;
  padding: 6px max(12px, env(safe-area-inset-right)) 6px max(12px, env(safe-area-inset-left));
  background: var(--ba-nav);
}

header {
  padding-top: max(6px, env(safe-area-inset-top));
  border-bottom: 2px solid var(--ba-cyan);
}

footer {
  padding-bottom: max(6px, env(safe-area-inset-bottom));
  border-top: 2px solid var(--ba-cyan);
}

h2 {
  min-width: 0;
  margin: 0;
  font-size: 1.1rem;
  line-height: 1.3;
  overflow-wrap: anywhere;
}

small {
  color: var(--ba-muted);
  font-size: 0.8rem;
  white-space: nowrap;
}

p {
  margin: 0;
  color: var(--ba-muted);
  font-size: 0.8rem;
  line-height: 1.35;
}

.stage {
  display: grid;
  place-items: center;
  overflow: hidden;
}

canvas {
  display: block;
  cursor: grab;
  touch-action: none;
}

canvas:active {
  cursor: grabbing;
}

canvas:focus-visible {
  outline-offset: -3px;
}

.message {
  display: grid;
  justify-items: center;
  gap: 1rem;
  padding: 1.5rem;
}

.tools {
  display: flex;
  flex: none;
  gap: 4px;
}

.tool {
  display: grid;
  place-items: center;
  width: 44px;
  height: 44px;
  padding: 0;
  border: 0;
  border-radius: 6px;
  background: var(--ba-pale);
  font-size: 1.5rem;
  cursor: pointer;
}

.tool:hover {
  filter: brightness(1.05);
}

.tool:disabled {
  opacity: 0.45;
  cursor: default;
}
</style>
