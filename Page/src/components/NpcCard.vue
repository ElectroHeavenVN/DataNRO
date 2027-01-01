<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { NpcTemplate } from '../types/data'
import { getNpcFrames, loadNpcSprite } from '../utils/npcs/sprites'
import CopyId from './CopyId.vue'
import SpritePreview from './SpritePreview.vue'

defineProps<{
  npc: NpcTemplate
  serverId: string
}>()

defineEmits<{
  open: []
}>()

const { t } = useI18n()
</script>

<template>
  <article class="ba-row sprite-card npc">
    <SpritePreview
      :label="t('viewNpc', { name: npc.name || npc.npcTemplateId })"
      :load="() => loadNpcSprite(npc, serverId)"
      :get-frames="() => getNpcFrames(npc.npcTemplateId)"
      :missing-text="t('npcNoData')"
      @open="$emit('open')"
    />
    <h2>{{ npc.name || t('noName') }}</h2>
    <div class="info">
      <CopyId :id="npc.npcTemplateId" />
      <span class="parts" :title="t('partIds')">
        <span>{{ t('partHead') }} {{ npc.headId }}</span>
        <span>{{ t('partBody') }} {{ npc.bodyId }}</span>
        <span>{{ t('partLegs') }} {{ npc.legId }}</span>
      </span>
    </div>
  </article>
</template>

<style scoped>
.parts {
  display: flex;
  flex-wrap: wrap;
  gap: 0 0.7em;
  width: 100%;
  color: var(--ba-muted);
  font-size: 0.8rem;
  font-variant-numeric: tabular-nums;
  white-space: nowrap;
}
</style>
