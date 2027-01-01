<script setup lang="ts">
import { computed, ref, shallowRef } from 'vue'
import { useI18n } from 'vue-i18n'
import type { DataEntry, NpcTemplate } from '../types/data'
import { useOpenEntry } from '../utils/openEntry'
import DataPage from './DataPage.vue'
import NpcCard from './NpcCard.vue'
import NpcViewer from './NpcViewer.vue'

interface NpcEntry extends DataEntry {
  npc: NpcTemplate
}

const { t } = useI18n()
const { openId, setOpenId } = useOpenEntry('npc')

const npcs = shallowRef<NpcTemplate[]>([])
const serverId = ref('')

const openNpc = computed(() => npcs.value.find((npc) => String(npc.npcTemplateId) === openId.value))

function toEntries(raw: NpcTemplate[], server: string): NpcEntry[] {
  npcs.value = raw
  serverId.value = server
  return raw.map((npc) => ({ id: npc.npcTemplateId, name: npc.name, npc }))
}
</script>

<template>
  <DataPage
    v-slot="{ entries }"
    :title="t('npcs')"
    :placeholder="t('searchNpc')"
    json-file-name="NpcTemplates.json"
    :transform="toEntries"
    :search-fields="(entry) => [entry.name, entry.id]"
    :include-icon="false"
  >
    <div class="sprite-cards">
      <NpcCard
        v-for="{ id, npc } in entries"
        :key="id"
        :npc="npc"
        :server-id="serverId"
        @open="setOpenId(id)"
      />
    </div>
  </DataPage>
  <NpcViewer
    v-if="openNpc"
    :key="openNpc.npcTemplateId"
    :npc="openNpc"
    :server-id="serverId"
    @close="setOpenId()"
  />
</template>
