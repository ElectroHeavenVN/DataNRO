<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { NpcTemplate } from '../types/data'
import { getNpcFrames, loadNpcSprite } from '../utils/npcs/sprites'
import SpriteViewer from './SpriteViewer.vue'

defineProps<{
  npc: NpcTemplate
  serverId: string
}>()

defineEmits<{
  close: []
}>()

const { t } = useI18n()
</script>

<template>
  <SpriteViewer
    :id="npc.npcTemplateId"
    :name="npc.name"
    :load="() => loadNpcSprite(npc, serverId)"
    :get-actions="() => [{ labelKey: 'actionStand', frames: getNpcFrames(npc.npcTemplateId) }]"
    :missing-text="t('npcNoData')"
    file-name="npc"
    @close="$emit('close')"
  />
</template>
