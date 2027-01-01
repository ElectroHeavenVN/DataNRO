<script setup lang="ts">
import { computed, shallowRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { DataEntry, MonsterTemplate } from '../types/data'
import { useOpenEntry } from '../utils/openEntry'
import DataPage from './DataPage.vue'
import MonsterCard from './MonsterCard.vue'
import MonsterViewer from './MonsterViewer.vue'

interface MonsterEntry extends DataEntry {
  monster: MonsterTemplate
}

const { t } = useI18n()
const { openId, setOpenId } = useOpenEntry('mob')

const monsters = shallowRef<MonsterTemplate[]>([])

const openMonster = computed(() =>
  monsters.value.find((monster) => String(monster.mobTemplateId) === openId.value),
)

function toEntries(raw: MonsterTemplate[]): MonsterEntry[] {
  monsters.value = raw
  return raw.map((monster) => ({ id: monster.mobTemplateId, name: monster.name, monster }))
}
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
    <div class="sprite-cards">
      <MonsterCard
        v-for="{ id, monster } in entries"
        :key="id"
        :monster="monster"
        @open="setOpenId(id)"
      />
    </div>
  </DataPage>
  <MonsterViewer
    v-if="openMonster"
    :key="openMonster.mobTemplateId"
    :monster="openMonster"
    @close="setOpenId()"
  />
</template>
