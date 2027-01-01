<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import { getPublicUrl } from '../utils/common'

const { t } = useI18n()

const loadingImg = getPublicUrl(`Loading/${Math.floor(Math.random() * 45) + 1}.png`)
</script>

<template>
  <div class="loading" role="status">
    <img :src="loadingImg" alt="" />
    <span>{{ t('loading') }}...</span>
  </div>
</template>

<style scoped>
.loading {
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 12px;
  font-size: 1.5rem;
  font-weight: 700;
  user-select: none;
}

.loading img {
  height: min(50vh, 420px);
  max-width: 100%;
  object-fit: contain;
}
</style>
