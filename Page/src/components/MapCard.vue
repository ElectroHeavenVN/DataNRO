<script setup lang="ts">
import { onMounted, onUnmounted, ref, shallowRef, useTemplateRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MapEntry } from '../types/data'
import { loadMapScene, paintWholeMapInto, type MapScene } from '../utils/maps/scene'
import CopyId from './CopyId.vue'

const PREVIEW_WIDTH = 400

const props = defineProps<{
  map: MapEntry
}>()

defineEmits<{
  open: []
}>()

const { t } = useI18n()

const card = useTemplateRef('card')
const canvas = useTemplateRef('canvas')
const scene = shallowRef<MapScene | null>(null)
const state = ref<'loading' | 'ready' | 'missing' | 'error'>('loading')

async function paintPreview() {
  try {
    scene.value = await loadMapScene(props.map.id)
  } catch (err) {
    console.error(`Failed to load map ${props.map.id}`, err)
    state.value = 'error'
    return
  }
  state.value = scene.value ? 'ready' : 'missing'
  if (scene.value && canvas.value) {
    const pixelRatio = Math.min(window.devicePixelRatio, 1.5)
    paintWholeMapInto(canvas.value, scene.value, (PREVIEW_WIDTH * pixelRatio) / scene.value.width)
  }
}

// A preview needs dozens of pictures, so only paint the ones that get near the screen.
let observer: IntersectionObserver | undefined

onMounted(() => {
  observer = new IntersectionObserver(
    (entries) => {
      if (entries.some((entry) => entry.isIntersecting)) {
        observer?.disconnect()
        void paintPreview()
      }
    },
    { rootMargin: '300px' },
  )
  if (card.value) {
    observer.observe(card.value)
  }
})

onUnmounted(() => observer?.disconnect())
</script>

<template>
  <article ref="card" class="ba-row map">
    <button
      type="button"
      class="preview"
      :disabled="state === 'missing'"
      :aria-label="t('viewMap', { name: map.name || map.id })"
      @click="$emit('open')"
    >
      <canvas ref="canvas" :class="{ ready: state === 'ready' }" />
      <span v-if="state === 'missing'" class="note">{{ t('mapNoData') }}</span>
      <span v-else-if="state === 'error'" class="note">{{ t('loadError') }}</span>
      <span v-else class="material-icons-round zoom" aria-hidden="true">zoom_in</span>
    </button>
    <h2>{{ map.name || t('noName') }}</h2>
    <CopyId :id="map.id" />
    <span v-if="scene" class="ba-tag size" :title="t('mapSize')">
      {{ scene.columns }}×{{ scene.rows }}
    </span>
  </article>
</template>

<style scoped>
.map {
  display: grid;
  grid-template: auto 1fr / minmax(0, 1fr) auto;
  gap: 10px;
  padding: 10px 12px 12px 10px;
}

.preview {
  position: relative;
  grid-column: 1 / -1;
  display: grid;
  place-items: center;
  height: 140px;
  padding: 0;
  border: 1px solid var(--ba-line);
  border-radius: 4px;
  background: var(--ba-inset);
  overflow: hidden;
  cursor: zoom-in;
}

.preview:disabled {
  cursor: default;
}

canvas {
  position: absolute;
  inset: 0;
  width: 100%;
  height: 100%;
  object-fit: cover;
  object-position: center 75%;
  opacity: 0;
  transition: opacity 0.2s;
}

canvas.ready {
  opacity: 1;
}

.note {
  padding: 0 1rem;
  color: var(--ba-muted);
  font-size: 0.875rem;
}

.zoom {
  position: absolute;
  right: 6px;
  bottom: 6px;
  display: grid;
  place-items: center;
  width: 30px;
  height: 30px;
  border-radius: 4px;
  background: var(--ba-paper);
  color: var(--ba-ink);
  font-size: 1.25rem;
}

h2 {
  min-width: 0;
  margin: 0;
  font-size: 1.05rem;
  line-height: 1.35;
  overflow-wrap: anywhere;
}

.size {
  justify-self: start;
  align-self: end;
  font-variant-numeric: tabular-nums;
}
</style>
