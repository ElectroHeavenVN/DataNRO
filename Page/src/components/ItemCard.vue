<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { ItemTemplate } from '../types/data'
import { formatCompactNumber } from '../utils/common'
import { getItemPlanet } from '../utils/planet'
import CopyId from './CopyId.vue'
import GameIcon from './GameIcon.vue'
import PlanetTag from './PlanetTag.vue'

const ITEM_TYPE_KEYS: Record<number, string> = {
  0: 'typeShirts',
  1: 'typePants',
  2: 'typeGloves',
  3: 'typeShoes',
  4: 'typeRadars',
  5: 'typeAvatarsAndDisguises',
  6: 'typeSenzuBeans',
  7: 'typeSkillBooks',
  8: 'typeQuestItems',
  9: 'typeGolds',
  10: 'typeGreenGems',
  11: 'typeBackpacks',
  12: 'typeDragonBalls',
  13: 'typeCharms',
  14: 'typeUpgradeStones',
  15: 'typeRubble',
  16: 'typeMagicBottle',
  17: 'typeBelts',
  18: 'typePet',
  19: 'porataLv1',
  22: 'typeSatellites',
  23: 'typeFlyPlatforms',
  24: 'typeVIPFlyPlatforms',
  25: 'typeTenRadarsPacks',
  27: 'typeMiscellaneousOrEventItems',
  28: 'typeFlags',
  29: 'typeConsumableBuffItems',
  30: 'typeCrystals',
  31: 'typeVietnameseCakes',
  32: 'typeTrainingSuites',
  33: 'typeCollectionCards',
  34: 'typeRubies',
  35: 'typeSecretSkillsBooks',
  36: 'typeTitles',
  37: 'typeSkillBooks2',
  38: 'typeAuras',
}

defineProps<{
  item: ItemTemplate
  isNew: boolean
}>()

const { t } = useI18n()
</script>

<template>
  <article class="ba-row item">
    <GameIcon :icon="item.icon" />
    <div class="body">
      <div class="head">
        <h2>{{ item.name }}</h2>
        <CopyId :id="item.id" />
      </div>
      <p>{{ item.description }}</p>
    </div>
    <div class="info">
      <PlanetTag :planet="getItemPlanet(item.gender)" />
      <span class="ba-tag" :title="t('type')">
        {{ t(ITEM_TYPE_KEYS[item.type] ?? 'typeUnknown') }} [{{ item.type }}]
      </span>
      <span v-if="isNew" class="ba-tag new" :title="t('thisIsNewItem')">{{ t('new') }}</span>
      <span v-if="item.strRequire >= 10" class="power" :title="t('powerRequired')">
        <small>{{ t('power') }}</small>
        {{ formatCompactNumber(item.strRequire) }}
      </span>
    </div>
  </article>
</template>

<style scoped>
.item {
  display: grid;
  grid-template: auto 1fr / auto minmax(0, 1fr);
  gap: 10px 12px;
  padding: 12px;
  /* Skips rendering of cards far outside the viewport, which keeps "load all" smooth. */
  content-visibility: auto;
  contain-intrinsic-height: auto 120px;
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
  font-size: 1.05rem;
  line-height: 1.35;
  overflow-wrap: anywhere;
}

p {
  margin: 2px 0 0;
  color: var(--ba-muted);
  font-size: 0.85rem;
  line-height: 1.4;
  overflow-wrap: anywhere;
}

.info {
  grid-column: 1 / -1;
  align-self: end;
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 6px;
}

.new {
  background: var(--ba-yellow);
  color: var(--ba-on-bright);
}

.power {
  display: inline-flex;
  align-items: baseline;
  gap: 5px;
  margin-left: auto;
  font-weight: 700;
  font-variant-numeric: tabular-nums;
}

.power small {
  color: var(--ba-muted);
  font-weight: 400;
}
</style>
