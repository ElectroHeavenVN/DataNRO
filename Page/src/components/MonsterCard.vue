<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, shallowRef, useTemplateRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MonsterTemplate } from '../types/data'
import { formatCompactNumber } from '../utils/common'
import { getMonsterActions, getMovementKind } from '../utils/monsters/actions'
import { loadMonsterSprite, type MonsterSprite } from '../utils/monsters/sprites'
import CopyId from './CopyId.vue'
import MonsterAnimation from './MonsterAnimation.vue'

/** Ticks to spend on moving before the monster stands still again. */
const MOVING_TICKS = 60

const MOVE_LABEL_KEYS: readonly string[] = ['actionWalk', 'actionFly']

const MOVEMENT_LABEL_KEYS = {
  still: 'movementStill',
  walk: 'movementWalk',
  fly: 'movementFly',
} as const

const props = defineProps<{
  monster: MonsterTemplate
}>()

defineEmits<{
  open: []
}>()

const { t } = useI18n()

const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)').matches

const card = useTemplateRef('card')
const sprite = shallowRef<MonsterSprite | null>(null)
const state = ref<'loading' | 'ready' | 'missing' | 'error'>('loading')
const visible = ref(false)

const movement = computed(() => getMovementKind(props.monster.type))

/** Stand for a moment, then move for a moment. */
const frames = computed(() => {
  if (!sprite.value) {
    return []
  }
  const actions = getMonsterActions(props.monster, sprite.value, 0)
  const still = actions.find((action) => action.labelKey === 'actionStand')?.frames ?? [0]
  const moving = actions.find((action) => MOVE_LABEL_KEYS.includes(action.labelKey))?.frames ?? []
  const rounds = moving.length ? Math.ceil(MOVING_TICKS / moving.length) : 0
  return [...still, ...still, ...Array<number[]>(rounds).fill(moving).flat()]
})

async function load() {
  try {
    sprite.value = await loadMonsterSprite(props.monster.mobTemplateId, 0)
    state.value = sprite.value ? 'ready' : 'missing'
  } catch (err) {
    console.error(`Failed to load monster ${props.monster.mobTemplateId}`, err)
    state.value = 'error'
  }
}

// Only load and animate the monsters that are on the screen.
let observer: IntersectionObserver | undefined
let requested = false

onMounted(() => {
  observer = new IntersectionObserver(
    (entries) => {
      visible.value = entries.at(-1)?.isIntersecting ?? false
      if (visible.value && !requested) {
        requested = true
        void load()
      }
    },
    { rootMargin: '100px' },
  )
  if (card.value) {
    observer.observe(card.value)
  }
})

onUnmounted(() => observer?.disconnect())
</script>

<template>
  <article ref="card" class="ba-row monster">
    <button
      type="button"
      class="preview"
      :disabled="state === 'missing'"
      :aria-label="t('viewMonster', { name: monster.name || monster.mobTemplateId })"
      @click="$emit('open')"
    >
      <MonsterAnimation
        v-if="sprite"
        :sprite="sprite"
        :frames="frames"
        :fit-frames="frames"
        :flying="movement === 'fly'"
        :playing="visible && !reducedMotion"
        :max-scale="2"
      />
      <span v-else-if="state !== 'loading'" class="note">
        {{ state === 'missing' ? t('monsterNoData') : t('loadError') }}
      </span>
    </button>
    <h2>{{ monster.name || t('noName') }}</h2>
    <div class="info">
      <CopyId :id="monster.mobTemplateId" />
      <span class="ba-tag" :title="t('movement')">{{ t(MOVEMENT_LABEL_KEYS[movement]) }}</span>
      <span class="hp">
        <small>{{ t('hp') }}</small>
        {{ formatCompactNumber(monster.hp) }}
      </span>
    </div>
  </article>
</template>

<style scoped>
.monster {
  display: grid;
  grid-template: auto 1fr auto / minmax(0, 1fr);
  gap: 8px;
  padding: 10px 12px 12px 10px;
}

.preview {
  display: grid;
  place-items: center;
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

h2 {
  min-width: 0;
  margin: 0;
  font-size: 1.05rem;
  line-height: 1.35;
  overflow-wrap: anywhere;
}

.info {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 6px;
}

.hp {
  margin-left: auto;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
}

.hp small {
  color: var(--ba-muted);
}
</style>
