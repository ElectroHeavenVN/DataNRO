<script setup lang="ts">
import { useI18n } from 'vue-i18n'

defineProps<{
  title: string
}>()

const { t } = useI18n()
</script>

<template>
  <div class="ba-panel coming-soon">
    <h1>{{ title }}</h1>
    <p>{{ t('comingSoonDesc') }}</p>
  </div>
</template>

<style scoped>
.coming-soon {
  max-width: 480px;
  margin: 12vh auto 0;
  padding: 2rem 1.5rem;
  text-align: center;
}

h1,
p {
  margin: 0;
}
</style>
