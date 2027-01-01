<script setup lang="ts">
import { computed } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MapEntry } from '../types/data'
import { getTileUrl } from '../utils/maps/scene'
import CopyId from './CopyId.vue'

const props = defineProps<{
  map: MapEntry
  /** `null` when the map cannot be drawn, `undefined` while that is not known yet. */
  tileSet: number | null | undefined
}>()

defineEmits<{
  open: []
}>()

const { t } = useI18n()

/** The first tile of its tile set stands for the map. */
const tileUrl = computed(() => (props.tileSet ? getTileUrl(props.tileSet, 1) : undefined))
</script>

<template>
  <article class="ba-row map" :class="{ openable: tileSet !== null }">
    <div class="tile">
      <img v-if="tileUrl" :src="tileUrl" alt="" loading="lazy" />
    </div>
    <div class="body">
      <div class="head">
        <h2>{{ map.name || t('noName') }}</h2>
        <CopyId :id="map.id" />
      </div>
      <p v-if="tileSet === null">{{ t('mapNoData') }}</p>
      <button v-else type="button" class="view" @click="$emit('open')">
        {{ t('viewMap') }}
        <span class="visually-hidden">{{ map.name || map.id }}</span>
        <span class="material-icons-round" aria-hidden="true">chevron_right</span>
      </button>
    </div>
  </article>
</template>

<style scoped>
.map {
  position: relative;
  display: grid;
  grid-template-columns: auto minmax(0, 1fr);
  gap: 12px;
  padding: 12px;
}

.openable:hover {
  filter: brightness(1.03);
}

.tile {
  width: 58px;
  height: 58px;
  border: 1px solid var(--ba-line);
  border-radius: 4px;
  background: var(--ba-inset);
  overflow: hidden;
}

img {
  display: block;
  width: 100%;
  height: 100%;
  user-select: none;
}

.body {
  display: grid;
  align-content: space-between;
  justify-items: start;
  gap: 6px;
}

.head {
  display: flex;
  align-items: flex-start;
  justify-content: space-between;
  gap: 10px;
  width: 100%;
}

/* Keep the button for copying above the one that covers the card. */
.head :deep(.copy-id) {
  z-index: 1;
}

h2 {
  min-width: 0;
  margin: 0;
  font-size: 1.05rem;
  line-height: 1.35;
  overflow-wrap: anywhere;
}

p {
  margin: 0;
  color: var(--ba-muted);
  font-size: 0.85rem;
  line-height: 1.4;
}

.view {
  display: inline-flex;
  align-items: center;
  padding: 0;
  border: 0;
  background: none;
  color: var(--ba-link);
  font-size: 0.875rem;
  font-weight: 700;
  cursor: pointer;
}

/* The whole card opens the map. */
.view::after {
  content: '';
  position: absolute;
  inset: 0;
  border-radius: 4px;
}

.view:focus-visible {
  outline: none;
}

.view:focus-visible::after {
  outline: 3px solid var(--ba-link);
}

.view .material-icons-round {
  font-size: 1.15rem;
}
</style>
