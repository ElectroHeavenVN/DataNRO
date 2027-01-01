<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { ServerOption } from '../types/data'

defineProps<{
  servers: readonly ServerOption[]
}>()

const serverId = defineModel<string>({ required: true })

const { t } = useI18n()
</script>

<template>
  <select v-model="serverId" class="ba-input" :aria-label="t('selectServer')">
    <option v-for="server in servers" :key="server.id" :value="server.id">
      {{ t(server.name.toLowerCase()) }}
    </option>
  </select>
</template>
