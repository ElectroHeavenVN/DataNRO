<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { MonsterTemplate } from '../types/data'
import { getMonsterActions, getMovementKind } from '../utils/monsters/actions'
import { getFormCount, loadMonsterSprite } from '../utils/monsters/sprites'
import SpriteViewer from './SpriteViewer.vue'

defineProps<{
  monster: MonsterTemplate
}>()

defineEmits<{
  close: []
}>()

const { t } = useI18n()
</script>

<template>
  <SpriteViewer
    :id="monster.mobTemplateId"
    :name="monster.name"
    :load="(form) => loadMonsterSprite(monster.mobTemplateId, form)"
    :get-actions="(sprite, form) => getMonsterActions(monster, sprite, form)"
    :form-count="getFormCount(monster.mobTemplateId)"
    :flying="getMovementKind(monster.type) === 'fly'"
    :missing-text="t('monsterNoData')"
    file-name="monster"
    @close="$emit('close')"
  />
</template>
