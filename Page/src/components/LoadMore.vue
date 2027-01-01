<script setup lang="ts">
import { useI18n } from 'vue-i18n'

const emit = defineEmits<{
  loadMore: []
  loadAll: []
}>()

const { t } = useI18n()
</script>

<template>
  <div class="load-more">
    <button type="button" class="ba-button" @click="emit('loadMore')">{{ t('loadMore') }}</button>
    <button type="button" class="ba-button ba-button--pale" @click="emit('loadAll')">
      {{ t('loadAll') }}
    </button>
  </div>
</template>

<style scoped>
.load-more {
  display: flex;
  justify-content: center;
  gap: 16px;
  padding: 28px 0 8px;
}

.ba-button {
  min-width: 140px;
}
</style>
