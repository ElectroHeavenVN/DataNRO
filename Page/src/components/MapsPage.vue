<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, shallowRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { MapEntry } from '../types/data'
import { updateHashParams } from '../utils/common'
import { parseHashRoute } from '../utils/hashRoute'
import { isBackgroundId } from '../utils/maps/backgrounds'
import { loadTileSets } from '../utils/maps/scene'
import DataPage from './DataPage.vue'
import MapCard from './MapCard.vue'
import MapViewer from './MapViewer.vue'

const { t } = useI18n()

const maps = shallowRef<MapEntry[]>([])

function keepMaps(raw: MapEntry[]): MapEntry[] {
  maps.value = raw
  return raw
}

/** The tile set of each map. The maps themselves are only loaded when one is opened. */
const tileSets = shallowRef<Record<string, number>>()

function getTileSet(mapId: number): number | null | undefined {
  return tileSets.value && (tileSets.value[mapId] ?? null)
}

async function showTiles() {
  try {
    tileSets.value = await loadTileSets()
  } catch (err) {
    // The maps can still be opened, they are only listed without a picture.
    console.error('Failed to load the tile sets', err)
  }
}

void showTiles()

/** The open map is part of the URL, so that a link can point to it. */
const openMapId = ref<string | null>(null)

/** Background to show on the open map instead of its own, from the `bgid` parameter. */
const backgroundId = ref('')

const openMap = computed(() => maps.value.find((map) => String(map.id) === openMapId.value))

function readRoute() {
  const { params } = parseHashRoute()
  const bgid = params.get('bgid') ?? ''
  openMapId.value = params.get('map')
  backgroundId.value = isBackgroundId(bgid) ? bgid : ''
}

function setOpenMap(id?: number) {
  updateHashParams({ map: id?.toString(), bgid: undefined })
  readRoute()
}

readRoute()

onMounted(() => window.addEventListener('hashchange', readRoute))
onUnmounted(() => window.removeEventListener('hashchange', readRoute))
</script>

<template>
  <DataPage
    v-slot="{ entries }"
    :title="t('maps')"
    :placeholder="t('searchMap')"
    json-file-name="Maps.json"
    :transform="keepMaps"
    :search-fields="(map) => [map.name, map.id]"
    :include-icon="false"
  >
    <p class="ba-panel hint">{{ t('mapHint') }}</p>
    <div class="maps">
      <MapCard
        v-for="map in entries"
        :key="map.id"
        :map="map"
        :tile-set="getTileSet(map.id)"
        @open="setOpenMap(map.id)"
      />
    </div>
  </DataPage>
  <MapViewer
    v-if="openMap"
    :key="`${openMap.id}:${backgroundId}`"
    :map="openMap"
    :background-id="backgroundId"
    @close="setOpenMap()"
  />
</template>

<style scoped>
.hint {
  width: fit-content;
  margin: 0 0 12px;
  padding: 4px 12px;
  font-size: 0.875rem;
  transform: skewX(-10deg);
}

.maps {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(min(100%, 320px), 1fr));
  gap: 14px;
}
</style>
