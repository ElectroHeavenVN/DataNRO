<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { SortBy } from '../types/data'

defineProps<{
  includeIcon: boolean
}>()

const sortBy = defineModel<SortBy>('sortBy', { required: true })
const reversed = defineModel<boolean>('reversed', { required: true })

const { t } = useI18n()
</script>

<template>
  <div class="sort">
    <select v-model="sortBy" class="ba-input" :aria-label="t('selectSort')">
      <option value="id">ID</option>
      <option value="name">{{ t('name') }}</option>
      <option v-if="includeIcon" value="icon">Icon</option>
    </select>
    <button
      type="button"
      class="ba-button ba-button--pale ba-button--icon"
      :title="t(reversed ? 'descending' : 'ascending')"
      :aria-label="`${t('sort')}: ${t(reversed ? 'descending' : 'ascending')}`"
      @click="reversed = !reversed"
    >
      <span class="material-icons-round" aria-hidden="true">
        {{ reversed ? 'arrow_downward' : 'arrow_upward' }}
      </span>
    </button>
  </div>
</template>

<style scoped>
.sort {
  display: flex;
  gap: 12px;
}

.ba-input {
  width: 92px;
}

@media (max-width: 480px) {
  .sort {
    gap: 10px;
  }

  .ba-input {
    width: 76px;
    padding: 0 0.4rem;
  }
}
</style>
