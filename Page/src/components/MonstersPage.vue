<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import ComingSoon from './ComingSoon.vue'

const { t } = useI18n()
</script>

<template>
  <ComingSoon :title="t('monsters')" />
</template>
