<script setup lang="ts">
import { computed } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MonsterTemplate } from '../types/data'
import { formatCompactNumber } from '../utils/common'
import { getMonsterActions, getMovementKind } from '../utils/monsters/actions'
import { loadMonsterSprite } from '../utils/monsters/sprites'
import type { Sprite } from '../utils/sprites'
import CopyId from './CopyId.vue'
import SpritePreview from './SpritePreview.vue'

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

const movement = computed(() => getMovementKind(props.monster.type))

/** Stand for a moment, then move for a moment. */
function getPreviewFrames(sprite: Sprite): number[] {
  const actions = getMonsterActions(props.monster, sprite, 0)
  const still = actions.find((action) => action.labelKey === 'actionStand')?.frames ?? [0]
  const moving = actions.find((action) => MOVE_LABEL_KEYS.includes(action.labelKey))?.frames ?? []
  const rounds = moving.length ? Math.ceil(MOVING_TICKS / moving.length) : 0
  return [...still, ...still, ...Array<number[]>(rounds).fill(moving).flat()]
}
</script>

<template>
  <article class="ba-row sprite-card monster">
    <SpritePreview
      :label="t('viewMonster', { name: monster.name || monster.mobTemplateId })"
      :load="() => loadMonsterSprite(monster.mobTemplateId, 0)"
      :get-frames="getPreviewFrames"
      :flying="movement === 'fly'"
      :missing-text="t('monsterNoData')"
      @open="$emit('open')"
    />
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
.hp {
  margin-left: auto;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
}

.hp small {
  color: var(--ba-muted);
}
</style>
