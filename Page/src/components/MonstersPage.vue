<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, shallowRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { DataEntry, MonsterTemplate } from '../types/data'
import { updateHashParams } from '../utils/common'
import { parseHashRoute } from '../utils/hashRoute'
import DataPage from './DataPage.vue'
import MonsterCard from './MonsterCard.vue'
import MonsterViewer from './MonsterViewer.vue'

interface MonsterEntry extends DataEntry {
  monster: MonsterTemplate
}

const { t } = useI18n()

const monsters = shallowRef<MonsterTemplate[]>([])

function toEntries(raw: MonsterTemplate[]): MonsterEntry[] {
  monsters.value = raw
  return raw.map((monster) => ({ id: monster.mobTemplateId, name: monster.name, monster }))
}

/** The open monster is part of the URL, so that a link can point to it. */
const openMonsterId = ref<string | null>(null)

const openMonster = computed(() =>
  monsters.value.find((monster) => String(monster.mobTemplateId) === openMonsterId.value),
)

function readRoute() {
  openMonsterId.value = parseHashRoute().params.get('mob')
}

function setOpenMonster(id?: number) {
  updateHashParams({ mob: id?.toString() })
  readRoute()
}

readRoute()

onMounted(() => window.addEventListener('hashchange', readRoute))
onUnmounted(() => window.removeEventListener('hashchange', readRoute))
</script>

<template>
  <DataPage
    v-slot="{ entries }"
    :title="t('monsters')"
    :placeholder="t('searchMonster')"
    json-file-name="MobTemplates.json"
    :transform="toEntries"
    :search-fields="(entry) => [entry.name, entry.id]"
    :include-icon="false"
  >
    <div class="monsters">
      <MonsterCard
        v-for="{ id, monster } in entries"
        :key="id"
        :monster="monster"
        @open="setOpenMonster(id)"
      />
    </div>
  </DataPage>
  <MonsterViewer
    v-if="openMonster"
    :key="openMonster.mobTemplateId"
    :monster="openMonster"
    @close="setOpenMonster()"
  />
</template>

<style scoped>
.monsters {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(min(100%, 210px), 1fr));
  gap: 14px;
}

@media (max-width: 480px) {
  .monsters {
    grid-template-columns: repeat(2, minmax(0, 1fr));
    gap: 10px;
  }
}
</style>
