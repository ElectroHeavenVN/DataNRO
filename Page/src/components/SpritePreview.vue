<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, shallowRef, useTemplateRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { Sprite } from '../utils/sprites'
import SpriteAnimation from './SpriteAnimation.vue'

const props = defineProps<{
  label: string
  /** Resolves to `null` when there is no picture. */
  load: () => Promise<Sprite | null>
  /** The frame to show on every tick. */
  getFrames: (sprite: Sprite) => number[]
  flying?: boolean
  missingText: string
}>()

defineEmits<{
  open: []
}>()

const { t } = useI18n()

const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)').matches

const button = useTemplateRef('button')
const sprite = shallowRef<Sprite | null>(null)
const state = ref<'loading' | 'ready' | 'missing' | 'error'>('loading')
const visible = ref(false)

const frames = computed(() => (sprite.value ? props.getFrames(sprite.value) : []))

async function loadSprite() {
  try {
    sprite.value = await props.load()
    state.value = sprite.value ? 'ready' : 'missing'
  } catch (err) {
    console.error(`Failed to load the picture of ${props.label}`, err)
    state.value = 'error'
  }
}

// Only load and animate what is on the screen.
let observer: IntersectionObserver | undefined
let requested = false

onMounted(() => {
  observer = new IntersectionObserver(
    (entries) => {
      visible.value = entries.at(-1)?.isIntersecting ?? false
      if (visible.value && !requested) {
        requested = true
        void loadSprite()
      }
    },
    { rootMargin: '100px' },
  )
  if (button.value) {
    observer.observe(button.value)
  }
})

onUnmounted(() => observer?.disconnect())
</script>

<template>
  <button
    ref="button"
    type="button"
    class="preview"
    :disabled="state === 'missing'"
    :aria-label="label"
    @click="$emit('open')"
  >
    <SpriteAnimation
      v-if="sprite"
      :sprite="sprite"
      :frames="frames"
      :fit-frames="frames"
      :flying="flying"
      :playing="visible && !reducedMotion"
      :max-scale="2"
    />
    <span v-else-if="state !== 'loading'" class="note">
      {{ state === 'missing' ? missingText : t('loadError') }}
    </span>
  </button>
</template>

<style scoped>
.preview {
  display: grid;
  place-items: center;
  width: 100%;
  height: 150px;
  padding: 8px;
  border: 1px solid var(--ba-line);
  border-radius: 4px;
  background: var(--ba-inset);
  overflow: hidden;
  cursor: zoom-in;
}

.preview:disabled {
  cursor: default;
}

.note {
  color: var(--ba-muted);
  font-size: 0.875rem;
}
</style>
