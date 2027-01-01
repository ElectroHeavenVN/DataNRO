<script setup lang="ts">
import { computed, ref } from 'vue'
import { useI18n } from 'vue-i18n'
import type { Skill, SkillTemplate } from '../types/data'
import { formatCompactNumber, formatDuration } from '../utils/common'
import type { Planet } from '../utils/planet'
import CopyId from './CopyId.vue'
import GameIcon from './GameIcon.vue'
import PlanetTag from './PlanetTag.vue'

const SKILL_TYPE_KEYS: Record<number, string> = {
  1: 'skillTypeDoDamage',
  2: 'skillTypeRescue',
  3: 'skillTypeUseWithoutFocus',
  4: 'skillTypeSpecial',
}

const props = defineProps<{
  skill: SkillTemplate
  planet: Planet
}>()

const { t } = useI18n()

const levelIndex = ref(0)
const level = computed(() => props.skill.skills[levelIndex.value])

/** The effect text, split around the `#` that stands for the value of the level. */
const effect = computed(() => {
  const [before = '', after] = props.skill.damInfo.split('#')
  return { before, after }
})

function formatMana(level: Skill): string {
  switch (props.skill.manaUseType) {
    case 0:
      return formatCompactNumber(level.manaUse)
    case 1:
      return `${level.manaUse}%`
    default:
      return '100%'
  }
}

const stats = computed(() => {
  if (!level.value) {
    return []
  }
  const rows = [
    { key: 'mana', value: formatMana(level.value) },
    { key: 'cooldown', value: formatDuration(level.value.coolDown) },
    { key: 'powerRequired', value: formatCompactNumber(level.value.powRequire) },
    { key: 'skillRange', value: `${level.value.dx}×${level.value.dy}` },
    { key: 'skillId', value: String(level.value.skillId) },
  ]
  // Without a `#`, the effect text does not show the value, so list it here.
  if (effect.value.after === undefined) {
    rows.push({ key: 'skillValue', value: String(level.value.damage) })
  }
  return rows
})
</script>

<template>
  <article class="ba-row skill">
    <div class="top">
      <GameIcon :icon="skill.icon" />
      <div class="body">
        <div class="head">
          <h2>{{ skill.name }}</h2>
          <CopyId :id="skill.id" />
        </div>
        <p>{{ skill.description }}</p>
        <div class="tags">
          <PlanetTag :planet="planet" />
          <span class="ba-tag">{{ t(SKILL_TYPE_KEYS[skill.type] ?? 'skillTypeUnknown') }}</span>
        </div>
      </div>
    </div>

    <template v-if="level">
      <p class="effect">
        {{ effect.before
        }}<template v-if="effect.after !== undefined"
          ><strong>{{ level.damage }}</strong
          >{{ effect.after }}</template
        >
      </p>

      <fieldset v-if="skill.skills.length > 1" class="ba-segment levels">
        <legend>{{ t('level') }}</legend>
        <label v-for="(option, index) in skill.skills" :key="option.skillId">
          <input v-model="levelIndex" type="radio" :name="`level-${skill.id}`" :value="index" />
          <span>{{ option.point }}</span>
        </label>
      </fieldset>

      <dl>
        <div v-for="stat in stats" :key="stat.key">
          <dt>{{ t(stat.key) }}</dt>
          <dd>{{ stat.value }}</dd>
        </div>
      </dl>
      <p v-if="level.moreInfo" class="more-info">{{ level.moreInfo }}</p>
    </template>
  </article>
</template>

<style scoped>
.skill {
  display: flex;
  flex-direction: column;
  gap: 12px;
  padding: 14px;
}

.top {
  display: flex;
  gap: 12px;
}

.body {
  flex: 1;
  min-width: 0;
}

.head {
  display: flex;
  align-items: flex-start;
  justify-content: space-between;
  gap: 10px;
}

h2 {
  min-width: 0;
  margin: 0;
  font-size: 1.1rem;
  line-height: 1.35;
  overflow-wrap: anywhere;
}

p {
  margin: 2px 0 0;
  color: var(--ba-muted);
  font-size: 0.85rem;
  line-height: 1.4;
}

.tags {
  display: flex;
  flex-wrap: wrap;
  gap: 6px;
  margin-top: 6px;
}

.effect {
  margin: 0;
  padding: 8px 12px;
  border-radius: 4px;
  background: var(--ba-pale);
  color: var(--ba-ink);
  font-size: 0.95rem;
  font-weight: 700;
}

.effect strong {
  color: var(--ba-link);
  font-size: 1.2rem;
  font-variant-numeric: tabular-nums;
}

.levels {
  align-items: center;
  min-width: 0;
}

.levels legend {
  float: left;
  padding: 0 6px;
  font-size: 0.85rem;
  font-weight: 700;
}

.levels label {
  flex: 1 1 0;
  min-width: 0;
  padding: 0;
  font-variant-numeric: tabular-nums;
}

dl {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 10px 8px;
  margin: 0;
}

dt {
  color: var(--ba-muted);
  font-size: 0.78rem;
  line-height: 1.3;
}

dd {
  margin: 0;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
}

.more-info {
  margin: auto 0 0;
  padding-top: 8px;
  border-top: 1px solid var(--ba-line);
}
</style>
