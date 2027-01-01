<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import { PLANET_LABEL_KEYS, type Planet } from '../utils/planet'

defineProps<{
  planet: Planet
}>()

const { t } = useI18n()
</script>

<template>
  <span :class="['ba-tag', planet]">{{ t(PLANET_LABEL_KEYS[planet]) }}</span>
</template>

<style scoped>
.ba-tag {
  color: #24405c;
}

.earth {
  background: #b9f0c1;
}

.namek {
  background: #a5efdc;
}

.saiyan {
  background: #ffd99e;
}

.common {
  background: #d9e4ec;
}

.monkey {
  background: #e2c9ae;
}
</style>
