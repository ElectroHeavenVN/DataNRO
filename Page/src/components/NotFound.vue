<script setup lang="ts">
import { useI18n } from 'vue-i18n'

const { t } = useI18n()
</script>

<template>
  <div class="ba-panel not-found">
    <h1>{{ t('pageNotFound') }}</h1>
    <p>{{ t('pageNotFoundDesc') }}</p>
    <a class="ba-button" href="#/">{{ t('goBackToHomepage') }}</a>
  </div>
</template>

<style scoped>
.not-found {
  max-width: 480px;
  margin: 12vh auto 0;
  padding: 2rem 1.5rem;
  text-align: center;
}

h1 {
  margin: 0;
}
</style>
