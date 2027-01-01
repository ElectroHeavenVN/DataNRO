<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, shallowRef, useTemplateRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MapEntry } from '../types/data'
import { TICK_MS, downloadCanvas } from '../utils/gameImages'
import {
  MapPainter,
  getMovingFrame,
  loadMapScene,
  paintWholeMap,
  type MapScene,
} from '../utils/maps/scene'
import LoadingPage from './LoadingPage.vue'
import ToolButton from './ToolButton.vue'
import ViewerDialog from './ViewerDialog.vue'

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

let painter: MapPainter | undefined
let needsPaint = true
let animationFrame = 0
let lastTime = 0
let elapsed = 0
let paintedFrame = -1

function paint(time: number) {
  animationFrame = requestAnimationFrame(paint)
  if (playing.value && lastTime) {
    // A hidden tab must not make the animation jump.
    elapsed += Math.min(time - lastTime, 100)
  }
  lastTime = time

  const tick = Math.floor(elapsed / TICK_MS)
  const ctx = canvas.value?.getContext('2d')
  if (!scene.value || !painter || !ctx || !canvas.value) {
    return
  }
  const movingFrame = getMovingFrame(scene.value, tick)
  if (!needsPaint && movingFrame === paintedFrame) {
    return
  }

  const pixelRatio = Math.min(window.devicePixelRatio, 2)
  const width = Math.round(view.value.width * scale.value * pixelRatio)
  const height = Math.round(view.value.height * scale.value * pixelRatio)
  if (canvas.value.width !== width || canvas.value.height !== height) {
    canvas.value.width = width
    canvas.value.height = height
  }
  needsPaint = painter.paint(
    ctx,
    { ...camera.value, ...view.value },
    scale.value * pixelRatio,
    tick,
  )
  paintedFrame = movingFrame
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
    await downloadCanvas(picture, `map-${props.map.id}.png`)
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
    painter = scene.value ? new MapPainter(scene.value) : undefined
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
  resizeObserver = new ResizeObserver(measureStage)
  if (stage.value) {
    resizeObserver.observe(stage.value)
  }
  animationFrame = requestAnimationFrame(paint)
  void load()
})

onUnmounted(() => {
  resizeObserver?.disconnect()
  cancelAnimationFrame(animationFrame)
  painter?.clear()
})
</script>

<template>
  <ViewerDialog :id="map.id" :name="map.name" @close="emit('close')">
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

    <template v-if="state === 'ready'" #footer>
      <p>
        {{ t('mapViewerHint') }}
        <template v-if="scene">{{
          t('mapSize', { columns: scene.columns, rows: scene.rows })
        }}</template>
        <template v-if="scene && scene.backgroundId === null">{{ t('mapNoBackground') }}</template>
      </p>
      <div class="tools">
        <ToolButton
          icon="zoom_out"
          :label="t('zoomOut')"
          :disabled="scale <= minScale"
          @click="zoomTo(scale / ZOOM_STEP)"
        />
        <ToolButton
          icon="zoom_in"
          :label="t('zoomIn')"
          :disabled="scale >= MAX_SCALE"
          @click="zoomTo(scale * ZOOM_STEP)"
        />
        <ToolButton
          v-if="scene?.animated"
          :icon="playing ? 'pause' : 'play_arrow'"
          :label="playing ? t('pauseAnimation') : t('playAnimation')"
          @click="playing = !playing"
        />
        <ToolButton icon="download" :label="t('saveImage')" :disabled="saving" @click="save" />
      </div>
    </template>
  </ViewerDialog>
</template>

<style scoped>
p {
  margin: 0;
  color: var(--ba-muted);
  font-size: 0.8rem;
  line-height: 1.35;
}

.stage {
  display: grid;
  place-items: center;
  height: 100%;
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
</style>
